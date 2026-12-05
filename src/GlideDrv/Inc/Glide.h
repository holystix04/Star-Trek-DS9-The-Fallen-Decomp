/*=============================================================================
	Glide.h: the parts of 3dfx's Glide 2 API that GlideDrv uses.

	GlideDrv was built against the Glide 2 SDK, which is not part of this
	tree. This header declares what the driver needs: the functions it
	imports from glide2x.dll (their names and argument sizes come from the
	import table), the structures it passes to them and the constants it
	uses. The layouts follow from the driver's code: a vertex is 60 bytes
	and a board's description 36, so this SDK had two texture units per
	vertex and per board.
=============================================================================*/

#ifndef _GLIDE_H_
#define _GLIDE_H_

#ifdef __cplusplus
extern "C" {
#endif

#define FX_CALL __stdcall

/*-----------------------------------------------------------------------------
	Basic types.
-----------------------------------------------------------------------------*/

typedef unsigned char	FxU8;
typedef unsigned short	FxU16;
typedef short			FxI16;
typedef unsigned long	FxU32;
typedef long			FxI32;
typedef int				FxBool;

#define FXTRUE  1
#define FXFALSE 0

typedef FxU32 GrColor_t;
typedef FxU8  GrAlpha_t;
typedef FxU32 GrMipMapId_t;
typedef FxU8  GrFog_t;
typedef FxI32 GrChipID_t;
typedef FxI32 GrCombineFunction_t;
typedef FxI32 GrCombineFactor_t;
typedef FxI32 GrCombineLocal_t;
typedef FxI32 GrCombineOther_t;
typedef FxI32 GrAlphaBlendFnc_t;
typedef FxI32 GrAlphaSource_t;
typedef FxI32 GrColorCombineFnc_t;
typedef FxI32 GrCmpFnc_t;
typedef FxI32 GrDepthBufferMode_t;
typedef FxI32 GrDitherMode_t;
typedef FxI32 GrChromakeyMode_t;
typedef FxI32 GrFogMode_t;
typedef FxI32 GrHint_t;
typedef FxI32 GrBuffer_t;
typedef FxI32 GrLock_t;
typedef FxI32 GrLfbWriteMode_t;
typedef FxI32 GrOriginLocation_t;
typedef FxI32 GrScreenResolution_t;
typedef FxI32 GrScreenRefresh_t;
typedef FxI32 GrColorFormat_t;
typedef FxI32 GrLOD_t;
typedef FxI32 GrAspectRatio_t;
typedef FxI32 GrTextureFormat_t;
typedef FxI32 GrTextureClampMode_t;
typedef FxI32 GrTextureFilterMode_t;
typedef FxI32 GrMipMapMode_t;
typedef FxI32 GrTexTable_t;
typedef FxI32 GrTextureCombineFnc_t;
typedef FxI32 GrSstType;

/*-----------------------------------------------------------------------------
	Constants.
-----------------------------------------------------------------------------*/

#define GLIDE_NUM_TMU		2
#define MAX_NUM_SST			4
#define GR_FOG_TABLE_SIZE	64

#define GR_TMU0				0

#define GR_SSTTYPE_VOODOO	0
#define GR_SSTTYPE_SST96	1

#define GR_COMBINE_FUNCTION_ZERO							0x0
#define GR_COMBINE_FUNCTION_LOCAL							0x1
#define GR_COMBINE_FUNCTION_LOCAL_ALPHA						0x2
#define GR_COMBINE_FUNCTION_SCALE_OTHER						0x3
#define GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL			0x4
#define GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA		0x5
#define GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL			0x6
#define GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL	0x7

#define GR_COMBINE_FACTOR_ZERO				0x0
#define GR_COMBINE_FACTOR_LOCAL				0x1
#define GR_COMBINE_FACTOR_OTHER_ALPHA		0x2
#define GR_COMBINE_FACTOR_LOCAL_ALPHA		0x3
#define GR_COMBINE_FACTOR_ONE				0x8

#define GR_COMBINE_LOCAL_ITERATED			0x0
#define GR_COMBINE_LOCAL_CONSTANT			0x1

#define GR_COMBINE_OTHER_ITERATED			0x0
#define GR_COMBINE_OTHER_TEXTURE			0x1
#define GR_COMBINE_OTHER_CONSTANT			0x2

#define GR_BLEND_ZERO						0x0
#define GR_BLEND_SRC_ALPHA					0x1
#define GR_BLEND_SRC_COLOR					0x2
#define GR_BLEND_DST_COLOR					0x2
#define GR_BLEND_ONE						0x4
#define GR_BLEND_ONE_MINUS_SRC_ALPHA		0x5
#define GR_BLEND_ONE_MINUS_SRC_COLOR		0x6

#define GR_ALPHASOURCE_CC_ALPHA				0x0
#define GR_ALPHASOURCE_ITERATED_ALPHA		0x1
#define GR_ALPHASOURCE_TEXTURE_ALPHA		0x2

#define GR_COLORCOMBINE_ZERO				0x0
#define GR_COLORCOMBINE_CCRGB				0x1
#define GR_COLORCOMBINE_ITRGB				0x2
#define GR_COLORCOMBINE_DECAL_TEXTURE		0x4
#define GR_COLORCOMBINE_TEXTURE_TIMES_CCRGB	0x5

#define GR_CMP_NEVER		0x0
#define GR_CMP_LESS			0x1
#define GR_CMP_EQUAL		0x2
#define GR_CMP_LEQUAL		0x3
#define GR_CMP_GREATER		0x4
#define GR_CMP_NOTEQUAL		0x5
#define GR_CMP_GEQUAL		0x6
#define GR_CMP_ALWAYS		0x7

#define GR_DEPTHBUFFER_WBUFFER	0x2

#define GR_FOG_DISABLE		0x0
#define GR_FOG_WITH_TABLE	0x2

#define GR_HINT_STWHINT		0
#define GR_STWHINT_ST_DIFF_TMU1	0x10

#define GR_BUFFER_FRONTBUFFER	0x0

#define GR_LFB_READ_ONLY		0x00
#define GR_LFBWRITEMODE_ANY		0xFF
#define GR_ORIGIN_UPPER_LEFT	0x0

#define GR_COLORFORMAT_ABGR		0x1

#define GR_RESOLUTION_512x384	0x3
#define GR_RESOLUTION_640x480	0x7
#define GR_RESOLUTION_800x600	0x8
#define GR_RESOLUTION_1024x768	0xC
#define GR_RESOLUTION_1280x1024	0xD
#define GR_RESOLUTION_1600x1200	0xE

#define GR_REFRESH_60Hz			0x0
#define GR_REFRESH_70Hz			0x1
#define GR_REFRESH_72Hz			0x2
#define GR_REFRESH_75Hz			0x3
#define GR_REFRESH_80Hz			0x4
#define GR_REFRESH_90Hz			0x5
#define GR_REFRESH_100Hz		0x6
#define GR_REFRESH_85Hz			0x7
#define GR_REFRESH_120Hz		0x8

#define GR_LOD_256			0x0
#define GR_LOD_1			0x8

#define GR_ASPECT_1x1		0x3

#define GR_TEXFMT_P_8			0x5
#define GR_TEXFMT_RGB_565		0xA
#define GR_TEXFMT_ARGB_1555		0xB
#define GR_TEXFMT_ARGB_4444		0xC

#define GR_TEXTABLE_PALETTE		0x2

#define GR_MIPMAPLEVELMASK_BOTH	0x3

#define GR_TEXTURECLAMP_WRAP	0x0

#define GR_TEXTUREFILTER_POINT_SAMPLED	0x0
#define GR_TEXTUREFILTER_BILINEAR		0x1

#define GR_MIPMAP_NEAREST		0x1

#define GR_TEXTURECOMBINE_DECAL	0x1

/*-----------------------------------------------------------------------------
	Structures.
-----------------------------------------------------------------------------*/

// A vertex: screen position, colour, depth and, per texture unit, the
// texture coordinates divided by W.
typedef struct
{
	float sow, tow, oow;
} GrTmuVertex;

typedef struct
{
	float x, y, z;
	float r, g, b;
	float ooz;
	float a;
	float oow;
	GrTmuVertex tmuvtx[GLIDE_NUM_TMU];
} GrVertex;

// A texture's mipmap chain, as the texture functions take it.
typedef struct
{
	GrLOD_t				smallLod;
	GrLOD_t				largeLod;
	GrAspectRatio_t		aspectRatio;
	GrTextureFormat_t	format;
	void*				data;
} GrTexInfo;

// A locked frame buffer.
typedef struct
{
	int					size;
	void*				lfbPtr;
	FxU32				strideInBytes;
	GrLfbWriteMode_t	writeMode;
	GrOriginLocation_t	origin;
} GrLfbInfo_t;

// What grSstQueryHardware reports.
typedef struct
{
	int tmuRev;
	int tmuRam;
} GrTMUConfig_t;

typedef struct
{
	int				fbRam;
	int				fbiRev;
	int				nTexelfx;
	FxBool			sliDetect;
	GrTMUConfig_t	tmuConfig[GLIDE_NUM_TMU];
} GrVoodooConfig_t;

typedef struct
{
	int num_sst;
	struct
	{
		GrSstType			type;
		GrVoodooConfig_t	VoodooConfig;
	} SSTs[MAX_NUM_SST];
} GrHwConfiguration;

typedef void (*GrErrorCallbackFnc_t)( const char* string, FxBool fatal );

/*-----------------------------------------------------------------------------
	Functions.
-----------------------------------------------------------------------------*/

void	FX_CALL grAlphaBlendFunction( GrAlphaBlendFnc_t rgb_sf, GrAlphaBlendFnc_t rgb_df, GrAlphaBlendFnc_t alpha_sf, GrAlphaBlendFnc_t alpha_df );
void	FX_CALL grAlphaCombine( GrCombineFunction_t function, GrCombineFactor_t factor, GrCombineLocal_t local, GrCombineOther_t other, FxBool invert );
void	FX_CALL grAlphaTestFunction( GrCmpFnc_t function );
void	FX_CALL grAlphaTestReferenceValue( GrAlpha_t value );
void	FX_CALL grBufferClear( GrColor_t color, GrAlpha_t alpha, FxU16 depth );
int		FX_CALL grBufferNumPending( void );
void	FX_CALL grBufferSwap( int swap_interval );
void	FX_CALL grChromakeyMode( GrChromakeyMode_t mode );
void	FX_CALL grChromakeyValue( GrColor_t value );
void	FX_CALL grColorCombine( GrCombineFunction_t function, GrCombineFactor_t factor, GrCombineLocal_t local, GrCombineOther_t other, FxBool invert );
void	FX_CALL grColorMask( FxBool rgb, FxBool a );
void	FX_CALL grConstantColorValue( GrColor_t value );
void	FX_CALL grDepthBiasLevel( FxI16 level );
void	FX_CALL grDepthBufferFunction( GrCmpFnc_t function );
void	FX_CALL grDepthBufferMode( GrDepthBufferMode_t mode );
void	FX_CALL grDepthMask( FxBool mask );
void	FX_CALL grDitherMode( GrDitherMode_t mode );
void	FX_CALL grDrawLine( const GrVertex* v1, const GrVertex* v2 );
void	FX_CALL grDrawPlanarPolygonVertexList( int nverts, const GrVertex vlist[] );
void	FX_CALL grDrawPolygonVertexList( int nverts, const GrVertex vlist[] );
void	FX_CALL grErrorSetCallback( GrErrorCallbackFnc_t fnc );
void	FX_CALL grFogColorValue( GrColor_t fogcolor );
void	FX_CALL grFogMode( GrFogMode_t mode );
void	FX_CALL grFogTable( const GrFog_t ft[GR_FOG_TABLE_SIZE] );
float	FX_CALL guFogTableIndexToW( int i );
void	FX_CALL grGammaCorrectionValue( float value );
void	FX_CALL grGlideGetVersion( char version[80] );
void	FX_CALL grGlideInit( void );
void	FX_CALL grGlideShutdown( void );
void	FX_CALL grHints( GrHint_t hintType, FxU32 hintMask );
FxBool	FX_CALL grLfbLock( GrLock_t type, GrBuffer_t buffer, GrLfbWriteMode_t writeMode, GrOriginLocation_t origin, FxBool pixelPipeline, GrLfbInfo_t* info );
FxBool	FX_CALL grLfbReadRegion( GrBuffer_t src_buffer, FxU32 src_x, FxU32 src_y, FxU32 src_width, FxU32 src_height, FxU32 dst_stride, void* dst_data );
FxBool	FX_CALL grLfbUnlock( GrLock_t type, GrBuffer_t buffer );
FxBool	FX_CALL grSstQueryBoards( GrHwConfiguration* hwConfig );
FxBool	FX_CALL grSstQueryHardware( GrHwConfiguration* hwConfig );
FxU32	FX_CALL grSstScreenHeight( void );
FxU32	FX_CALL grSstScreenWidth( void );
void	FX_CALL grSstSelect( int which_sst );
void	FX_CALL grSstWinClose( void );
FxBool	FX_CALL grSstWinOpen( FxU32 hWnd, GrScreenResolution_t screen_resolution, GrScreenRefresh_t refresh_rate, GrColorFormat_t color_format, GrOriginLocation_t origin_location, int nColBuffers, int nAuxBuffers );
FxU32	FX_CALL grTexCalcMemRequired( GrLOD_t smallLod, GrLOD_t largeLod, GrAspectRatio_t aspect, GrTextureFormat_t fmt );
void	FX_CALL grTexClampMode( GrChipID_t tmu, GrTextureClampMode_t s_clampmode, GrTextureClampMode_t t_clampmode );
void	FX_CALL grTexCombine( GrChipID_t tmu, GrCombineFunction_t rgb_function, GrCombineFactor_t rgb_factor, GrCombineFunction_t alpha_function, GrCombineFactor_t alpha_factor, FxBool rgb_invert, FxBool alpha_invert );
void	FX_CALL grTexDownloadMipMapLevel( GrChipID_t tmu, FxU32 startAddress, GrLOD_t thisLod, GrLOD_t largeLod, GrAspectRatio_t aspectRatio, GrTextureFormat_t format, FxU32 evenOdd, void* data );
void	FX_CALL grTexDownloadMipMapLevelPartial( GrChipID_t tmu, FxU32 startAddress, GrLOD_t thisLod, GrLOD_t largeLod, GrAspectRatio_t aspectRatio, GrTextureFormat_t format, FxU32 evenOdd, void* data, int start, int end );
void	FX_CALL grTexDownloadTable( GrChipID_t tmu, GrTexTable_t type, void* data );
void	FX_CALL grTexFilterMode( GrChipID_t tmu, GrTextureFilterMode_t minfilter_mode, GrTextureFilterMode_t magfilter_mode );
void	FX_CALL grTexLodBiasValue( GrChipID_t tmu, float bias );
FxU32	FX_CALL grTexMaxAddress( GrChipID_t tmu );
FxU32	FX_CALL grTexMinAddress( GrChipID_t tmu );
void	FX_CALL grTexMipMapMode( GrChipID_t tmu, GrMipMapMode_t mode, FxBool lodBlend );
void	FX_CALL grTexSource( GrChipID_t tmu, FxU32 startAddress, FxU32 evenOdd, GrTexInfo* info );
void	FX_CALL guAlphaSource( GrAlphaSource_t mode );
void	FX_CALL guColorCombineFunction( GrColorCombineFnc_t fnc );
void	FX_CALL guTexCombineFunction( GrChipID_t tmu, GrTextureCombineFnc_t fnc );

#ifdef __cplusplus
}
#endif

#endif // _GLIDE_H_

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
