/*=============================================================================
	MeTaL.h: the parts of S3's MeTaL API that MeTaLDrv uses.

	MeTaLDrv was built against S3's MeTaL SDK, which is not part of this
	tree. metal.dll exports a single function, mtlOpen, which hands out an
	interface object; everything else is a call through that object's
	table, made with the C calling convention and the object pushed first.
	This header declares the table as far as the driver uses it: the slots
	come from the driver's calls, the names and the constants are ours
	(only mtlCreatePalette, mtlUpdateTexture, mtlSwapBuffers and
	MTL_PAL_RGB565 appear in the driver's strings).
=============================================================================*/

#ifndef _METAL_H_
#define _METAL_H_

/*-----------------------------------------------------------------------------
	Constants.
-----------------------------------------------------------------------------*/

// Render states (mtlSetState).
enum
{
	MTL_STATE_FILTER			= 0x04,	// Texture filter: 1 bilinear, 3 trilinear, 0 point.
	MTL_STATE_MIPMAP			= 0x05,	// Whether to use the mipmaps.
	MTL_STATE_DITHER			= 0x09,
	MTL_STATE_TEXTURE_ENABLE	= 0x0A,
	MTL_STATE_PALETTE			= 0x0B,	// The palette handle of the texture.
	MTL_STATE_TEXTURE			= 0x0C,	// The texture handle.
	MTL_STATE_ALPHATEST_ENABLE	= 0x11,
	MTL_STATE_SRCBLEND			= 0x12,
	MTL_STATE_DSTBLEND			= 0x13,
	MTL_STATE_ALPHAFUNC			= 0x14,
	MTL_STATE_BLEND_ENABLE		= 0x15,
	MTL_STATE_ALPHAREF			= 0x16,
	MTL_STATE_FOGCOLOR			= 0x17,
	MTL_STATE_SPECULAR			= 0x1A,
	MTL_STATE_FOG_ENABLE		= 0x19,
	MTL_STATE_TEXTUREBLEND		= 0x1D,
	MTL_STATE_ZFUNC				= 0x25,
	MTL_STATE_ZWRITE			= 0x26,
	MTL_STATE_ZENABLE			= 0x27,
	MTL_STATE_COLORMASK			= 0x24,
	MTL_STATE_ALPHABLEND		= 0x29,
	MTL_STATE_CULL				= 0x31,
	MTL_STATE_PERSPECTIVE		= 0x43,
	MTL_STATE_TEXTURE_UNIT		= 0x45,	// The unit the texture states apply to.
	MTL_STATE_COMBINE			= 0x46,	// A texture combine block (MTL_COMBINE*).
	MTL_STATE_SECOND_FOG		= 0x54,
	MTL_STATE_FOG_START			= 0x59,
	MTL_STATE_FOG_END			= 0x5A,
	MTL_STATE_VERTEX_FORMAT		= 0x109,
};

// Information (mtlGetInfo).
enum
{
	MTL_INFO_SURFACE			= 0x104,	// The front buffer, an IDirectDrawSurface.
	MTL_INFO_CHIP				= 0x10A,
	MTL_INFO_VIDEO_MEMORY		= 0x10B,
};

// Chips.
enum
{
	MTL_CHIP_MS1				= 0x8A22,
	MTL_CHIP_GX4				= 0x9102,
};

// Palette types.
enum
{
	MTL_PAL_RGB565				= 0,
	MTL_PAL_ARGB1555			= 1,
};

// Texture formats.
enum
{
	MTL_TEX_DXT1				= 0,
	MTL_TEX_P8					= 1,
	MTL_TEX_ARGB8888			= 2,
	MTL_TEX_ARGB4444			= 3,
};

// Primitive types.
enum
{
	MTL_PRIM_TRIANGLEFAN		= 2,
};

/*-----------------------------------------------------------------------------
	Structures.
-----------------------------------------------------------------------------*/

// A gamma ramp, or factors to build one with.
struct MTLGAMMA
{
	DWORD	Flags;
	BYTE*	Ramp;
	FLOAT	Red, Green, Blue;
};

// A ramp alone; the same size as MTLGAMMA, with the ramp first.
struct MTLRAMP
{
	BYTE*	Ramp;
	DWORD	Flags;
	FLOAT	Unused[3];
};

// A texture combine block.
struct MTLCOMBINE
{
	DWORD	Values[12];
};

/*-----------------------------------------------------------------------------
	The interface.
-----------------------------------------------------------------------------*/

class MTL
{
public:
	virtual INT __cdecl mtlClose()=0;
	virtual INT __cdecl mtlReserved04()=0;
	virtual INT __cdecl mtlReserved08()=0;
	virtual INT __cdecl mtlReserved0C()=0;
	virtual INT __cdecl mtlReserved10()=0;
	virtual INT __cdecl mtlSetDisplayMode( void* Window, INT Mode )=0;
	virtual INT __cdecl mtlReserved18()=0;
	virtual INT __cdecl mtlSetBuffers( DWORD Flags )=0;
	virtual INT __cdecl mtlSetVSync( INT Enable )=0;
	virtual INT __cdecl mtlSwapBuffers()=0;
	virtual INT __cdecl mtlReserved28()=0;
	virtual INT __cdecl mtlClear( DWORD Flags )=0;
	virtual INT __cdecl mtlRestoreDisplayMode()=0;
	virtual INT __cdecl mtlReserved34()=0;
	virtual INT __cdecl mtlReserved38()=0;
	virtual INT __cdecl mtlReserved3C()=0;
	virtual INT __cdecl mtlReserved40()=0;
	virtual INT __cdecl mtlCreatePalette( INT Type, INT Count, DWORD* Handle )=0;
	virtual INT __cdecl mtlReserved48()=0;
	virtual INT __cdecl mtlUpdatePalette( DWORD Handle, INT First, INT Count, void* Data )=0;
	virtual INT __cdecl mtlDestroyPalette( DWORD Handle )=0;
	virtual INT __cdecl mtlCreateTexture( DWORD Format, INT USize, INT Pitch, INT VSize, INT Levels, DWORD Flags, INT Unused, DWORD* Handle )=0;
	virtual INT __cdecl mtlReserved58()=0;
	virtual INT __cdecl mtlUpdateTexture( DWORD Handle, DWORD Flags, INT X, INT Y, INT USize, INT Pitch, INT VSize, INT Level, INT Levels, void* Data )=0;
	virtual INT __cdecl mtlReserved60()=0;
	virtual INT __cdecl mtlReserved64()=0;
	virtual INT __cdecl mtlDestroyTexture( DWORD Handle )=0;
	virtual INT __cdecl mtlBeginScene()=0;
	virtual INT __cdecl mtlEndScene()=0;
	virtual INT __cdecl mtlDrawPrimitive( INT Type, INT Count, void* Verts )=0;
	virtual INT __cdecl mtlReserved78()=0;
	virtual INT __cdecl mtlReserved7C()=0;
	virtual INT __cdecl mtlReserved80()=0;
	virtual INT __cdecl mtlSetState( DWORD State, DWORD Value )=0;
	virtual INT __cdecl mtlReserved88()=0;
	virtual INT __cdecl mtlGetInfo( DWORD Info, void* Result )=0;
	virtual INT __cdecl mtlReserved90()=0;
	virtual INT __cdecl mtlReserved94()=0;
	virtual INT __cdecl mtlReserved98()=0;
	virtual INT __cdecl mtlReserved9C()=0;
	virtual INT __cdecl mtlReservedA0()=0;
	virtual INT __cdecl mtlReservedA4()=0;
	virtual INT __cdecl mtlSetGamma( void* Gamma )=0;
};

// Opens the device.
extern "C" INT __cdecl mtlOpen( INT Device, MTL** Result );

#endif
/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
