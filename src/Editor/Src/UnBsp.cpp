/*=============================================================================
	UnBsp.cpp: building, filtering and tidying the editor's BSP trees, and
	the CSG operations done with them.
=============================================================================*/

// For bspMergeCoplanars: see the calibration declarations in
// EditorPrivate.h.
#define UNBSP_SYMBOL_COUNTS 1
#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	Shared definitions and state.
-----------------------------------------------------------------------------*/

// How close (in world units) a point must be to count as on a plane or a
// side when T-joints are removed.
#define THRESH_OPTGEOM_COPLANAR			(0.25)
#define THRESH_OPTGEOM_COSIDAL			(0.25)

// Polygons that BSP building treats as cutting planes first.
#define PF_BspSplitter					(PF_Portal | PF_SpecialPoly | PF_FakeBackdrop)

// Where a piece of a filtered polygon ended up.
enum EPolyNodeFilter
{
	F_OUTSIDE				= 0, // In an outside (empty) leaf.
	F_INSIDE				= 1, // In an inside (solid) leaf.
	F_COPLANAR_OUTSIDE		= 2, // On a node's plane, outside.
	F_COPLANAR_INSIDE		= 3, // On a node's plane, inside.
	F_COSPATIAL_FACING_IN	= 4, // On a node's plane, facing into the solid.
	F_COSPATIAL_FACING_OUT	= 5, // On a node's plane, facing out of it.
};

// What FilterEdPoly calls for each piece that reaches a leaf.
typedef void (*BSP_FILTER_FUNC)( UModel* Model, INT iNode, FPoly* EdPoly, EPolyNodeFilter Leaf, ENodePlace ENodePlace );

// State carried while a polygon coplanar with a node is filtered through
// the node's front and then its back.
class FCoplanarInfo
{
public:
	INT	iOriginalNode;
	INT	iBackNode;
	int	BackNodeOutside;
	int	FrontLeafOutside;
	int	ProcessingBack;
};

void FilterEdPoly
(
	BSP_FILTER_FUNC	FilterFunc,
	UModel*			Model,
	INT				iNode,
	FPoly*			EdPoly,
	FCoplanarInfo	CoplanarInfo,
	int				Outside
);

// Counts reported by the Bsp topic.
class FBspStats
{
public:
	int Polys;
	int Nodes;
	int MaxDepth;
	int AvgDepth;
	int Branches;		// Nodes with a front and a back.
	int Coplanars;		// Nodes in some node's coplanar list.
	int Fronts;			// Nodes with only a front.
	int Backs;			// Nodes with only a back.
	int Leaves;			// Nodes with neither.
	int FrontLeaves;
	int BackLeaves;
	int DepthCount;
} GBspStats;

// Shared by bspBrushCSG, FilterWorldThroughBrush and the world filters.
INT		GErrors;		// Problems met during the operation.
INT		GDiscarded;		// World pieces dropped while filtering one world polygon.
INT		GNode;			// The world node being filtered.
INT		GLastCoplanar;	// The last coplanar of GNode when filtering began.
INT		GNumNodes;		// The world's node count when filtering began.
UModel*	GModel;			// The model the filters add to.

/*-----------------------------------------------------------------------------
	Point and vector tables.
-----------------------------------------------------------------------------*/

// Adds V to the table unless (when Check is set) an entry lies within
// Thresh of it on every axis; returns the index used.
// FUNCTION: EDITOR 0x10249CF0
INT AddThing( TArray<FVector>& Vectors, FVector& V, FLOAT Thresh, int Check )
{
	if( Check )
	{
		for( INT i=0; i<Vectors.Num(); i++ )
		{
			const FVector &TableVect = Vectors(i);
			FLOAT Temp=(V.X - TableVect.X);
			if( (Temp > -Thresh) && (Temp < Thresh) )
			{
				Temp=(V.Y - TableVect.Y);
				if( (Temp > -Thresh) && (Temp < Thresh) )
				{
					Temp=(V.Z - TableVect.Z);
					if( (Temp > -Thresh) && (Temp < Thresh) )
						return i;
				}
			}
		}
	}
	return Vectors.AddItem( V );
}

// FUNCTION: EDITOR 0x10249E10
INT UEditorEngine::bspAddVector( UModel* Model, FVector* V, int Normal )
{
	guard(UEditorEngine::bspAddVector);
	return AddThing
	(
		Model->Vectors,
		*V,
		Normal ? THRESH_NORMALS_ARE_SAME : THRESH_VECTORS_ARE_NEAR,
		1
	);
	unguard;
}

// The BSP's own vertices are searched first; only when they hold no match
// is the whole table scanned (and not even then during a fast rebuild).
// FUNCTION: EDITOR 0x10249EE0
INT UEditorEngine::bspAddPoint( UModel* Model, FVector* V, int Exact )
{
	guard(UEditorEngine::bspAddPoint);
	FLOAT Thresh = Exact ? THRESH_POINTS_ARE_SAME : THRESH_POINTS_ARE_NEAR;

	FVector Temp;
	INT pVertex;
	FLOAT NearestDist = Model->FindNearestVertex(*V,Temp,Thresh,pVertex);
	if( (NearestDist >= 0.0) && (NearestDist <= Thresh) )
		return pVertex;
	else
		return AddThing( Model->Points, *V, Thresh, !bFastRebuild );
	unguard;
}

/*-----------------------------------------------------------------------------
	Adding polygons.
-----------------------------------------------------------------------------*/

// Adds EdPoly to the BSP beside, in front of or behind iParent. A polygon
// whose iLink is one past the last surface gets a new surface. One with
// more sides than a node can hold is cut in two and added as two coplanar
// nodes. Returns the (first) new node.
// FUNCTION: EDITOR 0x1024A020
INT UEditorEngine::bspAddNode
(
	UModel*		Model,
	INT			iParent,
	ENodePlace	NodePlace,
	DWORD		NodeFlags,
	FPoly*		EdPoly
)
{
	guard(UEditorEngine::bspAddNode);
	if( NodePlace == NODE_Plane )
	{
		// New coplanars go at the end of the list.
		while( Model->Nodes(iParent).iPlane != INDEX_NONE )
			iParent = Model->Nodes(iParent).iPlane;
	}
	FBspSurf* Surf = NULL;
	if( EdPoly->iLink == Model->Surfs.Num() )
	{
		INT NewIndex = Model->Surfs.AddZeroed();
		Surf = &Model->Surfs(NewIndex);

		Surf->pBase			= bspAddPoint  (Model,&EdPoly->Base,1);
		Surf->vNormal		= bspAddVector (Model,&EdPoly->Normal,1);
		Surf->vTextureU		= bspAddVector (Model,&EdPoly->TextureU,0);
		Surf->vTextureV		= bspAddVector (Model,&EdPoly->TextureV,0);
		Surf->Texture		= EdPoly->Texture;
		Surf->iLightMap		= INDEX_NONE;
		Surf->Actor			= NULL;

		Surf->PanU			= EdPoly->PanU;
		Surf->PanV			= EdPoly->PanV;
		Surf->PolyFlags		= EdPoly->PolyFlags & ~PF_NoAddToBSP;
		Surf->Actor			= EdPoly->Actor;
		Surf->iBrushPoly	= EdPoly->iBrushPoly;
	}
	else
	{
#line 232
		check(EdPoly->iLink!=INDEX_NONE);
		check(EdPoly->iLink<Model->Surfs.Num());
		Surf = &Model->Surfs(EdPoly->iLink);
	}

	if( Surf->PolyFlags & PF_NotSolid              ) NodeFlags |= NF_NotCsg;
	if( Surf->PolyFlags & (PF_Invisible|PF_Portal) ) NodeFlags |= NF_NotVisBlocking;
	if( Surf->PolyFlags & PF_Masked                ) NodeFlags |= NF_ShootThrough;

	if( EdPoly->NumVertices > FBspNode::MAX_NODE_VERTICES )
	{
		// The first MAX_NODE_VERTICES sides make one polygon; the first
		// vertex and the rest make the other.
		FMemMark Mark(GMem);
		FPoly *EdPoly1 = new(GMem)FPoly;
		*EdPoly1 = *EdPoly;
		EdPoly1->NumVertices = FBspNode::MAX_NODE_VERTICES;

		FPoly *EdPoly2 = new(GMem)FPoly;
		*EdPoly2 = *EdPoly;
		EdPoly2->NumVertices = EdPoly->NumVertices + 2 - FBspNode::MAX_NODE_VERTICES;

		appMemmove
		(
			&EdPoly2->Vertex[1],
			&EdPoly->Vertex [FBspNode::MAX_NODE_VERTICES - 1],
			(EdPoly->NumVertices + 1 - FBspNode::MAX_NODE_VERTICES) * sizeof (FVector)
		);
		INT iNode = bspAddNode( Model, iParent, NodePlace, NodeFlags, EdPoly1 );
		bspAddNode( Model, iNode,   NODE_Plane, NodeFlags, EdPoly2 );

		Mark.Pop();
		return iNode;
	}
	else
	{
		if( NodePlace!=NODE_Root )
			Model->Nodes.ModifyItem( iParent );
		INT iNode			 = Model->Nodes.Add();
		FBspNode& Node       = Model->Nodes(iNode);

		FBspNode* Parent=NULL;
		if( NodePlace!=NODE_Root )
			Parent = &Model->Nodes(iParent);

		Node.iSurf			 = EdPoly->iLink;
		Node.NodeFlags		 = NodeFlags;
		Node.iRenderBound	 = INDEX_NONE;
		Node.iCollisionBound = INDEX_NONE;
		Node.ZoneMask		 = Parent ? Parent->ZoneMask : ~(QWORD)0;
		Node.Plane			 = FPlane( EdPoly->Base, EdPoly->Normal );
		Node.iVertPool		 = Model->Verts.Add(EdPoly->NumVertices);
		Node.iFront			 = INDEX_NONE;
		Node.iBack			 = INDEX_NONE;
		Node.iPlane			 = INDEX_NONE;
		if( NodePlace==NODE_Root )
		{
			Node.iLeaf[0]	 = INDEX_NONE;
			Node.iLeaf[1]	 = INDEX_NONE;
			Node.iZone[0]	 = 0;
			Node.iZone[1]	 = 0;
		}
		else if( NodePlace==NODE_Front || NodePlace==NODE_Back )
		{
			// A child sits wholly in one of its parent's leaves.
			INT ZoneFront=NodePlace==NODE_Front;
			Node.iLeaf[0]	 = Parent->iLeaf[ZoneFront];
			Node.iLeaf[1]	 = Parent->iLeaf[ZoneFront];
			Node.iZone[0]	 = Parent->iZone[ZoneFront];
			Node.iZone[1]	 = Parent->iZone[ZoneFront];
		}
		else
		{
			// A coplanar shares its parent's leaves, swapped if it faces
			// the other way.
			INT IsFlipped    = (Node.Plane|Parent->Plane)<0.0;
			Node.iLeaf[0]    = Parent->iLeaf[IsFlipped  ];
			Node.iLeaf[1]    = Parent->iLeaf[1-IsFlipped];
			Node.iZone[0]    = Parent->iZone[IsFlipped  ];
			Node.iZone[1]    = Parent->iZone[1-IsFlipped];
		}

		if     ( NodePlace==NODE_Front ) Parent->iFront = iNode;
		else if( NodePlace==NODE_Back  ) Parent->iBack  = iNode;
		else if( NodePlace==NODE_Plane ) Parent->iPlane = iNode;

		// The vertex count grows as points are added so that bspAddPoint
		// always sees a consistent tree. Repeated points are dropped.
		BYTE n           = EdPoly->NumVertices;
		Node.NumVertices = 0;
		FVert* VertPool	 = &Model->Verts( Node.iVertPool );
		for( BYTE i=0; i<n; i++ )
		{
			int pVertex = bspAddPoint(Model,&EdPoly->Vertex[i],0);
			if( Node.NumVertices==0 || VertPool[Node.NumVertices-1].pVertex!=pVertex )
			{
				VertPool[Node.NumVertices].iSide   = INDEX_NONE;
				VertPool[Node.NumVertices].pVertex = pVertex;
				Node.NumVertices++;
			}
		}
		if( Node.NumVertices>=2 && VertPool[0].pVertex==VertPool[Node.NumVertices-1].pVertex )
		{
			Node.NumVertices--;
		}
		if( Node.NumVertices < 3 )
		{
			GErrors++;
			debugf( NAME_Warning, TEXT("bspAddNode: Infinitesimal polygon %i (%i)"), Node.NumVertices, n );
			Node.NumVertices = 0;
		}
		return iNode;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Building a BSP from polygons.
-----------------------------------------------------------------------------*/

// Picks the polygon of the pool whose plane makes the best split, scoring
// the cuts it makes against the balance of the two sides as Balance (0 to
// 100) asks. Semisolids are only tried when nothing else is left, and the
// splitter flags make a polygon preferred and expensive to cut.
// FUNCTION: EDITOR 0x1024A950
FPoly* FindBestSplit
(
	int					NumPolys,
	FPoly**				PolyList,
	EBspOptimization	Opt,
	int					Balance
)
{
	guard(FindBestSplit);
#line 374
	check(NumPolys>0);

	if( NumPolys==1 )
		return PolyList[0];

	FPoly	*Poly, *Best=NULL;
	FLOAT	Score, BestScore;
	int		i, Index, j, Inc;
	int		Splits, Front, Back, Coplanar, AllSemiSolids;

	if		(Opt==BSP_Optimal)	Inc = 1;
	else if	(Opt==BSP_Good)		Inc = Max(1,NumPolys/20);
	else						Inc = Max(1,NumPolys/4);

	for( i=0; i<NumPolys; i++ )
		if( !(PolyList[i]->PolyFlags & PF_AddLast) )
			break;
	AllSemiSolids = (i>=NumPolys);

	BestScore = 0;
	for( i=0; i<NumPolys; i+=Inc )
	{
		// The first candidate of this step that may be a splitter.
		Splits = Front = Back = Coplanar = 0;
		Index = i-1;
		do
		{
			Index++;
			Poly = PolyList[Index];
		} while( Index<(i+Inc) && Index<NumPolys
			&& ( (Poly->PolyFlags & PF_AddLast) && !(Poly->PolyFlags & PF_BspSplitter) )
			&& !AllSemiSolids );
		if( Index>=i+Inc || Index>=NumPolys )
			continue;

		for( j=0; j<NumPolys; j+=Inc ) if( j != Index )
		{
			FPoly *OtherPoly = PolyList[j];
			switch( OtherPoly->SplitWithPlaneFast( FPlane( Poly->Base, Poly->Normal), NULL, NULL ) )
			{
				case SP_Coplanar:
					Coplanar++;
					break;

				case SP_Front:
					Front++;
					break;

				case SP_Back:
					Back++;
					break;

				case SP_Split:
					if( !(OtherPoly->PolyFlags & PF_BspSplitter) )
						Splits++;
					else
						Splits += 16;
					break;
			}
		}
		Score = ( 100.0 - FLOAT(Balance) ) * Splits + FLOAT(Balance) * Abs( Front - Back );
		if( Poly->PolyFlags & PF_BspSplitter )
			Score -= ( 100.0 - FLOAT(Balance) ) * Splits;
		if( Score<BestScore || !Best )
		{
			Best      = Poly;
			BestScore = Score;
		}
	}
#line 465
	check(Best);
	return Best;
	unguard;
}

// Adds the best splitter of the pool under iParent, puts the polygons
// coplanar with it beside it, and recurses on the polygons in front of it
// and behind it, cutting those that straddle it.
// FUNCTION: EDITOR 0x1024ACF0
void SplitPolyList
(
	UModel*				Model,
	INT					iParent,
	ENodePlace			NodePlace,
	INT					NumPolys,
	FPoly**				PolyList,
	EBspOptimization	Opt,
	int					Balance,
	int					RebuildSimplePolys
)
{
	guard(SplitPolyList);
	FMemMark Mark(GMem);

	// Room for the pieces of cut polygons.
	int NumPolysToAlloc = NumPolys + 8 + NumPolys/4;
	int NumFront=0; FPoly **FrontList = new(GMem,NumPolysToAlloc)FPoly*;
	int NumBack =0; FPoly **BackList  = new(GMem,NumPolysToAlloc)FPoly*;

	FPoly *SplitPoly = FindBestSplit( NumPolys, PolyList, Opt, Balance );

	if( RebuildSimplePolys )
		SplitPoly->iLink = Model->Surfs.Num();

	INT iOurNode	= GEditor->bspAddNode(Model,iParent,NodePlace,0,SplitPoly);
	INT iPlaneNode	= iOurNode;

	FPoly *FrontEdPoly = new(GMem)FPoly;
	FPoly *BackEdPoly  = new(GMem)FPoly;
	for( INT i=0; i<NumPolys; i++ )
	{
		FPoly *EdPoly = PolyList[i];
		if( EdPoly == SplitPoly )
			continue;

		switch( EdPoly->SplitWithPlane( SplitPoly->Base, SplitPoly->Normal, FrontEdPoly, BackEdPoly, 0 ) )
		{
			case SP_Coplanar:
				if( RebuildSimplePolys )
					EdPoly->iLink = Model->Surfs.Num()-1;
				iPlaneNode = GEditor->bspAddNode( Model, iPlaneNode, NODE_Plane, 0, EdPoly );
				break;

			case SP_Front:
				FrontList[NumFront++] = PolyList[i];
				break;

			case SP_Back:
				BackList[NumBack++] = PolyList[i];
				break;

			case SP_Split:
				FrontList[NumFront++] = FrontEdPoly;
				BackList [NumBack ++] = BackEdPoly;

				// Halve pieces that have grown too many sides.
				if( FrontEdPoly->NumVertices >= FPoly::VERTEX_THRESHOLD )
				{
					FPoly *Temp = new(GMem)FPoly;
					FrontEdPoly->SplitInHalf(Temp);
					FrontList[NumFront++] = Temp;
				}
				if( BackEdPoly->NumVertices >= FPoly::VERTEX_THRESHOLD )
				{
					FPoly *Temp = new(GMem)FPoly;
					BackEdPoly->SplitInHalf(Temp);
					BackList[NumBack++] = Temp;
				}
				FrontEdPoly = new(GMem)FPoly;
				BackEdPoly  = new(GMem)FPoly;
				break;
		}
	}

	if( NumFront > 0 ) SplitPolyList( Model, iOurNode, NODE_Front, NumFront, FrontList, Opt, Balance, RebuildSimplePolys );
	if( NumBack  > 0 ) SplitPolyList( Model, iOurNode, NODE_Back,  NumBack,  BackList,  Opt, Balance, RebuildSimplePolys );

	Mark.Pop();
	unguard;
}

// Builds the model's BSP from its polygons. RebuildSimplePolys 1 starts
// from empty tables and gives every splitter its own surface; 0 keeps the
// surfaces, and refreshes the tables and bounds around the build.
// FUNCTION: EDITOR 0x1024B360
void UEditorEngine::bspBuild
(
	UModel*				Model,
	EBspOptimization	Opt,
	INT					Balance,
	INT					RebuildSimplePolys,
	INT					iNode
)
{
	guard(UEditorEngine::bspBuild);

	if( RebuildSimplePolys==1 )
	{
		Model->EmptyModel( 1, 0 );
	}
	else if( RebuildSimplePolys==0 )
	{
		for( INT i=0; i<Model->Nodes.Num(); i++ )
			Model->Nodes(i).NumVertices = 0;
		bspRefresh(Model,1);
		Model->EmptyModel( 0, 0 );
	}
	if( Model->Polys->Element.Num() )
	{
		FMemMark Mark(GMem);
		FPoly** PolyList = new( GMem, Model->Polys->Element.Num() )FPoly*;

		for( int i=0; i<Model->Polys->Element.Num(); i++ )
			if( Model->Polys->Element(i).NumVertices )
				PolyList[i] = &Model->Polys->Element(i);

		SplitPolyList
		(
			Model,
			INDEX_NONE,
			NODE_Root,
			Model->Polys->Element.Num(),
			PolyList,
			Opt,
			Balance,
			RebuildSimplePolys
		);

		if( RebuildSimplePolys==0 )
		{
			bspRefresh( Model, 1 );
			bspBuildBounds( Model );
		}
		Mark.Pop();
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Brush validation.
-----------------------------------------------------------------------------*/

// Sets each polygon's iLink to the first polygon of the brush with the
// same texture lying in the same plane (or to itself), so that they will
// share a surface. Not transactional.
// FUNCTION: EDITOR 0x1024B570
void UEditorEngine::bspValidateBrush
(
	UModel*	Brush,
	UBOOL	ForceValidate,
	UBOOL	DoStatusUpdate
)
{
	guard(UEditorEngine::bspValidateBrush);
	Brush->Modify();
	if( ForceValidate || !Brush->Linked )
	{
		Brush->Linked = 1;
		for( INT i=0; i<Brush->Polys->Element.Num(); i++ )
		{
			Brush->Polys->Element(i).iLink = i;
		}
		INT n=0;
		for( i=0; i<Brush->Polys->Element.Num(); i++ )
		{
			FPoly* EdPoly = &Brush->Polys->Element(i);
			if( EdPoly->iLink==i )
			{
				for( INT j=i+1; j<Brush->Polys->Element.Num(); j++ )
				{
					FPoly* OtherPoly = &Brush->Polys->Element(j);
					if
					(	OtherPoly->iLink == j
					&&	OtherPoly->Texture == EdPoly->Texture
					&&	(OtherPoly->Normal | EdPoly->Normal)>0.9999 )
					{
						FLOAT Dist = FPointPlaneDist( OtherPoly->Base, EdPoly->Base, EdPoly->Normal );
						if( Dist>-0.001 && Dist<0.001 )
						{
							OtherPoly->iLink = i;
							n++;
						}
					}
				}
			}
		}
	}

	Brush->BuildBound();
	unguard;
}

/*-----------------------------------------------------------------------------
	Polygon lists from a BSP, and merging.
-----------------------------------------------------------------------------*/

// Joins Poly2 onto Poly1 when they share an edge and the result is convex
// with few enough sides: Poly1 becomes the union, Poly2 is emptied and 1 is
// returned. Otherwise nothing changes and 0 is returned.
// FUNCTION: EDITOR 0x1024B780
int TryToMerge( FPoly *Poly1, FPoly *Poly2 )
{
	guard(TryToMerge);

	if( Poly1->NumVertices+Poly2->NumVertices > FPoly::MAX_VERTICES )
		return 0;

	// A vertex the two have in common.
	INT Start1=0, Start2=0;
	for( Start1=0; Start1<Poly1->NumVertices; Start1++ )
		for( Start2=0; Start2<Poly2->NumVertices; Start2++ )
			if( FPointsAreSame(Poly1->Vertex[Start1], Poly2->Vertex[Start2]) )
				goto FoundOverlap;
	return 0;
	FoundOverlap:

	// The neighbouring vertex must be shared too, in the opposite order.
	INT End1  = Start1;
	INT End2  = Start2;
	INT Test1 = Start1+1; if (Test1>=Poly1->NumVertices) Test1 = 0;
	INT Test2 = Start2-1; if (Test2<0)                   Test2 = Poly2->NumVertices-1;
	if( FPointsAreSame(Poly1->Vertex[Test1],Poly2->Vertex[Test2]) )
	{
		End1   = Test1;
		Start2 = Test2;
	}
	else
	{
		Test1 = Start1-1; if (Test1<0)                   Test1=Poly1->NumVertices-1;
		Test2 = Start2+1; if (Test2>=Poly2->NumVertices) Test2=0;
		if( FPointsAreSame(Poly1->Vertex[Test1],Poly2->Vertex[Test2]) )
		{
			Start1 = Test1;
			End2   = Test2;
		}
		else return 0;
	}

	// Poly1's vertices from the end of the edge round, then Poly2's
	// without the two on the edge.
	FPoly NewPoly = *Poly1;
	NewPoly.NumVertices = 0;
	INT Vertex = End1;
	for( INT i=0; i<Poly1->NumVertices; i++ )
	{
		NewPoly.Vertex[NewPoly.NumVertices++] = Poly1->Vertex[Vertex];
		if( ++Vertex >= Poly1->NumVertices )
			Vertex=0;
	}
	Vertex = End2;
	for( i=0; i<(Poly2->NumVertices-2); i++ )
	{
		if( ++Vertex >= Poly2->NumVertices )
			Vertex=0;
		NewPoly.Vertex[NewPoly.NumVertices++] = Poly2->Vertex[Vertex];
	}

	if( NewPoly.RemoveColinears() )
	{
		if( NewPoly.NumVertices <= FBspNode::MAX_NODE_VERTICES )
		{
			*Poly1 = NewPoly;
			Poly2->NumVertices	= 0;
			return 1;
		}
		else return 0;
	}
	else return 0;
	unguard;
}

// Merges the listed coplanar polygons pairwise until no pair merges.
// FUNCTION: EDITOR 0x1024BBD0
void MergeCoplanars( UModel* Model, INT* PolyList, INT PolyCount )
{
	guard(MergeCoplanars);
	INT MergeAgain = 1;
	while( MergeAgain )
	{
		MergeAgain = 0;
		for( INT i=0; i<PolyCount; i++ )
		{
			FPoly& Poly1 = Model->Polys->Element(PolyList[i]);
			if( Poly1.NumVertices > 0 )
			{
				for( INT j=i+1; j<PolyCount; j++ )
				{
					FPoly& Poly2 = Model->Polys->Element(PolyList[j]);
					if( Poly2.NumVertices > 0 )
					{
						if( TryToMerge( &Poly1, &Poly2 ) )
							MergeAgain=1;
					}
				}
			}
		}
	}
	unguard;
}

// Adds the polygon of iNode, and of every node under it, to the model's
// polygon list.
// FUNCTION: EDITOR 0x1024BD10
void MakeEdPolys( UModel* Model, INT iNode )
{
	FBspNode* Node = &Model->Nodes(iNode);

	FPoly Temp;
	if( GEditor->bspNodeToFPoly(Model,iNode,&Temp) >= 3 )
		new(Model->Polys->Element)FPoly(Temp);

	if( Node->iFront!=INDEX_NONE ) MakeEdPolys( Model, Node->iFront );
	if( Node->iBack !=INDEX_NONE ) MakeEdPolys( Model, Node->iBack  );
	if( Node->iPlane!=INDEX_NONE ) MakeEdPolys( Model, Node->iPlane );
}

// Rebuilds the polygon list from the BSP; unless SurfLinks is set, each
// polygon is linked to itself. Not transactional.
// FUNCTION: EDITOR 0x1024BE80
void UEditorEngine::bspBuildFPolys( UModel* Model, UBOOL SurfLinks, INT iNode )
{
	guard(UEditorEngine::bspBuildFPolys);

	Model->Polys->Element.Empty();
	if( Model->Nodes.Num() )
		MakeEdPolys( Model, iNode );
	if( !SurfLinks )
		for( INT i=0; i<Model->Polys->Element.Num(); i++ )
			Model->Polys->Element(i).iLink=i;

	unguard;
}

// Merges the polygons of each surface that lie in one plane (and, unless
// MergeDisparateTextures, have the same texture axes), then packs the list,
// renumbering the links if RemapLinks. Not transactional.
// FUNCTION: EDITOR 0x1024BFC0
void UEditorEngine::bspMergeCoplanars( UModel* Model, UBOOL RemapLinks, UBOOL MergeDisparateTextures )
{
	guard(UEditorEngine::bspMergeCoplanars);

	for( INT i=0; i<Model->Polys->Element.Num(); i++ )
		Model->Polys->Element(i).PolyFlags &= ~PF_EdProcessed;

	// Gather each set and merge it.
	FMemMark Mark(GMem);
	INT* PolyList = new(GMem,Model->Polys->Element.Num())INT;
	INT n=0;
	for( i=0; i<Model->Polys->Element.Num(); i++ )
	{
		FPoly* EdPoly = &Model->Polys->Element(i);
		if( EdPoly->NumVertices>0 && !(EdPoly->PolyFlags & PF_EdProcessed) )
		{
			INT PolyCount         =  0;
			PolyList[PolyCount++] =  i;
			EdPoly->PolyFlags    |= PF_EdProcessed;
			for( INT j=i+1; j<Model->Polys->Element.Num(); j++ )
			{
				FPoly* OtherPoly = &Model->Polys->Element(j);
				if( OtherPoly->iLink == EdPoly->iLink )
				{
					FLOAT Dist = (OtherPoly->Base - EdPoly->Base) | EdPoly->Normal;
					if
					(	Dist>-0.001
					&&	Dist<0.001
					&&	(OtherPoly->Normal|EdPoly->Normal)>0.9999
					&&	(MergeDisparateTextures
						||	(	FPointsAreNear(OtherPoly->TextureU,EdPoly->TextureU,THRESH_VECTORS_ARE_NEAR)
							&&	FPointsAreNear(OtherPoly->TextureV,EdPoly->TextureV,THRESH_VECTORS_ARE_NEAR) ) ) )
					{
						OtherPoly->PolyFlags |= PF_EdProcessed;
						PolyList[PolyCount++] = j;
					}
				}
			}
			if( PolyCount > 1 )
			{
				MergeCoplanars( Model, PolyList, PolyCount );
				n++;
			}
		}
	}
	Mark.Pop();

	// Drop the emptied polygons.
	INT j=0;
	INT* Remap = new(GMem,Model->Polys->Element.Num())INT;
	for( i=0; i<Model->Polys->Element.Num(); i++ )
	{
		if( Model->Polys->Element(i).NumVertices )
		{
			Remap[i] = j;
			Model->Polys->Element(j) = Model->Polys->Element(i);
			j++;
		}
	}
	Model->Polys->Element.Remove( j, Model->Polys->Element.Num()-j );
	if( RemapLinks )
		for( i=0; i<Model->Polys->Element.Num(); i++ )
			if( Model->Polys->Element(i).iLink != INDEX_NONE )
				Model->Polys->Element(i).iLink = Remap[Model->Polys->Element(i).iLink];
	Mark.Pop();
	unguard;
}

/*-----------------------------------------------------------------------------
	Cleaning up after CSG.
-----------------------------------------------------------------------------*/

// Clears the CSG flags under iNode and takes out nodes left empty: an empty
// node is replaced by its first coplanar, or by its only child, or dropped.
// FUNCTION: EDITOR 0x1024C4F0
void CleanupNodes( UModel *Model, INT iNode, INT iParent )
{
	FBspNode *Node = &Model->Nodes(iNode);

	Node->NodeFlags &= ~(NF_IsNew | NF_IsFront | NF_IsBack);

	if( Node->iFront != INDEX_NONE ) CleanupNodes( Model, Node->iFront, iNode );
	if( Node->iBack  != INDEX_NONE ) CleanupNodes( Model, Node->iBack , iNode );
	if( Node->iPlane != INDEX_NONE ) CleanupNodes( Model, Node->iPlane, iNode );

	// The calls above may have moved the array.
	Node = &Model->Nodes(iNode);

	if( Node->NumVertices==0 && Node->iPlane!=INDEX_NONE )
	{
		Model->Nodes.ModifyItem( Node->iPlane );
		FBspNode* PlaneNode = &Model->Nodes( Node->iPlane );

		// The coplanar takes over our children, swapped if it faces the
		// other way.
		if( (Node->Plane | PlaneNode->Plane) >= 0.0 )
		{
			PlaneNode->iFront  = Node->iFront;
			PlaneNode->iBack   = Node->iBack;
		}
		else
		{
			PlaneNode->iFront  = Node->iBack;
			PlaneNode->iBack   = Node->iFront;
		}

		if( iParent == INDEX_NONE )
		{
			// The root stays at index 0, so the coplanar is copied there.
			Model->Nodes.ModifyItem( iNode );
			*Node                  = *PlaneNode;
			PlaneNode->NumVertices = 0;
		}
		else
		{
			Model->Nodes.ModifyItem( iParent );
			FBspNode *ParentNode = &Model->Nodes(iParent);

			if      ( ParentNode->iFront == iNode ) ParentNode->iFront = Node->iPlane;
			else if ( ParentNode->iBack  == iNode ) ParentNode->iBack  = Node->iPlane;
			else if ( ParentNode->iPlane == iNode ) ParentNode->iPlane = Node->iPlane;
			else appErrorf( TEXT("CleanupNodes: Parent and child are unlinked") );
		}
	}
	else if( Node->NumVertices == 0 && ( Node->iFront==INDEX_NONE || Node->iBack==INDEX_NONE ) )
	{
		INT iReplacementNode;
		if     ( Node->iFront != INDEX_NONE ) iReplacementNode = Node->iFront;
		else if( Node->iBack  != INDEX_NONE ) iReplacementNode = Node->iBack;
		else                                  iReplacementNode = INDEX_NONE;

		if( iParent == INDEX_NONE )
		{
			if( iReplacementNode == INDEX_NONE )
			{
				Model->Nodes.Empty();
			}
			else
			{
				Model->Nodes.ModifyItem( iNode );
				*Node = Model->Nodes(iReplacementNode);
			}
		}
		else
		{
			FBspNode *ParentNode = &Model->Nodes(iParent);
			Model->Nodes.ModifyItem( iParent );

			if     ( ParentNode->iFront == iNode ) ParentNode->iFront = iReplacementNode;
			else if( ParentNode->iBack  == iNode ) ParentNode->iBack  = iReplacementNode;
			else if( ParentNode->iPlane == iNode ) ParentNode->iPlane = iReplacementNode;
			else appErrorf( TEXT("CleanupNodes: Parent and child are unlinked") );
		}
	}
}

// FUNCTION: EDITOR 0x1024C880
void UEditorEngine::bspCleanup( UModel *Model )
{
	guard(UEditorEngine::bspCleanup);
	if( Model->Nodes.Num() > 0 )
		CleanupNodes( Model, 0, INDEX_NONE );
	unguard;
}

/*-----------------------------------------------------------------------------
	What each CSG operation does with the filtered pieces.
-----------------------------------------------------------------------------*/

// Adding, brush through world: keep what lands outside the world's solid.
// FUNCTION: EDITOR 0x1024C940
void AddBrushToWorldFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter, ENodePlace ENodePlace )
{
	guard(AddBrushToWorldFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
			GEditor->bspAddNode (Model,iNode,ENodePlace,NF_IsNew,EdPoly);
			break;
		case F_COSPATIAL_FACING_OUT:
			if( !(EdPoly->PolyFlags & PF_Semisolid) )
				GEditor->bspAddNode (Model,iNode,ENodePlace,NF_IsNew,EdPoly);
			break;
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
		case F_COSPATIAL_FACING_IN:
			break;
	}
	unguard;
}

// Adding, world through brush: what falls inside the brush goes, and a cut
// world polygon is replaced by its outside pieces.
// FUNCTION: EDITOR 0x1024CA30
void AddWorldToBrushFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter, ENodePlace ENodePlace )
{
	guard(AddWorldToBrushFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
			if( EdPoly->PolyFlags & PF_EdCut )
				GEditor->bspAddNode( GModel, GLastCoplanar, NODE_Plane, NF_IsNew, EdPoly );
			break;
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
		case F_COSPATIAL_FACING_IN:
		case F_COSPATIAL_FACING_OUT:
			GDiscarded++;
			if( GModel->Nodes(GNode).NumVertices )
			{
				GModel->Nodes.ModifyItem( GNode );
				GModel->Nodes(GNode).NumVertices = 0;
			}
			break;
	}
	unguard;
}

// Subtracting, brush through world: what lands inside the solid is added,
// turned round.
// FUNCTION: EDITOR 0x1024CBC0
void SubtractBrushFromWorldFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter, ENodePlace ENodePlace )
{
	guard(SubtractBrushFromWorldFunc);
	switch (Filter)
	{
		case F_OUTSIDE:
		case F_COSPATIAL_FACING_OUT:
		case F_COSPATIAL_FACING_IN:
		case F_COPLANAR_OUTSIDE:
			break;
		case F_COPLANAR_INSIDE:
		case F_INSIDE:
			EdPoly->Reverse();
			GEditor->bspAddNode (Model,iNode,ENodePlace,NF_IsNew,EdPoly);
			EdPoly->Reverse();
			break;
	}
	unguard;
}

// Subtracting, world through brush: as for adding, but cospatial pieces
// facing in are kept and those facing out go.
// FUNCTION: EDITOR 0x1024CCA0
void SubtractWorldToBrushFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter, ENodePlace ENodePlace )
{
	guard(SubtractWorldToBrushFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
		case F_COSPATIAL_FACING_IN:
			if( EdPoly->PolyFlags & PF_EdCut )
				GEditor->bspAddNode( GModel, GLastCoplanar, NODE_Plane, NF_IsNew, EdPoly );
			break;
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
		case F_COSPATIAL_FACING_OUT:
			GDiscarded++;
			if( GModel->Nodes(GNode).NumVertices )
			{
				GModel->Nodes.ModifyItem( GNode );
				GModel->Nodes(GNode).NumVertices = 0;
			}
			break;
	}
	unguard;
}

// Intersecting, brush through world: keep the brush inside the solid.
// FUNCTION: EDITOR 0x1024CE30
void IntersectBrushWithWorldFunc( UModel* Model, INT iNode, FPoly *EdPoly,
	EPolyNodeFilter Filter,ENodePlace ENodePlace )
{
	guard(IntersectBrushWithWorldFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
		case F_COSPATIAL_FACING_IN:
		case F_COSPATIAL_FACING_OUT:
			break;
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
			if( EdPoly->Fix()>=3 )
				new(GModel->Polys->Element)FPoly(*EdPoly);
			break;
	}
	unguard;
}

// Intersecting, world through brush: keep the world inside the brush.
// FUNCTION: EDITOR 0x1024CF90
void IntersectWorldWithBrushFunc( UModel *Model, INT iNode, FPoly *EdPoly,
	EPolyNodeFilter Filter,ENodePlace ENodePlace )
{
	guard(IntersectWorldWithBrushFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
		case F_COSPATIAL_FACING_IN:
			break;
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
		case F_COSPATIAL_FACING_OUT:
			if( EdPoly->Fix() >= 3 )
				new(GModel->Polys->Element)FPoly(*EdPoly);
			break;
	}
	unguard;
}

// Deintersecting, brush through world: keep the brush outside the solid.
// FUNCTION: EDITOR 0x1024D0F0
void DeIntersectBrushWithWorldFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter,ENodePlace ENodePlace )
{
	guard(DeIntersectBrushWithWorldFunc);
	switch( Filter )
	{
		case F_INSIDE:
		case F_COPLANAR_INSIDE:
		case F_COSPATIAL_FACING_OUT:
		case F_COSPATIAL_FACING_IN:
			break;
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
			if( EdPoly->Fix()>=3 )
				new(GModel->Polys->Element)FPoly(*EdPoly);
			break;
	}
	unguard;
}

// Deintersecting, world through brush: keep the world inside the brush,
// turned round.
// FUNCTION: EDITOR 0x1024D250
void DeIntersectWorldWithBrushFunc( UModel* Model, INT iNode, FPoly* EdPoly,
	EPolyNodeFilter Filter,ENodePlace ENodePlace )
{
	guard(DeIntersectWorldWithBrushFunc);
	switch( Filter )
	{
		case F_OUTSIDE:
		case F_COPLANAR_OUTSIDE:
		case F_COSPATIAL_FACING_OUT:
			break;
		case F_COPLANAR_INSIDE:
		case F_INSIDE:
		case F_COSPATIAL_FACING_IN:
			if( EdPoly->Fix() >= 3 )
			{
				EdPoly->Reverse();
				new(GModel->Polys->Element)FPoly(*EdPoly);
				EdPoly->Reverse();
			}
			break;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Filtering a polygon through a BSP.
-----------------------------------------------------------------------------*/

// A piece has reached a leaf. A piece of a coplanar polygon is only
// classified once it has been through both sides of its node: the front
// result is kept and the piece filtered on through the back.
// FUNCTION: EDITOR 0x1024D3D0
void FilterLeaf
(
	BSP_FILTER_FUNC	FilterFunc,
	UModel*			Model,
	INT				iNode,
	FPoly*			EdPoly,
	FCoplanarInfo	CoplanarInfo,
	INT				LeafOutside,
	ENodePlace		ENodePlace
)
{
	guard(FilterLeaf);
	EPolyNodeFilter FilterType;

	if( CoplanarInfo.iOriginalNode == INDEX_NONE )
	{
		FilterType = LeafOutside ? F_OUTSIDE : F_INSIDE;
		FilterFunc( Model, iNode, EdPoly, FilterType, ENodePlace );
	}
	else if( CoplanarInfo.ProcessingBack )
	{
		DoneFilteringBack:
		if      ((!LeafOutside) && (!CoplanarInfo.FrontLeafOutside)) FilterType = F_COPLANAR_INSIDE;
		else if (( LeafOutside) && ( CoplanarInfo.FrontLeafOutside)) FilterType = F_COPLANAR_OUTSIDE;
		else if ((!LeafOutside) && ( CoplanarInfo.FrontLeafOutside)) FilterType = F_COSPATIAL_FACING_OUT;
		else                                                          FilterType = F_COSPATIAL_FACING_IN;
		FilterFunc( Model, CoplanarInfo.iOriginalNode, EdPoly, FilterType, NODE_Plane );
	}
	else
	{
		CoplanarInfo.FrontLeafOutside = LeafOutside;

		if( CoplanarInfo.iBackNode == INDEX_NONE )
		{
			// Nothing behind: the back is a leaf of the node's own kind.
			LeafOutside = CoplanarInfo.BackNodeOutside;
			goto DoneFilteringBack;
		}
		else
		{
			CoplanarInfo.ProcessingBack=1;
			FilterEdPoly( FilterFunc, Model, CoplanarInfo.iBackNode, EdPoly,CoplanarInfo, CoplanarInfo.BackNodeOutside );
		}
	}
	unguard;
}

// Sends EdPoly down the tree from iNode, cutting it where a node's plane
// crosses it, and hands each piece that reaches a leaf to FilterLeaf.
// Outside says whether the region reached so far is outside the solid.
// FUNCTION: EDITOR 0x1024D580
void FilterEdPoly
(
	BSP_FILTER_FUNC	FilterFunc,
	UModel*			Model,
	INT				iNode,
	FPoly*			EdPoly,
	FCoplanarInfo	CoplanarInfo,
	INT				Outside
)
{
	guard(FilterEdPoly);

	INT	SplitResult,iOurFront,iOurBack;
	INT	NewFrontOutside,NewBackOutside;

	FilterLoop:
	if( EdPoly->NumVertices >= FPoly::VERTEX_THRESHOLD )
	{
		// Too many sides to cut safely: filter half separately.
		FPoly Temp;
		EdPoly->SplitInHalf(&Temp);
		FilterEdPoly( FilterFunc, Model, iNode, &Temp, CoplanarInfo, Outside );
	}

	FPoly TempFrontEdPoly,TempBackEdPoly;
	SplitResult = EdPoly->SplitWithPlane
	(
		Model->Points (Model->Surfs(Model->Nodes(iNode).iSurf).pBase),
		Model->Vectors(Model->Surfs(Model->Nodes(iNode).iSurf).vNormal),
		&TempFrontEdPoly,
		&TempBackEdPoly,
		0
	);

	if( SplitResult == SP_Front )
	{
		Front:

		FBspNode *Node = &Model->Nodes(iNode);
		Outside        = Outside || Node->IsCsg();

		if( Node->iFront == INDEX_NONE )
		{
			FilterLeaf(FilterFunc,Model,iNode,EdPoly,CoplanarInfo,Outside,NODE_Front);
		}
		else
		{
			iNode = Node->iFront;
			goto FilterLoop;
		}
	}
	else if( SplitResult == SP_Back )
	{
		FBspNode *Node = &Model->Nodes(iNode);
		Outside        = Outside && !Node->IsCsg();

		if( Node->iBack == INDEX_NONE )
		{
			FilterLeaf( FilterFunc, Model, iNode, EdPoly, CoplanarInfo, Outside, NODE_Back );
		}
		else
		{
			iNode=Node->iBack;
			goto FilterLoop;
		}
	}
	else if( SplitResult == SP_Coplanar )
	{
		if( CoplanarInfo.iOriginalNode != INDEX_NONE )
		{
			// A piece cut off a coplanar polygon can land within the
			// coplanar threshold of a deeper node; treat it as in front.
			GErrors++;
			debugf( NAME_Warning, TEXT("FilterEdPoly: Encountered out-of-place coplanar") );
			goto Front;
		}
		CoplanarInfo.iOriginalNode        = iNode;
		CoplanarInfo.iBackNode            = INDEX_NONE;
		CoplanarInfo.ProcessingBack       = 0;
		CoplanarInfo.BackNodeOutside      = Outside;
		NewFrontOutside                   = Outside;

		// Which of the node's children is on our front depends on whether
		// we face the same way as the node.
		if( (Model->Nodes(iNode).Plane | EdPoly->Normal) >= 0.0 )
		{
			iOurFront = Model->Nodes(iNode).iFront;
			iOurBack  = Model->Nodes(iNode).iBack;

			if( Model->Nodes(iNode).IsCsg() )
			{
				CoplanarInfo.BackNodeOutside = 0;
				NewFrontOutside              = 1;
			}
		}
		else
		{
			iOurFront = Model->Nodes(iNode).iBack;
			iOurBack  = Model->Nodes(iNode).iFront;

			if( Model->Nodes(iNode).IsCsg() )
			{
				CoplanarInfo.BackNodeOutside = 1;
				NewFrontOutside              = 0;
			}
		}

		if ((iOurFront==INDEX_NONE)&&(iOurBack==INDEX_NONE))
		{
			CoplanarInfo.ProcessingBack		= 1;
			CoplanarInfo.FrontLeafOutside	= NewFrontOutside;
			FilterLeaf
			(
				FilterFunc,
				Model,
				iNode,
				EdPoly,
				CoplanarInfo,
				CoplanarInfo.BackNodeOutside,
				NODE_Plane
			);
		}
		else if( iOurFront==INDEX_NONE && iOurBack!=INDEX_NONE )
		{
			CoplanarInfo.ProcessingBack		= 1;
			CoplanarInfo.iBackNode			= iOurBack;
			CoplanarInfo.FrontLeafOutside	= NewFrontOutside;

			iNode   = iOurBack;
			Outside = CoplanarInfo.BackNodeOutside;
			goto FilterLoop;
		}
		else
		{
			// The front first; FilterLeaf then sends the piece on through
			// iOurBack, if there is one.
			CoplanarInfo.ProcessingBack = 0;
			CoplanarInfo.iBackNode = iOurBack;

			iNode   = iOurFront;
			Outside = NewFrontOutside;
			goto FilterLoop;
		}
	}
	else if( SplitResult == SP_Split )
	{
		if( Model->Nodes(iNode).IsCsg() )
		{
			NewFrontOutside = 1;
			NewBackOutside  = 0;
		}
		else
		{
			NewFrontOutside = Outside;
			NewBackOutside  = Outside;
		}

		if( Model->Nodes(iNode).iFront==INDEX_NONE )
		{
			FilterLeaf
			(
				FilterFunc,
				Model,
				iNode,
				&TempFrontEdPoly,
				CoplanarInfo,
				NewFrontOutside,
				NODE_Front
			);
		}
		else
		{
			FilterEdPoly
			(
				FilterFunc,
				Model,
				Model->Nodes(iNode).iFront,
				&TempFrontEdPoly,
				CoplanarInfo,
				NewFrontOutside
			);
		}

		if( Model->Nodes(iNode).iBack==INDEX_NONE )
		{
			FilterLeaf
			(
				FilterFunc,
				Model,
				iNode,
				&TempBackEdPoly,
				CoplanarInfo,
				NewBackOutside,
				NODE_Back
			);
		}
		else
		{
			FilterEdPoly
			(
				FilterFunc,
				Model,
				Model->Nodes(iNode).iBack,
				&TempBackEdPoly,
				CoplanarInfo,
				NewBackOutside
			);
		}
	}
	unguard;
}

// Filters EdPoly through the whole of Model's tree; an empty tree is one
// leaf.
// FUNCTION: EDITOR 0x1024DAD0
void BspFilterFPoly( BSP_FILTER_FUNC FilterFunc, UModel *Model, FPoly *EdPoly )
{
	guard(BspFilterFPoly);

	FCoplanarInfo StartingCoplanarInfo;
	StartingCoplanarInfo.iOriginalNode = INDEX_NONE;
	if( Model->Nodes.Num() == 0 )
	{
		FilterFunc( Model, 0, EdPoly, Model->RootOutside ? F_OUTSIDE : F_INSIDE, NODE_Root );
	}
	else
	{
		FilterEdPoly( FilterFunc, Model, 0, EdPoly, StartingCoplanarInfo, Model->RootOutside );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Nodes as polygons.
-----------------------------------------------------------------------------*/

// Fills EdPoly from a node and its surface. Returns its vertex count, 0
// when the node has fewer than three.
// FUNCTION: EDITOR 0x1024DBF0
int UEditorEngine::bspNodeToFPoly
(
	UModel*	Model,
	INT		iNode,
	FPoly*	EdPoly
)
{
	guard(UEditorEngine::bspNodeToFPoly);
	FPoly		MasterEdPoly;
	BYTE		i,j,n,prev;

	FBspNode &Node     	= Model->Nodes(iNode);
	FBspSurf &Poly     	= Model->Surfs(Node.iSurf);
	FVert	 *VertPool	= &Model->Verts( Node.iVertPool );

	EdPoly->Base		= Model->Points (Poly.pBase);
	EdPoly->Normal		= Model->Vectors(Poly.vNormal);

	EdPoly->PolyFlags	= Poly.PolyFlags & ~(PF_EdCut | PF_EdProcessed | PF_Selected | PF_Memorized);
	EdPoly->iLink		= Node.iSurf;
	EdPoly->Texture		= Poly.Texture;

	EdPoly->Actor		= Poly.Actor;
	EdPoly->iBrushPoly	= Poly.iBrushPoly;

	EdPoly->PanU		= Poly.PanU;
	EdPoly->PanV		= Poly.PanV;

	if( polyFindMaster(Model,Node.iSurf,MasterEdPoly) )
		EdPoly->ItemName  = MasterEdPoly.ItemName;
	else
		EdPoly->ItemName  = NAME_None;

	EdPoly->TextureU = Model->Vectors(Poly.vTextureU);
	EdPoly->TextureV = Model->Vectors(Poly.vTextureV);

	n = Node.NumVertices;
	i=0; j=0; prev=n-1;

	for( i=0; i<n; i++ )
	{
		EdPoly->Vertex[j] = Model->Points(VertPool[i].pVertex);
		prev = i;
		j++;
	}
	if (j>=3) EdPoly->NumVertices=j;
	else      EdPoly->NumVertices=0;

	// Removing T-joints leaves points on straight sides.
	EdPoly->RemoveColinears();

	return EdPoly->NumVertices;
	unguard;
}

/*-----------------------------------------------------------------------------
	World through brush.
-----------------------------------------------------------------------------*/

// Filters each world polygon from iNode down through the brush's tree,
// skipping the nodes the operation has just added and (with BrushSphere)
// the branches the brush cannot reach.
// FUNCTION: EDITOR 0x1024DEF0
void FilterWorldThroughBrush
(
	UModel*		Model,
	UModel*		Brush,
	ECsgOper	CSGOper,
	INT			iNode,
	FSphere*	BrushSphere
)
{
	guard(FilterWorldThroughBrush);

	while( iNode != INDEX_NONE )
	{
		INT iSurf = Model->Nodes(iNode).iSurf;

		// Everything under a new node is new.
		if( Model->Nodes(iNode).NodeFlags & NF_IsNew )
			return;

		int DoFront = 1, DoBack = 1;
		if( BrushSphere )
		{
			FLOAT Dist = Model->Nodes(iNode).Plane.PlaneDot( *BrushSphere );
			DoFront    = (Dist >= -BrushSphere->W);
			DoBack     = (Dist <= +BrushSphere->W);
		}

		FPoly TempEdPoly;
		if( DoFront && DoBack && (GEditor->bspNodeToFPoly(Model,iNode,&TempEdPoly)>0) )
		{
			TempEdPoly.Actor      = Model->Surfs(iSurf).Actor;
			TempEdPoly.iBrushPoly = Model->Surfs(iSurf).iBrushPoly;

			if( CSGOper==CSG_Add || CSGOper==CSG_Subtract )
			{
				GNode       = iNode;
				GModel		= Model;
				GDiscarded  = 0;
				GNumNodes	= Model->Nodes.Num();

				GLastCoplanar = iNode;
				while( Model->Nodes(GLastCoplanar).iPlane != INDEX_NONE )
					GLastCoplanar = Model->Nodes(GLastCoplanar).iPlane;

				BspFilterFPoly
				(
					CSGOper==CSG_Add ? AddWorldToBrushFunc : SubtractWorldToBrushFunc,
					Brush,
					&TempEdPoly
				);

				if( GDiscarded == 0 )
				{
					// Untouched: undo the pieces that were added.
					Model->Nodes(GLastCoplanar).iPlane = INDEX_NONE;
					Model->Nodes.Remove( GNumNodes, Model->Nodes.Num()-GNumNodes );
				}
				else
				{
					// The original is replaced by its pieces.
					if( GModel->Nodes(GNode).NumVertices )
					{
						GModel->Nodes.ModifyItem( GNode );
						GModel->Nodes(GNode).NumVertices = 0;
					}
				}
			}
			else if( CSGOper == CSG_Intersect )
			{
				BspFilterFPoly( IntersectWorldWithBrushFunc, Brush, &TempEdPoly );
			}
			else if( CSGOper == CSG_Deintersect )
			{
				BspFilterFPoly( DeIntersectWorldWithBrushFunc, Brush, &TempEdPoly );
			}
		}

		if( DoFront && (Model->Nodes(iNode).iFront != INDEX_NONE)) FilterWorldThroughBrush
		(
			Model,
			Brush,
			CSGOper,
			Model->Nodes(iNode).iFront,
			BrushSphere
		);
		if( DoBack && (Model->Nodes(iNode).iBack != INDEX_NONE) ) FilterWorldThroughBrush
		(
			Model,
			Brush,
			CSGOper,
			Model->Nodes(iNode).iBack,
			BrushSphere
		);
		iNode = Model->Nodes(iNode).iPlane;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	CSG.
-----------------------------------------------------------------------------*/

// Applies the brush to the world model. Adding and subtracting change the
// world's BSP; intersecting and deintersecting replace the brush's polygons
// with the result. Returns 1 plus the number of problems met.
// FUNCTION: EDITOR 0x1024E330
int UEditorEngine::bspBrushCSG
(
	ABrush*		Actor,
	UModel*		Model,
	DWORD		PolyFlags,
	ECsgOper	CSGOper,
	INT			BuildBounds
)
{
	guard(UEditorEngine::bspBrushCSG);
	DWORD NotPolyFlags = 0;
	INT NumPolysFromBrush=0,i,j,ReallyBig;
	TCHAR* Descr;
	UModel* Brush = Actor->Brush;

	GErrors = 0;

	if( !Brush )
		return 0;

	// Only adding may make non-solid and semisolid geometry.
	if( CSGOper != CSG_Add )
		NotPolyFlags |= (PF_Semisolid | PF_NotSolid);

	Model->Modify();
	if( CSGOper==CSG_Subtract )
		Model->NumZones = 0;
	Actor->Modify();
	Brush->Modify();

	TempModel->EmptyModel(1,1);

	// A negative orientation means the scaling mirrors the brush.
	FModelCoords Coords, Uncoords;
	FLOAT Orientation = Actor->BuildCoords( &Coords, &Uncoords );

	ReallyBig = (Brush->Polys->Element.Num() > 200);
	if( ReallyBig )
	{
		switch( CSGOper )
		{
			case CSG_Add:			Descr = TEXT("Adding brush to world"); break;
			case CSG_Subtract:		Descr = TEXT("Subtracting brush from world"); break;
			case CSG_Intersect:		Descr = TEXT("Intersecting brush with world"); break;
			case CSG_Deintersect:	Descr = TEXT("Deintersecting brush with world"); break;
			default:				Descr = TEXT("Performing CSG operation"); break;
		}
		GWarn->BeginSlowTask( Descr, 1, 0 );
	}

	// The brush's polygons, in world space, go to the temporary model.
	if( ReallyBig ) GWarn->StatusUpdatef(0,0,TEXT("%s"),TEXT("Transforming"));
	for( i=0; i<Brush->Polys->Element.Num(); i++ )
	{
		if( !Brush->Polys->Element(i).Texture )
			Brush->Polys->Element(i).Texture = CurrentTexture;

		FPoly DestEdPoly = Brush->Polys->Element(i);
#line 1817
		check(Brush->Polys->Element(i).iLink<Brush->Polys->Element.Num());

		DestEdPoly.Actor       = Actor;
		DestEdPoly.iBrushPoly  = i;
		DestEdPoly.PolyFlags = (DestEdPoly.PolyFlags | PolyFlags) & ~NotPolyFlags;
		if( DestEdPoly.iLink==INDEX_NONE )
			DestEdPoly.iLink = i;

		DestEdPoly.Transform( Coords, Actor->PrePivot, Actor->Location, Orientation );

		// Put the base back on the plane.
		FLOAT Error = (DestEdPoly.Vertex[0] - DestEdPoly.Base) | DestEdPoly.Normal;
		if( Abs(Error) > 0.0001 )
			DestEdPoly.Base += Error * DestEdPoly.Normal;

		new(TempModel->Polys->Element)FPoly( DestEdPoly );
	}
	if( ReallyBig ) GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Filtering brush") );

	if( CSGOper==CSG_Intersect || CSGOper==CSG_Deintersect )
	{
		// The brush is rebuilt from the pieces that are kept.
		Brush->EmptyModel(1,1);
		for( i=0; i<TempModel->Polys->Element.Num(); i++ )
		{
			FPoly EdPoly = TempModel->Polys->Element(i);
			GModel = Brush;
			BspFilterFPoly( CSGOper==CSG_Intersect ? IntersectBrushWithWorldFunc : DeIntersectBrushWithWorldFunc, Model,  &EdPoly );
		}
		NumPolysFromBrush = Brush->Polys->Element.Num();
	}
	else
	{
		for( i=0; i<Brush->Polys->Element.Num(); i++ )
		{
			FPoly EdPoly = TempModel->Polys->Element(i);

			// Uncut so far. The first polygon of each linked set gets a new
			// surface when it is added; the others share it.
			EdPoly.PolyFlags &= ~(PF_EdCut);
			if( EdPoly.iLink == i )
			{
				EdPoly.iLink = TempModel->Polys->Element(i).iLink = Model->Surfs.Num();
			}
			else
			{
				EdPoly.iLink = TempModel->Polys->Element(EdPoly.iLink).iLink;
			}

			BspFilterFPoly( CSGOper==CSG_Add ? AddBrushToWorldFunc : SubtractBrushFromWorldFunc, Model, &EdPoly );
		}
	}
	if( Model->Nodes.Num() && !(PolyFlags & (PF_NotSolid | PF_Semisolid)) )
	{
		// A quick BSP of the brush gives the planes to cut the world with.
		if( ReallyBig ) GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Building Bsp") );

		bspBuild( TempModel, BSP_Lame, 0, 1, 0 );

		if( ReallyBig ) GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Filtering world") );
		GModel = Brush;
		TempModel->BuildBound();

		TempModel->BuildBound();
		FilterWorldThroughBrush( Model, TempModel, CSGOper, 0, &TempModel->BoundingSphere );
	}
	if( CSGOper==CSG_Intersect || CSGOper==CSG_Deintersect )
	{
		if( ReallyBig ) GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Adjusting brush") );

		// Link each polygon from the brush to the first earlier one with
		// the same surface...
		for( i=NumPolysFromBrush-1; i>=0; i-- )
		{
			FPoly *DestEdPoly = &Brush->Polys->Element(i);
			for( j=0; j<i; j++ )
			{
				if( DestEdPoly->iLink == Brush->Polys->Element(j).iLink )
				{
					DestEdPoly->iLink = j;
					break;
				}
			}
			if( j >= i ) DestEdPoly->iLink = i;
		}

		// ...and likewise among those from the world.
		for( i=Brush->Polys->Element.Num()-1; i>=NumPolysFromBrush; i-- )
		{
			FPoly *DestEdPoly = &Brush->Polys->Element(i);
			for( j=NumPolysFromBrush; j<i; j++ )
			{
				if( DestEdPoly->iLink == Brush->Polys->Element(j).iLink )
				{
					DestEdPoly->iLink = j;
					break;
				}
			}
			if( j >= i ) DestEdPoly->iLink = i;
		}
		Brush->Linked = 1;

		// Back into the brush's own space.
		for( i=0; i<Brush->Polys->Element.Num(); i++ )
		{
			FPoly *DestEdPoly = &Brush->Polys->Element(i);
			DestEdPoly->Transform( Uncoords, Actor->Location, Actor->PrePivot, Orientation );
			DestEdPoly->Fix();
			DestEdPoly->Actor		= NULL;
			DestEdPoly->iBrushPoly	= i;
		}
	}

	if( CSGOper==CSG_Add || CSGOper==CSG_Subtract )
	{
		bspCleanup( Model );
		if( BuildBounds )
			bspBuildBounds( Model );
	}

	TempModel->EmptyModel(1,1);

	if( CSGOper==CSG_Intersect || CSGOper==CSG_Deintersect )
	{
		if( ReallyBig )
			GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Merging") );
		bspMergeCoplanars( Brush, 1, 0 );
	}
	if( ReallyBig )
		GWarn->EndSlowTask();

	return 1 + GErrors;
	unguard;
}

/*-----------------------------------------------------------------------------
	BSP statistics.
-----------------------------------------------------------------------------*/

// Adds the counts for iNode and everything under it. IsFront says which
// side of its parent the node is on; Depth is 0 at the root.
// FUNCTION: EDITOR 0x1024ECC0
void CalcBspNodeStats( UModel *Model, INT iNode, FBspStats *Stats, int IsFront, int Depth )
{
	FBspNode* Node = &Model->Nodes(iNode);
	INT       i;

	Stats->DepthCount++;
	if( Depth > Stats->MaxDepth )
		Stats->MaxDepth = Depth;

	if( (Node->iFront==INDEX_NONE) && (Node->iBack==INDEX_NONE) )
	{
		if     ( (Depth>0) && (IsFront==1) ) Stats->FrontLeaves++;
		else if( (Depth>0) && (IsFront==0) ) Stats->BackLeaves++;
		Stats->Leaves++;
	}
	else if( Node->iBack==INDEX_NONE )
	{
		Stats->Fronts++;
		CalcBspNodeStats( Model, Node->iFront, Stats, 1, Depth+1 );
	}
	else if( Node->iFront==INDEX_NONE )
	{
		Stats->Backs++;
		CalcBspNodeStats( Model, Node->iBack, Stats, 0, Depth+1 );
	}
	else
	{
		Stats->Branches++;
		CalcBspNodeStats( Model, Node->iFront, Stats, 1, Depth+1 );
		CalcBspNodeStats( Model, Node->iBack,  Stats, 0, Depth+1 );
	}

	i = Node->iPlane;
	while( i!=INDEX_NONE )
	{
		Stats->Coplanars++;
		i = Model->Nodes(i).iPlane;
	}
}

// FUNCTION: EDITOR 0x1024EE00
void BspCalcStats( UModel *Model, FBspStats *Stats )
{
	guard(BspCalcStats);

	Stats->Polys       = Model->Surfs.Num();
	Stats->Nodes       = Model->Nodes.Num();
	Stats->MaxDepth    = 0;
	Stats->AvgDepth    = 0;
	Stats->Branches    = 0;
	Stats->Coplanars   = 0;
	Stats->Fronts      = 0;
	Stats->Backs       = 0;
	Stats->Leaves      = 0;
	Stats->FrontLeaves = 0;
	Stats->BackLeaves  = 0;
	Stats->DepthCount  = 0L;

	if( Model->Nodes.Num()>0 )
		CalcBspNodeStats( Model, 0, Stats, 1, 0 );

	if( Stats->Leaves>0 )
		Stats->AvgDepth = Stats->DepthCount/Stats->Leaves;

	unguard;
}

/*-----------------------------------------------------------------------------
	The Bsp topic.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("Bsp"),BspTopicHandler);

// Asking for POLYS recounts everything; the other items give the counts
// from then.
// FUNCTION: EDITOR 0x1024EF20
void BspTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(BspTopicHandler::Get);

	if( appStricmp(Item,TEXT("POLYS"))==0 )
		BspCalcStats(Level->Model,&GBspStats);

	if     ( appStricmp(Item,TEXT("Polys"       ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Polys );
	else if( appStricmp(Item,TEXT("Nodes"       ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Nodes );
	else if( appStricmp(Item,TEXT("MaxDepth"    ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.MaxDepth );
	else if( appStricmp(Item,TEXT("AvgDepth"    ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.AvgDepth );
	else if( appStricmp(Item,TEXT("Branches"    ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Branches );
	else if( appStricmp(Item,TEXT("Coplanars"   ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Coplanars );
	else if( appStricmp(Item,TEXT("Fronts"      ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Fronts );
	else if( appStricmp(Item,TEXT("Backs"       ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Backs );
	else if( appStricmp(Item,TEXT("Leaves"      ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.Leaves );
	else if( appStricmp(Item,TEXT("FrontLeaves" ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.FrontLeaves );
	else if( appStricmp(Item,TEXT("BackLeaves"  ))==0 ) Ar.Logf( TEXT("%i"), GBspStats.BackLeaves );

	unguard;
}
// FUNCTION: EDITOR 0x1024F1C0
void BspTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{
	guard(BspTopicHandler::Set);
	unguard;
}

/*-----------------------------------------------------------------------------
	Which nodes use each point.
-----------------------------------------------------------------------------*/

// One use of a point: vertex nVertex of node iNode.
class FPointVert
{
public:
	INT			iNode;
	INT			nVertex;
	FPointVert*	Next;
};

// For every point of a model, the list of node vertices at it; kept on
// GMem.
class FPointVertList
{
public:
	UModel*			Model;
	FPointVert**	Index;
	FMemMark		Mark;

	void Alloc( UModel *ThisModel )
	{
		guard(FPointVertList::Alloc);
		Mark  = FMemMark(GMem);
		Model = ThisModel;
		Index = new(GMem,MEM_Zeroed,Model->Points.Num())FPointVert*;
		unguard;
	}

	void Free()
	{
		guard(FPointVertList::Free);
		Mark.Pop();
		unguard;
	}

	// Puts each of the node's vertices at the head of its point's list.
	void AddNode( INT iNode )
	{
		guard(FPointVertList::AddNode);

		FBspNode&	Node		= Model->Nodes(iNode);
		FVert*		VertPool	= &Model->Verts(Node.iVertPool);

		for( INT i=0; i < Node.NumVertices; i++ )
		{
			INT pVertex = VertPool[i].pVertex;

			FPointVert *PointVert	= new(GMem)FPointVert;
			PointVert->iNode		= iNode;
			PointVert->nVertex		= i;
			PointVert->Next			= Index[pVertex];

			Index[pVertex]			= PointVert;
		}
		unguard;
	}

	void AddAllNodes()
	{
		guard(FPointVertList::AddAllNodes);

		for( INT iNode=0; iNode < Model->Nodes.Num(); iNode++ )
			AddNode( iNode );

		unguard;
	}

	// Unlinks the node's entries from its points' lists; each point must
	// have at least one.
	void RemoveNode( INT iNode )
	{
		guard(FPointVertList::RemoveNode);

		FBspNode&	Node		= Model->Nodes(iNode);
		FVert*		VertPool	= &Model->Verts(Node.iVertPool);

		int Count=0;
		for( INT i = 0; i < Node.NumVertices; i++ )
		{
			INT pVertex = VertPool[i].pVertex;

			for( FPointVert **PrevLink = &Index[pVertex]; *PrevLink; PrevLink=&(*PrevLink)->Next )
			{
				if( (*PrevLink)->iNode == iNode )
				{
					*PrevLink = (*PrevLink)->Next;
					Count++;

					if( *PrevLink == NULL )
						break;
				}
			}
#line 2204
			check(Count>=1);
		}
		unguard;
	}
};

/*-----------------------------------------------------------------------------
	Removing T-joints.
-----------------------------------------------------------------------------*/

// Inserts point pVertex into iNode before vertex VertexNumber (which may be
// the vertex count, for the end). The node gets a new vertex pool. Keeps
// PointVerts up to date when there is one. A node with no room left is
// left alone.
// FUNCTION: EDITOR 0x1024F1E0
void AddPointToNode
(
	UModel*			Model,
	FPointVertList*	PointVerts,
	INT				iNode,
	INT				VertexNumber,
	INT				pVertex
)
{
	guard(AddPointToNode);

	FBspNode &Node = Model->Nodes(iNode);
	if( (Node.NumVertices+1) >= FBspNode::MAX_NODE_VERTICES )
	{
		debugf( NAME_Warning, TEXT("Node side limit reached") );
		return;
	}

	// Vertex numbers are about to change.
	if( PointVerts )
		PointVerts->RemoveNode( iNode );

	INT iOldVert = Node.iVertPool;
	Node.iVertPool = Model->Verts.Add( Node.NumVertices+1 );

	for( INT i=0; i<Node.NumVertices; i++ )
	{
#line 2252
		check( Model->Verts(iOldVert + i).pVertex != pVertex );
	}

	for( i=0; i<VertexNumber; i++ )
		Model->Verts(Node.iVertPool + i) = Model->Verts(iOldVert + i);

	for( i=VertexNumber; i<Node.NumVertices; i++ )
		Model->Verts(Node.iVertPool + i + 1) = Model->Verts(iOldVert + i);

	Model->Verts(Node.iVertPool + VertexNumber).pVertex = pVertex;
	Model->Verts(Node.iVertPool + VertexNumber).iSide   = INDEX_NONE;

	Node.NumVertices++;

	if( PointVerts )
		PointVerts->AddNode( iNode );

	unguard;
}

// Adds point pVertex to the side of every polygon it lies on (within the
// thresholds) without being one of its vertices, searching the tree from
// iNode. Returns how many polygons got it.
// FUNCTION: EDITOR 0x1024F6E0
int DistributePoint
(
	UModel*			Model,
	FPointVertList*	PointVerts,
	INT				iNode,
	INT				pVertex
)
{
	guard(DistributePoint);
	INT Count = 0;

	FLOAT Dist = Model->Nodes(iNode).Plane.PlaneDot(Model->Points(pVertex));
	if( Dist < THRESH_OPTGEOM_COPLANAR )
	{
		if( Model->Nodes(iNode).iBack != INDEX_NONE )
			Count += DistributePoint( Model, PointVerts, Model->Nodes(iNode).iBack, pVertex );
	}
	if( Dist > -THRESH_OPTGEOM_COPLANAR )
	{
		if( Model->Nodes(iNode).iFront != INDEX_NONE )
			Count += DistributePoint( Model, PointVerts, Model->Nodes(iNode).iFront, pVertex );
	}
	if( Dist > -THRESH_OPTGEOM_COPLANAR && Dist < THRESH_OPTGEOM_COPLANAR )
	{
		// In the plane: try this node and each of its coplanars.
		for( iNode; iNode!=INDEX_NONE; iNode=Model->Nodes(iNode).iPlane )
		{
			FVert* VertPool = &Model->Verts(Model->Nodes(iNode).iVertPool);

			for( INT i=0; i<Model->Nodes(iNode).NumVertices; i++ )
				if( VertPool[i].pVertex == pVertex )
					break;
			if( i != Model->Nodes(iNode).NumVertices )
				continue;

			// The point must be on the inner side of every side, and on one
			// of them (between its ends).
			INT FoundSide       = -1;
			INT SkippedColinear = 0;
			INT SkippedInside   = 0;

			for( i=0; i<Model->Nodes(iNode).NumVertices; i++ )
			{
				INT j = (i>0) ? (i-1) : (Model->Nodes(iNode).NumVertices-1);

				// The normal of the plane through this side, square to the
				// polygon.
				FVector Side            = Model->Points(VertPool[i].pVertex) - Model->Points(VertPool[j].pVertex);
				FVector SidePlaneNormal = Side ^ Model->Nodes(iNode).Plane;
				FLOAT   SizeSquared     = SidePlaneNormal.SizeSquared();

				if( SizeSquared>Square(0.001) )
				{
					Dist = ((Model->Points(pVertex)-Model->Points(VertPool[i].pVertex)) | SidePlaneNormal)/appSqrt(SizeSquared);
					if( Dist >= THRESH_OPTGEOM_COSIDAL )
					{
						// Outside this side, so outside the polygon.
						break;
					}
					else if( Dist > -THRESH_OPTGEOM_COSIDAL )
					{
						// On the line; it must also be within the side,
						// judged from the side's middle.
						FVector MidPoint    = (Model->Points(VertPool[i].pVertex) + Model->Points(VertPool[j].pVertex))*0.5;
						FVector MidDistVect = Model->Points(pVertex) - MidPoint;
						if( MidDistVect.SizeSquared() <= Square(0.501)*Side.SizeSquared() )
							FoundSide = i;
						else
							SkippedColinear = 1;
					}
					else
					{
						SkippedInside = 1;
					}
				}
				else
				{
					// A side too short to have a direction.
					GErrors++;
				}
			}
			if( i==Model->Nodes(iNode).NumVertices && FoundSide>=0 )
			{
				AddPointToNode( Model, PointVerts, iNode, FoundSide, pVertex );
				Count++;
			}
			else if( SkippedColinear )
			{
				// In line with a side but beyond its end; harmless.
				GErrors++;
			}
			else if( SkippedInside )
			{
				// Within the polygon, not on its edge.
				GErrors++;
			}
		}
	}
	return Count;
	unguard;
}

// Makes all points within Dist of an earlier point use the earlier one,
// then drops repeated vertices from the nodes; nodes left with fewer than
// three vertices are emptied.
// FUNCTION: EDITOR 0x1024FBE0
void MergeNearPoints( UModel *Model, FLOAT Dist )
{
	guard(MergeNearPoints);
	FMemMark Mark(GMem);
	INT* PointRemap = new(GMem,Model->Points.Num())INT;
	INT Merged=0,Collapsed=0;

	for( INT i=0; i<Model->Points.Num(); i++ )
	{
		PointRemap[i] = i;
		FVector &Point = Model->Points(i);
		for( INT j=0; j<i; j++ )
		{
			FVector &TestPoint = Model->Points(j);
			if( (TestPoint - Point).SizeSquared() < Dist*Dist )
			{
				PointRemap[i] = j;
				Merged++;
				break;
			}
		}
	}

	for( i=0; i<Model->Verts.Num(); i++ )
		if( Model->Verts(i).pVertex>=0 && Model->Verts(i).pVertex<Model->Points.Num() )
			Model->Verts(i).pVertex = PointRemap[Model->Verts(i).pVertex];

	for( i=0; i<Model->Surfs.Num(); i++ )
		if( Model->Surfs(i).pBase>=0 && Model->Surfs(i).pBase<Model->Points.Num() )
			Model->Surfs(i).pBase = PointRemap[Model->Surfs(i).pBase];

	for( i=0; i<Model->Nodes.Num(); i++ )
	{
		FBspNode &Node = Model->Nodes(i);
		FVert *Pool = &Model->Verts(Node.iVertPool);

		int k=0;
		for( int j=0; j<Node.NumVertices; j++ )
		{
			FVert *A = &Pool[j];
			FVert *B = &Pool[j ? j-1 : Node.NumVertices-1];

			if( A->pVertex != B->pVertex )
				Pool[k++] = Pool[j];
		}
		Node.NumVertices = k>=3 ? k : 0;
		if( k < 3 )
			Collapsed++;
	}

	debugf( NAME_Log, TEXT("MergeNearPoints merged %i/%i, collapsed %i"), Merged, Model->Points.Num(), Collapsed );
	Mark.Pop();
	unguard;
}

// Removes T-joints by adding each vertex that is on only one polygon's side
// to the sides it lies on, then links the sides that polygons share.
// FUNCTION: EDITOR 0x1024FE90
void UEditorEngine::bspOptGeom( UModel *Model )
{
	guard(UEditorEngine::bspOptGeom);
	FPointVertList PointVerts;

	debugf( NAME_Log, TEXT("BspOptGeom begin") );

	if( GUndo )
		Trans->Reset( TEXT("Geometry optimization") );

	MergeNearPoints			(Model,0.25);
	bspRefresh				(Model,0);
	PointVerts.Alloc		(Model);
	PointVerts.AddAllNodes	();

	// The first four sides are kept for the renderer's clipping.
	Model->NumSharedSides = 4;

	for( INT i=0; i<Model->Verts.Num(); i++ )
		Model->Verts(i).iSide = INDEX_NONE;

	INT TeesFound = 0, Distributed = 0;

	// A side whose two points no other node shares ends in a T-joint (or is
	// on the outside); push both of its points through the tree.
	guard(1);
	for( INT iNode=0; iNode < Model->Nodes.Num(); iNode++ )
	{
		FBspNode &Node = Model->Nodes(iNode);

		for( BYTE ThisVert=0; ThisVert < Node.NumVertices; ThisVert++ )
		{
			BYTE PrevVert = (ThisVert>0) ? (ThisVert - 1) : (Node.NumVertices-1);

			for( FPointVert* PV1 = PointVerts.Index[Model->Verts(Node.iVertPool+ThisVert).pVertex]; PV1; PV1=PV1->Next )
				for( FPointVert* PV2 = PointVerts.Index[Model->Verts(Node.iVertPool+PrevVert).pVertex]; PV2; PV2=PV2->Next )
					if( PV1->iNode==PV2->iNode && PV1->iNode!=iNode )
						goto SkipIt;

			TeesFound++;
			Distributed = 0;
			Distributed += DistributePoint( Model, &PointVerts, 0, Model->Verts(Node.iVertPool+ThisVert).pVertex );
			Distributed += DistributePoint( Model, &PointVerts, 0, Model->Verts(Node.iVertPool+PrevVert).pVertex );
			SkipIt:;
		}
	}
	unguard;

	// Side i of a node runs from vertex i-1 to vertex i. Two nodes share a
	// side when they have its two points the other way round.
	debugf( NAME_Log, TEXT("BspOptGeom building sidelinks") );

	PointVerts.Free			();
	PointVerts.Alloc		(Model);
	PointVerts.AddAllNodes	();

	guard(2);
	for( INT iNode=0; iNode < Model->Nodes.Num(); iNode++ )
	{
		FBspNode &Node = Model->Nodes(iNode);
		for( BYTE ThisVert=0; ThisVert < Node.NumVertices; ThisVert++ )
		{
			if( Model->Verts(Node.iVertPool+ThisVert).iSide == INDEX_NONE )
			{
				BYTE PrevVert = (ThisVert>0) ? (ThisVert - 1) : (Node.NumVertices-1);
				for( FPointVert* PV1=PointVerts.Index[Model->Verts(Node.iVertPool+ThisVert).pVertex]; PV1; PV1=PV1->Next )
				{
					for( FPointVert* PV2=PointVerts.Index[Model->Verts(Node.iVertPool+PrevVert).pVertex]; PV2; PV2=PV2->Next )
					{
						if( PV1->iNode==PV2->iNode && PV1->iNode!=iNode )
						{
							// The other node must have the two points next
							// to each other, in the opposite order.
							INT			iOtherNode	= PV2->iNode;
							FBspNode	&OtherNode	= Model->Nodes(iOtherNode);

							INT Delta =
								(OtherNode.NumVertices + PV2->nVertex - PV1->nVertex) %
								OtherNode.NumVertices;

							if( Delta==1 )
							{
								INT OtherVert = PV2->nVertex;
								INT iSide;
								if( Model->Verts(OtherNode.iVertPool+OtherVert).iSide==INDEX_NONE )
									iSide = Model->NumSharedSides++;
								else
									iSide = Model->Verts(OtherNode.iVertPool+OtherVert).iSide;

								Model->Verts( Node.iVertPool + ThisVert ).iSide
								=	Model->Verts( OtherNode.iVertPool+OtherVert ).iSide
								=	iSide;
								goto SkipSide;
							}
						}
					}
				}

				// No partner.
				GErrors++;
			}
			SkipSide:;
		}
	}
	unguard;

	// Count the sides, and the linked ones.
	i=0; int j=0;
	guard(3);
	for( INT iNode=0; iNode < Model->Nodes.Num(); iNode++ )
	{
		FBspNode&	Node		= Model->Nodes(iNode);
		FVert*		VertPool	= &Model->Verts(Node.iVertPool);

		i += Node.NumVertices;
		for( BYTE ThisVert=0; ThisVert < Node.NumVertices; ThisVert++ )
			if( VertPool[ThisVert].iSide!=INDEX_NONE )
				j++;
	}
	unguard;

	debugf( NAME_Log, TEXT("BspOptGeom end") );
	debugf( NAME_Log, TEXT("Processed %i T-points, linked: %i/%i sides"), TeesFound, j, i );

	PointVerts.Free();
	unguard;
}

/*-----------------------------------------------------------------------------
	Packing the tables.
-----------------------------------------------------------------------------*/

// Zeroes the entries of iNode and its surface, and of every node under it,
// in the reference tables.
// FUNCTION: EDITOR 0x10250690
void TagReferencedNodes( UModel *Model, INT *NodeRef, INT *PolyRef, INT iNode )
{
	FBspNode &Node = Model->Nodes(iNode);

	NodeRef[iNode     ] = 0;
	PolyRef[Node.iSurf] = 0;

	if( Node.iFront != INDEX_NONE ) TagReferencedNodes(Model,NodeRef,PolyRef,Node.iFront);
	if( Node.iBack  != INDEX_NONE ) TagReferencedNodes(Model,NodeRef,PolyRef,Node.iBack );
	if( Node.iPlane != INDEX_NONE ) TagReferencedNodes(Model,NodeRef,PolyRef,Node.iPlane);
}

// Drops the nodes the tree no longer reaches, then the surfaces (unless
// NoRemapSurfs), points and vectors nothing uses, and renumbers what is
// left.
// FUNCTION: EDITOR 0x10250720
void UEditorEngine::bspRefresh( UModel *Model, int NoRemapSurfs )
{
	guard(UEditorEngine::bspRefresh);

	FMemMark Mark(GMem);
	INT *VectorRef, *PointRef, *NodeRef, *PolyRef, i;
	BYTE  B;

	// Everything starts unreferenced (INDEX_NONE).
	NodeRef		= new(GMem,MEM_Oned,Model->Nodes.Num())INT;
	PolyRef		= new(GMem,MEM_Oned,Model->Surfs.Num())INT;
	if( Model->Nodes.Num() > 0 )
		TagReferencedNodes( Model, NodeRef, PolyRef, 0 );

	if( NoRemapSurfs )
		appMemzero(PolyRef,Model->Surfs.Num() * sizeof (INT));

	int n=0;
	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		if( PolyRef[i]!=INDEX_NONE )
		{
			Model->Surfs(n) = Model->Surfs(i);
			PolyRef[i]=n++;
		}
	}
	Model->Surfs.Remove( n, Model->Surfs.Num()-n );

	n=0;
	for( i=0; i<Model->Nodes.Num(); i++ ) if( NodeRef[i]!=INDEX_NONE )
	{
		Model->Nodes(n) = Model->Nodes(i);
		NodeRef[i]=n++;
	}
	Model->Nodes.Remove( n, Model->Nodes.Num()-n  );

	for( i=0; i<Model->Nodes.Num(); i++ )
	{
		FBspNode *Node = &Model->Nodes(i);
		Node->iSurf = PolyRef[Node->iSurf];
		if (Node->iFront != INDEX_NONE) Node->iFront = NodeRef[Node->iFront];
		if (Node->iBack  != INDEX_NONE) Node->iBack  = NodeRef[Node->iBack];
		if (Node->iPlane != INDEX_NONE) Node->iPlane = NodeRef[Node->iPlane];
	}

	VectorRef = new(GMem,MEM_Oned,Model->Vectors.Num())INT;
	PointRef  = new(GMem,MEM_Oned,Model->Points .Num ())INT;

	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf = &Model->Surfs(i);
		VectorRef [Surf->vNormal   ] = 0;
		VectorRef [Surf->vTextureU ] = 0;
		VectorRef [Surf->vTextureV ] = 0;
		PointRef  [Surf->pBase     ] = 0;
	}

	for( i=0; i<Model->Nodes.Num(); i++ )
	{
		FBspNode*	Node		= &Model->Nodes(i);
		FVert*		VertPool	= &Model->Verts(Node->iVertPool);
		for( B=0; B<Node->NumVertices;  B++ )
		{
			PointRef[VertPool->pVertex] = 0;
			VertPool++;
		}
		Node++;
	}

	n=0;
	for( i=0; i<Model->Points.Num(); i++ ) if( PointRef[i]!=INDEX_NONE )
	{
		Model->Points(n) = Model->Points(i);
		PointRef[i] = n++;
	}
	Model->Points.Remove( n, Model->Points.Num()-n );
#line 2735
	check(Model->Points.Num()==n);

	n=0; for (i=0; i<Model->Vectors.Num(); i++) if (VectorRef[i]!=INDEX_NONE)
	{
		Model->Vectors(n) = Model->Vectors(i);
		VectorRef[i] = n++;
	}
	Model->Vectors.Remove( n, Model->Vectors.Num()-n );

	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf	= &Model->Surfs(i);
		Surf->vNormal   = VectorRef [Surf->vNormal  ];
		Surf->vTextureU = VectorRef [Surf->vTextureU];
		Surf->vTextureV = VectorRef [Surf->vTextureV];
		Surf->pBase     = PointRef  [Surf->pBase    ];
	}

	for( i=0; i<Model->Nodes.Num(); i++ )
	{
		FBspNode*	Node		= &Model->Nodes(i);
		FVert*		VertPool	= &Model->Verts(Node->iVertPool);
		for( B=0; B<Node->NumVertices;  B++ )
		{
			VertPool->pVertex = PointRef [VertPool->pVertex];
			VertPool++;
		}
		Node++;
	}

	Model->ShrinkModel();

	Mark.Pop();
	unguard;
}
