/*=============================================================================
	UnMeTaL.cpp: Unreal support for S3's MeTaL API.

	UMeTaLRenderDevice drives the S3 Savage chips through MeTaL. Three
	families are told apart by the chip ID: the Savage4 (GX4, three
	texture units), the Savage2000 (MS1, two) and the Savage3D (GX3, one).
	Textures live in a cache of MeTaL texture handles, kept in an LRU list
	and a hash table on the texture's cache ID; palettes are shared between
	textures through a table of their own. Surfaces are drawn with one
	texture per unit where the chip has them, in passes otherwise.
=============================================================================*/

#include <windows.h>
#include <ddraw.h>
#include "Engine.h"
#include "UnRender.h"
#include "MeTaL.h"

/*-----------------------------------------------------------------------------
	Definitions.
-----------------------------------------------------------------------------*/

// The Collective's poly flags, as in UnMeshRn.cpp.
#define PF_Blended		0x00020000	/* STY_Blended: by the device's blend ratio. */
#define PF_Subtractive	0x20000000	/* STY_Subtractive. */

// Depth tests that only the drivers show to exist (UnRenDev.h lists the other four).
enum
{
	ZTEST_Greater = 5,
	ZTEST_Always  = 6,
};

// Cache sizes.
#define MAX_TEXTURE_CACHE	2048
#define MAX_PALETTE_CACHE	1024
#define TEXTURE_HASH_SIZE	1024
#define MAX_TEXTURE_UNITS	3
#define MAX_VERTS			2048

// The scratch buffer for converted light maps.
#define SCRATCH_SIZE		0x160000

// A colour as MeTaL takes it.
#define MTL_RGBA(r,g,b,a)	((DWORD)(((a)<<24)|((r)<<16)|((g)<<8)|(b)))

// The hash of a texture cache ID.
#define TEXTURE_HASH(id)	(((DWORD)((id)>>30) ^ (DWORD)((id)>>20) ^ (DWORD)((id)>>10) ^ (DWORD)(id)) & (TEXTURE_HASH_SIZE-1))

// A fog colour as MeTaL takes it.
inline DWORD MetalFogColor( FColor C )
{
	DWORD D = GET_COLOR_DWORD(C);
	return ((D>>16) & 0xff) + ((D & 0xff) << 16) + (D & 0xff00);
}

// A colour with alpha as MeTaL takes it.
inline DWORD MetalColor( FColor C )
{
	return MTL_RGBA(C.R,C.G,C.B,C.A);
}

/*-----------------------------------------------------------------------------
	Vertices.
-----------------------------------------------------------------------------*/

// A vertex with depth and one texture (the Savage3D's).
struct MTLVERTEX_TL
{
	FLOAT	x, y, z, rhw;
	DWORD	color, specular;
	FLOAT	u, v;
};

// A vertex with one texture.
struct MTLVERTEX_1
{
	FLOAT	x, y, rhw;
	DWORD	color;
	FLOAT	u, v;
};

// A vertex with two textures.
struct MTLVERTEX_2
{
	FLOAT	x, y, rhw;
	DWORD	color;
	FLOAT	u0, v0, u1, v1;
};

// A vertex with three textures.
struct MTLVERTEX_3
{
	FLOAT	x, y, rhw;
	DWORD	color;
	FLOAT	u0, v0, u1, v1, u2, v2;
};

// Texture coordinates before scaling.
struct MTLUV
{
	FLOAT	u, v;
};

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// The display modes: size, bytes per pixel and MeTaL's mode number.
// GLOBAL: METALDRV 0x1060C030
struct FMetalResolution
{
	INT X, Y, Bytes, Mode;
} MetalResolutions[16] =
{
	{  512,  384, 2,  1 }, {  512,  384, 4,  6 },
	{  640,  480, 2,  3 }, {  640,  480, 4,  8 },
	{  720,  480, 2, 22 }, {  720,  480, 4, 23 },
	{  800,  600, 2,  4 }, {  800,  600, 4, 10 },
	{ 1024,  768, 2,  9 }, { 1024,  768, 4, 15 },
	{ 1152,  864, 2, 16 }, { 1152,  864, 4, 17 },
	{ 1280, 1024, 2, 18 }, { 1280, 1024, 4, 19 },
	{ 1600, 1200, 2, 20 }, { 1600, 1200, 4, 21 },
};

// Texture combine blocks.
// GLOBAL: METALDRV 0x1060C130
MTLCOMBINE CombineModulate	= { 0, 1, 0, 1,  4, 0, 1,  4, 0, 0, 0, 0 };
// GLOBAL: METALDRV 0x1060C160
MTLCOMBINE CombineDecal		= { 0, 1, 0, 1,  0, 0, 1,  0, 0, 0, 0, 0 };
// GLOBAL: METALDRV 0x1060C190
MTLCOMBINE CombineLightMap	= { 0, 1, 0, 3,  0, 0, 3,  0, 0, 0, 0, 0 };
// GLOBAL: METALDRV 0x1060C1C0
MTLCOMBINE CombineDisable	= { 0, 1, 1, 3, 13, 1, 3, 13, 0, 0, 0, 0 };
// GLOBAL: METALDRV 0x1060C1F0
MTLCOMBINE CombineFogMap	= { 0, 1, 0, 3,  0, 0, 3,  0, 0, 0, 0, 0 };

// The gamma ramp, and the one that adds the screen flash.
// GLOBAL: METALDRV 0x1060C654
BYTE GammaRamp[256*4];
// GLOBAL: METALDRV 0x1061CA58
BYTE FlashRamp[256*4];

// Vertex buffers.
// GLOBAL: METALDRV 0x1060CA58
MTLVERTEX_2  SurfaceVertsMS1[MAX_VERTS];
// GLOBAL: METALDRV 0x1061CE58
MTLUV        SurfaceUV[MAX_VERTS];
// GLOBAL: METALDRV 0x10620E58
MTLVERTEX_3  SurfaceVertsGX4[MAX_VERTS];
// GLOBAL: METALDRV 0x10634E58
MTLVERTEX_1  GouraudVertsMS1[32];
// GLOBAL: METALDRV 0x10635650
MTLVERTEX_TL SurfaceVertsGX3[MAX_VERTS];
// GLOBAL: METALDRV 0x10645650
MTLVERTEX_TL GouraudVertsGX3[32];

/*-----------------------------------------------------------------------------
	Cache entries.
-----------------------------------------------------------------------------*/

// A palette in the palette table.
struct palette_data_tag
{
	QWORD	id;				// The palette's cache ID.
	INT		refcount;		// Textures that use it.
	DWORD	handle;			// MeTaL's handle.
	UBOOL	used;
	UBOOL	isfallback;		// Whether handle is the shared fallback palette.
};

// A texture in the texture cache.
struct texinfo_data_tag
{
	QWORD				id;				// The texture's cache ID.
	QWORD				palette_id;		// The cache ID of its palette.
	texinfo_data_tag*	hash_next;		// Next in its hash chain.
	texinfo_data_tag*	prev;			// LRU list, most recent first.
	texinfo_data_tag*	next;
	DWORD				vram_handle;	// MeTaL's handle.
	palette_data_tag*	palette;		// Its palette, if paletted.
	INT					levels;			// Mipmap levels.
	UBOOL				used;
	INT					format;			// MeTaL's texture format.
};

/*-----------------------------------------------------------------------------
	UMeTaLRenderDevice.
-----------------------------------------------------------------------------*/

//
// The MeTaL rendering device.
//
class DLL_EXPORT UMeTaLRenderDevice : public URenderDevice
{
	DECLARE_CLASS(UMeTaLRenderDevice,URenderDevice,CLASS_Config,MeTaLDrv)

	// Variables.
	MTL*				metal;
	INT					ViewportX, ViewportY;
	FPlane				FlashScale, FlashFog;
	DWORD				LockFlags;
	UBOOL				DeviceOpen;
	UBOOL				DisableTripleBuffering;
	UBOOL				Enable32BitZ;
	UBOOL				EnableFastFlashblend;
	UBOOL				UseDistanceFog;
	FLOAT				Brightness;
	bool				InScene;
	INT					ResX, ResY, ResBits, ResMode;
	bool				IsMS1, IsGX4;
	INT					m_nTextureUnits;
	DWORD				VideoMemory;
	DWORD				BufferFlags;
	DWORD				ZBufferFlags;
	FLOAT				BlendRatio;
	FLOAT				FogDistance;
	FColor				FogColor;
	UBOOL				FogEnabled;
	UBOOL				FogIsBlack;
	UBOOL				FogColorIsBlack;
	UBOOL				FlashRampSet;
	DWORD				FlashColor;
	UBOOL				FlashActive;
	texinfo_data_tag*	lru_head;
	texinfo_data_tag*	lru_tail;
	texinfo_data_tag*	hash_table[TEXTURE_HASH_SIZE];
	texinfo_data_tag	texinfo_cache[MAX_TEXTURE_CACHE];
	palette_data_tag	palette_table[MAX_PALETTE_CACHE];
	QWORD				current_id[MAX_TEXTURE_UNITS];
	texinfo_data_tag*	current_entry[MAX_TEXTURE_UNITS];
	INT					next_free;
	DWORD				texture_pool0;
	DWORD				texture_pool1;
	DWORD*				scratch;
	DWORD				scratch_size;
	DWORD				fallback_palette;
	FLOAT				UScale[MAX_TEXTURE_UNITS];
	FLOAT				VScale[MAX_TEXTURE_UNITS];
	INT					ClearCount;

	// Constructor.
	UMeTaLRenderDevice()
	{
		metal = NULL;
		InScene = 0;
		scratch_size = 0;
		scratch = NULL;
	}

	// Inlines.
	void Flush()
	{
		Flush( 1 );
	}
	void SetFogActive( UBOOL bActive, UBOOL bBlack )
	{
		if( bActive && FogDistance>0.f )
		{
			if( !FogEnabled )
			{
				metal->mtlSetState( MTL_STATE_FOG_ENABLE, 1 );
				FogEnabled = 1;
			}
			if( bBlack )
			{
				if( !FogIsBlack && !FogColorIsBlack )
				{
					metal->mtlSetState( MTL_STATE_FOGCOLOR, MetalFogColor(FColor(0,0,0,0)) );
					FogColorIsBlack = 1;
				}
			}
			else if( FogColorIsBlack )
			{
				metal->mtlSetState( MTL_STATE_FOGCOLOR, MetalFogColor(FogColor) );
				FogColorIsBlack = 0;
			}
		}
		else if( FogEnabled )
		{
			metal->mtlSetState( MTL_STATE_FOG_ENABLE, 0 );
			FogEnabled = 0;
		}
	}
	UBOOL SetFogDistance( FLOAT Distance, FColor Color )
	{
		if( !UseDistanceFog )
			return 0;
		if( Distance>=0.f )
		{
			if( FogDistance!=Distance )
			{
				FogDistance = Distance;
				if( Distance!=0.f )
				{
					static const FLOAT wNear=1.f, wFar=32767.f;
					static const DWORD wNearFactor = (DWORD)(32767.f / wNear);
					static const DWORD wFarFactor  = (DWORD)(65535.f / wFar);
					metal->mtlSetState( MTL_STATE_FOG_START, 0 );
					metal->mtlSetState( MTL_STATE_FOG_END, (DWORD)(wFarFactor * Distance) );
					SetFogActive( 1, 0 );
				}
				else SetFogActive( 0, 0 );
			}
			if( GET_COLOR_DWORD(FogColor)!=GET_COLOR_DWORD(Color) )
			{
				FogColor = Color;
				metal->mtlSetState( MTL_STATE_FOGCOLOR, MetalFogColor(Color) );
			}
			FogIsBlack = (Color==FColor(0,0,0,0));
		}
		return 1;
	}
	INT PickRes( INT NewX, INT NewY, INT NewColorBytes )
	{
		INT i;
		for( i=(NewColorBytes==4); NewX>MetalResolutions[i].X && i<=15; i+=2 );
		return i;
	}
	void AddEntryToHead( texinfo_data_tag* Entry )
	{
		if( lru_head )
			lru_head->prev = Entry;
		Entry->next = lru_head;
		Entry->prev = NULL;
		lru_head = Entry;
	}
	void UnlinkEntry( texinfo_data_tag* Entry )
	{
		if( Entry->prev )
			Entry->prev->next = Entry->next;
		else
			lru_head = Entry->next;
		if( Entry->next )
			Entry->next->prev = Entry->prev;
		else
			lru_tail = Entry->prev;
	}
	void SetBlending( DWORD PolyFlags );
	void ResetBlending( DWORD PolyFlags );

	// UObject interface.
	void StaticConstructor();
	void PostEditChange();

	// URenderDevice interface.
	UBOOL Init( UViewport* InViewport, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen );
	UBOOL SetRes( INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen );
	void Exit();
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
	void PrecacheTexture( FTextureInfo& Info, DWORD PolyFlags );

	// UMeTaLRenderDevice interface.
	void Flush( UBOOL AllowPrecache );
	DWORD* ConvertLightMaps( FTextureInfo& Info, bool bClamp );
	void FreeTailEntry();
	void ClearTextureCache();
	void SelectTexture( INT nTextureUnit, FTextureInfo& Info, DWORD PolyFlags );
	void DeselectTexture( INT nTextureUnit );
	void DrawComplexSurfaceGX3( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet );
	void DrawComplexSurfaceMS1( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet );
	void DrawComplexSurfaceGX4( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet );
	void DrawGouraudPolygonGX3( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span );
	void DrawGouraudPolygonMS1( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span );
	void DrawTileGX3( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags );
	void DrawTileMS1( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags );
};
IMPLEMENT_CLASS(UMeTaLRenderDevice);

// Packs three colour components scaled by Scale, with full alpha. The
// result is left in eax, so there is no return statement.
#pragma warning( disable : 4035 )
inline DWORD MetalColor( FLOAT R, FLOAT G, FLOAT B, FLOAT Scale )
{
	INT IR, IG, IB;
	__asm
	{
		fld		[R]
		fmul	[Scale]
		fld		[G]
		fmul	[Scale]
		fld		[B]
		fmul	[Scale]
		fxch	st(2)
		fistp	[IR]
		fistp	[IG]
		fistp	[IB]
		mov		eax, [IR]
		mov		ebx, [IG]
		shl		eax, 16
		mov		edx, [IB]
		shl		ebx, 8
		or		edx, 0xff000000
		or		eax, edx
		or		eax, ebx
	}
}
// The same, with the scale first (the Mobile Savage path uses this one).
inline DWORD MetalScaledColor( FLOAT Scale, FLOAT R, FLOAT G, FLOAT B )
{
	INT IR, IG, IB;
	__asm
	{
		fld		[R]
		fmul	[Scale]
		fld		[G]
		fmul	[Scale]
		fld		[B]
		fmul	[Scale]
		fxch	st(2)
		fistp	[IR]
		fistp	[IG]
		fistp	[IB]
		mov		eax, [IR]
		mov		ebx, [IG]
		shl		eax, 16
		mov		edx, [IB]
		shl		ebx, 8
		or		edx, 0xff000000
		or		eax, edx
		or		eax, ebx
	}
}
#pragma warning( default : 4035 )

/*-----------------------------------------------------------------------------
	UMeTaLRenderDevice implementation.
-----------------------------------------------------------------------------*/

//
// Sets the display mode.
//
// FUNCTION: METALDRV 0x10601E70
UBOOL UMeTaLRenderDevice::SetRes( INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(UMeTaLRenderDevice::SetRes);
	INT Mode = PickRes( NewX, NewY, NewColorBytes );

	// Reopen MeTaL if it is open.
	if( DeviceOpen )
	{
		Flush( 1 );
		GCache.Flush();
		DeselectTexture( 0 );
		if( IsMS1 || IsGX4 )
		{
			DeselectTexture( 1 );
			metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, 0 );
		}
		ClearTextureCache();
		metal->mtlRestoreDisplayMode();
		DeviceOpen = 0;
		metal->mtlClose();
		if( mtlOpen( 0, &metal ) )
		{
			debugf( NAME_Init, TEXT("Metal Initialization failed") );
			return 0;
		}
	}

	// Find a mode that works.
	while( Mode>=0 )
	{
		if( metal->mtlSetDisplayMode( Viewport->GetWindow(), MetalResolutions[Mode].Mode )==1 )
		{
			ResX    = MetalResolutions[Mode].X;
			ResY    = MetalResolutions[Mode].Y;
			ResBits = MetalResolutions[Mode].Bytes * 8;
			ResMode = MetalResolutions[Mode].Mode;

			// The depth and colour buffers.
			if( IsGX4 && Enable32BitZ && !(MetalResolutions[Mode].X>1024 && ResBits==32) )
				ZBufferFlags = 0x20;
			else
				ZBufferFlags = 0x10;
			if( (IsMS1 || IsGX4) && !DisableTripleBuffering && VideoMemory>(DWORD)((MetalResolutions[Mode].Bytes*3+2)*MetalResolutions[Mode].Y*MetalResolutions[Mode].X) )
				BufferFlags = ZBufferFlags | 7;
			else
				BufferFlags = ZBufferFlags | 3;
			break;
		}
		if( NewColorBytes==2 )
			Mode -= 2;
		else
			Mode--;
	}
	if( Mode<0 )
		return 0;
	metal->mtlSetBuffers( BufferFlags );
	metal->mtlSetVSync( 1 );
	DeviceOpen = 1;
	metal->mtlClear( ZBufferFlags | 2 );
	metal->mtlSwapBuffers();
	metal->mtlClear( ZBufferFlags | 2 );

	// Default states.
	metal->mtlSetState( MTL_STATE_FILTER, 1 );
	metal->mtlSetState( MTL_STATE_MIPMAP, 1 );
	metal->mtlSetState( MTL_STATE_DITHER, 0 );
	metal->mtlSetState( MTL_STATE_CULL, 1 );
	metal->mtlSetState( MTL_STATE_ZENABLE, 1 );
	metal->mtlSetState( MTL_STATE_ZFUNC, 3 );
	metal->mtlSetState( MTL_STATE_ALPHAREF, 0x7f );
	metal->mtlSetState( MTL_STATE_ALPHAFUNC, 4 );
	metal->mtlSetState( MTL_STATE_FOGCOLOR, 0x808080 );
	metal->mtlSetState( MTL_STATE_SPECULAR, 0 );
	metal->mtlSetState( MTL_STATE_FOG_ENABLE, 0 );
	if( IsMS1 || IsGX4 )
	{
		metal->mtlSetState( MTL_STATE_PERSPECTIVE, 1 );
		metal->mtlSetState( MTL_STATE_VERTEX_FORMAT, 0x3db );
	}

	// Gamma.
	MTLGAMMA Gamma;
	Gamma.Flags = 0;
	Gamma.Ramp  = NULL;
	Brightness  = Viewport->GetOuterUClient()->Brightness;
	Gamma.Red   = Gamma.Green = Gamma.Blue = Brightness + Brightness + 0.2f;
	metal->mtlSetGamma( &Gamma );
	if( EnableFastFlashblend )
	{
		Gamma.Flags = 0;
		Gamma.Ramp  = GammaRamp;
		metal->mtlSetGamma( &Gamma );
	}

	// Resize the viewport.
	PrecacheOnFlip = 1;
	Viewport->ResizeViewport( BLIT_Fullscreen, ResX, ResY, ResBits/8 );

	// Fog is off.
	FogColor        = FColor(0,0,0,0);
	FogDistance     = 0.f;
	FogEnabled      = 0;
	FogColorIsBlack = 0;
	return ResX==NewX && ResY==NewY && ResBits==NewColorBytes*8;
	unguard;
}

//
// Initializes MeTaL.
//
// FUNCTION: METALDRV 0x106023B0
UBOOL UMeTaLRenderDevice::Init( UViewport* InViewport, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(UMeTaLRenderDevice::Init);

	// Driver flags.
	Viewport				= InViewport;
	SpanBased				= 0;
	FullscreenOnly			= 1;
	SupportsFogMaps			= 1;
	SupportsDistanceFog		= 1;
	SupportsTC				= 1;
	SupportsLazyTextures	= 1;
	PrefersDeferredLoad		= 1;
	DeviceOpen				= 1;
	ResX					= 640;
	ResY					= 480;
	ResBits					= 16;
	ResMode					= 3;
	for( INT i=0; i<MAX_TEXTURE_UNITS; i++ )
	{
		current_id[i]    = 0;
		current_entry[i] = NULL;
	}

	// Open MeTaL.
	debugf( NAME_Init, TEXT("Initializing Metal...") );
	if( !metal && mtlOpen( 0, &metal ) )
	{
		debugf( NAME_Init, TEXT("Metal Initialization failed") );
		return 0;
	}

	// Check the chip.
	DWORD Chip;
	metal->mtlGetInfo( MTL_INFO_CHIP, &Chip );
	metal->mtlGetInfo( MTL_INFO_VIDEO_MEMORY, &VideoMemory );
	if( Chip==MTL_CHIP_GX4 )
	{
		IsGX4			= 1;
		IsMS1			= 0;
		m_nTextureUnits	= 3;
		texture_pool0	= 0xc0000000;
		texture_pool1	= 0;
		BufferFlags		= 0x27;
	}
	else
	{
		IsGX4 = 0;
		if( Chip==MTL_CHIP_MS1 )
		{
			IsMS1			= 1;
			m_nTextureUnits	= 2;
			texture_pool0	= 0;
			texture_pool1	= 0xc0000000;
			BufferFlags		= 0x17;
			UseDistanceFog	= 0;
		}
		else
		{
			IsMS1			= 0;
			m_nTextureUnits	= 1;
			texture_pool0	= 0xc0000000;
			texture_pool1	= 0;
			BufferFlags		= 0x13;
		}
	}

	// The scratch buffer.
	scratch_size = SCRATCH_SIZE;
	scratch = (DWORD*)malloc( SCRATCH_SIZE );

	// Set the mode.
	DeviceOpen = 0;
	UBOOL Result = SetRes( NewX, NewY, NewColorBytes, 1 );
	fallback_palette = 0;
#line 787
	check(metal->mtlCreatePalette(MTL_PAL_RGB565, 256, &fallback_palette));
	Viewport->SetDrag( 1 );
	Viewport->SetMouseCapture( 1, 1, 0 );

	// Empty the texture cache.
	next_free  = 0;
	ClearCount = 10;
	for( i=0; i<MAX_TEXTURE_CACHE; i++ )
		memset( &texinfo_cache[i], 0, sizeof(texinfo_data_tag) );
	return Result;
	unguard;
}

//
// Register configurable properties.
//
// FUNCTION: METALDRV 0x10602690
void UMeTaLRenderDevice::StaticConstructor()
{
	guard(UMeTaLRenderDevice::InternalClassInitializer);
	new(GetClass(),TEXT("DisableTripleBuffering"),RF_Public)UBoolProperty( CPP_PROPERTY(DisableTripleBuffering), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("Enable32BitZ"),          RF_Public)UBoolProperty( CPP_PROPERTY(Enable32BitZ          ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("EnableFastFlashblend"),  RF_Public)UBoolProperty( CPP_PROPERTY(EnableFastFlashblend  ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("UseDistanceFog"),        RF_Public)UBoolProperty( CPP_PROPERTY(UseDistanceFog        ), TEXT("Options"), CPF_Config );
	unguard;
}

// FUNCTION: METALDRV 0x10602850
void UMeTaLRenderDevice::PostEditChange()
{
	guard(UMeTaLRenderDevice::PostEditChange);
	unguard;
}

//
// Shuts MeTaL down.
//
// FUNCTION: METALDRV 0x10602860
void UMeTaLRenderDevice::Exit()
{
	guard(UMeTaLRenderDevice::Exit);
	debugf( NAME_Exit, TEXT("Shutting down Metal...") );
	if( scratch )
	{
		free( scratch );
		scratch = NULL;
		scratch_size = 0;
	}
	if( metal )
	{
		if( InScene )
			metal->mtlEndScene();
		InScene = 0;
		DeselectTexture( 0 );
		if( IsMS1 || IsGX4 )
			DeselectTexture( 1 );
		metal->mtlClose();
		metal = NULL;
	}
	debugf( NAME_Exit, TEXT("Metal shut down") );
	unguard;
}

//
// Loads a texture before it is needed.
//
// FUNCTION: METALDRV 0x10602980
void UMeTaLRenderDevice::PrecacheTexture( FTextureInfo& Info, DWORD PolyFlags )
{
	guard(UD3DRenderDevice::PrecacheTexture);
	SelectTexture( 0, Info, ((PolyFlags & PF_Masked) ? 1 : 0) | (((PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive)) || Info.bRealtime) ? 4 : 0) );
	unguard;
}

//
// Flushes the texture cache and updates the gamma.
//
// FUNCTION: METALDRV 0x10602A20
void UMeTaLRenderDevice::Flush( UBOOL AllowPrecache )
{
	guard(UMeTaLRenderDevice::Flush);
	DeselectTexture( 0 );
	if( IsMS1 || IsGX4 )
	{
		DeselectTexture( 1 );
		metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, 0 );
	}
	ClearTextureCache();
	if( Viewport->GetOuterUClient()->Brightness!=Brightness )
	{
		MTLGAMMA Gamma;
		Gamma.Flags = 0;
		Gamma.Ramp  = NULL;
		Brightness  = Viewport->GetOuterUClient()->Brightness;
		Gamma.Red   = Gamma.Green = Gamma.Blue = Brightness + Brightness + 0.2;
		metal->mtlSetGamma( &Gamma );
		if( EnableFastFlashblend )
		{
			Gamma.Flags = 0;
			Gamma.Ramp  = GammaRamp;
			metal->mtlSetGamma( &Gamma );
		}
	}
	unguard;
}

//
// Converts a light map to 32 bits in the scratch buffer, all its mipmaps,
// repeating the last texel past the clamp.
//
// FUNCTION: METALDRV 0x10602B40
DWORD* UMeTaLRenderDevice::ConvertLightMaps( FTextureInfo& Info, bool bClamp )
{
	if( (DWORD)(Info.USize*Info.VSize*22/16*4) > scratch_size )
		debugf( NAME_Log, TEXT("Exceeded size of scratchpad") );
	DWORD* Dest = scratch;
	DWORD USize = Info.USize, VSize = Info.VSize;
	if( bClamp && (Info.UClamp || Info.VClamp) )
	{
		DWORD VClamp;
		if( Info.VClamp && (DWORD)Info.VClamp<VSize )
			VClamp = Info.VClamp;
		else
			VClamp = VSize;
		DWORD UClamp;
		if( Info.UClamp && (DWORD)Info.UClamp<USize )
			UClamp = Info.UClamp;
		else
			UClamp = USize;
		for( INT m=0; m<Info.NumMips; m++ )
		{
			DWORD* Src = (DWORD*)Info.Mips[m]->DataPtr;
			DWORD v;
			for( v=0; v<VClamp; v++ )
			{
				DWORD u;
				for( u=0; u<UClamp; u++ )
					*Dest++ = ((*Src++ & 0xffff7f7f) | 0xff800000) << 1;
				for( ; u<USize; u++, Src++, Dest++ )
					*Dest = Dest[-1];
			}
			for( ; v<VSize; v++ )
				for( DWORD u=0; u<USize; u++, Src++, Dest++ )
					*Dest = Dest[-(INT)USize];
			USize  = (USize +1) >> 1;
			VSize  = (VSize +1) >> 1;
			UClamp = (UClamp+1) >> 1;
			VClamp = (VClamp+1) >> 1;
		}
	}
	else
	{
		for( INT m=0; m<Info.NumMips; m++ )
		{
			DWORD* Src = (DWORD*)Info.Mips[m]->DataPtr;
			for( DWORD i=VSize*USize; i; i-- )
				*Dest++ = ((*Src++ & 0xffff7f7f) | 0xff800000) << 1;
			USize = (USize+1) >> 1;
			VSize = (VSize+1) >> 1;
		}
	}
	return scratch;
}

//
// Frees the least recently used texture.
//
// FUNCTION: METALDRV 0x10602DF0
void UMeTaLRenderDevice::FreeTailEntry()
{
	metal->mtlDestroyTexture( lru_tail->vram_handle );
	lru_tail->palette_id = 0;
	if( lru_tail->palette )
	{
		lru_tail->palette->refcount--;
		if( lru_tail->palette->refcount<=0 )
		{
			if( !lru_tail->palette->isfallback )
			{
				metal->mtlDestroyPalette( lru_tail->palette->handle );
				lru_tail->palette->handle = 0;
			}
			lru_tail->palette->used = 0;
		}
	}
	lru_tail->used = 0;
	if( lru_tail->prev )
		lru_tail->prev->next = NULL;
	else
		lru_head = NULL;

	// Take it out of its hash chain.
	DWORD Hash = TEXTURE_HASH(lru_tail->id);
	texinfo_data_tag* Entry = hash_table[Hash];
	if( Entry==lru_tail )
		hash_table[Hash] = lru_tail->hash_next;
	else for( ; Entry; Entry=Entry->hash_next )
	{
		if( Entry->hash_next && Entry->hash_next==lru_tail )
		{
			Entry->hash_next = Entry->hash_next->hash_next;
			break;
		}
	}
	lru_tail = lru_tail->prev;
}

//
// Frees every texture but those in use, and every palette.
//
// FUNCTION: METALDRV 0x10602F50
void UMeTaLRenderDevice::ClearTextureCache()
{
	for( INT i=0; i<MAX_TEXTURE_CACHE; i++ )
	{
		if( texinfo_cache[i].used && texinfo_cache[i].id!=current_id[0] && texinfo_cache[i].id!=current_id[1] )
		{
			metal->mtlDestroyTexture( texinfo_cache[i].vram_handle );
			texinfo_cache[i].vram_handle = 0;
			texinfo_cache[i].used        = 0;
			texinfo_cache[i].id          = 0;
			texinfo_cache[i].palette     = NULL;
			texinfo_cache[i].palette_id  = 0;
		}
	}
	lru_head = NULL;
	lru_tail = NULL;
	for( i=0; i<TEXTURE_HASH_SIZE; i++ )
		hash_table[i] = NULL;
	for( i=0; i<MAX_PALETTE_CACHE; i++ )
	{
		if( palette_table[i].used && !palette_table[i].isfallback )
			metal->mtlDestroyPalette( palette_table[i].handle );
		palette_table[i].used       = 0;
		palette_table[i].refcount   = 0;
		palette_table[i].isfallback = 0;
	}
}

//
// Makes a texture current on a texture unit, uploading it if it is not
// in the cache.
//
// FUNCTION: METALDRV 0x10603020
void UMeTaLRenderDevice::SelectTexture( INT nTextureUnit, FTextureInfo& Info, DWORD PolyFlags )
{
	guard(UMeTaLRenderDevice::SelectTexture);
#line 1139
	check(nTextureUnit < m_nTextureUnits);
	metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, nTextureUnit );
	DWORD flags = 0;
	INT paltype = MTL_PAL_ARGB1555;
	UBOOL bUpdate = 0;
	UBOOL bMipLevels = 0;

	// A changed realtime texture is uploaded again into its handle.
	if( Info.bRealtimeChanged )
	{
		Info.bRealtimeChanged = 0;
		bUpdate = 1;
		if( Info.Texture )
			Info.Texture->bRealtimeChanged = 0;
	}

	// Already current?
	QWORD CacheID = Info.CacheID + ((QWORD)PolyFlags << 60);
	if( CacheID==current_id[nTextureUnit] && !bUpdate )
		return;

	// Look it up.
	DWORD Hash = TEXTURE_HASH(CacheID);
	texinfo_data_tag* cacheentry;
	for( cacheentry=hash_table[Hash]; cacheentry; cacheentry=cacheentry->hash_next )
		if( cacheentry->id==CacheID )
			break;
	if( cacheentry )
	{
		UnlinkEntry( cacheentry );
		AddEntryToHead( cacheentry );
		current_entry[nTextureUnit] = cacheentry;
	}
	else
	{
		bUpdate = 0;
		current_entry[nTextureUnit] = NULL;
	}
	if( !cacheentry || bUpdate )
	{
		Info.Load();
		INT i;

		// The mipmap levels to upload.
		INT levels = 1;
		DWORD* data = (DWORD*)Info.Mips[0]->DataPtr;
		for( INT Size=Info.USize>Info.VSize ? Info.USize : Info.VSize; Size>1; Size>>=1 )
			levels++;
		bool bClamp = 0;
		if( Info.NumMips<levels )
		{
			if( IsGX4 )
			{
				if( !(Info.bRealtime || Info.bParametric) )
				{
					bClamp = 1;
					flags = (PolyFlags & 0x10) ? 0x20000000 : 0x80000000;
				}
				levels = Info.NumMips;
			}
			else levels = 1;
		}
		else if( data!=scratch && levels>1 )
			bMipLevels = 1;

		// The format.
		INT format, pitch;
		if( Info.Format==TEXF_DXT1 )
		{
			format = MTL_TEX_DXT1;
			flags  = 0x10;
			pitch  = Info.USize/2;
		}
		else if( Info.Format==TEXF_RGBA7 || (PolyFlags & 0x18) )
		{
#line 1227
			check(Info.Format == TEXF_RGBA7);
			if( !IsGX4 && Info.VSize==8 && Info.USize>32 )
				format = MTL_TEX_ARGB8888;
			else
				format = MTL_TEX_ARGB4444;
			flags |= 0x40;
			pitch  = Info.USize*4;
			data   = ConvertLightMaps( Info, bClamp );
		}
		else
		{
			format  = MTL_TEX_P8;
			flags   = 0x20;
			pitch   = Info.USize;
			paltype = (PolyFlags & 1) && 1;
		}

		if( bUpdate )
		{
			// Upload into the old handle.
#line 1251
			check(cacheentry->vram_handle);
			if( bMipLevels )
			{
				INT USize = Info.USize, VSize = Info.VSize;
				FLOAT BytesPerTexel = (FLOAT)pitch / (FLOAT)Info.USize;
				for( i=0; i<levels; i++ )
				{
					metal->mtlUpdateTexture( cacheentry->vram_handle, flags, 0, 0, USize, (INT)(USize*BytesPerTexel), VSize, i, 1, Info.Mips[i]->DataPtr );
					USize = (USize+1) >> 1;
					VSize = (VSize+1) >> 1;
				}
			}
			else
				metal->mtlUpdateTexture( cacheentry->vram_handle, flags, 0, 0, Info.USize, pitch, Info.VSize, 0, levels, data );
		}
		else
		{
			// Find a free entry, or free the oldest.
			for( i=0; i<MAX_TEXTURE_CACHE; i++ )
			{
				if( !texinfo_cache[next_free].used )
					break;
				next_free = (next_free+1) % MAX_TEXTURE_CACHE;
			}
			if( i<MAX_TEXTURE_CACHE )
				cacheentry = &texinfo_cache[next_free];
			else
			{
				cacheentry = lru_tail;
				FreeTailEntry();
			}
#line 1302
			check(cacheentry);
			cacheentry->palette = NULL;

			// Allocate it, freeing old textures until it fits.
			INT Tries = 0;
			INT Result = 0;
			while( !Result )
			{
				cacheentry->vram_handle = 0;
				DWORD Pool0 = texture_pool0, Pool1 = texture_pool1;
				if( IsGX4 && flags==0x20 )
				{
					Pool0 = 0;
					Pool1 = 0;
				}
				if( bMipLevels )
				{
					Result = metal->mtlCreateTexture( Pool0 | format, Info.USize, pitch, Info.VSize, levels, flags, 0, &cacheentry->vram_handle );
					if( Result )
						continue;
					Result = metal->mtlCreateTexture( Pool1 | format, Info.USize, pitch, Info.VSize, levels, flags, 0, &cacheentry->vram_handle );
				}
				else
				{
					Result = metal->mtlCreateTexture( Pool0 | format, Info.USize, pitch, Info.VSize, levels, flags, 0, &cacheentry->vram_handle );
					if( Result )
						continue;
					Result = metal->mtlCreateTexture( Pool1 | format, Info.USize, pitch, Info.VSize, levels, flags, 0, &cacheentry->vram_handle );
				}
				if( Result )
					break;
				DeselectTexture( nTextureUnit );
				if( !lru_tail )
				{
					Result = 0;
					break;
				}
				if( ++Tries==40 )
					ClearTextureCache();
				else
					FreeTailEntry();
			}
			if( Result )
			{
				// Upload it.
				if( bMipLevels )
				{
					INT USize = Info.USize, VSize = Info.VSize;
					FLOAT BytesPerTexel = (FLOAT)pitch / (FLOAT)Info.USize;
					for( i=0; i<levels; i++ )
					{
						metal->mtlUpdateTexture( cacheentry->vram_handle, flags, 0, 0, USize, (INT)(USize*BytesPerTexel), VSize, i, 1, Info.Mips[i]->DataPtr );
						USize = (USize+1) >> 1;
						VSize = (VSize+1) >> 1;
					}
				}
				else
				{
					try
					{
						metal->mtlUpdateTexture( cacheentry->vram_handle, flags, 0, 0, Info.USize, pitch, Info.VSize, 0, levels, data );
					}
					catch( ... )
					{
						debugf( TEXT("FAULT in mtlUpdateTexture (Metal driver non-mipped texture upload)") );
					}
				}
				cacheentry->used   = 1;
				cacheentry->id     = CacheID;
				cacheentry->format = format;
				cacheentry->levels = levels;
				next_free = (next_free+1) % MAX_TEXTURE_CACHE;
				AddEntryToHead( cacheentry );
				if( !lru_tail )
					lru_tail = cacheentry;
				cacheentry->hash_next = hash_table[Hash];
				hash_table[Hash] = cacheentry;
			}
			else
			{
				debugf( NAME_Log, TEXT("Failed to allocate texture at all") );
				cacheentry = NULL;
			}
		}
		current_entry[nTextureUnit] = cacheentry;
		Info.Unload();
	}

	if( cacheentry )
	{
		// The palette.
		if( !bUpdate && cacheentry->format==MTL_TEX_P8 )
		{
			QWORD PaletteID = Info.PaletteCacheID + ((QWORD)(PolyFlags & 1) << 60);
			if( cacheentry->palette_id!=PaletteID )
			{
				INT free_palette = -1;
				for( INT i=0; i<MAX_PALETTE_CACHE; i++ )
				{
					if( !palette_table[i].used )
						free_palette = i;
					else if( palette_table[i].id==PaletteID )
						break;
				}
				if( i==MAX_PALETTE_CACHE )
				{
					if( free_palette>=0 )
					{
						BYTE Palette[256*4];
						for( INT j=0; j<256; j++ )
						{
							Palette[j*4+2] = Info.Palette[j].R;
							Palette[j*4+1] = Info.Palette[j].G;
							Palette[j*4+0] = Info.Palette[j].B;
							Palette[j*4+3] = Info.Palette[j].A;
						}
						Palette[3] = 0;
						while( metal->mtlCreatePalette( paltype, 256, &palette_table[free_palette].handle )!=1 )
						{
							if( !lru_tail || lru_tail==cacheentry )
							{
								palette_table[free_palette].handle     = fallback_palette;
								palette_table[free_palette].isfallback = 1;
								goto Fallback;
							}
							FreeTailEntry();
						}
						palette_table[free_palette].isfallback = 0;
#line 1490
						check(palette_table[free_palette].handle);
						metal->mtlUpdatePalette( palette_table[free_palette].handle, 0, 256, Palette );
					Fallback:
						palette_table[free_palette].used     = 1;
						palette_table[free_palette].id       = PaletteID;
						palette_table[free_palette].refcount = 1;
						cacheentry->palette = &palette_table[free_palette];
					}
					else
						debugf( NAME_Log, TEXT("Metal Driver: PALETTE TABLE EXHAUSTED; increase MAX_PALETTE_CACHE") );
				}
				else
				{
					cacheentry->palette = &palette_table[i];
					palette_table[i].refcount++;
				}
				cacheentry->palette_id = PaletteID;
			}
		}
		if( cacheentry->palette )
			metal->mtlSetState( MTL_STATE_PALETTE, cacheentry->palette->handle );

		// The texture.
#line 1533
		check(cacheentry->vram_handle);
		metal->mtlSetState( MTL_STATE_TEXTURE, cacheentry->vram_handle );
		UScale[nTextureUnit] = 1.f / (Info.USize * Info.UScale);
		VScale[nTextureUnit] = 1.f / (Info.VSize * Info.VScale);
		metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 1 );
		if( cacheentry->levels==1 )
		{
			metal->mtlSetState( MTL_STATE_MIPMAP, 1 );
			metal->mtlSetState( MTL_STATE_FILTER, 1 );
		}
		else
		{
			metal->mtlSetState( MTL_STATE_MIPMAP, 0 );
			metal->mtlSetState( MTL_STATE_FILTER, 3 );
		}
	}
	else metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 0 );
	current_id[nTextureUnit] = CacheID;
	unguard;
}

//
// Takes the texture off a texture unit.
//
// FUNCTION: METALDRV 0x10603B40
void UMeTaLRenderDevice::DeselectTexture( INT nTextureUnit )
{
	guard(UMeTaLRenderDevice::DeselectTexture);
#line 1571
	check(nTextureUnit < m_nTextureUnits);
	metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, nTextureUnit );
	metal->mtlSetState( MTL_STATE_TEXTURE, 0 );
	metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 0 );
	current_id[nTextureUnit]    = 0;
	current_entry[nTextureUnit] = NULL;
	unguard;
}

//
// Starts a frame.
//
// FUNCTION: METALDRV 0x10603C30
void UMeTaLRenderDevice::Lock( FPlane InFlashScale, FPlane InFlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData, INT* HitSize )
{
	guard(UMeTaLRenderDevice::Lock);
	LockFlags  = RenderLockFlags;
	FlashScale = InFlashScale;
	FlashFog   = InFlashFog;

	// Clear the colour buffer too for the first frames.
	if( ClearCount>0 )
	{
		metal->mtlClear( ZBufferFlags | 2 );
		ClearCount--;
	}
	else metal->mtlClear( ZBufferFlags );
	metal->mtlBeginScene();
	InScene = 1;
	if( EnableFastFlashblend )
		FlashActive = 0;
	unguard;
}

//
// Clears the depth buffer.
//
// FUNCTION: METALDRV 0x10603D50
void UMeTaLRenderDevice::ClearZ( FSceneNode* Frame )
{
	guard(UMeTaLRenderDevice::ClearZ);
	if( InScene )
		metal->mtlEndScene();
	metal->mtlClear( ZBufferFlags );
	if( InScene )
		metal->mtlBeginScene();
	unguard;
}

//
// Draws the screen flash: as a translucent quad, or through the gamma
// ramp if EnableFastFlashblend.
//
// FUNCTION: METALDRV 0x10603E10
void UMeTaLRenderDevice::EndFlash()
{
	guard(UMeTaLRenderDevice::EndFlash);
	if( EnableFastFlashblend )
	{
		if( FlashScale==FPlane(.5f,.5f,.5f,0) && FlashFog==FPlane(0,0,0,0) )
		{
			if( FlashRampSet && FlashColor )
			{
				MTLRAMP Ramp;
				Ramp.Ramp  = GammaRamp;
				Ramp.Flags = 0;
				metal->mtlSetGamma( &Ramp );
				FlashColor   = 0;
				FlashRampSet = 0;
			}
		}
		else
		{
			FLOAT Scale = Min(FlashScale.X+FlashScale.X,1.f);
			FColor C;
			C = FColor( FPlane(FlashFog.X,FlashFog.Y,FlashFog.Z,Scale) );
			DWORD Color = MTL_RGBA(C.R,C.G,C.B,C.A);
			if( FlashColor!=Color )
			{
				BYTE* Src  = GammaRamp;
				BYTE* Dest = FlashRamp;
				MTLRAMP Ramp;
				FLOAT Alpha = (Color>>24) * (1.f/255.f);
				Ramp.Ramp  = Dest;
				Ramp.Flags = 0;
				for( INT i=0; i<256; i++ )
				{
					Dest[i*4+2] = Min<DWORD>( appRound(Src[i*4+2]*Alpha) + C.R, 255 );
					Dest[i*4+1] = Min<DWORD>( appRound(Src[i*4+1]*Alpha) + C.G, 255 );
					Dest[i*4+0] = Min<DWORD>( appRound(Src[i*4+0]*Alpha) + C.B, 255 );
					Dest[i*4+3] = 255;
				}
				metal->mtlSetGamma( &Ramp );
				FlashColor   = Color;
				FlashRampSet = 1;
			}
		}
		FlashActive = 1;
	}
	else
	{
		if( FlashScale!=FPlane(.5f,.5f,.5f,0) || FlashFog!=FPlane(0,0,0,0) )
		{
			FLOAT Scale = Min(FlashScale.X+FlashScale.X,1.f);
			FColor C;
			C = FColor( FPlane(FlashFog.X,FlashFog.Y,FlashFog.Z,Scale) );
			DWORD Color = MTL_RGBA(C.R,C.G,C.B,C.A);
			metal->mtlSetState( MTL_STATE_ZENABLE, 0 );
			metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
			metal->mtlSetState( MTL_STATE_DSTBLEND, 4 );
			metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 0 );
			if( !IsMS1 && !IsGX4 )
			{
				MTLVERTEX_TL Verts[4];
				Verts[0].x = 0.5f;            Verts[0].y = 0.5f;            Verts[0].rhw = 0.5f; Verts[0].color = Color;
				Verts[1].x = 0.5f;            Verts[1].y = Viewport->SizeY; Verts[1].rhw = 0.5f; Verts[1].color = Color;
				Verts[2].x = Viewport->SizeX; Verts[2].y = Viewport->SizeY; Verts[2].rhw = 0.5f; Verts[2].color = Color;
				Verts[3].x = Viewport->SizeX; Verts[3].y = 0.5f;            Verts[3].rhw = 0.5f; Verts[3].color = Color;
				metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
			}
			else
			{
				MTLVERTEX_2 Verts[4];
				Verts[0].x = 0.5f;            Verts[0].y = 0.5f;            Verts[0].rhw = 0.5f; Verts[0].color = Color;
				Verts[1].x = 0.5f;            Verts[1].y = Viewport->SizeY; Verts[1].rhw = 0.5f; Verts[1].color = Color;
				Verts[2].x = Viewport->SizeX; Verts[2].y = Viewport->SizeY; Verts[2].rhw = 0.5f; Verts[2].color = Color;
				Verts[3].x = Viewport->SizeX; Verts[3].y = 0.5f;            Verts[3].rhw = 0.5f; Verts[3].color = Color;
				metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
			}
			metal->mtlSetState( MTL_STATE_ZENABLE, 1 );
			metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
			metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
			if( current_entry[0] )
				metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 1 );
		}
	}
	unguard;
}

//
// Ends a frame.
//
// FUNCTION: METALDRV 0x10604560
void UMeTaLRenderDevice::Unlock( UBOOL Blit )
{
	guard(UMeTaLRenderDevice::Unlock);
	metal->mtlEndScene();
	InScene = 0;
	if( Blit )
	{
		guard(mtlSwapBuffers);
		metal->mtlSwapBuffers();
		unguard;
	}
	unguard;
}

//
// Sets the blending states for poly flags.
//
// FUNCTION: METALDRV 0x10604630
void UMeTaLRenderDevice::SetBlending( DWORD PolyFlags )
{
	if( PolyFlags & PF_Translucent )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 1 );
		if( !(PolyFlags & PF_Occlude) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
	}
	else if( PolyFlags & PF_Modulated )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 2 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 2 );
		if( !(PolyFlags & PF_Occlude) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
	}
	else if( PolyFlags & PF_Blended )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 4 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 5 );
		metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 0 );
		metal->mtlSetState( MTL_STATE_ALPHATEST_ENABLE, 0 );
		if( !(PolyFlags & PF_Occlude) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
	}
	else if( PolyFlags & PF_Subtractive )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 0 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 2 );
		metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 1 );
		if( !(PolyFlags & PF_Occlude) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
	}
	else if( PolyFlags & PF_Masked )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 4 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 5 );
		metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 1 );
		metal->mtlSetState( MTL_STATE_ALPHABLEND, 1 );
	}
	else
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
	}
	if( PolyFlags & PF_Invisible )
		metal->mtlSetState( MTL_STATE_COLORMASK, 0 );
	if( PolyFlags & PF_NoSmooth )
		metal->mtlSetState( MTL_STATE_FILTER, 0 );
	if( FogDistance>0.f )
	{
		if( PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive|PF_Highlighted) )
		{
			if( PolyFlags & PF_Modulated )
				SetFogActive( 0, 0 );
			else
				SetFogActive( 1, 1 );
		}
		else SetFogActive( 1, 0 );
	}
}

//
// Undoes SetBlending.
//
// FUNCTION: METALDRV 0x106048B0
void UMeTaLRenderDevice::ResetBlending( DWORD PolyFlags )
{
	metal->mtlSetState( MTL_STATE_ALPHATEST_ENABLE, 1 );
	if( PolyFlags & PF_Invisible )
		metal->mtlSetState( MTL_STATE_COLORMASK, 1 );
	if( PolyFlags & PF_Masked )
	{
		metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 0 );
		metal->mtlSetState( MTL_STATE_ALPHABLEND, 0 );
	}
	if( PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive) )
	{
		if( !(PolyFlags & PF_Occlude) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 1 );
		if( PolyFlags & (PF_Translucent|PF_Blended|PF_Subtractive) )
			metal->mtlSetState( MTL_STATE_BLEND_ENABLE, 0 );
	}
	if( PolyFlags & PF_NoSmooth )
		metal->mtlSetState( MTL_STATE_FILTER, 1 );
}

//
// Draws a surface with the chip's function.
//
// FUNCTION: METALDRV 0x10604980
void UMeTaLRenderDevice::DrawComplexSurface( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )
{
	guard(UMeTaLRenderDevice::DrawComplexSurface);
	FMemMark Mark(GMem);
	if( Surface.Texture )
	{
		if( IsGX4 )
			DrawComplexSurfaceGX4( Frame, Surface, Facet );
		else if( IsMS1 )
			DrawComplexSurfaceMS1( Frame, Surface, Facet );
		else
			DrawComplexSurfaceGX3( Frame, Surface, Facet );
		Mark.Pop();
	}
	unguard;
}

//
// Draws a surface on the Savage3D: one pass per texture.
//
// FUNCTION: METALDRV 0x10604A50
void UMeTaLRenderDevice::DrawComplexSurfaceGX3( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )
{
	INT current_vertex = 0;
	FLOAT XB = Frame->XB, YB = Frame->YB - 1;
	DWORD PolyFlags = Surface.PolyFlags;
	DWORD Flags = ((PolyFlags>>1) & 1) | (((PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive)) || Surface.Texture->bRealtime) ? 4 : 0);

	// Transform the vertices.
	for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
	{
		Poly->User = (void*)current_vertex;
		current_vertex += Poly->NumPts;
		for( INT i=Poly->NumPts-1; i>=0; i-- )
		{
			FVector* Pt    = (FVector*)Poly->Pts[i];
			MTLUV*   UV    = &SurfaceUV[i+(INT)Poly->User];
			FVector* YAxis = &Facet.MapCoords.YAxis;
			FVector* XAxis = &Facet.MapCoords.XAxis;
			__asm
			{
				// Both texture coordinates: (Pt-Origin) dotted with each axis.
				mov		esi, [Facet]
				mov		eax, [Pt]
				mov		ebx, [XAxis]
				mov		ecx, [YAxis]
				fld		dword ptr [eax+0]
				fsub	dword ptr [esi+0]
				fld		dword ptr [eax+4]
				fsub	dword ptr [esi+4]
				fld		dword ptr [eax+8]
				fsub	dword ptr [esi+8]
				fld		dword ptr [ebx+0]
				fmul	st, st(3)
				fld		dword ptr [ecx+0]
				fmulp	st(4), st
				fld		dword ptr [ebx+4]
				fmul	st, st(3)
				fld		dword ptr [ecx+4]
				fmulp	st(4), st
				fld		dword ptr [ebx+8]
				fmul	st, st(3)
				fld		dword ptr [ecx+8]
				fmulp	st(4), st
				fxch	st(2)
				faddp	st(1), st
				fxch	st(3)
				faddp	st(4), st
				faddp	st(2), st
				mov		edi, [UV]
				faddp	st(2), st
				fstp	dword ptr [edi+0]
				fstp	dword ptr [edi+4]
			}
			SurfaceVertsGX3[(INT)Poly->User+i].x   = XB + Poly->Pts[i]->ScreenX;
			SurfaceVertsGX3[(INT)Poly->User+i].y   = YB + Poly->Pts[i]->ScreenY;
			SurfaceVertsGX3[(INT)Poly->User+i].rhw = Poly->Pts[i]->RZ * Frame->RProj.Z;
			SurfaceVertsGX3[(INT)Poly->User+i].z   = 1.f - 51.f/(Poly->Pts[i]->Point.Z + 50.f);
		}
	}
	FSurfaceInfo* S = &Surface;
	INT ModulateThings = (S->MacroTexture!=NULL) + (S->LightMap!=NULL) + (S->Texture!=NULL);

	// The texture.
	metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x18000000 );
	SetBlending( Surface.PolyFlags );
	SelectTexture( 0, *Surface.Texture, Flags );
	for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
	{
		for( INT i=0; i<Poly->NumPts; i++ )
		{
			FLOAT U = (SurfaceUV[(INT)Poly->User+i].u - Surface.Texture->Pan.X) * UScale[0];
			FLOAT V = (SurfaceUV[(INT)Poly->User+i].v - Surface.Texture->Pan.Y) * VScale[0];
			SurfaceVertsGX3[(INT)Poly->User+i].u = U;
			SurfaceVertsGX3[i+(INT)Poly->User].v = V;
		}
		metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsGX3[(INT)Poly->User] );
	}
	ResetBlending( Surface.PolyFlags );
	if( Surface.PolyFlags & PF_Masked )
		metal->mtlSetState( MTL_STATE_ZFUNC, 2 );
	if( ModulateThings>0 )
	{
		metal->mtlSetState( MTL_STATE_SRCBLEND, 2 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 2 );
	}

	// The light map.
	if( Surface.LightMap )
	{
		SelectTexture( 0, *Surface.LightMap, 10 );
		FLOAT UPan = Surface.LightMap->Pan.X - Surface.LightMap->UScale*0.5;
		FLOAT VPan = Surface.LightMap->Pan.Y - Surface.LightMap->VScale*0.5;
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				SurfaceVertsGX3[(INT)Poly->User+i].u = (SurfaceUV[(INT)Poly->User+i].u - UPan) * UScale[0];
				SurfaceVertsGX3[(INT)Poly->User+i].v = (SurfaceUV[(INT)Poly->User+i].v - VPan) * VScale[0];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsGX3[(INT)Poly->User] );
		}
	}

	// The fog map.
	if( Surface.FogMap )
	{
		SelectTexture( 0, *Surface.FogMap, 0x12 );
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				SurfaceVertsGX3[(INT)Poly->User+i].u = (SurfaceUV[(INT)Poly->User+i].u - Surface.FogMap->Pan.X + Surface.FogMap->UScale*0.5) * UScale[0];
				SurfaceVertsGX3[(INT)Poly->User+i].v = (SurfaceUV[(INT)Poly->User+i].v - Surface.FogMap->Pan.Y + Surface.FogMap->VScale*0.5) * VScale[0];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsGX3[(INT)Poly->User] );
		}
	}
	if( Surface.PolyFlags & PF_Masked )
		metal->mtlSetState( MTL_STATE_ZFUNC, 3 );
}

//
// Draws a surface on the Savage2000: the texture and the light map or fog
// map in one pass, a fog map over a light map in a second.
//
// FUNCTION: METALDRV 0x10604EE0
void UMeTaLRenderDevice::DrawComplexSurfaceMS1( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )
{
	FLOAT XB = Frame->XB, YB = Frame->YB - 1;
	INT current_vertex = 0;
	DWORD PolyFlags = Surface.PolyFlags;
	DWORD Flags = ((PolyFlags>>1) & 1) | (((PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive)) || Surface.Texture->bRealtime) ? 4 : 0);

	// Transform the vertices.
	for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
	{
#line 2186
		check((current_vertex + Poly->NumPts) <= MAX_VERTS);
		Poly->User = (void*)current_vertex;
		current_vertex += Poly->NumPts;
		for( INT i=Poly->NumPts-1; i>=0; i-- )
		{
			FVector* Pt    = (FVector*)Poly->Pts[i];
			MTLUV*   UV    = &SurfaceUV[(INT)Poly->User+i];
			FVector* YAxis = &Facet.MapCoords.YAxis;
			FVector* XAxis = &Facet.MapCoords.XAxis;
			__asm
			{
				// Both texture coordinates: (Pt-Origin) dotted with each axis.
				mov		esi, [Facet]
				mov		eax, [Pt]
				mov		ebx, [XAxis]
				mov		ecx, [YAxis]
				fld		dword ptr [eax+0]
				fsub	dword ptr [esi+0]
				fld		dword ptr [eax+4]
				fsub	dword ptr [esi+4]
				fld		dword ptr [eax+8]
				fsub	dword ptr [esi+8]
				fld		dword ptr [ebx+0]
				fmul	st, st(3)
				fld		dword ptr [ecx+0]
				fmulp	st(4), st
				fld		dword ptr [ebx+4]
				fmul	st, st(3)
				fld		dword ptr [ecx+4]
				fmulp	st(4), st
				fld		dword ptr [ebx+8]
				fmul	st, st(3)
				fld		dword ptr [ecx+8]
				fmulp	st(4), st
				fxch	st(2)
				faddp	st(1), st
				fxch	st(3)
				faddp	st(4), st
				faddp	st(2), st
				mov		edi, [UV]
				faddp	st(2), st
				fstp	dword ptr [edi+0]
				fstp	dword ptr [edi+4]
			}
			SurfaceVertsMS1[(INT)Poly->User+i].x   = XB + Poly->Pts[i]->ScreenX;
			SurfaceVertsMS1[(INT)Poly->User+i].y   = YB + Poly->Pts[i]->ScreenY;
			SurfaceVertsMS1[(INT)Poly->User+i].rhw = Poly->Pts[i]->RZ * Frame->RProj.Z;
		}
	}
	BYTE bLightMap = Surface.LightMap!=NULL;
	BYTE bFog      = Surface.FogMap!=NULL;

	// The texture.
	SetBlending( Surface.PolyFlags );
	SelectTexture( 0, *Surface.Texture, Flags );
	metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineModulate );
	// The light map, or the fog map, on the second unit.
	UBOOL MultiTexture = 1;
	FLOAT UPan, VPan;
	if( bLightMap )
	{
		UPan = Surface.LightMap->Pan.X - Surface.LightMap->UScale*0.5;
		VPan = Surface.LightMap->Pan.Y - Surface.LightMap->VScale*0.5;
		SelectTexture( 1, *Surface.LightMap, 10 );
		if( bFog )
			metal->mtlSetState( MTL_STATE_SECOND_FOG, 1 );
	}
	else if( bFog )
	{
		UPan = Surface.FogMap->UScale*0.5 + Surface.FogMap->Pan.X;
		VPan = Surface.FogMap->VScale*0.5 + Surface.FogMap->Pan.Y;
		SelectTexture( 1, *Surface.FogMap, 0x12 );
		bFog = 0;
	}
	else MultiTexture = 0;
	if( MultiTexture )
	{
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineLightMap );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				SurfaceVertsMS1[(INT)Poly->User+i].u0 = (SurfaceUV[(INT)Poly->User+i].u - Surface.Texture->Pan.X) * UScale[0];
				SurfaceVertsMS1[(INT)Poly->User+i].v0 = (SurfaceUV[(INT)Poly->User+i].v - Surface.Texture->Pan.Y) * VScale[0];
				SurfaceVertsMS1[(INT)Poly->User+i].u1 = (SurfaceUV[(INT)Poly->User+i].u - UPan) * UScale[1];
				SurfaceVertsMS1[(INT)Poly->User+i].v1 = (SurfaceUV[(INT)Poly->User+i].v - VPan) * VScale[1];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsMS1[(INT)Poly->User] );
		}
		DeselectTexture( 1 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDisable );
		metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, 0 );
	}
	else
	{
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				SurfaceVertsMS1[(INT)Poly->User+i].u0 = (SurfaceUV[(INT)Poly->User+i].u - Surface.Texture->Pan.X) * UScale[0];
				SurfaceVertsMS1[(INT)Poly->User+i].v0 = (SurfaceUV[(INT)Poly->User+i].v - Surface.Texture->Pan.Y) * VScale[0];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsMS1[(INT)Poly->User] );
		}
	}
	ResetBlending( Surface.PolyFlags );
	if( Surface.PolyFlags & PF_Masked )
		metal->mtlSetState( MTL_STATE_ZFUNC, 2 );

	// The fog map over a light map.
	if( bFog )
	{
		SelectTexture( 0, *Surface.FogMap, 0x12 );
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		for( Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=0; i<Poly->NumPts; i++ )
			{
				SurfaceVertsMS1[(INT)Poly->User+i].u0 = (SurfaceUV[(INT)Poly->User+i].u - Surface.FogMap->Pan.X + Surface.FogMap->UScale*0.5) * UScale[0];
				SurfaceVertsMS1[(INT)Poly->User+i].v0 = (SurfaceUV[(INT)Poly->User+i].v - Surface.FogMap->Pan.Y + Surface.FogMap->VScale*0.5) * VScale[0];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, &SurfaceVertsMS1[(INT)Poly->User] );
		}
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
		metal->mtlSetState( MTL_STATE_SECOND_FOG, 0 );
	}
	if( Surface.PolyFlags & PF_Masked )
		metal->mtlSetState( MTL_STATE_ZFUNC, 3 );
}

//
// Draws a surface on the Savage4: the texture, light map and fog map in
// one pass.
//
// FUNCTION: METALDRV 0x10605460
void UMeTaLRenderDevice::DrawComplexSurfaceGX4( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )
{
	FLOAT XB = Frame->XB, YB = Frame->YB - 1;
	DWORD Flags = ((Surface.PolyFlags>>1) & 1) | (((Surface.PolyFlags & (PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive)) || Surface.Texture->bRealtime) ? 4 : 0);
	BYTE bLightMap = Surface.LightMap!=NULL;
	BYTE bFog      = Surface.FogMap!=NULL;

	// The texture.
	SetBlending( Surface.PolyFlags );
	SelectTexture( 0, *Surface.Texture, Flags );
	metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineModulate );

	if( bLightMap && bFog )
	{
		// All three in one pass.
		metal->mtlSetState( MTL_STATE_VERTEX_FORMAT, 0xfdb );
		FLOAT LightUPan = Surface.LightMap->Pan.X - Surface.LightMap->UScale*0.5;
		FLOAT LightVPan = Surface.LightMap->Pan.Y - Surface.LightMap->VScale*0.5;
		FLOAT FogUPan   = Surface.FogMap->Pan.X - Surface.FogMap->UScale*0.5;
		FLOAT FogVPan   = Surface.FogMap->Pan.Y - Surface.FogMap->VScale*0.5;
		SelectTexture( 1, *Surface.LightMap, 10 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineLightMap );
		SelectTexture( 2, *Surface.FogMap, 0x12 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineLightMap );
		for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=Poly->NumPts-1; i>=0; i-- )
			{
				FVector* Pt    = (FVector*)Poly->Pts[i];
				MTLUV*   UV    = &SurfaceUV[i];
				FVector* YAxis = &Facet.MapCoords.YAxis;
				FVector* XAxis = &Facet.MapCoords.XAxis;
				__asm
				{
					// Both texture coordinates: (Pt-Origin) dotted with each axis.
					mov		esi, [Facet]
					mov		eax, [Pt]
					mov		ebx, [XAxis]
					mov		ecx, [YAxis]
					fld		dword ptr [eax+0]
					fsub	dword ptr [esi+0]
					fld		dword ptr [eax+4]
					fsub	dword ptr [esi+4]
					fld		dword ptr [eax+8]
					fsub	dword ptr [esi+8]
					fld		dword ptr [ebx+0]
					fmul	st, st(3)
					fld		dword ptr [ecx+0]
					fmulp	st(4), st
					fld		dword ptr [ebx+4]
					fmul	st, st(3)
					fld		dword ptr [ecx+4]
					fmulp	st(4), st
					fld		dword ptr [ebx+8]
					fmul	st, st(3)
					fld		dword ptr [ecx+8]
					fmulp	st(4), st
					fxch	st(2)
					faddp	st(1), st
					fxch	st(3)
					faddp	st(4), st
					faddp	st(2), st
					mov		edi, [UV]
					faddp	st(2), st
					fstp	dword ptr [edi+0]
					fstp	dword ptr [edi+4]
				}
				MTLVERTEX_3& V = SurfaceVertsGX4[i];
				V.x   = XB + Poly->Pts[i]->ScreenX;
				V.y   = YB + Poly->Pts[i]->ScreenY;
				V.rhw = Poly->Pts[i]->RZ * Frame->RProj.Z;
				V.u0  = (SurfaceUV[i].u - Surface.Texture->Pan.X) * UScale[0];
				V.v0  = (SurfaceUV[i].v - Surface.Texture->Pan.Y) * VScale[0];
				V.u1  = (SurfaceUV[i].u - LightUPan) * UScale[1];
				V.v1  = (SurfaceUV[i].v - LightVPan) * VScale[1];
				V.u2  = (SurfaceUV[i].u - FogUPan) * UScale[2];
				V.v2  = (SurfaceUV[i].v - FogVPan) * VScale[2];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, SurfaceVertsGX4 );
		}
		DeselectTexture( 1 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDisable );
		DeselectTexture( 2 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDisable );
		metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, 0 );
		ResetBlending( Surface.PolyFlags );
		metal->mtlSetState( MTL_STATE_VERTEX_FORMAT, 0x3db );
		return;
	}

	// The light map or the fog map on the second unit.
	UBOOL MultiTexture = 1;
	FLOAT UPan, VPan;
	if( bLightMap )
	{
		UPan = Surface.LightMap->Pan.X - Surface.LightMap->UScale*0.5;
		VPan = Surface.LightMap->Pan.Y - Surface.LightMap->VScale*0.5;
		SelectTexture( 1, *Surface.LightMap, 10 );
		if( bFog )
			metal->mtlSetState( MTL_STATE_SECOND_FOG, 1 );
	}
	else if( bFog )
	{
		UPan = Surface.FogMap->UScale*0.5 + Surface.FogMap->Pan.X;
		VPan = Surface.FogMap->VScale*0.5 + Surface.FogMap->Pan.Y;
		SelectTexture( 1, *Surface.FogMap, 0x12 );
	}
	else MultiTexture = 0;
	if( MultiTexture )
	{
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineLightMap );
		for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=Poly->NumPts-1; i>=0; i-- )
			{
				FVector* Pt    = (FVector*)Poly->Pts[i];
				MTLUV*   UV    = &SurfaceUV[i];
				FVector* YAxis = &Facet.MapCoords.YAxis;
				FVector* XAxis = &Facet.MapCoords.XAxis;
				__asm
				{
					// Both texture coordinates: (Pt-Origin) dotted with each axis.
					mov		esi, [Facet]
					mov		eax, [Pt]
					mov		ebx, [XAxis]
					mov		ecx, [YAxis]
					fld		dword ptr [eax+0]
					fsub	dword ptr [esi+0]
					fld		dword ptr [eax+4]
					fsub	dword ptr [esi+4]
					fld		dword ptr [eax+8]
					fsub	dword ptr [esi+8]
					fld		dword ptr [ebx+0]
					fmul	st, st(3)
					fld		dword ptr [ecx+0]
					fmulp	st(4), st
					fld		dword ptr [ebx+4]
					fmul	st, st(3)
					fld		dword ptr [ecx+4]
					fmulp	st(4), st
					fld		dword ptr [ebx+8]
					fmul	st, st(3)
					fld		dword ptr [ecx+8]
					fmulp	st(4), st
					fxch	st(2)
					faddp	st(1), st
					fxch	st(3)
					faddp	st(4), st
					faddp	st(2), st
					mov		edi, [UV]
					faddp	st(2), st
					fstp	dword ptr [edi+0]
					fstp	dword ptr [edi+4]
				}
				MTLVERTEX_2& V = ((MTLVERTEX_2*)SurfaceVertsGX4)[i];
				V.x   = XB + Poly->Pts[i]->ScreenX;
				V.y   = YB + Poly->Pts[i]->ScreenY;
				V.rhw = Poly->Pts[i]->RZ * Frame->RProj.Z;
				V.u0  = (SurfaceUV[i].u - Surface.Texture->Pan.X) * UScale[0];
				V.v0  = (SurfaceUV[i].v - Surface.Texture->Pan.Y) * VScale[0];
				V.u1  = (SurfaceUV[i].u - UPan) * UScale[1];
				V.v1  = (SurfaceUV[i].v - VPan) * VScale[1];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, SurfaceVertsGX4 );
		}
		DeselectTexture( 1 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDisable );
		metal->mtlSetState( MTL_STATE_TEXTURE_UNIT, 0 );
	}
	else
	{
		// The texture alone.
		for( FSavedPoly* Poly=Facet.Polys; Poly; Poly=Poly->Next )
		{
			for( INT i=Poly->NumPts-1; i>=0; i-- )
			{
				FVector* Pt    = (FVector*)Poly->Pts[i];
				MTLUV*   UV    = &SurfaceUV[i];
				FVector* YAxis = &Facet.MapCoords.YAxis;
				FVector* XAxis = &Facet.MapCoords.XAxis;
				__asm
				{
					// Both texture coordinates: (Pt-Origin) dotted with each axis.
					mov		esi, [Facet]
					mov		eax, [Pt]
					mov		ebx, [XAxis]
					mov		ecx, [YAxis]
					fld		dword ptr [eax+0]
					fsub	dword ptr [esi+0]
					fld		dword ptr [eax+4]
					fsub	dword ptr [esi+4]
					fld		dword ptr [eax+8]
					fsub	dword ptr [esi+8]
					fld		dword ptr [ebx+0]
					fmul	st, st(3)
					fld		dword ptr [ecx+0]
					fmulp	st(4), st
					fld		dword ptr [ebx+4]
					fmul	st, st(3)
					fld		dword ptr [ecx+4]
					fmulp	st(4), st
					fld		dword ptr [ebx+8]
					fmul	st, st(3)
					fld		dword ptr [ecx+8]
					fmulp	st(4), st
					fxch	st(2)
					faddp	st(1), st
					fxch	st(3)
					faddp	st(4), st
					faddp	st(2), st
					mov		edi, [UV]
					faddp	st(2), st
					fstp	dword ptr [edi+0]
					fstp	dword ptr [edi+4]
				}
				MTLVERTEX_2& V = ((MTLVERTEX_2*)SurfaceVertsGX4)[i];
				V.x   = XB + Poly->Pts[i]->ScreenX;
				V.y   = YB + Poly->Pts[i]->ScreenY;
				V.rhw = Poly->Pts[i]->RZ * Frame->RProj.Z;
				V.u0  = (SurfaceUV[i].u - Surface.Texture->Pan.X) * UScale[0];
				V.v0  = (SurfaceUV[i].v - Surface.Texture->Pan.Y) * VScale[0];
			}
			metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, Poly->NumPts, SurfaceVertsGX4 );
		}
	}
	ResetBlending( Surface.PolyFlags );
}

//
// Draws a Gouraud-shaded polygon with the chip's function.
//
// FUNCTION: METALDRV 0x10605BB0
void UMeTaLRenderDevice::DrawGouraudPolygon( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span )
{
	guard(UMeTaLRenderDevice::DrawGouraudPolygon);
	if( NumPts>=3 )
	{
		if( IsMS1 || IsGX4 )
			DrawGouraudPolygonMS1( Frame, Info, Pts, NumPts, PolyFlags, Span );
		else
			DrawGouraudPolygonGX3( Frame, Info, Pts, NumPts, PolyFlags, Span );
	}
	unguard;
}

// FUNCTION: METALDRV 0x10605C80
void UMeTaLRenderDevice::DrawGouraudPolygonGX3( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span )
{
	guard(UMeTaLRenderDevice::DrawGouraudPolygon);
	FLOAT XB = Frame->XB, YB = Frame->YB - 1;
	SelectTexture( 0, Info, (PolyFlags & PF_Masked | 8) >> 1 );
	for( INT i=0; i<NumPts; i++ )
	{
		GouraudVertsGX3[i].x   = XB + Pts[i]->ScreenX;
		GouraudVertsGX3[i].y   = YB + Pts[i]->ScreenY;
		GouraudVertsGX3[i].rhw = Pts[i]->RZ * Frame->RProj.Z;
		if( PolyFlags & PF_Blended )
			GouraudVertsGX3[i].color = (MetalColor( Pts[i]->Light.X*BlendRatio, Pts[i]->Light.Y*BlendRatio, Pts[i]->Light.Z*BlendRatio, 255.f ) & 0xffffff) | ((INT)(BlendRatio*255.f) << 24);
		else
			GouraudVertsGX3[i].color = MetalColor( Pts[i]->Light.X, Pts[i]->Light.Y, Pts[i]->Light.Z, 255.f );
		GouraudVertsGX3[i].z   = 1.f - 51.f/(Pts[i]->Point.Z + 50.f);
		GouraudVertsGX3[i].u   = UScale[0] * Pts[i]->U;
		GouraudVertsGX3[i].v   = VScale[0] * Pts[i]->V;
	}
	SetBlending( PolyFlags );
	if( PolyFlags & PF_Modulated )
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x18000000 );
	else
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x0c000000 );
	metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, NumPts, GouraudVertsGX3 );
	ResetBlending( PolyFlags );

	// Fog it.
	if( (PolyFlags & (PF_RenderFog|PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive))==PF_RenderFog )
	{
		for( INT i=0; i<NumPts; i++ )
			GouraudVertsGX3[i].color = MetalColor( Pts[i]->Fog.X, Pts[i]->Fog.Y, Pts[i]->Fog.Z, 255.f );
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x0c000000 );
		metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 0 );
		metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, NumPts, GouraudVertsGX3 );
		if( current_entry[0] )
			metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
	}
	unguard;
}

// FUNCTION: METALDRV 0x10606040
void UMeTaLRenderDevice::DrawGouraudPolygonMS1( FSceneNode* Frame, FTextureInfo& Info, FTransTexture** Pts, int NumPts, DWORD PolyFlags, FSpanBuffer* Span )
{
	guard(UMeTaLRenderDevice::DrawGouraudPolygon);
	if( (PolyFlags & (PF_RenderFog|PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive))==PF_RenderFog )
		metal->mtlSetState( MTL_STATE_SECOND_FOG, 1 );
	FLOAT XB = Frame->XB, YB = Frame->YB - 1;
	FLOAT RZScale = Frame->RProj.Z;
	if( (GUglyHackFlags & 1) && IsGX4 && ZBufferFlags==0x10 )
		RZScale *= 0.34f;
	metal->mtlSetState( MTL_STATE_VERTEX_FORMAT, 0xdb );
	SelectTexture( 0, Info, (PolyFlags & PF_Masked | 8) >> 1 );
	for( INT i=0; i<NumPts; i++ )
	{
		GouraudVertsMS1[i].x   = XB + Pts[i]->ScreenX;
		GouraudVertsMS1[i].y   = YB + Pts[i]->ScreenY;
		GouraudVertsMS1[i].rhw = RZScale * Pts[i]->RZ;
		if( PolyFlags & PF_Blended )
			GouraudVertsMS1[i].color = (MetalScaledColor( 255.f, Pts[i]->Light.X*BlendRatio, Pts[i]->Light.Y*BlendRatio, Pts[i]->Light.Z*BlendRatio ) & 0xffffff) | ((INT)(BlendRatio*255.f) << 24);
		else
			GouraudVertsMS1[i].color = MetalScaledColor( 255.f, Pts[i]->Light.X, Pts[i]->Light.Y, Pts[i]->Light.Z );
		GouraudVertsMS1[i].u   = UScale[0] * Pts[i]->U;
		GouraudVertsMS1[i].v   = VScale[0] * Pts[i]->V;
	}
	SetBlending( PolyFlags );
	if( PolyFlags & PF_Modulated )
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineModulate );
	else
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDecal );
	metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, NumPts, GouraudVertsMS1 );
	ResetBlending( PolyFlags );

	// Fog it.
	if( (PolyFlags & (PF_RenderFog|PF_Translucent|PF_Modulated|PF_Blended|PF_Subtractive))==PF_RenderFog )
	{
		for( i=0; i<NumPts; i++ )
			GouraudVertsMS1[i].color = MetalScaledColor( 255.f, Pts[i]->Fog.X, Pts[i]->Fog.Y, Pts[i]->Fog.Z );
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDecal );
		metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 0 );
		metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, NumPts, GouraudVertsMS1 );
		if( current_entry[0] )
			metal->mtlSetState( MTL_STATE_TEXTURE_ENABLE, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
		metal->mtlSetState( MTL_STATE_SECOND_FOG, 0 );
	}
	metal->mtlSetState( MTL_STATE_VERTEX_FORMAT, 0x3db );
	unguard;
}

//
// Draws a tile with the chip's function.
//
// FUNCTION: METALDRV 0x10606470
void UMeTaLRenderDevice::DrawTile( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags )
{
	guard(UMeTaLRenderDevice::DrawTile);
	if( !IsMS1 && !IsGX4 )
		DrawTileGX3( Frame, Info, X, Y, XL, YL, U, V, UL, VL, Span, Z, Color, Fog, PolyFlags );
	else
		DrawTileMS1( Frame, Info, X, Y, XL, YL, U, V, UL, VL, Span, Z, Color, Fog, PolyFlags );
	unguard;
}

// FUNCTION: METALDRV 0x106065D0
void UMeTaLRenderDevice::DrawTileGX3( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags )
{
	FColor C = FColor( Color );
	FLOAT X0 = Frame->XB + X;
	X0 += 0.25;
	FLOAT Y0 = Frame->YB + Y;
	Y0 -= 0.75;
	SelectTexture( 0, Info, (PolyFlags & PF_Masked | 8) >> 1 );
	MTLVERTEX_TL Verts[4];
	FLOAT RZ = 1.0 / Z;
	FLOAT ZZ = 1.f - 51.f/(Z + 50.f);
	Verts[0].x     = X0;
	Verts[0].y     = Y0;
	Verts[0].rhw   = RZ;
	Verts[0].z     = ZZ;
	Verts[0].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[0].u     = U * UScale[0];
	Verts[0].v     = V * VScale[0];
	Verts[1].x     = X0;
	Verts[1].y     = Y0 + YL;
	Verts[1].rhw   = RZ;
	Verts[1].z     = ZZ;
	Verts[1].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[1].u     = U * UScale[0];
	Verts[1].v     = (V + VL) * VScale[0];
	Verts[2].x     = X0 + XL;
	Verts[2].y     = Y0 + YL;
	Verts[2].rhw   = RZ;
	Verts[2].z     = ZZ;
	Verts[2].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[2].u     = (U + UL) * UScale[0];
	Verts[2].v     = (V + VL) * VScale[0];
	Verts[3].x     = X0 + XL;
	Verts[3].y     = Y0;
	Verts[3].rhw   = RZ;
	Verts[3].z     = ZZ;
	Verts[3].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[3].u     = (U + UL) * UScale[0];
	Verts[3].v     = V * VScale[0];
	SetBlending( PolyFlags );
	if( PolyFlags & PF_Modulated )
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x18000000 );
	else
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x0c000000 );
	metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
	ResetBlending( PolyFlags );
	if( PolyFlags & PF_RenderFog )
	{
		if( PolyFlags & (PF_Translucent|PF_Modulated) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
		FColor F = FColor( Fog );
		Verts[0].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[1].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[2].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[3].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		metal->mtlSetState( MTL_STATE_TEXTUREBLEND, 0x0c000000 );
		metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
		if( PolyFlags & (PF_Translucent|PF_Modulated) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 1 );
	}
}

// FUNCTION: METALDRV 0x10606A20
void UMeTaLRenderDevice::DrawTileMS1( FSceneNode* Frame, FTextureInfo& Info, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, class FSpanBuffer* Span, FLOAT Z, FPlane Color, FPlane Fog, DWORD PolyFlags )
{
	FColor C = FColor( Color );
	SelectTexture( 0, Info, (PolyFlags & PF_Masked | 8) >> 1 );
	MTLVERTEX_2 Verts[4];
	FLOAT RZ;
	if( Z==1.0 )
		RZ = 1.00001f;
	else
		RZ = 1.0/Z;
	FLOAT X0 = Frame->XB + X + 0.25;
	FLOAT Y0 = Frame->YB + Y - 0.75;
	Verts[0].x     = X0;
	Verts[0].y     = Y0;
	Verts[0].rhw   = RZ;
	Verts[0].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[0].u0    = U * UScale[0];
	Verts[0].v0    = V * VScale[0];
	Verts[1].x     = X0;
	Verts[1].y     = Y0 + YL;
	Verts[1].rhw   = RZ;
	Verts[1].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[1].u0    = U * UScale[0];
	Verts[1].v0    = (V + VL) * VScale[0];
	Verts[2].x     = X0 + XL;
	Verts[2].y     = Y0 + YL;
	Verts[2].rhw   = RZ;
	Verts[2].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[2].u0    = (U + UL) * UScale[0];
	Verts[2].v0    = (V + VL) * VScale[0];
	Verts[3].x     = X0 + XL;
	Verts[3].y     = Y0;
	Verts[3].rhw   = RZ;
	Verts[3].color = MTL_RGBA(C.R,C.G,C.B,255);
	Verts[3].u0    = (U + UL) * UScale[0];
	Verts[3].v0    = V * VScale[0];
	SetBlending( PolyFlags );
	if( PolyFlags & PF_RenderFog )
		metal->mtlSetState( MTL_STATE_SECOND_FOG, 1 );
	if( PolyFlags & PF_Modulated )
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineModulate );
	else
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDecal );
	metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
	ResetBlending( PolyFlags );
	if( PolyFlags & PF_RenderFog )
	{
		if( PolyFlags & (PF_Translucent|PF_Modulated) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 0 );
		FColor F = FColor( Fog );
		Verts[0].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[1].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[2].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		Verts[3].color = MTL_RGBA(F.R,F.G,F.B,F.A);
		metal->mtlSetState( MTL_STATE_SRCBLEND, 1 );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 3 );
		metal->mtlSetState( MTL_STATE_COMBINE, (DWORD)&CombineDecal );
		metal->mtlDrawPrimitive( MTL_PRIM_TRIANGLEFAN, 4, Verts );
		metal->mtlSetState( MTL_STATE_DSTBLEND, 0 );
		if( PolyFlags & (PF_Translucent|PF_Modulated) )
			metal->mtlSetState( MTL_STATE_ZWRITE, 1 );
		metal->mtlSetState( MTL_STATE_SECOND_FOG, 0 );
	}
}

//
// Statistics.
//
// FUNCTION: METALDRV 0x10606E80
void UMeTaLRenderDevice::GetStats( TCHAR* Result )
{
	guard(UMeTaLRenderDevice::GetStats);
	appSprintf( Result, TEXT("Mode = %i x %i x %i - %s."), Viewport->SizeX, Viewport->SizeY, Viewport->ColorBytes*8, BufferFlags==0x13 ? TEXT("double buffered") : TEXT("triple buffered") );
	unguard;
}

//
// Console commands.
//
// FUNCTION: METALDRV 0x10606F30
UBOOL UMeTaLRenderDevice::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UMeTaLRenderDevice::Exec);
	if( ParseCommand(&Cmd,TEXT("GetRes")) )
	{
		if( VideoMemory>0x800000 )
			Ar.Logf( TEXT("512x384 640x480 720x480 800x600 1024x768 1152x864 1280x1024 1600x1200") );
		else
			Ar.Logf( TEXT("512x384 640x480 720x480 800x600 1024x768") );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetCurrentRes")) )
	{
		Ar.Logf( TEXT("%ix%i"), Viewport->SizeX, Viewport->SizeY, Viewport->ColorBytes*8 );
		return 1;
	}
	return 0;
	unguard;
}

// FUNCTION: METALDRV 0x10607030
void UMeTaLRenderDevice::Draw2DLine( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FVector P1, FVector P2 )
{
	guard(UMeTaLRenderDevice::Draw2DLine);
	unguard;
}

// FUNCTION: METALDRV 0x10607040
void UMeTaLRenderDevice::Draw2DPoint( FSceneNode* Frame, FPlane Color, DWORD LineFlags, FLOAT X1, FLOAT Y1, FLOAT X2, FLOAT Y2, FLOAT Z )
{
	guard(UMeTaLRenderDevice::Draw2DPoint);
	unguard;
}

// FUNCTION: METALDRV 0x10607050
void UMeTaLRenderDevice::PushHit( const BYTE* Data, INT Count )
{
	guard(UMeTaLRenderDevice::PushHit);
	unguard;
}

// The linker folded this into PushHit, whose code is the same.
// FUNCTION: METALDRV 0x10607050
void UMeTaLRenderDevice::PopHit( INT Count, UBOOL bForce )
{
	guard(UMeTaLRenderDevice::PopHit);
	unguard;
}

//
// Reads the front buffer.
//
// FUNCTION: METALDRV 0x10607060
void UMeTaLRenderDevice::ReadPixels( FColor* Pixels, INT BitCount )
{
	guard(ReadPixels);
	FColor* Dest = Pixels;
	DDSURFACEDESC ddsd;
	memset( &ddsd, 0, sizeof(ddsd) );
	ddsd.dwSize = sizeof(ddsd);
	IDirectDrawSurface* Surface;
	metal->mtlGetInfo( MTL_INFO_SURFACE, &Surface );
	Surface->Lock( NULL, &ddsd, DDLOCK_WAIT, NULL );
	INT Width  = ddsd.dwWidth;
	INT Height = ddsd.dwHeight;
	INT Count  = Height * Width;
	if( ResBits==32 )
	{
		BYTE* Src = (BYTE*)ddsd.lpSurface;
		INT n = 0;
		for( INT i=0; i<Height; i++ )
		{
			for( INT j=0; j<Width; j++ )
			{
				Dest[n].R = *Src++;
				Dest[n].G = *Src++;
				Dest[n].B = *Src++;
				Src++;
				n++;
			}
			Src += ddsd.lPitch - ddsd.dwWidth*4;
		}
	}
	else
	{
		_WORD* Buffer = New<_WORD>(GMem,Count);
		_WORD* Src = (_WORD*)ddsd.lpSurface;
		_WORD* Dest = Buffer;
		for( INT i=0; i<Height; i++ )
		{
			for( _WORD* End=Dest+Width; Dest<End; )
				*Dest++ = *Src++;
			Src += ddsd.lPitch/2 - Width;
		}
		for( i=0; i<Count; i++ )
		{
			Pixels[i].R = Buffer[i] << 3;
			Pixels[i].G = (Buffer[i] >> 3) & 0xfc;
			Pixels[i].B = (Buffer[i] >> 8) & 0xf8;
		}
		DWORD* P = (DWORD*)Pixels;
		for( i=0; i<Height; i++ )
		{
			for( INT j=0; j<Width; j++ )
			{
				DWORD C = *P;
				DWORD B = (C>>16)&0xff;
				DWORD G = (C>>8)&0xff;
				DWORD R = C&0xff;
				B += B>>5;
				G += G>>6;
				R += R>>5;
				*P++ = (Min<DWORD>(B,255) << 16) | (Min<DWORD>(G,255) << 8) | Min<DWORD>(R,255);
			}
		}
	}
	Surface->Unlock( NULL );
	Surface->Release();

	// Gamma.
	FLOAT Gamma = Viewport->GetOuterUClient()->Brightness;
	if( Gamma!=1.0 )
	{
		INT Table[256];
		for( INT i=0; i<256; i++ )
		{
			DOUBLE V = appPow( i/255.0, 1.0/Gamma );
			Table[i] = appFloor( V * 255.0 );
		}
		FColor* In = Pixels;
		for( i=0; i<ViewportY; i++ )
		{
			for( INT j=0; j<Width; j++ )
			{
				DWORD C = *(DWORD*)In;
				FColor G;
				G.R = Table[(C>>16)&0xff];
				G.G = Table[(C>>8)&0xff];
				G.B = Table[C&0xff];
				*Pixels++ = G;
				In++;
			}
		}
	}
	unguard;
}

// FUNCTION: METALDRV 0x106073C0
UBOOL UMeTaLRenderDevice::SetBlendRatio( FLOAT Ratio )
{
	guard(UMeTaLRenderDevice::SetBlendRatio);
	BlendRatio = Ratio;
	return 1;
	unguard;
}

// FUNCTION: METALDRV 0x106073E0
UBOOL UMeTaLRenderDevice::SetDepthBias( FLOAT Bias )
{
	return 0;
}

// FUNCTION: METALDRV 0x106073F0
UBOOL UMeTaLRenderDevice::SetZBufferTest( EZBufferTest Test )
{
	if( Test==ZTEST_Less )
		metal->mtlSetState( MTL_STATE_ZFUNC, 1 );
	else if( Test==ZTEST_LessEqual )
		metal->mtlSetState( MTL_STATE_ZFUNC, 3 );
	else if( Test==ZTEST_Equal )
		metal->mtlSetState( MTL_STATE_ZFUNC, 2 );
	else if( Test==ZTEST_GreaterEqual )
		metal->mtlSetState( MTL_STATE_ZFUNC, 6 );
	else if( Test==ZTEST_Greater )
		metal->mtlSetState( MTL_STATE_ZFUNC, 4 );
	else if( Test==ZTEST_Always )
		metal->mtlSetState( MTL_STATE_ZFUNC, 7 );
	return 0;
}

/*-----------------------------------------------------------------------------
	Unreal package implementation.
-----------------------------------------------------------------------------*/

// FUNCTION: METALDRV 0x10601020
IMPLEMENT_PACKAGE(MeTaLDrv);

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
