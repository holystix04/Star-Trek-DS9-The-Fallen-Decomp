/*=============================================================================
	C3DEditor.cpp: the editor's tools for The Collective's C3D meshes and
	splines.
=============================================================================*/

// See the calibration declarations in EditorPrivate.h.
#define C3DEDITOR_SYMBOL_COUNTS 1
#include "EditorPrivate.h"
#include <math.h>
#include <stdlib.h>
#include "UnRender.h"

/*-----------------------------------------------------------------------------
	Interpolation paths.
-----------------------------------------------------------------------------*/

// A point on an interpolation path: the actor's index in the level, and its
// place along the path.
struct FC3DPathPoint
{
	INT Actor;
	INT Position;
};

// The points of the level that share a tag.
struct FC3DPath
{
	C3DSTRING Tag;
	C3DSARRAY<FC3DPathPoint> Points;

	FC3DPath()
	{
		Points.Init( 100, 0 );
	}
};

// Orders path points by their place along the path.
// FUNCTION: EDITOR 0x10204BF0
INT CDECL ComparePathPoints( const void* A, const void* B )
{
	if( ((FC3DPathPoint*)A)->Position > ((FC3DPathPoint*)B)->Position )
		return 1;
	else
		return ((FC3DPathPoint*)A)->Position==((FC3DPathPoint*)B)->Position ? 0 : -1;
}

// The weight of a path point at distance F from the interpolated spot.
// FUNCTION: EDITOR 0x10204C20
FLOAT Splerp( FLOAT F )
{
	FLOAT S = F*F;
	return 0.0625*S*S - 0.5*S + 1.0;
}

/*-----------------------------------------------------------------------------
	Importing C3D meshes.
-----------------------------------------------------------------------------*/

// A triangle as the importer builds it, laid out as in the vertex-animated
// meshes' data files.
struct FC3DImportTri
{
	_WORD		iVertex[3];		// Its corners.
	BYTE		Type;			// Its kind and effect flags, as in a data file.
	BYTE		Color;			// Unused.
	FMeshUV		Tex[3];			// Texture coordinates at the corners.
	BYTE		TextureNum;		// Which of the mesh's textures.
	BYTE		Flags;			// Unused.
};

// A triangle's kind, in the low four bits of its type, and effect flags in
// the high four.
enum EC3DImportTriType
{
	MTT_Normal				= 0,
	MTT_NormalTwoSided		= 1,
	MTT_Translucent			= 2,
	MTT_Masked				= 3,
	MTT_Modulate			= 4,
	MTT_Placeholder			= 8,
	MTT_Unlit				= 16,
	MTT_Flat				= 32,
	MTT_Environment			= 64,
	MTT_NoSmooth			= 128,
};

//
// Makes a mesh called MeshName in InParent from a C3D file. The mesh keeps
// the C3D mesh, which animates and draws it; its own vertices hold the
// rest pose packed (and are emptied again at the end), its triangles,
// sequences and textures come from the file. With AnimsOnly, only the
// skeleton and the animations are kept.
//
// FUNCTION: EDITOR 0x10204C60
UMesh* C3DMeshImport( UEditorEngine* Ed, const TCHAR* MeshName, UObject* InParent, const TCHAR* FileName, ULODProcessInfo* LODInfo, FLOAT CharScale, UBOOL AnimsOnly )
{
	guard(C3DMeshImport);
	GMeshMem -= GMalloc->GetCurrentUsed();
	debugf( NAME_Log, TEXT("Importing %s in C3D format."), MeshName );
	// Load the file; only its first mesh is wanted.
	C3DMESH* C3DMesh;
	UMesh* Mesh;
	INT i, TotalFrames;
	INT j;
	{
		guard(ReadC3DFile);
		// No code, but it sets how much VC6 expands inline in this function
		// (the array inside Seq, below). Here it only counts inside a
		// block, and what made the original larger is not known.
		EMPTY_STATEMENTS(71)
		if( FileName && appStrcmp(FileName,TEXT(""))!=0 )
		{
			C3DSTRING File( appToAnsi(FileName) );
			C3DSARRAY<C3DMESH>* Meshes = C3DLoadMeshes( File );
			for( INT i=1; i<Meshes->Num; i++ )
				Meshes->Remove( i );
			C3DMesh = Meshes->Data;
			if( !C3DMesh )
			{
				debugf( NAME_Log, TEXT("Error reading %s"), FileName );
				return NULL;
			}
		}
		else
		{
			debugf( NAME_Log, TEXT("No C3D mesh file specified.") );
			return NULL;
		}
		unguard;
	}

	// The pelvis becomes the skeleton's only child.
	C3DSTRING PelvisName("Bip01_Pelvis");
	C3DBONE* Pelvis = C3DMesh->Root.FindBone( PelvisName );
	if( Pelvis )
	{
		Pelvis->Flatten( *C3DMesh );
		C3DMesh->Root.Children.Add( *Pelvis );
		C3DMesh->Root.Children.Remove( 0 );
	}
	C3DMesh->Root.SetParent( NULL );

	{
		guard(DeleteExtra);
		if( AnimsOnly )
		{
			C3DMesh->Unknown008 = 0;
			C3DMesh->Textures.Empty();
			C3DMesh->Materials.Empty();
			C3DMesh->Tris.Empty();
			C3DMesh->TriVerts.Empty();
			C3DMesh->TexCoords.Empty();
			C3DMesh->MeshAnims.Empty();
			C3DMesh->SkinAnims.Empty();
			C3DMesh->FxVerts.Empty();
			C3DMesh->Spheres.Empty();
			C3DMesh->AttachPts.Empty();
			C3DMesh->AttachPres.Empty();
			C3DMesh->Root.EmptyVerts();
			LODInfo->LevelOfDetail = 0;
		}
		unguard;
	}

	TotalFrames = 0;
	{
		guard(ValidateVertBlending);
		if( C3DMesh->Root.Children.Num )
			C3DMesh->NormalizeWeights();
		unguard;
	}
	{
		guard(PreProcessKeysRecursive);
		C3DMesh->Root.FlagStaticKeys( *C3DMesh );
		unguard;
	}
	{
		guard(CountAnims);
		for( i=0; i<C3DMesh->AnimInfos.Num; i++ )
		{
			INT Frames = (INT)((FLOAT)(C3DMesh->AnimInfos[i].Rate*30.0) + 0.01f);
			if( !Frames )
				Frames = 1;
			TotalFrames += Frames;
		}
		unguard;
	}

	// The mesh.
	{
		guard(AllocateMesh);
		if( !LODInfo->LevelOfDetail )
			Mesh = new( InParent, MeshName, RF_Public|RF_Standalone )UMesh( C3DMesh->Tris.Num, C3DMesh->Unknown008, TotalFrames );
		else
			Mesh = new( InParent, MeshName, RF_Public|RF_Standalone )ULodMesh( C3DMesh->Tris.Num, C3DMesh->Unknown008, TotalFrames );
		debugf( NAME_Log, TEXT(" * Triangles  %i"), C3DMesh->Tris.Num );
		debugf( NAME_Log, TEXT(" * Vertices   %i"), C3DMesh->Unknown008 );
		unguard;
	}
	// No code either. With one or two slow checks in the function, the
	// vertex loop further down reloads Mesh where the original does.
	verifySlow(Mesh);
	Mesh->bC3D = 1;
	Mesh->C3DMesh = C3DMesh;

	// A sequence per animation, one after the other.
	{
		guard(CopyAnimSequences);
		FMeshAnimSeq Seq;
		TotalFrames = 0;
		for( i=0; i<C3DMesh->AnimInfos.Num; i++ )
		{
			Seq.Name = FName( appFromAnsi(*C3DMesh->AnimInfos[i].Name) );
			Seq.StartFrame = TotalFrames;
			INT Frames = (INT)((FLOAT)(C3DMesh->AnimInfos[i].Rate*30.0) + 0.01f);
			if( !Frames )
				Frames = 1;
			TotalFrames += Frames;
			Seq.NumFrames = Frames;
			Seq.Rate = 30.0;
			if( C3DMesh->AnimInfos[i].Group=="NOGROUP" )
				Seq.Group = TEXT("");
			else
				Seq.Group = appFromAnsi(*C3DMesh->AnimInfos[i].Group);
			// The search runs on the outer loop's own index. It comes out
			// right only while no two animations share a name: i is then
			// left at the count of sequences so far, which is the
			// animation's index.
			for( i=0; i<Mesh->AnimSeqs.Num(); i++ )
				if( Mesh->AnimSeqs(i).Name==Seq.Name )
					break;
			if( i<Mesh->AnimSeqs.Num() )
				Mesh->AnimSeqs(i) = Seq;
			else
				new(Mesh->AnimSeqs)FMeshAnimSeq( Seq );
			Mesh->AnimSeqs.Shrink();
		}
		unguard;
	}

	// The triangles.
	{
		guard(LoadTriangles);
		for( i=0; i<C3DMesh->Tris.Num; i++ )
		{
			FC3DImportTri Tri;
			Tri.iVertex[0] = C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[0]].Vert;
			Tri.iVertex[1] = C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[1]].Vert;
			Tri.iVertex[2] = C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[2]].Vert;
			C3DVECT2 UV;
			UV = C3DMesh->TexCoords[C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[0]].TexCoord];
			BYTE U0 = (BYTE)(UV.x*255.f);
			BYTE V0 = (BYTE)(UV.y*255.f);
			UV = C3DMesh->TexCoords[C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[1]].TexCoord];
			BYTE U1 = (BYTE)(UV.x*255.f);
			BYTE V1 = (BYTE)(UV.y*255.f);
			UV = C3DMesh->TexCoords[C3DMesh->TriVerts[C3DMesh->Tris[i].Corners[2]].TexCoord];
			BYTE U2 = (BYTE)(UV.x*255.f);
			BYTE V2 = (BYTE)(UV.y*255.f);
			Tri.Tex[0].U = U0;
			Tri.Tex[0].V = V0;
			Tri.Tex[1].U = U1;
			Tri.Tex[1].V = V1;
			Tri.Tex[2].U = U2;
			Tri.Tex[2].V = V2;

			// A named material is masked, a faded one translucent.
			if( C3DMesh->Materials[C3DMesh->Tris[i].Material].Name!="" )
				Tri.Type = MTT_Masked;
			else if( C3DMesh->Materials[C3DMesh->Tris[i].Material].Unknown1C!=1.0 )
				Tri.Type = MTT_Translucent;
			else
				Tri.Type = C3DMesh->Materials[C3DMesh->Tris[i].Material].Unknown18!=0;
			if( C3DMesh->Materials[C3DMesh->Tris[i].Material].Unknown28>0.98 )
				Tri.Type |= MTT_Unlit;
			Tri.TextureNum = C3DMesh->Materials[C3DMesh->Tris[i].Material].Texture;

			Mesh->Tris(i).iVertex[0]	= Tri.iVertex[0];
			Mesh->Tris(i).iVertex[1]	= Tri.iVertex[1];
			Mesh->Tris(i).iVertex[2]	= Tri.iVertex[2];
			Mesh->Tris(i).Tex[0]		= Tri.Tex[0];
			Mesh->Tris(i).Tex[1]		= Tri.Tex[1];
			Mesh->Tris(i).Tex[2]		= Tri.Tex[2];
			Mesh->Tris(i).TextureIndex	= Tri.TextureNum;

			DWORD PolyFlags=0;
			if     ( (Tri.Type&15)==MTT_Normal         ) PolyFlags |= 0;
			else if( (Tri.Type&15)==MTT_NormalTwoSided ) PolyFlags |= PF_TwoSided;
			else if( (Tri.Type&15)==MTT_Modulate       ) PolyFlags |= PF_TwoSided | PF_Modulated;
			else if( (Tri.Type&15)==MTT_Translucent    ) PolyFlags |= PF_TwoSided | PF_Translucent;
			else if( (Tri.Type&15)==MTT_Masked         ) PolyFlags |= PF_TwoSided | PF_Masked;
			else if( (Tri.Type&15)==MTT_Placeholder    ) PolyFlags |= PF_TwoSided | PF_Invisible;
			if     ( Tri.Type&MTT_Unlit             ) PolyFlags |= PF_Unlit;
			if     ( Tri.Type&MTT_Flat              ) PolyFlags |= PF_Flat;
			if     ( Tri.Type&MTT_Environment       ) PolyFlags |= PF_Environment;
			if     ( Tri.Type&MTT_NoSmooth          ) PolyFlags |= PF_NoSmooth;
			Mesh->Tris(i).PolyFlags = PolyFlags;
		}
		unguard;
	}
	{
		guard(SetupTextures);
		GMeshMem += GMalloc->GetCurrentUsed();
		for( i=0; i<C3DMesh->Textures.Num; i++ )
		{
			Mesh->Textures.AddItem( NULL );
			Mesh->TextureLOD.Add();
		}
		GMeshMem -= GMalloc->GetCurrentUsed();
		unguard;
	}

	// Pose the mesh at the start of its first animation.
	C3DMESHSTATE MeshState;
	{
		guard(InitMeshState);
		MeshState.SetMesh( C3DMesh );
		MeshState.Verts.Init( 100, C3DMesh->Unknown008 );
		for( i=1; i<MeshState.Groups.Num; i++ )
		{
			MeshState.Groups[i].Name = "NONACTIVE";
			MeshState.Groups[i].Anim = -1;
		}
		unguard;
	}
	LODInfo->SampleFrame = 0;
	INT MeshKeys, BoneKeys, SkinKeys;
	{
		guard(GetStates);
		C3DMesh->GetAnimKeyCounts( MeshKeys, BoneKeys, SkinKeys, 0 );
		MeshState.Groups[0].Name = C3DMesh->AnimInfos[0].Name;
		MeshState.Groups[0].Anim = 0;
		MeshState.Groups[0].Frame = 0;
		if( MeshKeys )
			MeshState.Groups[0].Type = 2;
		else
			MeshState.Groups[0].Type = 1;
		MeshState.Animate();
		MeshState.Skin();
		unguard;
	}

	// Vertex animated meshes keep their scale; skinned ones are fitted to
	// the packed vertices' range.
	FLOAT Extent;
	{
		guard(DoPostScale);
		if( MeshKeys>0 )
		{
			for( j=0; j<MeshState.Verts.Num; j++ )
			{
				MeshState.Verts[j].x = MeshState.Verts[j].x * C3DMesh->Scale * 0.125f;
				MeshState.Verts[j].y = MeshState.Verts[j].y * C3DMesh->Scale * 0.125f;
				MeshState.Verts[j].z = MeshState.Verts[j].z * C3DMesh->Scale * 0.25f;
			}
			Extent = C3DMesh->Scale;
		}
		else
		{
			C3DBOX3 Box;
			Box.AddPoints( MeshState.Verts.Data, MeshState.Verts.Num, NULL );
			Extent = Max(Max(Max(Max(Max((FLOAT)fabs(Box.Min.x),(FLOAT)fabs(Box.Max.x)),(FLOAT)fabs(Box.Min.y)),(FLOAT)fabs(Box.Max.y)),(FLOAT)fabs(Box.Min.z)),(FLOAT)fabs(Box.Max.z)) * (1.f/127.f);
		}
		unguard;
	}
	{
		guard(CopyVerts);
		INT Index=0;
		for( i=0; i<Mesh->FrameVerts; i++ )
		{
			// C3D's axes to Unreal's: x is mirrored, y and z change places.
			FMeshVert& Vert = Mesh->Verts(Index++);
			C3DVECT3 V;
			V.x = MeshState.Verts[i].x * -1.0;
			V.y = MeshState.Verts[i].z;
			V.z = MeshState.Verts[i].y;
			V.x /= Extent;
			V.y /= Extent;
			V.z /= Extent;
			Vert.X = (INT)(V.x*8.f);
			Vert.Y = (INT)(V.y*8.f);
			Vert.Z = (INT)(V.z*4.f);
		}
		for( i=1; i<TotalFrames; i++ )
			for( j=0; j<C3DMesh->Unknown008; j++ )
				Mesh->Verts( i*C3DMesh->Unknown008 + j ) = Mesh->Verts( j );
		unguard;
	}

	// Which triangles use each vertex.
	{
		guard(BuildTriangleListPerVertex);
		if( !LODInfo->LevelOfDetail )
		{
			GWarn->StatusUpdatef( i, Mesh->FrameVerts, TEXT("%s"), TEXT("Linking mesh") );
			for( i=0; i<Mesh->FrameVerts; i++ )
			{
				Mesh->Connects(i).NumVertTriangles = 0;
				Mesh->Connects(i).TriangleListOffset = Mesh->VertLinks.Num();
				for( INT j=0; j<Mesh->Tris.Num(); j++ )
				{
					for( INT k=0; k<3; k++ )
					{
						if( Mesh->Tris(j).iVertex[k] == i )
						{
							Mesh->VertLinks.AddItem(j);
							Mesh->Connects(i).NumVertTriangles++;
						}
					}
				}
			}
			debugf( NAME_Log, TEXT("Made %i links"), Mesh->VertLinks.Num() );
		}
		unguard;
	}
	{
		guard(ComputeBoundingVolumes);
		Ed->meshBuildBounds( Mesh );
		unguard;
	}
	{
		guard(SetScale);
		Mesh->SetScale( FVector(Extent*0.125, Extent*0.125, Extent*0.25) );
		unguard;
	}

	// The textures sit in a Textures folder beside the models folder, and
	// go into the parent's package.
	{
		guard(SetupTextures);
		GMeshMem += GMalloc->GetCurrentUsed();
		C3DSTRING Path( FileName );
		Path.ToLower();
		C3DSTRING Dir;
		INT Pos = Path.InStr( C3DSTRING("models") );
		if( Pos!=-1 && Pos!=0 )
			Dir = Path.Mid( 0, Pos );
		for( i=0; i<C3DMesh->Textures.Num; i++ )
		{
			UPackage* Pkg = UObject::CreatePackage( NULL, *Ed->ParentContext->GetFName() );
			TCHAR TexName[1000], TexFile[1000];
			appSprintf( TexName, TEXT("Tex_%s_%d"), Mesh->GetName(), i );
			C3DSTRING TexDir = Dir + "Textures\\";
			appSprintf( TexFile, TEXT("%s%s"), *TexDir, *C3DMesh->Textures[i].Name );
			FName GroupName;
			if( C3DMesh->Textures[i].Group=="NOGROUP" )
				GroupName = TEXT("Skins");
			else
				GroupName = appFromAnsi(*C3DMesh->Textures[i].Group);
			UPackage* Group = UObject::CreatePackage( Pkg, *GroupName );
			UTexture* Texture = ImportObject<UTexture>( Group, TexName, RF_Public|RF_Standalone, TexFile );
			if( Texture )
			{
				Texture->PolyFlags = 0;
				for( INT j=0; j<C3DMesh->Materials.Num; j++ )
					if( C3DMesh->Materials[j].Texture==i && C3DMesh->Materials[j].Name!="" )
						Texture->PolyFlags |= PF_Masked;
				Texture->LODSet = LODSET_Skin;
				Texture->CreateMips( 1, 1 );
				Texture->CreateColorRange();
				Mesh->Textures(i) = Texture;
			}
			else debugf( NAME_Log, TEXT("Error reading texture %s"), TexFile );
		}
		GMeshMem -= GMalloc->GetCurrentUsed();
		unguard;
	}
	Mesh->RotOrigin.Pitch = 0;
	Mesh->RotOrigin.Yaw = 0;
	Mesh->RotOrigin.Roll = 0;
	C3DMesh->Unknown264 = CharScale;
	{
		guard(ProcessLOD);
		if( LODInfo->LevelOfDetail )
			Ed->meshLODProcess( (ULodMesh*)Mesh, LODInfo );
		unguard;
	}
	{
		guard(PreProcessFixup);
		C3DMesh->Root.FindFxVerts( *C3DMesh );
		unguard;
	}
	{
		guard(EnptyVertList);
		Mesh->Verts.Empty();
		unguard;
	}
	{
		guard(TrimArrays);
		// Counting the mesh with Unknown04 set cuts each array's block
		// down to the elements it holds.
		C3DMEMORY Mem;
		Mem.Unknown04 = 1;
		Mem << *C3DMesh;
		unguard;
	}
	return Mesh;
	unguard;
}

/*-----------------------------------------------------------------------------
	Drawing interpolation paths.
-----------------------------------------------------------------------------*/

//
// Joins a level's interpolation points into paths and draws them. The
// points that share a tag, in order of Position, make a loop (their Prev
// and Next are set here); each leg is drawn, then the curve an actor
// interpolating along the path follows, with an arrow showing its rotation
// every fifth of a leg. Nothing calls it.
//
// FUNCTION: EDITOR 0x102070B0
void C3DDrawInterpolationPaths( UEditorEngine* Ed, UViewport* Viewport, FSceneNode* Frame )
{
	C3DSARRAY<FC3DPath> Paths;
	Paths.Init( 10, 0 );

	// Sort the points into paths by tag.
	for( INT iActor=0; iActor<Viewport->Actor->GetLevel()->Actors.Num(); iActor++ )
	{
		AActor* Actor = Viewport->Actor->GetLevel()->Actors(iActor);
		if( Actor )
		{
			C3DSTRING ClassName( appToAnsi(Actor->GetClass()->GetNameCPP()) );
			if( ClassName == "AInterpolationPoint" )
			{
				INT Index = -1;
				for( INT j=0; j<Paths.Num; j++ )
				{
					if( Paths[j].Tag == appToAnsi(*Actor->Tag) )
					{
						Index = j;
						break;
					}
				}
				if( Index == -1 )
				{
					Index = Paths.Add();
					Paths[Index].Tag = appToAnsi(*Actor->Tag);
				}
				INT k = Paths[Index].Points.Add();
				Paths[Index].Points[k].Actor = iActor;
				Paths[Index].Points[k].Position = ((AInterpolationPoint*)Actor)->Position;
			}
		}
	}

	// Order each path, and close it into a loop.
	INT i;
	for( i=0; i<Paths.Num; i++ )
		qsort( Paths[i].Points.Data, Paths[i].Points.Num, sizeof(FC3DPathPoint), ComparePathPoints );
	for( i=0; i<Paths.Num; i++ )
	{
		for( INT j=0; j<Paths[i].Points.Num; j++ )
		{
			AInterpolationPoint* Point = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j].Actor);
			AInterpolationPoint* Prev;
			AInterpolationPoint* Next;
			if( j==0 )
				Prev = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[Paths[i].Points.Num-1].Actor);
			else
				Prev = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j-1].Actor);
			if( j==Paths[i].Points.Num-1 )
				Next = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
			else
				Next = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j+1].Actor);
			Point->Next = Next;
			Point->Prev = Prev;
		}
	}

	// The legs.
	for( i=0; i<Paths.Num; i++ )
	{
		AInterpolationPoint* Point = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
		BYTE First = 1;
		for( AInterpolationPoint* Start=Point; Point!=Start || First; Point=Point->Next )
		{
			First = 0;
			Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Point->Location, Point->Next->Location );
		}
	}

	// The curve along them.
	for( i=0; i<Paths.Num; i++ )
	{
		FVector OldLocation(0,0,0);
		BYTE Begin = 1;
		FVector Location(0,0,0);
		FRotator Rotation;
		AInterpolationPoint* Point = (AInterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
		BYTE First = 1;
		for( AInterpolationPoint* Start=Point; Point!=Start || First; Point=Point->Next )
		{
			First = 0;
			for( FLOAT Alpha=0.0; Alpha<=1.0; Alpha+=0.2 )
			{
				if( Point && Point->Next )
				{
					if( Point->Prev && Point->Next->Next )
					{
						// Cubic spline.
						FLOAT W0 = Splerp(Alpha+1.0);
						FLOAT W1 = Splerp(Alpha+0.0);
						FLOAT W2 = Splerp(Alpha-1.0);
						FLOAT W3 = Splerp(Alpha-2.0);
						FLOAT RW = 1.0 / (W0 + W1 + W2 + W3);
						Location = (W0*Point->Prev->Location + W1*Point->Location + W2*Point->Next->Location + W3*Point->Next->Next->Location)*RW;
						Rotation = (W0*Point->Prev->Rotation + W1*Point->Rotation + W2*Point->Next->Rotation + W3*Point->Next->Next->Rotation)*RW;
						EMPTY_STATEMENTS(12)
					}
					else
					{
						// Linear.
						FLOAT W0 = 1.0 - Alpha;
						FLOAT W1 = Alpha;
						Location = W0*Point->Location + W1*Point->Next->Location;
						Rotation = W0*Point->Rotation + W1*Point->Next->Rotation;
					}
				}
				if( !Begin )
				{
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_AddWire.Plane(), LINE_None, OldLocation, Location );
					FCoords C = GMath.UnitCoords / Rotation;
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 + C.YAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 - C.YAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 + C.ZAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 - C.ZAxis * 16 );
				}
				OldLocation = Location;
				Begin = 0;
			}
		}
	}
}

// Declared here without the import attribute, so the call goes through the
// linker's thunk.
void C3DInterpolateRotation( FRotator& Rotation, ACTVE_InterpolationPoint* Point, FLOAT Alpha );

//
// The same for The Collective's interpolation points, whose curve turns
// as their paths do (C3DInterpolateRotation). Nothing calls it either.
//
// FUNCTION: EDITOR 0x10208C80
void C3DDrawCTVEInterpolationPaths( UEditorEngine* Ed, UViewport* Viewport, FSceneNode* Frame )
{
	C3DSARRAY<FC3DPath> Paths;
	Paths.Init( 10, 0 );

	// Sort the points into paths by tag.
	for( INT iActor=0; iActor<Viewport->Actor->GetLevel()->Actors.Num(); iActor++ )
	{
		AActor* Actor = Viewport->Actor->GetLevel()->Actors(iActor);
		if( Actor )
		{
			C3DSTRING ClassName( appToAnsi(Actor->GetClass()->GetNameCPP()) );
			if( ClassName == "ACTVE_InterpolationPoint" )
			{
				INT Index = -1;
				for( INT j=0; j<Paths.Num; j++ )
				{
					if( Paths[j].Tag == appToAnsi(*Actor->Tag) )
					{
						Index = j;
						break;
					}
				}
				if( Index == -1 )
				{
					Index = Paths.Add();
					Paths[Index].Tag = appToAnsi(*Actor->Tag);
				}
				INT k = Paths[Index].Points.Add();
				Paths[Index].Points[k].Actor = iActor;
				Paths[Index].Points[k].Position = ((ACTVE_InterpolationPoint*)Actor)->Position;
			}
		}
	}

	// Order each path, and close it into a loop.
	INT i;
	for( i=0; i<Paths.Num; i++ )
		qsort( Paths[i].Points.Data, Paths[i].Points.Num, sizeof(FC3DPathPoint), ComparePathPoints );
	for( i=0; i<Paths.Num; i++ )
	{
		for( INT j=0; j<Paths[i].Points.Num; j++ )
		{
			ACTVE_InterpolationPoint* Point = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j].Actor);
			ACTVE_InterpolationPoint* Prev;
			ACTVE_InterpolationPoint* Next;
			if( j==0 )
				Prev = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[Paths[i].Points.Num-1].Actor);
			else
				Prev = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j-1].Actor);
			if( j==Paths[i].Points.Num-1 )
				Next = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
			else
				Next = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[j+1].Actor);
			Point->Next = Next;
			Point->Prev = Prev;
		}
	}

	// The legs.
	for( i=0; i<Paths.Num; i++ )
	{
		ACTVE_InterpolationPoint* Point = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
		BYTE First = 1;
		for( ACTVE_InterpolationPoint* Start=Point; Point!=Start || First; Point=Point->Next )
		{
			First = 0;
			Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Point->Location, Point->Next->Location );
		}
	}

	// The curve along them.
	for( i=0; i<Paths.Num; i++ )
	{
		FVector OldLocation(0,0,0);
		BYTE Begin = 1;
		FVector Location(0,0,0);
		FRotator Rotation;
		ACTVE_InterpolationPoint* Point = (ACTVE_InterpolationPoint*)Viewport->Actor->GetLevel()->Actors(Paths[i].Points[0].Actor);
		BYTE First = 1;
		for( ACTVE_InterpolationPoint* Start=Point; Point!=Start || First; Point=Point->Next )
		{
			First = 0;
			for( FLOAT Alpha=0.0; Alpha<=1.0; Alpha+=0.2 )
			{
				if( Point && Point->Next )
				{
					if( Point->Prev && Point->Next->Next )
					{
						// Cubic spline.
						FLOAT W0 = Splerp(Alpha+1.0);
						FLOAT W1 = Splerp(Alpha+0.0);
						FLOAT W2 = Splerp(Alpha-1.0);
						FLOAT W3 = Splerp(Alpha-2.0);
						FLOAT RW = 1.0 / (W0 + W1 + W2 + W3);
						Location = (W0*Point->Prev->Location + W1*Point->Location + W2*Point->Next->Location + W3*Point->Next->Next->Location)*RW;
						C3DInterpolateRotation( Rotation, Point, Alpha );
						EMPTY_STATEMENTS(12)
					}
					else
					{
						// Linear.
						FLOAT W0 = 1.0 - Alpha;
						FLOAT W1 = Alpha;
						Location = W0*Point->Location + W1*Point->Next->Location;
						Rotation = W0*Point->Rotation + W1*Point->Next->Rotation;
					}
				}
				if( !Begin )
				{
					Viewport->RenDev->Draw3DLine( Frame, FColor(0,255,255).Plane(), LINE_None, OldLocation, Location );
					FCoords C = GMath.UnitCoords / Rotation;
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 + C.YAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 - C.YAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 + C.ZAxis * 16 );
					Viewport->RenDev->Draw3DLine( Frame, Ed->C_ActorArrow.Plane(), LINE_None, Location + C.XAxis * 48, Location + C.XAxis * 16 - C.ZAxis * 16 );
				}
				OldLocation = Location;
				Begin = 0;
			}
		}
	}
}

/*-----------------------------------------------------------------------------
	Splines and commanders.
-----------------------------------------------------------------------------*/

// Declared here without the import attribute, so calls go through the
// linker's thunk.
void C3DFixupCommander( ACTVE_Spline* Spline, ACTVE_Commander* Commander, INT Unused );

// Unhooks a spline or commander about to be deleted from the chains and
// links that refer to it.
// FUNCTION: EDITOR 0x1020A490
void C3DDestroyActor( AActor* Actor )
{
	guard(C3DDestroyActor);
	ULevel* Level = Actor->XLevel;
	if( Cast<ACTVE_Spline>(Actor) )
	{
		ACTVE_Spline* Spline = Cast<ACTVE_Spline>(Actor);
		GLog->Logf( TEXT("Destroying Spline") );
		if( Spline->Prev )
			Spline->Prev->Next = Spline->Next;
		if( Spline->Next )
		{
			Spline->Next->Prev = Spline->Prev;
			if( Spline->bHeadOfChain )
				Spline->Next->bHeadOfChain = 1;
		}
		if( Spline->Commander )
		{
			if( Spline->Next )
			{
				GLog->Logf( TEXT("Moving commander link to next spline") );
				Spline->Next->Commander = Spline->Commander;
				Spline->Commander->Spline = Spline->Next;
			}
			else
			{
				GLog->Logf( TEXT("Breaking commander link from spline") );
				Spline->Commander->Refs--;
				Spline->Commander->Spline = NULL;
			}
		}
		if( Spline->TangentActor )
			Level->DestroyActor( Spline->TangentActor );
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			if( Level->Actors(i) && Cast<ACTVE_Commander>(Level->Actors(i)) )
			{
				ACTVE_Commander* Commander = Cast<ACTVE_Commander>(Level->Actors(i));
				if( Commander->Closest==Spline )
					Commander->Closest = NULL;
			}
		}
	}
	else if( Cast<ACTVE_Commander>(Actor) )
	{
		ACTVE_Commander* Commander = Cast<ACTVE_Commander>(Actor);
		GLog->Logf( TEXT("Destroying Commander") );
		if( Commander->Next )
			Commander->Next->Refs--;
		if( Commander->Commander )
			Commander->Commander->Refs--;
		if( Commander->Spline )
		{
			Commander->Spline->Commander = Commander->Commander;
			if( Commander->Commander )
			{
				GLog->Logf( TEXT("Connecting spline to next commander") );
				Commander->Commander->Spline = Commander->Spline;
				Commander->Commander->Refs++;
			}
			else
			{
				GLog->Logf( TEXT("Removing spline to commander link") );
				Commander->Spline = NULL;
			}
		}
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			if( Level->Actors(i) && Level->Actors(i)!=Actor && Cast<ACTVE_Commander>(Level->Actors(i)) )
			{
				ACTVE_Commander* Other = Cast<ACTVE_Commander>(Level->Actors(i));
				if( Other->Next==Commander )
				{
					GLog->Logf( TEXT("Resolving commander-next link") );
					Other->Next = Commander->Next;
					if( Commander->Next )
						Commander->Next->Refs++;
				}
				if( Other->Commander==Commander )
				{
					GLog->Logf( TEXT("Resolving commander-commander link") );
					Other->Commander = Commander->Commander;
					if( Commander->Commander )
						Commander->Commander->Refs++;
				}
			}
		}
	}
	unguard;
}

// Hooks a commander onto the chain of commanders hanging off the head of a
// spline, or unhooks it if it is already there. Returns whether anything
// changed.
// FUNCTION: EDITOR 0x1020A9E0
static BYTE JoinSplineToCommander( ACTVE_Spline* Spline, ACTVE_Commander* Commander )
{
	guard(JoinSplineToCommander);
	ACTVE_Commander* Link = Spline->Commander;
	GLog->Logf( TEXT("Join Spline to Commander") );
	if( !Link && !Commander->Refs )
	{
		GLog->Logf( TEXT("Add commander to head of spline") );
		Spline->Commander = Commander;
		Commander->Spline = Spline;
		Commander->Refs++;
		return 1;
	}
	if( Link==Commander )
	{
		GLog->Logf( TEXT("Break commander from head of spline") );
		Spline->Commander = Commander->Commander;
		if( Commander->Commander )
		{
			Commander->Commander->Spline = Spline;
			Commander->Commander = NULL;
		}
		Commander->Refs--;
		Commander->Closest = NULL;
		Commander->Spline = NULL;
		return 1;
	}
	for( ; Link; Link=Link->Commander )
	{
		if( Link->Commander==Commander )
		{
			GLog->Logf( TEXT("Break commander from spline chain") );
			Link->Commander = Commander->Commander;
			Commander->Closest = NULL;
			Commander->Commander = NULL;
			Commander->Refs--;
			return 1;
		}
		if( !Link->Commander && !Commander->Refs )
		{
			GLog->Logf( TEXT("Add commander to spline chain") );
			Link->Commander = Commander;
			Commander->Refs++;
			return 1;
		}
	}
	return 0;
	unguard;
}

// Clicking with a spline or commander selected joins the clicked actor to
// the selected ones, or splits them apart if they were already joined.
// FUNCTION: EDITOR 0x1020AC30
void C3DJoinActors( AActor* Actor )
{
	guard(C3DJoinActors);
	ULevel* Level = Actor->XLevel;
	if( Cast<ACTVE_Spline>(Actor) )
	{
		GLog->Logf( TEXT("Trying to join spline to actor") );
		ACTVE_Spline* Spline = Cast<ACTVE_Spline>(Actor);
		ACTVE_Spline* Other = NULL;
		INT i;

		// Join to, or break from, the end of a selected chain.
		for( i=0; i<Level->Actors.Num(); i++ )
		{
			if( Level->Actors(i) && Cast<ACTVE_Spline>(Level->Actors(i)) && Level->Actors(i)!=Spline && Level->Actors(i)->bSelected )
			{
				Other = Cast<ACTVE_Spline>(Level->Actors(i));
				if( Other->Next==Spline )
				{
					Spline->Prev = NULL;
					Other->Next = NULL;
					Other->bHeadOfChain = 0;
					GLog->Logf( TEXT("Break %s From End %s"), Spline->GetName(), Other->GetName() );
					break;
				}
				else if( !Other->Next && !Spline->Prev )
				{
					Other->Next = Spline;
					Spline->Prev = Other;
					GLog->Logf( TEXT("Join %s To End %s"), Spline->GetName(), Other->GetName() );
					break;
				}
			}
		}

		// Otherwise to, or from, the beginning of one.
		if( i==Level->Actors.Num() )
		{
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				if( Level->Actors(i) && Cast<ACTVE_Spline>(Level->Actors(i)) && Level->Actors(i)!=Spline && Level->Actors(i)->bSelected )
				{
					Other = Cast<ACTVE_Spline>(Level->Actors(i));
					if( Other->Prev==Spline )
					{
						Spline->Next = NULL;
						Other->Prev = NULL;
						Spline->bHeadOfChain = 0;
						GLog->Logf( TEXT("Break %s From Beginning %s"), Spline->GetName(), Other->GetName() );
						break;
					}
					else if( !Other->Prev && !Spline->Next )
					{
						Other->Prev = Spline;
						Spline->Next = Other;
						GLog->Logf( TEXT("Join %s To Beginning %s"), Spline->GetName(), Other->GetName() );
						break;
					}
				}
			}
		}

		// Each chain touched gets exactly one head again.
		if( i!=Level->Actors.Num() )
		{
			ACTVE_Spline* Head;
			ACTVE_Spline* S;
			for( S=Spline; !S->bHeadOfChain && S->Prev && S->Prev!=Spline; S=S->Prev );
			Head = S;
			S->bHeadOfChain = 1;
			while( (S=S->Next)!=NULL && S!=Head )
				S->bHeadOfChain = 0;
			for( S=Other; !S->bHeadOfChain && S->Prev && S->Prev!=Other; S=S->Prev );
			Head = S;
			S->bHeadOfChain = 1;
			for( S=S->Next; S && S!=Head; S=S->Next )
				S->bHeadOfChain = 0;
		}

		// Then hook the selected commanders onto the chain's head.
		ACTVE_Spline* Head = Cast<ACTVE_Spline>(Actor);
		while( !Head->bHeadOfChain )
			Head = Head->Prev;
		for( i=0; i<Level->Actors.Num(); i++ )
			if( Level->Actors(i) && Level->Actors(i)!=Actor && Level->Actors(i)->bSelected && Cast<ACTVE_Commander>(Level->Actors(i)) )
				if( JoinSplineToCommander( Head, Cast<ACTVE_Commander>(Level->Actors(i)) ) )
					break;
	}
	else if( Cast<ACTVE_Commander>(Actor) )
	{
		ACTVE_Commander* Commander = Cast<ACTVE_Commander>(Actor);
		GLog->Logf( TEXT("Trying to join commander to actor") );
		INT i;
		for( i=0; i<Level->Actors.Num(); i++ )
		{
			if( Level->Actors(i) && Level->Actors(i)!=Actor && Level->Actors(i)->bSelected )
			{
				if( Cast<ACTVE_Commander>(Level->Actors(i)) )
				{
					ACTVE_Commander* Other = Cast<ACTVE_Commander>(Level->Actors(i));
					if( Other->Next==Commander )
					{
						GLog->Logf( TEXT("Break commander from end of next chain") );
						Other->Next = NULL;
						Commander->Refs--;
						break;
					}
					else if( Commander->Next==Other )
					{
						GLog->Logf( TEXT("Break commander from beginning of next chain") );
						Commander->Next = NULL;
						Other->Refs--;
						break;
					}
					else if( !Other->Next && !Commander->Refs )
					{
						GLog->Logf( TEXT("Add commander to end of next chain") );
						Other->Next = Commander;
						Commander->Refs++;
						break;
					}
				}
				else if( Cast<ACTVE_Spline>(Level->Actors(i)) )
				{
					ACTVE_Spline* Head = Cast<ACTVE_Spline>(Level->Actors(i));
					while( !Head->bHeadOfChain )
						Head = Head->Prev;
					JoinSplineToCommander( Head, Commander );
				}
			}
		}
		if( i==Level->Actors.Num() && !Commander->Next )
		{
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				if( Level->Actors(i) && Cast<ACTVE_Commander>(Level->Actors(i)) && Level->Actors(i)!=Actor && Level->Actors(i)->bSelected && !Cast<ACTVE_Commander>(Level->Actors(i))->Refs )
				{
					GLog->Logf( TEXT("Add commander to beginning of next chain") );
					Commander->Next = Cast<ACTVE_Commander>(Level->Actors(i));
					Cast<ACTVE_Commander>(Level->Actors(i))->Refs++;
					break;
				}
			}
		}
	}
	unguard;
}

// Ctrl-Alt dragging moves the start and stop times of the selected
// commanders along their splines, or the time marker of a selected
// chain's head. Returns whether anything moved.
// FUNCTION: EDITOR 0x1020B670
BYTE C3DAdjustCommander( ULevel* Level, FLOAT Delta )
{
	guard(C3DAdjustCommander);
	BYTE Adjusted = 0;
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		if( !Level->Actors(i) )
			continue;
		if( Cast<ACTVE_Commander>(Level->Actors(i)) && Cast<ACTVE_Commander>(Level->Actors(i))->Spline )
		{
			ACTVE_Commander* Commander = Cast<ACTVE_Commander>(Level->Actors(i));
			ACTVE_Spline* Spline = Commander->Spline;
			for( ; Commander; Commander=Commander->Commander )
			{
				if( Commander->bSelected )
				{
					Commander->StartTime += Delta*0.01;
					if( Commander->StartTime < 0.0 )
						Commander->StartTime = 0;
					if( Commander->StartTime > Spline->MaxTime )
						Commander->StartTime = Spline->MaxTime;
					if( Commander->StopTime >= 0 )
					{
						Commander->StopTime += Delta*0.01;
						if( Commander->StopTime < 0.0 )
							Commander->StopTime = 0;
						if( Commander->StopTime > Spline->MaxTime )
							Commander->StopTime = Spline->MaxTime;
					}
					C3DFixupCommander( Spline, Commander, 0 );
					Adjusted = 1;
				}
			}
		}
		else if( Level->Actors(i)->bSelected && Cast<ACTVE_Spline>(Level->Actors(i)) )
		{
			ACTVE_Spline* Spline = Cast<ACTVE_Spline>(Level->Actors(i));
			if( Spline->bHeadOfChain )
			{
				Spline->Time += Delta*0.01;
				if( Spline->Time < 0.0 )
					Spline->Time = 0;
				if( Spline->Time > Spline->MaxTime )
					Spline->Time = Spline->MaxTime;
				Adjusted = 1;
			}
		}
	}
	return Adjusted;
	unguard;
}

// Clicking a spline: if it was selected, its whole chain becomes so;
// otherwise the run between the selected splines nearest it, before and
// after, does.
// FUNCTION: EDITOR 0x1020BA10
void C3DSelectSpline( AActor* Actor )
{
	guard(C3DSelectChain);
	ACTVE_Spline* Spline = Cast<ACTVE_Spline>(Actor);
	if( Spline->bSelected )
	{
		while( Spline->Prev && !Spline->bHeadOfChain )
			Spline = Spline->Prev;
		do
		{
			Spline->bSelected = 1;
			Spline = Spline->Next;
		} while( Spline && !Spline->bHeadOfChain );
	}
	else
	{
		ACTVE_Spline* First = Spline;
		ACTVE_Spline* Last  = Spline;
		ACTVE_Spline* S;
		for( S=Spline; S; S=S->Prev )
		{
			if( S->bSelected )
				First = S;
			if( S->bHeadOfChain )
				break;
		}
		for( S=Cast<ACTVE_Spline>(Actor); S; )
		{
			if( S->bSelected )
				Last = S;
			S = S->Next;
			if( !S || S->bHeadOfChain )
				break;
		}
		Last->bSelected = 1;
		for( ; First!=Last; First=First->Next )
			First->bSelected = 1;
	}
	unguard;
}
