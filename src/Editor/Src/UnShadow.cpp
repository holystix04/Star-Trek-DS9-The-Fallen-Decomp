/*=============================================================================
	UnShadow.cpp: raytracing the level's light maps.
=============================================================================*/

#include "EditorPrivate.h"
#include "UnRender.h"

/*-----------------------------------------------------------------------------
	The illuminator.
-----------------------------------------------------------------------------*/

enum {UNITS_PER_METER = 32};	// World units in a metre.

//
// What a lighting rebuild keeps track of.
//
class FMeshIlluminator
{
public:
	ULevel*			Level;
	INT				NumLights, PolysLit, ActivePolys, RaysTraced, Pairs, Oversample;
	typedef TArray<AActor*> FActorArray;
	TArray<FActorArray> Lights;		// The lights that reach each surface.

	INT ComputeAllLightVisibility( UBOOL Selected );
	void LightBspSurf( AMover* Mover, INT iSurf, INT iPoly );
	void BuildSurfList( INT iNode );
	void SetupIndex( FLightMapIndex* Index, DWORD PolyFlags, FLOAT MinU, FLOAT MinV, FLOAT MaxU, FLOAT MaxV );
};

//
// Size a light map for a surface spanning MinU..MaxU by MinV..MaxV in
// texture space: the shadow detail flags choose the spacing of its
// samples, doubled until a side fits in 256.
//
// FUNCTION: EDITOR 0x102C4500
void FMeshIlluminator::SetupIndex( FLightMapIndex* Index, DWORD PolyFlags, FLOAT MinU, FLOAT MinV, FLOAT MaxU, FLOAT MaxV )
{
	// Nothing in here can throw, so the compiler drops the frame. The guard
	// still shapes LightBspSurf: its handler calls out, so this is no longer
	// a function VC6 has seen to make no calls, and that changes the
	// registers it picks around the calls to it (the mover branch there).
	guard(FMeshIlluminator::SetupIndex);
	Index->UScale = Index->VScale
	=	((PolyFlags&(PF_HighShadowDetail|PF_LowShadowDetail))==(PF_HighShadowDetail|PF_LowShadowDetail)) ? 128
	:	(PolyFlags&PF_HighShadowDetail) ? 16
	:	(PolyFlags&PF_LowShadowDetail) ? 64
	:	32;
	Index->DataOffset = 0;
	Index->Pan.Z = 0.0;
	for( ;; )
	{
		FLOAT UExtent   = MaxU - MinU;
		Index->UClamp	= Max( 2, 1 + appFloor((UExtent-0.25)/Index->UScale) );
		FLOAT UScale    = (UExtent+0.25)/(Index->UClamp-1);
		Index->Pan.X	= MinU - 0.125;
		if( Index->UClamp<=256 )
		{
			Index->UScale = UScale;
			break;
		}
		Index->UScale *= 2;
	}
	for( ;; )
	{
		FLOAT VExtent   = MaxV - MinV;
		Index->VClamp	= Max( 2, 1 + appFloor((VExtent-0.25)/Index->VScale) );
		FLOAT VScale    = (VExtent+0.25)/(Index->VClamp-1);
		Index->Pan.Y	= MinV - 0.125;
		if( Index->VClamp<=256 )
		{
			Index->VScale = VScale;
			break;
		}
		Index->VScale *= 2;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Which lights reach which surfaces.
-----------------------------------------------------------------------------*/

//
// Render the level from each static light (all of them, or the selected
// ones) through a hidden viewport, and note the surfaces it sees in
// range. Returns how many lights there were.
//
// FUNCTION: EDITOR 0x102C46B0
INT FMeshIlluminator::ComputeAllLightVisibility( UBOOL Selected )
{
	guard(FMeshIlluminator::ComputeAllLightVisibility);

	// A small viewport nobody sees.
	UViewport* Viewport = GEditor->Client->NewViewport( NAME_None );
	Level->SpawnViewActor( Viewport );
	Viewport->Input->Init( Viewport );
	Viewport->Actor->ShowFlags = SHOW_PlayerCtrl;
	Viewport->Actor->RendMap = REN_PlainTex;
	Viewport->OpenWindow( 0, 1, 128, 128, INDEX_NONE, INDEX_NONE );
	Viewport->Lock( FPlane(0,0,0,0), FPlane(0,0,0,0), FPlane(0,0,0,0), 0 );

	INT n=0;
	FTime Time = appSeconds();
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		if( (i&15)==0 )
			GWarn->StatusUpdatef( i, Level->Actors.Num(), TEXT("%s"), TEXT("Computing visibility") );
		AActor* Actor = Level->Actors(i);
		if( Actor )
			Actor->bLightChanged = 0;
		if( Actor && Actor->LightType!=LT_None && (Actor->bStatic||Actor->bNoDelete) )
		{
			Level->SetActorZone(Actor);
			int DoLight = (Actor->bSelected || !Selected);
			if( !DoLight && Actor->Region.Zone )
				DoLight = Actor->Region.Zone->bSelected;
			if( DoLight )
			{
				// The level keeps pointers to it now, so it must stay.
				Actor->bNoDelete = 1;
				Viewport->Actor->Location = Actor->Location;
				n++;

				TArray<INT> iSurfs;
				GEditor->Render->GetVisibleSurfs( Viewport, iSurfs );
				for( INT i=0; i<iSurfs.Num(); i++ )
				{
#line 161
					check(iSurfs(i)>=0);
					check(iSurfs(i)<Level->Model->Surfs.Num());
					check(Lights.Num()==Level->Model->Surfs.Num());
					FBspSurf& Poly = Level->Model->Surfs( iSurfs(i) );
					FPlane Plane( Level->Model->Points(Poly.pBase), Level->Model->Vectors(Poly.vNormal) );
					if
					(	Poly.iLightMap!=INDEX_NONE
					&&	(Actor->bSpecialLit ? (Poly.PolyFlags&PF_SpecialLit) : !(Poly.PolyFlags&PF_SpecialLit))
					&&	Abs(Plane.PlaneDot(Actor->Location))<=Actor->WorldLightRadius() )
					{
						Lights(iSurfs(i)).AddItem( Actor );
						NumLights++;
						Pairs++;
					}
				}
			}
		}
	}
	Time = appSeconds() - Time;
	debugf( NAME_Log, TEXT("Occluded %i views in %f sec (%f msec per light)"), n*6, Time, Time*1000.0/n/6 );

	Viewport->Unlock(0);
	delete Viewport;

	return n;
	unguard;
}

/*-----------------------------------------------------------------------------
	Lighting one surface.
-----------------------------------------------------------------------------*/

//
// Size the surface's light map and trace a ray from each light to each
// of its samples, keeping a bit per sample for each light that reaches
// it. With a mover, the surface is its brush's polygon iPoly.
//
// FUNCTION: EDITOR 0x102C4DC0
void FMeshIlluminator::LightBspSurf( AMover* Mover, INT iSurf, INT iPoly )
{
	guard(FMeshIlluminator::LightBspSurf );
	FBspSurf& Surf = Level->Model->Surfs(iSurf);
#line 202
	check(Surf.iLightMap!=INDEX_NONE);
	UModel* Model = Mover ? Mover->Brush : Level->Model;
	FLightMapIndex* Index = &Model->LightMap( Surf.iLightMap );

	FVector	Base      =  Level->Model->Points (Surf.pBase);
	FVector	Normal    =  Level->Model->Vectors(Surf.vNormal);
	FVector	TextureU  =  Level->Model->Vectors(Surf.vTextureU);
	FVector	TextureV  =  Level->Model->Vectors(Surf.vTextureV);

	// Its extent in texture space.
	FLOAT MinU = +10000000.0;
	FLOAT MinV = +10000000.0;
	FLOAT MaxU = -10000000.0;
	FLOAT MaxV = -10000000.0;
	if( Mover )
	{
		FPoly& Poly = Mover->Brush->Polys->Element( iPoly );
		for( INT k=0; k<Poly.NumVertices; k++ )
		{
			FVector Vertex	= Poly.Vertex[k] - Poly.Base;
			FLOAT	U		= Vertex | Poly.TextureU;
			FLOAT	V		= Vertex | Poly.TextureV;
			MinU=Min(U,MinU); MaxU=Max(U,MaxU);
			MinV=Min(V,MinV); MaxV=Max(V,MaxV);
		}
		SetupIndex( Index, (Mover->bDynamicLightMover ? PF_LowShadowDetail : 0) | Poly.PolyFlags, MinU, MinV, MaxU, MaxV );
		if( Mover->bDynamicLightMover )
			return;
	}
	else
	{
		guard(SetupNormalExtent);
		for( INT i=0; i<Level->Model->Nodes.Num(); i++ )
		{
			FBspNode& Node = Level->Model->Nodes(i);
			if( Node.iSurf==iSurf && Node.NumVertices>0 )
			{
				FVert *VertPool = &Level->Model->Verts(Node.iVertPool);
				for( BYTE B=0; B < Node.NumVertices; B++ )
				{
					FVector Vertex	= Level->Model->Points(VertPool[B].pVertex) - Base;
					FLOAT	U		= Vertex | TextureU;
					FLOAT	V		= Vertex | TextureV;
					MinU            = Min(U,MinU);
					MaxU            = Max(U,MaxU);
					MinV            = Min(V,MinV);
					MaxV            = Max(V,MaxV);
				}
			}
		}
		unguard;
		SetupIndex( Index, Surf.PolyFlags, MinU, MinV, MaxU, MaxV );
	}

	// Samples lie just off the surface.
	FVector		NewBase		 = Level->Model->Points(Surf.pBase) + Normal * 4.0;
	INT			ByteSize	 = ((Index->UClamp+7)>>3) * Index->VClamp;
	FCoords		TexCoords    = FCoords( FVector(0,0,0), TextureU, TextureV, Normal ).Inverse().Transpose();

	if( Lights(iSurf).Num() )
	{
		Index->DataOffset   = Model->LightBits.Num();
		Index->iLightActors = Model->Lights.Num();

		TArray<BYTE> Data; Data.Add( ByteSize );
		for( INT i=0; i<Lights(iSurf).Num(); i++ )
		{
			AActor* Actor       = Lights(iSurf)(i);
			UBOOL   DidHit      = 0;
			FLOAT	SqRadius	= Square(Actor->WorldLightRadius());
			FLOAT   UScale      = Index->UScale;
			FLOAT   VScale      = Index->VScale;
			FVector	Vertex0		= NewBase + TexCoords.XAxis*Index->Pan.X + TexCoords.YAxis*Index->Pan.Y;
			if( Surf.PolyFlags & PF_BrightCorners )
			{
				// Pull the samples in from the edges.
				UScale  -= 0.5 / (Index->UClamp-1);
				VScale  -= 0.5 / (Index->VClamp-1);
				Vertex0 += TexCoords.XAxis*0.25 + TexCoords.YAxis*0.25;
			}
			FVector VertexDU	= TexCoords.XAxis * UScale;
			FVector VertexDV	= TexCoords.YAxis * VScale;

			// A bit per sample, eight to a byte.
			guard(Raytrace);
			INT Count=0;
			FCheckResult Hit(0.0);
			BYTE NodeFlags = NF_NotVisBlocking;
			if( Surf.PolyFlags & PF_BrightCorners )
				NodeFlags |= NF_BrightCorners;
			for( INT VCounter=0; VCounter<Index->VClamp; VCounter++ )
			{
				FVector Vertex=Vertex0;
				for( INT UCounter=0; UCounter<Index->UClamp; UCounter+=8 )
				{
					BYTE B = 0;
					BYTE M = 1;
					UBOOL Prev = 0;
					for( INT SubU=UCounter; SubU<Index->UClamp && M; SubU++,M=M<<1 )
					{
						if( FDistSquared(Actor->Location,Vertex) < SqRadius )
							if( (Prev=Level->Model->LineCheck( Hit, NULL, Actor->Location, Vertex, FVector(0,0,0), NodeFlags ))!=0 )
								{B |= M; DidHit=1;}
						RaysTraced++;
						Vertex += VertexDU;
					}

					// Past the end of a row, repeat its last sample.
					if( Prev )
						for( ; M; M=M<<1 )
							B |= M;
					Data(Count++) = B;
				}
				Vertex0 += VertexDV;
			}
			unguard;

			guard(SaveData);
			if( DidHit )
			{
				Model->Lights.AddItem( Actor );
				for( INT i=0; i<ByteSize; i++ )
					Model->LightBits.AddItem( Data(i) );
			}
			unguard;
		}
		Model->Lights.AddItem( NULL );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Light map indices.
-----------------------------------------------------------------------------*/

//
// Walk the Bsp from iNode, giving each shadowed surface a light map.
//
// FUNCTION: EDITOR 0x102C5CE0
void FMeshIlluminator::BuildSurfList( INT iNode )
{
	guard(FMeshIlluminator::BuildSurfList);
	FBspNode& Node = Level->Model->Nodes(iNode);
	FBspSurf& Surf = Level->Model->Surfs(Node.iSurf);
	if( Node.NumVertices )
	{
		if( !(Surf.PolyFlags & PF_NoShadows) )
		{
			if( Surf.iLightMap==INDEX_NONE )
			{
				Surf.iLightMap = Level->Model->LightMap.Add();
				PolysLit++;
			}
		}
	}
	if( Node.iFront != INDEX_NONE ) BuildSurfList(Node.iFront);
	if( Node.iBack  != INDEX_NONE ) BuildSurfList(Node.iBack);
	if( Node.iPlane != INDEX_NONE ) BuildSurfList(Node.iPlane);
	unguard;
}

/*-----------------------------------------------------------------------------
	Rebuilding the lighting.
-----------------------------------------------------------------------------*/

// Calibration only: VC6 orders some reloads by how many symbols are declared
// before a function. These ten set it here (seven to thirteen do).
class FShadowSymbolCount0;
class FShadowSymbolCount1;
class FShadowSymbolCount2;
class FShadowSymbolCount3;
class FShadowSymbolCount4;
class FShadowSymbolCount5;
class FShadowSymbolCount6;
class FShadowSymbolCount7;
class FShadowSymbolCount8;
class FShadowSymbolCount9;

// FUNCTION: EDITOR 0x102C5E60
void UEditorEngine::shadowIlluminateBsp( ULevel* Level, INT Selected )
{
	guard(UEditorEngine::shadowIlluminateBsp);
	FMeshIlluminator Illum;

	GCache.Flush();
	Trans->Reset( TEXT("Rebuilding lighting") );
	GWarn->BeginSlowTask( TEXT("Raytracing"), 1, 0 );

	Illum.Level = Level;
	if( Illum.Level->Model->Nodes.Num() != 0 )
	{
		Level->Model->LightMap.Empty();
		Level->Model->LightBits.Empty();

		Illum.PolysLit			= 0;
		Illum.RaysTraced		= 0;
		Illum.ActivePolys		= 0;
		Illum.Pairs				= 0;

		guard(ClearSurfs);
		for( INT i=0; i<Level->Model->Surfs.Num(); i++ )
			Level->Model->Surfs(i).iLightMap = INDEX_NONE;
		unguard;

		// Movers take up their positions for raytracing, and their
		// polygons get light maps of their own.
		guard(PreRaytrace);
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			if( (i&15)==0 )
				GWarn->StatusUpdatef( i, Illum.Level->Actors.Num(), TEXT("%s"), TEXT("Allocating meshes") );
			AMover* Actor = Cast<AMover>( Level->Actors(i) );
			if( Actor )
			{
				Actor->PreRaytrace();
				Actor->SetWorldRaytraceKey();
				UModel* Model = Actor->Brush;
				if( Model && Model->Polys )
				{
					Model->LightMap.Empty();
					for( INT j=0; j<Model->Polys->Element.Num(); j++ )
					{
						FPoly& Poly = Model->Polys->Element(j);
						if( !(Poly.PolyFlags & PF_NoShadows) )
						{
							Poly.iBrushPoly = Model->LightMap.Add();
							FLightMapIndex* Index = &Model->LightMap(Poly.iBrushPoly);
							Index->iLightActors = INDEX_NONE;
						}
						else Poly.iBrushPoly = INDEX_NONE;
					}
				}
			}
		}
		unguard;

		// Which lights reach which surfaces.
		Level->BrushTracker = GNewBrushTracker( Level );
		Illum.BuildSurfList( 0 );
		for( INT i=0; i<Level->Model->Surfs.Num(); i++ )
			new(Illum.Lights)TArray<AActor*>;
		Illum.NumLights = Illum.ComputeAllLightVisibility( Selected );

		for( i=0; i<Level->Model->LightMap.Num(); i++ )
			Level->Model->LightMap(i).iLightActors=INDEX_NONE;

		// Light the level's own surfaces.
		INT n=0, c=0;
		for( i=0; i<Level->Model->Surfs.Num(); i++ )
			n += (Level->Model->Surfs(i).iLightMap != INDEX_NONE);
		for( i=0; i<Level->Model->Surfs.Num(); i++ )
		{
			if
			(	Level->Model->Surfs(i).iLightMap!=INDEX_NONE
			&&	!Level->BrushTracker->SurfIsDynamic(i) )
			{
				GWarn->StatusUpdatef( c++, n, TEXT("%s"), TEXT("Raytracing") );
				Illum.LightBspSurf( NULL, i, 0 );
			}
		}

		// Then the movers', each where it is lit from.
		guard(RaytraceMoverSurfs);
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			AMover* Actor = Cast<AMover>( Level->Actors(i) );
			if( Actor && Actor->Brush && Actor->Brush->Polys )
			{
				Actor->SetBrushRaytraceKey();
				Level->BrushTracker->Flush( Actor );
				for( INT j=0; j<Actor->Brush->Polys->Element.Num(); j++ )
				{
					FPoly& Poly = Actor->Brush->Polys->Element(j);
					if( Poly.iLink!=INDEX_NONE && Poly.iBrushPoly!=INDEX_NONE )
						Illum.LightBspSurf( Actor, Poly.iLink, j );
				}
				Actor->SetWorldRaytraceKey();
			}
		}
		delete Level->BrushTracker;
		Level->BrushTracker = NULL;
		unguard;

		guard(PostRaytrace);
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Illum.Level->Actors(i);
			if( Actor )
				Actor->bDynamicLight = 0;
			if( Cast<AMover>(Actor) )
				Cast<AMover>(Actor)->PostRaytrace();
		}
		unguard;
		debugf( NAME_Log, TEXT("%i Lights, %i Polys, %i Pairs, %i Rays"), Illum.NumLights, Illum.PolysLit, Illum.Pairs, Illum.RaysTraced );
	}

	GWarn->EndSlowTask();
	GCache.Flush();

	unguard;
}

/*-----------------------------------------------------------------------------
	The Light topic: light map statistics for the front end.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("Light"),LightTopicHandler);

// FUNCTION: EDITOR 0x102C6900
void LightTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(LightTopicHandler::Get);
	int Meshes=0,MeshPts=0,Size=0,MaxSize=0,CacheSize=0,Meters=0,LightCount=0,SelCount=0;

	for( int i=0; i<Level->Actors.Num(); i++ )
	{
		AActor *Actor = Level->Actors(i);
		if( Actor && Actor->LightBrightness )
		{
			LightCount++;
			if( Actor->bSelected )
				SelCount++;
		}
	}

	if( !Level || !Level->Model->LightMap.Num() )
	{
		Meshes = 0;
	}
	else
	{
		for( INT i=0; i<Level->Model->LightMap.Num(); i++ )
		{
			Size       = (int)Level->Model->LightMap(i).UClamp * (int)Level->Model->LightMap(i).VClamp;
			MeshPts   += Size;
			CacheSize += Size * Level->Model->LightMap(i).UScale * Level->Model->LightMap(i).UScale;
			if( Size > MaxSize ) MaxSize = Size;
		}
		Meters = CacheSize / (UNITS_PER_METER * UNITS_PER_METER);
	}
	if      (appStricmp(Item,TEXT("Meshes"))==0) 	Ar.Logf(TEXT("%i"),Meshes);
	else if (appStricmp(Item,TEXT("MeshPts"))==0) 	Ar.Logf(TEXT("%i"),MeshPts);
	else if (appStricmp(Item,TEXT("MaxSize"))==0) 	Ar.Logf(TEXT("%i"),MaxSize);
	else if (appStricmp(Item,TEXT("Meters"))==0) 	Ar.Logf(TEXT("%i"),Meters);
	else if (appStricmp(Item,TEXT("Count"))==0) 	Ar.Logf(TEXT("%i (%i)"),LightCount,SelCount);
	else if (appStricmp(Item,TEXT("AvgSize"))==0) 	Ar.Logf(TEXT("%i"),MeshPts/Max(1,Meshes));
	else if (appStricmp(Item,TEXT("CacheSize"))==0)	Ar.Logf(TEXT("%iK"),CacheSize/1000);

	unguard;
}

// FUNCTION: EDITOR 0x102C6BD0
void LightTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{
	guard(LightTopicHandler::Set);
	unguard;
}
