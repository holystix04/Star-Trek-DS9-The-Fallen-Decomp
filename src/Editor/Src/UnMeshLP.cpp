/*=============================================================================
	UnMeshLP.cpp: level-of-detail processing of meshes. The mesh is copied
	into a temporary model of vertices, faces and textured vertices
	('wedges'), whose edges are collapsed one at a time, cheapest first;
	the order of the collapses is then stored in the mesh.
=============================================================================*/

#include "EditorPrivate.h"
#include "UnRender.h"

/*-----------------------------------------------------------------------------
	The temporary model.
-----------------------------------------------------------------------------*/

struct TVertex;
struct TFace;
struct TWedge;

// A vertex with texture coordinates.
struct TWedge
{
	INT             OriginalIndex;
	INT             VertexIndex;
	INT             DestinationIndex;

	union
	{
		struct{	BYTE U;	BYTE V;};
		struct{ _WORD W;};
	};

	// FUNCTION: EDITOR 0x102A7F30
	TWedge& operator=( const TWedge& Other )
	{
		OriginalIndex = Other.OriginalIndex;
		VertexIndex = Other.VertexIndex;
		DestinationIndex = Other.DestinationIndex;
		W = Other.W;
		return *this;
	}
};

// For sorting wedges by key.
struct TWedgeSort
{
	INT		SortedWedgeIndex;
	DWORD	Key;
};

// FUNCTION: EDITOR 0x102A5B30
QSORT_RETURN CDECL CompareWedgeKey( const TWedgeSort* A, const TWedgeSort* B )
{
	return A->Key - B->Key;
}

// A vertex, with its neighbours, faces, and the wedge it has in each face.
struct TVertex
{
	FVector             Point3D;
	INT					OriginalIndex;

	TArray<TVertex*>    Verts;
	TArray<TFace*>		Faces;
	TArray<TWedge*>     Wedges;

	INT                 Flag;
	FLOAT				MergeCost;	// What collapsing onto ColTarget costs.
	TVertex*			ColTarget;

	                 TVertex(FVector v, INT OrigIndex, INT FlagInit);
	                 ~TVertex();
	INT              RemoveIfNonNeighbor(TVertex *n);
	INT              IsBorder();
};

// A face.
struct TFace
{
	INT					OriginalIndex;
	TVertex*	        Verts[3];
	TWedge*             Wedges[3];

	INT                 MaterialID;
	FVector             Normal;

	UBOOL	HasVertex( TVertex *U );
	int     GetVertexIndex(TVertex *U);
			TFace( INT MatID, TWedge *v0, TWedge *v1,TWedge *v2, INT StartIndex);
			~TFace();
	void    ComputeNormal();
	void    ReplaceVertex( TVertex *VOld, TVertex *VNew );
};

// The model being collapsed. Faces and vertices add and remove
// themselves.
class TMesh
{
public:
	TArray<TFace*>      GFaces;
	TArray<TVertex*>    GVerts;
	TArray<TWedge>      GWedges;
	TArray<TWedge>      GAuxWedges;			// Copies of wedges as they were before collapses.
	TArray<INT>         GOriginalVertIdx;

	void Reset()
	{
		GFaces.Empty();
		GVerts.Empty();
		GWedges.Empty();
		GAuxWedges.Empty();
		GOriginalVertIdx.Empty();
	}
};

// GLOBAL: EDITOR 0x103CC260
static ULodMesh* LODMesh;

// GLOBAL: EDITOR 0x103CC268
TMesh TModel;

// GLOBAL: EDITOR 0x103CC2A4
INT LODStyle;

/*-----------------------------------------------------------------------------
	Faces.
-----------------------------------------------------------------------------*/

// Faces whose vertices are not all different are dropped.
// FUNCTION: EDITOR 0x102A5E50
TFace::TFace(INT MatID, TWedge *v0, TWedge *v1,TWedge *v2, INT StartIndex)
{
	guard(TFace::TFace);

	MaterialID = MatID;
	OriginalIndex = StartIndex;

	Wedges[0] = v0;
	Wedges[1] = v1;
	Wedges[2] = v2;
	Verts[0] = TModel.GVerts(v0->VertexIndex);
	Verts[1] = TModel.GVerts(v1->VertexIndex);
	Verts[2] = TModel.GVerts(v2->VertexIndex);

	if ( Verts[0]==Verts[1] || Verts[1]==Verts[2] || Verts[2]==Verts[0] )
	{
		debugf(TEXT("Mesh LOD processing warning - non-unique vertices for face %5i are: %5i %5i %5i"),
			   this->OriginalIndex,
			   Verts[0]->OriginalIndex,
			   Verts[1]->OriginalIndex,
			   Verts[2]->OriginalIndex );
		return;
	}

	ComputeNormal();
	TModel.GFaces.AddItem( this );

	for( INT i=0; i<3; i++)
	{
		Verts[i]->Faces.AddItem( this );
		Verts[i]->Wedges.AddItem( Wedges[i] );

		for( INT j=0; j<3; j++ )
		{
			if ( i!=j ) Verts[i]->Verts.AddUniqueItem( Verts[j] );
		}
	}
	unguard;
}

// A collapsing face notes how many vertices were left when it went.
// FUNCTION: EDITOR 0x102A6140
TFace::~TFace()
{
	guard(TFace::~TFace);
	TModel.GFaces.RemoveItem( this );

	LODMesh->FaceLevel(this->OriginalIndex) = TModel.GVerts.Num();

	for( INT i=0; i<3; i++ )
	{
		if( Verts[i] )
		{
		    INT FaceIndex = Verts[i]->Faces.FindItemIndex(this);
		    Verts[i]-> Faces.Remove(FaceIndex);
			Verts[i]->Wedges.Remove(FaceIndex);
		}
	}

	for( i=0; i<3; i++)
	{
		INT i2 = (i+1)%3;
		if( ! Verts[i] || ! Verts[i2] ) continue;

		Verts[i ]->RemoveIfNonNeighbor( Verts[i2] );
		Verts[i2]->RemoveIfNonNeighbor( Verts[i ] );
	}
	unguard;
}

// FUNCTION: EDITOR 0x102A63F0
int TFace::HasVertex(TVertex *U)
{
	return ( U==Verts[0] || U==Verts[1] || U==Verts[2] );
}

// FUNCTION: EDITOR 0x102A6430
int TFace::GetVertexIndex(TVertex *U)
{
	if (U==Verts[0]) return 0;
	if (U==Verts[1]) return 1;
	if (U==Verts[2]) return 2;

	debugf(TEXT("LOD preprocessing error: Vertex index not found in face."));
	return 0;
}

// FUNCTION: EDITOR 0x102A6480
void TFace::ComputeNormal()
{
	guard(TFace::ComputeNormal);

	FVector v0 = Verts[0]->Point3D;
	FVector v1 = Verts[1]->Point3D;
	FVector v2 = Verts[2]->Point3D;

	Normal = (v1-v0) ^ (v2-v1);
	Normal /= (FLOAT)appSqrt(Normal.SizeSquared());

	unguard;
}

// Puts VNew in the place of VOld, moving the face's wedge with it.
// FUNCTION: EDITOR 0x102A6650
void TFace::ReplaceVertex(TVertex *VOld, TVertex *VNew)
{
	guard(TFace::ReplaceVertex);
#line 279
	check(VOld && VNew);
#line 280
	check(VOld==Verts[0] || VOld==Verts[1] || VOld==Verts[2]);
#line 281
	check(VNew!=Verts[0] && VNew!=Verts[1] && VNew!=Verts[2]);

	INT NewVertexIndex;

	if( VOld==Verts[0] )
	{
		NewVertexIndex = 0;
	}
	else if( VOld==Verts[1] )
	{
		NewVertexIndex = 1;
	}
	else
	{
#line 297
		check(VOld==Verts[2]);
		NewVertexIndex = 2;
	}
	Verts[NewVertexIndex] = VNew;

	// The face's wedge moves from the old vertex to the new one.
	INT RemoveIndex = VOld->Faces.FindItemIndex(this);
	VOld->Faces.Remove(RemoveIndex);

	TWedge *OldWedge = VOld->Wedges(RemoveIndex);
	VOld->Wedges.Remove(RemoveIndex);

#line 311
	check( VNew->Faces.FindItemIndex(this) == INDEX_NONE );
	VNew->Faces.AddItem(this);
	VNew->Wedges.AddItem(OldWedge);

	for( INT i=0; i<3; i++ )
	{
		VOld->RemoveIfNonNeighbor(Verts[i]);
		Verts[i]->RemoveIfNonNeighbor(VOld);
	}

	for( i=0; i<3; i++ )
	{
#line 324
		check( Verts[i]->Faces.FindItemIndex(this) != INDEX_NONE );
		for( INT j=0; j<3; j++ ) if( i!=j )
		{
			Verts[i]->Verts.AddUniqueItem(Verts[j]);
		}
	}

	ComputeNormal();

	unguard;
}

/*-----------------------------------------------------------------------------
	Vertices.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x102A6B20
TVertex::TVertex(FVector V,INT OrigIdx, INT FlagInit)
{
	guard(TVertex::TVertex);
	Point3D = V;
	OriginalIndex = OrigIdx;
	Flag = FlagInit;
	TModel.GVerts.AddItem( this );
	unguard;
}

// FUNCTION: EDITOR 0x102A6C60
TVertex::~TVertex()
{
	guard(TVertex::~TVertex);

	// Faces must have let go of the vertex first.
#line 352
	check( Faces.Num()==0 );

	while( Verts.Num() )
	{
		Verts(0)->Verts.RemoveItem(this);
		Verts.RemoveItem(Verts(0));
	}

	Wedges.Empty();

	TModel.GVerts.RemoveItem(this);
	unguard;
}

// Drops n from the neighbours unless a face still joins them.
// FUNCTION: EDITOR 0x102A6F10
int TVertex::RemoveIfNonNeighbor(TVertex *n)
{
	guard(TVertex::RemoveIfNonNeighbor);
	if( Verts.FindItemIndex(n) == INDEX_NONE ) return 0;

	for( INT i=0;i<Faces.Num();i++ )
	{
		if( Faces(i)->HasVertex(n) ) return 0;
	}
	Verts.RemoveItem(n);
	return 1;

	unguard;
}

// Whether an edge from here belongs to only one face.
// FUNCTION: EDITOR 0x102A70E0
int TVertex::IsBorder()
{
	guard(TVertex::IsBorder);
    INT i,j;
    for( i=0; i < Verts.Num(); i++ )
	{
        INT Count=0;
        for( j=0; j < Faces.Num(); j++ )
		{
			if( Faces(j)->HasVertex( Verts(i) ) )
			{
				Count++;
            }
        }
#line 403
        check( Count>0 );
        if( Count==1 ) return 1;
    }
    return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Collapses.
-----------------------------------------------------------------------------*/

// What moving u onto v costs: the edge's length, times how much the
// surface bends there, times how much it would spoil texturing. LODStyle
// bits change the weights.
// FUNCTION: EDITOR 0x102A7200
FLOAT ComputeEdgeCollapseCost( TVertex *u, TVertex *v )
{
	guard(ComputeEdgeCollapseCost);
	INT i;
	FLOAT EdgeLength;

	EdgeLength = FDist(v->Point3D, u->Point3D);

	FLOAT Curvature=0.0f;
	FLOAT TexRespect = 1.0f;
	FLOAT TransBias = 1.0f;
	INT   Translucent = 0;
	INT   Planar = 1;

	TArray<TFace*>    SideFaces;
	TArray<TWedge*> SideWedges;
	TArray<TWedge*> NonSideWedges;
	TArray<TWedge*> UniqueWedges;

	// The faces along the edge, and their materials.
	for( i=0; i<u->Faces.Num(); i++ )
	{
		if(u->Faces(i)->HasVertex(v))
		{
			SideFaces.AddItem(u->Faces(i));
			if( ! (LODMesh->Materials( u->Faces(i)->MaterialID).PolyFlags & PF_TwoSided) )
			{
				Planar = 0;
			}

			if( (LODMesh->Materials( u->Faces(i)->MaterialID).PolyFlags & PF_Translucent) )
			{
				Translucent = 1;
			}

			SideWedges.AddItem(u->Wedges(i));
		}
		else
		{
			NonSideWedges.AddItem(u->Wedges(i));
		}
	}

	// More than one wedge here means a texture seam.
	for ( i=0; i<u->Wedges.Num(); i++)
	{
		UniqueWedges.AddUniqueItem(u->Wedges(i));
	}

	if( UniqueWedges.Num() > 1 )
	{
		if( LODStyle & 4 )
		{
			TexRespect = 2.1f * UniqueWedges.Num();
		}
		else
		{
			TexRespect = 0.7f * UniqueWedges.Num();
		}
	}

	if( LODStyle & 16 )
	{
		if( Translucent )
		{
			TransBias = 1.7f;
		}
	}

	if( ( LODStyle & 2 ) && ( Planar > 0 ) )
	{
		Curvature = 0.35f;
	}

	if( u->IsBorder() && (SideFaces.Num() > 1) )
	{
		Curvature = 1.f;
	}
	else
	{
		// The face turned furthest from the faces along the edge.
		for( i=0; i<u->Faces.Num(); i++ )
		{
			FLOAT Mincurv=1.f;
			for( INT j=0; j<SideFaces.Num(); j++ )
			{
				FLOAT Dotprod = u->Faces(i)->Normal | SideFaces(j)->Normal;
				Mincurv = Min(Mincurv,(1-Dotprod)/2.0f);
			}
			Curvature = Max(Curvature,Mincurv);
		}
	}

	if( LODStyle & 8 )
	{
		Curvature = 1.0f;
	}

	if( LODStyle & 1 )
	{
		EdgeLength = 1.0f;
	}

	if( LODStyle & 32 )
	{
		EdgeLength = EdgeLength*EdgeLength;
	}

	return EdgeLength * Curvature * TexRespect * TransBias;

	unguard;
}

// The cheapest neighbour of v to collapse onto.
// FUNCTION: EDITOR 0x102A7770
void ComputeEdgeCostAtVertex(TVertex *v)
{
	guard(ComputeEdgeCostAtVertex);

	if( v->Verts.Num()==0 )
	{
		// A lone vertex costs nothing.
		v->ColTarget = NULL;
		v->MergeCost= -0.01f;
		return;
	}

	v->MergeCost = 1000000.f;
	v->ColTarget= NULL;

	for( INT i=0; i<v->Verts.Num(); i++ )
	{
		FLOAT dist;
		dist = ComputeEdgeCollapseCost( v, v->Verts(i) );
		if( dist<v->MergeCost )
		{
			v->ColTarget= v->Verts(i);
			v->MergeCost = dist;
		}
	}
	unguard;
}

// Moves u onto v: the faces along the edge go, the others take v in
// u's place, and u is deleted. Each wedge of u either morphs into the
// matching wedge at v or is stretched to v; its old state is kept.
// FUNCTION: EDITOR 0x102A7860
void Collapse(TVertex *u, TVertex *v)
{
	guard(Collapse);
	INT i;

	if(!v)
	{
		// A vertex on its own just goes.
		if( u )
			delete u;
		return;
	}

#line 605
	check( u->Faces.Num() == u->Wedges.Num() );
#line 606
	check( v->Faces.Num() == v->Wedges.Num() );

	TArray<TFace*>  SideFaces;
	TArray<TWedge>  SideWedges;
	TArray<TWedge*> NonSideWedges;
	TArray<TWedge*> UniqueNonSideWedges;

	SideFaces.Empty();
	SideWedges.Empty();
	NonSideWedges.Empty();
	UniqueNonSideWedges.Empty();

	for( i=0; i<u->Faces.Num(); i++ )
	{
		if( u->Faces(i)->HasVertex(v) )
		{
			SideFaces.AddItem(u->Faces(i));
			SideWedges.AddItem(*u->Wedges(i));
		}
		else
		{
			NonSideWedges.AddItem(u->Wedges(i));
		}
	}

	for( i=0; i<NonSideWedges.Num(); i++ )
	{
		UniqueNonSideWedges.AddUniqueItem(NonSideWedges(i));
	}

	for( i=0; i<UniqueNonSideWedges.Num(); i++ )
	{
		// A side wedge with the same texture coordinates can be morphed to.
		INT MatchedWedgeIdx = INDEX_NONE;
		for( INT w=0; w< SideWedges.Num(); w++)
		{
			if( UniqueNonSideWedges(i)->W == SideWedges(w).W )
				MatchedWedgeIdx = w;
		}

		if ( MatchedWedgeIdx == INDEX_NONE )
		{
			TModel.GAuxWedges.AddItem( *UniqueNonSideWedges(i) );
			UniqueNonSideWedges(i)->VertexIndex = v->OriginalIndex;
		}
		else
		{
			TModel.GAuxWedges.AddItem( *UniqueNonSideWedges(i) );

			TWedge *DestinationWedge;
			DestinationWedge = SideFaces(MatchedWedgeIdx)->Wedges[ SideFaces(MatchedWedgeIdx)->GetVertexIndex(v) ];

			UniqueNonSideWedges(i)->W			= DestinationWedge->W;
			UniqueNonSideWedges(i)->VertexIndex = DestinationWedge->VertexIndex;
		}
	}

	TArray <TVertex*> Tmp;

	for( i=0; i<u->Verts.Num(); i++ )
	{
		Tmp.AddItem(u->Verts(i));
	}

	for( i=u->Faces.Num()-1; i>=0; i--)
	{
		if( u->Faces(i)->HasVertex(v) )
		{
			delete(u->Faces(i));
		}
	}

	for( i=u->Faces.Num()-1; i>=0; i-- )
	{
		u->Faces(i)->ReplaceVertex(u,v);
	}
	delete u;

	for( i=0; i<Tmp.Num(); i++ )
	{
		ComputeEdgeCostAtVertex( Tmp(i) );
	}

	unguard;
}

// The vertex whose collapse costs least.
// FUNCTION: EDITOR 0x102A7F70
TVertex *MinimumCostEdge()
{
	guard(MinimumCostEdge);
	TVertex *MinCostVtx = TModel.GVerts(0);

	for( INT i=0; i<TModel.GVerts.Num(); i++)
	{
		if( TModel.GVerts(i)->MergeCost < MinCostVtx->MergeCost)
		{
			MinCostVtx = TModel.GVerts(i);
		}
	}
	return MinCostVtx;
	unguard;
}

/*-----------------------------------------------------------------------------
	Building the collapse sequences.
-----------------------------------------------------------------------------*/

// Turns a mesh's triangles into faces and wedges, works out the order in
// which its vertices collapse, and sorts the vertices of every frame (and
// of its C3D mesh, if any) into that order.
// Traces of each step, for debugging; they compile to nothing.
#define LODTRACE(x)

// FUNCTION: EDITOR 0x102A7FC0
void UEditorEngine::meshLODProcess( ULodMesh* Mesh, ULODProcessInfo* LODInfo )
{
	guard(UEditorEngine::meshLODProcess);

	FMemMark Mark(GMem);

	GWarn->Logf( NAME_Log, TEXT("Mesh LOD processing: %s"), Mesh->GetName() );

	LODMesh = Mesh;
	TModel.Reset();

	LODStyle = LODInfo->Style;
	TArray<INT> TempMatArray;
	TArray<INT> SpecialCoordVerts;

	Mesh->SpecialFaces.Empty();
	Mesh->Materials.Empty();

	if( LODInfo->NoUVData )
	{
		for ( INT t=0; t< Mesh->Tris.Num(); t++)
		{
			Mesh->Tris(t).Tex[0].U = 0;
			Mesh->Tris(t).Tex[0].V = 0;
			Mesh->Tris(t).Tex[1].U = 0;
			Mesh->Tris(t).Tex[1].V = 0;
			Mesh->Tris(t).Tex[2].U = 0;
			Mesh->Tris(t).Tex[2].V = 0;
		}
	}

	// The vertices, from the sample frame.
	INT FrameOffset = Mesh->FrameVerts * LODInfo->SampleFrame;
	for( INT t=0; t< Mesh->FrameVerts; t++ )
	{
		new TVertex( Mesh->Verts(t + FrameOffset).Vector(), t, 0 );
	}

	// Invisible triangles mark special coordinates: keep their vertices
	// apart and drop them from the triangles.
	for(INT p=Mesh->Tris.Num()-1; p>=0; p-- )
	{
		if( ( Mesh->Tris(p).PolyFlags & PF_Invisible ) )
		{
			FMeshFace SPCFace;
			SPCFace.iWedge[0] = SpecialCoordVerts.AddUniqueItem(Mesh->Tris(p).iVertex[0]);
			SPCFace.iWedge[1] = SpecialCoordVerts.AddUniqueItem(Mesh->Tris(p).iVertex[1]);
			SPCFace.iWedge[2] = SpecialCoordVerts.AddUniqueItem(Mesh->Tris(p).iVertex[2]);
			Mesh->SpecialFaces.AddItem(SPCFace);

			Mesh->Tris.Remove(p);
			continue;
		}
		// Used by a visible triangle.
		TModel.GVerts(Mesh->Tris(p).iVertex[0])->Flag = 0xFFFF;
		TModel.GVerts(Mesh->Tris(p).iVertex[1])->Flag = 0xFFFF;
		TModel.GVerts(Mesh->Tris(p).iVertex[2])->Flag = 0xFFFF;
	}

	Mesh->SpecialVerts = SpecialCoordVerts.Num();

	// A material is a texture with a set of flags; a face per triangle.
	for( p=0; p<Mesh->Tris.Num(); p++ )
	{
		UBOOL Unique = true;
		INT ThisMatIndex = 0;
		FMeshFace NewFace;

		for( INT m=0; m<Mesh->Materials.Num(); m++ )
		{
			if(  ( Mesh->Materials(m).PolyFlags == Mesh->Tris(p).PolyFlags )
			   &&( Mesh->Materials(m).TextureIndex == Mesh->Tris(p).TextureIndex) )
			{
				ThisMatIndex = m;
				Unique = false;
				break;
			}
		}

		if( Unique )
		{
			ThisMatIndex = Mesh->Materials.Num();
			FMeshMaterial NewStuff;
			NewStuff.PolyFlags    = Mesh->Tris(p).PolyFlags;
			NewStuff.TextureIndex = Mesh->Tris(p).TextureIndex;
			Mesh->Materials.AddItem(NewStuff);
		}

		NewFace.MaterialIndex = ThisMatIndex;

		// Not collapsed yet.
		Mesh->FaceLevel.AddItem(0xFFFF);
		Mesh->Faces.AddItem(NewFace);
	}

	// The wedges: one per distinct vertex, texture coordinates and material.
	Mesh->Wedges.Empty();
	for( p=0; p<Mesh->Tris.Num(); p++ )
	{
		for( INT t=0; t<3; t++)
		{
			FMeshWedge NewWedge;

			UBOOL Unique = true;
			for( INT v=0; v<Mesh->Wedges.Num(); v++ )
			{
				if( ( Mesh->Wedges(v).iVertex == Mesh->Tris(p).iVertex[t] )
					&&
					( Mesh->Wedges(v).TexUV.U == Mesh->Tris(p).Tex[t].U )
					&&
					( Mesh->Wedges(v).TexUV.V == Mesh->Tris(p).Tex[t].V )
					&&
					( TempMatArray(v) == Mesh->Faces(p).MaterialIndex )
					)
				{
					Mesh->Faces(p).iWedge[t] = v;
					Unique = false;
					break;
				}
			}

			if( Unique )
			{
				NewWedge.iVertex   = Mesh->Tris(p).iVertex[t];
				NewWedge.TexUV.U   = Mesh->Tris(p).Tex[t].U;
				NewWedge.TexUV.V   = Mesh->Tris(p).Tex[t].V;

				Mesh->Wedges.AddItem( NewWedge );
				TempMatArray.AddItem( Mesh->Faces(p).MaterialIndex );

				Mesh->Faces(p).iWedge[t] = Mesh->Wedges.Num() - 1;
			}
		}
	}

	// Special-coordinate vertices no visible triangle uses are dropped,
	// and the wedges renumbered.
	if( SpecialCoordVerts.Num() )
	{
		for( INT p=TModel.GVerts.Num()-1; p>=0; p-- )
		{
			if( TModel.GVerts(p)->Flag == 0)
				TModel.GVerts.Remove(p);
		}

		TArray<INT> VertRemap;
		VertRemap.Add(Mesh->FrameVerts);
		for( INT t=0; t<TModel.GVerts.Num(); t++)
		{
			VertRemap(TModel.GVerts(t)->OriginalIndex) = t;
		}
		for( INT v=0; v<Mesh->Wedges.Num(); v++)
		{
			Mesh->Wedges(v).iVertex = VertRemap(Mesh->Wedges(v).iVertex);
		}
		VertRemap.Empty();
	}

	INT TrueFrameVertNum = TModel.GVerts.Num();
	for( t=0; t<TModel.GVerts.Num(); t++)
	{
		TModel.GOriginalVertIdx.AddItem(TModel.GVerts(t)->OriginalIndex);
		TModel.GVerts(t)->OriginalIndex = t;
	}

	TModel.GWedges.Empty();
	TModel.GFaces.Empty();

	for( t=0; t<Mesh->Wedges.Num(); t++ )
	{
		TWedge NewWedge;
		NewWedge.U = Mesh->Wedges(t).TexUV.U;
		NewWedge.V = Mesh->Wedges(t).TexUV.V;
		NewWedge.VertexIndex = Mesh->Wedges(t).iVertex;
		NewWedge.DestinationIndex = -1;
		NewWedge.OriginalIndex = t;
		TModel.GWedges.AddItem(NewWedge);
	}

	for( t=0; t<Mesh->Faces.Num(); t++)
	{
		TWedge* TV[3];
		for( int j=0; j<3; j++ )
		{
			TV[j] = &TModel.GWedges( Mesh->Faces(t).iWedge[j] );
		}
		new TFace( Mesh->Faces(t).MaterialIndex, TV[0], TV[1], TV[2], t );
	}

	for( INT i=0; i<TModel.GVerts.Num(); i++ )
	{
		ComputeEdgeCostAtVertex( TModel.GVerts(i) );
	}

	// Collapse everything, noting the order.
	TArray<INT> Permutation;
	Permutation.AddZeroed(TrueFrameVertNum);
	Mesh->CollapsePointThus.Empty();
	Mesh->CollapsePointThus.AddZeroed(TrueFrameVertNum);

	while( TModel.GVerts.Num() > 0)
	{
		TVertex *mn = MinimumCostEdge();
		Permutation(mn->OriginalIndex)= TModel.GVerts.Num()-1;
		Mesh->CollapsePointThus(TModel.GVerts.Num()-1) = (mn->ColTarget)? mn->ColTarget->OriginalIndex:0xFFFF;
		Collapse(mn,mn->ColTarget);
	}

	for( t=0; t<Mesh->CollapsePointThus.Num(); t++ )
		LODTRACE(( TEXT("Collapse %i to %i"), t, Mesh->CollapsePointThus(t) ));
	for( t=0; t<Permutation.Num(); t++ )
		LODTRACE(( TEXT("Vertex %i goes to %i"), t, Permutation(t) ));

	for( i=0; i<Mesh->CollapsePointThus.Num(); i++ )
	{
		Mesh->CollapsePointThus(i) = (Mesh->CollapsePointThus(i)==0xFFFF)? 0 : Permutation(Mesh->CollapsePointThus(i));
	}

	for( INT v=0; v<Mesh->FrameVerts; v++ )
		LODTRACE(( TEXT("Vertex %i"), v ));

	// All wedges, including the states collapses left behind, sorted by
	// collapse order.
	for( INT w=0; w<TModel.GAuxWedges.Num(); w++ )
	{
		TModel.GWedges.AddItem(TModel.GAuxWedges(w));
	}
	TModel.GAuxWedges.Empty();

	TWedgeSort* WedgePermutation = New<TWedgeSort>(GMem,TModel.GWedges.Num());

	for( w=0; w<TModel.GWedges.Num(); w++ )
	{
		TModel.GWedges(w).VertexIndex = Permutation(TModel.GWedges(w).VertexIndex);

		WedgePermutation[w].SortedWedgeIndex = w;
		WedgePermutation[w].Key = TModel.GWedges(w).W + ( TModel.GWedges(w).VertexIndex << 16 );
	}
	appQsort( WedgePermutation, TModel.GWedges.Num(), sizeof(WedgePermutation[0]),(QSORT_COMPARE)CompareWedgeKey);

	TArray<TWedge>  WorkWedges;
	for( w=0; w<TModel.GWedges.Num(); w++ )
	{
		INT PermIdx = WedgePermutation[w].SortedWedgeIndex;
		WorkWedges.AddItem( TModel.GWedges(PermIdx) );
	}
	TModel.GWedges.Empty();

	// Merge equal neighbours, and remap the original wedges to what is left.
	TArray<INT> WedgeRemapList;
	TArray<INT> WedgeRemapToUnique;
	TArray<TWedge> UniqueWedges;

	WedgeRemapList.Add(WorkWedges.Num());

	for ( w=0; w<WorkWedges.Num(); w++)
	{
		if ( w==0 )
			UniqueWedges.AddItem(WorkWedges(w));

		if ( w>0 )
		{
			if(   ( WorkWedges(w).W != WorkWedges(w-1).W )
				||( WorkWedges(w).VertexIndex != WorkWedges(w-1).VertexIndex ) )
			UniqueWedges.AddItem(WorkWedges(w));
		}

		WedgeRemapToUnique.AddItem( UniqueWedges.Num()-1 );
		WedgeRemapList( WorkWedges(w).OriginalIndex ) = UniqueWedges.Num()-1;
	}

	TArray<INT> WedgeFlagger;
	WedgeFlagger.Add(WorkWedges.Num());
	for ( w=0; w<WorkWedges.Num(); w++)
	{
		WedgeFlagger(w)=-1;
	}

	// Each wedge collapses to the one its original had before it.
	Mesh->CollapseWedgeThus.Add(UniqueWedges.Num());
	for ( w=0; w<UniqueWedges.Num(); w++)
	{
		Mesh->CollapseWedgeThus(w)= w;
	}
	for( w=0; w<WorkWedges.Num(); w++)
	{
		INT WOrig = WorkWedges(w).OriginalIndex;
		INT UIndex = WedgeRemapToUnique(w);
		INT WFOld = WedgeFlagger(WOrig);
		WedgeFlagger(WOrig) = UIndex;
		if (WFOld != -1)
			Mesh->CollapseWedgeThus(UIndex) = WFOld;
	}

	Mesh->Wedges.Empty();
	Mesh->Wedges.Add(UniqueWedges.Num());
	for( w=0; w<UniqueWedges.Num(); w++ )
	{
		Mesh->Wedges(w).TexUV.U = UniqueWedges(w).U;
		Mesh->Wedges(w).TexUV.V = UniqueWedges(w).V;
		Mesh->Wedges(w).iVertex = UniqueWedges(w).VertexIndex;
	}
	for( w=0; w<UniqueWedges.Num(); w++ )
		LODTRACE(( TEXT("Wedge %i collapses to %i"), w, Mesh->CollapseWedgeThus(w) ));

	// Faces that never collapsed had repeated vertices: drop them.
	for( INT f=(Mesh->Faces.Num()-1); f>=0; f--)
	{
		if( Mesh->FaceLevel(f) == 0xFFFF )
		{
			Mesh->Faces.Remove(f);
			Mesh->FaceLevel.Remove(f);
		}
		else
		{
			Mesh->Faces(f).iWedge[0] = WedgeRemapList( Mesh->Faces(f).iWedge[0]);
			Mesh->Faces(f).iWedge[1] = WedgeRemapList( Mesh->Faces(f).iWedge[1]);
			Mesh->Faces(f).iWedge[2] = WedgeRemapList( Mesh->Faces(f).iWedge[2]);
		}
	}
	for( w=0; w<Mesh->Faces.Num(); w++ )
		LODTRACE(( TEXT("Face %i"), w ));

	// The frame vertices in collapse order, after the special ones.
	INT FullFrameVertNum = TrueFrameVertNum + SpecialCoordVerts.Num();

	TArray<INT> FullRemap;
	FullRemap.Add(FullFrameVertNum);

	// Marks for any entry left unfilled.
	for( t=0; t<FullFrameVertNum; t++)
	{
		FullRemap(t) = -t;
	}

	for( t=0; t<SpecialCoordVerts.Num(); t++)
	{
		FullRemap(t) = SpecialCoordVerts(t);
	}

	for( t=0; t<TrueFrameVertNum; t++)
	{
		FullRemap(SpecialCoordVerts.Num() + Permutation(t)) =  TModel.GOriginalVertIdx(t);
	}
	for( t=0; t<FullFrameVertNum; t++ )
		LODTRACE(( TEXT("Frame vertex %i is %i"), t, FullRemap(t) ));

	if( !LODInfo->OldAnimFormat )
	{
		// Reorder the vertices of every frame.
		TArray<FMeshVert> NewVerts;
		NewVerts.Add( FullFrameVertNum * Mesh->AnimFrames);

		for( f=0; f<Mesh->AnimFrames; f++ )
		{
			INT FrameStart = f * Mesh->FrameVerts;
			INT FullFrameStart = f * FullFrameVertNum;
			for( INT v=0; v<FullFrameVertNum; v++ )
			{
				NewVerts(FullFrameStart + v) = Mesh->Verts( FullRemap(v) + FrameStart);
			}
		}

		Mesh->Verts.Empty();
		Mesh->Verts.Add(NewVerts.Num());
		ExchangeArray(Mesh->Verts, NewVerts);
		NewVerts.Empty();

		// The triangles still refer to vertices, for texture LOD.
		TArray<INT> UnFullRemap;
		UnFullRemap.Add(Mesh->FrameVerts);
		for( t=0; t<FullFrameVertNum; t++)
		{
			UnFullRemap(FullRemap(t))= t;
		}
		for( t=0; t<Mesh->Tris.Num(); t++)
		{
			Mesh->Tris(t).iVertex[0] = UnFullRemap( Mesh->Tris(t).iVertex[0] );
			Mesh->Tris(t).iVertex[1] = UnFullRemap( Mesh->Tris(t).iVertex[1] );
			Mesh->Tris(t).iVertex[2] = UnFullRemap( Mesh->Tris(t).iVertex[2] );
		}
		Mesh->OldFrameVerts = FullFrameVertNum;
	}
	else
	{
		// Keep the frames, and the remapping to apply when they are read.
		Mesh->RemapAnimVerts.Add(FullFrameVertNum);
		for( t=0; t<FullFrameVertNum; t++)
		{
			Mesh->RemapAnimVerts(t) = FullRemap(t);
		}
		Mesh->OldFrameVerts = Mesh->FrameVerts;
	}

	Mesh->FrameVerts = FullFrameVertNum;
	Mesh->ModelVerts = TrueFrameVertNum;

	// The C3D mesh's vertices go into the same order.
	if( Mesh->C3DMesh )
	{
		C3DSARRAY<C3DCOMPVECT3> Packed;
		Packed.Init( 100, Mesh->C3DMesh->Unknown008 );
		for( INT a=0; a<Mesh->C3DMesh->MeshAnims.Num; a++ )
		{
			for( INT k=0; k<Mesh->C3DMesh->MeshAnims[a].Keys.Num; k++ )
			{
				for( INT v=0; v<Mesh->C3DMesh->Unknown008; v++ )
					Packed[v] = Mesh->C3DMesh->MeshAnims[a].Keys[k].Packed[FullRemap(v)];
				Mesh->C3DMesh->MeshAnims[a].Keys[k].Packed = Packed;
			}
		}

		INT* Remap = new(TEXT("C3DAlloc")) INT[Mesh->C3DMesh->Unknown008];
		for( INT i=0; i<Mesh->C3DMesh->Unknown008; i++ )
			for( INT j=0; j<Mesh->C3DMesh->Unknown008; j++ )
				if( FullRemap(j)==i )
					Remap[i] = j;
		for( i=0; i<Mesh->C3DMesh->TriVerts.Num; i++ )
			Mesh->C3DMesh->TriVerts[i].Vert = Remap[Mesh->C3DMesh->TriVerts[i].Vert];
		for( i=0; i<Mesh->C3DMesh->SkinAnims.Num; i++ )
			for( INT j=0; j<Mesh->C3DMesh->SkinAnims[i].Frames.Num; j++ )
				Mesh->C3DMesh->SkinAnims[i].Frames[j] = Remap[Mesh->C3DMesh->SkinAnims[i].Frames[j]];
		for( i=0; i<Mesh->C3DMesh->FxVerts.Num; i++ )
			Mesh->C3DMesh->FxVerts.Data[i] = Remap[Mesh->C3DMesh->FxVerts.Data[i]];
		Mesh->C3DMesh->Root.RemapVerts( Remap );
		appFree( Remap );
	}

	TModel.Reset();

	Mark.Pop();
	unguard;
}
