/*=============================================================================
	UnGlide.cpp: Unreal support for 3dfx's Glide 2 API.

	UGlideRenderDevice drives a Voodoo board through Glide. Each texture
	unit (TMU) keeps its own texture memory, managed with an FMemCache
	whose "pointers" are addresses in the TMU's memory; textures and
	palettes are converted and downloaded when they are first used.
	Surfaces are drawn in passes (texture, light map, macro texture, detail
	texture, fog map); with two TMUs the texture and light map go in one.
=============================================================================*/

#include <windows.h>
#include <math.h>
#include "Glide.h"
#include "Render.h"

/*-----------------------------------------------------------------------------
	Definitions.
-----------------------------------------------------------------------------*/

// The Collective's poly flags, as in UnMeshRn.cpp.
#define PF_Blended		0x00020000	/* STY_Blended: by the device's blend ratio. */
#define PF_Subtractive	0x20000000	/* STY_Subtractive. */

// The flags that blend a poly with what is behind it.
#define PF_Blending		(PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive|PF_Highlighted)

// Depth tests that only the drivers show to exist (UnRenDev.h lists the other four).
enum
{
	ZTEST_Greater = 5,
	ZTEST_Always  = 6,
};

// The number of texture units used at most.
#define MAX_TMUS 2

// Converting an 8-8-8 colour with a scale to 5-6-5: one entry per scale
// (0..127) and component value (0..scale), (Scale+1)*Scale/2 + Value.
#define PYR(n) ((n)*((n)+1)/2)

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// Whether Glide's errors are fatal; off while the driver probes what the
// hardware accepts.
// GLOBAL: GLIDEDRV 0x10711520
UBOOL GlideFatalErrors = 1;

// Statistics, cleared every Lock.
// GLOBAL: GLIDEDRV 0x1071A808
struct FGlideStats
{
	INT Palettes, Downloads8, Downloads16;
	INT SurfCycles, PolyCycles, PaletteCycles, Download8Cycles, Download16Cycles;
	INT Surfs, SurfPolys, Polys;
	INT DownloadBytes[5];
} GlideStats;

// 16-bit colour scaling tables.
// GLOBAL: GLIDEDRV 0x107122FC
_WORD RScale[PYR(128)+256];
// GLOBAL: GLIDEDRV 0x1071657C
_WORD GScale[PYR(128)+256];
// GLOBAL: GLIDEDRV 0x1071A848
_WORD BScale[PYR(128)+256];

// Error handler.
// FUNCTION: GLIDEDRV 0x107013B0
void GlideErrorHandler( const char* String, FxBool Fatal )
{
	guard(GlideErrorHandler);
	if( GlideFatalErrors )
		appErrorf( TEXT("Glide error: %s"), appFromAnsi(String) );
	unguard;
}

/*-----------------------------------------------------------------------------
	FGlideTMU.
-----------------------------------------------------------------------------*/

class UGlideRenderDevice;

//
// One texture unit and the texture memory it caches.
//
class FGlideTMU
{
public:
	// Variables.
	UGlideRenderDevice*		Glide;
	GrChipID_t				tmu;
	FMemCache				Cache;
	FColor					MaxColor;
	FMemCache::FCacheItem*	TextureItem;
	QWORD					TextureCacheID;
	INT						Unused;
	FLOAT					Scale;
	FLOAT					UScale, VScale;
	FLOAT					UPan, VPan;
	DWORD					tmuMinAddr, tmuMaxAddr;

	// Functions.
	void Init( INT InTmu, UGlideRenderDevice* InGlide );
	// FUNCTION: GLIDEDRV 0x107038A0
	void Exit()
	{
		guard(FGlideTMU::Exit);
		Cache.Exit( 0 );
		unguard;
	}
	// FUNCTION: GLIDEDRV 0x10704180
	void Flush()
	{
		guard(FGlideTMU::Flush);
		debugf( NAME_Log, TEXT("Flushed Glide TMU %i"), tmu );
		Cache.Flush();
		unguard;
	}
	// FUNCTION: GLIDEDRV 0x10705A50
	void Tick()
	{
		guard(FGlideTMU::Tick);
		ResetTexture();
		Cache.Tick();
		unguard;
	}
	// FUNCTION: GLIDEDRV 0x10703940
	void ResetTexture()
	{
		guard(FGlideTMU::ResetTexture);
		if( TextureItem )
		{
			TextureItem->Unlock();
			TextureItem = NULL;
		}
		TextureCacheID = 0;
		unguard;
	}
	// FUNCTION: GLIDEDRV 0x10707080
	void ResetTMU()
	{
		guard(FGlideTMU::ResetTMU);
		GrTexInfo Info;
		Info.smallLod    = Info.largeLod = GR_LOD_1;
		Info.aspectRatio = GR_ASPECT_1x1;
		Info.format      = GR_TEXFMT_RGB_565;
		grTexSource( tmu, tmuMinAddr, GR_MIPMAPLEVELMASK_BOTH, &Info );
		TextureCacheID = 0;
		unguard;
	}
	void SetTexture( FTextureInfo& Info, DWORD PolyFlags, FLOAT PanBias );
	DWORD DownloadTexture( FTextureInfo& Info, DWORD Address, DWORD PolyFlags, INT iFirstMip, INT iLastMip, GrTexInfo* TexInfo, QWORD CacheID, FMemCache::FCacheItem*& Item, INT USize, INT VSize );
	void DownloadPalette( FTextureInfo& Info, FColor InMaxColor );
};

// Works out one texture unit's coordinates for each vertex of a polygon.
inline void SetTexCoords( FSavedPoly* Poly, FGlideTMU& Tmu )
{
	for( INT i=0; i<Poly->NumPts; i++ )
	{
		((GrVertex*)Poly->User)[i].tmuvtx[Tmu.tmu].sow = (((GrVertex*)Poly->User)[i].r - Tmu.UPan) * Tmu.UScale * ((GrVertex*)Poly->User)[i].oow;
		((GrVertex*)Poly->User)[i].tmuvtx[Tmu.tmu].tow = (((GrVertex*)Poly->User)[i].g - Tmu.VPan) * Tmu.VScale * ((GrVertex*)Poly->User)[i].oow;
	}
}

/*-----------------------------------------------------------------------------
	UGlideRenderDevice.
-----------------------------------------------------------------------------*/

//
// The Glide rendering device.
//
class DLL_EXPORT UGlideRenderDevice : public URenderDevice
{
	DECLARE_CLASS(UGlideRenderDevice,URenderDevice,CLASS_Config,GlideDrv)

	// Variables.
	GrHwConfiguration hwconfig;
	INT			NumTmu;
	INT			Unused0, Unused1;
	FPlane		FlashScale, FlashFog;
	DWORD		LockFlags;
	DWORD		CurrentPolyFlags;
	UBOOL		DisableVSync;
	UBOOL		ScreenSmoothing;
	UBOOL		WasOpen;
	INT			Locked;
	FLOAT		DetailBias;
	BYTE		RefreshRate;
	FLOAT		FogDistance;
	FColor		FogColor;
	UBOOL		FogEnabled;
	UBOOL		FogIsBlack;
	UBOOL		FogColorIsBlack;
	FGlideTMU	States[MAX_TMUS];
	UBOOL		DetailStats;

	// Static variables.
	static INT InitCount;

	// Inlines.
	void SetFogActive( UBOOL bActive, UBOOL bBlack )
	{
		if( bActive && FogDistance>0.f )
		{
			if( !FogEnabled )
			{
				grFogMode( GR_FOG_WITH_TABLE );
				FogEnabled = 1;
			}
			if( bBlack )
			{
				if( !FogIsBlack && !FogColorIsBlack )
				{
					grFogColorValue( GET_COLOR_DWORD(FColor(0,0,0,0)) );
					FogColorIsBlack = 1;
				}
			}
			else if( FogColorIsBlack )
			{
				grFogColorValue( GET_COLOR_DWORD(FogColor) );
				FogColorIsBlack = 0;
			}
		}
		else if( FogEnabled )
		{
			grFogMode( GR_FOG_DISABLE );
			FogEnabled = 0;
		}
	}
	UBOOL SetFogDistance( FLOAT Distance, FColor Color )
	{
		if( Distance>=0.f )
		{
			if( FogDistance!=Distance )
			{
				FogDistance = Distance;
				if( Distance!=0.f )
				{
					GrFog_t FogTable[GR_FOG_TABLE_SIZE];
					for( INT i=0; i<GR_FOG_TABLE_SIZE; i++ )
					{
						FLOAT W = guFogTableIndexToW( i );
						FLOAT F = W>=Distance ? 0.f : (Distance-W)/Distance;
						FogTable[i] = 255 - Clamp<BYTE>( (BYTE)(255.f*(FLOAT)pow(F,2.0)), 0, 255 );
					}
					grFogTable( FogTable );
					SetFogActive( 1, 0 );
				}
				else SetFogActive( 0, 0 );
			}
			if( GET_COLOR_DWORD(FogColor)!=GET_COLOR_DWORD(Color) )
			{
				FogColor = Color;
				grFogColorValue( GET_COLOR_DWORD(Color) );
			}
			FogIsBlack = (Color==FColor(0,0,0,0));
		}
		return 1;
	}
	void UpdateModulation( FColor& FinalColor, FColor Color, INT& ModulateThings )
	{
		FinalColor.R = (FinalColor.R * Color.R) >> 8;
		FinalColor.G = (FinalColor.G * Color.G) >> 8;
		FinalColor.B = (FinalColor.B * Color.B) >> 8;
		if( --ModulateThings==0 )
		{
			grConstantColorValue( GET_COLOR_DWORD(FinalColor) );
			grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
		}
	}
	void SetBlending( DWORD PolyFlags )
	{
		if( PolyFlags & PF_Translucent )
		{
			grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
			if( !(PolyFlags & PF_Occlude) )
				grDepthMask( 0 );
		}
		else if( PolyFlags & PF_Subtractive )
		{
			grAlphaBlendFunction( GR_BLEND_ZERO, GR_BLEND_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
			if( !(PolyFlags & PF_Occlude) )
				grDepthMask( 0 );
		}
		else if( PolyFlags & PF_Modulated )
		{
			grAlphaBlendFunction( GR_BLEND_DST_COLOR, GR_BLEND_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
			if( !(PolyFlags & PF_Occlude) )
				grDepthMask( 0 );
		}
		else if( PolyFlags & PF_Blended )
		{
			grAlphaCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE );
			grAlphaBlendFunction( GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO );
			if( !(PolyFlags & PF_Occlude) )
				grDepthMask( 0 );
		}
		else if( PolyFlags & PF_Highlighted )
		{
			guAlphaSource( GR_ALPHASOURCE_TEXTURE_ALPHA );
			grAlphaBlendFunction( GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ZERO, GR_BLEND_ZERO );
			if( !(PolyFlags & PF_Occlude) )
				grDepthMask( 0 );
		}
		else if( PolyFlags & PF_Masked )
		{
			guAlphaSource( GR_ALPHASOURCE_TEXTURE_ALPHA );
			grAlphaBlendFunction( GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ZERO, GR_BLEND_ZERO );
			grAlphaTestFunction( GR_CMP_GREATER );
		}
		else
		{
			grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO, GR_BLEND_ZERO );
		}
		if( PolyFlags & PF_Invisible )
			grColorMask( 0, 0 );
		if( PolyFlags & PF_NoSmooth )
			grTexFilterMode( GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED );
		if( FogDistance>0.f )
		{
			if( PolyFlags & PF_Blending )
			{
				if( PolyFlags & PF_Modulated )
					SetFogActive( 0, 0 );
				else
					SetFogActive( 1, 1 );
			}
			else SetFogActive( 1, 0 );
		}
		CurrentPolyFlags = PolyFlags;
	}
	void ResetBlending( DWORD PolyFlags )
	{
		if( PolyFlags & PF_Invisible )
			grColorMask( 1, 0 );
		if( PolyFlags & PF_Masked )
			grAlphaTestFunction( GR_CMP_ALWAYS );
		if( (PolyFlags & PF_Blending) && !(PolyFlags & PF_Occlude) )
			grDepthMask( 1 );
		if( PolyFlags & PF_NoSmooth )
			grTexFilterMode( GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR );
	}
	void DrawStatsSummary( FSceneNode* Frame )
	{
		static TCHAR* TextureTypeStr[] = { TEXT("Empty:"), TEXT("Normal:"), TEXT("Masked:"), TEXT("Detail:"), TEXT("Lightmap:") };
		INT Bytes[5][4]={0}, Items[5][4]={0};
		for( FMemCache::FCacheItem* Item=States[0].Cache.First(); Item!=States[0].Cache.Last(); Item=States[0].Cache.Next(Item) )
		{
			INT Status = Item->GetCost()>=FMemCache::COST_INFINITE ? 2 : Item->GetId()==0 ? 0 : States[0].Cache.GetTime()-Item->GetTime()<1 ? 2 : 1;
			Bytes[Item->GetExtra()][Status] += Item->GetSize();
			Items[Item->GetExtra()][Status]++;
		}
		GRender->ShowStat( Frame, TEXT("Glide Cache TMU 0 Summary") );
		GRender->ShowStat( Frame, TEXT(" ") );
		GRender->ShowStat( Frame, TEXT("               Stale         Fresh      Download") );
		GRender->ShowStat( Frame, TEXT("----------- --------      --------      --------") );
		INT Total[4]={0};
		for( INT i=0; i<ARRAY_COUNT(TextureTypeStr); i++ )
		{
			for( INT j=0; j<3; j++ )
				Total[j] += Bytes[i][j];
			Total[3] += GlideStats.DownloadBytes[i];
			if( i>0 )
				GRender->ShowStat( Frame, TEXT("%-11s %8i %-4i %8i %-4i %8i"), TextureTypeStr[i], Bytes[i][1], Items[i][1], Bytes[i][2], Items[i][2], GlideStats.DownloadBytes[i] );
		}
		GRender->ShowStat( Frame, TEXT("----------- --------      --------      --------") );
		GRender->ShowStat( Frame, TEXT("%-11s %8i      %8i      %8i"), TEXT("Total:"), Total[1], Total[2], Total[3] );
		GRender->ShowStat( Frame, TEXT(" ") );
		GRender->ShowStat( Frame, TEXT("%-11s %8i"), TEXT("Free:"), Total[0] );
		GRender->ShowStat( Frame, TEXT("%-11s %8i"), TEXT("Available:"), Total[0]+Total[1] );
		GRender->ShowStat( Frame, TEXT(" ") );
	}
	void DrawStatsDetail( FSceneNode* Frame )
	{
		static TCHAR* TextureTypeStr[] = { TEXT(" "), TEXT("N"), TEXT("M"), TEXT("D"), TEXT("L") };
		static TCHAR* CacheStatusStr[] = { TEXT(" "), TEXT("-"), TEXT("X"), TEXT("L") };
		GRender->ShowStat( Frame, TEXT("Glide Cache TMU 0 Detail") );
		INT X = (INT)Frame->Viewport->Canvas->CurX;
		INT Y = (INT)Frame->Viewport->Canvas->CurY;
		for( FMemCache::FCacheItem* Item=States[0].Cache.First(); Item!=States[0].Cache.Last(); Item=States[0].Cache.Next(Item) )
		{
			INT Status = Item->GetCost()>=FMemCache::COST_INFINITE ? 3 : Item->GetId()==0 ? 0 : States[0].Cache.GetTime()-Item->GetTime()<1 ? 2 : 1;
			UCanvas* Canvas = Frame->Viewport->Canvas;
			if( Canvas->CurY > Canvas->Y-10 )
			{
				Canvas->CurY = Y;
				X += 80;
			}
			Frame->Viewport->Canvas->CurX = X;
			GRender->ShowStat( Frame, TEXT("%7i %s %s"), Item->GetSize(), TextureTypeStr[Item->GetExtra()], CacheStatusStr[Status] );
		}
	}
	void DrawStats( FSceneNode* Frame )
	{
		if( DetailStats )
			DrawStatsDetail( Frame );
		else
			DrawStatsSummary( Frame );
	}

	// UObject interface.
	void StaticConstructor();
	void PostEditChange();
	void Destroy();
	void ShutdownAfterError();

	// URenderDevice interface.
	UBOOL Init( UViewport* InViewport, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen );
	UBOOL SetRes( INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen );
	void Exit();
	void Flush();
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar );
	void Lock( FPlane FlashScale, FPlane FlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData, INT* HitSize );
	void Unlock( UBOOL Blit );
	void DrawComplexSurface( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet );
	void DrawGouraudPolygon( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span );
	void DrawTile( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags );
	void Draw2DLine( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FVector P1, FVector P2 );
	void Draw2DPoint( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FLOAT X1, FLOAT Y1, FLOAT X2, FLOAT Y2, FLOAT Z );
	void ClearZ( FSceneNode* Frame );
	void PushHit( const BYTE* Data, INT Count );
	void PopHit( INT Count, UBOOL bForce );
	void GetStats( TCHAR* Result );
	void ReadPixels( FColor* Pixels, INT BitCount );
	void EndFlash();
	UBOOL SetBlendRatio( FLOAT Ratio );
	UBOOL SetDepthBias( FLOAT Bias );
	UBOOL SetZBufferTest( EZBufferTest Test );
};
IMPLEMENT_CLASS(UGlideRenderDevice);

// FColor the palette in TMU memory was scaled by, and that palette's cache ID.
// GLOBAL: GLIDEDRV 0x1071A800
FColor GlidePaletteMaxColor = FColor(0,0,0,0);
// GLOBAL: GLIDEDRV 0x1071F250
QWORD GlidePaletteCacheID;

/*-----------------------------------------------------------------------------
	UGlideRenderDevice implementation.
-----------------------------------------------------------------------------*/

// GLOBAL: GLIDEDRV 0x1071F24C
INT UGlideRenderDevice::InitCount=0;

//
// Destroy.
//
// FUNCTION: GLIDEDRV 0x10702D90
void UGlideRenderDevice::Destroy()
{
	guard(UGlideRenderDevice::Destroy);
	Super::Destroy();
	if( --InitCount==0 )
		grGlideShutdown();
	unguard;
}

//
// Initializes Glide.  Can't fail.
//
// FUNCTION: GLIDEDRV 0x10702E50
UBOOL UGlideRenderDevice::Init( UViewport* InViewport, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(UGlideRenderDevice::Init);

	// Driver flags.
	Viewport				= InViewport;
	CurrentPolyFlags		= 0;
	SpanBased				= 0;
	FullscreenOnly			= 1;
	SupportsFogMaps			= 1;
	SupportsDistanceFog		= 1;

	// Log the Glide version.
	debugf( NAME_Init, TEXT("Initializing Glide...") );
	char Version[80];
	grGlideGetVersion( Version );
	debugf( NAME_Init, TEXT("Found Glide: %s"), appFromAnsi(Version) );

	// Check the boards.
	if( !grSstQueryBoards(&hwconfig) )
		return 0;

	// Init Glide.
	if( InitCount++==0 )
		grGlideInit();
	grErrorSetCallback( GlideErrorHandler );

	// Check the hardware.
	GlideFatalErrors = 0;
	if( !grSstQueryHardware(&hwconfig) )
	{
		debugf( NAME_Init, TEXT("grSstQueryHardware failed") );
		return 0;
	}
	GlideFatalErrors = 1;

	// Build the colour scaling tables.
	for( INT i=0; i<128; i++ )
	{
		for( INT j=0; j<=i; j++ )
		{
			INT Div = Max(i,1);
			RScale[PYR(i)+j] = Min((j<<16)/Div,0xf800) & 0xf800;
			GScale[PYR(i)+j] = Min((j<<11)/Div,0x07e0) & 0x07e0;
			BScale[PYR(i)+j] = Min((j<< 5)/Div,0x001f) & 0x001f;
		}
	}

	// Log the hardware.
	debugf
	(
		NAME_Init,
		TEXT("Glide info: Type=%i, fbRam=%i fbiRev=%i nTexelfx=%i Sli=%i"),
		hwconfig.SSTs[0].type,
		hwconfig.SSTs[0].VoodooConfig.fbRam,
		hwconfig.SSTs[0].VoodooConfig.fbiRev,
		hwconfig.SSTs[0].VoodooConfig.nTexelfx,
		hwconfig.SSTs[0].VoodooConfig.sliDetect
	);

	// The texture units.
	NumTmu = Min(hwconfig.SSTs[0].VoodooConfig.nTexelfx,MAX_TMUS);
#line 813
	check(NumTmu>0);
	if( ParseParam(appCmdLine(),TEXT("NoMultiTexture")) )
		NumTmu = 1;

	// Select the first board and set its resolution.
	grSstSelect( 0 );
	return SetRes( NewX, NewY, NewColorBytes, Fullscreen );
	unguard;
}

//
// Opens Glide at a resolution.
//
// FUNCTION: GLIDEDRV 0x107031C0
UBOOL UGlideRenderDevice::SetRes( INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(UGlideRenderDevice::SetRes);

	// Refresh rate and buffers.
	INT Refresh = RefreshRate;
	INT DefaultBuffers = (hwconfig.SSTs[0].type==GR_SSTTYPE_SST96 || !Fullscreen) ? 2 : 3;
	INT Buffers = DefaultBuffers;

	// Close Glide if it is open.
	if( WasOpen )
	{
		grSstWinClose();
		for( INT i=0; i<NumTmu; i++ )
			States[i].Exit();
	}
	WasOpen = 1;

	// Pick the resolution.
	INT Res;
	if     ( NewX<=512                ) Res = GR_RESOLUTION_512x384;
	else if( NewX<=640  && NewY<=480  ) Res = GR_RESOLUTION_640x480;
	else if( NewX<=800  && NewY<=600  ) Res = GR_RESOLUTION_800x600;
	else if( NewX<=1024 && NewY<=768  ) Res = GR_RESOLUTION_1024x768;
	else if( NewX<=1280 && NewY<=1024 ) Res = GR_RESOLUTION_1280x1024;
	else                                Res = GR_RESOLUTION_1600x1200;

	// Open Glide, falling back on failure.
	UBOOL Result = 1;
	GlideFatalErrors = 0;
	while( !grSstWinOpen((FxU32)Viewport->GetWindow(), Res, Refresh, GR_COLORFORMAT_ABGR, GR_ORIGIN_UPPER_LEFT, Buffers, 1) )
	{
		if( Buffers==3 )
		{
			debugf( NAME_Init, TEXT("Glide: Color buffers %i failed, falling back..."), 3 );
			Buffers = 2;
		}
		else
		{
			Buffers = DefaultBuffers;
			if( Res!=GR_RESOLUTION_512x384 )
			{
				debugf( NAME_Init, TEXT("Glide: Resolution %i failed, falling back..."), Res );
				Res = GR_RESOLUTION_512x384;
			}
			else if( Refresh!=GR_REFRESH_72Hz )
			{
				debugf( NAME_Init, TEXT("Glide: Refresh %i failed, falling back..."), Refresh );
				Refresh = GR_REFRESH_72Hz;
			}
			else
			{
				debugf( NAME_Init, TEXT("grSstOpen failed (%i, %i)"), Refresh, Res );
				Result = 0;
			}
		}
	}
	GlideFatalErrors = 1;
	if( Result )
	{
		debugf( NAME_Init, TEXT("grSstOpen Res=%i Ref=%i Buffers=%i"), Res, Refresh, Buffers );

		// Set the default state.
		grDepthBufferMode( GR_DEPTHBUFFER_WBUFFER );
		grDepthMask( 1 );
		grDitherMode( 1 );
		grChromakeyValue( 0 );
		grChromakeyMode( 0 );
		grAlphaTestReferenceValue( 127 );
		grDepthBiasLevel( 16 );
		grDepthBufferFunction( GR_CMP_LEQUAL );
		grHints( GR_HINT_STWHINT, 0 );

		// The default fog table.
		GrFog_t FogTable[GR_FOG_TABLE_SIZE];
		for( INT i=0; i<GR_FOG_TABLE_SIZE; i++ )
			FogTable[i] = (GrFog_t)Clamp( guFogTableIndexToW(i) * 0.1f, 0.f, 255.f );
		grFogTable( FogTable );
		grFogColorValue( 0 );
		grFogMode( GR_FOG_DISABLE );
		FogDistance     = 0.f;
		FogColor        = FColor(0,0,0,0);
		FogEnabled      = 0;
		FogColorIsBlack = 0;

		// Init the texture units.
		for( i=0; i<NumTmu; i++ )
			States[i].Init( i, this );

		// Size the viewport.
		if( Fullscreen )
			Viewport->ResizeViewport( BLIT_Fullscreen, grSstScreenWidth(), grSstScreenHeight(), 2 );
		else if( hwconfig.SSTs[0].type==GR_SSTTYPE_SST96 )
			Viewport->ResizeViewport( 0, grSstScreenWidth(), grSstScreenHeight(), 2 );
		else
			Result = 0;
		Flush();
	}
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	FGlideTMU implementation.
-----------------------------------------------------------------------------*/

//
// Starts using a texture unit.
//
// FUNCTION: GLIDEDRV 0x10703670
inline void FGlideTMU::Init( INT InTmu, UGlideRenderDevice* InGlide )
{
	guard(FGlideTMU::Init);
	Glide          = InGlide;
	tmu            = InTmu;
	MaxColor       = FColor(255,255,255,255);
	GlidePaletteMaxColor = FColor(255,255,255,255);
	TextureItem    = NULL;
	GlidePaletteCacheID = 0;

	// Its memory.
	tmuMinAddr = grTexMinAddress( tmu );
	tmuMaxAddr = grTexMaxAddress( tmu );
	debugf( NAME_Init, TEXT("Glide tmu %i: tmuRev=%i tmuRam=%i Space=%i"), tmu, Glide->hwconfig.SSTs[0].VoodooConfig.tmuConfig[tmu].tmuRev, Glide->hwconfig.SSTs[0].VoodooConfig.tmuConfig[tmu].tmuRam, tmuMaxAddr-tmuMinAddr );
	Cache.Init( tmuMaxAddr-tmuMinAddr, 1024, (void*)(grTexMinAddress(tmu)+32), 2*1024*1024 );

	// Its state.
	grTexLodBiasValue( tmu, Clamp( Glide->DetailBias, -3.f, 3.f ) );
	grTexClampMode( tmu, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP );
	guTexCombineFunction( tmu, GR_TEXTURECOMBINE_DECAL );
	grTexMipMapMode( tmu, GR_MIPMAP_NEAREST, FXFALSE );
	grTexFilterMode( tmu, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR );
	ResetTexture();
	unguard;
}

/*-----------------------------------------------------------------------------
	UGlideRenderDevice implementation, continued.
-----------------------------------------------------------------------------*/

//
// Registers the configurable properties.
//
// FUNCTION: GLIDEDRV 0x10703990
void UGlideRenderDevice::StaticConstructor()
{
	guard(UGlideRenderDevice::StaticConstructor);
	UEnum* RefreshRates = new( GetClass(), TEXT("RefreshRates") )UEnum( NULL );
	new( RefreshRates->Names )FName( TEXT("60Hz")  );
	new( RefreshRates->Names )FName( TEXT("70Hz")  );
	new( RefreshRates->Names )FName( TEXT("72Hz")  );
	new( RefreshRates->Names )FName( TEXT("75Hz")  );
	new( RefreshRates->Names )FName( TEXT("80Hz")  );
	new( RefreshRates->Names )FName( TEXT("90Hz")  );
	new( RefreshRates->Names )FName( TEXT("100Hz") );
	new( RefreshRates->Names )FName( TEXT("85Hz")  );
	new( RefreshRates->Names )FName( TEXT("120Hz") );
	new(GetClass(),TEXT("DisableVSync"),   RF_Public)UBoolProperty ( CPP_PROPERTY(DisableVSync   ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("ScreenSmoothing"),RF_Public)UBoolProperty ( CPP_PROPERTY(ScreenSmoothing), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("DetailBias"),     RF_Public)UFloatProperty( CPP_PROPERTY(DetailBias     ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("RefreshRate"),    RF_Public)UByteProperty ( CPP_PROPERTY(RefreshRate    ), TEXT("Options"), CPF_Config, RefreshRates );
	unguard;
}

//
// Validates the configurable properties.
//
// FUNCTION: GLIDEDRV 0x10703E40
void UGlideRenderDevice::PostEditChange()
{
	guard(UGlideRenderDevice::PostEditChange);
	RefreshRate = Clamp( (INT)RefreshRate, 0, GR_REFRESH_120Hz );
	DetailBias  = Clamp( DetailBias, -3.f, 3.f );
	unguard;
}

//
// Shuts down Glide.
//
// FUNCTION: GLIDEDRV 0x10703ED0
void UGlideRenderDevice::Exit()
{
	guard(UGlideRenderDevice::Exit);
	debugf( NAME_Exit, TEXT("Shutting down Glide...") );
	grSstWinClose();
	for( INT i=0; i<NumTmu; i++ )
		States[i].Exit();
	debugf( NAME_Exit, TEXT("Glide shut down") );
	unguard;
}

//
// Shuts down Glide after a critical error.
//
// FUNCTION: GLIDEDRV 0x10703FE0
void UGlideRenderDevice::ShutdownAfterError()
{
	guard(UGlideRenderDevice::ShutdownAfterError);
	debugf( NAME_Exit, TEXT("UGlideRenderDevice::ShutdownAfterError") );
	grSstWinClose();
	unguard;
}

//
// Flushes the texture caches and resets the gamma.
//
// FUNCTION: GLIDEDRV 0x107040A0
void UGlideRenderDevice::Flush()
{
	guard(UGlideRenderDevice::Flush);
	for( INT i=0; i<NumTmu; i++ )
		States[i].Flush();
	grGammaCorrectionValue( 0.5 + 1.5*Viewport->GetOuterUClient()->Brightness );
	unguard;
}

/*-----------------------------------------------------------------------------
	Texture downloading.
-----------------------------------------------------------------------------*/

// A 16-bit texel in one of Glide's three 16-bit formats.
union FGlideColor
{
	struct { _WORD B:4, G:4, R:4, A:4; } Color4444;
	struct { _WORD B:5, G:5, R:5, A:1; } Color1555;
	struct { _WORD B:5, G:6, R:5; } Color565;
	_WORD Word;
};

//
// Converts a texture's mipmaps and downloads them to TMU memory, allocating
// the memory first if Address is the null address.
//
// FUNCTION: GLIDEDRV 0x10704250
DWORD FGlideTMU::DownloadTexture( FTextureInfo& Info, DWORD Address, DWORD PolyFlags, INT iFirstMip, INT iLastMip, GrTexInfo* TexInfo, QWORD CacheID, FMemCache::FCacheItem*& Item, INT USize, INT VSize )
{
	guard(UGlideRenderDevice::DownloadTexture);
	FMemMark Mark(GMem);
	INT Size = USize*VSize;

	// Allocate the memory.
	INT MemRequired = grTexCalcMemRequired( TexInfo->smallLod, TexInfo->largeLod, TexInfo->aspectRatio, TexInfo->format );
	if( Address==32 )
		Address = (DWORD)Cache.Create( CacheID, Item, MemRequired+96, 32 ) + 32;

	if( Info.Format==TEXF_RGBA7 )
	{
		// A light map: scale it by its maximum colour into 5-6-5.
		GlideStats.Downloads16++;
		GlideStats.DownloadBytes[4] += Item->GetSize();
		Item->SetExtra( 4 );
		clock(GlideStats.Download16Cycles);
		Info.CacheMaxColor();
		_WORD* RTab = &RScale[PYR(Info.MaxColor->R>>1)];
		_WORD* GTab = &GScale[PYR(Info.MaxColor->G>>1)];
		_WORD* BTab = &BScale[PYR(Info.MaxColor->B>>1)];
		_WORD* Data = New<_WORD>(GMem,Size);
		_WORD* Dest = Data;
		for( INT V=0; V<VSize; V+=Info.VSize )
		{
			BYTE* Line = Info.Mips[0]->DataPtr;
			for( INT j=0; j<Info.VClamp; j++ )
			{
				for( INT U=0; U<USize; U+=Info.USize )
				{
					BYTE* Src = Line;
					for( INT k=0; k<Info.UClamp; k++ )
					{
						*Dest++ = GTab[Src[1]] + RTab[Src[2]] + BTab[Src[0]];
						Src += 4;
					}
					Dest += Info.USize - Info.UClamp;
				}
				Line += Info.USize*4;
			}
			Dest += (Info.VSize - Info.VClamp) * Info.USize;
		}
		grTexDownloadMipMapLevelPartial( tmu, Address, TexInfo->largeLod, TexInfo->largeLod, TexInfo->aspectRatio, TexInfo->format, GR_MIPMAPLEVELMASK_BOTH, Data, 0, Info.VClamp-1 );
		unclock(GlideStats.Download16Cycles);
	}
	else if( Info.Format==TEXF_P8 )
	{
		// A palettized texture.
		clock(GlideStats.Download8Cycles);
		BYTE* Tile = NULL;
		if( USize!=Info.Mips[iFirstMip]->USize || VSize!=Info.Mips[iFirstMip]->VSize )
			Tile = New<BYTE>(GMem,Size);
		_WORD* Data16 = NULL;
		FGlideColor* Palette16 = NULL;
		if( PolyFlags & 8 )
		{
			// 4-4-4-4 with alpha.
			Palette16 = New<FGlideColor>(GMem,256);
			Data16    = New<_WORD>(GMem,Size);
			for( INT i=0; i<256; i++ )
			{
				Palette16[i].Color4444.R = Info.Palette[i].R >> 4;
				Palette16[i].Color4444.G = Info.Palette[i].G >> 4;
				Palette16[i].Color4444.B = Info.Palette[i].B >> 4;
				Palette16[i].Color4444.A = Info.Palette[i].A >> 4;
			}
			GlideStats.Downloads16++;
			GlideStats.DownloadBytes[2] += Item->GetSize();
			Item->SetExtra( 2 );
		}
		else if( PolyFlags & 1 )
		{
			// 1-5-5-5, colour 0 transparent.
			Palette16 = New<FGlideColor>(GMem,256);
			Data16    = New<_WORD>(GMem,Size);
			for( INT i=0; i<256; i++ )
			{
				Palette16[i].Color1555.R = Info.Palette[i].R >> 3;
				Palette16[i].Color1555.G = Info.Palette[i].G >> 3;
				Palette16[i].Color1555.B = Info.Palette[i].B >> 3;
				Palette16[i].Color1555.A = 1;
			}
			Palette16[0].Word = 0;
			GlideStats.Downloads16++;
			GlideStats.DownloadBytes[2] += Item->GetSize();
			Item->SetExtra( 2 );
		}
		else if( PolyFlags & 2 )
		{
			// 5-6-5.
			Palette16 = New<FGlideColor>(GMem,256);
			Data16    = New<_WORD>(GMem,Size);
			for( INT i=0; i<256; i++ )
			{
				Palette16[i].Color565.R = Info.Palette[i].R >> 3;
				Palette16[i].Color565.G = Info.Palette[i].G >> 2;
				Palette16[i].Color565.B = Info.Palette[i].B >> 3;
			}
			GlideStats.Downloads16++;
			GlideStats.DownloadBytes[3] += Item->GetSize();
			Item->SetExtra( 3 );
		}
		else
		{
			// 8-bit, through the palette in TMU memory.
			GlideStats.Downloads8++;
			GlideStats.DownloadBytes[1] += Item->GetSize();
			Item->SetExtra( 1 );
		}
		for( INT i=iFirstMip; i<=iLastMip; i++, Size/=4 )
		{
			FMipmapBase* Mip = Info.Mips[i];
			BYTE* Src = Mip->DataPtr;
			if( Tile )
			{
				BYTE* Dest = Tile;
				for( INT V=0; V<VSize; V+=Mip->VSize )
				{
					BYTE* Line = Src;
					for( INT j=0; j<Mip->VSize; j++ )
					{
						for( INT U=0; U<USize; U+=Mip->USize )
						{
							appMemcpy( Dest, Line, Mip->USize );
							Dest += Mip->USize;
						}
						Line += Mip->USize;
					}
				}
				Src = Tile;
			}
			if( Data16 )
			{
				for( INT j=0; j<Size; j++ )
					Data16[j] = Palette16[Src[j]].Word;
				Src = (BYTE*)Data16;
			}
			grTexDownloadMipMapLevel( tmu, Address, TexInfo->largeLod-iFirstMip+i, TexInfo->largeLod, TexInfo->aspectRatio, TexInfo->format, GR_MIPMAPLEVELMASK_BOTH, Src );
		}
		unclock(GlideStats.Download8Cycles);
	}
	else appErrorf( TEXT("Unsupported texture format %i on texture: %s"), Info.Format, Info.Texture->GetFullName() );

	Mark.Pop();
	return Address;
	unguardf(( TEXT("(size=%ix%i, (%i/%i)"), Info.USize, Info.VSize, iFirstMip, iLastMip ));
}

//
// Scales a texture's palette by its maximum colour and downloads it.
//
// FUNCTION: GLIDEDRV 0x10704D30
void FGlideTMU::DownloadPalette( FTextureInfo& Info, FColor InMaxColor )
{
	guard(UGlideRenderDevice::DownloadPalette);
	clock(GlideStats.PaletteCycles);
	GlideStats.Palettes++;
	GlidePaletteCacheID  = Info.PaletteCacheID;
	GlidePaletteMaxColor = InMaxColor;

	// Find or make the scaled palette.
	QWORD CacheID = MakeCacheID( CID_GlidePal, Info.PaletteCacheID ) + ((QWORD)GET_COLOR_DWORD(InMaxColor) << 32);
	FMemCache::FCacheItem* Item = NULL;
	FColor* Palette = (FColor*)GCache.Get( CacheID, Item );
	if( !Palette )
	{
		Palette = (FColor*)GCache.Create( CacheID, Item, 256*sizeof(FColor) );
		FLOAT RScale = 255.0 / Max<BYTE>(GlidePaletteMaxColor.R,1);
		FLOAT GScale = 255.0 / Max<BYTE>(GlidePaletteMaxColor.G,1);
		FLOAT BScale = 255.0 / Max<BYTE>(GlidePaletteMaxColor.B,1);
		for( INT i=0; i<256; i++ )
		{
			Palette[i].B = appFloor( Info.Palette[i].R * RScale );
			Palette[i].G = appFloor( Info.Palette[i].G * GScale );
			Palette[i].R = appFloor( Info.Palette[i].B * BScale );
			Palette[i].A = 0;
		}
	}
	grTexDownloadTable( tmu, GR_TEXTABLE_PALETTE, Palette );
	Item->Unlock();
	unclock(GlideStats.PaletteCycles);
	unguard;
}

/*-----------------------------------------------------------------------------
	Locking.
-----------------------------------------------------------------------------*/

//
// Starts a frame.
//
// FUNCTION: GLIDEDRV 0x107050D0
void UGlideRenderDevice::Lock( FPlane InFlashScale, FPlane InFlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData, INT* HitSize )
{
	guard(UGlideRenderDevice::Lock);
#line 1287
	check(!Locked++);

	// Remember the flash.
	LockFlags  = RenderLockFlags;
	FlashScale = InFlashScale;
	FlashFog   = InFlashFog;

	// Clear the screen.
	grColorMask( RenderLockFlags & LOCKR_ClearScreen, 0 );
	FColor Clear(ScreenClear);
	grBufferClear( GET_COLOR_DWORD(Clear), 0, 0xffff );
	grColorMask( 1, 0 );

	// Reset the statistics.
	appMemzero( &GlideStats, sizeof(GlideStats) );
	unguard;
}

//
// Clears the depth buffer.
//
// FUNCTION: GLIDEDRV 0x10705330
void UGlideRenderDevice::ClearZ( FSceneNode* Frame )
{
	guard(UGlideRenderDevice::ClearZ);
#line 1311
	check(Locked);
	grColorMask( 0, 0 );
	grBufferClear( 0, 0, 0xffff );
	grColorMask( 1, 0 );
	unguard;
}

//
// Draws the screen flash over the frame.
//
// FUNCTION: GLIDEDRV 0x10705410
void UGlideRenderDevice::EndFlash()
{
	guard(UGlideRenderDevice::EndFlash);
	if( FlashScale!=FPlane(.5f,.5f,.5f,0) || FlashFog!=FPlane(0,0,0,0) )
	{
		// The flash colour.
		FLOAT Alpha = Min( FlashScale.X+FlashScale.X, 1.f );
		FColor Color = FColor( FPlane(FlashFog.X,FlashFog.Y,FlashFog.Z,Alpha) );
		grConstantColorValue( GET_COLOR_DWORD(Color) );

		// A quad over the screen.
		GrVertex Verts[4];
		Verts[0].x=0;                     Verts[0].y=0;                     Verts[0].oow=0.5;
		Verts[1].x=0;                     Verts[1].y=Viewport->SizeY;       Verts[1].oow=0.5;
		Verts[2].x=Viewport->SizeX;       Verts[2].y=Viewport->SizeY;       Verts[2].oow=0.5;
		Verts[3].x=Viewport->SizeX;       Verts[3].y=0;                     Verts[3].oow=0.5;
		grDepthMask( 0 );
		grDepthBufferFunction( GR_CMP_ALWAYS );
		guColorCombineFunction( GR_COLORCOMBINE_CCRGB );
		guAlphaSource( GR_ALPHASOURCE_CC_ALPHA );
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_SRC_ALPHA, GR_BLEND_ZERO, GR_BLEND_ZERO );
		grDrawPlanarPolygonVertexList( 4, Verts );
		grDepthMask( 1 );
		grDepthBufferFunction( GR_CMP_LEQUAL );
	}
	unguard;
}

//
// Ends a frame: blits it, or copies it to the viewport's window.
//
// FUNCTION: GLIDEDRV 0x107056E0
void UGlideRenderDevice::Unlock( UBOOL Blit )
{
	guard(UGlideRenderDevice::Unlock);
#line 1359
	check(Locked--);
	for( INT i=0; i<NumTmu; i++ )
		States[i].Tick();
	if( Blit )
	{
		guard(grBufferSwap);
		if( Viewport->IsFullscreen() || hwconfig.SSTs[0].type==GR_SSTTYPE_SST96 )
		{
			// Don't let the board queue more than one frame.
			FTime Start = appSeconds();
			while( grBufferNumPending()>0 && appSeconds()-Start<0.1 );
			grBufferSwap( !DisableVSync );
		}
		else
		{
			// Copy the frame to the window.
			grBufferSwap( 1 );
			GrLfbInfo_t Info;
			appMemzero( &Info, sizeof(Info) );
			Info.size = sizeof(Info);
			grLfbLock( GR_LFB_READ_ONLY, GR_BUFFER_FRONTBUFFER, GR_LFBWRITEMODE_ANY, GR_ORIGIN_UPPER_LEFT, FXFALSE, &Info );
			BYTE* Src  = (BYTE*)Info.lfbPtr;
			BYTE* Dest = Viewport->ScreenPointer;
			for( INT Y=0; Y<Viewport->SizeY; Y++ )
			{
				appMemcpy( Dest, Src, Viewport->SizeX*Viewport->ColorBytes );
				Dest += Viewport->Stride*Viewport->ColorBytes;
				Src  += Info.strideInBytes;
			}
			grLfbUnlock( GR_LFB_READ_ONLY, GR_BUFFER_FRONTBUFFER );
		}
		unguard;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Drawing.
-----------------------------------------------------------------------------*/

//
// Draws a surface in up to five passes.
//
// FUNCTION: GLIDEDRV 0x10705AF0
void UGlideRenderDevice::DrawComplexSurface( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )
{
	guard(UGlideRenderDevice::DrawComplexSurface1TMU);
	FColor FinalColor(255,255,255,0);
	INT ModulateThings = (Surface.Texture!=NULL) + (Surface.LightMap!=NULL) + (Surface.MacroTexture!=NULL);
	FLOAT NearZ = 200.f;
	INT t = 0;
	clock(GlideStats.SurfCycles);
	FMemMark Mark(GMem);
	GlideStats.Surfs++;

	// No detail texture under fog.
	if( Surface.DetailTexture && Surface.FogMap )
		Surface.DetailTexture = NULL;

	// Transform the vertices.
	for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
	{
		Poly->User = New<GrVertex>(GMem,Poly->NumPts);
		for( INT i=0; i<Poly->NumPts; i++ )
		{
			((GrVertex*)Poly->User)[i].r   = (*(FVector*)Poly->Pts[i] - Facet.MapCoords.Origin) | Facet.MapCoords.XAxis;
			((GrVertex*)Poly->User)[i].g   = (*(FVector*)Poly->Pts[i] - Facet.MapCoords.Origin) | Facet.MapCoords.YAxis;
			((GrVertex*)Poly->User)[i].x   = Frame->XB + Poly->Pts[i]->ScreenX + 786432.f;
			((GrVertex*)Poly->User)[i].y   = Frame->YB + Poly->Pts[i]->ScreenY + 786432.f;
			((GrVertex*)Poly->User)[i].z   = Poly->Pts[i]->Point.Z;
			((GrVertex*)Poly->User)[i].oow = Poly->Pts[i]->RZ * Frame->RProj.Z;
		}
	}

	// The texture and light map passes.
	DWORD TexFlags = (Surface.PolyFlags & PF_Masked ? 1 : 0) | ((Surface.PolyFlags & (PF_Modulated|PF_Translucent)) || Surface.Texture->bRealtime ? 4 : 0);
	if( NumTmu!=1 && Surface.LightMap && !(Surface.FogMap && (Surface.PolyFlags & PF_Masked)) )
	{
		// Texture and light map in one pass on two TMUs.
		States[1].SetTexture( *Surface.Texture, TexFlags, 0.0 );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			SetTexCoords( Poly, States[1] );
		}
		States[0].SetTexture( *Surface.LightMap, 0, -0.5 );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			SetTexCoords( Poly, States[0] );
		}
		FinalColor.R = Min( appRound((DOUBLE)States[0].MaxColor.R * (DOUBLE)States[1].MaxColor.R / 255.0), 255 );
		FinalColor.G = Min( appRound((DOUBLE)States[0].MaxColor.G * (DOUBLE)States[1].MaxColor.G / 255.0), 255 );
		FinalColor.B = Min( appRound((DOUBLE)States[0].MaxColor.B * (DOUBLE)States[1].MaxColor.B / 255.0), 255 );
		SetBlending( Surface.PolyFlags );
		grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
		grHints( GR_HINT_STWHINT, GR_STWHINT_ST_DIFF_TMU1 );
		grTexCombine( GR_TMU0, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, FXFALSE, FXFALSE );
		grConstantColorValue( GET_COLOR_DWORD(FinalColor) );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
			grDrawPolygonVertexList( Poly->NumPts, (GrVertex*)Poly->User );
		ResetBlending( Surface.PolyFlags );
		grTexCombine( GR_TMU0, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
		States[0].ResetTMU();
		t = 1;
	}
	else
	{
		// One pass per texture.
		if( ModulateThings>1 )
			guColorCombineFunction( GR_COLORCOMBINE_DECAL_TEXTURE );
		if( Surface.Texture )
		{
			SetBlending( Surface.PolyFlags );
			States[0].SetTexture( *Surface.Texture, TexFlags, 0.0 );
			UpdateModulation( FinalColor, States[0].MaxColor, ModulateThings );
			for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
			{
				SetTexCoords( Poly, States[0] );
				grDrawPolygonVertexList( Poly->NumPts, (GrVertex*)Poly->User );
				GlideStats.SurfPolys++;
			}
			ResetBlending( Surface.PolyFlags );
		}
		if( Surface.PolyFlags & PF_Masked )
			grDepthBufferFunction( GR_CMP_EQUAL );
		if( ModulateThings>0 || (Surface.DetailTexture && DetailTextures) )
			grAlphaBlendFunction( GR_BLEND_DST_COLOR, GR_BLEND_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
		if( Surface.LightMap )
		{
			States[0].SetTexture( *Surface.LightMap, 2, -0.5 );
			UpdateModulation( FinalColor, States[0].MaxColor, ModulateThings );
			for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
			{
				SetTexCoords( Poly, States[0] );
				grDrawPolygonVertexList( Poly->NumPts, (GrVertex*)Poly->User );
			}
		}
	}
	grAlphaBlendFunction( GR_BLEND_DST_COLOR, GR_BLEND_SRC_COLOR, GR_BLEND_ONE, GR_BLEND_ZERO );

	// The macro texture.
	if( Surface.MacroTexture )
	{
		States[t].SetTexture( *Surface.MacroTexture, 2, 0.0 );
		UpdateModulation( FinalColor, States[t].MaxColor, ModulateThings );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			SetTexCoords( Poly, States[t] );
			grDrawPolygonVertexList( Poly->NumPts, (GrVertex*)Poly->User );
		}
	}

	// The detail texture, fading out with distance.
	if( Surface.DetailTexture && DetailTextures )
	{
		States[t].SetTexture( *Surface.DetailTexture, 6, 0.0 );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			UBOOL IsNear[32];
			INT Count=0;
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				IsNear[i] = ((GrVertex*)Poly->User)[i].z < NearZ;
				Count    += IsNear[i];
			}
			if( Count )
			{
				GrVertex Verts[32];
				INT n=0;
				States[t].SetTexture( *Surface.DetailTexture, 6, 0.0 );
				for( INT i=0, j=Poly->NumPts-1; i<Poly->NumPts; j=i++ )
				{
					if( IsNear[i] ^ IsNear[j] )
					{
						// Clip the edge at NearZ.
						FLOAT Dist  = (((GrVertex*)Poly->User)[i].z - NearZ) / (((GrVertex*)Poly->User)[i].z - ((GrVertex*)Poly->User)[j].z);
						FLOAT Dist1 = 1.0 - Dist;
						Verts[n].z   = NearZ;
						Verts[n].oow = 1.0 / NearZ;
						Verts[n].x   = (Poly->Pts[i]->ScreenX * ((GrVertex*)Poly->User)[i].z * Dist1 + Poly->Pts[j]->ScreenX * ((GrVertex*)Poly->User)[j].z * Dist) * Verts[n].oow + Frame->XB + 786432.f;
						Verts[n].y   = (Poly->Pts[i]->ScreenY * ((GrVertex*)Poly->User)[i].z * Dist1 + Poly->Pts[j]->ScreenY * ((GrVertex*)Poly->User)[j].z * Dist) * Verts[n].oow + Frame->YB + 786432.f;
						Verts[n].tmuvtx[t].sow = ((Dist*((GrVertex*)Poly->User)[j].r + Dist1*((GrVertex*)Poly->User)[i].r) - Surface.DetailTexture->Pan.X) * States[t].UScale * Verts[n].oow;
						Verts[n].tmuvtx[t].tow = ((Dist*((GrVertex*)Poly->User)[j].g + Dist1*((GrVertex*)Poly->User)[i].g) - Surface.DetailTexture->Pan.Y) * States[t].VScale * Verts[n].oow;
						n++;
					}
					if( IsNear[i] )
					{
						GrVertex& A = ((GrVertex*)Poly->User)[i];
						Verts[n].z   = A.z;
						Verts[n].oow = A.oow;
						Verts[n].x   = A.x;
						Verts[n].y   = A.y;
						Verts[n].tmuvtx[t].sow = (A.r - Surface.DetailTexture->Pan.X) * States[t].UScale * Verts[n].oow;
						Verts[n].tmuvtx[t].tow = (A.g - Surface.DetailTexture->Pan.Y) * States[t].VScale * Verts[n].oow;
						n++;
					}
				}
				for( i=0; i<n; i++ )
					Verts[i].a = Min( (NearZ/Verts[i].z - 1.f) * 100.f, 255.f );
				grDepthBiasLevel( 0 );
				grAlphaCombine( GR_COMBINE_FUNCTION_LOCAL_ALPHA, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE );
				grConstantColorValue( 0x7f7f7f );
				grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
				grDrawPolygonVertexList( n, Verts );
				grDepthBiasLevel( 16 );
			}
		}
	}

	// The fog map.
	if( Surface.FogMap )
	{
		States[t].SetTexture( *Surface.FogMap, 2, -0.5 );
		FinalColor.R = States[t].MaxColor.R;
		FinalColor.G = States[t].MaxColor.G;
		FinalColor.B = States[t].MaxColor.B;
		grConstantColorValue( GET_COLOR_DWORD(FinalColor) );
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
		grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			SetTexCoords( Poly, States[t] );
			grDrawPolygonVertexList( Poly->NumPts, (GrVertex*)Poly->User );
		}
	}

	// Restore the state.
	if( NumTmu>1 )
	{
		grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
		grTexCombine( GR_TMU0, GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, FXFALSE, FXFALSE );
		States[1].ResetTMU();
		grHints( GR_HINT_STWHINT, 0 );
	}
	if( Surface.PolyFlags & PF_Masked )
		grDepthBufferFunction( GR_CMP_LEQUAL );
	Mark.Pop();
	unclock(GlideStats.SurfCycles);
	unguard;
}

/*-----------------------------------------------------------------------------
	FGlideTMU texture setting.
-----------------------------------------------------------------------------*/

//
// Makes a texture current on the TMU, downloading it if needed.
//
// FUNCTION: GLIDEDRV 0x107070F0
inline void FGlideTMU::SetTexture( FTextureInfo& Info, DWORD PolyFlags, FLOAT PanBias )
{
	guard(FGlideTMU::SetTexture);

	// How the texture is stored.
	if( Info.Palette && Info.Palette[128].A!=255 )
		PolyFlags |= 12;
	if( Info.Format!=TEXF_P8 )
		PolyFlags |= 2;
	QWORD CacheID = Info.CacheID + ((QWORD)PolyFlags << 59);
	if( CacheID!=TextureCacheID )
	{
		ResetTexture();
		TextureCacheID = CacheID;

		// Its Glide format.
		GrTexInfo TexInfo;
		TexInfo.format
		=	(PolyFlags & 8) ? GR_TEXFMT_ARGB_4444
		:	(PolyFlags & 1) ? GR_TEXFMT_ARGB_1555
		:	(PolyFlags & 2) ? GR_TEXFMT_RGB_565
		:	                  GR_TEXFMT_P_8;

		// Its size: Glide's largest is 256x256, its aspect at most 8:1.
		INT UBits1 = Max( (INT)Info.Mips[0]->UBits, Info.Mips[0]->VBits-3 );
		INT VBits1 = Max( (INT)Info.Mips[0]->VBits, Info.Mips[0]->UBits-3 );
		INT MaxBits = Max( UBits1, VBits1 );
		INT iFirstMip = Max( MaxBits, 8 ) - 8;
		INT iLastMip  = Min( iFirstMip+8, Info.NumMips-1 );
		if( iFirstMip>=Info.NumMips )
			appErrorf( TEXT("Encountered texture over 256x256 without sufficient mipmaps ['%s']"), Info.Texture->GetFullName() );
		TexInfo.aspectRatio = VBits1 - UBits1 + 3;
		TexInfo.largeLod    = Max(8-MaxBits,0);
		TexInfo.smallLod    = TexInfo.largeLod + iLastMip - iFirstMip;

		// Download it if it isn't cached or has changed.
		DWORD Address = (DWORD)Cache.Get( CacheID, TextureItem, 32 ) + 32;
		if( Address==32 || Info.bRealtimeChanged || (Info.Format==TEXF_RGBA7 && GET_COLOR_DWORD(*Info.MaxColor)==0xffffffff) )
		{
			Address = DownloadTexture( Info, Address, PolyFlags, iFirstMip, iLastMip, &TexInfo, CacheID, TextureItem, 1<<(UBits1-iFirstMip), 1<<(VBits1-iFirstMip) );
			Info.bRealtimeChanged = 0;
			if( Info.Texture )
				Info.Texture->bRealtimeChanged = 0;
		}
		grTexSource( tmu, Address, GR_MIPMAPLEVELMASK_BOTH, &TexInfo );

		// Its colour scale.
		MaxColor = (Info.Format==TEXF_RGBA7 || !(PolyFlags & 15)) ? *Info.MaxColor : FColor(255,255,255,255);
		Scale = (FLOAT)(256 >> iFirstMip) / Min( 256, Max(Info.USize,Info.VSize) );

		// The palette.
		if( !(PolyFlags & 11) && (Info.PaletteCacheID!=GlidePaletteCacheID || GET_COLOR_DWORD(GlidePaletteMaxColor)!=GET_COLOR_DWORD(MaxColor)) )
			DownloadPalette( Info, MaxColor );
	}
	UScale = Scale / Info.UScale;
	VScale = Scale / Info.VScale;
	UPan   = PanBias * Info.UScale + Info.Pan.X;
	VPan   = PanBias * Info.VScale + Info.Pan.Y;
	unguard;
}

/*-----------------------------------------------------------------------------
	Drawing, continued.
-----------------------------------------------------------------------------*/

// The vertices of the last Gouraud polygon.
// GLOBAL: GLIDEDRV 0x1071EAC8
GrVertex GlideVerts[32];

//
// Draws a Gouraud-shaded polygon.
//
// FUNCTION: GLIDEDRV 0x107075D0
void UGlideRenderDevice::DrawGouraudPolygon( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span )
{
	guard(UGlideRenderDevice::DrawGouraudPolygon);
	clock(GlideStats.PolyCycles);
	GlideStats.Polys++;

	// Translucent and masked: translucent with colour 0 black.
	FColor OldColor = Info.Palette[0];
	if( (PolyFlags & PF_Masked) && (PolyFlags & PF_Translucent) )
	{
		PolyFlags &= ~PF_Masked;
		Info.Palette[0] = FColor(0,0,0,255);
	}
	INT t=0;
	States[t].SetTexture( Info, (PolyFlags & PF_Masked | 8) >> 1, 0.0 );

	// The vertices.
	for( INT i=0; i<NumPts; i++ )
	{
		GlideVerts[i].x   = Frame->XB + Pts[i]->ScreenX + 786432.f;
		GlideVerts[i].y   = Frame->YB + Pts[i]->ScreenY + 786432.f;
		GlideVerts[i].r   = Pts[i]->Light.X * 255.f;
		GlideVerts[i].g   = Pts[i]->Light.Y * 255.f;
		GlideVerts[i].b   = Pts[i]->Light.Z * 255.f;
		GlideVerts[i].oow = Pts[i]->RZ * Frame->RProj.Z;
		GlideVerts[i].tmuvtx[0].sow = Pts[i]->U * States[t].UScale * GlideVerts[i].oow;
		GlideVerts[i].tmuvtx[0].tow = Pts[i]->V * States[t].VScale * GlideVerts[i].oow;
	}

	// Draw it.
	SetBlending( PolyFlags );
	guColorCombineFunction( (~PolyFlags & PF_Modulated | 0x80) >> 5 );
	grDrawPolygonVertexList( NumPts, GlideVerts );
	ResetBlending( PolyFlags );

	// Fog it.
	if( (PolyFlags & (PF_RenderFog|PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive))==PF_RenderFog )
	{
		for( INT i=0; i<NumPts; i++ )
		{
			GlideVerts[i].r = Pts[i]->Fog.X * 255.f;
			GlideVerts[i].g = Pts[i]->Fog.Y * 255.f;
			GlideVerts[i].b = Pts[i]->Fog.Z * 255.f;
		}
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
		guColorCombineFunction( GR_COLORCOMBINE_ITRGB );
		grDrawPolygonVertexList( NumPts, GlideVerts );
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO, GR_BLEND_ZERO );
	}
	Info.Palette[0] = OldColor;
	unclock(GlideStats.PolyCycles);
	unguard;
}

//
// Snaps a screen coordinate to Glide's fixed subpixel grid.
//
inline FLOAT Snap( FLOAT F )
{
	return F + 786432.f;
}

//
// Draws a rectangle of a texture.
//
// FUNCTION: GLIDEDRV 0x10707AF0
void UGlideRenderDevice::DrawTile( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags )
{
	guard(UGlideRenderDevice::DrawTile);
	clock(GlideStats.PolyCycles);
	GlideStats.Polys++;

	// Translucent and masked: translucent with colour 0 black.
	FColor OldColor = Info.Palette[0];
	if( (PolyFlags & (PF_Masked|PF_Translucent))==(PF_Masked|PF_Translucent) )
	{
		PolyFlags &= ~PF_Masked;
		Info.Palette[0] = FColor(0,0,0,255);
	}
	if( Info.Palette[128].A!=255 && !(PolyFlags & PF_Translucent) )
		PolyFlags |= PF_Highlighted;

	// The colour.
	FPlane P = Color;
	FColor C = FColor(P);
	grConstantColorValue( GET_COLOR_DWORD(C) );
	States[0].SetTexture( Info, (PolyFlags & PF_Masked | 8) >> 1, 0.0 );

	// The quad.
	FLOAT RZ = 1.0 / Z;
	X += Frame->XB + 0.25;
	Y += Frame->YB + 0.25;
	GrVertex Verts[4];
	Verts[0].x=Snap(X   ); Verts[0].y=Snap(Y   ); Verts[0].oow=RZ; Verts[0].tmuvtx[0].sow=RZ*States[0].UScale*(U   ); Verts[0].tmuvtx[0].tow=RZ*States[0].VScale*(V   );
	Verts[1].x=Snap(X   ); Verts[1].y=Snap(Y+YL); Verts[1].oow=RZ; Verts[1].tmuvtx[0].sow=RZ*States[0].UScale*(U   ); Verts[1].tmuvtx[0].tow=RZ*States[0].VScale*(V+VL);
	Verts[2].x=Snap(X+XL); Verts[2].y=Snap(Y+YL); Verts[2].oow=RZ; Verts[2].tmuvtx[0].sow=RZ*States[0].UScale*(U+UL); Verts[2].tmuvtx[0].tow=RZ*States[0].VScale*(V+VL);
	Verts[3].x=Snap(X+XL); Verts[3].y=Snap(Y   ); Verts[3].oow=RZ; Verts[3].tmuvtx[0].sow=RZ*States[0].UScale*(U+UL); Verts[3].tmuvtx[0].tow=RZ*States[0].VScale*(V   );

	// Draw it.
	SetBlending( PolyFlags );
	guColorCombineFunction( (~PolyFlags & PF_Modulated | 0x100) >> 6 );
	grDrawPlanarPolygonVertexList( 4, Verts );
	ResetBlending( PolyFlags );

	// Fog it.
	if( PolyFlags & PF_RenderFog )
	{
		if( PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive) )
			grDepthMask( 0 );
		FColor F = FColor(Fog);
		grConstantColorValue( GET_COLOR_DWORD(F) );
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ZERO, GR_BLEND_ZERO );
		guColorCombineFunction( GR_COLORCOMBINE_TEXTURE_TIMES_CCRGB );
		grDrawPlanarPolygonVertexList( 4, Verts );
		grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO, GR_BLEND_ZERO );
		if( PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive) )
			grDepthMask( 1 );
	}
	Info.Palette[0] = OldColor;
	unclock(GlideStats.PolyCycles);
	unguard;
}

/*-----------------------------------------------------------------------------
	Statistics and commands.
-----------------------------------------------------------------------------*/

//
// Gets the statistics.
//
// FUNCTION: GLIDEDRV 0x10708240
void UGlideRenderDevice::GetStats( TCHAR* Result )
{
	guard(UGlideRenderDevice::GetStats);
	appSprintf
	(
		Result,
		TEXT("pal=%03i (%04.1f) down8=%03i (%04.1f) down16=%03i (%04.1f) surfs=%03i/%03i (%04.1f) tris=%03i (%04.1f)"),
		GlideStats.Palettes,
		GlideStats.PaletteCycles * GSecondsPerCycle * 1000.0,
		GlideStats.Downloads8,
		GlideStats.Download8Cycles * GSecondsPerCycle * 1000.0,
		GlideStats.Downloads16,
		GlideStats.Download16Cycles * GSecondsPerCycle * 1000.0,
		GlideStats.Surfs,
		GlideStats.SurfPolys,
		GlideStats.SurfCycles * GSecondsPerCycle * 1000.0,
		GlideStats.Polys,
		GlideStats.PolyCycles * GSecondsPerCycle * 1000.0
	);
	unguard;
}

//
// Executes a console command.
//
// FUNCTION: GLIDEDRV 0x107083A0
UBOOL UGlideRenderDevice::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UGlideRenderDevice::Exec);
	if( URenderDevice::Exec( Cmd, Ar ) )
	{
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("TMUDETAIL")) )
	{
		DetailStats = !DetailStats;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetRes")) )
	{
		Ar.Logf( TEXT("512x384 640x480 800x600 1024x768 1280x1024 1600x1200") );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetColorDepths")) )
	{
		Ar.Logf( TEXT("16") );
		return 1;
	}
	return 0;
	unguard;
}

//
// Draws a 2D line.
//
// FUNCTION: GLIDEDRV 0x107084E0
void UGlideRenderDevice::Draw2DLine( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FVector P1, FVector P2 )
{
	guard(UGlideRenderDevice::Draw2DLine);
	GrVertex Verts[2];
	Verts[0].x = P1.X; Verts[0].y = P1.Y; Verts[0].oow = Verts[0].z = P1.Z;
	Verts[1].x = P2.X; Verts[1].y = P2.Y; Verts[1].oow = Verts[1].z = P2.Z;
	grColorCombine( GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE );
	grAlphaCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE );
	grAlphaBlendFunction( GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO );
	FColor C;
	C.R = (BYTE)(Color.X*255.f);
	C.G = (BYTE)(Color.Y*255.f);
	C.B = (BYTE)(Color.Z*255.f);
	C.A = 255;
	grConstantColorValue( GET_COLOR_DWORD(C) );
	grDrawLine( &Verts[0], &Verts[1] );
	unguard;
}

//
// Draws a 2D point (not supported).
//
// FUNCTION: GLIDEDRV 0x10708610
void UGlideRenderDevice::Draw2DPoint( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FLOAT X1, FLOAT Y1, FLOAT X2, FLOAT Y2, FLOAT Z )
{
	guard(UGlideRenderDevice::Draw2DPoint);
	unguard;
}

// FUNCTION: GLIDEDRV 0x10708630
void UGlideRenderDevice::PushHit( const BYTE* Data, INT Count )
{
	guard(UGlideRenderDevice::PushHit);
	unguard;
}

// FUNCTION: GLIDEDRV 0x10708650
void UGlideRenderDevice::PopHit( INT Count, UBOOL bForce )
{
	guard(UGlideRenderDevice::PopHit);
	unguard;
}

//
// Reads the screen's pixels.
//
// FUNCTION: GLIDEDRV 0x10708670
void UGlideRenderDevice::ReadPixels( FColor* Pixels, INT BitCount )
{
	guard(UGlideRenderDevice::ReadPixels);
	INT X = grSstScreenWidth();
	INT Y = grSstScreenHeight();
	if( BitCount==16 )
	{
		grLfbReadRegion( GR_BUFFER_FRONTBUFFER, 0, 0, X, Y, X*2, Pixels );
	}
	else
	{
		FColor* Dest = Pixels;
		FMemMark Mark(GMem);
		_WORD* Src = New<_WORD>(GMem,X*Y);
		grLfbReadRegion( GR_BUFFER_FRONTBUFFER, 0, 0, X, Y, X*2, Src );
		FLOAT Gamma = 1.5*Viewport->GetOuterUClient()->Brightness + 0.5;
		for( INT i=0; i<X*Y; i++ )
		{
			BYTE C;
			C = (Src[i]>>8) & 0xf8;
			Dest[i].B = C + (C>>5);
			Dest[i].B = Min( Dest[i].B*Gamma, 255.f );
			C = (Src[i]>>3) & 0xfc;
			Dest[i].G = C + (C>>6);
			Dest[i].G = Min( Dest[i].G*Gamma, 255.f );
			C = Src[i]<<3;
			Dest[i].R = C + (C>>5);
			Dest[i].R = Min( Dest[i].R*Gamma, 255.f );
		}
		Mark.Pop();
	}
	unguard;
}

//
// Sets the blend ratio for PF_Blended.
//
// FUNCTION: GLIDEDRV 0x10708920
UBOOL UGlideRenderDevice::SetBlendRatio( FLOAT Ratio )
{
	guard(UGlideRenderDevice::SetBlendRatio);
	static FLOAT BlendRatio;
	BlendRatio = Ratio;
	grConstantColorValue( 0x7f7f7f - ((INT)(Ratio*-255.f) << 24) );
	return 1;
	unguard;
}

// FUNCTION: GLIDEDRV 0x10708960
UBOOL UGlideRenderDevice::SetDepthBias( FLOAT Bias )
{
	grDepthBiasLevel( (INT)(Bias*0.3 + 16.0) );
	return 0;
}

// FUNCTION: GLIDEDRV 0x10708990
UBOOL UGlideRenderDevice::SetZBufferTest( EZBufferTest Test )
{
	if( Test==ZTEST_Less )
		grDepthBufferFunction( GR_CMP_LESS );
	else if( Test==ZTEST_LessEqual )
		grDepthBufferFunction( GR_CMP_LEQUAL );
	else if( Test==ZTEST_Equal )
		grDepthBufferFunction( GR_CMP_EQUAL );
	else if( Test==ZTEST_GreaterEqual )
		grDepthBufferFunction( GR_CMP_GEQUAL );
	else if( Test==ZTEST_Greater )
		grDepthBufferFunction( GR_CMP_GREATER );
	else if( Test==ZTEST_Always )
		grDepthBufferFunction( GR_CMP_ALWAYS );
	return 0;
}

/*-----------------------------------------------------------------------------
	Unreal package implementation.
-----------------------------------------------------------------------------*/

// FUNCTION: GLIDEDRV 0x10701380
IMPLEMENT_PACKAGE(GlideDrv);

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
