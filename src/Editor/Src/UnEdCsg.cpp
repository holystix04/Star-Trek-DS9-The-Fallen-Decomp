/*=============================================================================
	UnEdCsg.cpp: the level's CSG brushes and rebuilding the world from
	them, surface selection, brush selection, texture alignment, and the
	Map and Polys topics.
=============================================================================*/

#include "EditorPrivate.h"

// Scratch flags, indexed by point, surface, name or object index.
BYTE GFlags1 [MAXWORD+1];
BYTE GFlags2 [MAXWORD+1];

/*-----------------------------------------------------------------------------
	Level brushes.
-----------------------------------------------------------------------------*/

// Builds the BSP and bounds of a brush that moves (a mover's), so it can
// be collided with on its own.
// FUNCTION: EDITOR 0x10261150
void UEditorEngine::csgPrepMovingBrush( ABrush* Actor )
{
	guard(UEditorEngine::csgPrepMovingBrush);
#line 28
	check(Actor);
	check(Actor->Brush);
	check(Actor->Brush->RootOutside);
	debugf( NAME_Log, TEXT("Preparing brush %s"), Actor->GetName() );

	Actor->Brush->EmptyModel( 1, 0 );
	Actor->Brush->BuildBound();

	bspBuild( Actor->Brush, BSP_Good, 15, 1, 0 );
	bspRefresh( Actor->Brush, 1 );
	bspBuildBounds( Actor->Brush );

	unguard;
}

// Gives Dest a copy of Src's brush (or none, if Src's is empty), with its
// placement.
// FUNCTION: EDITOR 0x10261310
void UEditorEngine::csgCopyBrush
(
	ABrush*		Dest,
	ABrush*		Src,
	DWORD		PolyFlags,
	DWORD		ResFlags,
	UBOOL		IsMovingBrush
)
{
	guard(UEditorEngine::csgCopyBrush);
#line 61
	check(Src);
	check(Src->Brush);

	if( !Src->Brush->Polys->Element.Num() )
	{
		Dest->Brush = NULL;
		return;
	}

	Dest->PolyFlags				= PolyFlags;
	Dest->Brush					= new( Src->Brush->GetOuter(), NAME_None, ResFlags )UModel( NULL, Src->Brush->RootOutside );
	Dest->Brush->Polys			= new( Src->Brush->GetOuter(), NAME_None, ResFlags )UPolys;
#line 75
	check(Dest->Brush->Polys->Element.GetOwner()==Dest->Brush->Polys);
	Dest->Brush->Polys->Element = Src->Brush->Polys->Element;
	check(Dest->Brush->Polys->Element.GetOwner()==Dest->Brush->Polys);

	for( INT i=0; i<Dest->Brush->Polys->Element.Num(); i++ )
		Dest->Brush->Polys->Element(i).iBrushPoly = INDEX_NONE;

	Dest->CopyPosRotScaleFrom( Src );

	if( IsMovingBrush )
		csgPrepMovingBrush( Dest );

	unguard;
}

// Adds a copy of the brush to the level's CSG brushes, with the given
// operation. Returns the new brush, or NULL if the brush is empty.
// FUNCTION: EDITOR 0x102616B0
ABrush* UEditorEngine::csgAddOperation
(
	ABrush*		Actor,
	ULevel*		Level,
	DWORD		PolyFlags,
	ECsgOper	CsgOper
)
{
	guard(UEditorEngine::csgAddOperation);
#line 106
	check(Actor);
	check(Actor->Brush);
	check(Actor->Brush->Polys);

	if( !Actor->Brush->Polys->Element.Num() )
		return NULL;

	ABrush* Result  = Level->SpawnBrush();
	Result->SetFlags( RF_NotForClient | RF_NotForServer );

	csgCopyBrush
	(
		Result,
		Actor,
		PolyFlags,
		RF_NotForClient | RF_NotForServer | RF_Transactional,
		0
	);
#line 127
	check(Result->Brush);

	Result->CsgOper = CsgOper;

	return Result;
	unguard;
}

// The name of a CSG operation, from the script enum.
// FUNCTION: EDITOR 0x10261860
const TCHAR* UEditorEngine::csgGetName( ECsgOper CSG )
{
	guard(UEditorEngine::csgGetName);
	return *(FindObjectChecked<UEnum>( ANY_PACKAGE, TEXT("ECsgOper") ) )->Names(CSG);
	unguard;
}

/*-----------------------------------------------------------------------------
	Rebuilding the world.
-----------------------------------------------------------------------------*/

// Rebuilds the BSP under iNode from its own polygons, merged.
// FUNCTION: EDITOR 0x10261930
void UEditorEngine::bspRepartition( UModel* Model, INT iNode, INT Simple )
{
	guard(UEditorEngine::bspRepartition);

	bspBuildFPolys( Level->Model, 1, iNode );
	bspMergeCoplanars( Level->Model, 0, 0 );
	bspBuild( Level->Model, BSP_Good, 12, Simple, iNode );
	bspRefresh( Level->Model, 1 );

	unguard;
}

// Lists the nodes with no front child and those with no back child.
// FUNCTION: EDITOR 0x10262160
static void EnlistLeaves( UModel* Model, TArray<INT>& iFronts, TArray<INT>& iBacks, INT iNode )
{
	guard(EnlistLeaves);
	FBspNode& Node=Model->Nodes(iNode);

	if( Node.iFront==INDEX_NONE ) iFronts.AddItem(iNode);
	else EnlistLeaves( Model, iFronts, iBacks, Node.iFront );

	if( Node.iBack==INDEX_NONE ) iBacks.AddItem(iNode);
	else EnlistLeaves( Model, iFronts, iBacks, Node.iBack );

	unguard;
}

// Rebuilds the world from the CSG brushes: first the structural brushes
// (with portals acting as solids for cutting), which are partitioned and
// zoned; then the detail brushes (semisolid additions), after which the
// BSP below each of the structural leaves is rebuilt.
// FUNCTION: EDITOR 0x10261A50
void UEditorEngine::csgRebuild( ULevel* Level )
{
	guard(UEditorEngine::csgRebuild);

	GWarn->BeginSlowTask( TEXT("Rebuilding geometry"), 1, 0 );
	bFastRebuild = 1;

	FinishAllSnaps(Level);

	Level->Model->EmptyModel( 1, 1 );

	INT BrushTotal=0, BrushCount=0;
	for( FStaticBrushIterator TempIt(Level); TempIt; ++TempIt )
		if( *TempIt != Level->Brush() )
			BrushTotal++;

	for( FStaticBrushIterator It(Level); It; ++It )
	{
		if( *It!=Level->Brush() )
		{
			if
			(  !(It->PolyFlags&PF_Semisolid)
			||	(It->CsgOper!=CSG_Add)
			||	(It->PolyFlags&PF_Portal) )
			{
				if( It->PolyFlags & PF_Portal )
					It->PolyFlags = (It->PolyFlags & ~PF_Semisolid) | PF_NotSolid;
				BrushCount++;
				GWarn->StatusUpdatef( BrushCount, BrushTotal, TEXT("Applying structural brush %i of %i"), BrushCount, BrushTotal );
				bspBrushCSG( *It, Level->Model, It->PolyFlags, (ECsgOper)It->CsgOper, 0 );
			}
		}
	}

	bspRepartition( Level->Model, 0, 0 );
	TestVisibility( Level, Level->Model, 0, 0 );

	TArray<INT> iFronts, iBacks;
	if( Level->Model->Nodes.Num() )
		EnlistLeaves( Level->Model, iFronts, iBacks, 0 );

	for( It=FStaticBrushIterator(Level); It; ++It )
	{
		if
		(	*It!=Level->Brush()
		&&	(It->PolyFlags&PF_Semisolid)
		&& !(It->PolyFlags&PF_Portal)
		&&	It->CsgOper==CSG_Add )
		{
			BrushCount++;
			GWarn->StatusUpdatef( BrushCount, BrushTotal, TEXT("Applying detail brush %i of %i"), BrushCount, BrushTotal );
			bspBrushCSG( *It, Level->Model, It->PolyFlags, (ECsgOper)It->CsgOper, 0 );
		}
	}

	INT iNode;
	for( TArray<INT>::TIterator ItF(iFronts); ItF; ++ItF )
		if( (iNode=Level->Model->Nodes(*ItF).iFront)!=INDEX_NONE )
			bspRepartition( Level->Model, iNode, 2 );
	for( TArray<INT>::TIterator ItB(iBacks); ItB; ++ItB )
		if( (iNode=Level->Model->Nodes(*ItB).iBack)!=INDEX_NONE )
			bspRepartition( Level->Model, iNode, 2 );

	bspOptGeom( Level->Model );
	bspBuildBounds( Level->Model );

	bFastRebuild = 0;
	GWarn->EndSlowTask();
	unguard;
}

/*-----------------------------------------------------------------------------
	Surface flags.
-----------------------------------------------------------------------------*/

// Sets and clears flags on every surface (or the selected ones), passing
// the change on to the brush polygons if UpdateMaster.
// FUNCTION: EDITOR 0x102622E0
void UEditorEngine::polySetAndClearPolyFlags(UModel *Model, DWORD SetBits, DWORD ClearBits,int SelectedOnly, int UpdateMaster)
{
	guard(UEditorEngine::polySetAndClearPolyFlags);
	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf& Poly = Model->Surfs(i);
		if( !SelectedOnly || (Poly.PolyFlags & PF_Selected) )
		{
			DWORD NewFlags = (Poly.PolyFlags & ~ClearBits) | SetBits;
			if( NewFlags != Poly.PolyFlags )
			{
				Model->ModifySurf( i, UpdateMaster );
				Poly.PolyFlags = NewFlags;
				if( UpdateMaster )
					polyUpdateMaster( Model, i, 0, 0 );
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Surfaces and their brush polygons.
-----------------------------------------------------------------------------*/

// The brush polygon a surface came from, if any.
// FUNCTION: EDITOR 0x10262400
int UEditorEngine::polyFindMaster(UModel *Model, INT iSurf, FPoly &Poly)
{
	guard(UEditorEngine::polyFindMaster);

	FBspSurf &Surf = Model->Surfs(iSurf);
	if( !Surf.Actor )
	{
		return 0;
	}
	else
	{
		Poly = Surf.Actor->Brush->Polys->Element(Surf.iBrushPoly);
		return 1;
	}
	unguard;
}

// Copies a surface's texture, panning and flags (and optionally its texture
// axes and base, taken back into the brush's space) to the brush polygons
// it came from. Not transactional.
// FUNCTION: EDITOR 0x10262480
void UEditorEngine::polyUpdateMaster
(
	UModel*	Model,
	INT		iSurf,
	INT		UpdateTexCoords,
	INT		UpdateBase
)
{
	guard(UEditorEngine::polyUpdateMaster);

	FBspSurf &Poly = Model->Surfs(iSurf);
	if( !Poly.Actor )
		return;

	FModelCoords Uncoords;
	if( UpdateTexCoords || UpdateBase )
		Poly.Actor->BuildCoords( NULL, &Uncoords );

	for( INT iEdPoly = Poly.iBrushPoly; iEdPoly < Poly.Actor->Brush->Polys->Element.Num(); iEdPoly++ )
	{
		FPoly& MasterEdPoly = Poly.Actor->Brush->Polys->Element(iEdPoly);
		if( iEdPoly==Poly.iBrushPoly || MasterEdPoly.iLink==Poly.iBrushPoly )
		{
			Poly.Actor->Brush->Polys->Element.ModifyItem( iEdPoly );

			MasterEdPoly.Texture   = Poly.Texture;
			MasterEdPoly.PanU      = Poly.PanU;
			MasterEdPoly.PanV      = Poly.PanV;
			MasterEdPoly.PolyFlags = Poly.PolyFlags & ~(PF_NoEdit);

			if( UpdateTexCoords || UpdateBase )
			{
				if( UpdateTexCoords )
				{
					MasterEdPoly.TextureU = Model->Vectors(Poly.vTextureU).TransformVectorBy(Uncoords.VectorXform);
					MasterEdPoly.TextureV = Model->Vectors(Poly.vTextureV).TransformVectorBy(Uncoords.VectorXform);
				}
				if( UpdateBase )
				{
					MasterEdPoly.Base
					=	(Model->Points(Poly.pBase) - Poly.Actor->Location)
					.	TransformVectorBy(Uncoords.PointXform)
					+	Poly.Actor->PrePivot;
				}
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Selecting surfaces.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x10262920
void UEditorEngine::polyFindByFlags( UModel* Model, DWORD SetBits, DWORD ClearBits, void (*Callback)( UModel* Model, INT iSurf ) )
{
	guard(UEditorEngine::polyFindByFlags);
	FBspSurf* Poly = &Model->Surfs(0);
	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		if( (Poly->PolyFlags & SetBits) || (Poly->PolyFlags & ~ClearBits) )
			Callback( Model, i );
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x102629F0
void UEditorEngine::polyFindByBrush( UModel* Model, ABrush* Actor, INT iBrushPoly, void (*Callback)( UModel* Model, INT iSurf ) )
{
	guard(UEditorEngine::polyFindByBrush);
	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf* Poly = &Model->Surfs(i);
		if
		(	(Poly->Actor == Actor)
		&&	((iBrushPoly == INDEX_NONE) || (Poly->iBrushPoly == iBrushPoly)) )
		{
			Callback( Model, i );
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10262AD0
void UEditorEngine::polyResetSelection(UModel *Model)
{
	guard(UEditorEngine::polyResetSelection);
	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Model->Surfs(i);
		Poly->PolyFlags |= ~(PF_Selected | PF_Memorized);
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10262B20
void UEditorEngine::polySelectAll(UModel *Model)
{
	guard(UEditorEngine::polySelectAll);
	polySetAndClearPolyFlags(Model,PF_Selected,0,0,0);
	unguard;
}

// Selects the surfaces of every brush in the same group as a selected one.
// FUNCTION: EDITOR 0x10262BE0
void UEditorEngine::polySelectMatchingGroups( UModel* Model )
{
	guard(UEditorEngine::polySelectMatchingGroups);

	appMemzero( GFlags1, sizeof(GFlags1) );
	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf = &Model->Surfs(i);
		if( Surf->PolyFlags&PF_Selected )
		{
			FPoly Poly; polyFindMaster(Model,i,Poly);
			GFlags1[Poly.Actor->Group.GetIndex()]=1;
		}
	}
	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf = &Model->Surfs(i);
		FPoly Poly; polyFindMaster(Model,i,Poly);
		if
		(	(GFlags1[Poly.Actor->Group.GetIndex()])
		&&	(!(Surf->PolyFlags & PF_Selected)) )
		{
			Model->ModifySurf( i, 0 );
			Surf->PolyFlags |= PF_Selected;
		}
	}

	unguard;
}

// Selects the surfaces with the same item name, on brushes that already
// have a selected surface.
// FUNCTION: EDITOR 0x10262DE0
void UEditorEngine::polySelectMatchingItems(UModel *Model)
{
	guard(UEditorEngine::polySelectMatchingItems);

	appMemzero(GFlags1,sizeof(GFlags1));
	appMemzero(GFlags2,sizeof(GFlags2));

	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf = &Model->Surfs(i);
		if( Surf->Actor )
		{
			if( Surf->PolyFlags & PF_Selected )
				GFlags2[Surf->Actor->Brush->GetIndex()]=1;
		}
		if( Surf->PolyFlags&PF_Selected )
		{
			FPoly Poly; polyFindMaster(Model,i,Poly);
			GFlags1[Poly.ItemName.GetIndex()]=1;
		}
	}
	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Surf = &Model->Surfs(i);
		if( Surf->Actor )
		{
			FPoly Poly; polyFindMaster(Model,i,Poly);
			if ((GFlags1[Poly.ItemName.GetIndex()]) &&
				( GFlags2[Surf->Actor->Brush->GetIndex()]) &&
				(!(Surf->PolyFlags & PF_Selected)))
			{
				Model->ModifySurf( i, 0 );
				Surf->PolyFlags |= PF_Selected;
			}
		}
	}
	unguard;
}

// Which neighbours TagAdjacentsType may select.
enum EAdjacentsType
{
	ADJACENT_ALL,		// Any.
	ADJACENT_COPLANARS,	// Those tagged by TagCoplanars.
	ADJACENT_WALLS,		// Nearly vertical ones.
	ADJACENT_FLOORS,	// Nearly horizontal ones.
	ADJACENT_SLANTS,	// The rest.
};

// Selects the unselected nodes that share a point with a selected one and
// are of the given kind. Returns how many were selected.
// FUNCTION: EDITOR 0x10263060
int TagAdjacentsType(UModel *Model, EAdjacentsType AdjacentType)
{
	guard(TagAdjacentsType);
	FVert		*VertPool;
	FVector		*Base,*Normal;
	BYTE		b;
	INT			i;
	int			Selected,Found;

	Selected = 0;
	appMemzero( GFlags1, sizeof(GFlags1) );

	// Tag the points of the selected nodes.
	for (i=0; i<Model->Nodes.Num(); i++)
	{
		FBspNode &Node = Model->Nodes(i);
		FBspSurf &Poly = Model->Surfs(Node.iSurf);
		if (Poly.PolyFlags & PF_Selected)
		{
			VertPool = &Model->Verts(Node.iVertPool);
			for (b=0; b<Node.NumVertices; b++) GFlags1[(VertPool++)->pVertex] = 1;
		}
	}

	for (i=0; i<Model->Nodes.Num(); i++)
	{
		FBspNode &Node = Model->Nodes(i);
		FBspSurf &Poly = Model->Surfs(Node.iSurf);
		if (!(Poly.PolyFlags & PF_Selected))
		{
			Found    = 0;
			VertPool = &Model->Verts(Node.iVertPool);

			Base   = &Model->Points (Poly.pBase);
			Normal = &Model->Vectors(Poly.vNormal);

			for (b=0; b<Node.NumVertices; b++) Found += GFlags1[(VertPool++)->pVertex];

			if (AdjacentType == ADJACENT_COPLANARS)
			{
				if (!GFlags2[Node.iSurf]) Found=0;
			}
			else if (AdjacentType == ADJACENT_FLOORS)
			{
				if (Abs(Normal->Z) <= 0.85) Found = 0;
			}
			else if (AdjacentType == ADJACENT_WALLS)
			{
				if (Abs(Normal->Z) >= 0.10) Found = 0;
			}
			else if (AdjacentType == ADJACENT_SLANTS)
			{
				if (Abs(Normal->Z) > 0.85) Found = 0;
				if (Abs(Normal->Z) < 0.10) Found = 0;
			}
			if (Found > 0)
			{
				Model->ModifySurf( Node.iSurf, 0 );
				Poly.PolyFlags |= PF_Selected;
				Selected++;
			}
		}
	}
	return Selected;
	unguard;
}

// Tags (in GFlags2) the unselected surfaces coplanar with a selected one.
// FUNCTION: EDITOR 0x10263330
void TagCoplanars(UModel *Model)
{
	guard(TagCoplanars);
	FBspSurf	*SelectedPoly,*Poly;
	FVector		*SelectedBase,*SelectedNormal,*Base,*Normal;

	appMemzero(GFlags2,sizeof(GFlags2));

	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		SelectedPoly = &Model->Surfs(i);
		if (SelectedPoly->PolyFlags & PF_Selected)
		{
			SelectedBase   = &Model->Points (SelectedPoly->pBase);
			SelectedNormal = &Model->Vectors(SelectedPoly->vNormal);

			for (INT j=0; j<Model->Surfs.Num(); j++)
			{
				Poly = &Model->Surfs(j);
				Base   = &Model->Points (Poly->pBase);
				Normal = &Model->Vectors(Poly->vNormal);

				if (FCoplanar(*Base,*Normal,*SelectedBase,*SelectedNormal) && (!(Poly->PolyFlags & PF_Selected)))
					GFlags2[j]=1;
			}
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10263500
void UEditorEngine::polySelectAdjacents(UModel *Model)
{
	guard(UEditorEngine::polySelectAdjacents);
	do {} while (TagAdjacentsType (Model,ADJACENT_ALL) > 0);
	unguard;
}

// FUNCTION: EDITOR 0x102635A0
void UEditorEngine::polySelectCoplanars(UModel *Model)
{
	guard(UEditorEngine::polySelectCoplanars);
	TagCoplanars(Model);
	do {} while (TagAdjacentsType(Model,ADJACENT_COPLANARS) > 0);
	unguard;
}

// Selects every surface of the brushes that have a selected surface.
// FUNCTION: EDITOR 0x10263660
void UEditorEngine::polySelectMatchingBrush(UModel *Model)
{
	guard(UEditorEngine::polySelectMatchingBrush);
	appMemzero( GFlags1, sizeof(GFlags1) );

	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if( Poly->Actor->Brush && (Poly->PolyFlags & PF_Selected) )
			GFlags1[Poly->Actor->Brush->GetIndex()] = 1;
	}
	for( i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if
		(	Poly->Actor->Brush
		&&	GFlags1[Poly->Actor->Brush->GetIndex()]
		&&	!(Poly->PolyFlags & PF_Selected) )
		{
			Model->ModifySurf( i, 0 );
			Poly->PolyFlags |= PF_Selected;
		}
	}
	unguard;
}

// Selects the surfaces with a texture of a selected surface (and all the
// untextured ones, if any surface is untextured).
// FUNCTION: EDITOR 0x102637D0
void UEditorEngine::polySelectMatchingTexture(UModel *Model)
{
	guard(UEditorEngine::polySelectMatchingTexture);
	INT		i,Blank=0;
	appMemzero( GFlags1, sizeof(GFlags1) );

	for (i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->Texture && (Poly->PolyFlags&PF_Selected)) GFlags1[Poly->Texture->GetIndex()]=1;
		else if (!Poly->Texture) Blank=1;
		Poly++;
	}
	for (i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->Texture && (GFlags1[Poly->Texture->GetIndex()]) && (!(Poly->PolyFlags&PF_Selected)))
		{
			Model->ModifySurf( i, 0 );
			Poly->PolyFlags |= PF_Selected;
		}
		else if (Blank & !Poly->Texture) Poly->PolyFlags |= PF_Selected;
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10263960
void UEditorEngine::polySelectAdjacentWalls(UModel *Model)
{
	guard(UEditorEngine::polySelectAdjacentWalls);
	do {} while (TagAdjacentsType  (Model,ADJACENT_WALLS) > 0);
	unguard;
}

// FUNCTION: EDITOR 0x10263A00
void UEditorEngine::polySelectAdjacentFloors(UModel *Model)
{
	guard(UEditorEngine::polySelectAdjacentFloors);
	do {} while (TagAdjacentsType (Model,ADJACENT_FLOORS) > 0);
	unguard;
}

// FUNCTION: EDITOR 0x10263AA0
void UEditorEngine::polySelectAdjacentSlants(UModel *Model)
{
	guard(UEditorEngine::polySelectAdjacentSlants);
	do {} while (TagAdjacentsType  (Model,ADJACENT_SLANTS) > 0);
	unguard;
}

// FUNCTION: EDITOR 0x10263B40
void UEditorEngine::polySelectReverse(UModel *Model)
{
	guard(UEditorEngine::polySelectReverse);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		Model->ModifySurf( i, 0 );
		Poly->PolyFlags ^= PF_Selected;
		Poly++;
	}
	unguard;
}

// The memorized set becomes the selection.
// FUNCTION: EDITOR 0x10263C10
void UEditorEngine::polyMemorizeSet(UModel *Model)
{
	guard(UEditorEngine::polyMemorizeSet);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->PolyFlags & PF_Selected)
		{
			if (!(Poly->PolyFlags & PF_Memorized))
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags |= (PF_Memorized);
			}
		}
		else
		{
			if (Poly->PolyFlags & PF_Memorized)
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags &= (~PF_Memorized);
			}
		}
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10263D20
void UEditorEngine::polyRememberSet(UModel *Model)
{
	guard(UEditorEngine::polyRememberSet);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->PolyFlags & PF_Memorized)
		{
			if (!(Poly->PolyFlags & PF_Selected))
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags |= (PF_Selected);
			}
		}
		else
		{
			if (Poly->PolyFlags & PF_Selected)
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags &= (~PF_Selected);
			}
		}
		Poly++;
	}
	unguard;
}

// Selects the surfaces in exactly one of the selection and the memorized
// set.
// FUNCTION: EDITOR 0x10263E30
void UEditorEngine::polyXorSet(UModel *Model)
{
	int			Flag1,Flag2;

	guard(UEditorEngine::polyXorSet);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		Flag1 = (Poly->PolyFlags & PF_Selected ) != 0;
		Flag2 = (Poly->PolyFlags & PF_Memorized) != 0;

		if (Flag1 ^ Flag2)
		{
			if (!(Poly->PolyFlags & PF_Selected))
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags |= PF_Selected;
			}
		}
		else
		{
			if (Poly->PolyFlags & PF_Selected)
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags &= (~PF_Selected);
			}
		}
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10263F50
void UEditorEngine::polyUnionSet(UModel *Model)
{
	guard(UEditorEngine::polyUnionSet);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (!(Poly->PolyFlags & PF_Memorized))
		{
			if (Poly->PolyFlags | PF_Selected)
			{
				Model->ModifySurf( i, 0 );
				Poly->PolyFlags &= (~PF_Selected);
			}
		}
		Poly++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10264030
void UEditorEngine::polyIntersectSet(UModel *Model)
{
	guard(UEditorEngine::polyIntersectSet);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if ((Poly->PolyFlags & PF_Memorized) && !(Poly->PolyFlags & PF_Selected))
			Poly->PolyFlags |= PF_Selected;
		Poly++;
	}
	unguard;
}

// Selects every surface in a zone that a selected surface touches.
// FUNCTION: EDITOR 0x102640A0
void UEditorEngine::polySelectZone( UModel* Model )
{
	guard(UEditorEngine::polySelectZone);

	TArray<INT> iZoneList;
	for( INT i = 0; i < Model->Nodes.Num(); i++ )
	{
		FBspNode* Node = &Model->Nodes(i);
		FBspSurf* Poly = &Model->Surfs( Node->iSurf );
		if( Poly->PolyFlags & PF_Selected )
		{
			if( Node->iZone[1] != 0 )
				iZoneList.AddUniqueItem( Node->iZone[1] );
			if( Node->iZone[0] != 0 )
				iZoneList.AddUniqueItem( Node->iZone[0] );
		}
	}

	for( i = 0; i < Model->Nodes.Num(); i++ )
	{
		FBspNode* Node = &Model->Nodes(i);
		for( INT j = 0; j < iZoneList.Num(); j++ )
		{
			if( Node->iZone[1] == iZoneList(j) || Node->iZone[0] == iZoneList(j) )
			{
				FBspSurf* Poly = &Model->Surfs( Node->iSurf );
				Poly->PolyFlags |= PF_Selected;
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Selecting brushes.
-----------------------------------------------------------------------------*/

typedef int (*BRUSH_SEL_FUNC)( ABrush* Brush, int Tag );

// Selects the CSG brushes Func accepts and deselects the rest.
// FUNCTION: EDITOR 0x10264300
void MapSelect( ULevel* Level, BRUSH_SEL_FUNC Func, int Tag )
{
	guard(MapSelect);
	for( FStaticBrushIterator It(Level); It; ++It )
	{
		ABrush* Actor = *It;
		if( Func( Actor, Tag ) )
		{
			if( !Actor->bSelected )
			{
				Actor->Modify();
				Actor->bSelected = 1;
			}
		}
		else
		{
			if( Actor->bSelected )
			{
				Actor->Modify();
				Actor->bSelected = 0;
			}
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10264880
static int BrushSelectNoneFunc( ABrush* Actor, int Tag )
{
	return 0;
}

// Solid brushes with the given CSG operation.
// FUNCTION: EDITOR 0x102644C0
int BrushSelectOperationFunc( ABrush* Actor, int Tag )
{
	return ((ECsgOper)Actor->CsgOper == Tag) && !(Actor->PolyFlags & (PF_NotSolid | PF_Semisolid));
}
// FUNCTION: EDITOR 0x10264500
void UEditorEngine::mapSelectOperation(ULevel *Level,ECsgOper CsgOper)
{
	guard(UEditorEngine::mapSelectOperation);
	MapSelect( Level, BrushSelectOperationFunc, CsgOper );
	unguard;
}

// FUNCTION: EDITOR 0x102645A0
int BrushSelectFlagsFunc( ABrush* Actor, int Tag )
{
	return Actor->PolyFlags & Tag;
}
// FUNCTION: EDITOR 0x102645D0
void UEditorEngine::mapSelectFlags(ULevel *Level,DWORD Flags)
{
	guard(UEditorEngine::mapSelectFlags);
	MapSelect( Level, BrushSelectFlagsFunc, (int)Flags );
	unguard;
}

// Selects only the first CSG brush.
// FUNCTION: EDITOR 0x10264670
void UEditorEngine::mapSelectFirst( ULevel *Level )
{
	guard(UEditorEngine::mapSelectFirst);

	MapSelect( Level, BrushSelectNoneFunc, 0 );
	for( FStaticBrushIterator It(Level); It; ++It )
	{
		if( *It != Level->Brush() )
		{
			It->Modify();
			It->bSelected = 1;
			break;
		}
	}
	unguard;
}

// Selects only the last CSG brush.
// FUNCTION: EDITOR 0x102648A0
void UEditorEngine::mapSelectLast( ULevel *Level )
{
	guard(UEditorEngine::mapSelectLast);

	MapSelect( Level, BrushSelectNoneFunc, 0 );

	ABrush* Found=NULL;
	for( FStaticBrushIterator It(Level); It; ++It )
		Found = *It;

	if( Found )
	{
		Found->Modify();
		Found->bSelected = 1;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Other brush operations.
-----------------------------------------------------------------------------*/

// Copies the first selected brush into the builder brush.
// FUNCTION: EDITOR 0x10264A20
void UEditorEngine::mapBrushGet( ULevel* Level )
{
	guard(UEditorEngine::mapBrushGet);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		ABrush* Actor = Cast<ABrush>(Level->Actors(i));
		if( Actor && Actor!=Level->Brush() && Actor->bSelected )
		{
			Level->Brush()->Modify();
			Level->Brush()->Brush->Polys->Element = Actor->Brush->Polys->Element;
			Level->Brush()->CopyPosRotScaleFrom( Actor );
			break;
		}
	}
	unguard;
}

// Copies the builder brush into every selected brush.
// FUNCTION: EDITOR 0x10264E10
void UEditorEngine::mapBrushPut( ULevel* Level )
{
	guard(UEditorEngine::mapBrushPut);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		ABrush* Actor = Cast<ABrush>(Level->Actors(i));
		if( Actor && Actor!=Level->Brush() && Actor->bSelected )
		{
			Actor->Modify();
			Actor->Brush->Polys->Element = Level->Brush()->Brush->Polys->Element;
			Actor->CopyPosRotScaleFrom( Level->Brush() );
		}
	}
	unguard;
}

// Moves the selected actors to the start (or end) of the actor list,
// after the level info and the builder brush; CSG goes in list order.
// FUNCTION: EDITOR 0x102651A0
void SendTo( ULevel* Level, int bSendToFirst )
{
	guard(SendTo);
	FMemMark Mark(GMem);

	TArray<AActor*> Lists[2];
	for( INT i=2; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Lists[Level->Actors(i)->bSelected ^ bSendToFirst ^ 1].AddItem( Level->Actors(i) );

#line 1129
	check(Level->Actors.Num()>=2);
	Level->Actors.Remove(2,Level->Actors.Num()-2);
	for( i=0; i<2; i++ )
		for( INT j=0; j<Lists[i].Num(); j++ )
			Level->Actors.AddItem( Lists[i](j) );

	Mark.Pop();
	unguard;
}

// FUNCTION: EDITOR 0x10265440
void UEditorEngine::mapSendToFirst( ULevel* Level )
{
	guard(UEditorEngine::mapSendToFirst);
	SendTo( Level, 0 );
	unguard;
}

// FUNCTION: EDITOR 0x102654E0
void UEditorEngine::mapSendToLast( ULevel* Level )
{
	guard(UEditorEngine::mapSendToLast);
	SendTo( Level, 1 );
	unguard;
}

// Sets and clears flags on the selected brushes.
// FUNCTION: EDITOR 0x10265580
void UEditorEngine::mapSetBrush
(
	ULevel*				Level,
	EMapSetBrushFlags	PropertiesMask,
	_WORD				BrushColor,
	FName				GroupName,
	DWORD				SetPolyFlags,
	DWORD				ClearPolyFlags
)
{
	guard(UEditorEngine::mapSetBrush);
	for( FStaticBrushIterator It(Level); It; ++It )
	{
		if( *It!=Level->Brush() && It->bSelected )
		{
			if( PropertiesMask & MSB_PolyFlags )
			{
				It->Modify();
				It->PolyFlags = (It->PolyFlags & ~ClearPolyFlags) | SetPolyFlags;
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Texturing surfaces.
-----------------------------------------------------------------------------*/

// Pans the selected surfaces' textures. Not transactional.
// FUNCTION: EDITOR 0x10265790
void UEditorEngine::polyTexPan(UModel *Model,int PanU,int PanV,int Absolute)
{
	guard(UEditorEngine::polyTexPan);
	for (INT i=0; i<Model->Surfs.Num(); i++)
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->PolyFlags & PF_Selected)
		{
			if (Absolute)
			{
				Poly->PanU = PanU;
				Poly->PanV = PanV;
			}
			else
			{
				Poly->PanU += PanU;
				Poly->PanV += PanV;
			}
			polyUpdateMaster (Model,i,0,0);
		}
		Poly++;
	}
	unguard;
}

// Replaces the selected surfaces' texture axes by combinations of the old
// ones (made unit length first if Absolute). Not transactional.
// FUNCTION: EDITOR 0x102658A0
void UEditorEngine::polyTexScale( UModel* Model, FLOAT UU, FLOAT UV, FLOAT VU, FLOAT VV, INT Absolute )
{
	guard(UEditorEngine::polyTexScale);

	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->PolyFlags & PF_Selected)
		{
			FVector OriginalU = Model->Vectors(Poly->vTextureU);
			FVector OriginalV = Model->Vectors(Poly->vTextureV);

			if( Absolute )
			{
				OriginalU *= 1.0/OriginalU.Size();
				OriginalV *= 1.0/OriginalV.Size();
			}

			FVector NewU = OriginalU * UU + OriginalV * UV;
			FVector NewV = OriginalU * VU + OriginalV * VV;

			Poly->vTextureU = bspAddVector (Model,&NewU,0);
			Poly->vTextureV = bspAddVector (Model,&NewV,0);

			polyUpdateMaster( Model, i, 1, 0 );
			Poly->iLightMap = INDEX_NONE;
		}
		Poly++;
	}
	unguard;
}

// Aligns the selected surfaces' textures: to the brush's own alignment,
// to the floor plane, along the walls, panned to the floor, or as one
// tile. Not transactional.
// FUNCTION: EDITOR 0x10265BB0
void UEditorEngine::polyTexAlign( UModel *Model, ETexAlign TexAlignType, DWORD Texels )
{
	guard(UEditorEngine::polyTexAlign);
	FPoly			EdPoly;
	FVector			Base,Normal,U,V,Temp;
	FModelCoords	Coords,Uncoords;
	FLOAT			Orientation,k;

	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf* Poly = &Model->Surfs(i);
		if( Poly->PolyFlags & PF_Selected )
		{
			polyFindMaster( Model, i, EdPoly );
			Normal = Model->Vectors( Poly->vNormal );
			switch( TexAlignType )
			{
				case TEXALIGN_Default:

					Orientation = Poly->Actor->BuildCoords(&Coords,&Uncoords);

					EdPoly.TextureU  = FVector(0,0,0);
					EdPoly.TextureV  = FVector(0,0,0);
					EdPoly.Base      = EdPoly.Vertex[0];
					EdPoly.PanU      = 0;
					EdPoly.PanV      = 0;
					EdPoly.Finalize( 0 );
					EdPoly.Transform( Coords, FVector(0,0,0), FVector(0,0,0), Orientation );

					Poly->vTextureU 	= bspAddVector (Model,&EdPoly.TextureU,0);
					Poly->vTextureV 	= bspAddVector (Model,&EdPoly.TextureV,0);
					Poly->PanU			= EdPoly.PanU;
					Poly->PanV			= EdPoly.PanV;
					Poly->iLightMap     = INDEX_NONE;

					polyUpdateMaster	(Model,i,1,1);
					break;
				case TEXALIGN_Floor:
					if( Abs(Normal.Z) > 0.05 )
					{
						// The base moves along Z only.
						Base           	= Model->Points( Poly->pBase );
						Base       		= FVector(0,0,(Base | Normal) / Normal.Z);
						Poly->pBase 	= bspAddPoint( Model, &Base, 1 );

						Temp			= FVector(1,0,0);
						Temp			= Temp - Normal * (Temp | Normal);
						Poly->vTextureU	= bspAddVector( Model, &Temp, 0 );

						Temp			= FVector(0,1,0);
						Temp			= Temp - Normal * (Temp | Normal);
						Poly->vTextureV	= bspAddVector( Model, &Temp, 0 );

						Poly->PanU      = 0;
						Poly->PanV      = 0;
						Poly->iLightMap = INDEX_NONE;
					}
					polyUpdateMaster( Model, i, 1, 1 );
					break;
				case TEXALIGN_WallDir:
					if( Abs(Normal.Z)<0.95 )
					{
						U.X = +Normal.Y;
						U.Y = -Normal.X;
						U.Z = 0.0;
						U  *= 1.0/U.Size();
						V   = (U ^ Normal);
						V  *= 1.0/V.Size();

						if( V.Z > 0.0 )
						{
							V *= -1.0;
							U *= -1.0;
						}
						Poly->vTextureU = bspAddVector (Model,&U,0);
						Poly->vTextureV = bspAddVector (Model,&V,0);

						Poly->PanU		= 0;
						Poly->PanV		= 0;
						Poly->iLightMap = INDEX_NONE;

						polyUpdateMaster (Model,i,1,0);
					}
					break;
				case TEXALIGN_WallPan:
					Base = Model->Points (Poly->pBase);
					U    = Model->Vectors(Poly->vTextureU);
					V    = Model->Vectors(Poly->vTextureV);
					if( Abs(Normal.Z)<0.95 && Abs(V.Z)>0.05 )
					{
						k     = -Base.Z/V.Z;
						V    *= k;
						Base += V;
						Poly->pBase = bspAddPoint (Model,&Base,1);
						Poly->iLightMap = INDEX_NONE;

						polyUpdateMaster(Model,i,1,1);
					}
					break;
				case TEXALIGN_OneTile:
					Poly->iLightMap = INDEX_NONE;
					polyUpdateMaster (Model,i,1,1);
					break;
			}
		}
		Poly++;
	}
	unguardf(( TEXT("(Type=%i,Texels=%i)"), TexAlignType, Texels ));
}

/*-----------------------------------------------------------------------------
	The Map topic.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("Map"),MapTopicHandler);

// Counts of the level's brushes and geometry. DuplicateBrush copies the
// builder brush into the first selected brush instead.
// FUNCTION: EDITOR 0x102664E0
void MapTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(MapTopicHandler::Get);

	int NumBrushes  = 0;
	int NumAdd	    = 0;
	int NumSubtract	= 0;
	int NumSpecial  = 0;
	int NumPolys    = 0;

	for( FStaticBrushIterator It(Level); It; ++It )
	{
		NumBrushes++;
		UModel* Brush        = It->Brush;
		UPolys* BrushEdPolys = Brush->Polys;

		if      (It->CsgOper == CSG_Add)		NumAdd++;
		else if (It->CsgOper == CSG_Subtract)	NumSubtract++;
		else									NumSpecial++;

		NumPolys += BrushEdPolys->Element.Num();
	}

	if     ( appStricmp(Item,TEXT("Brushes"       ))==0 ) Ar.Logf(TEXT("%i"),NumBrushes-1);
	else if( appStricmp(Item,TEXT("Add"           ))==0 ) Ar.Logf(TEXT("%i"),NumAdd);
	else if( appStricmp(Item,TEXT("Subtract"      ))==0 ) Ar.Logf(TEXT("%i"),NumSubtract);
	else if( appStricmp(Item,TEXT("Special"       ))==0 ) Ar.Logf(TEXT("%i"),NumSpecial);
	else if( appStricmp(Item,TEXT("AvgPolys"      ))==0 ) Ar.Logf(TEXT("%i"),NumPolys/Max(1,NumBrushes-1));
	else if( appStricmp(Item,TEXT("TotalPolys"    ))==0 ) Ar.Logf(TEXT("%i"),NumPolys);
	else if( appStricmp(Item,TEXT("Points"        ))==0 ) Ar.Logf(TEXT("%i"),Level->Model->Points.Num());
	else if( appStricmp(Item,TEXT("Vectors"       ))==0 ) Ar.Logf(TEXT("%i"),Level->Model->Vectors.Num());
	else if( appStricmp(Item,TEXT("Sides"         ))==0 ) Ar.Logf(TEXT("%i"),Level->Model->NumSharedSides);
	else if( appStricmp(Item,TEXT("Zones"         ))==0 ) Ar.Logf(TEXT("%i"),Level->Model->NumZones-1);
	else if( appStricmp(Item,TEXT("Bounds"        ))==0 ) Ar.Logf(TEXT("%i"),Level->Model->Bounds.Num());
	else if( appStricmp(Item,TEXT("DuplicateBrush"))==0 )
	{
		for( INT i=0; i<Level->Actors.Num(); i++ )
			if
			(	Level->Actors(i)
			&&	Cast<ABrush>(Level->Actors(i))
			&&	Level->Actors(i)->bSelected )
			{
				ABrush* Actor    = (ABrush*)Level->Actors(i);
				Actor->Location  = Level->Brush()->Location;
				Actor->Rotation  = Level->Brush()->Rotation;
				Actor->PrePivot  = Level->Brush()->PrePivot;
				GEditor->csgCopyBrush( Actor, Level->Brush(), 0, 0, 1 );
				break;
			}
		debugf( NAME_Log, TEXT("Duplicated brush") );
	}
	unguard;
}
// FUNCTION: EDITOR 0x10266BE0
void MapTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{}

/*-----------------------------------------------------------------------------
	The Polys topic.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("Polys"),PolysTopicHandler);

// Facts about the selected surfaces: how many, their lights and light map
// size, and the flags all of them have set or all have clear.
// FUNCTION: EDITOR 0x10266C30
void PolysTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(PolysTopicHandler::Get);
	DWORD		OnFlags,OffFlags;

	int n=0, StaticLights=0, Meshels=0, MeshU=0, MeshV=0;
	OffFlags = (DWORD)~0;
	OnFlags  = (DWORD)~0;
	for( INT i=0; i<Level->Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Level->Model->Surfs(i);
		if( Poly->PolyFlags&PF_Selected )
		{
			OnFlags  &=  Poly->PolyFlags;
			OffFlags &= ~Poly->PolyFlags;
			n++;
			if( Poly->iLightMap != INDEX_NONE )
			{
				FLightMapIndex& Index = Level->Model->LightMap(Poly->iLightMap);
				Meshels			+= Index.UClamp * Index.VClamp;
				MeshU            = Index.UClamp;
				MeshV            = Index.VClamp;
				if( Index.iLightActors != INDEX_NONE )
					for( int j=0; Level->Model->Lights(j+Index.iLightActors); j++ )
						StaticLights++;
			}
		}
	}
	if      (!appStricmp(Item,TEXT("NumSelected")))				Ar.Logf(TEXT("%i"),n);
	else if (!appStricmp(Item,TEXT("StaticLights")))			Ar.Logf(TEXT("%i"),StaticLights);
	else if (!appStricmp(Item,TEXT("Meshels")))					Ar.Logf(TEXT("%i"),Meshels);
	else if (!appStricmp(Item,TEXT("SelectedSetFlags")))		Ar.Logf(TEXT("%u"),OnFlags  & ~PF_NoEdit);
	else if (!appStricmp(Item,TEXT("SelectedClearFlags")))		Ar.Logf(TEXT("%u"),OffFlags & ~PF_NoEdit);
	else if (!appStricmp(Item,TEXT("MeshSize")) && n==1)		Ar.Logf(TEXT("%ix%i"),MeshU,MeshV);

	unguard;
}
// FUNCTION: EDITOR 0x10266ED0
void PolysTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{
	guard(PolysTopicHandler::Set);
	unguard;
}
