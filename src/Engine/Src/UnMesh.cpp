/*=============================================================================
	UnMesh.cpp: Vertex animated meshes.
=============================================================================*/

#include "EnginePrivate.h"

// C3DEngine.cpp.
void C3DGetFrame( UMesh* Mesh, AActor* Owner, FCoords& Coords, FVector* Verts, INT Size, UC3DMESHSTATE* State, bool UseLod, INT& LODRequest );

/*-----------------------------------------------------------------------------
	UMesh object implementation.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x1040FA50
UMesh::UMesh()
{
	guard(UMesh::UMesh);

	// The C3D mesh.
	bC3D			= 0;
	C3DMesh			= NULL;

	// Scaling.
	Scale			= FVector(1.f,1.f,1.f);
	Origin			= FVector(0.f,0.f,0.f);
	RotOrigin		= FRotator(0.f,0.f,0.f);

	// Flags.
	AndFlags		= ~(DWORD)0;
	OrFlags			= 0;

	unguardobj;
}

// FUNCTION: ENGINE 0x1040FCE0
void UMesh::Serialize( FArchive& Ar )
{
	guard(UMesh::Serialize);
	Super::Serialize(Ar);

	Ar << Verts;
	Ar << Tris;
	Ar << AnimSeqs;
	Ar << Connects << BoundingBox << BoundingSphere << VertLinks << Textures;

	// The C3D mesh.
	Ar << bC3D;
	if( bC3D )
	{
		if( Ar.IsLoading() )
			C3DMesh = new C3DMESH;
		Ar << *C3DMesh;
	}

	Ar << BoundingBoxes << BoundingSpheres;
	Ar << FrameVerts << AnimFrames;
	Ar << AndFlags << OrFlags;
	Ar << Scale << Origin << RotOrigin;
	Ar << CurPoly << CurVertex;
	if( Ar.Ver()==65 )
		{FLOAT F; Ar << F;}
	if( Ar.Ver()>=66 )
		Ar << TextureLOD;

	unguardobj;
}

// FUNCTION: ENGINE 0x104100A0
void UMesh::SetScale( FVector NewScale )
{
	Scale = NewScale;
}
IMPLEMENT_CLASS(UMesh);

/*-----------------------------------------------------------------------------
	UMesh collision interface.
-----------------------------------------------------------------------------*/

//
// The bounds of the owner's mesh in the world.
//
// FUNCTION: ENGINE 0x104101B0
FBox UMesh::GetRenderBoundingBox( const AActor* Owner, UBOOL Exact )
{
	guard(UMesh::GetRenderBoundingBox);
	FBox Bound;

	if( bC3D )
	{
		// The bounds of the pose, with the axes as Unreal's.
		Bound.Min.X = -Owner->C3DOurMeshState->Bounds2.Max.z;
		Bound.Min.Y = -Owner->C3DOurMeshState->Bounds2.Max.x;
		Bound.Min.Z =  Owner->C3DOurMeshState->Bounds2.Min.y;
		Bound.Max.X = -Owner->C3DOurMeshState->Bounds2.Min.z;
		Bound.Max.Y = -Owner->C3DOurMeshState->Bounds2.Min.x;
		Bound.Max.Z =  Owner->C3DOurMeshState->Bounds2.Max.y;

		FLOAT DrawScale = Owner->bParticles ? 1.5 : Owner->DrawScale;
		Bound = FBox( Owner->AxisScale*DrawScale*(Bound.Min - Origin), Owner->AxisScale*DrawScale*(Bound.Max - Origin) ).ExpandBy(1.0);
		FCoords Coords = GMath.UnitCoords / RotOrigin / Owner->PreRotate / Owner->Rotation;
		Coords.Origin  = Owner->Location + Owner->PrePivot;
		return Bound.TransformBy( Coords.Transpose() );
	}
	else
	{
		// Between which frames.
		INT iFrame1 = 0, iFrame2 = 0;
		const FMeshAnimSeq* Seq = GetAnimSeq( Owner->AnimSequence );
		if( Seq && Owner->AnimFrame>=0.0 )
		{
			// What holds both.
			INT iFrame = appFloor((Owner->AnimFrame+1.0) * Seq->NumFrames);
			iFrame1    = Seq->StartFrame + ((iFrame + 0) % Seq->NumFrames);
			iFrame2    = Seq->StartFrame + ((iFrame + 1) % Seq->NumFrames);
			Bound      = BoundingBoxes(iFrame1) + BoundingBoxes(iFrame2);
		}
		else
		{
			// Tweening, perhaps from anywhere.
			Bound = BoundingBox;
		}

		// Put it where the owner is.
		FLOAT DrawScale = Owner->bParticles ? 1.5 : Owner->DrawScale;
		Bound = FBox( Owner->AxisScale*Scale*DrawScale*(Bound.Min - Origin), Owner->AxisScale*Scale*DrawScale*(Bound.Max - Origin) ).ExpandBy(1.0);
		FCoords Coords = GMath.UnitCoords / RotOrigin / Owner->PreRotate / Owner->Rotation;
		Coords.Origin  = Owner->Location + Owner->PrePivot;
		return Bound.TransformBy( Coords.Transpose() );
	}
	unguardobj;
}

//
// Meshes have no bounding spheres.
//
// FUNCTION: ENGINE 0x10410C50
FSphere UMesh::GetRenderBoundingSphere( const AActor* Owner, UBOOL Exact )
{
	guard(UMesh::GetRenderBoundingSphere);
	return FSphere(0);
	unguardobj;
}

//
// Check a line or a box against the owner's cylinder.
//
// FUNCTION: ENGINE 0x10410CC0
UBOOL UMesh::LineCheck
(
	FCheckResult&	Result,
	AActor*			Owner,
	FVector			End,
	FVector			Start,
	FVector			Size,
	DWORD			ExtraNodeFlags
)
{
	guard(UMesh::LineCheck);
	if( Size != FVector(0,0,0) )
		return UPrimitive::LineCheck( Result, Owner, End, Start, Size, ExtraNodeFlags );
	else
		return UPrimitive::LineCheck( Result, Owner, End, Start, FVector(0,0,0), ExtraNodeFlags );
	unguardobj;
}

/*-----------------------------------------------------------------------------
	3DNow! code.
-----------------------------------------------------------------------------*/

// The compiler knows MMX but not 3DNow!, so these are put together from bytes.
#define FEMMS				__asm _emit 0x0F __asm _emit 0x0E
#define AMD3D(op,d,s)		__asm _emit 0x0F __asm _emit 0x0F __asm _emit 0xC0|(d<<3)|s __asm _emit op
#define PI2FD(d,s)			AMD3D(0x0D,d,s)
#define PFSUB(d,s)			AMD3D(0x9A,d,s)
#define PFADD(d,s)			AMD3D(0x9E,d,s)
#define PFSUBR(d,s)			AMD3D(0xAA,d,s)
#define PFACC(d,s)			AMD3D(0xAE,d,s)
#define PFMUL(d,s)			AMD3D(0xB4,d,s)

#pragma warning( disable : 4799 )	// No emms: the loops end with femms.

//
// Interpolate the vertices between two frames, keep them, and transform them.
//
inline void AMD3DInterpolate
(
	FMeshVert*	MeshVertex1,
	FMeshVert*	MeshVertex2,
	INT			Count,
	FVector&	Origin,
	FLOAT		InAlpha,
	FCoords&	Coords,
	FVector*	CachedVerts,
	FVector*	ResultVerts,
	INT			VertSize
)
{
	FVector CombinedOrigin;
	FLOAT Alpha = InAlpha;
	struct {INT X, Y;} Vert1, Vert2;
	__asm
	{
		FEMMS

		// The mesh's origin and the coordinates' are taken off together.
		mov			ebx, Origin
		mov			edx, Coords
		movq		mm2, [ebx]FVector.X
		movq		mm4, [edx]FCoords.Origin.X
		PFADD		(4,2)
		movd		mm3, [ebx]FVector.Z
		movd		mm5, [edx]FCoords.Origin.Z
		PFADD		(5,3)
		movq		CombinedOrigin.X, mm4
		movd		CombinedOrigin.Z, mm5

		mov			eax, MeshVertex1
		mov			ecx, Count
		mov			esi, ResultVerts
		mov			edi, CachedVerts
		sub			esi, 4
		cmp			ecx, 0
		jz			Finished

	NextVert:
		mov			Count, ecx
		movd		mm7, Alpha

		// Unpack the first frame's vertex.
		mov			ebx, [eax]
		shl			ebx, 21
		sar			ebx, 21
		mov			ecx, [eax]
		mov			Vert1.X, ebx
		shl			ecx, 10
		sar			ecx, 21
		mov			edx, [eax]
		mov			Vert1.Y, ecx
		add			eax, TYPE FMeshVert
		mov			ebx, MeshVertex2
		mov			MeshVertex1, eax
		sar			edx, 22
		movq		mm0, Vert1.X
		movd		mm1, edx

		// Unpack the second frame's.
		mov			ecx, [ebx]
		shl			ecx, 21
		sar			ecx, 21
		mov			eax, [ebx]
		mov			Vert2.X, ecx
		shl			eax, 10
		sar			eax, 21
		mov			edx, [ebx]
		mov			Vert2.Y, eax
		add			ebx, TYPE FMeshVert
		sar			edx, 22
		mov			MeshVertex2, ebx
		movq		mm2, Vert2.X
		movd		mm3, edx

		// Make floats of them and interpolate: X and Y in mm0, Z in mm1.
		PI2FD		(0,0)
		mov			ecx, Coords
		PI2FD		(2,2)
		punpckldq	mm7, mm7
		PFSUB		(2,0)
		PI2FD		(1,1)
		PFMUL		(2,7)
		PI2FD		(3,3)
		PFSUB		(3,1)
		movq		mm4, CombinedOrigin.X
		PFMUL		(3,7)
		movd		mm5, CombinedOrigin.Z
		PFADD		(0,2)
		movq		mm6, [ecx]FCoords.XAxis.X
		PFADD		(1,3)
		movd		mm7, [ecx]FCoords.XAxis.Z

		// Take off the origin, multiply by the axes, keep the vertex.
		PFSUBR		(4,0)
		movq		mm2, [ecx]FCoords.YAxis.X
		PFSUBR		(5,1)
		movd		mm3, [ecx]FCoords.YAxis.Z
		PFMUL		(6,4)
		movq		[edi]FVector.X, mm0
		PFMUL		(7,5)
		movq		mm0, [ecx]FCoords.ZAxis.X
		PFMUL		(2,4)
		movd		[edi]FVector.Z, mm1
		PFMUL		(3,5)
		movd		mm1, [ecx]FCoords.ZAxis.Z
		PFMUL		(4,0)
		PFACC		(6,2)
		punpckldq	mm7, mm3
		PFMUL		(5,1)
		PFACC		(4,4)
		mov			ecx, Count
		PFADD		(6,7)
		mov			eax, MeshVertex1
		PFADD		(5,4)
		add			edi, TYPE FVector
		movq		[esi+4]FVector.X, mm6
		movd		[esi+4]FVector.Z, mm5
		add			esi, VertSize
		dec			ecx
		jnz			NextVert
	Finished:
		FEMMS
	}
}

//
// Move the kept vertices towards a frame, and transform them.
//
inline void AMD3DTween
(
	FMeshVert*	MeshVertex,
	INT			Count,
	FVector&	Origin,
	FLOAT		InAlpha,
	FCoords&	Coords,
	FVector*	CachedVerts,
	FVector*	ResultVerts,
	INT			VertSize
)
{
	FVector CombinedOrigin;
	FLOAT Alpha = InAlpha;
	struct {INT X, Y;} Vert;
	__asm
	{
		FEMMS

		// The mesh's origin and the coordinates' are taken off together.
		mov			ebx, Origin
		mov			edx, Coords
		movq		mm2, [ebx]FVector.X
		movq		mm4, [edx]FCoords.Origin.X
		PFADD		(4,2)
		movd		mm3, [ebx]FVector.Z
		movd		mm5, [edx]FCoords.Origin.Z
		PFADD		(5,3)
		movq		CombinedOrigin.X, mm4
		movd		CombinedOrigin.Z, mm5

		mov			eax, MeshVertex
		mov			ecx, Count
		mov			esi, ResultVerts
		mov			edi, CachedVerts
		sub			esi, 4
		cmp			ecx, 0
		jz			Finished

	NextVert:
		mov			Count, ecx
		movd		mm7, Alpha

		// Unpack the frame's vertex.
		mov			ebx, [eax]
		shl			ebx, 21
		sar			ebx, 21
		mov			ecx, [eax]
		mov			Vert.X, ebx
		shl			ecx, 10
		sar			ecx, 21
		mov			edx, [eax]
		mov			Vert.Y, ecx
		add			eax, TYPE FMeshVert
		mov			MeshVertex, eax
		sar			edx, 22
		movq		mm2, Vert.X
		movd		mm3, edx

		// Interpolate from the kept one: X and Y in mm0, Z in mm1.
		movq		mm0, [edi]FVector.X
		mov			ecx, Coords
		PI2FD		(2,2)
		punpckldq	mm7, mm7
		PFSUB		(2,0)
		movd		mm1, [edi]FVector.Z
		PFMUL		(2,7)
		PI2FD		(3,3)
		PFSUB		(3,1)
		movq		mm4, CombinedOrigin.X
		PFMUL		(3,7)
		movd		mm5, CombinedOrigin.Z
		PFADD		(0,2)
		movq		mm6, [ecx]FCoords.XAxis.X
		PFADD		(1,3)
		movd		mm7, [ecx]FCoords.XAxis.Z

		// Take off the origin, multiply by the axes, keep the vertex.
		PFSUBR		(4,0)
		movq		mm2, [ecx]FCoords.YAxis.X
		PFSUBR		(5,1)
		movd		mm3, [ecx]FCoords.YAxis.Z
		PFMUL		(6,4)
		movq		[edi]FVector.X, mm0
		PFMUL		(7,5)
		movq		mm0, [ecx]FCoords.ZAxis.X
		PFMUL		(2,4)
		movd		[edi]FVector.Z, mm1
		PFMUL		(3,5)
		movd		mm1, [ecx]FCoords.ZAxis.Z
		PFMUL		(4,0)
		PFACC		(6,2)
		punpckldq	mm7, mm3
		PFMUL		(5,1)
		PFACC		(4,4)
		mov			ecx, Count
		PFADD		(6,7)
		mov			eax, MeshVertex
		PFADD		(5,4)
		add			edi, TYPE FVector
		movq		[esi+4]FVector.X, mm6
		movd		[esi+4]FVector.Z, mm5
		add			esi, VertSize
		dec			ecx
		jnz			NextVert
	Finished:
		FEMMS
	}
}

//
// GetFrame with 3DNow! instructions.
//
// FUNCTION: ENGINE 0x10410E90
void UMesh::AMD3DGetFrame( FVector* ResultVerts, INT Size, FCoords Coords, AActor* Owner )
{
	guard(UMesh::AMD3DGetFrame);

	// Get the cached frame.
	FMemCache::FCacheItem* Item = NULL;
	UBOOL WasCached = 1;
	QWORD CacheID = MakeCacheID( CID_TweenAnim, Owner, NULL );
	BYTE* Mem = GCache.Get( CacheID, Item );
	if( Mem==NULL || *(UMesh**)Mem!=this )
	{
		if( Mem != NULL )
		{
			// The actor has another mesh now.
			Item->Unlock();
			GCache.Flush( CacheID );
		}
		Mem = GCache.Create( CacheID, Item, sizeof(UMesh*) + sizeof(FLOAT) + sizeof(FName) + FrameVerts * sizeof(FVector) );
		WasCached = 0;
	}
	UMesh*& CachedMesh  = *(UMesh**)Mem; Mem += sizeof(UMesh*);
	FLOAT&  CachedFrame = *(FLOAT *)Mem; Mem += sizeof(FLOAT );
	FName&  CachedSeq   = *(FName *)Mem; Mem += sizeof(FName);
	if( !WasCached )
	{
		CachedMesh  = this;
		CachedSeq   = NAME_None;
		CachedFrame = 0.f;
	}

	// Where the mesh is.
	FLOAT DrawScale = Owner->bParticles ? 1.0 : Owner->DrawScale;
	FVector* CachedVerts = (FVector*)Mem;
	Coords = Coords * (Owner->Location + Owner->PrePivot) * Owner->Rotation * Owner->PreRotate * RotOrigin * FScale(Owner->AxisScale * Scale * DrawScale, 0.f, SHEER_None);
	const FMeshAnimSeq* Seq = GetAnimSeq( Owner->AnimSequence );

	if( Owner->AnimFrame>=0.0 || !WasCached )
	{
		// Between two frames.
		FLOAT Alpha = 0.f;
		INT iFrameOffset1=0, iFrameOffset2=0;
		if( Seq )
		{
			FLOAT Frame   = ::Max(Owner->AnimFrame,0.f) * Seq->NumFrames;
			INT iFrame    = appFloor(Frame);
			Alpha         = Frame - iFrame;
			iFrameOffset1 = (Seq->StartFrame + ((iFrame + 0) % Seq->NumFrames)) * FrameVerts;
			iFrameOffset2 = (Seq->StartFrame + ((iFrame + 1) % Seq->NumFrames)) * FrameVerts;
		}
		FMeshVert* MeshVertex1 = &Verts( iFrameOffset1 );
		FMeshVert* MeshVertex2 = &Verts( iFrameOffset2 );
		AMD3DInterpolate( MeshVertex1, MeshVertex2, FrameVerts, Origin, Alpha, Coords, CachedVerts, ResultVerts, Size );
	}
	else
	{
		// Tween from the cached frame.
		FLOAT StartFrame = Seq ? (-1.0 / Seq->NumFrames) : 0.0;
		INT iFrameOffset = Seq ? Seq->StartFrame * FrameVerts : 0;
		FLOAT Alpha = 1.0 - Owner->AnimFrame / CachedFrame;
		if( CachedSeq!=Owner->AnimSequence || Alpha<0.0 || Alpha>1.0 )
		{
			CachedSeq   = Owner->AnimSequence;
			CachedFrame = StartFrame;
			Alpha       = 0.f;
		}
		FMeshVert* MeshVertex = &Verts( iFrameOffset );
		AMD3DTween( MeshVertex, FrameVerts, Origin, Alpha, Coords, CachedVerts, ResultVerts, Size );
		CachedFrame = Owner->AnimFrame;
	}
	Item->Unlock();
	unguardobj;
}

#pragma warning( default : 4799 )

/*-----------------------------------------------------------------------------
	UMesh animation interface.
-----------------------------------------------------------------------------*/

//
// The vertices of the owner's current frame, transformed by the coordinates.
//
// FUNCTION: ENGINE 0x10411780
void UMesh::GetFrame( FVector* ResultVerts, INT Size, FCoords Coords, AActor* Owner )
{
	guard(UMesh::GetFrame);

	Verts.Load();
	Tris.Load();
	Connects.Load();
	VertLinks.Load();

	if( bC3D )
	{
		INT LODRequest = 0;
		C3DGetFrame( this, Owner, Coords, ResultVerts, Size, Owner->C3DOurMeshState, false, LODRequest );
		return;
	}

#if ASM3DNOW
	if( GIs3DNow )
	{
		AMD3DGetFrame( ResultVerts, Size, Coords, Owner );
		return;
	}
#endif

	AActor* AnimOwner;
	if( Owner->bAnimByOwner && Owner->Owner!=NULL )
		AnimOwner = Owner->Owner;
	else
		AnimOwner = Owner;

	// Get the cached frame.
	FMemCache::FCacheItem* Item = NULL;
	UBOOL WasCached = 1;
	QWORD CacheID = MakeCacheID( CID_TweenAnim, Owner, NULL );
	BYTE* Mem = GCache.Get( CacheID, Item );
	if( Mem==NULL || *(UMesh**)Mem!=this )
	{
		if( Mem != NULL )
		{
			// The actor has another mesh now.
			Item->Unlock();
			GCache.Flush( CacheID );
		}
		Mem = GCache.Create( CacheID, Item, sizeof(UMesh*) + sizeof(FLOAT) + sizeof(FName) + FrameVerts * sizeof(FVector) );
		WasCached = 0;
	}
	UMesh*& CachedMesh  = *(UMesh**)Mem; Mem += sizeof(UMesh*);
	FLOAT&  CachedFrame = *(FLOAT *)Mem; Mem += sizeof(FLOAT );
	FName&  CachedSeq   = *(FName *)Mem; Mem += sizeof(FName);
	if( !WasCached )
	{
		CachedMesh  = this;
		CachedSeq   = NAME_None;
		CachedFrame = 0.f;
	}

	// Where the mesh is.
	FVector* CachedVerts = (FVector*)Mem;
	FLOAT DrawScale = AnimOwner->bParticles ? 1.0 : Owner->DrawScale;
	Coords = Coords * (Owner->Location + Owner->PrePivot) * Owner->Rotation * Owner->PreRotate * RotOrigin * FScale(Owner->AxisScale * Scale * DrawScale, 0.f, SHEER_None);
	const FMeshAnimSeq* Seq = GetAnimSeq( AnimOwner->AnimSequence );

	if( AnimOwner->AnimFrame>=0.0 || !WasCached )
	{
		// Between two frames.
		FLOAT Alpha = 0.f;
		INT iFrameOffset1=0, iFrameOffset2=0;
		if( Seq )
		{
			FLOAT Frame   = ::Max(AnimOwner->AnimFrame,0.f) * Seq->NumFrames;
			INT iFrame    = appFloor(Frame);
			Alpha         = Frame - iFrame;
			iFrameOffset1 = (Seq->StartFrame + ((iFrame + 0) % Seq->NumFrames)) * FrameVerts;
			iFrameOffset2 = (Seq->StartFrame + ((iFrame + 1) % Seq->NumFrames)) * FrameVerts;
		}
		FMeshVert* MeshVertex1 = &Verts( iFrameOffset1 );
		FMeshVert* MeshVertex2 = &Verts( iFrameOffset2 );
		for( INT i=0; i<FrameVerts; i++ )
		{
			FVector V1( MeshVertex1[i].X, MeshVertex1[i].Y, MeshVertex1[i].Z );
			FVector V2( MeshVertex2[i].X, MeshVertex2[i].Y, MeshVertex2[i].Z );
			CachedVerts[i] = V1 + (V2-V1)*Alpha;
			*ResultVerts = (CachedVerts[i] - Origin).TransformPointBy(Coords);
			*(BYTE**)&ResultVerts += Size;
		}
	}
	else
	{
		// Tween from the cached frame.
		FLOAT StartFrame = Seq ? (-1.0 / Seq->NumFrames) : 0.0;
		INT iFrameOffset = Seq ? Seq->StartFrame * FrameVerts : 0;
		FLOAT Alpha = 1.0 - AnimOwner->AnimFrame / CachedFrame;
		if( CachedSeq!=AnimOwner->AnimSequence || Alpha<0.0 || Alpha>1.0 )
		{
			CachedSeq   = AnimOwner->AnimSequence;
			CachedFrame = StartFrame;
			Alpha       = 0.f;
		}
		FMeshVert* MeshVertex = &Verts( iFrameOffset );
		for( INT i=0; i<FrameVerts; i++ )
		{
			FVector V2( MeshVertex[i].X, MeshVertex[i].Y, MeshVertex[i].Z );
			CachedVerts[i] += (V2 - CachedVerts[i]) * Alpha;
			*ResultVerts = (CachedVerts[i] - Origin).TransformPointBy(Coords);
			*(BYTE**)&ResultVerts += Size;
		}
		CachedFrame = AnimOwner->AnimFrame;
	}
	Item->Unlock();
	unguardobj;
}

/*-----------------------------------------------------------------------------
	UMesh constructor.
-----------------------------------------------------------------------------*/

//
// A mesh with room for so many polygons, vertices and frames.
//
// FUNCTION: ENGINE 0x10412260
UMesh::UMesh( INT NumPolys, INT NumVerts, INT NumFrames )
{
	guard(UMesh::UMesh);

	// The C3D mesh.
	bC3D		= 0;
	C3DMesh		= NULL;

	// Counts.
	FrameVerts	= NumVerts;
	AnimFrames	= NumFrames;

	// Arrays.
	Tris			.Add(NumPolys);
	Verts			.Add(NumVerts * NumFrames);
	Connects		.Add(NumVerts);
	BoundingBoxes	.Add(NumFrames);
	BoundingSpheres	.Add(NumFrames);

	for( INT i=0; i<Textures.Num(); i++ )
		Textures(i) = NULL;

	unguardobj;
}

//
// Destroy the C3D mesh with the mesh.
//
// FUNCTION: ENGINE 0x10412560
void UMesh::Destroy()
{
	guard(UMesh::Destroy);
	if( C3DMesh )
		delete C3DMesh;
	Super::Destroy();
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
