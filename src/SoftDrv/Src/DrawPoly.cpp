/*===========================================================================
	DrawPoly.cpp: Gouraud-shaded, texture-mapped triangles (meshes and
	other polygons drawn with DrawGouraudPolygon).
=============================================================================*/

#include "SoftDrvPrivate.h"
#include <stdlib.h>

#include <float.h>

#define NUDE 0

#pragma warning( disable : 4799 )






static FTransTexture* Point0;
static FTransTexture* Point1;
static FTransTexture* Point2;

static struct FTexSetup
{
	FLOAT U, V,  R, G, B, XAdjust;
	DWORD X, EndX;
} Setup[MaximumYScreenSize];


static FMMX* MMXColors;
static SavedEBP,SavedESP;

static FMMX TriDeltaLight;
static FMMX TriDeltaFog;

static FLOAT* FloatPalBase;

// The Collective's blend style: polygons mixed with the screen by the ratio
// SetBlendRatio sets (the flag Unreal used for cloud waves).
#define PF_Blended 0x00020000

// The blend ratio for translucent polygons (SetBlendRatio), and its MMX
// multipliers for the polygon and for the screen.
static FLOAT GBlendRatio;
static FMMX MMXBlend;
static FMMX MMXInvBlend;




struct TriVertexType
{
	FVector Fog,Light;
	INT YFloor;
	INT Reserved;
};

static TriVertexType TriVertex[3];




static struct FPolyCSetup
{
	FMMX 		UV, DUV;
	FRainbowPtr Ptr;
	BYTE*       TexBase;

	FLOAT		R, G, B, DR, DG, DB, FlashR, FlashG, FlashB;
	INT         X0, X1;
	DWORD		MaskUV;
	DWORD       UBits;
} GPolyC;





struct FMMXEdgeSetup
{
	FMMX		UV,DUV;
	FMMX        LightRGB,DeltaLightRGB;
	FMMX        FogRGB,  DeltaFogRGB;
	INT         StartX,DeltaX;
	INT         StartY,EndY;
	DWORD       SideIndicator;
};




struct FMMXPolyCSetup
{
	FMMX		UV,LightRGB,FogRGB;
	INT         StartX,EndX;
}MMXSetup[MaximumYScreenSize];






static UBOOL GDontMaskThePolygon=0;
static UBOOL GTranslucent=0;
static UBOOL GModulated=0;
static UBOOL GMasked=0;


// Non-MMX span filler, 15-bit screen, normal.
// FUNCTION: SOFTDRV 0x10D08DA0
static void PentiumPolyC15Normal()
{
	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;

	do
	{
		DWORD R,G,B;
		DWORD UV    = ((DWORD)(GPolyC.UV.Q >> 32)) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

			*(FLOAT*)&R	= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			*Dest       = (R & 0x7c00) + (G & 0x03e0) + B;

		GPolyC.UV.Q += GPolyC.DUV.Q;
		GPolyC.R	+= GPolyC.DR;
		GPolyC.G	+= GPolyC.DG;
		GPolyC.B	+= GPolyC.DB;
	} while( ++Dest < End );
}


// Non-MMX span filler, 15-bit screen, translucent.
// FUNCTION: SOFTDRV 0x10D08F00
static void PentiumPolyC15Translucent()
{
	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;
	do
	{
		DWORD R,G,B;
		DWORD UV    = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];
		if( I )
		{
			DWORD SampleDest = (*Dest & (0xFFFF - 0x08420 ));
			*(FLOAT*)&R	= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			DWORD AddColor   =  (R & 0x7800) +  (G & 0x03C0) + B ;


			DWORD OvResult = ( SampleDest + AddColor);
			DWORD OvMask = OvResult & 0x08420;
			if (OvMask)
			{
				OvResult |= (OvMask - (OvMask >> 5));
			}
			*Dest = OvResult;




		}

		GPolyC.UV.Q += GPolyC.DUV.Q;
		GPolyC.R	+= GPolyC.DR;
		GPolyC.G	+= GPolyC.DG;
		GPolyC.B	+= GPolyC.DB;

	} while( ++Dest < End );
}


// Non-MMX span filler, 15-bit screen, masked.
// FUNCTION: SOFTDRV 0x10D09080
static void PentiumPolyC15Masked()
{
	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;

	do
	{
		DWORD R,G,B;
		DWORD UV    = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];
		if( I )
		{
			*(FLOAT*)&R	= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			*Dest       = (R & 0x7C00) + (G & 0x03e0) + B;
		}

		GPolyC.UV.Q  += GPolyC.DUV.Q;
		GPolyC.R   += GPolyC.DR;
		GPolyC.G   += GPolyC.DG;
		GPolyC.B   += GPolyC.DB;
	} while( ++Dest < End );
}


// Non-MMX span filler, 15-bit screen, modulated.
// FUNCTION: SOFTDRV 0x10D091F0
static void PentiumPolyC15Modulated()
{
	guardSlow(PentiumPolyC15Modulated);

	_WORD *Dest, *End;

	Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;

	do
	{
		DWORD UV = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I  = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		DWORD R = Min( appRound ( (FLOAT)( (*Dest ) & 0x7C00 ) * FloatPalBase[I*4+0] * (1.0f/(1<<(4+10)))  ), 0x7C00);
		DWORD G = Min( appRound ( (FLOAT)( (*Dest ) & 0x03e0 ) * FloatPalBase[I*4+1] * (1.0f/(1<<(4+ 5)))  ), 0x03e0);
		DWORD B = Min( appRound ( (FLOAT)( (*Dest ) & 0x001f ) * FloatPalBase[I*4+2] * (1.0f/(1<<(4+ 0)))  ), 0x001f);
		*Dest = ( (R & 0x7C00) + (G & 0x3E0) + (B & 0x001F) );

		GPolyC.UV.Q += GPolyC.DUV.Q;

	} while( ++Dest < End );
	unguardSlow;
}


// Non-MMX span filler, 16-bit screen, normal.
// FUNCTION: SOFTDRV 0x10D09380
static void PentiumPolyC16Normal()
{
	guardSlow(PentiumPolyC16Normal);

	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;
	do
	{
		DWORD R,G,B;
		DWORD UV     = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I      = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		*(FLOAT*)&R	 = FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
		*(FLOAT*)&G  = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
		*(FLOAT*)&B	 = FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
		*Dest        = (R&0xF800) + (G&0x07E0) + B;

		GPolyC.UV.Q  += GPolyC.DUV.Q;
		GPolyC.R	 += GPolyC.DR;
		GPolyC.G	 += GPolyC.DG;
		GPolyC.B	 += GPolyC.DB;
	} while( ++Dest < End );

	unguardSlow;
}


// Non-MMX span filler, 16-bit screen, modulated.
// FUNCTION: SOFTDRV 0x10D094E0
static void PentiumPolyC16Modulated()
{
	guardSlow(PentiumPolyC16Modulated);

	_WORD *Dest, *End;

	Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;

	do
	{
		DWORD UV = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I  = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		DWORD R = Min( appRound ( (FLOAT)( (*Dest ) & 0xF800 ) * FloatPalBase[I*4+0] * (1.0f/(1<<(4+11)))  ), 0xF800);
		DWORD G = Min( appRound ( (FLOAT)( (*Dest ) & 0x07C0 ) * FloatPalBase[I*4+1] * (1.0f/(1<<(5+ 5)))  ), 0x07C0);
		DWORD B = Min( appRound ( (FLOAT)( (*Dest ) & 0x001F ) * FloatPalBase[I*4+2] * (1.0f/(1<<(4+ 0)))  ), 0x001f);
		*Dest = ( (R & 0xF800) + (G & 0x7E0) + (B & 0x001F) );

		GPolyC.UV.Q += GPolyC.DUV.Q;

	} while( ++Dest < End );
	unguardSlow;
}



// Non-MMX span filler, 16-bit screen, translucent.
// FUNCTION: SOFTDRV 0x10D09670
static void PentiumPolyC16Translucent()
{
	guardSlow(PentiumPolyC16Translucent);

	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;
	do
	{
		DWORD R,G,B;
		DWORD UV    = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		if( I )
		{
			DWORD SampleDest = (*Dest & (0x0001FFFF - 0x010820 ));
			*(FLOAT*)&R	= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			DWORD AddColor   =  (R & 0xF000) +  (G & 0x07C0) + B ;


			DWORD OvResult = ( SampleDest + AddColor);
			DWORD OvMask = OvResult & 0x10820;
			if (OvMask)
			{
				OvResult |= (OvMask - (OvMask >> 5));
			}
			*Dest = OvResult;




		}

		GPolyC.UV.Q += GPolyC.DUV.Q;
		GPolyC.R	+= GPolyC.DR;
		GPolyC.G	+= GPolyC.DG;
		GPolyC.B	+= GPolyC.DB;

	} while( ++Dest < End );

	unguardSlow;
}


// Non-MMX span filler, 16-bit screen, masked.
// FUNCTION: SOFTDRV 0x10D097F0
static void PentiumPolyC16Masked()
{
	guardSlow(PentiumPolyC16Masked);

	_WORD* Dest = GPolyC.Ptr.PtrWORD + GPolyC.X0;
	_WORD* End  = GPolyC.Ptr.PtrWORD + GPolyC.X1;

	do
	{
		DWORD R,G,B;
		DWORD UV    = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];
		if( I )
		{
			*(FLOAT*)&R	= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G = FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			*Dest       = (R & 0xF800) + (G & 0x07E0) + B;
		}
		GPolyC.UV.Q  += GPolyC.DUV.Q;
		GPolyC.R   += GPolyC.DR;
		GPolyC.G   += GPolyC.DG;
		GPolyC.B   += GPolyC.DB;
	} while( ++Dest < End );

	unguardSlow;
}




// Non-MMX span filler, 32-bit screen, normal.
// FUNCTION: SOFTDRV 0x10D09960
static void PentiumPolyC32Normal()
{
	guardSlow(PentiumPolyC32Normal);

	static DWORD R,G,B,*Dest, *End;

	Dest = GPolyC.Ptr.PtrDWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrDWORD + GPolyC.X1;


#if NUDE






	 static FLOAT TestTexelR = 255.0f;
	 static FLOAT TestTexelG = 255.0f;
	 static FLOAT TestTexelB = 255.0f;





	 static FLOAT Test0TexelR = 255.0f;
	 static FLOAT Test0TexelG = 255.0f;
	 static FLOAT Test0TexelB = 255.0f;

#endif


#if (0)
	__asm
	{
		mov [SavedEBP], ebp

		mov ebx, DWORD PTR [GPolyC.UV+0]
		mov esi, DWORD PTR [GPolyC.UV+4]

		mov edx, [FloatPalBase]
		mov ebp, [GPolyC.TexBase]


		fld [GPolyC.R]
		fld [GPolyC.G]
		fld [GPolyC.B]


		mov eax, [GPolyC.MaskUV]
		mov ecx, [GPolyC.UBits]
		and eax, esi

		rol eax, cl
		xor ecx,ecx

		add ebx, DWORD PTR [GPolyC.DUV+0]
		adc esi, DWORD PTR [GPolyC.DUV+4]

		mov		cl, [ebp + eax]
		mov		edi, [Dest]
		add		ecx,ecx

#if NUDE
		fld DWORD PTR Test0TexelR
		fmul st,st(3)
		fld DWORD PTR Test0TexelG
		fmul st,st(3)
		fld DWORD PTR Test0TexelB
		fmul st,st(3)
#else
		fld DWORD PTR [edx + ecx*8 + 0]
		fmul st,st(3)
		fld DWORD PTR [edx + ecx*8 + 4]
		fmul st,st(3)
		fld DWORD PTR [edx + ecx*8 + 8]
		fmul st,st(3)
#endif


		fxch st(2)
		fadd dword ptr [GPolyC.FlashR]
		fxch st(1)
		fadd dword ptr [GPolyC.FlashG]
		fxch st(2)
		fadd dword ptr [GPolyC.FlashB]
		fxch st(1)

		fstp [R]
		add edi,4
		fstp [B]
		fstp [G]

		cmp edi, [End]
		jge OverTexLoop




	TexLoop:

		xor  eax,eax
		mov  al, BYTE PTR [R]
		mov  cl, BYTE PTR [G]
		shl  eax,8
		add  eax,ecx
		mov  cl, BYTE PTR [B]
		shl  eax,8
		add  eax,ecx
		mov  dword ptr [edi-4], eax

		mov eax, [GPolyC.MaskUV]
		mov ecx, [GPolyC.UBits]
		and eax, esi

		rol eax, cl
		xor ecx, ecx

		add ebx, DWORD PTR [GPolyC.DUV+0]
		adc esi, DWORD PTR [GPolyC.DUV+4]

		mov cl, [ebp + eax]
		add ecx,ecx


		fxch st(1)

		fadd DWORD PTR [GPolyC.DG]
		fxch st(1)
		fadd DWORD PTR [GPolyC.DB]
		fxch st(2)
		fadd DWORD PTR [GPolyC.DR]
		fxch st(2)


#if NUDE
		fld DWORD PTR TestTexelR
		fmul st,st(3)
		fld DWORD PTR TestTexelG
		fmul st,st(3)
		fld DWORD PTR TestTexelB
		fmul st,st(3)
#else
		fld DWORD PTR [edx + ecx*8 + 0]
		fmul st,st(3)
		fld DWORD PTR [edx + ecx*8 + 4]
		fmul st,st(3)
		fld DWORD PTR [edx + ecx*8 + 8]
		fmul st,st(3)
#endif


		fxch st(2)
		fadd dword ptr [GPolyC.FlashR]
		fxch st(1)
		fadd dword ptr [GPolyC.FlashG]
		fxch st(2)
		fadd dword ptr [GPolyC.FlashB]
		fxch st(1)

		fstp [R]
		fstp [B]
		fstp [G]

		add edi,4
		cmp edi,[End]
		jl  TexLoop

	OverTexLoop:





		xor eax,eax

		mov  al, BYTE PTR [R]
		mov  cl, BYTE PTR [G]
		shl  eax,8
		add  eax,ecx
		mov  cl, BYTE PTR [B]
		shl  eax,8
		add  eax,ecx
		mov  dword ptr [edi-4], eax

		mov ebp, [SavedEBP]
		fcomp
		fcompp

	}
#else
		do
		{
			DWORD UV	= (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
			DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

			*(FLOAT*)&R			= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G			= FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B			= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;

			*Dest = ((R&0xff)<<16)  + ((G&0xff)<<8) + (B&0xff);

			GPolyC.UV.Q        += GPolyC.DUV.Q;
			GPolyC.R           += GPolyC.DR;
			GPolyC.G           += GPolyC.DG;
			GPolyC.B           += GPolyC.DB;

		} while( ++Dest < End );
#endif

	unguardSlow;
}





// Non-MMX span filler, 32-bit screen, masked.
// FUNCTION: SOFTDRV 0x10D09AE0
static void PentiumPolyC32Masked()
{
	guardSlow(PentiumPolyC32Masked);
	static DWORD *Dest, *End, R, G, B;

	Dest = GPolyC.Ptr.PtrDWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrDWORD + GPolyC.X1;

	do
	{
		DWORD UV    = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I     = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		if (I)
		{
			*(FLOAT*)&R			= FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G			= FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B			= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			*Dest = ((R&0xff)<<16) + ((G&0xff)<<8) + (B&0xff);
		}

		GPolyC.UV.Q          += GPolyC.DUV.Q;
		GPolyC.R           += GPolyC.DR;
		GPolyC.G           += GPolyC.DG;
		GPolyC.B           += GPolyC.DB;

	} while( ++Dest < End );
	unguardSlow;
}



// Non-MMX span filler, 32-bit screen, translucent.
// FUNCTION: SOFTDRV 0x10D09C60
static void PentiumPolyC32Translucent()
{
	guardSlow(PentiumPolyC32Translucent);
	DWORD *Dest, *End, R, G, B;

	Dest = GPolyC.Ptr.PtrDWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrDWORD + GPolyC.X1;

	do
	{
		DWORD UV = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I  = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];
		if (I)
		{
			*(FLOAT*)&R = FloatPalBase[I*4+0] * GPolyC.R + GPolyC.FlashR;
			*(FLOAT*)&G	= FloatPalBase[I*4+1] * GPolyC.G + GPolyC.FlashG;
			*(FLOAT*)&B	= FloatPalBase[I*4+2] * GPolyC.B + GPolyC.FlashB;
			DWORD D = (*Dest & 0x00fefefe) + ( ((R&0xfe)<<16) + ((G&0xfe)<<8) + (B&0xfe) );
			DWORD M = D;
			if( (M = (D & 0x1010100))!=0 )
				D |= (M-(M>>7));
			*Dest = D;
		}

		GPolyC.UV.Q += GPolyC.DUV.Q;
		GPolyC.R  += GPolyC.DR;
		GPolyC.G  += GPolyC.DG;
		GPolyC.B  += GPolyC.DB;

	} while( ++Dest < End );
	unguardSlow;
}




// Non-MMX span filler, 32-bit screen, modulated.
// FUNCTION: SOFTDRV 0x10D09DF0
static void PentiumPolyC32Modulated()
{
	guardSlow(PentiumPolyC32Modulated);
	DWORD *Dest, *End;

	Dest = GPolyC.Ptr.PtrDWORD + GPolyC.X0;
	End  = GPolyC.Ptr.PtrDWORD + GPolyC.X1;

	do
	{
		DWORD UV = (GPolyC.UV.Q >> 32) & GPolyC.MaskUV;
		DWORD I  = GPolyC.TexBase[ _rotl (UV, GPolyC.UBits) ];

		DWORD R = Min<FLOAT>(appRound ((FLOAT)( (*Dest ) & 0xff0000 ) * FloatPalBase[I*4+0]* (1.0/128.0)),255<<16);
		DWORD G = Min<FLOAT>(appRound ((FLOAT)( (*Dest ) & 0x00ff00 ) * FloatPalBase[I*4+1]* (1.0/128.0)),255<< 8);
		DWORD B = Min<FLOAT>(appRound ((FLOAT)( (*Dest ) & 0x0000ff ) * FloatPalBase[I*4+2]* (1.0/128.0)),255<< 0);
		*Dest = ( (R & 0xff0000) + (G & 0xff00) + B);

		GPolyC.UV.Q += GPolyC.DUV.Q;

	} while( ++Dest < End );
	unguardSlow;
}







inline void USoftwareRenderDevice::InnerGouraudMMX32(DWORD PolyFlags, INT MinY, INT MaxY, FSceneNode* Frame,FMipmapBase* Mip,FSpanBuffer* SpanBuffer)
{

#if ASM

	static  BYTE*	TexBase;
	static  FMMX*	PalBase;
	static  FMMX	MMXCoMask,MMXCoShift;
	static  FRainbowPtr  Screen;

	Screen.PtrBYTE  = Frame->Screen(0,MinY);
	TexBase			= Mip->DataPtr;

	MMXCoMask.DL	= 0x3FFFFFFF >> (30- (Mip->UBits + Mip->VBits ));
	MMXCoShift.DL	= 32 - Mip->UBits;
	MMXCoShift.DH   = 0;

	FMMXPolyCSetup* Set  = MMXSetup + MinY;
	FSpan** Index   = SpanBuffer->Index + MinY - SpanBuffer->StartY;

	if ( !(PolyFlags & (PF_Masked|PF_Translucent|PF_Modulated|PF_Blended)) )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOn1:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec		esi
							jnz PrestepOn1

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{





						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx


						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							movq		mm0,mm4
							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0
							mov			ebp,[SavedEBP]
							movd		[edi+esi*4], mm0
						jmp EndRender


						align 16
						MoreThanOne:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8:
							psllq		mm1, 12
							paddw		mm4, mm5

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0

							movd        ecx,mm1
							movq        mm1,mm7

							movd		[edi+esi*4-4], mm0
							movq        mm0,mm4

							mov         al,byte ptr [ebx+ecx]

							jb			ReloopInnerRender8


						pmulhw		mm0, qword ptr [ebp+eax*8]
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0
						mov			ebp,[SavedEBP]
						movd		[edi+esi*4], mm0
						EndRender:
					}
				}
			}
		}
	}

	else if (  PolyFlags & PF_Translucent)
	{
	for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB

							PrestepOn3:
								paddd   mm7,mm6
								paddw   mm4,mm5
								dec esi
							jnz PrestepOn3

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{






						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq    mm3,[MMXCoShift]
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,mm3

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne3



							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							movq		mm0,mm4
							test        eax,eax
							jz          EndRender3

							pmulhw		mm0, qword ptr [ebp+eax*8]
							psraw       mm0,5
							packuswb    mm0,mm0

							movd        mm1,[edi+esi*4]
							paddusb     mm0,mm1
							movd		[edi+esi*4], mm0
						jmp EndRender3


						align 16
						MoreThanOne3:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender83:
							psllq		mm1, 12
							test        eax,eax

							punpckhdq   mm1, mm1
							jz          SkipMaskedPixel3

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							psrlq       mm1,mm3
							cmp			esi, edx

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							movd        mm2,[edi+esi*4-4]
							packuswb    mm0,mm0

							movd        ecx,mm1
							paddusb     mm0,mm2

							paddw		mm4, mm5
							movq        mm1,mm7

							movd		[edi+esi*4-4], mm0
							movq        mm0,mm4

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender83


						LeadOut3:
						test        eax,eax
						jz          EndRender3

						pmulhw		mm0, qword ptr [ebp+eax*8]
						psraw       mm0,5
						packuswb    mm0,mm0

						movd        mm1,[edi+esi*4]
						paddusb     mm0,mm1
						movd		[edi+esi*4], mm0
						jmp			EndRender3

						align 16
						SkipMaskedPixel3:

							paddw		mm4, mm5
							add			esi,1

							psrlq       mm1, mm3
							paddd       mm7, mm6

							pand        mm1,[MMXCoMask]
							movq        mm0,mm4

							movd        ecx,mm1
							movq        mm1,mm7

							cmp			esi, edx
							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender83
						jmp LeadOut3

						align 16
						EndRender3:
						mov			ebp,[SavedEBP]
					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Blended )
	{
		// Lit texels mixed with the screen by the blend ratio (SetBlendRatio).
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB

							PrestepOnB:
								paddd   mm7,mm6
								paddw   mm4,mm5
								dec		esi
							jnz PrestepOnB

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}

				if( SpanX1 > SpanX0 )
				{
					__asm{
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneB

							xor         eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							pmulhw      mm0, qword ptr [ebp+eax*8]
							psraw       mm0,5
							packuswb    mm0,mm0
							mov			ebp,[SavedEBP]
							movd		mm2,[edi+esi*4]
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movd		[edi+esi*4],mm0
						jmp EndRenderB

						align 16
						MoreThanOneB:
							xor         eax,eax
							movq        mm1,mm7
							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8B:
							psllq		mm1,12
							paddw		mm4,mm5
							pmulhw      mm0, qword ptr [ebp+eax*8]
							paddd       mm7,mm6
							xor         eax,eax
							add			esi,1
							punpckhdq   mm1,mm1
							cmp			esi,edx
							psrlq       mm1,[MMXCoShift]
							pand        mm1,[MMXCoMask]
							psraw       mm0,5
							packuswb    mm0,mm0
							movd        ecx,mm1
							movq        mm1,mm7
							movd		mm2,[edi+esi*4-4]
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movd		[edi+esi*4-4],mm0
							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]
							jb			ReloopInnerRender8B

							pmulhw      mm0, qword ptr [ebp+eax*8]
							psraw       mm0,5
							packuswb    mm0,mm0
							mov			ebp,[SavedEBP]
							movd		mm2,[edi+esi*4]
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movd		[edi+esi*4],mm0
						EndRenderB:
					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Modulated )
	{


		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx


							PrestepOn4:
								paddd   mm7,mm6

								dec esi
							jnz PrestepOn4

							movq	[eax]FMMXPolyCSetup.UV,mm7

						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{






						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]


						movq    mm1,mm7
						movq    mm3,[MMXCoShift]
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,mm3

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne4


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							test        eax,eax
							movq		mm0, qword ptr [ebp+eax*8]
							jz          EndRender4

								psubw       mm1, mm1
								punpcklbw   mm1, [edi+esi*4]
								psrlw       mm1,1
								pmulhw      mm0, mm1
								psrlw       mm0,5
								packuswb    mm0, mm0
								movd		[edi+esi*4], mm0

						jmp EndRender4


						align 16
						MoreThanOne4:

							xor         eax, eax
							movq        mm1,mm7


							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender84:
							psllq		mm1, 12






							movq		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							add esi,1
							punpckhdq   mm1, mm1

							xor         eax, eax
							cmp			esi, edx

							psrlq       mm1, mm3
							psubw       mm2, mm2

							punpcklbw   mm2, [edi+esi*4-4]
							pand        mm1,[MMXCoMask]

							movd        ecx, mm1
							psrlw       mm2,1

							pmulhw      mm0,mm2
							movq        mm1, mm7

							mov         al, byte ptr [ebx+ecx]
							psrlw       mm0,5
							packuswb    mm0, mm0

							movd		[edi+esi*4-4], mm0


							jb			ReloopInnerRender84



								test        eax,eax
								movq		mm0, qword ptr [ebp+eax*8]
						jz          EndRender4
								psubw       mm1, mm1
								punpcklbw   mm1, [edi+esi*4]
								psrlw       mm1,1
								pmulhw      mm0, mm1
								psrlw       mm0,5
								packuswb    mm0, mm0
								movd		[edi+esi*4], mm0





























						EndRender4:
						mov			ebp,[SavedEBP]

					}
				}
			}
		}
	}
	else if (  PolyFlags & (PF_Masked))
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOn2:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec esi
							jnz PrestepOn2

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{






						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne2


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							test        eax,eax
							jz          EndRender2

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0
							movd		[edi+esi*4], mm0
						jmp EndRender2


						align 16
						MoreThanOne2:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender82:
							psllq		mm1, 12
							test        eax,eax

							paddw		mm4, mm5
							jz          SkipMaskedPixel2

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0

							movd        ecx,mm1
							movq        mm1,mm7

							movd		[edi+esi*4-4], mm0
							movq        mm0,mm4

							mov         al,byte ptr [ebx+ecx]

							jb			ReloopInnerRender82


						LeadOut2:
						test        eax,eax
						pmulhw		mm0, qword ptr [ebp+eax*8]
						jz          EndRender2
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0
						movd		[edi+esi*4], mm0
						jmp			EndRender2


						align 16
						SkipMaskedPixel2:
							paddd       mm7, mm6
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]

							pand        mm1,[MMXCoMask]
							paddw       mm2,mm3

							movd        ecx,mm1
							movq        mm1,mm7

							movq        mm0,mm4
							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender82

						jmp LeadOut2

						EndRender2:
						mov			ebp,[SavedEBP]

					}
				}
			}
		}
	}

	__asm emms;

#endif

}

inline void USoftwareRenderDevice::InnerGouraudMMX15(DWORD PolyFlags, INT MinY, INT MaxY, FSceneNode* Frame,FMipmapBase* Mip,FSpanBuffer* SpanBuffer)
{
	static  BYTE*	TexBase;
	static  FMMX*	PalBase;
	static  FMMX	MMXCoMask,MMXCoShift;
	static  FRainbowPtr  Screen;

	static  FMMX    MMX15REDBLUE;
	static  FMMX    MMX15GREEN;
	static  FMMX    MMX15MULFACT;


	MMX15REDBLUE.Q	= 0x00f800f800f800f8;
	MMX15GREEN.Q	= 0x0000f8000000f800;
	MMX15MULFACT.Q	= 0x2000000820000008;
	#define MMX15RGBSHIFT 6

	Screen.PtrBYTE  = Frame->Screen(0,MinY);
	TexBase			= Mip->DataPtr;

	MMXCoMask.DL	= 0x3FFFFFFF >> (30- (Mip->UBits + Mip->VBits ));
	MMXCoShift.DL	= 32 - Mip->UBits;
	MMXCoShift.DH   = 0;

	FMMXPolyCSetup* Set = MMXSetup + MinY;
	FSpan** Index		= SpanBuffer->Index + MinY - SpanBuffer->StartY;

	if ( !(PolyFlags & (PF_Masked|PF_Translucent|PF_Modulated)) )
	{


		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOn:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec		esi
							jnz PrestepOn

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{





						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							movq		mm0,mm4
							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0


							movq        mm1,mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm1, [MMX15GREEN]
							por			mm0, mm1
							psrld		mm0, MMX15RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2],ax
							mov			ebp,[SavedEBP]
						jmp EndRender


						align 16
						MoreThanOne:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8:
							psllq		mm1, 12
							paddw		mm4, mm5

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0



							movd        ecx,mm1

							movq        mm1,mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm1, [MMX15GREEN]
							por			mm0, mm1
							psrld		mm0, MMX15RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2-2], ax
							xor         eax,eax

							movq        mm1,mm7
							movq        mm0,mm4

							cmp			esi, edx
							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8


						pmulhw		mm0, qword ptr [ebp+eax*8]
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0


						movq        mm1,mm0
						pand		mm0, [MMX15REDBLUE]
						pmaddwd		mm0, [MMX15MULFACT]
						pand		mm1, [MMX15GREEN]

						por			mm0, mm1
						psrld		mm0, MMX15RGBSHIFT
						movd        eax,mm0
						mov			word ptr [edi+esi*2], ax


						mov			ebp,[SavedEBP]

						EndRender:
					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Translucent )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB

							PrestepOn2:
								paddd   mm7,mm6
								paddw   mm4,mm5
								dec esi
							jnz PrestepOn2

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}



				if( SpanX1 > SpanX0 )
				{

				__asm{





						mov     [SavedESP],esp
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne2


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							test        eax,eax
							jz          EndRender2


							xor         esp,esp
							mov         sp,[edi+esi*2]

							movd        mm2,esp
							movd        ecx,mm1

							pmulhw		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllw       mm3,11
							psrlw       mm3,3

							paddw       mm0,mm3
							psraw       mm0,5

							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm3, [MMX15GREEN]
							por			mm0, mm3
							psrld		mm0, MMX15RGBSHIFT
							movd        esp,mm0
							mov         [edi+esi*2],sp

						jmp EndRender2


						align 16
						MoreThanOne2:
							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender82:
							test        eax,eax
							jz          SkipMaskedPixel2

							xor         esp,esp
							paddw		mm4, mm5

							mov         sp,[edi+esi*2]
							paddd       mm7, mm6

							movd        mm2,esp
							psllq		mm1, 12

							pmulhw		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,11
							xor         eax, eax

							por         mm3,mm2
							psllq       mm2,11

							por         mm3,mm2
							add			esi,1

							punpckhdq   mm1, mm1
							psllw       mm3,11

							psrlq       mm1,[MMXCoShift]
							psrlw       mm3,3

							pand        mm1,[MMXCoMask]
							paddw       mm0,mm3

							cmp			esi, edx
							psraw       mm0,5


							movd        ecx,mm1
							packuswb    mm0, mm0

							movq        mm3, mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							movq        mm1,mm7
							pand		mm3, [MMX15GREEN]
							por			mm0, mm3
							psrld		mm0, MMX15RGBSHIFT
							mov         al,byte ptr [ebx+ecx]
							movd        esp,mm0
							movq        mm0,mm4
							mov         [edi+esi*2-2],sp

							jb			ReloopInnerRender82


						LeadOut2:
						test        eax,eax
						pmulhw		mm0, qword ptr [ebp+eax*8]
						jz          EndRender2

						xor         esp,esp
						mov         sp,[edi+esi*2]

						movd        mm2,esp
						movd        ecx,mm1

						movq        mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllw       mm3,11
						psrlw       mm3,3

						paddw       mm0,mm3
						psraw       mm0,5

						packuswb    mm0, mm0
						movq        mm3, mm0
						pand		mm0, [MMX15REDBLUE]
						pmaddwd		mm0, [MMX15MULFACT]
						pand		mm3, [MMX15GREEN]
						por			mm0, mm3
						psrld		mm0, MMX15RGBSHIFT
						movd        esp,mm0
						mov         [edi+esi*2],sp

						jmp				EndRender2


						align 16
						SkipMaskedPixel2:
							psllq		mm1, 12
							paddw		mm4, mm5

							paddd       mm7,mm6
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							movq        mm0,mm4
							pand        mm1,[MMXCoMask]

							movd        ecx,mm1
							movq        mm1,mm7

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender82
						jmp LeadOut2

						EndRender2:
						mov			ebp,[SavedEBP]
						mov         esp,[SavedESP]

					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Modulated )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx


							PrestepOnMod:
								paddd   mm7,mm6

								dec esi
							jnz PrestepOnMod

							movq	[eax]FMMXPolyCSetup.UV,mm7

						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}



				if( SpanX1 > SpanX0 )
				{

				__asm{





						mov     [SavedESP],esp
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]


						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneMod


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							test        eax,eax
							jz          EndRenderMod


							xor         esp,esp
							mov         sp,[edi+esi*2]

							movd        mm2,esp
							movd        ecx,mm1

							movq		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllw       mm3,11
							psrlw       mm3,3

							pmulhw      mm0,mm3
							psrlw       mm0,3

							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm3, [MMX15GREEN]
							por			mm0, mm3
							psrld		mm0, MMX15RGBSHIFT
							movd        esp,mm0
							mov         [edi+esi*2],sp

						jmp EndRenderMod


						align 16
						MoreThanOneMod:
							xor         eax,eax
							movq        mm1,mm7


							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8Mod:



							xor         esp,esp


							mov         sp,[edi+esi*2]
							paddd       mm7, mm6

							movd        mm2,esp
							psllq		mm1, 12

							movq		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,11
							xor         eax, eax

							por         mm3,mm2
							psllq       mm2,11

							por         mm3,mm2
							add			esi,1

							punpckhdq   mm1, mm1
							psllw       mm3,11

							psrlq       mm1,[MMXCoShift]
							psrlw       mm3,3

							pand        mm1,[MMXCoMask]

							pmulhw      mm0,mm3
							psrlw       mm0,3

							cmp			esi, edx


							movd        ecx, mm1
							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							movq        mm1, mm7
							pand		mm3, [MMX15GREEN]
							por			mm0, mm3
							psrld		mm0, MMX15RGBSHIFT
							mov         al,byte ptr [ebx+ecx]
							movd        esp, mm0
							movq        mm0, mm4
							mov         [edi+esi*2-2], sp

							jb			ReloopInnerRender8Mod



						test        eax,eax
						movq		mm0, qword ptr [ebp+eax*8]
						jz          EndRenderMod

						xor         esp,esp
						mov         sp,[edi+esi*2]

						movd        mm2,esp
						movd        ecx,mm1

						movq        mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllw       mm3,11
						psrlw       mm3,3

						pmulhw      mm0,mm3
						psrlw       mm0,3

						packuswb    mm0, mm0
						movq        mm3, mm0
						pand		mm0, [MMX15REDBLUE]
						pmaddwd		mm0, [MMX15MULFACT]
						pand		mm3, [MMX15GREEN]
						por			mm0, mm3
						psrld		mm0, MMX15RGBSHIFT
						movd        esp,mm0
						mov         [edi+esi*2],sp




























						EndRenderMod:
						mov			ebp,[SavedEBP]
						mov         esp,[SavedESP]

					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Masked )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOnMASK:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec esi
							jnz PrestepOnMASK

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{






						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneMASK


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							test        eax,eax
							jz          EndRenderMASK

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0

							movq        mm1,mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm1, [MMX15GREEN]
							por			mm0, mm1
							psrld		mm0, MMX15RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2],ax


						jmp EndRenderMASK


						align 16
						MoreThanOneMASK:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8MASK:
							psllq		mm1, 12
							test        eax,eax

							paddw		mm4, mm5
							jz          SkipMaskedPixelMASK

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0

							movd        ecx,mm1


							movq        mm1,mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm1, [MMX15GREEN]
							por			mm0, mm1
							psrld		mm0, MMX15RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2-2], ax
							xor         eax,eax


							cmp			esi, edx

							movq        mm1,mm7
							movq        mm0,mm4

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8MASK


						LeadOutMASK:
						test        eax,eax
						pmulhw		mm0, qword ptr [ebp+eax*8]
						jz          EndRenderMASK
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0

							movq        mm1,mm0
							pand		mm0, [MMX15REDBLUE]
							pmaddwd		mm0, [MMX15MULFACT]
							pand		mm1, [MMX15GREEN]
							por			mm0, mm1
							psrld		mm0, MMX15RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2], ax

						jmp			EndRenderMASK


						align 16
						SkipMaskedPixelMASK:
							paddd       mm7, mm6
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							movq        mm0,mm4

							pand        mm1,[MMXCoMask]
							paddw       mm2,mm3

							movd        ecx,mm1
							movq        mm1,mm7

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8MASK

						jmp LeadOutMASK

						EndRenderMASK:
						mov			ebp,[SavedEBP]

					}
				}
			}
		}
	}

	#if ASM
	__asm emms;
	#endif

}



inline void USoftwareRenderDevice::InnerGouraudMMX16(DWORD PolyFlags, INT MinY, INT MaxY, FSceneNode* Frame,FMipmapBase* Mip,FSpanBuffer* SpanBuffer)
{
	static  BYTE*	TexBase;
	static  FMMX*	PalBase;
	static  FMMX	MMXCoMask,MMXCoShift;
	static  FRainbowPtr  Screen;

	static  FMMX    MMX16REDBLUE;
	static  FMMX    MMX16GREEN;
	static  FMMX    MMX16MULFACT;


	MMX16REDBLUE.Q	= 0x00f800f800f800f8;
	MMX16GREEN.Q	= 0x0000fC000000fC00;
	MMX16MULFACT.Q	= 0x2000000420000004;
	#define MMX16RGBSHIFT 5


	Screen.PtrBYTE  = Frame->Screen(0,MinY);
	TexBase			= Mip->DataPtr;

	MMXCoMask.DL	= 0x3FFFFFFF >> (30- (Mip->UBits + Mip->VBits ));
	MMXCoShift.DL	= 32 - Mip->UBits;
	MMXCoShift.DH   = 0;

	FMMXPolyCSetup* Set = MMXSetup + MinY;
	FSpan** Index		= SpanBuffer->Index + MinY - SpanBuffer->StartY;

	if ( !(PolyFlags & (PF_Masked|PF_Translucent|PF_Modulated|PF_Blended)) )
	{


		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov eax,[Set]
							mov ebx,[SpanX0]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOn:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec		esi
							jnz PrestepOn

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{





						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							movq		mm0,mm4
							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0


							movq        mm1,mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm1, [MMX16GREEN]
							por			mm0, mm1
							psrld		mm0, MMX16RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2],ax
							mov			ebp,[SavedEBP]
						jmp EndRender


						align 16
						MoreThanOne:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8:
							psllq		mm1, 12
							paddw		mm4, mm5

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0



							movd        ecx,mm1

							movq        mm1,mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm1, [MMX16GREEN]
							por			mm0, mm1
							psrld		mm0, MMX16RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2-2], ax
							xor         eax,eax

							movq        mm1,mm7
							movq        mm0,mm4

							cmp			esi, edx
							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8


						pmulhw		mm0, qword ptr [ebp+eax*8]
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0


						movq        mm1,mm0
						pand		mm0, [MMX16REDBLUE]
						pmaddwd		mm0, [MMX16MULFACT]
						pand		mm1, [MMX16GREEN]

						por			mm0, mm1
						psrld		mm0, MMX16RGBSHIFT
						movd        eax,mm0
						mov			word ptr [edi+esi*2], ax


						mov			ebp,[SavedEBP]

						EndRender:
					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Translucent )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB

							PrestepOn2:
								paddd   mm7,mm6
								paddw   mm4,mm5
								dec esi
							jnz PrestepOn2

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}



				if( SpanX1 > SpanX0 )
				{

				__asm{





						mov     [SavedESP],esp
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOne2


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							test        eax,eax
							jz          EndRender2


							xor         esp,esp
							mov         sp,[edi+esi*2]

							movd        mm2,esp
							movd        ecx,mm1

							pmulhw		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,10
							por         mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllw       mm3,11
							psrlw       mm3,3

							paddw       mm0,mm3
							psraw       mm0,5

							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm3, [MMX16GREEN]
							por			mm0, mm3
							psrld		mm0, MMX16RGBSHIFT
							movd        esp,mm0
							mov         [edi+esi*2],sp

						jmp EndRender2


						align 16
						MoreThanOne2:
							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender82:
							test        eax,eax
							jz          SkipMaskedPixel2

							xor         esp,esp
							paddw		mm4, mm5

							mov         sp,[edi+esi*2]
							paddd       mm7, mm6

							movd        mm2,esp
							psllq		mm1, 12

							pmulhw		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,10
							xor         eax, eax

							por         mm3,mm2
							psllq       mm2,11

							por         mm3,mm2
							add			esi,1

							punpckhdq   mm1, mm1
							psllw       mm3,11

							psrlq       mm1,[MMXCoShift]
							psrlw       mm3,3

							pand        mm1,[MMXCoMask]
							paddw       mm0,mm3

							cmp			esi, edx
							psraw       mm0,5


							movd        ecx,mm1
							packuswb    mm0, mm0

							movq        mm3, mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							movq        mm1,mm7
							pand		mm3, [MMX16GREEN]
							por			mm0, mm3
							psrld		mm0, MMX16RGBSHIFT
							mov         al,byte ptr [ebx+ecx]
							movd        esp,mm0
							movq        mm0,mm4
							mov         [edi+esi*2-2],sp

							jb			ReloopInnerRender82


						LeadOut2:
						test        eax,eax
						pmulhw		mm0, qword ptr [ebp+eax*8]
						jz          EndRender2

						xor         esp,esp
						mov         sp,[edi+esi*2]

						movd        mm2,esp
						movd        ecx,mm1

						movq        mm3,mm2
						psllq       mm2,10
						por         mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllw       mm3,11
						psrlw       mm3,3

						paddw       mm0,mm3
						psraw       mm0,5

						packuswb    mm0, mm0
						movq        mm3, mm0
						pand		mm0, [MMX16REDBLUE]
						pmaddwd		mm0, [MMX16MULFACT]
						pand		mm3, [MMX16GREEN]
						por			mm0, mm3
						psrld		mm0, MMX16RGBSHIFT
						movd        esp,mm0
						mov         [edi+esi*2],sp

						jmp				EndRender2


						align 16
						SkipMaskedPixel2:
							psllq		mm1, 12
							paddw		mm4, mm5

							paddd       mm7,mm6
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							movq        mm0,mm4
							pand        mm1,[MMXCoMask]

							movd        ecx,mm1
							movq        mm1,mm7

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender82
						jmp LeadOut2

						EndRender2:
						mov			ebp,[SavedEBP]
						mov         esp,[SavedESP]

					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Blended )
	{
		// Lit texels mixed with the screen by the blend ratio (SetBlendRatio).
		static __int64 BLEND_16_B = 0xf800;
		static __int64 BLEND_16_G = 0x07e0;
		static __int64 BLEND_16_R = 0x001f;
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov eax,[Set]
							mov ebx,[SpanX0]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB

							PrestepOnB:
								paddd   mm7,mm6
								paddw   mm4,mm5
								dec		esi
							jnz PrestepOnB

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}

				if( SpanX1 > SpanX0 )
				{
					__asm{
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneB

							xor         eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							pmulhw      mm0, qword ptr [ebp+eax*8]
							psraw       mm0,5
							packuswb    mm0,mm0
							xor			eax,eax
							mov			ax,[edi+esi*2]
							movd		mm2,eax
							movd		mm3,eax
							pand		mm2,[BLEND_16_R]
							pand		mm3,[BLEND_16_G]
							psllq		mm2,3
							psllq		mm3,5
							paddd		mm2,mm3
							movd		mm3,eax
							pand		mm3,[BLEND_16_B]
							psllq		mm3,8
							paddd		mm2,mm3
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movq		mm1,mm0
							pand		mm0,[MMX16REDBLUE]
							pmaddwd		mm0,[MMX16MULFACT]
							pand		mm1,[MMX16GREEN]
							por			mm0,mm1
							psrld		mm0,MMX16RGBSHIFT
							movd		eax,mm0
							mov			[edi+esi*2],ax
							mov			ebp,[SavedEBP]
						jmp EndRenderB

						align 16
						MoreThanOneB:
							xor         eax,eax
							movq        mm1,mm7
							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8B:
							psllq		mm1,12
							paddw		mm4,mm5
							pmulhw      mm0, qword ptr [ebp+eax*8]
							paddd       mm7,mm6
							xor         eax,eax
							add			esi,1
							punpckhdq   mm1,mm1
							psrlq       mm1,[MMXCoShift]
							pand        mm1,[MMXCoMask]
							psraw       mm0,5
							packuswb    mm0,mm0
							movd        ecx,mm1
							xor			eax,eax
							mov			ax,[edi+esi*2-2]
							movd		mm2,eax
							movd		mm3,eax
							pand		mm2,[BLEND_16_R]
							pand		mm3,[BLEND_16_G]
							psllq		mm2,3
							psllq		mm3,5
							paddd		mm2,mm3
							movd		mm3,eax
							pand		mm3,[BLEND_16_B]
							psllq		mm3,8
							paddd		mm2,mm3
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movq		mm1,mm0
							pand		mm0,[MMX16REDBLUE]
							pmaddwd		mm0,[MMX16MULFACT]
							pand		mm1,[MMX16GREEN]
							por			mm0,mm1
							psrld		mm0,MMX16RGBSHIFT
							movd		eax,mm0
							mov			[edi+esi*2-2],ax
							xor			eax,eax
							movq        mm1,mm7
							movq		mm0,mm4
							cmp			esi,edx
							mov         al, byte ptr [ebx+ecx]
							jb			ReloopInnerRender8B

							pmulhw      mm0, qword ptr [ebp+eax*8]
							psraw       mm0,5
							packuswb    mm0,mm0
							xor			eax,eax
							mov			ax,[edi+esi*2]
							movd		mm2,eax
							movd		mm3,eax
							pand		mm2,[BLEND_16_R]
							pand		mm3,[BLEND_16_G]
							psllq		mm2,3
							psllq		mm3,5
							paddd		mm2,mm3
							movd		mm3,eax
							pand		mm3,[BLEND_16_B]
							psllq		mm3,8
							paddd		mm2,mm3
							punpcklbw	mm2,mm2
							psrlw		mm2,1
							pmulhw		mm2,[MMXInvBlend]
							punpcklbw	mm0,mm0
							psrlw		mm0,1
							pmulhw		mm0,[MMXBlend]
							paddusw		mm0,mm2
							psllw		mm0,1
							packuswb	mm0,mm0
							movq		mm1,mm0
							pand		mm0,[MMX16REDBLUE]
							pmaddwd		mm0,[MMX16MULFACT]
							pand		mm1,[MMX16GREEN]
							por			mm0,mm1
							psrld		mm0,MMX16RGBSHIFT
							movd		eax,mm0
							mov			[edi+esi*2],ax
							mov			ebp,[SavedEBP]
						EndRenderB:
					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Modulated )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx


							PrestepOnMod:
								paddd   mm7,mm6

								dec esi
							jnz PrestepOnMod

							movq	[eax]FMMXPolyCSetup.UV,mm7

						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}



				if( SpanX1 > SpanX0 )
				{

				__asm{





						mov     [SavedESP],esp
						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]


						movq    mm1,mm7
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneMod


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]

							test        eax,eax
							jz          EndRenderMod


							xor         esp,esp
							mov         sp,[edi+esi*2]

							movd        mm2,esp
							movd        ecx,mm1

							movq		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,10
							por         mm3,mm2

							psllq       mm2,11
							por         mm3,mm2

							psllw       mm3,11
							psrlw       mm3,3

							pmulhw      mm0,mm3
							psrlw       mm0,3

							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm3, [MMX16GREEN]
							por			mm0, mm3
							psrld		mm0, MMX16RGBSHIFT
							movd        esp,mm0
							mov         [edi+esi*2],sp

						jmp EndRenderMod


						align 16
						MoreThanOneMod:
							xor         eax,eax
							movq        mm1,mm7


							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8Mod:



							xor         esp,esp


							mov         sp,[edi+esi*2]
							paddd       mm7, mm6

							movd        mm2,esp
							psllq		mm1, 12

							movq		mm0, qword ptr [ebp+eax*8]
							movq        mm3,mm2

							psllq       mm2,10
							xor         eax, eax

							por         mm3,mm2
							psllq       mm2,11

							por         mm3,mm2
							add			esi,1

							punpckhdq   mm1, mm1
							psllw       mm3,11

							psrlq       mm1,[MMXCoShift]
							psrlw       mm3,3

							pand        mm1,[MMXCoMask]

							pmulhw      mm0,mm3
							psrlw       mm0,3

							cmp			esi, edx


							movd        ecx, mm1
							packuswb    mm0, mm0
							movq        mm3, mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							movq        mm1, mm7
							pand		mm3, [MMX16GREEN]
							por			mm0, mm3
							psrld		mm0, MMX16RGBSHIFT
							mov         al,byte ptr [ebx+ecx]
							movd        esp, mm0
							movq        mm0, mm4
							mov         [edi+esi*2-2], sp

							jb			ReloopInnerRender8Mod



						test        eax,eax
						movq		mm0, qword ptr [ebp+eax*8]
						jz          EndRenderMod

						xor         esp,esp
						mov         sp,[edi+esi*2]

						movd        mm2,esp
						movd        ecx,mm1

						movq        mm3,mm2
						psllq       mm2,10
						por         mm3,mm2
						psllq       mm2,11
						por         mm3,mm2
						psllw       mm3,11
						psrlw       mm3,3

						pmulhw      mm0,mm3
						psrlw       mm0,3

						packuswb    mm0, mm0
						movq        mm3, mm0
						pand		mm0, [MMX16REDBLUE]
						pmaddwd		mm0, [MMX16MULFACT]
						pand		mm3, [MMX16GREEN]
						por			mm0, mm3
						psrld		mm0, MMX16RGBSHIFT
						movd        esp,mm0
						mov         [edi+esi*2],sp




























						EndRenderMod:
						mov			ebp,[SavedEBP]
						mov         esp,[SavedESP]

					}
				}
			}
		}
	}
	else if (  PolyFlags & PF_Masked )
	{
		for( INT Y=MinY; Y<MaxY; Y++, Set++, Screen.PtrBYTE+= GByteStride )
		{
			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Set->StartX;
				INT SpanX1 = Set->EndX;
				if ( SpanX1 > Span->End ) SpanX1 = Span->End;


				if (SpanX0 < Span->Start)
				{
					if (Span->Start < SpanX1)
					{
						INT SpanStart = Span->Start;

						__asm
						{
							mov edi,[Span]
							mov ebx,[SpanX0]
							mov eax,[Set]
							mov esi,[SpanStart]

							movq	mm7,[eax]FMMXPolyCSetup.UV
							sub		esi,ebx
							movq	mm4,[eax]FMMXPolyCSetup.LightRGB
							movq	mm2,[eax]FMMXPolyCSetup.FogRGB

							PrestepOnMASK:
								paddd   mm7,mm6
								paddw   mm4,mm5
								paddw   mm2,mm3
								dec esi
							jnz PrestepOnMASK

							movq	[eax]FMMXPolyCSetup.UV,mm7
							movq	[eax]FMMXPolyCSetup.LightRGB,mm4
							movq	[eax]FMMXPolyCSetup.FogRGB,mm2
						}
						SpanX0 =  Span->Start;
					}
					else continue;
				}


				if( SpanX1 > SpanX0 )
				{

					__asm{






						mov     ecx,[Set]
						mov     esi,[SpanX0]
						mov     edx,[SpanX1]
						mov     [SavedEBP],ebp
						dec     edx

						movq	mm7,[ecx]FMMXPolyCSetup.UV

						mov     ebx,[TexBase]
						mov     edi,[Screen]
						mov     ebp,[MMXColors]

						movq	mm4,[ecx]FMMXPolyCSetup.LightRGB
						movq    mm1,mm7
						movq	mm2,[ecx]FMMXPolyCSetup.FogRGB
						psllq   mm1,12

						mov			eax,edx
						paddd       mm7,mm6
						punpckhdq   mm1,mm1

						sub			eax,esi
						psrlq       mm1,[MMXCoShift]

						pand        mm1,[MMXCoMask]
						test		eax,eax

						movd		ecx,mm1
						jnz			MoreThanOneMASK


							xor			eax,eax
							mov         al, byte ptr [ebx+ecx]
							movq		mm0,mm4
							test        eax,eax
							jz          EndRenderMASK

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddw       mm0, mm2
							psraw       mm0,5
							packuswb    mm0,mm0

							movq        mm1,mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm1, [MMX16GREEN]
							por			mm0, mm1
							psrld		mm0, MMX16RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2],ax


						jmp EndRenderMASK


						align 16
						MoreThanOneMASK:

							xor         eax,eax
							movq        mm1,mm7

							movq		mm0,mm4
							mov         al, byte ptr [ebx+ecx]

						ReloopInnerRender8MASK:
							psllq		mm1, 12
							test        eax,eax

							paddw		mm4, mm5
							jz          SkipMaskedPixelMASK

							pmulhw		mm0, qword ptr [ebp+eax*8]
							paddd       mm7, mm6

							xor         eax, eax
							add esi,1

							punpckhdq   mm1, mm1

							psrlq       mm1,[MMXCoShift]
							paddw       mm0, mm2

							pand        mm1,[MMXCoMask]
							psraw       mm0,5

							paddw       mm2,mm3
							packuswb    mm0,mm0

							movd        ecx,mm1


							movq        mm1,mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm1, [MMX16GREEN]
							por			mm0, mm1
							psrld		mm0, MMX16RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2-2], ax
							xor         eax,eax


							cmp			esi, edx

							movq        mm1,mm7
							movq        mm0,mm4

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8MASK


						LeadOutMASK:
						test        eax,eax
						pmulhw		mm0, qword ptr [ebp+eax*8]
						jz          EndRenderMASK
						paddw       mm0, mm2
						psraw       mm0,5
						packuswb    mm0,mm0

							movq        mm1,mm0
							pand		mm0, [MMX16REDBLUE]
							pmaddwd		mm0, [MMX16MULFACT]
							pand		mm1, [MMX16GREEN]
							por			mm0, mm1
							psrld		mm0, MMX16RGBSHIFT
							movd        eax,mm0
							mov			word ptr [edi+esi*2], ax

						jmp			EndRenderMASK


						align 16
						SkipMaskedPixelMASK:
							paddd       mm7, mm6
							add esi,1

							punpckhdq   mm1, mm1
							cmp			esi, edx

							psrlq       mm1,[MMXCoShift]
							movq        mm0,mm4

							pand        mm1,[MMXCoMask]
							paddw       mm2,mm3

							movd        ecx,mm1
							movq        mm1,mm7

							mov         al,byte ptr [ebx+ecx]
							jb			ReloopInnerRender8MASK

						jmp LeadOutMASK

						EndRenderMASK:
						mov			ebp,[SavedEBP]

					}
				}
			}
		}
	}

	#if ASM
	__asm emms;
	#endif

}









static FLOAT Magic15 = (3 << (22-14));
static FLOAT Magic14 = (3 << (22-13));

#define MMX15Load(MMXRegister, VectR, VectG, VectB)\
{\
	FLOAT TempR,TempG,TempB;\
	TempR = ((FLOAT)VectR + Magic15);\
	TempG = ((FLOAT)VectG + Magic15);\
	TempB = ((FLOAT)VectB + Magic15);\
	MMXRegister.DH =   ( *(DWORD*)&TempR );\
	MMXRegister.DL =  (( *(DWORD*)&TempB ) & 0xFFFF) + (( *(DWORD*)&TempG ) << 16);\
}

#define MMX14Load(MMXRegister, VectR, VectG, VectB)\
{\
	FLOAT TempR,TempG,TempB;\
	TempR = ((FLOAT)VectR + Magic14);\
	TempG = ((FLOAT)VectG + Magic14);\
	TempB = ((FLOAT)VectB + Magic14);\
	MMXRegister.DH =   ( *(DWORD*)&TempR );\
	MMXRegister.DL =  (( *(DWORD*)&TempB ) & 0xFFFF) + (( *(DWORD*)&TempG ) << 16);\
}



void USoftwareRenderDevice::MMXFlashTriangle
(
	FSceneNode* Frame,
	FTextureInfo& Texture,
	DWORD PolyFlags,
	FSpanBuffer* SpanBuffer
)
{
	guardSlow(USoftwareRenderDevice::MMXFlashTriangle);





	if ( ( (DWORD)Point0->IntY   == 0x80000000 ) ||
		 ( (DWORD)Point1->IntY   == 0x80000000 ) ||
		 ( (DWORD)Point2->IntY   == 0x80000000 ) )
	{
		debugf(NAME_Log,TEXT("Indefinite ScreenY triangle coordinate error."));
		return;
	}
















	INT	MinY, MaxY, MinX, MaxX;
	MinX = MaxX = appFloor( Point0->ScreenX );
	MinY = MaxY = TriVertex[0].YFloor = Point0->IntY;

	INT	PX1 = appFloor( Point1->ScreenX );
	INT PY1 = TriVertex[1].YFloor = Point1->IntY;
	MinX  = Min(MinX,PX1);
	MaxX  = Max(MaxX,PX1);
	MinY  = Min(MinY,PY1);
	MaxY  = Max(MaxY,PY1);

    INT PX2 = appFloor( Point2->ScreenX );
    INT PY2 = TriVertex[2].YFloor = Point2->IntY;
	MinX  = Min(MinX,PX2);
	MaxX  = Max(MaxX,PX2);
	MinY  = Min(MinY,PY2);
	MaxY  = Max(MaxY,PY2);


	MinY = Max( MinY,(INT)SpanBuffer->StartY);
	MaxY = Min( MaxY,(INT)SpanBuffer->EndY);

	INT SizeX = MaxX-MinX;
	INT SizeY = MaxY-MinY;
	if ( (SizeX<1) || (SizeY<1) ) return;












	FLOAT D12y = Point1->ScreenY - Point2->ScreenY;
	FLOAT D02y = Point0->ScreenY - Point2->ScreenY;

	FLOAT TriDivisor = ( (Point0->ScreenX - Point2->ScreenX)*D12y - (Point1->ScreenX - Point2->ScreenX)*D02y);
	DWORD TriExponent;
	*(FLOAT*)&TriExponent = TriDivisor;

	FLOAT DivTriDelta     = 1.0f / TriDivisor;





	if ( (TriExponent & 0x7FFFFFFF) < ( 16 << 23) )
	{

		return;
	}

	FLOAT SD12y = D12y * DivTriDelta;
	FLOAT SD02y = D02y * DivTriDelta;


	FLOAT dUdX =  (Point0->U - Point2->U)*SD12y - (Point1->U - Point2->U)*SD02y;
	FLOAT dVdX =  (Point0->V - Point2->V)*SD12y - (Point1->V - Point2->V)*SD02y;



	DWORD ExpU,ExpV;
	*(FLOAT*)&ExpU = (FLOAT)dUdX;
	*(FLOAT*)&ExpV = (FLOAT)dVdX;





	INT MipFactor = Max(( (ExpU&0x7FFFFFFF) + 0x600000 ) >>23, ( (ExpV & 0x7FFFFFFF) + 0x600000 ) >>23);
	INT iMip = Clamp( (MipFactor-127), 0, Texture.NumMips-1 );







	guardSlow(Poly vertex light scaling);

	if (PolyFlags & PF_RenderFog)
	{

		TriVertex[0].Fog.X = ( Point0->Fog.X * GFloatScale.X + GFloatFog.X );
		TriVertex[0].Fog.Y = ( Point0->Fog.Y * GFloatScale.Y + GFloatFog.Y );
		TriVertex[0].Fog.Z = ( Point0->Fog.Z * GFloatScale.Z + GFloatFog.Z );

		TriVertex[1].Fog.X = ( Point1->Fog.X * GFloatScale.X + GFloatFog.X );
		TriVertex[1].Fog.Y = ( Point1->Fog.Y * GFloatScale.Y + GFloatFog.Y );
		TriVertex[1].Fog.Z = ( Point1->Fog.Z * GFloatScale.Z + GFloatFog.Z );

		TriVertex[2].Fog.X = ( Point2->Fog.X * GFloatScale.X + GFloatFog.X );
		TriVertex[2].Fog.Y = ( Point2->Fog.Y * GFloatScale.Y + GFloatFog.Y );
		TriVertex[2].Fog.Z = ( Point2->Fog.Z * GFloatScale.Z + GFloatFog.Z );














		TriVertex[0].Light.X =Point0->Light.X * (1.f-Point0->Fog.X) * GFloatScale.X;
		TriVertex[0].Light.Y =Point0->Light.Y * (1.f-Point0->Fog.Y) * GFloatScale.Y;
		TriVertex[0].Light.Z =Point0->Light.Z * (1.f-Point0->Fog.Z) * GFloatScale.Z;



		TriVertex[1].Light.X =Point1->Light.X * (1.f-Point1->Fog.X) * GFloatScale.X;
		TriVertex[1].Light.Y =Point1->Light.Y * (1.f-Point1->Fog.Y) * GFloatScale.Y;
		TriVertex[1].Light.Z =Point1->Light.Z * (1.f-Point1->Fog.Z) * GFloatScale.Z;



		TriVertex[2].Light.X =Point2->Light.X * (1.f-Point2->Fog.X) * GFloatScale.X;
		TriVertex[2].Light.Y =Point2->Light.Y * (1.f-Point2->Fog.Y) * GFloatScale.Y;
		TriVertex[2].Light.Z =Point2->Light.Z * (1.f-Point2->Fog.Z) * GFloatScale.Z;

	}
	else
	{
		TriVertex[0].Fog.X = GFloatFog.X;
		TriVertex[0].Fog.Y = GFloatFog.Y;
		TriVertex[0].Fog.Z = GFloatFog.Z;

		TriVertex[1].Fog.X = GFloatFog.X;
		TriVertex[1].Fog.Y = GFloatFog.Y;
		TriVertex[1].Fog.Z = GFloatFog.Z;

		TriVertex[2].Fog.X = GFloatFog.X;
		TriVertex[2].Fog.Y = GFloatFog.Y;
		TriVertex[2].Fog.Z = GFloatFog.Z;

		TriVertex[0].Light.X = MinPositiveFloat( Point0->Light.X * GFloatScale.X , GFloatRange.X );
		TriVertex[0].Light.Y = MinPositiveFloat( Point0->Light.Y * GFloatScale.Y , GFloatRange.Y );
		TriVertex[0].Light.Z = MinPositiveFloat( Point0->Light.Z * GFloatScale.Z , GFloatRange.Z );

		TriVertex[1].Light.X = MinPositiveFloat( Point1->Light.X * GFloatScale.X , GFloatRange.X );
		TriVertex[1].Light.Y = MinPositiveFloat( Point1->Light.Y * GFloatScale.Y , GFloatRange.Y );
		TriVertex[1].Light.Z = MinPositiveFloat( Point1->Light.Z * GFloatScale.Z , GFloatRange.Z );

		TriVertex[2].Light.X = MinPositiveFloat( Point2->Light.X * GFloatScale.X , GFloatRange.X );
		TriVertex[2].Light.Y = MinPositiveFloat( Point2->Light.Y * GFloatScale.Y , GFloatRange.Y );
		TriVertex[2].Light.Z = MinPositiveFloat( Point2->Light.Z * GFloatScale.Z , GFloatRange.Z );
	}


	FLOAT  dRdX  = (TriVertex[0].Light.X - TriVertex[2].Light.X)*SD12y - (TriVertex[1].Light.X - TriVertex[2].Light.X)*SD02y;
	FLOAT  dGdX  = (TriVertex[0].Light.Y - TriVertex[2].Light.Y)*SD12y - (TriVertex[1].Light.Y - TriVertex[2].Light.Y)*SD02y;
	FLOAT  dBdX  = (TriVertex[0].Light.Z - TriVertex[2].Light.Z)*SD12y - (TriVertex[1].Light.Z - TriVertex[2].Light.Z)*SD02y;
	MMX15Load(TriDeltaLight,dRdX,dGdX,dBdX);

	FLOAT  dRFdX = (TriVertex[0].Fog.X - TriVertex[2].Fog.X)*SD12y - (TriVertex[1].Fog.X - TriVertex[2].Fog.X)*SD02y;
	FLOAT  dGFdX = (TriVertex[0].Fog.Y - TriVertex[2].Fog.Y)*SD12y - (TriVertex[1].Fog.Y - TriVertex[2].Fog.Y)*SD02y;
	FLOAT  dBFdX = (TriVertex[0].Fog.Z - TriVertex[2].Fog.Z)*SD12y - (TriVertex[1].Fog.Z - TriVertex[2].Fog.Z)*SD02y;
	MMX14Load(TriDeltaFog,dRFdX,dGFdX,dBFdX);





	unguardSlow;


	FMMXEdgeSetup	  MMXEdge[3];
	FMMXEdgeSetup*    EdgeSetupPtr;
	FMipmapBase* Mip = Texture.Mips[iMip];





	FLOAT MipVScale,MipUScale;


	if ( (Texture.VScale != 1.f) || (Texture.UScale != 1.f) )
	{
		FLOAT InvTexUScale,InvTexVScale;


		if ((Texture.VScale == 2.f) && (Texture.UScale == 2.f))
		{
			InvTexUScale = 0.5;
			InvTexVScale = 0.5;
		}
		else
		{
			InvTexUScale = 1.f/Texture.UScale;
			InvTexVScale = 1.f/Texture.VScale;
		}

		MipVScale = InvTexUScale * (  (65536*16) >> iMip );
		MipUScale = InvTexVScale * (1 << ( (32-12) - Mip->UBits - iMip) );
	}
	else
	{
		MipVScale = (  (65536*16) >> iMip );
		MipUScale = (1 << ( (32-12) - Mip->UBits - iMip) );
	}



guardSlow(FlashTriangle EdgeSetup);

	dUdX *= MipUScale;
	dVdX *= MipVScale;

	EdgeSetupPtr    = &MMXEdge[0];

	FTransTexture *PA, *PB, *PC;
	TriVertexType *TA, *TB, *TC;

	TA = &TriVertex[0];
	TB = &TriVertex[1];
	TC = &TriVertex[2];
	PA = Point0;
	PB = Point1;
	PC = Point2;


	do {

		if ( TB->YFloor == TA->YFloor )
		{
			EdgeSetupPtr->SideIndicator = 0;
			EdgeSetupPtr++;
		}

		if ( TB->YFloor < TA->YFloor )
		{
			FLOAT RDY     = 1.0f / ( PA->ScreenY - PB->ScreenY );
			EdgeSetupPtr->SideIndicator = 1;
			EdgeSetupPtr->StartY = TB->YFloor;
			EdgeSetupPtr->EndY   = TA->YFloor;

			FLOAT DX      = RDY * ( PA->ScreenX - PB->ScreenX );
			FLOAT YAdj    = (FLOAT)TB->YFloor - (FLOAT)PB->ScreenY;
			FLOAT X       = PB->ScreenX + YAdj * DX;

			EdgeSetupPtr->StartX = appRound(  X * (FLOAT)0x40000);
			EdgeSetupPtr->DeltaX = appRound( DX * (FLOAT)0x40000);

			FLOAT DU      = MipUScale * RDY * ( PA->U - PB->U );
			FLOAT DV      = MipVScale * RDY * ( PA->V - PB->V );
			FLOAT U       = MipUScale * PB->U + YAdj * DU;
			FLOAT V       = MipVScale * PB->V + YAdj * DV;



			EdgeSetupPtr->UV.DL  = appRound(V);
			EdgeSetupPtr->UV.DH  = appRound(U);
			EdgeSetupPtr->DUV.DL = appRound(DV);
			EdgeSetupPtr->DUV.DH = appRound(DU);

			FLOAT DR      = RDY * ( TA->Light.X - TB->Light.X );
			FLOAT DG      = RDY * ( TA->Light.Y - TB->Light.Y );
			FLOAT DB      = RDY * ( TA->Light.Z - TB->Light.Z );
			MMX15Load(EdgeSetupPtr->DeltaLightRGB, DR, DG, DB);

			FLOAT R       = TB->Light.X + YAdj * DR;
			FLOAT G       = TB->Light.Y + YAdj * DG;
			FLOAT B       = TB->Light.Z + YAdj * DB;
			MMX15Load(EdgeSetupPtr->LightRGB, R, G, B);

			// The green and blue fog deltas are crossed over here (the fog
			// colour's G and B channels step by each other's slope).
			FLOAT DFR     = RDY * (TA->Fog.X - TB->Fog.X);
			FLOAT DFB     = RDY * (TA->Fog.Y - TB->Fog.Y);
			FLOAT DFG     = RDY * (TA->Fog.Z - TB->Fog.Z);
			MMX14Load(EdgeSetupPtr->DeltaFogRGB,DFR,DFG,DFB);

			FLOAT FR	   = TB->Fog.X + YAdj * DFR;
			FLOAT FG	   = TB->Fog.Y + YAdj * DFG;
			FLOAT FB	   = TB->Fog.Z + YAdj * DFB;
			MMX14Load(EdgeSetupPtr->FogRGB,FR,FG,FB);




			EdgeSetupPtr++;
		}



		if ( TB->YFloor > TA->YFloor )
		{
			EdgeSetupPtr->SideIndicator = 2;

			FLOAT RDY     =  1.0f / ( PB->ScreenY - PA->ScreenY );
			FLOAT DX      =  RDY * ( PB->ScreenX - PA->ScreenX );

			FLOAT YAdj    =  TA->YFloor  -  PA->ScreenY;
			FLOAT X       =  PA->ScreenX  +  YAdj * DX;

			EdgeSetupPtr->StartY = TA->YFloor;
			EdgeSetupPtr->EndY   = TB->YFloor;

			EdgeSetupPtr->StartX = appRound(  X * (FLOAT)0x40000 );
			EdgeSetupPtr->DeltaX = appRound( DX * (FLOAT)0x40000 );

			EdgeSetupPtr++;
		}

		TA = TB;
		TB = TC;
		TC = &TriVertex[0];

		PA = PB;
		PB = PC;
		PC = Point0;

	} while (PA != Point0);


unguardSlow;





	static FMMX TriDeltaUV[5];

	guardSlow(FlashTriangle Rasterization);

	TriDeltaUV[0].DL    = appRound(dVdX);
	TriDeltaUV[0].DH    = appRound(dUdX);


	__asm
	{
		MOVQ	mm0,[TriDeltaUV+0*8];
		MOVQ	mm1,mm0
		PSRAD	mm0,1
		PSUBD   mm2,mm2
		PSRAD	mm1,2
		MOVQ	[TriDeltaUV+2*8],mm0
		PADDD   mm0,mm1
		MOVQ	[TriDeltaUV+3*8],mm1
		MOVQ    [TriDeltaUV+1*8],mm0
		MOVQ    [TriDeltaUV+4*8],mm2
	}

	FMMXEdgeSetup  *FA,*FB,*FC;
	FA = &MMXEdge[0];
	FB = &MMXEdge[1];
	FC = &MMXEdge[2];

	do {

		if (FA->SideIndicator == 1)
		{


			__asm
			{
				mov  esi, [FA]
				mov  edi, offset MMXSetup

				mov  ecx, [esi]FMMXEdgeSetup.EndY
				mov  eax, [esi]FMMXEdgeSetup.StartY

				movq mm0, [esi]FMMXEdgeSetup.UV
				movq mm1, [esi]FMMXEdgeSetup.DUV
				movq mm2, [esi]FMMXEdgeSetup.LightRGB
				movq mm3, [esi]FMMXEdgeSetup.DeltaLightRGB
				movq mm4, [esi]FMMXEdgeSetup.FogRGB
				movq mm5, [esi]FMMXEdgeSetup.DeltaFogRGB

				sub  ecx,eax
				mov  ebx, [esi]FMMXEdgeSetup.StartX

				shl  eax,5
				mov  edx, [esi]FMMXEdgeSetup.DeltaX

				add  ebx,edx
	 			add  edi,eax


			LeftEdgeLoop:



				paddw	mm2,mm3
				mov     eax,ebx

				sar     eax,18
				mov     esi,ebx

				paddw	mm4,mm5
				mov		[edi]FMMXPolyCSetup.StartX, eax

				paddd   mm0,mm1
				shr     esi,(18-2)

				movq	[edi]FMMXPolyCSetup.LightRGB, mm2
				movq    mm6,mm0

				and     esi,0x3
				add		ebx,edx

				paddd   mm6, TriDeltaUV[8+esi*8];
				movq	[edi]FMMXPolyCSetup.FogRGB, mm4


				dec ecx
				movq	[edi]FMMXPolyCSetup.UV, mm6

				lea      edi,[edi+32]
				jnz LeftEdgeLoop
			}
		}
		else if (FA->SideIndicator == 2)
		{


			__asm
			{
				mov		esi, [FA]
				mov		edi, offset MMXSetup

				mov		ecx, [esi]FMMXEdgeSetup.EndY
				mov		eax, [esi]FMMXEdgeSetup.StartY
				sub		ecx, eax

				mov		ebx, [esi]FMMXEdgeSetup.StartX
				mov		edx, [esi]FMMXEdgeSetup.DeltaX

				shl		eax, 5
				add		ebx, edx

	 			add		edi, eax
				mov     eax, ebx

			RightEdgeLoop:
				sar     eax, 18
				add     ebx, edx

				mov		[edi]FMMXPolyCSetup.EndX, eax
				add		edi, 32

				dec		ecx
				mov     eax, ebx

				jnz		RightEdgeLoop
			}
		}

		FA = FB;
		FB = FC;
		FC = &MMXEdge[0];

	} while (FA != &MMXEdge[0]);

	unguardSlow;







































	__asm
	{
		movq    mm6, [TriDeltaUV]
		movq    mm5, [TriDeltaLight]
		movq    mm3, [TriDeltaFog]
	}


	if (Viewport->ColorBytes==2)
	{
		if (Viewport->Caps & CC_RGB565)
		InnerGouraudMMX16(PolyFlags, MinY, MaxY, Frame, Mip, SpanBuffer);
		else
		InnerGouraudMMX15(PolyFlags, MinY, MaxY, Frame, Mip, SpanBuffer);
	}
	else
	{
		InnerGouraudMMX32(PolyFlags, MinY, MaxY, Frame, Mip, SpanBuffer);
	}


	unguardSlow;
}



void USoftwareRenderDevice::PentiumFlashTriangle
(
	FSceneNode* Frame,
	FTextureInfo& Texture,
	DWORD PolyFlags,
	FSpanBuffer* SpanBuffer
)
{



















	guardSlow(USoftwareRenderDevice::PentiumFlashTriangle);




	if ( ( (DWORD)Point0->IntY   == 0x80000000 ) ||
		 ( (DWORD)Point1->IntY   == 0x80000000 ) ||
		 ( (DWORD)Point2->IntY   == 0x80000000 ) )
	{

		return;
	}

#if DO_GUARD_SLOW









#endif

	INT	MinY, MaxY, MinX, MaxX;
	MinX = MaxX = appFloor( Point0->ScreenX );
	MinY = MaxY = TriVertex[0].YFloor = Point0->IntY;

	INT	PX1 = appFloor( Point1->ScreenX );
	INT PY1 = TriVertex[1].YFloor = Point1->IntY;
	MinX  = Min(MinX,PX1);
	MaxX  = Max(MaxX,PX1);
	MinY  = Min(MinY,PY1);
	MaxY  = Max(MaxY,PY1);

    INT PX2 = appFloor( Point2->ScreenX );
    INT PY2 = TriVertex[2].YFloor = Point2->IntY;
	MinX  = Min(MinX,PX2);
	MaxX  = Max(MaxX,PX2);
	MinY  = Min(MinY,PY2);
	MaxY  = Max(MaxY,PY2);


	MinY = Max( MinY,(INT)SpanBuffer->StartY);
	MaxY = Min( MaxY,(INT)SpanBuffer->EndY);

	INT SizeX = MaxX-MinX;
	INT SizeY = MaxY-MinY;
	if ( (SizeX<1) || (SizeY<1) ) return;


	FLOAT D12y = Point1->ScreenY - Point2->ScreenY;
	FLOAT D02y = Point0->ScreenY - Point2->ScreenY;

	FLOAT TriDivisor = ( (Point0->ScreenX - Point2->ScreenX)*D12y - (Point1->ScreenX - Point2->ScreenX)*D02y);
	DWORD TriExponent;
	*(FLOAT*)&TriExponent = TriDivisor;

	FLOAT DivTriDelta = 1.0f / TriDivisor;

	if ( (TriExponent & 0x7FFFFFFF) < ( 16 << 23) )
	{

		return;
	}


	FLOAT SD12y = D12y * DivTriDelta;
	FLOAT SD02y = D02y * DivTriDelta;


	FLOAT dUdX =  (Point0->U - Point2->U)*SD12y - (Point1->U - Point2->U)*SD02y;
	FLOAT dVdX =  (Point0->V - Point2->V)*SD12y - (Point1->V - Point2->V)*SD02y;



	DWORD ExpU,ExpV;
	*(FLOAT*)&ExpU = (FLOAT)dUdX;
	*(FLOAT*)&ExpV = (FLOAT)dVdX;




	INT MipFactor = Max(( (ExpU&0x7FFFFFFF) + 0x000000 ) >> 23, ( (ExpV & 0x7FFFFFFF) + 0x000000 ) >>23);
	INT iMip = Clamp( (MipFactor-127), 0, Texture.NumMips-1 );



	FLOAT MipUScale,MipVScale;


	if ( (Texture.VScale != 1.f) || (Texture.UScale != 1.f) )
	{
		FLOAT InvTexUScale,InvTexVScale;


		if ((Texture.VScale == 2.f) && (Texture.UScale == 2.f))
		{
			InvTexUScale = 0.5;
			InvTexVScale = 0.5;
		}
		else
		{
			InvTexUScale = 1.f/Texture.UScale;
			InvTexVScale = 1.f/Texture.VScale;
		}

		MipUScale = InvTexUScale * (65536 >> iMip );
		MipVScale = InvTexVScale * (65536 >> iMip );
	}
	else
	{
		MipUScale = (65536 >> iMip );
		MipVScale = MipUScale;
	}

	dUdX *= MipUScale;
	dVdX *= MipVScale;

	TriVertex[0].Light.X = MinPositiveFloat( Point0->Light.X * GFloatScale.X , GFloatRange.X );
	TriVertex[0].Light.Y = MinPositiveFloat( Point0->Light.Y * GFloatScale.Y , GFloatRange.Y );
	TriVertex[0].Light.Z = MinPositiveFloat( Point0->Light.Z * GFloatScale.Z , GFloatRange.Z );

	TriVertex[1].Light.X = MinPositiveFloat( Point1->Light.X * GFloatScale.X , GFloatRange.X );
	TriVertex[1].Light.Y = MinPositiveFloat( Point1->Light.Y * GFloatScale.Y , GFloatRange.Y );
	TriVertex[1].Light.Z = MinPositiveFloat( Point1->Light.Z * GFloatScale.Z , GFloatRange.Z );

	TriVertex[2].Light.X = MinPositiveFloat( Point2->Light.X * GFloatScale.X , GFloatRange.X );
	TriVertex[2].Light.Y = MinPositiveFloat( Point2->Light.Y * GFloatScale.Y , GFloatRange.Y );
	TriVertex[2].Light.Z = MinPositiveFloat( Point2->Light.Z * GFloatScale.Z , GFloatRange.Z );

	FLOAT  dRdX = (TriVertex[0].Light.X - TriVertex[2].Light.X)*SD12y - (TriVertex[1].Light.X - TriVertex[2].Light.X)*SD02y;
	FLOAT  dGdX = (TriVertex[0].Light.Y - TriVertex[2].Light.Y)*SD12y - (TriVertex[1].Light.Y - TriVertex[2].Light.Y)*SD02y;
	FLOAT  dBdX = (TriVertex[0].Light.Z - TriVertex[2].Light.Z)*SD12y - (TriVertex[1].Light.Z - TriVertex[2].Light.Z)*SD02y;









	FTransTexture *PA, *PB, *PC;
	TriVertexType *TA, *TB, *TC;

	TA = &TriVertex[0];
	TB = &TriVertex[1];
	TC = &TriVertex[2];

	PA = Point0;
	PB = Point1;
	PC = Point2;

	do {
		if( TB->YFloor != TA->YFloor )
		{
			if ( TB->YFloor < TA->YFloor )
			{
				FTexSetup* Set =  Setup + TB->YFloor;

				FLOAT RDY     = 1.0f / ( PA->ScreenY - PB->ScreenY );
				FLOAT DX      =  RDY * ( PA->ScreenX - PB->ScreenX );

				FLOAT YAdj    = TB->YFloor - PB->ScreenY;
				FLOAT X       = PB->ScreenX  + YAdj * DX;

				FLOAT DU      = MipUScale * RDY * (PA->U - PB->U);
				FLOAT DV      = MipVScale * RDY * (PA->V - PB->V);


				FLOAT U       = MipUScale * PB->U + YAdj * DU;
				FLOAT V       = MipVScale * PB->V + YAdj * DV;

				FLOAT DR      = RDY * (TA->Light.X - TB->Light.X);
				FLOAT DB      = RDY * (TA->Light.Y - TB->Light.Y);
				FLOAT DG      = RDY * (TA->Light.Z - TB->Light.Z);

				FLOAT R       = TB->Light.X + YAdj * DR;
				FLOAT G       = TB->Light.Y + YAdj * DG;
				FLOAT B       = TB->Light.Z + YAdj * DB;

				DWORD Count = TA->YFloor - TB->YFloor;
				do
				{



					Set->X = appFloor(X += DX);
					Set->R = R+=DR;
					Set->G = G+=DG;
					Set->B = B+=DB;




					FLOAT AdjX = Set->X + 1 - X;


					Set->U = ((U+=DU) + dUdX*AdjX);
					Set->V = ((V+=DV) + dVdX*AdjX);

					Set++;
				} while( --Count !=0 );

			}
			else
			{
				FTexSetup* Set =  Setup + TA->YFloor;

				FLOAT RDY     =  1.0f / ( PB->ScreenY - PA->ScreenY );
				FLOAT DX      =  RDY * ( PB->ScreenX - PA->ScreenX );
				FLOAT YAdj    =  TA->YFloor - PA->ScreenY;
				FLOAT X       =  PA->ScreenX  + YAdj * DX;


				INT Count = TB->YFloor - TA->YFloor;
				do
				{
					Set->EndX = appFloor( X+=DX );
					Set++;
				} while( --Count != 0 );
			}
		}

		TA = TB;
		TB = TC;
		TC = &TriVertex[0];

		PA = PB;
		PB = PC;
		PC = Point0;

	} while (PA != Point0);



	FMipmapBase* Mip = Texture.Mips[iMip];
	GPolyC.TexBase	 = Mip->DataPtr;
	GPolyC.UBits	 = Mip->UBits;
	DWORD DHMask     = ( Mip->VSize-1 );
	GPolyC.MaskUV	 = ( Mip->VSize-1 )  +  ((0xffff0000) << (16-(DWORD)Mip->UBits));

	DWORD DU,DV;
	*(INT*)&DU = appRound(dUdX);
	*(INT*)&DV = appRound(dVdX);


	DWORD DVRotated = _rotl(DV, 16);
	GPolyC.DUV.DL   = DVRotated;
	GPolyC.DUV.DH   = ( ( DU << (16 - Mip->UBits)) & ~DHMask) + (DVRotated & DHMask);

	GPolyC.Ptr      = Frame->Screen(0,MinY);
	FTexSetup* Set  = Setup + MinY;

	GDontMaskThePolygon = !(PolyFlags & (PF_Masked|PF_Translucent|PF_Modulated));
	GTranslucent		=   PolyFlags & PF_Translucent;
	GModulated			=   PolyFlags & PF_Modulated;


	void(*Draw)() = NULL;

	if( (Viewport->ColorBytes==2) && (Viewport->Caps & CC_RGB565) )
	{
		if ( ! (PolyFlags &(PF_Masked|PF_Translucent|PF_Modulated)) )
			Draw = PentiumPolyC16Normal;
		else if ( PolyFlags & PF_Translucent)
			Draw = PentiumPolyC16Translucent;
		else if ( PolyFlags & PF_Modulated)
			Draw = PentiumPolyC16Modulated;
		else if ( PolyFlags & PF_Masked)
			Draw = PentiumPolyC16Masked;

		if (PolyFlags&(PF_Translucent|PF_Modulated) )
		{
			GPolyC.FlashR	= (3<<22);
			GPolyC.FlashG	= (3<<22);
			GPolyC.FlashB	= (3<<22);
		}
		else
		{
			GPolyC.FlashR	= (3<<22) + (GFloatFog.X* 32.0f)*(1<<11);
			GPolyC.FlashG	= (3<<22) + (GFloatFog.Y* 64.0f)*(1<< 5);
			GPolyC.FlashB	= (3<<22) + (GFloatFog.Z* 32.0f);
		}
	}
	else if ( Viewport->ColorBytes==2 )
	{
		if ( ! (PolyFlags &(PF_Masked|PF_Translucent|PF_Modulated)) )
			Draw = PentiumPolyC15Normal;
		else if ( PolyFlags & PF_Translucent)
			Draw = PentiumPolyC15Translucent;
		else if ( PolyFlags & PF_Modulated)
			Draw = PentiumPolyC15Modulated;
		else if ( PolyFlags & PF_Masked)
			Draw = PentiumPolyC15Masked;

		if (PolyFlags&(PF_Translucent|PF_Modulated) )
		{
 			GPolyC.FlashR	= (3<<22);
			GPolyC.FlashG	= (3<<22);
			GPolyC.FlashB	= (3<<22);
		}
		else
		{
			GPolyC.FlashR	= (FLOAT)(3<<22) + (GFloatFog.X* 32.0f)*(1<<10);
			GPolyC.FlashG	= (FLOAT)(3<<22) + (GFloatFog.Y* 32.0f)*(1<<5);
			GPolyC.FlashB	= (FLOAT)(3<<22) + (GFloatFog.Z* 32.0f);
		}
	}
	else if( Viewport->ColorBytes==4 )
	{
		if ( ! (PolyFlags &(PF_Masked|PF_Translucent|PF_Modulated)) )
			Draw = PentiumPolyC32Normal;
		else if ( PolyFlags & PF_Translucent)
			Draw = PentiumPolyC32Translucent;
		else if ( PolyFlags & PF_Modulated)
			Draw = PentiumPolyC32Modulated;
		else if ( PolyFlags & PF_Masked)
			Draw = PentiumPolyC32Masked;

		if (PolyFlags&(PF_Translucent|PF_Modulated) )
		{
			GPolyC.FlashR	= (3<<22);
			GPolyC.FlashG	= (3<<22);
			GPolyC.FlashB	= (3<<22);
		}
		else
		{
			GPolyC.FlashR	= (FLOAT)(3<<22) + GFloatFog.X * 256.0f;
			GPolyC.FlashG	= (FLOAT)(3<<22) + GFloatFog.Y * 256.0f;
			GPolyC.FlashB	= (FLOAT)(3<<22) + GFloatFog.Z * 256.0f;

		}
	}



	GPolyC.DR  = dRdX;
	GPolyC.DG  = dGdX;
	GPolyC.DB  = dBdX;


	FSpan** Index   = SpanBuffer->Index + MinY - SpanBuffer->StartY;

	DWORD UShift = 16-Mip->UBits;

	for( INT Y=MinY; Y<MaxY; Y++,Set++, GPolyC.Ptr.PtrBYTE+= GByteStride )
	{
		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{

			GPolyC.X0 = Set->X;
			GPolyC.X1 = Set->EndX;

			if( GPolyC.X1 > Span->End )
				GPolyC.X1 = Span->End;

			if( GPolyC.X0 >= Span->Start )
			{

				if( GPolyC.X1 > GPolyC.X0 )
				{
					GPolyC.R		= Set->R;
					GPolyC.G		= Set->G;
					GPolyC.B		= Set->B;
					DWORD U			= appRound( Set->U );
					DWORD V			= appRound( Set->V );
					DWORD VRotated  = _rotl(V, 16);
					GPolyC.UV.DL    = VRotated;
					GPolyC.UV.DH    = (( U << UShift) & ~DHMask) + (VRotated & DHMask);
					Draw();
				}
			}
			else
			{
				GPolyC.X0 = Span->Start;

				if( GPolyC.X1 > GPolyC.X0 )
				{

					FLOAT XStep		= GPolyC.X0 - Set->X;
					GPolyC.R		= Set->R  + XStep*dRdX;
					GPolyC.G		= Set->G  + XStep*dGdX;
					GPolyC.B		= Set->B  + XStep*dBdX;
					DWORD U			= appRound( Set->U + XStep*dUdX );
					DWORD V			= appRound( Set->V + XStep*dVdX );
					DWORD VRotated  = _rotl(V, 16);
					GPolyC.UV.DL    = VRotated;
					GPolyC.UV.DH    = (( U << UShift) & ~DHMask) + (VRotated & DHMask);
					Draw();
				}
			}
		}
	}

	unguardSlow;
}






// Draws a polygon of up to seven points as a fan of Gouraud-shaded triangles,
// with the palette converted (and cached) for the CPU in use.
// FUNCTION: SOFTDRV 0x10D09FD0
void USoftwareRenderDevice::DrawGouraudPolygon( FSceneNode* Frame, FTextureInfo& Texture, FTransTexture** Pts, INT NumPts, DWORD PolyFlags, FSpanBuffer* SpanBuffer )
{
	guard(USoftwareRenderDevice::DrawGouraudPolygon);


	if( Viewport->SizeY > MaximumYScreenSize )
		return;

	guardSlow(SpanBufferPrepare);

	if ( !SpanBuffer )
	{
		static INT SavedX=0, SavedY=0;
		static FSpanBuffer TempSpanBuffer;
		static FSpan *SpanIndex[MaximumYScreenSize], DefaultSpan;
		if( SavedX!=Viewport->SizeX || SavedY!=Viewport->SizeY )
		{
			SavedX = Viewport->SizeX;
			SavedY = Viewport->SizeY;
			TempSpanBuffer.Index  = SpanIndex;
			TempSpanBuffer.StartY = 0;
			TempSpanBuffer.EndY   = Viewport->SizeY;
			DefaultSpan.Start = 0;
			DefaultSpan.End   = Viewport->SizeX;
			DefaultSpan.Next  = 0;
			for( INT i=0; i<Viewport->SizeY; i++ ) SpanIndex[i]  = &DefaultSpan;
		}
		SpanBuffer = &TempSpanBuffer;
	}
	unguardSlow;












	FCacheItem* Item=NULL;

	guardSlow(PreparePalette);

	if ( GIsMMX )
	{
		guardSlow(USoftwareRenderDevice::SetupMMXPalette);

		QWORD CacheID = (Texture.PaletteCacheID&~(QWORD)255) | CID_PolyMMXPalette;


		MMXColors = (FMMX*)GCache.Get( CacheID, Item );
		if( !MMXColors )
		{

			MMXColors = (FMMX*)GCache.Create( CacheID, Item, NUM_PAL_COLORS * sizeof(FMMX) );


			for( int i=0; i<NUM_PAL_COLORS; i++ )
			{

				MMXColors[i].R = (INT)Texture.Palette[i].B << 7;
				MMXColors[i].G = (INT)Texture.Palette[i].G << 7;
				MMXColors[i].B = (INT)Texture.Palette[i].R << 7;
				MMXColors[i].A = 0;


			}
		}
		unguardSlow;

	}
	else
	{

		QWORD CacheID = (Texture.PaletteCacheID&~(QWORD)255) + CID_PolyPalette + 65536 * Viewport->ByteID();


		FloatPalBase = (FLOAT*)GCache.Get(CacheID,Item);

		if( !FloatPalBase )
		{
			FloatPalBase = (FLOAT*)GCache.Create(CacheID,Item,NUM_PAL_COLORS * 4 * sizeof(FLOAT));
			FColor* Colors  = Texture.Palette;


			if( Viewport->ColorBytes==2 && (Viewport->Caps & CC_RGB565) )
			{
				for( int i=0; i<NUM_PAL_COLORS; i++ )
				{
					FloatPalBase[i*4+0] = Colors[i].R * (FLOAT)(0x10000 / 256.0);
					FloatPalBase[i*4+1] = Colors[i].G * (FLOAT)(0x00800 / 256.0);
					FloatPalBase[i*4+2] = Colors[i].B * (FLOAT)(0x00020 / 256.0);
				}
			}
			else if( Viewport->ColorBytes==2 )
			{
				for( int i=0; i<NUM_PAL_COLORS; i++ )
				{
					FloatPalBase[i*4+0] = Colors[i].R * (FLOAT)(0x08000 / 256.0);
					FloatPalBase[i*4+1] = Colors[i].G * (FLOAT)(0x00400 / 256.0);
					FloatPalBase[i*4+2] = Colors[i].B * (FLOAT)(0x00020 / 256.0);
				}
			}
			else if( Viewport->ColorBytes==4 )
			{
				for( int i=0; i<NUM_PAL_COLORS; i++ )
				{
					FloatPalBase[i*4+0] = Colors[i].R;
					FloatPalBase[i*4+1] = Colors[i].G;
					FloatPalBase[i*4+2] = Colors[i].B;
				}
			}
		}
	}

	unguardSlow;





	guardSlow(CallPolyDrawing);

	typedef void (USoftwareRenderDevice::*DrawTrianglePtr)(FSceneNode* Frame,FTextureInfo& Texture, DWORD PolyFlags, FSpanBuffer* SpanBuffer);

	DrawTrianglePtr TriangleFunc;

	if (GIsMMX)
		TriangleFunc = MMXFlashTriangle;
	else
		TriangleFunc = PentiumFlashTriangle;


	// Draw the polygon as a fan of triangles around its first point.
	Point0 = Pts[0];
	Point1 = Pts[1];
	Point2 = Pts[2];
	(this->*TriangleFunc)( Frame, Texture, PolyFlags, SpanBuffer );
	if( NumPts>3 )
	{
		Point1 = Pts[2];
		Point2 = Pts[3];
		(this->*TriangleFunc)( Frame, Texture, PolyFlags, SpanBuffer );
		if( NumPts>4 )
		{
			Point1 = Pts[3];
			Point2 = Pts[4];
			(this->*TriangleFunc)( Frame, Texture, PolyFlags, SpanBuffer );
			if( NumPts>5 )
			{
				Point1 = Pts[4];
				Point2 = Pts[5];
				(this->*TriangleFunc)( Frame, Texture, PolyFlags, SpanBuffer );
				if( NumPts==7 )
				{
					Point1 = Pts[5];
					Point2 = Pts[6];
					(this->*TriangleFunc)( Frame, Texture, PolyFlags, SpanBuffer );
				}
			}
		}
	}

	unguardSlow;

	Item->Unlock();
	unguard;
}

// Distance fog is not supported by this device.
// FUNCTION: SOFTDRV 0x10D0A720
void USoftwareRenderDevice::SetFogActive( UBOOL bActive, UBOOL bBlack )
{
}

// FUNCTION: SOFTDRV 0x10D0A740
UBOOL USoftwareRenderDevice::SetFogDistance( FLOAT Distance, FColor Color )
{
	return 0;
}

// Sets how translucent polygons blend with the screen: Ratio of the
// polygon's colour, the rest of what is already there.
// FUNCTION: SOFTDRV 0x10D0A760
UBOOL USoftwareRenderDevice::SetBlendRatio( FLOAT Ratio )
{
	guard(USoftwareRenderDevice::SetBlendRatio);
	if( Ratio < 0.f )
		GBlendRatio = 0.f;
	else if( Ratio < 1.f )
		GBlendRatio = Ratio;
	else
		GBlendRatio = 1.f;
	MMXBlend.R = MMXBlend.G = MMXBlend.B = MMXBlend.A = Clamp( (INT)(Ratio*255.f), 0, 255 );
	MMXInvBlend.R = MMXInvBlend.G = MMXInvBlend.B = MMXInvBlend.A = 255 - MMXBlend.R;
	return 1;
	unguard;
}

// No depth buffer here: the bias and the depth test are ignored.
// FUNCTION: SOFTDRV 0x10D0A840
UBOOL USoftwareRenderDevice::SetDepthBias( FLOAT Bias )
{
	return 0;
}

// FUNCTION: SOFTDRV 0x10D0A860
UBOOL USoftwareRenderDevice::SetZBufferTest( EZBufferTest Test )
{
	return 0;
}





