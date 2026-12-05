/*=============================================================================
	UnMeshEd.cpp: importing vertex-animated meshes, and their bounds.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	The source files' formats.

	A mesh comes as two files: the data file holds the triangles, the
	animation file every frame's vertices.
-----------------------------------------------------------------------------*/

// The data file's header.
struct FJSDataHeader
{
	_WORD	NumPolys;
	_WORD	NumVertices;
	_WORD	BogusRot;
	_WORD	BogusFrame;
	DWORD	BogusNormX,BogusNormY,BogusNormZ;
	DWORD	FixScale;
	DWORD	Unused1,Unused2,Unused3;
};

// The animation file's header.
struct FJSAnivHeader
{
	_WORD	NumFrames;		// How many frames follow.
	_WORD	FrameSize;		// Bytes per frame.
};

// One triangle in the data file.
struct FJSMeshTri
{
	_WORD		iVertex[3];		// Its corners.
	BYTE		Type;			// Its kind (below) and effect flags.
	BYTE		Color;			// Unused here.
	FMeshUV		Tex[3];			// Texture coordinates at the corners.
	BYTE		TextureNum;		// Which of the mesh's textures.
	BYTE		Flags;			// Unused here.
};

// A triangle's kind, in the low four bits of its type.
enum EJSMeshTriType
{
	MTT_Normal				= 0,
	MTT_NormalTwoSided		= 1,
	MTT_Translucent			= 2,
	MTT_Masked				= 3,
	MTT_Modulate			= 4,
	MTT_Placeholder			= 8,

	// Effects, in the high four.
	MTT_Unlit				= 16,
	MTT_Flat				= 32,
	MTT_Environment			= 64,
	MTT_NoSmooth			= 128,
};

/*-----------------------------------------------------------------------------
	Importing.
-----------------------------------------------------------------------------*/

// Orders triangles so that those drawn alike are together: opaque first,
// then by texture, then by flags.
// FUNCTION: EDITOR 0x102A56B0
static QSORT_RETURN CDECL CompareTris( const FMeshTri* A, const FMeshTri* B )
{
	if     ( (A->PolyFlags&PF_Translucent) > (B->PolyFlags&PF_Translucent) ) return  1;
	else if( (A->PolyFlags&PF_Translucent) < (B->PolyFlags&PF_Translucent) ) return -1;
	else if( A->TextureIndex               > B->TextureIndex               ) return  1;
	else if( A->TextureIndex               < B->TextureIndex               ) return -1;
	else if( A->PolyFlags                  > B->PolyFlags                  ) return  1;
	else if( A->PolyFlags                  < B->PolyFlags                  ) return -1;
	else                                                                     return  0;
}

// Calibration only: VC6 orders some reloads by how many symbols are declared
// before a function, and an empty struct counts as eight.
struct FMeshImportSymbolCount {};

//
// Make a mesh (or a mesh with levels of detail) called MeshName in InParent
// from an animation file and a data file.
//
// FUNCTION: EDITOR 0x102A4B20
void UEditorEngine::meshImport
(
	const TCHAR*		MeshName,
	UObject*			InParent,
	const TCHAR*		AnivFname,
	const TCHAR*		DataFname,
	UBOOL				Unmirror,
	UBOOL				ZeroTex,
	INT					UnMirrorTex,
	ULODProcessInfo*	LODInfo
)
{
	guard(UEditorEngine::meshImport);

	UMesh*			Mesh;
	FArchive*		AnivFile;
	FArchive*		DataFile;
	FJSDataHeader	JSDataHdr;
	FJSAnivHeader	JSAnivHdr;
	INT				i;
	INT				Ok = 0;
	INT				MaxTextureIndex = 0;

	debugf( NAME_Log, TEXT("Importing %s"), MeshName );
	GWarn->BeginSlowTask( TEXT("Importing mesh"), 1, 0 );
	GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Reading files") );

	// Both files, and their headers.
	AnivFile = GFileManager->CreateFileReader( AnivFname, 0, GLog );
	if( !AnivFile )
	{
		debugf( NAME_Log, TEXT("Error opening file %s"), AnivFname );
		goto Out1;
	}
	AnivFile->Serialize( &JSAnivHdr, sizeof(FJSAnivHeader) );
	if( AnivFile->IsError() )
	{
		debugf( NAME_Log, TEXT("Error reading %s"), AnivFname );
		goto Out2;
	}
	DataFile = GFileManager->CreateFileReader( DataFname, 0, GLog );
	if( !DataFile )
	{
		debugf( NAME_Log, TEXT("Error opening file %s"), DataFname );
		goto Out2;
	}
	DataFile->Serialize( &JSDataHdr, sizeof(FJSDataHeader) );
	if( DataFile->IsError() )
	{
		debugf( NAME_Log, TEXT("Error reading %s"), DataFname );
		goto Out3;
	}

	// The mesh.
	if( !LODInfo->LevelOfDetail )
		Mesh = new( InParent, MeshName, RF_Public|RF_Standalone )UMesh( JSDataHdr.NumPolys, JSDataHdr.NumVertices, JSAnivHdr.NumFrames );
	else
		Mesh = new( InParent, MeshName, RF_Public|RF_Standalone )ULodMesh( JSDataHdr.NumPolys, JSDataHdr.NumVertices, JSAnivHdr.NumFrames );

	debugf(NAME_Log,TEXT(" * Triangles  %i"),Mesh->Tris.Num());
	debugf(NAME_Log,TEXT(" * Vertices   %i"),Mesh->FrameVerts);
	debugf(NAME_Log,TEXT(" * AnimFrames %i"),Mesh->AnimFrames);
	debugf(NAME_Log,TEXT(" * FrameSize  %i"),JSAnivHdr.FrameSize);
	debugf(NAME_Log,TEXT(" * AnimSeqs   %i"),Mesh->AnimSeqs.Num());

	// The triangles.
	debugf( NAME_Log, TEXT("Importing triangles") );
	GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Importing Triangles") );
	DataFile->Seek( DataFile->Tell() + 12 );
	for( i=0; i<Mesh->Tris.Num(); i++ )
	{
		guard(Importing triangles);

		FJSMeshTri Tri;
		DataFile->Serialize( &Tri, sizeof(Tri) );
		if( DataFile->IsError() )
		{
			debugf( NAME_Log, TEXT("Error processing %s"), DataFname );
			goto Out4;
		}

		// Mirroring reverses the winding, and flips the chosen texture.
		if( Unmirror )
		{
			Exchange( Tri.iVertex[1], Tri.iVertex[2] );
			Exchange( Tri.Tex    [1], Tri.Tex    [2] );
			if( Tri.TextureNum == UnMirrorTex )
			{
				Tri.Tex[0].U = 255 - Tri.Tex[0].U;
				Tri.Tex[1].U = 255 - Tri.Tex[1].U;
				Tri.Tex[2].U = 255 - Tri.Tex[2].U;
			}
		}
		if( ZeroTex )
		{
			Tri.TextureNum = 0;
		}

		Mesh->Tris(i).iVertex[0]	= Tri.iVertex[0];
		Mesh->Tris(i).iVertex[1]	= Tri.iVertex[1];
		Mesh->Tris(i).iVertex[2]	= Tri.iVertex[2];
		Mesh->Tris(i).Tex[0]		= Tri.Tex[0];
		Mesh->Tris(i).Tex[1]		= Tri.Tex[1];
		Mesh->Tris(i).Tex[2]		= Tri.Tex[2];
		Mesh->Tris(i).TextureIndex	= Tri.TextureNum;
		MaxTextureIndex = Max<INT>(MaxTextureIndex,Tri.TextureNum);
		while( Tri.TextureNum >= Mesh->Textures.Num() )
			Mesh->Textures.AddItem( NULL );

		// Its kind decides how it is drawn.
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

		unguard;
	}
	appQsort( &Mesh->Tris(0), Mesh->Tris.Num(), sizeof(Mesh->Tris(0)), (QSORT_COMPARE)CompareTris );

	// A level of detail per texture.
	for( i=0; i<MaxTextureIndex+1; i++ )
	{
		Mesh->TextureLOD.Add();
		Mesh->Textures.Add( 0 );
	}

	// Every frame's vertices.
	debugf( NAME_Log, TEXT("Importing vertices") );
	GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Importing Vertices") );
	for( i=0; i<Mesh->AnimFrames; i++ )
	{
		guard(Importing animation frames);
		AnivFile->Serialize( &Mesh->Verts(i * Mesh->FrameVerts), sizeof(FMeshVert) * Mesh->FrameVerts );
		if( AnivFile->IsError() )
		{
			debugf( NAME_Log, TEXT("Vertex error in mesh %s, frame %i: expecting %i verts"), AnivFname, i, Mesh->FrameVerts );
			break;
		}
		if( Unmirror )
			for( INT j=0; j<Mesh->FrameVerts; j++ )
				Mesh->Verts(i * Mesh->FrameVerts + j).X *= -1;
		AnivFile->Seek( AnivFile->Tell() + JSAnivHdr.FrameSize - Mesh->FrameVerts * sizeof(FMeshVert) );
		unguard;
	}

	// Which triangles use each vertex.
	if( !LODInfo->LevelOfDetail )
	{
		GWarn->StatusUpdatef( i, Mesh->FrameVerts, TEXT("%s"), TEXT("Linking mesh") );
		for( i=0; i<Mesh->FrameVerts; i++ )
		{
			guard(ImportingVertices);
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
			unguard;
		}
		debugf( NAME_Log, TEXT("Made %i links"), Mesh->VertLinks.Num() );
	}

	// Bounds, then the levels of detail, which need them.
	meshBuildBounds(Mesh);
	if( LODInfo->LevelOfDetail )
		meshLODProcess( (ULodMesh*)Mesh, LODInfo );

	Ok = 1;
	Out4: if (!Ok) {delete Mesh;}
	Out3: delete DataFile;
	Out2: delete AnivFile;
	Out1: GWarn->EndSlowTask();
	unguard;
}

/*-----------------------------------------------------------------------------
	Bounds.
-----------------------------------------------------------------------------*/

//
// A box and a sphere around each frame, and around all of them.
//
// FUNCTION: EDITOR 0x102A5730
void UEditorEngine::meshBuildBounds( UMesh* Mesh )
{
	guard(UEditorEngine::meshBuildBounds);
	GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Bounding mesh") );

	TArray<FVector> AllFrames;
	for( INT i=0; i<Mesh->AnimFrames; i++ )
	{
		TArray<FVector> OneFrame;
		for( INT j=0; j<Mesh->FrameVerts; j++ )
		{
			FVector Vertex = Mesh->Verts( i * Mesh->FrameVerts + j ).Vector();
			OneFrame .AddItem( Vertex );
			AllFrames.AddItem( Vertex );
		}
		Mesh->BoundingBoxes  (i) = FBox   ( &OneFrame(0), OneFrame.Num() );
		Mesh->BoundingSpheres(i) = FSphere( &OneFrame(0), OneFrame.Num() );
	}
	Mesh->BoundingBox    = FBox   ( &AllFrames(0), AllFrames.Num() );
	Mesh->BoundingSphere = FSphere( &AllFrames(0), AllFrames.Num() );

	debugf
	(
		NAME_Log,
		TEXT("BoundingBox (%f,%f,%f)-(%f,%f,%f) BoundingSphere (%f,%f,%f) %f"),
		Mesh->BoundingBox.Min.X,
		Mesh->BoundingBox.Min.Y,
		Mesh->BoundingBox.Min.Z,
		Mesh->BoundingBox.Max.X,
		Mesh->BoundingBox.Max.Y,
		Mesh->BoundingBox.Max.Z,
		Mesh->BoundingSphere.X,
		Mesh->BoundingSphere.Y,
		Mesh->BoundingSphere.Z,
		Mesh->BoundingSphere.W
	);
	unguard;
}
