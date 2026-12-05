/*=============================================================================
	DrawSurf.cpp: lit, texture-mapped BSP surfaces (DrawComplexSurface) and
	the tables its inner loops use.
=============================================================================*/

#include "SoftDrvPrivate.h"
#include <stdlib.h>
#include <math.h>





#pragma pack(8)
#pragma warning( disable : 4035 )
#pragma warning( disable : 4799 )
#pragma warning( disable : 4505 )

#define FixedMult   (65536.f)
#define FixedBits   (16)


#define PERSPECTIVEACCURACY 1.58

#define MAXPERSPSUBDIVSIZE 256





#define INDICATOR    0
#define MIPINDICATOR 0
#define ALPHAFOG     1



#define  DOALIGN16  align 16










struct FMipSetup
{
	FMMX			Mask;
	FMMX            RMask;
	FMMX			Mult;
	FMMX            HybridShift;
	FMMX            HybridMask;
	DWORD			USize;
	FRainbowPtr		Data;
	struct FTexSetup* (*Func)( struct FTexSetup* Setup );
	INT             TexVRotate;
	INT             TexURotate;
	INT             TexVScale;
	INT             TexUScale;
	INT				LVShift;
	INT				HUShift;
};

struct FLightMipSetup
{
	FMMX			Mask;
	FMMX			RMask;
	FMMX			Mult;
	DWORD			USize;
	FRainbowPtr		Data;
	FRainbowPtr     FogData;
	INT				LVShift;
	INT				LVShift3;
	INT				HUShift;


	FLOAT			VScale8;
	FLOAT			VScale;
	FLOAT			UScale8;
	FLOAT			UScale;
	struct FTexSetup* (*Func)( struct FTexSetup* Setup );
};


static FMipSetup		Mips[12];
static FLightMipSetup	LightMip;









































struct FTexSetup
{
	INT  	X;
	void*   CoSetup;
	FMMX	Tex, Lit;






	void InitTexPentium( INT InX, FMipSetup* Mip, DWORD U, DWORD V )
	{
    	X	   = InX;
		DWORD VRotated = _rotl(V, Mip->LVShift);
		Tex.DL  = VRotated;
		Tex.DH  = ((U << Mip->HUShift) & Mip->RMask.DH) + ( VRotated & Mip->Mask.DH);
	}

	void InitLightPentium( DWORD U, DWORD V )
	{
		DWORD VRotated = _rotl(V, LightMip.LVShift);
		Lit.DL = VRotated;
		Lit.DH = ((U<<LightMip.HUShift)& LightMip.RMask.DH) + ( VRotated & LightMip.Mask.DH );
	}

	void InitLightPentiumDelta( DWORD U, DWORD V )
	{
		DWORD VRotated = _rotl(V, LightMip.LVShift);
		Lit.DL = VRotated;
		Lit.DH = ((U<<LightMip.HUShift)&  LightMip.RMask.DH) + ( VRotated & LightMip.Mask.DH );
	}










	void InitTexMMX( INT InX, FMipSetup* Mip, DWORD U, DWORD V)
	{
		X	   =  InX;
		Tex.DL = _rotl(V, Mip->TexVRotate);
		Tex.DH = _rotl(U, Mip->TexURotate);
	}

	void InitLightMMX( FLOAT UF, FLOAT VF )
	{
		Lit.DL = appRound( UF * LightMip.UScale );
		Lit.DH = appRound( VF * LightMip.VScale );
	}

	void InitLightMMXDelta( FLOAT UF, FLOAT VF )
	{
		Lit.DL = appRound( UF * LightMip.UScale8);
		Lit.DH = appRound( VF * LightMip.VScale8);
	}

};


typedef FTexSetup* (*FTexturePassFunction)( FTexSetup* Setup );

union FTexSetupUnion
{
	BYTE*                   PtrBYTE;
	void*					PtrVOID;
	FTexSetup*				PtrFTexSetup;

	INT*					PtrINT;
	DWORD*					PtrDWORD;
	FMMX*                   PtrFMMX;
	FTexturePassFunction*	PtrFTexturePassFunction;
};







#define NUMSIZE FLOAT
#define FinalShift  4
#define TRANS 0
#define TESTCLAMP 0


#define UNLITLEVEL 	 0x3F
#define PALSHADES_R  64+4
#define PALSHADES_G  64+4
#define PALSHADES_B  64+4
#define LIGHTSHADES 128
#define SHADE_G  ( 0 )
#define SHADE_R  ( PALSHADES_G  )
#define SHADE_B  ( PALSHADES_G  +  PALSHADES_R )
#define SAFEHEAPLIMIT 0x18000
#define SETUPHEAPSIZE 0x20000

#define MMX16RGBSHIFT 5
#define MMX15RGBSHIFT 6



static INT KernelDU[4]={  2, 14,  6, 10 };
static INT KernelDV[4]={ 14,  6, 10,  2 };
static INT SubScaleTable[258];



static BYTE			TexSetupHeap[SETUPHEAPSIZE];
static FLOAT		DivTable[256+2];
static DWORD        Colors[NUM_PAL_COLORS];
static FMMX         MMXFlashOffset13, MMXFlashCompress;
static FMMX         MMXFlashDither0, MMXFlashDither1;
static FMMX         MMXTempFogDelta;


static DWORD		SavedCaps;
static DWORD        SavedMMXState;
static FMipSetup*	MipTbl[512];



static FMMX         PrevLitCoordinate;
static DWORD        UnlitPentiumValue;
static FMMX         UnlitMMXValue;
static FMMX         MMXLit;
static FMMX         MMXLitDelta;
static FMMX         MMXCoShift;
static FMMX         MMXCoMask;
static FMMX         MMXFogDelta;
static FMMX         MMXCoorDelta;
static FMMX         MMX14Bits;
static FMMX         KnightA0,KnightA1, KnightB0,KnightB1;
static DWORD        NextXStore;
static DWORD        NX;
static DWORD        PX;

static QWORD		MMX15REDBLUE = 0x00f800f800f800f8;
static QWORD		MMX15GREEN   = 0x0000f8000000f800;
static QWORD		MMX15MULFACT = 0x2000000820000008;

static QWORD		MMX16REDBLUE = 0x00f800f800f800f8;
static QWORD		MMX16GREEN   = 0x0000fC000000fC00;
static QWORD		MMX16MULFACT = 0x2000000420000004;








static QWORD		MMX15DitherEvenA = 0x0506060700000000;
static QWORD		MMX15DitherOddA  = 0x0000000006050607;
static QWORD		MMX15DitherEvenB = 0x0102030204030405;
static QWORD		MMX15DitherOddB  = 0x0403040501010203;

static QWORD		MMX15CleanRed      = 0x000000FF000000FF;
static QWORD		MMX15CleanGreenRed = 0x0000FFFF0000FFFF;

static QWORD		MMX16CleanRed      = 0x000000FF000000FF;
static QWORD		MMX16CleanGreenRed = 0x0000FFFF0000FFFF;

static QWORD		MMX16DitherEvenA = 0x0606030600000000;
static QWORD		MMX16DitherOddA  = 0x0000000006060306;
static QWORD		MMX16DitherEvenB = 0x0202020204040204;
static QWORD		MMX16DitherOddB  = 0x0404020402020102;


static FTexSetupUnion SetupWalker;
static FTexSetupUnion PhotonSetupWalker;
static FMMX         MMXDeltaAdjust[16];

static FMMX*        MMXColors;
static DWORD		LightUBits;


static FRainbowPtr	ScreenDest;
static DWORD		SavedEBP,SavedESP;
static INT          Sub;
static DWORD        TexSetup;


static FMMX         Photon[ MaximumXScreenSize * 2 ];



static BYTE         Shade[ LIGHTSHADES * 256 ];






// Rebuilds the MMX palette tables for the current brightness and flash.
// FUNCTION: SOFTDRV 0x10D0C060
void USoftwareRenderDevice::InitMMXFlashes( FLOAT Brightness, INT ColorBytes, DWORD Caps)
{
	guardSlow(USoftwareRenderDevice::InitMMXFlashes);







	double Scale = (0.50f + Brightness)*(double)(0x3FFF)/(double)(0x80);



	DWORD FR = appRound( Scale * FlashScale.Z );
	DWORD FG = appRound( Scale * FlashScale.Y );
	DWORD FB = appRound( Scale * FlashScale.X );

	MMXFlashCompress.R = Clamp( FR ,(DWORD)0x0, (DWORD)0x7FFF);
	MMXFlashCompress.G = Clamp( FG ,(DWORD)0x0, (DWORD)0x7FFF);
	MMXFlashCompress.B = Clamp( FB ,(DWORD)0x0, (DWORD)0x7FFF);
	MMXFlashCompress.A = 0;




	MMXFlashOffset13.R = ((DWORD)FlashFog.Z << 4);
	MMXFlashOffset13.G = ((DWORD)FlashFog.Y << 4);
	MMXFlashOffset13.B = ((DWORD)FlashFog.X << 4);
	MMXFlashOffset13.A = 0;


	FLOAT UnlitLight = (Brightness + 0.5f) * (FLOAT)(UNLITLEVEL << 7) / (FLOAT)(0x80);

	UnlitMMXValue.R = Clamp( appRound(UnlitLight * FlashScale.X) ,0,0x7FFF);
	UnlitMMXValue.G = Clamp( appRound(UnlitLight * FlashScale.Y) ,0,0x7FFF);
	UnlitMMXValue.B = Clamp( appRound(UnlitLight * FlashScale.Z) ,0,0x7FFF);
	UnlitMMXValue.A = 0;

	unguardSlow;
}














// Rebuilds the non-MMX colour tables for the current brightness and flash.
// FUNCTION: SOFTDRV 0x10D0C280
void USoftwareRenderDevice::InitColorTables( FLOAT Brightness, INT ColorBytes, DWORD Caps)
{
	guardSlow(USoftwareRenderDevice::InitColorTables);















	FLOAT Scale = (0.50f + Brightness) * 8.0 / (128.0 * 128.0);

	DWORD UnlitValue = Clamp( appRound( (FLOAT)UNLITLEVEL * (0.50f + Brightness) ),0,127);
	UnlitPentiumValue = UnlitValue + (UnlitValue << 8) + (UnlitValue <<16) + (UnlitValue << 24);

	int FogR  = appRound( FlashFog.X * (double)( 1<<20 ) );
	int FogG  = appRound( FlashFog.Y * (double)( 1<<20 ) );
	int FogB  = appRound( FlashFog.Z * (double)( 1<<20 ) );

	int D_ScaleR = appRound( Scale * FlashScale.X * (double)(1 << 20));
	int D_ScaleG = appRound( Scale * FlashScale.Y * (double)(1 << 20));
	int D_ScaleB = appRound( Scale * FlashScale.Z * (double)(1 << 20));

	int ScaleR = 0;
	int ScaleG = 0;
	int ScaleB = 0;

	for( int Light=0; Light< LIGHTSHADES; Light++ )
	{
		int HighLight = Light * 256;

		int ValR = FogR;
		int ValG = FogG;
		int ValB = FogB;

		if( ColorBytes == 4 )
		{
			for( int Tex=0; Tex<(64+4); Tex++ )
			{
				Shade[SHADE_R + Tex + HighLight] = Min( ( ValR += ScaleR)>>20 ,0xff );
				Shade[SHADE_G + Tex + HighLight] = Min( ( ValG += ScaleG)>>20 ,0xff );
				Shade[SHADE_B + Tex + HighLight] = Min( ( ValB += ScaleB)>>20 ,0xff );
			}
		}
		else if( Caps & CC_RGB565 )
		{
			for( int Tex=0; Tex<(64+4); Tex++ )
			{
				Shade[SHADE_R + Tex + HighLight] = Min( ( ValR += ScaleR)>>(20+3 ),0x1f ) << 3;
				Shade[SHADE_G + Tex + HighLight] = Min( ( ValG += ScaleG)>>(20+2 ),0x3f );
				Shade[SHADE_B + Tex + HighLight] = Min( ( ValB += ScaleB)>>(20+3 ),0x1f );
			}
		}
		else
		{
			for( int Tex=0; Tex<(64+4); Tex++ )
			{
				Shade[SHADE_R + Tex + HighLight] = Min( ( ValR += ScaleR)>>(20+3 ),0x1f ) << 2;
				Shade[SHADE_G + Tex + HighLight] = Min( ( ValG += ScaleG)>>(20+3 ),0x1f );
				Shade[SHADE_B + Tex + HighLight] = Min( ( ValB += ScaleB)>>(20+3 ),0x1f );
			}
		}

		ScaleR += D_ScaleR;
		ScaleG += D_ScaleG;
		ScaleB += D_ScaleB;

	}
	unguardSlow;
}







static QWORD LightOSTable[12][4];
// Fills the subdivision scale table.
// DISCARDED: SOFTDRV
static void SetupOverSampling()
{
	guardSlow(SetupOverSampling);
	QWORD Tmp[4];
	for (int ubits = 0; ubits < 12; ubits++)
	{
		for( int j,i=0; i<4; i++ )
			Tmp[i] = ((QWORD)KernelDV[i] << (32-4)) + ((QWORD)KernelDU[i] << (64-4-ubits));

		for( i=0,j=3; i<4; j=i++ )
			LightOSTable[ubits][i] = Tmp[i] - Tmp[j];
	}
	unguardSlow;
}


// Sets the texel offsets used to dither texture coordinates.
// DISCARDED: SOFTDRV
static inline void InitBilinearKernel(INT UBits)
{




























	INT FuzzFracBits = 4;

	INT UDitherShift = 20 - UBits - FuzzFracBits;
	INT VDitherShift = 20 - FuzzFracBits;







	enum{
		A_U =  -4,
		A_V =  -8 ,

		B_U =  -8 ,
		B_V =   0,

		C_U =   0,
		C_V =  +4,

		D_U =  +4,
		D_V =  -4,
	};


	KnightA0.IH		= A_U << UDitherShift;
	KnightA1.IH		= B_U << UDitherShift;
	KnightA0.IL		= A_V << VDitherShift;
	KnightA1.IL		= B_V << VDitherShift;


	KnightB0.IH		= C_U << UDitherShift;
	KnightB1.IH		= D_U << UDitherShift;
	KnightB0.IL		= C_V << VDitherShift;
	KnightB1.IL		= D_V << VDitherShift;

}


// Clears the dither offsets (no texture smoothing).
// DISCARDED: SOFTDRV
static inline void EraseBilinearKernel()
{

	KnightA0.IH	    = 0;
	KnightA1.IH		= 0;
	KnightA0.IL		= 0;
	KnightA1.IL		= 0;

	KnightB0.IH		= 0;
	KnightB1.IH		= 0;
	KnightB0.IL		= 0;
	KnightB1.IL		= 0;
}





// One-time setup of the surface renderer's tables.
// FUNCTION: SOFTDRV 0x10D0C580
void USoftwareRenderDevice::InitDrawSurf()
{
	guardSlow(InitSoft);


	MMX14Bits.Q = 0x3F803F803F803F80;



	DivTable[0]=0.0;
	for(INT i=1; i<ARRAY_COUNT(DivTable); i++ )
		DivTable[i] = FixedMult/i;


	for( i=0; i<512; i++ )
		MipTbl[i] = &Mips[Clamp( i - 0x85, 0, (INT)ARRAY_COUNT(Mips)-1 )];

	for (i = 0; i<16; i++)
	{
		DWORD Factor;
		if (i<2) Factor = 0.0;
 			else Factor = appRound( (double)0x7FFF * (double)1.0/((double)i - 1.0) );

		MMXDeltaAdjust[i].R  =  Factor;
		MMXDeltaAdjust[i].G  =  Factor;
		MMXDeltaAdjust[i].B  =  Factor;
		MMXDeltaAdjust[i].A  =  Factor;
	}

	SetupOverSampling();




































































	unguardSlow;
}












// Light pass for unlit surfaces: nothing to do.
// DISCARDED: SOFTDRV
static FTexSetup* NoLightPass( FTexSetup* Setup )
{
	guardSlow(NoLightPass);

	while( (Setup++)->X );
	return Setup;

	unguardSlow;
}





static QWORD LightOS[4]={0,0,0,0};

// Packs one light value for the non-MMX inner loops.
// DISCARDED: SOFTDRV
static inline DWORD LightPentium( FMMX Lit )
{

#if !ASM

	FMMX A,B,C,D;
	A.Q = Lit.Q;
	B.Q = A.Q + LightOS[1];
	C.Q = B.Q + LightOS[2];
	D.Q = C.Q + LightOS[3];

	DWORD L1
	=	LightMip.Data.PtrDWORD
			[	((A.DH                 ) >> (32-LightUBits))
			+	((A.DH&LightMip.Mask.DL) << (   LightUBits)) ]
	+	LightMip.Data.PtrDWORD
			[	((B.DH                 ) >> (32-LightUBits))
			+	((B.DH&LightMip.Mask.DL) << (   LightUBits)) ];
	DWORD L2
	=	LightMip.Data.PtrDWORD
			[	((C.DH                 ) >> (32-LightUBits))
			+	((C.DH&LightMip.Mask.DL) << (   LightUBits)) ]
	+	LightMip.Data.PtrDWORD
			[	((D.DH                 ) >> (32-LightUBits))
			+	((D.DH&LightMip.Mask.DL) << (   LightUBits)) ];

	return  (((L1&0xfefefe)+(L2&0xfefefe))/4) & 0x7f7f7f;

#else
	__asm
	{
		mov [SavedESP], esp
		mov [SavedEBP], ebp

		mov ebx, [Lit.DL]
		mov esi, [Lit.DH]
		mov edi, [LightMip.Mask.DL]
		mov ebp, [LightMip.Data]
		mov ecx, dword ptr [LightUBits]

		mov edx, edi
		and edx, esi
		rol edx, cl

		add ebx, [DWORD PTR LightOS +  8]
		adc esi, [DWORD PTR LightOS + 12]

		mov eax, [ebp + edx*4]

		mov edx, edi
		and edx, esi
		rol edx, cl

		add ebx, [DWORD PTR LightOS+16]
		adc esi, [DWORD PTR LightOS+20]

		mov esp, [ebp + edx*4]

		mov edx, edi
		and edx, esi
		lea eax, [eax + esp + 0x010101]
		rol edx, cl

		add ebx, [DWORD PTR LightOS+24]
		adc esi, [DWORD PTR LightOS+28]

		mov esp, [ebp + edx*4]

		mov edx, edi
		and edx, esi
		rol edx, cl

		add ebx, [DWORD PTR LightOS+0]
		adc esi, [DWORD PTR LightOS+4]

		mov edx, [ebp + edx*4]

		and eax, 0xfefefe
		lea esp, [esp + edx + 0x010101]
		and esp, 0xfefefe

		add eax, esp
		mov esp, [SavedESP]
		shr eax, 2
		mov ebp, [SavedEBP]
		and eax,0x7f7f7f
	}
#endif
}






// Non-MMX light pass: interpolates the light map along a span.
// DISCARDED: SOFTDRV
static FTexSetup* LightPassPentium( FTexSetup* Setup )
{
	FMMX Lit        = Setup->Lit;
	DWORD RGB       = LightPentium( Lit );
	INT X           = Setup->X;






	while( (++Setup)->X )
	{
		FMMX LitD = Setup->Lit;
		INT  NX   = X + Setup->X;



		#if  !ASM
		while( X+8 <= NX )
		{
			Lit.Q                          += LitD.Q;
			Photon[X+0].DL = Photon[X+1].DL = RGB;
			DWORD NextRGB                   = LightPentium( Lit );
			DWORD D12                       = ((RGB + NextRGB) & 0xfefefe) >> 1;
			Photon[X+4].DL = Photon[X+5].DL =   D12;
			Photon[X+2].DL = Photon[X+3].DL = ((D12 +     RGB) & 0xfefefe) >> 1;
			Photon[X+6].DL = Photon[X+7].DL = ((D12 + NextRGB) & 0xfefefe) >> 1;
			RGB                             = NextRGB;
			X += 8;
		}
		#else
		while ( X+8 <= NX )
		{
			Lit.Q	+= LitD.Q;
			DWORD NextRGB  = LightPentium (Lit);



			__asm
			{


				mov esi, offset Photon
				mov edi, X
				mov eax, RGB
				mov ebx, NextRGB
				mov ecx, eax


				add  ecx,ebx

				mov [esi+edi*8 + 0*8], eax
				and  ecx,0x00fefefe

				mov [esi+edi*8 + 1*8], eax
				shr  ecx,1

				add  ebx,ecx
				add  eax,ecx

				mov  [esi+edi*8+ 4*8],ecx
				and  eax,0x00fefefe

				mov  [esi+edi*8+ 5*8],ecx
				shr  eax,1

				mov  [esi+edi*8+ 2*8],eax
				and  ebx, 0x00fefefe

				mov  [esi+edi*8+ 3*8],eax
				shr  ebx,1

				mov  [esi+edi*8+ 6*8],ebx
				mov  [esi+edi*8+ 7*8],ebx


			}
			RGB		= NextRGB;
			X += 8;
		}
		#endif




		if (Setup->X)
		{
			if( X < NX )
			{
				LitD.SQ >>= 1;
				do
				{
					Lit.Q						   += LitD.Q;
					Photon[X+0].DL = Photon[X+1].DL = RGB;
					DWORD NextRGB					= LightPentium( Lit );
					Photon[X+2].DL = Photon[X+3].DL = ((RGB + NextRGB) & 0xfefefe) >> 1;
					RGB								= NextRGB;
					X += 4;
				} while( X < NX );
			}
		}
		else
		{
			if( X < NX )
			{
				do
				{
					Photon[X+0].DL = Photon[X+1].DL = Photon[X+2].DL = Photon[X+3].DL = RGB;
					X += 4;
				} while( X < NX );
			}
		}

	}
	return Setup;
}







#if ASM







#define TEXTUREPASS_MACRO(ubits,imip) \
	static FTexSetup* TexturePass##ubits##_##imip( FTexSetup* Setup ) \
	{ \
		  \
		  \
		  \
		  \
		  \
		  \
		  \
		  \
		__asm mov eax, [Setup] \
		\
		__asm mov [SavedESP], esp \
		__asm mov [SavedEBP], ebp \
		\
		__asm mov edi, [eax]FTexSetup.X \
		__asm mov ebx, [eax]FTexSetup.Tex.DL \
		\
		__asm mov esi, [eax]FTexSetup.Tex.DH \
		__asm add eax, SIZE FTexSetup \
		\
		__asm mov [TexSetup], eax \
		__asm mov ecx, [eax]FTexSetup.X \
		\
		__asm Loop1: \
			__asm mov ebp, [eax]FTexSetup.Tex.DL \
			__asm mov esp, [eax]FTexSetup.Tex.DH \
			\
			__asm mov eax, [Mips.Mask.DL + imip*SIZE FMipSetup] \
			__asm add ecx, edi \
			\
			__asm mov edx, [DWORD PTR Mips.Data + imip*SIZE FMipSetup] \
			__asm and eax, esi \
			\
			__asm rol eax, ubits \
			__asm mov [NX], ecx \
			\
			__asm Loop2: \
				__asm xor ecx,ecx \
				__asm add ebx, ebp \
				\
				__asm adc esi, esp \
				__asm mov cl, [eax + edx] \
				\
				__asm mov eax, [Mips.Mask.DL + imip*SIZE FMipSetup] \
				__asm inc edi \
				\
				__asm mov ecx, [Colors + ecx*4] \
				__asm and eax, esi \
				\
				__asm rol eax, ubits \
				__asm mov [DWORD PTR Photon - 4 + edi*8], ecx \
				\
				__asm mov  ecx, [NX] \
				\
				__asm cmp  edi, ecx \
				__asm jl   Loop2 \
			__asm mov eax, [TexSetup] \
			\
			__asm add eax, SIZE FTexSetup \
			\
			__asm mov [TexSetup], eax \
			\
			__asm mov ecx, [eax]FTexSetup.X \
			\
			__asm cmp ecx, 0 \
			__asm jnz Loop1 \
		__asm mov esp, [SavedESP] \
		__asm mov ebp, [SavedEBP] \
	}
#else
#define TEXTUREPASS_MACRO(ubits,imip) \
	static FTexSetup* TexturePass##ubits##_##imip( FTexSetup* Setup ) \
	{ \
		FMMX Tex = Setup->Tex; \
		INT  X   = Setup->X; \
		while( (++Setup)->X ) \
		{ \
			INT NX    = X+Setup->X; \
			FMMX DTex = Setup->Tex; \
			do \
			{ \
				Photon[X].DH \
				=	Colors \
				[	Mips[imip].Data.PtrBYTE \
					[	((Tex.DH&Mips[imip].Mask.DL)>>(32-ubits)) \
					+	((Tex.DH&Mips[imip].Mask.DL)<<(ubits   )) ] ]; \
				Tex.Q += DTex.Q; \
			} while( ++X < NX ); \
			 \
			X = NX; \
		} \
		return Setup; \
	}
#endif


#define TEXTUREPASS_MIP(imip) \
	TEXTUREPASS_MACRO(0,imip)  TEXTUREPASS_MACRO(1,imip)  TEXTUREPASS_MACRO(2, imip) TEXTUREPASS_MACRO(3, imip) \
	TEXTUREPASS_MACRO(4,imip)  TEXTUREPASS_MACRO(5,imip)  TEXTUREPASS_MACRO(6, imip) TEXTUREPASS_MACRO(7, imip) \
	TEXTUREPASS_MACRO(8,imip)  TEXTUREPASS_MACRO(9,imip)  TEXTUREPASS_MACRO(10,imip) TEXTUREPASS_MACRO(11,imip)

	TEXTUREPASS_MIP(0 ) TEXTUREPASS_MIP(1 ) TEXTUREPASS_MIP(2 ) TEXTUREPASS_MIP(3 )
	TEXTUREPASS_MIP(4 ) TEXTUREPASS_MIP(5 ) TEXTUREPASS_MIP(6 ) TEXTUREPASS_MIP(7 )
	TEXTUREPASS_MIP(8 ) TEXTUREPASS_MIP(9 ) TEXTUREPASS_MIP(10) TEXTUREPASS_MIP(11)

#define TEXTUREPASS_TBL_MIP(imip) \
{ \
	TexturePass0_##imip,  TexturePass1_##imip,  TexturePass2_##imip,  TexturePass3_##imip,  \
	TexturePass4_##imip,  TexturePass5_##imip,  TexturePass6_##imip,  TexturePass7_##imip,  \
	TexturePass8_##imip,  TexturePass9_##imip,  TexturePass10_##imip, TexturePass11_##imip, \
}
static FTexturePassFunction TexturePassFunctions[16][16] =
{
	TEXTUREPASS_TBL_MIP(0 ), TEXTUREPASS_TBL_MIP(1 ), TEXTUREPASS_TBL_MIP(2 ), TEXTUREPASS_TBL_MIP(3 ),
	TEXTUREPASS_TBL_MIP(4 ), TEXTUREPASS_TBL_MIP(5 ), TEXTUREPASS_TBL_MIP(6 ), TEXTUREPASS_TBL_MIP(7 ),
	TEXTUREPASS_TBL_MIP(8 ), TEXTUREPASS_TBL_MIP(9 ), TEXTUREPASS_TBL_MIP(10), TEXTUREPASS_TBL_MIP(11),
};












#if !ASM

// Writes a finished span to the screen (16).
// DISCARDED: SOFTDRV
static void MergePass16( INT Y, INT X, INT InnerX )
{
#if 0
	do
	{

	ScreenDest.PtrWORD[X+0] =
		Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]       +
		Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] *  32 +
   	    Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] * 256 ;
	}
	while( ++X < InnerX );

#else

	enum {DITHERSTEP  = 1};

	if( Y & 1 )
	{
		if( X & 1 )
		{
    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 3*DITHERSTEP   + SHADE_B  + Photon[X].SB2 + Photon[X].SB1*256]       +
        		Shade[ 0*DITHERSTEP   + SHADE_G  + Photon[X].SG2 + Photon[X].SG1*256] *  32 +
           	    Shade[ 2*DITHERSTEP   + SHADE_R  + Photon[X].SR2 + Photon[X].SR1*256] * 256 ;

			X++;
		}
		while( X+1 < InnerX )
		{
			DWORD LR = Photon[X].SR1*256;
			DWORD LG = Photon[X].SG1*256;
			DWORD LB = Photon[X].SB1*256;

    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 1*DITHERSTEP + SHADE_B  + Photon[X].SB2 + LB]       +
        		Shade[ 2*DITHERSTEP + SHADE_G  + Photon[X].SG2 + LG] *  32 +
           	    Shade[ 0*DITHERSTEP + SHADE_R  + Photon[X].SR2 + LR] * 256 ;

    	    ScreenDest.PtrWORD[X+1] =
    		    Shade[ 3*DITHERSTEP + SHADE_B  + Photon[X].SB2 + LB]       +
        		Shade[ 0*DITHERSTEP + SHADE_G  + Photon[X].SG2 + LG] *  32 +
           	    Shade[ 2*DITHERSTEP + SHADE_R  + Photon[X].SR2 + LR] * 256 ;

			X+=2;
		}
		if( X < InnerX )
		{
    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 1*DITHERSTEP + SHADE_B  + Photon[X].SB2 + Photon[X].SB1*256]       +
        		Shade[ 2*DITHERSTEP + SHADE_G  + Photon[X].SG2 + Photon[X].SG1*256] *  32 +
           	    Shade[ 0*DITHERSTEP + SHADE_R  + Photon[X].SR2 + Photon[X].SR1*256] * 256 ;
		}
	}
	else
	{


		if( X & 1 )
		{
    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 0*DITHERSTEP + SHADE_B  + Photon[X].SB2 + Photon[X].SB1*256]       +
        		Shade[ 1*DITHERSTEP + SHADE_G  + Photon[X].SG2 + Photon[X].SG1*256] *  32 +
           	    Shade[ 0*DITHERSTEP + SHADE_R  + Photon[X].SR2 + Photon[X].SR1*256] * 256 ;

			X++;
		}

		while( X+1 < InnerX )
		{
			DWORD LR              = Photon[X].SR1*256;
			DWORD LG              = Photon[X].SG1*256;
			DWORD LB              = Photon[X].SB1*256;

    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 2*DITHERSTEP + SHADE_B  + Photon[X].SB2 + LB]       +
        		Shade[ 0*DITHERSTEP + SHADE_G  + Photon[X].SG2 + LG] *  32 +
           	    Shade[ 1*DITHERSTEP + SHADE_R  + Photon[X].SR2 + LR] * 256 ;

    	    ScreenDest.PtrWORD[X+1] =
    		    Shade[ 0*DITHERSTEP + SHADE_B  + Photon[X].SB2 + LB]       +
        		Shade[ 1*DITHERSTEP + SHADE_G  + Photon[X].SG2 + LG] *  32 +
           	    Shade[ 0*DITHERSTEP + SHADE_R  + Photon[X].SR2 + LR] * 256 ;

			X+=2;
		}

		if( X < InnerX )
		{
    	    ScreenDest.PtrWORD[X] =
    		    Shade[ 2*DITHERSTEP + SHADE_B  + Photon[X].SB2 + Photon[X].SB1*256]       +
        		Shade[ 0*DITHERSTEP + SHADE_G  + Photon[X].SG2 + Photon[X].SG1*256] *  32 +
           	    Shade[ 1*DITHERSTEP + SHADE_R  + Photon[X].SR2 + Photon[X].SR1*256] * 256 ;
		}
	}
#endif
}

#endif



// Writes a finished span to the screen (32Translucent).
// DISCARDED: SOFTDRV
static void MergePass32Translucent( INT Y, INT X, INT InnerX )
{



	do
	{
		if ( Photon[X+0].SB2 != 255)
		{
			DWORD ScreenDWord = ScreenDest.PtrDWORD[X];
			DWORD ColorDWord  = ( Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256]       ) +
								( Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256] << 8  ) +
								( Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256] << 16 );

			DWORD ColorSum = ScreenDWord + ColorDWord;
			DWORD ColorCarries = ( ( ScreenDWord ^ ColorDWord ) ^ ColorSum ) & 0x1010100;
			ScreenDest.PtrDWORD[X] =  ColorSum | ( ColorCarries - (ColorCarries >> 8) );





		}
	}
	while( ++X < InnerX );
}



// Writes a finished span to the screen (32Masked).
// DISCARDED: SOFTDRV
static void MergePass32Masked( INT Y, INT X, INT InnerX )
{
	do
	{
		if ( Photon[X+0].SB2 != 255)
		{
			ScreenDest.PtrBYTE[X*4+0] = Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256];
			ScreenDest.PtrBYTE[X*4+1] = Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256];
			ScreenDest.PtrBYTE[X*4+2] = Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256];
		}
	}
	while( ++X < InnerX );
}


// Writes a finished span to the screen (32Modulated).
// DISCARDED: SOFTDRV
static void MergePass32Modulated( INT Y, INT X, INT InnerX )
{

	do
	{
		ScreenDest.PtrBYTE[X*4+0] = Min( ScreenDest.PtrBYTE[X*4+0] * Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256] >> 5, 255);
		ScreenDest.PtrBYTE[X*4+1] = Min( ScreenDest.PtrBYTE[X*4+1] * Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256] >> 5, 255);
		ScreenDest.PtrBYTE[X*4+2] = Min( ScreenDest.PtrBYTE[X*4+2] * Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256] >> 5, 255);
	}
	while( ++X < InnerX );
}

// Writes a finished span to the screen (32ModulatedUnLit).
// DISCARDED: SOFTDRV
static void MergePass32ModulatedUnLit( INT Y, INT X, INT InnerX )
{
	do
	{
		ScreenDest.PtrBYTE[X*4+0] = Min( (ScreenDest.PtrBYTE[X*4+0] * Photon[X+0].SB2) >> 5  , 255);
		ScreenDest.PtrBYTE[X*4+1] = Min( (ScreenDest.PtrBYTE[X*4+1] * Photon[X+0].SG2) >> 5  , 255);
		ScreenDest.PtrBYTE[X*4+2] = Min( (ScreenDest.PtrBYTE[X*4+2] * Photon[X+0].SR2) >> 5  , 255);
	}
	while( ++X < InnerX );
}




// Writes a finished span to the screen (15Translucent).
// DISCARDED: SOFTDRV
static void MergePass15Translucent( INT Y, INT X, INT InnerX )
{
	do
	{

		if (Photon[X+0].SB2 != 255)
		{
			DWORD DestPix =
			Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]       +
			Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] *  32 +
   			Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] * 256 ;


			_WORD ScreenPix = ScreenDest.PtrWORD[X+0];
			DWORD SumAdd = DestPix + ScreenPix;
			DWORD Mask = ((DestPix ^ ScreenPix) ^ SumAdd) & 0x08420;
				  SumAdd |=  Mask - (Mask >> 5);

			ScreenDest.PtrWORD[X+0] = (_WORD) SumAdd;
		}
	}
	while( ++X < InnerX );
};



// Writes a finished span to the screen (15Modulated).
// DISCARDED: SOFTDRV
static void MergePass15Modulated( INT Y, INT X, INT InnerX )
{
	do
	{
		DWORD ScreenPix = ScreenDest.PtrWORD[X+0];

		ScreenDest.PtrWORD[X] =
		(  Min (  ( Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256] * (ScreenPix & 0x001f) ) >> ( 0+5), (DWORD) 31)       )+
		(  Min (  ( Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256] * (ScreenPix & 0x03E0) ) >> ( 5+5), (DWORD) 31) <<  5 )+
		(  Min (  ( Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256] * (ScreenPix & 0x7C00) ) >> (10+5+2), (DWORD) 31) << 10 );
	}
	while( ++X < InnerX );
};


















// Writes a finished span to the screen (15ModulatedUnlit).
// DISCARDED: SOFTDRV
static void MergePass15ModulatedUnlit( INT Y, INT X, INT InnerX )
{
	do
	{
		DWORD ScreenPix = ScreenDest.PtrWORD[X+0];

		ScreenDest.PtrWORD[X] =
		(  Min (  (Photon[X].SB2 * (ScreenPix & 0x001f) ) >> ( 0+5), (DWORD) 31)       )+
		(  Min (  (Photon[X].SG2 * (ScreenPix & 0x03E0) ) >> ( 5+5), (DWORD) 31) <<  5 )+
		(  Min (  (Photon[X].SR2 * (ScreenPix & 0x7C00) ) >> (10+5), (DWORD) 31) << 10 );
	}
	while( ++X < InnerX );
};


// Writes a finished span to the screen (16ModulatedUnlit).
// DISCARDED: SOFTDRV
static void MergePass16ModulatedUnlit( INT Y, INT X, INT InnerX )
{
	do
	{
		DWORD ScreenPix = ScreenDest.PtrWORD[X];

		ScreenDest.PtrWORD[X] =
		( Min (  ( Photon[X].SB2 * (ScreenPix & 0x001f) ) >> ( 0+5), (DWORD) 31)       )+
		( Min (  ( Photon[X].SG2 * (ScreenPix & 0x07E0) ) >> ( 5+5), (DWORD) 63) <<  5 )+
		( Min (  ( Photon[X].SR2 * (ScreenPix & 0xF800) ) >> (11+5+2), (DWORD) 31) << 11 );
	}
	while( ++X < InnerX );
};



// Writes a finished span to the screen (16Translucent).
// DISCARDED: SOFTDRV
static void MergePass16Translucent( INT Y, INT X, INT InnerX )
{
	do
	{
		if (Photon[X+0].SB2 != 255)
		{
			DWORD DestPix =
			Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]       +
			Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] *  32 +
   			Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] * 256 ;


			_WORD ScreenPix = ScreenDest.PtrWORD[X+0];
			DWORD SumAdd = DestPix + ScreenPix;
			DWORD Mask = ((DestPix ^ ScreenPix) ^ SumAdd) & 0x10820;
				  SumAdd |=  Mask - (Mask >> 5);

			ScreenDest.PtrWORD[X+0] = (_WORD) SumAdd;
		}
	}
	while( ++X < InnerX );
};


// Writes a finished span to the screen (16Modulated).
// DISCARDED: SOFTDRV
static void MergePass16Modulated( INT Y, INT X, INT InnerX )
{
	do
	{
		DWORD ScreenPix = ScreenDest.PtrWORD[X+0];

		ScreenDest.PtrWORD[X] =
		(  Min (  ( Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256] * (ScreenPix & 0x001f) ) >> ( 0+5), (DWORD) 31)       )+
		(  Min (  ( Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256] * (ScreenPix & 0x07E0) ) >> ( 5+5), (DWORD) 63)   <<  5 )+
		(  Min (  ( Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256] * (ScreenPix & 0xF800) ) >> (11+5+2), (DWORD) 31) << 11 );
	}
	while( ++X < InnerX );
};


#if !ASM

// Writes a finished span to the screen (1516Masked).
// DISCARDED: SOFTDRV
static void MergePass1516Masked( INT Y, INT X, INT InnerX )
{
	do
	{
		if (Photon[X+0].SB2 != 255)
		{
			ScreenDest.PtrWORD[X+0] =
			Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]       +
			Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] *  32 +
   			Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] * 256 ;
		}
	}
	while( ++X < InnerX );
};




// Writes a finished span to the screen (1516).
// DISCARDED: SOFTDRV
static void MergePass1516( INT Y, INT X, INT InnerX )
{
	do
	{
		ScreenDest.PtrWORD[X+0] =
		( Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]       ) +
		( Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] <<  5 ) +
  		( Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] <<  8 ) ;
	}
	while( ++X < InnerX );
};


// Writes a finished span to the screen (1516Stippled).
// DISCARDED: SOFTDRV
static void MergePass1516Stippled( INT Y, INT X, INT InnerX )
{
	X += (Y ^ X) & 1;

	if (X<InnerX)
	{
		do
		{
			if (Photon[X+0].SB2 != 255)
			{
				ScreenDest.PtrWORD[X+0] =
				( Shade[SHADE_B  + Photon[X+0].SB2 + Photon[X+0].SB1*256]      ) +
				( Shade[SHADE_G  + Photon[X+0].SG2 + Photon[X+0].SG1*256] << 5 ) +
   				( Shade[SHADE_R  + Photon[X+0].SR2 + Photon[X+0].SR1*256] << 8 ) ;
			}
		}
		while( (X +=2) < InnerX );
	}
};
#endif



#if ASM
















enum {
	DITHERSTEP  = 1,

    D_R1a = 1*DITHERSTEP,
    D_R2a = 3*DITHERSTEP,
    D_R1b = 2*DITHERSTEP,
    D_R2b = 0*DITHERSTEP,

    D_G1a = 2*DITHERSTEP,
    D_G2a = 0*DITHERSTEP,
    D_G1b = 0*DITHERSTEP,
    D_G2b = 1*DITHERSTEP,

    D_B1a = 0*DITHERSTEP,
    D_B2a = 2*DITHERSTEP,
    D_B1b = 1*DITHERSTEP,
    D_B2b = 0*DITHERSTEP,
};


// Writes a finished span to the screen (1516).
// DISCARDED: SOFTDRV
static void MergePass1516( INT Y, INT X, INT InnerX )
{

	if (Y & 1)
    __asm
	{
		mov     esi, X
		mov		edi, InnerX

		mov     eax,ScreenDest.PtrBYTE
		mov     [SavedEBP],ebp
		mov     [SavedESP],esp
		mov		ebp,eax
		xor     eax,eax
		xor     ebx,ebx
		xor     ecx,ecx
		xor     edx,edx
		dec     edi


		test    esi,1
		jz      GoFirstEven




		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		inc     esi
		mov     dl, byte ptr Shade[SHADE_G+eax+D_G1a]

		mov     al, byte ptr Shade[SHADE_B+ecx+D_B1a]
		shl     edx,5

		mov     ah, byte ptr Shade[SHADE_R+ebx+D_R1a]
        add		eax,edx

		xor     edx,edx
		mov     word ptr [ebp+esi*2-2],ax


	GoFirstEven:
		cmp    esi,edi
		jae    StartLastOdd


	InnerTexel_A:

		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		add     esi,2
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G2a]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B2a]

		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R2a]
		mov     esp,edx


        or		esp,eax
		xor     edx,edx

		mov     ah,Photon[esi*8-8].SG1
		mov     bl,Photon[esi*8-8].SR2

		mov     ch,Photon[esi*8-8].SB1
		mov     al,Photon[esi*8-8].SG2

		mov     bh,Photon[esi*8-8].SR1
		mov     cl,Photon[esi*8-8].SB2

		shl     esp,16
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G1a]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B1a]

		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R1a]
		or      esp,edx

        or 		esp,eax
		xor     edx,edx

		rol     esp,16
		cmp     esi,edi

		mov     dword ptr [ebp+esi*2-4],esp
		jb		InnerTexel_A


	StartLastOdd:
		cmp		esi,edi
		ja      SkipLastOdd


		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		nop
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G2a]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B2a]

		nop
		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R2a]

		nop
        add		eax,edx

		mov     word ptr [ebp+esi*2],ax

	SkipLastOdd:

		mov		esp,[SavedESP]
		mov     ebp,[SavedEBP]
	}

	else

__asm
	{
		mov     esi, X
		mov		edi, InnerX

		mov     eax,ScreenDest.PtrBYTE
		xor     edx,edx
		mov     [SavedEBP],ebp
		xor     ebx,ebx
		xor     ecx,ecx
		mov     [SavedESP],esp
		mov		ebp,eax
		xor     eax,eax
		dec     edi


		test    esi,1
		jz      bGoFirstEven




		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		inc     esi
		mov     dl, byte ptr Shade[SHADE_G+eax+D_G1b]

		mov     al, byte ptr Shade[SHADE_B+ecx+D_B1b]
		shl     edx,5

		mov     ah, byte ptr Shade[SHADE_R+ebx+D_R1b]
        add		eax,edx

		xor     edx,edx
		mov     word ptr [ebp+esi*2-2],ax



	bGoFirstEven:
		cmp    esi,edi
		jae    bStartLastOdd



	bInnerTexel_A:


		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		add     esi,2
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G2b]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B2b]

		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R2b]
		mov     esp,edx



        or		esp,eax
		xor     edx,edx

		mov     ah,Photon[esi*8-8].SG1
		mov     bl,Photon[esi*8-8].SR2

		mov     ch,Photon[esi*8-8].SB1
		mov     al,Photon[esi*8-8].SG2

		mov     bh,Photon[esi*8-8].SR1
		mov     cl,Photon[esi*8-8].SB2

		shl     esp,16
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G1b]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B1b]

		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R1b]
		or      esp,edx

        or 		esp,eax
		xor     edx,edx

		rol     esp,16
		cmp     esi,edi

		mov     dword ptr [ebp+esi*2-4],esp
		jb		bInnerTexel_A



	bStartLastOdd:
		cmp		esi,edi
		ja      bSkipLastOdd



		mov     ah,Photon[esi*8].SG1
		mov     bl,Photon[esi*8].SR2

		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		nop
		mov     dl, byte ptr Shade[SHADE_G+eax +D_G2b]

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx +D_B2b]

		nop
		mov     ah, byte ptr Shade[SHADE_R+ebx +D_R2b]

		nop
        add		eax,edx

		mov     word ptr [ebp+esi*2],ax



	bSkipLastOdd:

		mov		esp,[SavedESP]
		mov     ebp,[SavedEBP]
	}
}







// Writes a finished span to the screen (1516Stippled).
// DISCARDED: SOFTDRV
static void MergePass1516Stippled( INT Y, INT X, INT InnerX )
{

    __asm
	{
		mov     esi, X
		mov		edi, InnerX
		mov     ebx, Y

		mov     eax,ScreenDest.PtrBYTE
		mov     [SavedEBP],ebp
		mov     [SavedESP],esp
		mov		ebp,eax
		xor     eax,eax
		xor     ebx,esi
		xor     ecx,ecx
		xor     edx,edx
		dec     edi

		shr    ebx,1

		adc    esi,0

		xor    ebx,ebx
		cmp    esi,edi
		jb     InnerTexel_A
		jmp    EndStipple1516



		DOALIGN16
	SkipSetter:
		add		esi,2
		xor		eax,eax

		cmp		esi,edi
		ja		EndStipple1516

		mov     bl,Photon[esi*8].SR2
		mov     ah,Photon[esi*8].SG1

		cmp     bl,0xff
		je      SkipSetter
		jmp     NoSkip


		DOALIGN16

	InnerTexel_A:
		mov     bl,Photon[esi*8].SR2
		mov     ah,Photon[esi*8].SG1

		cmp     bl,0xff
		je      SkipSetter

	NoSkip:
		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		mov     dl, byte ptr Shade[SHADE_G+eax ]
 		add     esi,2

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx ]

		mov     ah, byte ptr Shade[SHADE_R+ebx ]
		xor     ebx,ebx

		add     edx,eax
		mov     word ptr [ebp+esi*2-4],dx

		xor     edx,edx
		xor     eax,eax

		cmp     esi,edi
		jbe		InnerTexel_A


	EndStipple1516:

		mov		esp,[SavedESP]
		mov     ebp,[SavedEBP]
	}
}



// Writes a finished span to the screen (1516Masked).
// DISCARDED: SOFTDRV
static void MergePass1516Masked( INT Y, INT X, INT InnerX )
{
    __asm
	{
		mov     esi, X
		mov		edi, InnerX
		mov     ebx, Y

		mov     eax,ScreenDest.PtrBYTE
		mov     [SavedEBP],ebp
		mov     [SavedESP],esp

		mov		ebp,eax
		xor     eax,eax
		xor     ebx,esi
		xor     ecx,ecx
		xor     edx,edx
		dec     edi

		xor    ebx,ebx
		cmp    esi,edi
		jb     InnerTexel_A
		jmp    EndMask1516



		DOALIGN16
	SkipSetter:
		inc     esi
		xor		eax,eax

		cmp		esi,edi
		ja		EndMask1516

		mov     bl,Photon[esi*8].SR2
		mov     ah,Photon[esi*8].SG1

		cmp     bl,0xff
		je      SkipSetter
		jmp     NoSkip


		DOALIGN16

	InnerTexel_A:
		mov     bl,Photon[esi*8].SR2
		mov     ah,Photon[esi*8].SG1

		cmp     bl,0xff
		je      SkipSetter

	NoSkip:
		mov     ch,Photon[esi*8].SB1
		mov     al,Photon[esi*8].SG2

		mov     bh,Photon[esi*8].SR1
		mov     cl,Photon[esi*8].SB2

		mov     dl, byte ptr Shade[SHADE_G+eax ]
 		inc		esi

		shl     edx,5
		mov     al, byte ptr Shade[SHADE_B+ecx ]

		mov     ah, byte ptr Shade[SHADE_R+ebx ]
		xor     ebx,ebx

		add     edx,eax
		mov     word ptr [ebp+esi*2-2],dx

		xor     edx,edx
		xor     eax,eax

		cmp     esi,edi
		jbe		InnerTexel_A


	EndMask1516:

		mov		esp,[SavedESP]
		mov     ebp,[SavedEBP]
	}
};

#endif




// Writes a finished span to the screen (32Stippled).
// DISCARDED: SOFTDRV
static void MergePass32Stippled( INT Y, INT X, INT InnerX )
{
#if !ASM

	X += (Y ^ X) & 1;

	if (X<InnerX)
	{
		do
		{
			if (Photon[X+0].SB2 != 255)
			{
				ScreenDest.PtrBYTE[X*4+0] = Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256];
				ScreenDest.PtrBYTE[X*4+1] = Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256];
				ScreenDest.PtrBYTE[X*4+2] = Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256];
			}
		}
		while( (X +=2) < InnerX );
	}
	return;

#else



	static DWORD SavedInnerX;

	__asm
	{
		mov		edi, InnerX
		mov     esi, X
		mov     ebx, Y

		xor     ebx,esi
		shr     ebx,1
		adc     esi,0

		mov     [SavedInnerX],edi

		mov     eax,ScreenDest.PtrBYTE
		mov     [SavedEBP],ebp
		mov     [SavedESP],esp
		mov		ebp,eax
		jmp     Texel24Loop


		DOALIGN16
	Skip24Loop:
		movzx   eax,Photon[esi*8].SR2
		movzx   ebx,Photon[esi*8].SR1

		shl     ebx,8
		cmp     al,0xff
		jne     Do24Pixel
	Skip24Pixel:
		add     esi,2
		cmp     esi,[SavedInnerX]

		jb		Skip24Loop
		jmp     Texel24End


		DOALIGN16
	Texel24Loop:

		movzx   eax,Photon[esi*8].SR2

		movzx   ebx,Photon[esi*8].SR1
		shl     ebx,8

		cmp     al,0xff
		je      Skip24Pixel
	Do24Pixel:

		movzx   ecx,Photon[esi*8].SG1
		shl     ecx,8

		movzx   edx,Photon[esi*8].SB1
		shl     edx,8

		add     eax,ebx

		movzx   edi,Photon[esi*8].SG2
		add     edi,ecx

		movzx   esp,Photon[esi*8].SB2
		add     esi,2
		add     esp,edx

		movzx   ecx,Shade[SHADE_R + eax ]
		movzx   edx,Shade[SHADE_G + edi ]
		shl     ecx,8
		movzx   ebx,Shade[SHADE_B + esp ]
		add     ecx,edx
		shl     ecx,8
		add     ecx,ebx

		cmp     esi,[SavedInnerX]

		mov     [ebp+esi*4-4-4],ecx

		jb      Texel24Loop

	Texel24End:

		mov     ebp,[SavedEBP]
		mov     esp,[SavedESP]
	}
#endif
}






// Writes a finished span to the screen (32).
// DISCARDED: SOFTDRV
static void MergePass32( INT Y, INT X, INT InnerX )
{

#if !ASM

	do
	{
		ScreenDest.PtrBYTE[X*4+0] = Shade[SHADE_B + Photon[X+0].SB2 + Photon[X+0].SB1*256];
		ScreenDest.PtrBYTE[X*4+1] = Shade[SHADE_G + Photon[X+0].SG2 + Photon[X+0].SG1*256];
		ScreenDest.PtrBYTE[X*4+2] = Shade[SHADE_R + Photon[X+0].SR2 + Photon[X+0].SR1*256];
	}
	while( ++X < InnerX );
	return;

#else



	static DWORD SavedInnerX;

	__asm
	{
		mov		edi, InnerX
		mov     esi, X
		mov     [SavedInnerX],edi

		mov     eax,ScreenDest.PtrBYTE
		mov     [SavedEBP],ebp
		mov     [SavedESP],esp
		mov		ebp,eax

		DOALIGN16
	Texel24Loop:

		movzx   ebx,Photon[esi*8].SR1
		shl     ebx,8

		movzx   ecx,Photon[esi*8].SG1
		shl     ecx,8

		movzx   edx,Photon[esi*8].SB1
		shl     edx,8

		movzx   eax,Photon[esi*8].SR2
		add     eax,ebx

		movzx   edi,Photon[esi*8].SG2
		add     edi,ecx

		movzx   esp,Photon[esi*8].SB2
		add     esi,1
		add     esp,edx

		movzx   ecx,Shade[SHADE_R + eax ]
		movzx   edx,Shade[SHADE_G + edi ]
		shl     ecx,8
		movzx   ebx,Shade[SHADE_B + esp ]
		add     ecx,edx
		shl     ecx,8
		add     ecx,ebx

		cmp     esi,[SavedInnerX]

		mov     [ebp+esi*4-4],ecx

		jb      Texel24Loop



		mov     ebp,[SavedEBP]
		mov     esp,[SavedESP]
	}
#endif
}

// Writes a finished span to the screen (nothing to merge).
// DISCARDED: SOFTDRV
static void MergeNone( INT Y, INT X, INT InnerX )
{}










#if !ASM

static void MMX15Render8() {};
static void MMX15Render8A() {};
static void MMX15Render8B() {};
static void MMX15MaskedRender8() {};
static void MMX15ModulatedRender8() {};
static void MMX15TranslucentRender8() {};
static void MMX15StippledRender8() {};

static void MMX16Render8() {};
static void MMX16Render8A() {};
static void MMX16Render8B() {};
static void MMX16MaskedRender8() {};
static void MMX16ModulatedRender8() {};
static void MMX16TranslucentRender8() {};
static void MMX16StippledRender8() {};

static void MMX32Render8() {};
static void MMX32Render8A() {};
static void MMX32Render8B() {};
static void MMX32MaskedRender8() {};
static void MMX32ModulatedRender8() {};
static void MMX32TranslucentRender8() {};
static void MMX32StippledRender8() {};

static void MMX32FogRender8() {};
static void MMX32FogRender8A() {};
static void MMX32FogRender8B() {};
static void MMX32FogMaskedRender8() {};
static void MMX32FogModulatedRender8() {};

static void MMXLight8() {};
static void MMXFogLight8() {};
static void MMXUnlitLight8() {};
static void MMXScaledFogLight8() {};


#else

static void MMXUnlitLight8() {};
















// MMX texture-mapping inner loop: MMX32Render8.
// DISCARDED: SOFTDRV
static void MMX32Render8()
{
	guardSlow(MMX32Render8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]


























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

			DOALIGN16

	ReloopInnerTex8:

	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			xor			eax,eax
			paddw       mm5,mm5



	ReloopInnerRender8:




			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp
			paddw		mm0, mm3




			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8




#if INDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea         esp,[esi+8]
		psraw		mm5,3
		xor			eax,eax
		jmp ReloopInnerRender8

	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}
	unguardSlow;

}







// MMX texture-mapping inner loop: MMX15Render8.
// DISCARDED: SOFTDRV
static void MMX15Render8()
{
	guardSlow(MMX15Render8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16

	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			xor         eax,eax
			paddw       mm5,mm5

	ReloopInnerRender8:


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc         esi

			paddw		mm0, mm3




			psraw       mm0,FinalShift




			packuswb    mm0, mm0

			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2 - 1*2], ax

			xor         eax,eax

			cmp			esi,esp
			jb			ReloopInnerRender8







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8




#if INDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*2 - 1*2], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*2 - 1*2], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea         esp,[esi+8]
		psraw		mm5,3
		xor			eax,eax
		jmp ReloopInnerRender8


	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}

































































































































































































































// MMX texture-mapping inner loop: MMX15Render8Cool.
// DISCARDED: SOFTDRV
static void MMX15Render8Cool()
{
	guardSlow(MMX15Render8Cool);



	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]



			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5

	FromBiteOffEight:



			sub		esp,1

			test	esi,1
			jz		EvenStartInnerRender



			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3




			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			cmp         esi,esp

			ja          SkipInnerRender0_
			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:

			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3




			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3




			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0,[MMX15DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0

			add         esi,2
			cmp			esi,esp

			jb			ReloopInnerRender01



			ja			SkipInnerRender0_



	InnerRender0_:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3




			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8

	DOALIGN16
	BiteOffEight:
		lea         esp,[esi+8]



		psraw		mm5,3
		jmp			FromBiteOffEight

	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX15Render8A.
// DISCARDED: SOFTDRV
static void MMX15Render8A()
{
	guardSlow(MMX15Render8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16
			lea			ebx,[ebx]
			lea         esi,[esi]


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]

			sub		esp,1
			test	esi,1
			paddw       mm5,mm5
			jz		EvenStartInnerRender



	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_



			movq        mm1,mm7
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:

			movq        mm1, mm7
			mov         al, byte ptr [ebx+ecx]

			paddd       mm1,[KnightA1]
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddd		mm7,mm6
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			movd        ecx,mm1
			psraw       mm0,FinalShift


			xor			eax,eax
			movq		mm2, mm4

			mov         al, byte ptr [ebx+ecx]
			movq        mm1, mm7

			paddd       mm1, [KnightA0]
			paddd		mm7, mm6

			pmulhw		mm2, qword ptr [edx+eax*8]
			psllq       mm1, 12

			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift
			packuswb    mm0, mm2


			paddusb     mm0, [MMX15DitherEvenA]
			punpckhdq   mm1, mm1

			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			psrlq       mm1, [MMXCoShift]

			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]

			pand        mm1, [MMXCoMask]
			por			mm0, mm2

			xor			eax, eax
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0
			movd        ecx, mm1

			movd 		[edi+esi*2], mm0

			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01



			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]

			pand		mm2, [MMX15GREEN]
			por			mm0, mm2

			psrld		mm0, MMX15RGBSHIFT
			paddd       mm7,mm6

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}



// MMX texture-mapping inner loop: MMX15Render8B.
// DISCARDED: SOFTDRV
static void MMX15Render8B()
{
	guardSlow(MMX15Render8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16
			lea			ebx,[ebx]
			lea         esi,[esi]


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]

			sub		esp,1
			test	esi,1
			paddw       mm5,mm5
			jz		EvenStartInnerRender



	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_



			movq        mm1,mm7
			paddd       mm1,[KnightB0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:

			movq        mm1, mm7
			mov         al, byte ptr [ebx+ecx]

			paddd       mm1,[KnightB1]
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddd		mm7,mm6
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			movd        ecx,mm1
			psraw       mm0,FinalShift


			xor			eax,eax
			movq		mm2, mm4

			mov         al, byte ptr [ebx+ecx]
			movq        mm1, mm7

			paddd       mm1, [KnightB0]
			paddd		mm7, mm6

			pmulhw		mm2, qword ptr [edx+eax*8]
			psllq       mm1, 12

			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift
			packuswb    mm0, mm2


			paddusb     mm0, [MMX15DitherEvenB]
			punpckhdq   mm1, mm1

			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			psrlq       mm1, [MMXCoShift]

			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]

			pand        mm1, [MMXCoMask]
			por			mm0, mm2

			xor			eax, eax
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0
			movd        ecx, mm1

			movd 		[edi+esi*2], mm0

			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01



			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]

			pand		mm2, [MMX15GREEN]
			por			mm0, mm2

			psrld		mm0, MMX15RGBSHIFT
			paddd       mm7,mm6

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}





// MMX texture-mapping inner loop: MMX15FogRender8CoolA.
// DISCARDED: SOFTDRV
static void MMX15FogRender8CoolA()
{
	guardSlow(MMX15FogRender8CoolA);



	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
	        movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerFogRender


	InnerFogRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerFogRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerFogRender0_


			movq        mm1,mm7
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerFogRender0_



	DOALIGN16
	ReloopInnerFogRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX15DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd       mm1, [KnightA0]
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerFogRender01


			psubd		mm7,mm6

			ja			SkipInnerFogRender0_


	InnerFogRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

			paddd       mm7,mm6

	SkipInnerFogRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]

		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2

		sub		esp,1
		test	esi,1
		jz		EvenStartInnerFogRender
		nop
		jmp		InnerFogRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}



// MMX texture-mapping inner loop: MMX15FogRender8CoolB.
// DISCARDED: SOFTDRV
static void MMX15FogRender8CoolB()
{
	guardSlow(MMX15FogRender8CoolB);



	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
	        movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerFogRender


	InnerFogRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerFogRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerFogRender0_


			movq        mm1,mm7
			paddd       mm1,[KnightB0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerFogRender0_



	DOALIGN16
	ReloopInnerFogRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX15DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd       mm1, [KnightB0]
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerFogRender01


			psubd		mm7,mm6

			ja			SkipInnerFogRender0_


	InnerFogRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

			paddd       mm7,mm6

	SkipInnerFogRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]

		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2

		sub		esp,1
		test	esi,1
		jz		EvenStartInnerFogRender
		nop
		jmp		InnerFogRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}






// MMX texture-mapping inner loop: MMX15MaskedRender8A.
// DISCARDED: SOFTDRV
static void MMX15MaskedRender8A()
{
	guardSlow(MMX15MaskedRender8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]


			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			test		eax,eax

			punpckhdq   mm1,mm1
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			xor         eax,eax

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			psraw       mm0,FinalShift
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			movq        mm1, mm7
			paddd		mm7, mm6

			xor			eax, eax
			psllq       mm1, 12

			punpckhdq   mm1, mm1
			paddw		mm2, mm3

			psrlq       mm1, [MMXCoShift]
			psraw       mm2,FinalShift


			pand        mm1, [MMXCoMask]
			packuswb    mm0, mm2

			paddusb     mm0, [MMX15DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]

			movd        ecx, mm1
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0





			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5


			xor			eax,eax



			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX15MaskedRender8B.
// DISCARDED: SOFTDRV
static void MMX15MaskedRender8B()
{
	guardSlow(MMX15MaskedRender8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]


			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX15DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX15FogMaskedRender8A.
// DISCARDED: SOFTDRV
static void MMX15FogMaskedRender8A()
{
	guardSlow(MMX15FogMaskedRender8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4




























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3

			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX15DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		psraw	mm2,3
		sub		esp,1
		movq    [MMXTempFogDelta],mm2
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX15DitherOddA]
			movq        mm0, mm2
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}

// MMX texture-mapping inner loop: MMX15FogMaskedRender8B.
// DISCARDED: SOFTDRV
static void MMX15FogMaskedRender8B()
{
	guardSlow(MMX15FogMaskedRender8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4




























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3

			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX15DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0

			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		psraw	mm2,3
		sub		esp,1
		movq    [MMXTempFogDelta],mm2
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX15DitherOddB]
			movq        mm0, mm2
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX15DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}




// MMX texture-mapping inner loop: MMX15StippledRender8.
// DISCARDED: SOFTDRV
static void MMX15StippledRender8()
{
	guardSlow(MMX15StippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    mm3,[MMXFlashOffset13]


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			lea			esp,[esi+8]

	ReloopInnerStippledRender8:




			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm3
			pand        mm1,mm2

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp


			movq        mm1, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm1, [MMX15GREEN]
			por			mm0, mm1
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov  		[edi+esi*2 - 2*2], ax

			jb			ReloopInnerStippledRender8

	EndLoopInnerStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			psrlq       mm1,[MMXCoShift]

			add 		esi,2
			pand        mm1,mm2

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerStippledRender8

			nop
			jmp			EndLoopInnerStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			psllw       mm5,2
			jmp			ReLoopInnerStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}





// MMX texture-mapping inner loop: MMX15FogStippledRender8.
// DISCARDED: SOFTDRV
static void MMX15FogStippledRender8()
{
	guardSlow(MMX15FogStippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm2


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq		mm2,[ebp+8]

			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm3,mm2
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			psraw       mm3,2
			lea			esp,[esi+8]

	ReloopInnerFogStippledRender8:




			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm2
			pand        mm1,[MMXCoMask]
			paddw       mm2, mm3

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp


			movq        mm1, mm0
			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm1, [MMX15GREEN]
			por			mm0, mm1
			psrld		mm0, MMX15RGBSHIFT

			movd        eax,mm0
			mov  		[edi+esi*2 - 2*2], ax

			jb			ReloopInnerFogStippledRender8

	EndLoopInnerFogStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			psrlq       mm1,[MMXCoShift]
			paddw       mm2,mm3

			add 		esi,2
			pand        mm1,[MMXCoMask]

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerFogStippledRender8

			nop
			jmp			EndLoopInnerFogStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			psllw       mm3,2
			psllw       mm5,2
			mov			esp,[NX]
			xor			eax,eax
			jmp			ReLoopInnerFogStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}









// MMX texture-mapping inner loop: MMX15TranslucentRender8.
// DISCARDED: SOFTDRV
static void MMX15TranslucentRender8()
{
	guardSlow(MMX15TranslucentRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm3,mm2

			psllq       mm2,11
			por         mm3,mm2

			psllq       mm2,11
			por         mm3,mm2


			xor         eax,eax

			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]

			psllw       mm3,11
			paddw		mm4, mm5
			psrlw       mm3,4

			paddw		mm2, mm3
			psraw       mm2, FinalShift




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5





			movd		mm2,[edi+esi*2]
			movq        mm1,mm7


			punpcklwd   mm2,mm2
			xor			eax,eax

			pslld       mm2,3
			paddd		mm7,mm6

			psllq       mm1,12
			movq        mm3,mm2

			pand        mm3,[MMX15CleanRed]
			psrad       mm2,3 + 5

			punpckhdq   mm1,mm1
			pslld       mm2,8 + 3

			psrlq       mm1,[MMXCoShift]
			por         mm3,mm2

			pand        mm1,[MMXCoMask]
			psrad       mm2,8 + 3 + 5

			pand        mm3,[MMX15CleanGreenRed]
			psraw       mm0,FinalShift

			movd        ecx,mm1
			pslld       mm2,8 + 8 + 3

			por         mm3,mm2


			mov         al, byte ptr [ebx+ecx]

			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]

			movq        mm1, mm7
			psraw       mm2,FinalShift




			packuswb    mm0, mm2
			paddd		mm7, mm6

			paddusb     mm0, mm3
			psllq       mm1, 12

			movq        mm2, mm0
			pand		mm0, [MMX15REDBLUE]

			pmaddwd		mm0, [MMX15MULFACT]
			punpckhdq   mm1, mm1

			psrlq       mm1, [MMXCoShift]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2

			pand        mm1, [MMXCoMask]
			psrld		mm0, MMX15RGBSHIFT

			packssdw    mm0,mm0
			xor			eax, eax

			movd 		[edi+esi*2], mm0
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:



			mov         ax,[edi+esi*2]

			movd        mm2,eax
			movq        mm3,mm2

			psllq       mm2,11
			por         mm3,mm2

			psllq       mm2,11
			por         mm3,mm2


			xor         eax, eax

			movq		mm0, mm4
			mov         al,  byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]

			psllw       mm3, 11
			paddw		mm4, mm5
			psrlw       mm3, 4

			paddw		mm0, mm3
			psraw       mm0, FinalShift




			packuswb    mm0, mm0
			movq        mm2, mm0

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT

			movd        eax, mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi, 1

			paddd       mm7, mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}









// MMX texture-mapping inner loop: MMX15ModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX15ModulatedRender8()
{
	guardSlow(MMX15ModulatedRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5




	DOALIGN16

	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1




			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllw       mm1,11
			xor         eax,eax
			psrlw       mm1,1


			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			pmulhw		mm2, mm1
			psraw       mm2, FinalShift - 1




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1


			xor			eax,eax
			cmp         esi,esp
			jb          InnerRender_1


			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}







// MMX texture-mapping inner loop: MMX15FogModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX15FogModulatedRender8()
{
	guardSlow(MMX15FogModulatedRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2

	DOALIGN16

	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1




			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllw       mm1,11
			xor         eax,eax
			psrlw       mm1,1


			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			pmulhw		mm2, mm1

			movq        mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0, FinalShift

			psraw       mm2, FinalShift - 1

			paddw       mm2,mm0




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX15REDBLUE]
			pmaddwd		mm0, [MMX15MULFACT]
			pand		mm2, [MMX15GREEN]
			por			mm0, mm2
			psrld		mm0, MMX15RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1



			cmp         esi,esp
			jb          InnerRender_1



			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}








// MMX texture-mapping inner loop: MMX16Render8A.
// DISCARDED: SOFTDRV
static void MMX16Render8A()
{
	guardSlow(MMX16Render8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16
			lea			ebx,[ebx]
			lea         esi,[esi]


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]

			sub		esp,1
			test	esi,1
			paddw       mm5,mm5
			jz		EvenStartInnerRender



	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_



			movq        mm1,mm7
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:

			movq        mm1, mm7
			mov         al, byte ptr [ebx+ecx]

			paddd       mm1,[KnightA1]
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddd		mm7,mm6
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			movd        ecx,mm1
			psraw       mm0,FinalShift



			xor			eax,eax
			movq		mm2, mm4

			mov         al, byte ptr [ebx+ecx]
			movq        mm1, mm7

			paddd       mm1, [KnightA0]
			paddd		mm7, mm6

			pmulhw		mm2, qword ptr [edx+eax*8]
			psllq       mm1, 12

			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift
			packuswb    mm0, mm2


			paddusb     mm0, [MMX16DitherEvenA]
			punpckhdq   mm1, mm1

			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			psrlq       mm1, [MMXCoShift]

			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]

			pand        mm1, [MMXCoMask]
			por			mm0, mm2

			xor			eax, eax
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd        ecx, mm1

			movd 		[edi+esi*2], mm0

			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01



			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]

			pand		mm2, [MMX16GREEN]
			por			mm0, mm2

			psrld		mm0, MMX16RGBSHIFT
			paddd       mm7,mm6

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}



// MMX texture-mapping inner loop: MMX16Render8B.
// DISCARDED: SOFTDRV
static void MMX16Render8B()
{
	guardSlow(MMX16Render8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16
			lea			ebx,[ebx]
			lea         esi,[esi]


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]

			sub		esp,1
			test	esi,1
			paddw       mm5,mm5
			jz		EvenStartInnerRender



	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_



			movq        mm1,mm7
			paddd       mm1,[KnightB0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:

			movq        mm1, mm7
			mov         al, byte ptr [ebx+ecx]

			paddd       mm1,[KnightB1]
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddd		mm7,mm6
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			movd        ecx,mm1
			psraw       mm0,FinalShift


			xor			eax,eax
			movq		mm2, mm4

			mov         al, byte ptr [ebx+ecx]
			movq        mm1, mm7

			paddd       mm1, [KnightB0]
			paddd		mm7, mm6

			pmulhw		mm2, qword ptr [edx+eax*8]
			psllq       mm1, 12

			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift
			packuswb    mm0, mm2


			paddusb     mm0, [MMX16DitherEvenB]
			punpckhdq   mm1, mm1

			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			psrlq       mm1, [MMXCoShift]

			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]

			pand        mm1, [MMXCoMask]
			por			mm0, mm2

			xor			eax, eax
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd        ecx, mm1

			movd 		[edi+esi*2], mm0

			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01



			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]

			pand		mm2, [MMX16GREEN]
			por			mm0, mm2

			psrld		mm0, MMX16RGBSHIFT
			paddd       mm7,mm6

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}





// MMX texture-mapping inner loop: MMX16FogRender8CoolA.
// DISCARDED: SOFTDRV
static void MMX16FogRender8CoolA()
{
	guardSlow(MMX16FogRender8CoolA);



	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
	        movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerFogRender


	InnerFogRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerFogRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerFogRender0_


			movq        mm1,mm7
			paddd       mm1,[KnightA0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerFogRender0_



	DOALIGN16
	ReloopInnerFogRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX16DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd       mm1, [KnightA0]
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerFogRender01


			psubd		mm7,mm6

			ja			SkipInnerFogRender0_


	InnerFogRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

			paddd       mm7,mm6

	SkipInnerFogRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]

		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2

		sub		esp,1
		test	esi,1
		jz		EvenStartInnerFogRender
		nop
		jmp		InnerFogRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}



// MMX texture-mapping inner loop: MMX16FogRender8CoolB.
// DISCARDED: SOFTDRV
static void MMX16FogRender8CoolB()
{
	guardSlow(MMX16FogRender8CoolB);



	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
	        movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerFogRender


	InnerFogRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerFogRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerFogRender0_


			movq        mm1,mm7
			paddd       mm1,[KnightB0]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerFogRender0_



	DOALIGN16
	ReloopInnerFogRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX16DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2



			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd       mm1, [KnightB0]
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerFogRender01


			psubd		mm7,mm6

			ja			SkipInnerFogRender0_


	InnerFogRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1

			paddd       mm7,mm6

	SkipInnerFogRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]

		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2

		sub		esp,1
		test	esi,1
		jz		EvenStartInnerFogRender
		nop
		jmp		InnerFogRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}






// MMX texture-mapping inner loop: MMX16MaskedRender8A.
// DISCARDED: SOFTDRV
static void MMX16MaskedRender8A()
{
	guardSlow(MMX16MaskedRender8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]


			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			test		eax,eax

			punpckhdq   mm1,mm1
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			xor         eax,eax

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			paddw		mm0, mm3

			psraw       mm0,FinalShift
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			movq        mm1, mm7
			paddd		mm7, mm6

			xor			eax, eax
			psllq       mm1, 12

			punpckhdq   mm1, mm1
			paddw		mm2, mm3

			psrlq       mm1, [MMXCoShift]
			psraw       mm2,FinalShift


			pand        mm1, [MMXCoMask]
			packuswb    mm0, mm2

			paddusb     mm0, [MMX16DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]

			movd        ecx, mm1
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd 		[edi+esi*2], mm0





			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5


			xor			eax,eax



			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX16MaskedRender8B.
// DISCARDED: SOFTDRV
static void MMX16MaskedRender8B()
{
	guardSlow(MMX16MaskedRender8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]


			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX16DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX16FogMaskedRender8A.
// DISCARDED: SOFTDRV
static void MMX16FogMaskedRender8A()
{
	guardSlow(MMX16FogMaskedRender8A);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4




























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3

			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX16DitherEvenA]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		psraw	mm2,3
		sub		esp,1
		movq    [MMXTempFogDelta],mm2
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX16DitherOddA]
			movq        mm0, mm2
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenA]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}

// MMX texture-mapping inner loop: MMX16FogMaskedRender8B.
// DISCARDED: SOFTDRV
static void MMX16FogMaskedRender8B()
{
	guardSlow(MMX16FogMaskedRender8B);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4




























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax

			jz          SkipMasked_1
			pmulhw		mm2, qword ptr [edx+eax*8]

			paddw		mm2, mm3

			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift




			packuswb    mm2, mm2

			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax

			SkipMasked_1:
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			test		eax,eax
			jz          SkipMasked01a

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift


			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm2, mm4
			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01b

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]

			psraw       mm2,FinalShift


			packuswb    mm0, mm2
			paddusb     mm0, [MMX16DitherEvenB]

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			movd 		[edi+esi*2], mm0


			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:
			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			paddw		mm4, mm5
			test        eax,eax
			jz          SkipMasked0_

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0,FinalShift




			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax

			SkipMasked0_:
			add         esi,1
			paddd       mm7,mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		psraw	mm2,3
		sub		esp,1
		movq    [MMXTempFogDelta],mm2
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1



	DOALIGN16

	SkipMasked01a:

			paddw		mm4, mm5

			movq        mm1,mm7
			xor			eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			mov         al, byte ptr [ebx+ecx]

			test        eax,eax
			jz			SkipMasked01BafterAMASKED


			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm2, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm2,FinalShift

			packuswb    mm2, mm2
			paddusb     mm2, [MMX16DitherOddB]
			movq        mm0, mm2
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2 + 2], ax


	SkipMasked01BafterAMASKED:
			paddw		mm4, mm5
			jmp         FromSkipMasked01B



	DOALIGN16
	SkipMasked01B:
			paddw       mm4,mm5

			packuswb    mm0, mm0
			paddusb     mm0, [MMX16DitherEvenB]
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2 + 0], ax



		FromSkipMasked01b:

			movq        mm1, mm7
			xor			eax, eax
			paddd		mm7, mm6
			psllq       mm1, 12
			punpckhdq   mm1, mm1
			psrlq       mm1, [MMXCoShift]
			pand        mm1, [MMXCoMask]
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_
			jmp 		InnerRender0_




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}




// MMX texture-mapping inner loop: MMX16StippledRender8.
// DISCARDED: SOFTDRV
static void MMX16StippledRender8()
{
	guardSlow(MMX16StippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    mm3,[MMXFlashOffset13]


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			lea			esp,[esi+8]

	ReloopInnerStippledRender8:




			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm3
			pand        mm1,mm2

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp


			movq        mm1, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm1, [MMX16GREEN]
			por			mm0, mm1
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov  		[edi+esi*2 - 2*2], ax

			jb			ReloopInnerStippledRender8

	EndLoopInnerStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			psrlq       mm1,[MMXCoShift]

			add 		esi,2
			pand        mm1,mm2

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerStippledRender8

			nop
			jmp			EndLoopInnerStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			psllw       mm5,2
			jmp			ReLoopInnerStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}





// MMX texture-mapping inner loop: MMX16FogStippledRender8.
// DISCARDED: SOFTDRV
static void MMX16FogStippledRender8()
{
	guardSlow(MMX16FogStippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm2


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq		mm2,[ebp+8]

			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm3,mm2
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			psraw       mm3,2
			lea			esp,[esi+8]

	ReloopInnerFogStippledRender8:




			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm2
			pand        mm1,[MMXCoMask]
			paddw       mm2, mm3

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp


			movq        mm1, mm0
			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm1, [MMX16GREEN]
			por			mm0, mm1
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov  		[edi+esi*2 - 2*2], ax

			jb			ReloopInnerFogStippledRender8

	EndLoopInnerFogStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			psrlq       mm1,[MMXCoShift]
			paddw       mm2,mm3

			add 		esi,2
			pand        mm1,[MMXCoMask]

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerFogStippledRender8

			nop
			jmp			EndLoopInnerFogStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			psllw       mm3,2
			psllw       mm5,2
			mov			esp,[NX]
			xor			eax,eax
			jmp			ReLoopInnerFogStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}









// MMX texture-mapping inner loop: MMX16TranslucentRender8.
// DISCARDED: SOFTDRV
static void MMX16TranslucentRender8()
{
	guardSlow(MMX16TranslucentRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5



			sub		esp,1
			test	esi,1
			jz		EvenStartInnerRender


	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm3,mm2

			psllq       mm2,10
			por         mm3,mm2

			psllq       mm2,11
			por         mm3,mm2


			xor         eax,eax

			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]

			psllw       mm3,11
			paddw		mm4, mm5
			psrlw       mm3,4

			paddw		mm2, mm3
			psraw       mm2, FinalShift




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0

			mov 		word ptr [edi+esi*2], ax
			add         esi,1



	EvenStartInnerRender:
			xor			eax,eax
			cmp         esi,esp
			ja          SkipInnerRender0_


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			je          InnerRender0_



	DOALIGN16
	ReloopInnerRender01:



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5





			movd		mm2,[edi+esi*2]
			movq        mm1,mm7


			punpcklwd   mm2,mm2
			xor			eax,eax

			pslld       mm2,3
			paddd		mm7,mm6

			psllq       mm1,12
			movq        mm3,mm2

			pand        mm3,[MMX16CleanRed]
			psrad       mm2,8

			punpckhdq   mm1,mm1
			pslld       mm2,8 + 2

			psrlq       mm1,[MMXCoShift]
			por         mm3,mm2

			pand        mm1,[MMXCoMask]
			psrad       mm2,16

			pand        mm3,[MMX16CleanGreenRed]
			psraw       mm0,FinalShift

			movd        ecx,mm1
			pslld       mm2,16 + 3

			por         mm3,mm2


			mov         al, byte ptr [ebx+ecx]

			movq		mm2, mm4
			paddw		mm4, mm5

			pmulhw		mm2, qword ptr [edx+eax*8]

			movq        mm1, mm7
			psraw       mm2,FinalShift




			packuswb    mm0, mm2
			paddd		mm7, mm6

			paddusb     mm0, mm3
			psllq       mm1, 12

			movq        mm2, mm0
			pand		mm0, [MMX16REDBLUE]

			pmaddwd		mm0, [MMX16MULFACT]
			punpckhdq   mm1, mm1

			psrlq       mm1, [MMXCoShift]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2

			pand        mm1, [MMXCoMask]
			psrld		mm0, MMX16RGBSHIFT


			movq        mm2,mm0
			psrlq       mm0,16
			por         mm0,mm2


			xor			eax, eax

			movd 		[edi+esi*2], mm0
			movd        ecx, mm1


			add         esi,2
			cmp			esi,esp
			jb			ReloopInnerRender01


			psubd		mm7,mm6

			ja			SkipInnerRender0_


	InnerRender0_:



			mov         ax,[edi+esi*2]

			movd        mm2,eax
			movq        mm3,mm2

			psllq       mm2,10
			por         mm3,mm2

			psllq       mm2,11
			por         mm3,mm2


			xor         eax, eax

			movq		mm0, mm4
			mov         al,  byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]

			psllw       mm3, 11
			paddw		mm4, mm5
			psrlw       mm3, 4

			paddw		mm0, mm3
			psraw       mm0, FinalShift




			packuswb    mm0, mm0
			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax, mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi, 1

			paddd       mm7, mm6

	SkipInnerRender0_:

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		sub		esp,1
		test	esi,1
		jz		EvenStartInnerRender
		nop
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}










// MMX texture-mapping inner loop: MMX16ModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX16ModulatedRender8()
{
	guardSlow(MMX16ModulatedRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			paddw       mm5,mm5




	DOALIGN16

	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1




			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm1,mm2

			psllq       mm2,10
			por         mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllw       mm1,11
			xor         eax,eax
			psrlw       mm1,1


			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			pmulhw		mm2, mm1
			psraw       mm2, FinalShift - 1




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1


			xor			eax,eax
			cmp         esi,esp
			jb          InnerRender_1


			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm5,3
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}







// MMX texture-mapping inner loop: MMX16FogModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX16FogModulatedRender8()
{
	guardSlow(MMX16FogModulatedRender8);


	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			movq        mm3,[ebp+8]
			mov         eax,[NX]

	DOALIGN16


	ReloopInnerTex8:
	        movq        mm5,[ebp+16]
			movq        mm2,[ebp+16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			pmulhw		mm2,MMXDeltaAdjust[eax*8]

			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMXTempFogDelta],mm2

	DOALIGN16

	InnerRender_1:
			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1




			mov         ax,[edi+esi*2]

			movd        mm2,eax

			movq        mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllq       mm2,11
			por         mm1,mm2

			psllw       mm1,11
			xor         eax,eax
			psrlw       mm1,1


			movq		mm2, mm4
			mov          al, byte ptr [ebx+ecx]

			pmulhw		mm2, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			pmulhw		mm2, mm1

			movq        mm0, mm3
			paddw       mm3,[MMXTempFogDelta]
			psraw       mm0, FinalShift

			psraw       mm2, FinalShift - 1

			paddw       mm2,mm0




			packuswb    mm2, mm2
			movq        mm0, mm2

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT
			movd        eax,mm0
			mov 		word ptr [edi+esi*2], ax
			add         esi,1



			cmp         esi,esp
			jb          InnerRender_1



			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8




			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea     esp,[esi+8]
		psraw	mm2,3
		psraw	mm5,3
		movq    [MMXTempFogDelta],mm2
		jmp		InnerRender_1


	DOALIGN16

	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}












// MMX texture-mapping inner loop: MMX16Render8.
// DISCARDED: SOFTDRV
static void MMX16Render8()
{
	guardSlow(MMX16Render8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]



























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			movq		mm4,[ebp]
			mov         eax,[NX]

	DOALIGN16

	ReloopInnerTex8:
	        movq        mm5,[ebp+8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			mov			esp,[NX]
			cmp         eax,8
			jae         BiteOffEight


			pmulhw		mm5,MMXDeltaAdjust[eax*8]
			xor         eax,eax
			paddw       mm5,mm5

	ReloopInnerRender8:


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc         esi

			paddw		mm0, mm3




			psraw       mm0,FinalShift




			packuswb    mm0, mm0


			movq        mm2, mm0

			pand		mm0, [MMX16REDBLUE]
			pmaddwd		mm0, [MMX16MULFACT]
			pand		mm2, [MMX16GREEN]
			por			mm0, mm2
			psrld		mm0, MMX16RGBSHIFT

			movd        eax,mm0
			mov 		word ptr [edi+esi*2 - 1*2], ax

			xor         eax,eax

			cmp			esi,esp
			jb			ReloopInnerRender8







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8




#if INDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*2 - 1*2], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*2 - 1*2], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	DOALIGN16
	BiteOffEight:
		lea         esp,[esi+8]
		psraw		mm5,3
		xor			eax,eax
		jmp ReloopInnerRender8


	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}







// MMX texture-mapping inner loop: MMX32Render8Unrolled.
// DISCARDED: SOFTDRV
static void MMX32Render8Unrolled()
{
	guardSlow(MMXRender8Unrolled);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax






			movq		mm4,[ebp]

			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8


			psubsw       mm5,mm4
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			paddw      mm5,mm5
			xor			eax,eax


	ReloopInnerRender8:



			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp
			paddw      mm0, mm3




			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8







	jmp Full8Loop
	DOALIGN16

		Full8Loop:
			psraw       mm5,3

			movq        mm2,mm7
			paddd		mm7,mm6

			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+2*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+3*4], mm1



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+4*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+5*4], mm1



			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0


			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+6*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+7*4], mm1

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8
			jmp         EndOfInnerLight8
























	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			movq        mm2,mm7
			paddd		mm7,mm6
			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2

			paddw       mm5,mm5



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12



			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1



			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0




			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+2*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+3*4], mm1

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8

			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8



	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}












// MMX texture-mapping inner loop: MMX32Render8UnrolledFaster.
// DISCARDED: SOFTDRV
static void MMX32Render8UnrolledFaster()
{
	guardSlow(MMXRender8UnrolledFaster);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 align 16
    nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]

























			mov			ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			movq        mm1,mm7


			add         ecx,esi
			psllq       mm1,12

			mov         dword ptr [NX],ecx
			punpckhdq   mm1,mm1

			mov         ecx,[eax+ 8*3]FTexSetup.X

			psrlq       mm1,[MMXCoShift]

			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax

			pand        mm1,[MMXCoMask]

			movq		mm4,[ebp]
			mov         eax,[NX]

			movd        ecx,mm1


	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw       mm5,mm4
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			paddd       mm7,mm6

			mov			esp,[NX]
			paddw       mm5,mm5

	ReloopInnerRender8:


			xor         eax,eax
			movq		mm0, mm4

			mov         al, byte ptr [ebx+ecx]
			movq        mm1,mm7

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			inc 		esi
			paddd		mm7,mm6

			psllq       mm1,12
			cmp			esi,esp

			paddw       mm0, mm3
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]


			psraw       mm0,FinalShift

			pand        mm1,[MMXCoMask]
			packuswb    mm0,mm0

			movd        ecx,mm1
			movd		[edi+esi*4 - 1*4 ], mm0


			jb			ReloopInnerRender8



			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			add         eax,16
			add         ebp,8
			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8









		nop
		nop
		nop
		nop
		nop
		nop

		nop
		nop
		nop

		Full8Loop:
			psraw       mm5,3
			paddd       mm7,mm6

			xor         eax,eax

			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+2*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+3*4], mm1



			 movq        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			 movq        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+4*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+5*4], mm1



			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0




			mov         al, byte ptr [ebx+ecx]
			movq        mm2,mm7

			movd		[edi+esi*4+6*4], mm0

			movq		mm1, mm4

			pmulhw		mm1, qword ptr [edx+eax*8]
			psllq       mm2,12

			paddw		mm4, mm5
			punpckhdq   mm2, mm2

			psrlq       mm2,[MMXCoShift]
			paddw       mm1, mm3

			pand        mm2,[MMXCoMask]
			psraw       mm1, FinalShift

			packuswb    mm1, mm1
			mov         eax,[NX]

			movd        ecx,mm2

			movd		[edi+esi*4+7*4], mm1
			add         esi,8


			cmp         esi, eax
			jb          ReloopInnerTex8



		#if INDICATOR
		  	pcmpeqd      mm1,mm1
	        movd		[edi+esi*4 +7*4 - 8*4], mm1
		#endif

			mov         ecx,[NextXStore]

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


























	nop
	nop
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}










// MMX texture-mapping inner loop: MMX32Render8RawNew.
// DISCARDED: SOFTDRV
static void MMX32Render8RawNew()
{
	guardSlow(MMXRender8RawNew);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm2,[MMXFlashOffset13]

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			paddw       mm5,mm5
			xor			eax,eax


	ReloopInnerRender8:




			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			jb			ReloopInnerRender8








			mov         eax,[SetupWalker]
			mov         ecx,[NextXStore]
			add         eax,8
			add         ebp,8
			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8






	DOALIGN16

		Full8Loop:

			psraw		mm5,3
			xor			eax,eax






			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1






			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd		mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8 + 8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8



	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}








// MMX texture-mapping inner loop: MMX32Render8RawNewFog.
// DISCARDED: SOFTDRV
static void MMX32Render8RawNewFog()
{
	guardSlow(MMXRender8RawNewFog);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4



























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq        mm2,[ebp+8]

			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16 +8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm3,mm2
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			paddw       mm5,mm5
			paddw       mm3,mm3
			xor			eax,eax


	ReloopInnerRender8:




			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			jb			ReloopInnerRender8








			mov         eax,[SetupWalker]
			mov         ecx,[NextXStore]
			add         eax,8 + 8
			add         ebp,16
			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8






	DOALIGN16

		Full8Loop:

			psraw		mm5,3
			psraw		mm3,3

			xor			eax,eax






			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1



			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi


			paddw		mm0, mm2
			paddw		mm2, mm3

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0

			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1






			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd		mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8



	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}




// MMX texture-mapping inner loop: MMX32Render8A.
// DISCARDED: SOFTDRV
static void MMX32Render8A()
{
	guardSlow(MMXRender8A);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax





			movq		mm4,[ebp]

			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw       mm5,mm4
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			paddw      mm5,mm5
			xor			eax,eax


	ReloopInnerRender8:



			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp
			paddw       mm0, mm3




			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:


#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8








	jmp Full8Loop
	DOALIGN16

		Full8Loop:
			movq        mm2,[KnightA0]
			psraw       mm5,3
			paddd       mm2,mm7
			paddd		mm7,mm6

			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2


			movq        mm1,[KnightA1]

			paddd        mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightA0]
			paddd        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1



			movq        mm1,[KnightA1]
			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightA0]
			paddd        mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+2*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+3*4], mm1



			movq        mm1,[KnightA1]
			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightA0]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+4*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+5*4], mm1



			movq        mm1,[KnightA1]
			mov         al, byte ptr [ebx+ecx]
			 paddd       mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0


			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+6*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+7*4], mm1

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8


			jmp         EndOfInnerLight8
























	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			movq        mm2,[KnightA0]
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			paddd       mm2,mm7
			paddd		mm7,mm6
			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2

			movq        mm1,[KnightA1]
			paddw       mm5,mm5



			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			movq        mm2,[KnightA0]

			 psrlq       mm1,[MMXCoShift]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12




			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1


			movq        mm1,[KnightA1]

			mov         al, byte ptr [ebx+ecx]
			 paddd      mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0




			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+2*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+3*4], mm1

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8



			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8



	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}



// MMX texture-mapping inner loop: MMX32Render8B.
// DISCARDED: SOFTDRV
static void MMX32Render8B()
{
	guardSlow(MMXRender8B);
	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

	movq    mm3,[MMXFlashOffset13]

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax






			movq		mm4,[ebp]

			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8


			psubsw       mm5,mm4
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			paddw      mm5,mm5
			xor			eax,eax


	ReloopInnerRender8:



			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp
			paddw      mm0, mm3




			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8







	jmp Full8Loop
	DOALIGN16

		Full8Loop:
			psraw       mm5,3

			movq        mm2,[KnightB0]
			paddd       mm2,mm7
			paddd		mm7,mm6

			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2



			movq        mm1,[KnightB1]
			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightB0]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1



			movq        mm1,[KnightB1]
			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightB0]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+2*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+3*4], mm1



			movq        mm1,[KnightB1]
			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			movq        mm2,[KnightB0]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12

			movd		[edi+esi*4+4*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+5*4], mm1



			movq        mm1,[KnightB1]
			mov         al, byte ptr [ebx+ecx]
			 paddd       mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0


			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+6*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+7*4], mm1

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8
			jmp         EndOfInnerLight8
























	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			movq        mm2,[KnightB0]
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			paddd       mm2,mm7
			paddd		mm7,mm6
			psllq       mm2,12
			xor         eax,eax
			punpckhdq   mm2,mm2
			psrlq       mm2,[MMXCoShift]
			pand        mm2,[MMXCoMask]
			movd        ecx,mm2

			movq        mm1,[KnightB1]
			paddw       mm5,mm5



			 paddd       mm1,mm7
			mov         al, byte ptr [ebx+ecx]

			 paddd		 mm7,mm6
			 psllq       mm1,12

			movq		mm0, mm4
			 punpckhdq   mm1,mm1

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5

			movq        mm2,[KnightB0]

			 psrlq       mm1,[MMXCoShift]
			 paddd       mm2,mm7

			 pand        mm1,[MMXCoMask]
			paddw       mm0, mm3

			psraw       mm0,FinalShift
			 movd        ecx,mm1

			packuswb    mm0,mm0
			movq		mm1, mm4

			mov         al, byte ptr [ebx+ecx]
			 psllq       mm2,12




			movd		[edi+esi*4+0*4], mm0
			 paddd		 mm7,mm6

			pmulhw		mm1, qword ptr [edx+eax*8]
			 punpckhdq   mm2,mm2

			 psrlq       mm2,[MMXCoShift]
			paddw		mm4, mm5

			 pand        mm2,[MMXCoMask]
			paddw       mm1, mm3

			psraw       mm1,FinalShift
			packuswb    mm1,mm1

			movd        ecx,mm2
			movd		[edi+esi*4+1*4], mm1


			movq        mm1,[KnightB1]

			mov         al, byte ptr [ebx+ecx]
			 paddd      mm1,mm7

			 paddd		 mm7,mm6
			movq		mm0, mm4

			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12

			 punpckhdq   mm1,mm1
			paddw		mm4, mm5

			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm3

			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift

			 movd        ecx,mm1
			packuswb    mm0,mm0




			movq		mm1, mm4
			paddw		mm4, mm5

			mov         al, byte ptr [ebx+ecx]
			movd		[edi+esi*4+2*4], mm0

			pmulhw		mm1, qword ptr [edx+eax*8]
			paddw       mm1, mm3
			psraw       mm1, FinalShift
			packuswb    mm1,mm1
			movd		[edi+esi*4+3*4], mm1

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8



			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8




	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}



















































// MMX texture-mapping inner loop: MMX32NewRender8.
// DISCARDED: SOFTDRV
static void MMX32NewRender8()
{
	guardSlow(MMX32NewRender8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm2,[ecx]FMipSetup.HybridShift
	movq    mm3,[ecx]FMipSetup.HybridMask




			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			mov         eax,[NX]



			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1
			movq        mm1,mm7
			movq        mm0,mm4

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,3
			xor			eax,eax

			lea			esp,[esi+8]
			mov         al,byte ptr [ebx+ecx]

	ReloopInnerRender8:
			psllq		mm1, 12
			paddw		mm4, mm5

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddd       mm7, mm6

			punpckhdq   mm1, mm1
			add			esi,1

			psrlq       mm1,mm2
			xor         eax,eax

			pand        mm1,mm3



			psraw       mm0,5

			packuswb    mm0,mm0
			cmp			esi, esp

			movd        ecx,mm1
			movq        mm1,mm7

			movd		[edi+esi*4-4], mm0
			movq        mm0,mm4

			mov         al,byte ptr [ebx+ecx]
			jb			ReloopInnerRender8








			mov         eax,[NX]
			nop
			cmp         esi, eax
			psubw       mm4,mm5
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
		    psubd       mm7,mm6
			mov         eax,[SetupWalker]

			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8



	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			mov         al,byte ptr [ebx+ecx]
			jmp			ReLoopInnerRender8


	NegativeStart:
	add		eax, 8+8


	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]

	}
	unguardSlow;
}







// MMX texture-mapping inner loop: MMX32FogRender8.
// DISCARDED: SOFTDRV
static void MMX32FogRender8()
{
	guardSlow(MMX32FogRender8);
	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq        mm2,[ebp+8]
			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16 + 8]
			add         ebp,16

			psubsw       mm5,mm4
			psubsw       mm3,mm2
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			paddw       mm3,mm3


	ReloopInnerRender8:


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp

			paddw		mm0, mm2
			psraw       mm0, FinalShift
			paddw		mm2, mm3
			packuswb    mm0, mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:


#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif




			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8









	jmp Full8Loop
	DOALIGN16
		Full8Loop:

			psraw       mm5,3
			psraw       mm3,3

			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+4*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+5*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+6*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+7*4], mm0

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8
			jmp         EndOfInnerLight8








	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];

			movq        mm1,mm7
			xor         eax,eax
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			paddw		mm3,mm3
			paddw		mm5,mm5





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8

			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8



	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}





// MMX texture-mapping inner loop: MMX32FogRender8A.
// DISCARDED: SOFTDRV
static void MMX32FogRender8A()
{
	guardSlow(MMX32FogRender8A);
	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq        mm2,[ebp+8]
			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16 + 8]
			add         ebp,16

			psubsw       mm5,mm4
			psubsw       mm3,mm2
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			paddw       mm3,mm3


	ReloopInnerRender8:


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp

			paddw		mm0, mm2
			psraw       mm0, FinalShift
			paddw		mm2, mm3
			packuswb    mm0, mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:


#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif




			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8









	jmp Full8Loop
	DOALIGN16
		Full8Loop:

			psraw       mm5,3
			psraw       mm3,3

			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+4*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+5*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+6*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+7*4], mm0

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8
			jmp         EndOfInnerLight8








	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];

			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightA1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			paddw		mm3,mm3
			paddw		mm5,mm5





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightA0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8

			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8



	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}


// MMX texture-mapping inner loop: MMX32FogRender8B.
// DISCARDED: SOFTDRV
static void MMX32FogRender8B()
{
	guardSlow(MMX32FogRender8B);
	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4

























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq        mm2,[ebp+8]
			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16 + 8]
			add         ebp,16

			psubsw       mm5,mm4
			psubsw       mm3,mm2
			sub         eax,esi

			cmp         eax,8
			jnb         Full8loop
			cmp         eax,4
			jnb         Full4loop

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			paddw       mm3,mm3


	ReloopInnerRender8:


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]

			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw		mm4, mm5
			inc 		esi
			cmp			esi,esp

			paddw		mm0, mm2
			psraw       mm0, FinalShift
			paddw		mm2, mm3
			packuswb    mm0, mm0
			movd		[edi+esi*4 - 1*4 ], mm0
			jb			ReloopInnerRender8





			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:


#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif




			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8









	jmp Full8Loop
	DOALIGN16
		Full8Loop:

			psraw       mm5,3
			psraw       mm3,3

			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+4*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+5*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+6*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+7*4], mm0

			add         esi,8

			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8
			jmp         EndOfInnerLight8








	jmp Full4Loop
	DOALIGN16
		Full4Loop:

			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];

			movq        mm1,mm7
			xor         eax,eax
			paddd       mm1,[KnightB1]
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

			paddw		mm3,mm3
			paddw		mm5,mm5





			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+0*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB1]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+1*4], mm0

			mov         al, byte ptr [ebx+ecx]
			 movq        mm1,mm7
			 paddd		 mm7,mm6
			 paddd       mm1,[KnightB0]
			movq		mm0, mm4
			pmulhw		mm0, qword ptr [edx+eax*8]
			 psllq       mm1,12
			 punpckhdq   mm1,mm1
			paddw		mm4, mm5
			 psrlq       mm1,[MMXCoShift]
			paddw       mm0, mm2
			 pand        mm1,[MMXCoMask]
			psraw       mm0,FinalShift
			 movd        ecx,mm1
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+2*4], mm0



			mov         al, byte ptr [ebx+ecx]
			movq		mm0, mm4
			paddw		mm4, mm5
			pmulhw		mm0, qword ptr [edx+eax*8]
			paddw       mm0, mm2
			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			paddw       mm2,mm3
			movd		[edi+esi*4+3*4], mm0

			add         esi,4

			mov         eax,[NX]
			cmp         esi, eax
			jnb         EndOfInnerLight8

			mov			esp,[NX]
			xor			eax,eax
			jmp ReloopInnerRender8



	DOALIGN16
	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;
}



















































































































































































































































































































































































































































































// MMX texture-mapping inner loop: MMX32MaskedRender8.
// DISCARDED: SOFTDRV
static void MMX32MaskedRender8()
{
	guardSlow(MMXMaskedRender8);

	__asm {
	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopMaskedNewSpan8:
 ReloopMaskedNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm4,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    mm3,[MMXFlashOffset13]
	movq    MMXCoShift, mm4


	mov			ecx,[eax]FTexSetup.X

	DOALIGN16

	nop
	nop

	ReloopMaskedPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1

	ReloopMaskedInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,3

			lea			esp,[esi+8]
			xor			eax,eax

	ReloopMaskedInnerRender8:



			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw       mm0, mm3
			paddw		mm4, mm5

			psraw       mm0, FinalShift
			paddd		mm7, mm6

			packuswb    mm0, mm0
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]

			movd		[edi+esi*4], mm0
			pand        mm1,mm2

			inc 		esi
			movd        ecx,mm1

			cmp			esi,esp
			jb			ReloopMaskedInnerRender8

	EndLoopMaskedInnerRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopMaskedInnerTex8

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
		    psubd       mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopMaskedPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif





			add         eax,8
	        cmp         ecx,-1
			je          ReloopMaskedNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopMaskedNewSpan8






	nop
	nop

	SkipMaskedPixel:
			psllq       mm1,12

			punpckhdq   mm1,mm1
			paddw		mm4, mm5

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			pand        mm1,mm2
			inc 		esi

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopMaskedInnerRender8

			nop
			jmp			EndLoopMaskedInnerRender8














	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			jmp			ReloopMaskedInnerRender8



	NegativeStart:
	add		eax, 8+8


	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}









// MMX texture-mapping inner loop: MMX32FogMaskedRender8.
// DISCARDED: SOFTDRV
static void MMX32FogMaskedRender8()
{
	guardSlow(MMX32FogMaskedRender8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm4























			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq        mm2,[ebp+8]

			mov         eax,[NX]

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16 + 8]
			add         ebp,16

			psubsw       mm5,mm4
			psubsw       mm3,mm2

			sub         eax,esi
			cmp         eax,8
			jb          Sub8LightStretch

			psraw       mm5,3
			psraw       mm3,3

			lea			esp,[esi+8]
			xor			eax,eax


	ReloopInnerRender8:








			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1


			movq		mm0, mm4
			mov         al, byte ptr [ebx+ecx]
			paddw		mm4, mm5
			test		eax,eax
			jz          SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]

			paddw		mm0, mm2

			psraw       mm0,FinalShift
			packuswb    mm0,mm0
			movd		[edi+esi*4], mm0

		SkipMaskedPixel:
			paddw		mm2, mm3
			inc 		esi
			cmp			esi,esp
			jb			ReloopInnerRender8







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

		EndofInnerLight8:

			mov         ecx,[NextXStore]
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8













	DOALIGN16
		Sub8LightStretch:
			test		eax,eax
			jz			EndofInnerLight8
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw		mm5,mm5
			paddw		mm3,mm3
			jmp			ReloopInnerRender8


	DOALIGN16
	NegativeStart:
	add		eax, 8 + 8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]
	}

	unguardSlow;

}






// MMX texture-mapping inner loop: MMX32TranslucentRender8.
// DISCARDED: SOFTDRV
static void MMX32TranslucentRender8()
{
	guardSlow(MMX32TranslucentRender8);

	__asm {
	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,3
			lea			esp,[esi+8]

	ReloopInnerRender8:



			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			psraw       mm0, FinalShift

			paddd		mm7, mm6
			packuswb    mm0, mm0

			movd        mm3,[edi+esi*4]
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddusb     mm0,mm3

			movd		[edi+esi*4], mm0
			pand        mm1,mm2

			inc 		esi
			movd        ecx,mm1

			cmp			esi,esp
			jb			ReloopInnerRender8

	EndLoopInnerRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
		    psubd       mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif





			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8






	nop
	nop
	nop

	SkipMaskedPixel:
			psllq       mm1,12

			punpckhdq   mm1,mm1
			paddw		mm4, mm5

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			pand        mm1,mm2
			inc 		esi

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerRender8

			nop
			jmp			EndLoopInnerRender8














	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			jmp			ReLoopInnerRender8





	NegativeStart:
	add		eax, 8+8


	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}














// MMX texture-mapping inner loop: MMX32StippledRender8.
// DISCARDED: SOFTDRV
static void MMX32StippledRender8()
{
	guardSlow(MMXStippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    mm3,[MMXFlashOffset13]


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,mm2
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			lea			esp,[esi+8]

	ReloopInnerStippledRender8:



			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm3
			pand        mm1,mm2

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp

			movd		[edi+esi*4 - 2*4], mm0
			jb			ReloopInnerStippledRender8

	EndLoopInnerStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	nop
	nop
	nop

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			psrlq       mm1,[MMXCoShift]

			add 		esi,2
			pand        mm1,mm2

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerStippledRender8

			nop
			jmp			EndLoopInnerStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			psllw       mm5,2
			jmp			ReLoopInnerStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}





// MMX texture-mapping inner loop: MMX32FogStippledRender8.
// DISCARDED: SOFTDRV
static void MMX32FogStippledRender8()
{
	guardSlow(MMX32FogStippledRender8);



	__asm {

	mov		eax,[SetupWalker]

	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X

	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart










	DOALIGN16
	nop
	nop
	nop

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm2

	movq    mm3,[MMXFlashOffset13]


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq		mm2,[ebp+8]

			paddd       mm6,mm6
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6

			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm3,[ebp +16+8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm3,mm2

			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,2
			psraw       mm3,2
			lea			esp,[esi+8]

	ReloopInnerStippledRender8:



			movq		mm0, mm4
			xor         eax, eax

			movq        mm1, mm7
			mov         al,  byte ptr [ebx+ecx]

			test		eax,eax
			jz			SkipMaskedPixel

			pmulhw		mm0, qword ptr [edx+eax*8]
			psllq       mm1,12

			paddw		mm4, mm5
			punpckhdq   mm1, mm1

			psrlq       mm1,[MMXCoShift]
			paddd		mm7, mm6

			paddw       mm0, mm2
			paddw       mm2, mm3
			pand        mm1,[MMXCoMask]

			psraw       mm0, FinalShift
			add 		esi,2

			movd        ecx,mm1
			packuswb    mm0, mm0

			cmp			esi,esp

			movd		[edi+esi*4 - 2*4], mm0
			jb			ReloopInnerStippledRender8

	EndLoopInnerStippledRender8:







			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

			mov         ecx,[NextXStore]
			psubd       mm7,mm6

			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8



			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8


	nop
	nop
	nop

	SkipMaskedPixel:
			psllq       mm1, 12
			paddw		mm4, mm5

			punpckhdq   mm1, mm1
			paddd       mm7, mm6

			paddw       mm2,mm3

			psrlq       mm1,[MMXCoShift]

			add 		esi,2
			pand        mm1,[MMXCoMask]

			cmp			esi,esp

			movd        ecx,mm1
			jb			ReloopInnerStippledRender8

			nop
			jmp			EndLoopInnerStippledRender8













	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm3,MMXDeltaAdjust[eax*8];

			mov			esp,[NX]
			xor			eax,eax
			psllw       mm5,2
			psllw       mm3,2
			jmp			ReLoopInnerStippledRender8


	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax


	mov		ebp, [SavedEBP]
	mov		esp, [SavedESP]

	}
	unguardSlow;
}








// MMX texture-mapping inner loop: MMX32ModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX32ModulatedRender8()
{
	guardSlow(MMXModulatedRender8);

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm3,[ecx]FMipSetup.HybridShift
	movq    mm2,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm3
	movq    MMXCoMask,  mm2


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ +8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +8]
			add         ebp,8

			psubsw      mm5,mm4
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm5,3
			xor         eax,eax
			lea			esp,[esi+8]
			mov         al, byte ptr [ebx+ecx]

	ReloopInnerRender8:



			movq		mm0, mm4
			movq        mm1, mm7




			pmulhw		mm0, qword ptr [edx+eax*8]
			psubd       mm3,mm3

			punpcklbw   mm3,[edi+esi*4]
			psllq       mm1,12

			psrlw       mm3,1
			paddd		mm7, mm6

			pmulhw      mm0,mm3
			punpckhdq   mm1,mm1

			psrlq       mm1,[MMXCoShift]
			paddw		mm4, mm5

			pand        mm1,[MMXCoMask]
			psrlw       mm0,FinalShift -1

			packuswb    mm0,mm0
			movd        ecx,mm1

			movd		[edi+esi*4],mm0
			inc 		esi

			xor         eax,eax
			cmp			esi,esp

			mov         al, byte ptr [ebx+ecx]
			jb			ReloopInnerRender8









			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
		    psubd       mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif




			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,8

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8






























	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm5,mm5
			mov         al, byte ptr [ebx+ecx]
			jmp			ReLoopInnerRender8



	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]

	}
	unguardSlow;
}






// MMX texture-mapping inner loop: MMX32FogModulatedRender8.
// DISCARDED: SOFTDRV
static void MMX32FogModulatedRender8()
{
	guardSlow(MMX32FogModulatedRender8);

	FMMX  MMX32FogDelta;

	__asm {
	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp
	mov		[SavedESP], esp

	mov		ebp,offset Photon
	mov		edi,[ScreenDest]
	mov		esi,[eax]FTexSetup.X
	mov     edx,[MMXColors]
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	mov     ecx,[eax]FTexSetup.CoSetup
	movq	mm7,[eax]FTexSetup.Tex
	add     eax, 1* (3*8)


	mov		ebx,[ecx]FMipSetup.Data
	movq    mm2,[ecx]FMipSetup.HybridShift
	movq    mm4,[ecx]FMipSetup.HybridMask
	movq    MMXCoShift, mm2
	movq    MMXCoMask,  mm4


			mov			ecx,[eax]FTexSetup.X
	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Tex
			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1 * (3*8)
			mov         [NextXStore],ecx
			mov			[SetupWalker],eax


			movq		mm4,[ebp]
			movq		mm3,[ebp +8]
			mov         eax,[NX]


			movq        mm1,mm7
			paddd		mm7,mm6
			psllq       mm1,12
			punpckhdq   mm1,mm1
			psrlq       mm1,[MMXCoShift]
			pand        mm1,[MMXCoMask]
			movd        ecx,mm1

	ReloopInnerTex8:
	        movq        mm5,[ebp +16]
			movq        mm2,[ebp +16 +8]
			add         ebp,16

			psubsw      mm5,mm4
			psubsw      mm2,mm3
			sub         eax,esi
			cmp         eax,8
			jbe         Sub8LightStretch

			psraw       mm2,3
			psraw       mm5,3
			movq        [MMX32FogDelta],mm2

			xor			eax,eax
			lea			esp,[esi+8]
			mov         al, byte ptr [ebx+ecx]

	ReloopInnerRender8:



			movq		mm0, mm4
			movq        mm1, mm7





			pmulhw		mm0, qword ptr [edx+eax*8]
			psubd       mm2,mm2

			punpcklbw   mm2,[edi+esi*4]
			psllq       mm1,12

			psrlw       mm2,1
			paddd		mm7, mm6

			pmulhw      mm0,mm2
			punpckhdq   mm1,mm1

			psrlq       mm1, [MMXCoShift]

			paddw		mm4, mm5

			movq        mm2, mm3
			psraw       mm2, FinalShift

			paddw       mm3, [MMX32FogDelta]
			psrlw       mm0, FinalShift -1

			pand        mm1,[MMXCoMask]
			paddw       mm0, mm2

			movd        ecx,mm1
			packuswb    mm0,mm0

			inc 		esi
			xor         eax,eax

			cmp			esi,esp
			mov         al, byte ptr [ebx+ecx]

			movd		[edi+esi*4-4],mm0
			jb			ReloopInnerRender8









			mov         eax,[NX]
			nop
			cmp         esi, eax
			jb          ReloopInnerTex8

#if INDICATOR
		  	pcmpeqd      mm0,mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif

			mov         ecx,[NextXStore]
		    psubd       mm7,mm6
			mov         eax,[SetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8

#if MIPINDICATOR
		  	pcmpeqd      mm0, mm0
	        movd		[edi+esi*4 - 1*4 ], mm0
#endif




			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			add			eax,8

			add         ebp,16

			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8

































	DOALIGN16
	Sub8LightStretch:
			pmulhw		mm5,MMXDeltaAdjust[eax*8];
			pmulhw		mm2,MMXDeltaAdjust[eax*8];
			mov			esp,[NX]
			xor			eax,eax
			paddw       mm2,mm2
			paddw       mm5,mm5
			movq        [MMX32FogDelta],mm2
			mov         al, byte ptr [ebx+ecx]
			jmp			ReLoopInnerRender8



	NegativeStart:
	add		eax, 8+8

	DOALIGN16
	EndOfLine:
	mov		[SetupWalker],eax

	mov		esp, [SavedESP]
	mov		ebp, [SavedEBP]

	}
	unguardSlow;

}








// MMX light-map inner loop: MMXLight8.
// DISCARDED: SOFTDRV
static void MMXLight8()
{
	guardSlow(MMXLight8);

__asm {

	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp

	mov		ebp,offset Photon
	mov		esi,[eax]FTexSetup.X
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	movq	mm3,[eax]FTexSetup.Lit

	add     eax, 1* (3*8)

	mov		ecx,[eax]FTexSetup.X




	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Lit
			movq		mm0,mm3

			add         ecx,esi
			movq		mm1,mm3

			movq        [MMXLitDelta],mm6
			psrld		mm0, 16

			pand		mm0, [LightMip.Mask]
			psrlw		mm1,1

			packssdw mm0, mm0
			mov         dword ptr [NX],ecx

			pmaddwd  mm0, [LightMip.Mult]

			paddd    mm3, mm6

			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1*(3*8)

			mov         [NextXStore],ecx
			mov			[PhotonSetupWalker],eax




			movd     ebx, mm0
			movq     mm2,mm1


			punpcklwd mm1,mm1
			mov       edi, [LightMip.USize]
			punpckldq mm1,mm1
			mov       edx, [LightMip.Data]
			punpckhwd mm2,mm2
			punpckldq mm2,mm2
			lea       ebx, [ebx*4 + edx]


	ReloopInnerLight8:






			pxor      mm4,mm4
			pxor      mm5,mm5

			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6

			punpcklbw mm5, [ebx+4]
			pxor      mm7,mm7

			punpcklbw mm6, [ebx+edi*4]
			psubsw    mm5, mm4

			punpcklbw mm7, [ebx+edi*4+4]

			psubsw		mm7, mm6

			pmulhw		mm5, mm1
				movq		mm0,mm3

			pmulhw		mm7, mm1
				movq		mm1,mm3

				psrld		mm0, 16
				psrlw		mm1, 1

				pand		mm0, [LightMip.Mask]
			psllw	    mm5, 1

			psllw	    mm7, 1
			paddw		mm5, mm4

				packssdw mm0, mm0
			paddw		mm7, mm6

				pmaddwd  mm0, [LightMip.Mult]
			psubsw		mm7, mm5

				paddd    mm3,[MMXLitDelta]
			pmulhw		mm7, mm2

				movq     mm2,mm1
			psrlw		mm5, 1

				movd     ebx, mm0
				punpcklwd mm1,mm1

 			paddw		mm7, mm5
				punpckldq mm1,mm1

			pmulhw		mm7,MMXFlashCompress
				punpckhwd mm2,mm2

				punpckldq mm2,mm2
				lea       ebx, [ebx*4 + edx]

			add         esi,8

			psllw		mm7,2
			mov         eax,[NX]

			movq		[ebp], mm7

			add			ebp,8

			cmp         esi, eax
			jb          ReloopInnerLight8



			psubd      mm3,[MMXLitDelta]


			mov         ecx,[NextXStore]
			mov         eax,[PhotonSetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8


			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8


			movq        mm3,[eax]
			add         eax,8
			mov         [PhotonSetupWalker],eax
			call		SampleLight
			mov         eax,[PhotonSetupWalker]






			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8




	DOALIGN16
	SampleLight:
			movq     mm0,mm3
			movq     mm1,mm3

			paddd    mm3,[MMXLitDelta]
			psrld    mm0, 16

			pand     mm0, [LightMip.Mask]
			psrlw    mm1,1

			packssdw mm0, mm0
			movq     mm2,mm1

			pmaddwd  mm0, [LightMip.Mult]


			punpcklwd mm1,mm1

			mov       edi, [LightMip.USize]
			punpckldq mm1,mm1

			mov       edx, [LightMip.Data]
			punpckhwd mm2,mm2

			movd     ebx, mm0
			punpckldq mm2,mm2

			lea       ebx, [ebx*4 + edx]




			pxor      mm4,mm4
			pxor      mm5,mm5
			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6
			punpcklbw mm5, [ebx+4]
			pxor      mm7,mm7
			punpcklbw mm6, [ebx+edi*4]
			psubsw    mm5, mm4
			punpcklbw mm7, [ebx+edi*4+4]










			psubsw		mm7, mm6
			pmulhw		mm5, mm1
			pmulhw		mm7, mm1

			psllw	    mm5, 1
			psllw	    mm7, 1

			paddw		mm5, mm4
			paddw		mm7, mm6

			psubsw		mm7, mm5

			pmulhw		mm7, mm2
			psrlw		mm5, 1
 			paddw		mm7, mm5






			pmulhw		mm7,MMXFlashCompress
			psllw		mm7,2




			movq		[ebp], mm7
			add			ebp,8
			retn





		DOALIGN16
		NegativeStart:

		EndOfLine:


		mov		ebp, [SavedEBP]
	}

	unguardSlow;
}











































































































































































































// MMX light-map inner loop: MMXFogLight8.
// DISCARDED: SOFTDRV
static void MMXFogLight8()
{














	guardSlow(MMXFogLight8);

__asm {

	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp

	mov		ebp,offset Photon
	mov		esi,[eax]FTexSetup.X
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	movq	mm7,[eax]FTexSetup.Lit
	movq    [MMXLit],mm7
	add     eax, 1* (3*8)


	mov		ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Lit
			movq        [MMXLitDelta],mm6

			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1*(3*8)
			mov			[PhotonSetupWalker],eax

	ReloopInnerLight8:

			movq		mm7,[MMXLit]

			call		SampleFogLight ;

			add         esi,8
			mov         ebx,[NX]
			cmp         esi, ebx
			jb          ReloopInnerLight8




			mov         eax,[PhotonSetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8





			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8



			movq         mm7,[eax]
			add          eax,8
			mov          [PhotonSetupWalker],eax
			call		 SampleFogLight
			mov          eax,[PhotonSetupWalker]


			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8




	jmp ExtraSample
	DOALIGN16
	ExtraSample:

			movq		mm6,[MMXLitDelta]
			movq		mm7,[MMXLit]
			psrad		mm6,1
			psubd		mm7,mm6
			call		SampleFogLight

			mov         eax,[PhotonSetupWalker]
			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax+8]FTexSetup.X
			add         eax,8
			jmp			ReloopNewSpan8


		DOALIGN16
		SampleFogLight:

			movq     mm1,mm7
			movq     mm0,mm7
			psrld    mm0, 16
			pand     mm0, [LightMip.Mask]
			psrlw    mm1,1

			packssdw mm0, mm0
			pmaddwd  mm0, [LightMip.Mult]

			paddd    mm7,[MMXLitDelta]
			movd     eax, mm0
			movq     mm2,mm1
			movq     [MMXLit],mm7


			punpcklwd mm1,mm1

			mov       edi, [LightMip.USize]
			punpckldq mm1,mm1

			mov       edx, [LightMip.Data]
			punpckhwd mm2,mm2

			punpckldq mm2,mm2
			lea       ebx, [eax*4 + edx]




			pxor      mm4,mm4
			pxor      mm5,mm5

			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6

			punpcklbw mm5, [ebx+4]
			pxor      mm7,mm7

			punpcklbw mm6, [ebx+edi*4]
			psubsw     mm5, mm4

			punpcklbw mm7, [ebx+edi*4+4]











			pmulhw    mm5, mm1
			psubsw     mm7, mm6

			pmulhw    mm7, mm1
			psllw	   mm5, 1

			psllw	   mm7, 1

			paddw     mm5, mm4
			paddw     mm7, mm6

			psubsw     mm7, mm5

			pmulhw    mm7, mm2
			psrlw     mm5, 1
 			paddw     mm7, mm5







			mov       edx, [LightMip.FogData]
			lea       ebx, [eax*4 + edx]




			pxor      mm4,mm4
			pxor      mm5,mm5
			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6
			punpcklbw mm5, [ebx+4]
			pxor      mm3,mm3
			punpcklbw mm6, [ebx+edi*4]
			punpcklbw mm3, [ebx+edi*4+4]









			psubsw     mm5, mm4

			pmulhw    mm5, mm1
			psubsw     mm3, mm6

			pmulhw    mm3, mm1
			psllw	   mm5, 1

			psllw	   mm3, 1

			paddw     mm5, mm4
			paddw     mm3, mm6

			psubsw     mm3, mm5

			pmulhw    mm3, mm2
			psrlw     mm5, 1

			pmulhw    mm7, MMXFlashCompress

 			paddw     mm3, mm5





#if ALPHAFOG






			movq        mm4, [MMX14Bits]
			psubsw      mm4, mm3

			psrlq		mm4,16+16+16
			punpcklwd	mm4,mm4
			punpckldq	mm4,mm4

#else
			movq       mm4, [MMX14Bits]
			psubsw     mm4, mm3
#endif

			pmulhw    mm3, MMXFlashCompress


			pmulhw    mm7, mm4
			paddw     mm3, MMXFlashOffset13
			psllw     mm7,4


			movq      [ebp+8], mm3
			movq      [ebp+0], mm7

			add       ebp,16
			ret


		DOALIGN16

		NegativeStart:

		EndOfLine:



		mov		ebp, [SavedEBP]
	}
	unguardSlow;
}



// MMX light-map inner loop: MMXScaledFogLight8.
// DISCARDED: SOFTDRV
static void MMXScaledFogLight8()
{



	guardSlow(MMXScaledFogLight8);

__asm {

	mov		eax,[SetupWalker]
	mov		[SavedEBP], ebp

	mov		ebp,offset Photon
	mov		esi,[eax]FTexSetup.X
	test	esi,esi
	js		NegativeStart

 ReloopNewSpan8:
 ReloopNewMip8:

	movq	mm7,[eax]FTexSetup.Lit
	movq    [MMXLit],mm7
	add     eax, 1* (3*8)


	mov		ecx,[eax]FTexSetup.X

	ReloopPerspective8:

			movq        mm6,[eax]FTexSetup.Lit
			movq        [MMXLitDelta],mm6

			add         ecx,esi
			mov         dword ptr [NX],ecx
			mov         ecx,[eax+ 8*3]FTexSetup.X
			add			eax, 1*(3*8)
			mov			[PhotonSetupWalker],eax





	ReloopInnerLight8:

			movq     mm7,[MMXLit]

			call  SampleFogLight ;

			add         esi,8
			mov         ebx,[NX]
			cmp         esi, ebx
			jb          ReloopInnerLight8







			mov         eax,[PhotonSetupWalker]
			test		ecx,ecx
			jns			ReloopPerspective8





			add         eax,8
	        cmp         ecx,-1
			je          ReloopNewMip8

			movq         mm7,[eax]
			add          eax,8
			mov          [PhotonSetupWalker],eax
			call		 SampleFogLight
			mov          eax,[PhotonSetupWalker]


			cmp         ecx,-3
			jle         EndOfLine


			mov			esi,[eax]FTexSetup.X
			jmp			ReloopNewSpan8




	jmp ExtraSample
	DOALIGN16
	ExtraSample:

			movq		mm6,[MMXLitDelta]
			movq		mm7,[MMXLit]
			psrad		mm6,1
			psubd		mm7,mm6
			call		SampleFogLight

			mov         eax,[PhotonSetupWalker]
			cmp         ecx,-3
			jle         EndOfLine

			mov			esi,[eax+8]FTexSetup.X
			add         eax,8
			jmp			ReloopNewSpan8



		DOALIGN16
		SampleFogLight:

			movq     mm1,mm7
			movq     mm0,mm7
			psrld    mm0, 16
			pand     mm0, [LightMip.Mask]
			psrlw    mm1,1
			packssdw mm0, mm0
			pmaddwd  mm0, [LightMip.Mult]

			paddd    mm7,[MMXLitDelta]
			movd     eax, mm0
			movq     mm2,mm1
			movq     [MMXLit],mm7


			punpcklwd mm1,mm1

			mov       edi, [LightMip.USize]
			punpckldq mm1,mm1

			mov       edx, [LightMip.Data]
			punpckhwd mm2,mm2

			punpckldq mm2,mm2
			lea       ebx, [eax*4 + edx]




			pxor      mm4,mm4
			pxor      mm5,mm5
			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6
			punpcklbw mm5, [ebx+4]
			pxor      mm7,mm7
			punpcklbw mm6, [ebx+edi*4]
			psubsw    mm5, mm4
			punpcklbw mm7, [ebx+edi*4+4]











			 pmulhw    mm5, mm1
			 psubsw     mm7, mm6

			 pmulhw    mm7, mm1
			 psllw	   mm5, 1

			 psllw	   mm7, 1

			 paddw     mm5, mm4
			 paddw     mm7, mm6

			 psubsw     mm7, mm5

			 pmulhw    mm7, mm2
			 psrlw     mm5, 1
 			 paddw     mm7, mm5







			mov       edx, [LightMip.FogData]
			lea       ebx, [eax*4 + edx]




			pxor      mm4,mm4
			pxor      mm5,mm5
			punpcklbw mm4, [ebx+0]
			pxor      mm6,mm6
			punpcklbw mm5, [ebx+4]
			pxor      mm3,mm3
			punpcklbw mm6, [ebx+edi*4]
			psubsw    mm5, mm4
			punpcklbw mm3, [ebx+edi*4+4]














			 pmulhw    mm5, mm1
			 psubsw     mm3, mm6

			 pmulhw    mm3, mm1
			 psllw	   mm5, 1

			 psllw	   mm3, 1

			 paddw     mm5, mm4
			 paddw     mm3, mm6

			 psubsw     mm3, mm5

			 pmulhw    mm3, mm2
			 psrlw     mm5, 1
 			 paddw     mm3, mm5





			 movq      mm4, [MMX14Bits]

			 psubsw    mm4, mm3

			 pmulhw    mm7, MMXFlashCompress
			 pmulhw    mm7, mm4
			 psllw     mm7,4


			 movq      [ebp], mm7
			 add       ebp,8

			 ret


		DOALIGN16

		NegativeStart:

		EndOfLine:

		mov		ebp, [SavedEBP]
	}
	unguardSlow;
}


#endif

// Builds the four-entry palette used for quad-texel lookups.
// FUNCTION: SOFTDRV 0x10D40E60
static inline void MakeQuadPalette(DWORD* QuadPalette, FRainbowPtr OrigPal)
{



	for( int i=0; i<NUM_PAL_COLORS; i++ )
	{
		QuadPalette[i] =
		 	(((DWORD)OrigPal.PtrBYTE[i*4+0] >> 2) <<  0)
		+	(((DWORD)OrigPal.PtrBYTE[i*4+1] >> 2) <<  8)
		+	(((DWORD)OrigPal.PtrBYTE[i*4+2] >> 2) << 16);
	}
}





// Picks the mip level for a depth.
// DISCARDED: SOFTDRV
static inline FMipSetup* CalcMip( FLOAT Z )
{
	static DWORD Temp;
	*(FLOAT*)&Temp = Z;
	return MipTbl[Temp>>23];
}


inline UBOOL DifferenceIsSmall(const FLOAT P1, const FLOAT P2 )
{
	FLOAT Temp = P1 - P2;





	return ( ( (*(DWORD*)&Temp) & ~0x80000000 ) <= 0x38d1b717  );
}




inline void USoftwareRenderDevice::RenderSurfSpansMMX32(FRainbowPtr& DestPtr, FSurfaceInfo& Surface,INT TaskStartY, INT TaskEndY)
{
	guardSlow(USoftwareRenderDevice::RenderSurfSpansMMX32);

	if (!(Surface.LightMap))
	{
		if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
			guardSlow(UnlitStippled32);
				MMXUnlitLight8();
				MMX32StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			unguardSlow;
			}
		}
		if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX32TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX32ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX32MaskedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
			guardSlow(UnlitNormal32);
				MMXUnlitLight8();
				if (YR & 1) MMX32Render8A(); else MMX32Render8B();
				DestPtr.PtrBYTE += GByteStride;
			unguardSlow;
			}
		}
	}
	else if (Surface.FogMap)
	{
		if (RenderMode == DRAWNORMAL)
		{
			if (TextureSmooth)
			{
				for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
				{
					MMXFogLight8();
					if (YR & 1) MMX32FogRender8A(); else MMX32FogRender8B();
					DestPtr.PtrBYTE += GByteStride;
				}
			}
			else
			{
				for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
				{
					MMXFogLight8();

					MMX32FogRender8();
					DestPtr.PtrBYTE += GByteStride;
				}
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXScaledFogLight8();
				MMX32TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX32FogStippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX32FogModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX32FogMaskedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}

	else

	{
		if (RenderMode == DRAWNORMAL)
		{
			if (TextureSmooth)
			{
				for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
				{
					MMXLight8();
					if (YR & 1) MMX32Render8A(); else MMX32Render8B();
					DestPtr.PtrBYTE += GByteStride;
				}
			}
			else
			{
				for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
				{
					MMXLight8();
					MMX32Render8UnrolledFaster();
					DestPtr.PtrBYTE += GByteStride;
				}
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX32TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
			guardSlow(LitStippled32);
				MMXLight8();
				MMX32StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			unguardSlow;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX32ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX32MaskedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	unguardSlow;
}


inline void USoftwareRenderDevice::RenderSurfSpansMMX15(FRainbowPtr& DestPtr, FSurfaceInfo& Surface,INT TaskStartY, INT TaskEndY)
{
	guardSlow(USoftwareRenderDevice::RenderSurfSpansMMX15);

	if (!(Surface.LightMap))
	{
		if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX15StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX15TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX15ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				if (YR & 1) MMX15MaskedRender8A(); else MMX15MaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				if (YR & 1) MMX15Render8A();  else MMX15Render8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	else
	if (Surface.FogMap)
	{
		if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				if (YR & 1) MMX15FogRender8CoolA();  else MMX15FogRender8CoolB();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXScaledFogLight8();
				MMX15TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX15FogStippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX15FogModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if  (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				if (YR & 1) MMX15FogMaskedRender8A(); else MMX15FogMaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	else
	{
		if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				if (YR & 1) MMX15Render8A(); else MMX15Render8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX15TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX15StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX15ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				if (YR & 1) MMX15MaskedRender8A();  else MMX15MaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	unguardSlow;
}

inline void USoftwareRenderDevice::RenderSurfSpansMMX16(FRainbowPtr& DestPtr, FSurfaceInfo& Surface,INT TaskStartY, INT TaskEndY)
{
	guardSlow(USoftwareRenderDevice::RenderSurfSpansMMX16);

	if (!(Surface.LightMap))
	{
		if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX16StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX16TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				MMX16ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				if (YR & 1) MMX16MaskedRender8A(); else MMX16MaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXUnlitLight8();
				if (YR & 1) MMX16Render8A();  else MMX16Render8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	else
	if (Surface.FogMap)
	{
		if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				if (YR & 1) MMX16FogRender8CoolA();  else MMX16FogRender8CoolB();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXScaledFogLight8();
				MMX16TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX16FogStippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				MMX16FogModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if  (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXFogLight8();
				if (YR & 1) MMX16FogMaskedRender8A(); else MMX16FogMaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	else
	{
		if (RenderMode == DRAWNORMAL)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				if (YR & 1) MMX16Render8A(); else MMX16Render8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWTRANSLUCENT)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX16TranslucentRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWSTIPPLED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX16StippledRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMODULATED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				MMX16ModulatedRender8();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
		else if (RenderMode == DRAWMASKED)
		{
			for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
			{
				MMXLight8();
				if (YR & 1) MMX16MaskedRender8A();  else MMX16MaskedRender8B();
				DestPtr.PtrBYTE += GByteStride;
			}
		}
	}
	unguardSlow;
}

// Draws one BSP surface: texture, light map and fog map, through the span
// buffer, with the inner loops for the CPU and pixel format in use.
// FUNCTION: SOFTDRV 0x10D28490
void USoftwareRenderDevice::DrawComplexSurface( FSceneNode* Frame, FSurfaceInfo& Surface, FSurfaceFacet& Facet )

{
	guard(USoftwareRenderDevice::DrawComplexSurface);
	FMemMark Mark(GMem);


	void (*MergePass)( INT Y, INT X, INT InnerX ) = NULL;



	INT IsModulated   = (Surface.PolyFlags & PF_Modulated);
	INT IsTranslucent = (Surface.PolyFlags & PF_Translucent);
	INT IsMasked      = (Surface.PolyFlags & PF_Masked);
	INT IsStippled    = (IsTranslucent) && (FastTranslucency);

	INT RefreshSetupFlag = 0;




	RenderMode = DRAWNORMAL;
	if (IsMasked)		RenderMode = DRAWMASKED;
	if (IsModulated)	RenderMode = DRAWMODULATED;
	if (IsTranslucent)	RenderMode = DRAWTRANSLUCENT;
	if (IsStippled)		RenderMode = DRAWSTIPPLED;



	if( Surface.PolyFlags & PF_FlatShaded )
	{

		FRainbowPtr Line = Frame->Screen(0, Facet.Span->StartY);
		if( Viewport->ColorBytes==2 )
		{
			_WORD HiColor = (Viewport->Caps & CC_RGB565) ? Surface.FlatColor.HiColor565() : Surface.FlatColor.HiColor555();
			for( int i=Facet.Span->StartY; i<Facet.Span->EndY; i++ )
			{
				for( FSpan* Span = Facet.Span->Index[i-Facet.Span->StartY]; Span; Span=Span->Next )
					for( int j=Span->Start; j<Span->End; j++ )
						Line.PtrWORD[j] = HiColor;
				Line.PtrBYTE += GByteStride;
			}
		}
		else if( Viewport->ColorBytes==4 )
		{
			DWORD TrueColor = Surface.FlatColor.TrueColor();
			for( int i=Facet.Span->StartY; i<Facet.Span->EndY; i++ )
			{
				for( FSpan* Span = Facet.Span->Index[i-Facet.Span->StartY]; Span; Span=Span->Next )
					for( int j=Span->Start; j<Span->End; j++ )
						Line.PtrDWORD[j] = TrueColor;
				Line.PtrBYTE += GByteStride;
			}
		}
	}
	else
	{




		static int SavedColorBytes;
		static FLOAT PError, PError05, PErrorSqr;
		static int MaxSub;


		static INT OldFrameLocks = -1;
		if (FrameLocksCounter != OldFrameLocks)
		{
			OldFrameLocks = FrameLocksCounter;
			static FLOAT	SavedBrightness=-1.0;
			static FVector	SavedScale, SavedFog;
			static DWORD	SavedCaps,SavedRenderMode;

			TextureSmooth = ( (LowResTextureSmooth && (Frame->X<=400)) ||  (HighResTextureSmooth && (Frame->X>400)) );

			if
			(	Viewport->GetOuterUClient()->Brightness != SavedBrightness
			||	Viewport->ColorBytes	     != SavedColorBytes
			||	SavedScale				     != FlashScale
			||	SavedFog				     != FlashFog
			||	(Viewport->Caps&CC_RGB565)   != (SavedCaps&CC_RGB565)
			||  SavedRenderMode              != RenderMode )
			{

				RefreshSetupFlag = 1;
				PerspError = PERSPECTIVEACCURACY * 400.f / (FLOAT)Frame->X;
				PError     = PerspError;
				PError05   = PerspError * 0.5;
				PErrorSqr  = PerspError * PerspError * 0.25;


				MaxSub = (Min( Frame->X >> 1, MAXPERSPSUBDIVSIZE) & ~7);

				if (GIsMMX)
				{
					InitMMXFlashes ( Viewport->GetOuterUClient()->Brightness, Viewport->ColorBytes, Viewport->Caps);
				}
				else
				{
					InitColorTables( Viewport->GetOuterUClient()->Brightness, Viewport->ColorBytes, Viewport->Caps);
				}

				SavedFog		= FlashFog;
				SavedScale		= FlashScale;
				SavedColorBytes = Viewport->ColorBytes;
				SavedBrightness = Viewport->GetOuterUClient()->Brightness;
				SavedCaps       = Viewport->Caps;
				SavedRenderMode = RenderMode;
			}
		}

		FLOAT    DivSub=0;




		FCacheItem* Item;
		if ( GIsMMX )
		{
			QWORD CacheID = MakeCacheID((ECacheIDBase)CID_SurfMMXPalette,Surface.Texture->PaletteCacheID);
			MMXColors = (FMMX*)GCache.Get( CacheID, Item );
			if( !MMXColors )
			{
				MMXColors = (FMMX*)GCache.Create( CacheID, Item, NUM_PAL_COLORS * sizeof(FMMX) );
				for( int i=0; i<NUM_PAL_COLORS; i++ )
				{

					MMXColors[i].R = (INT)Surface.Texture->Palette[i].B << 7;
					MMXColors[i].G = (INT)Surface.Texture->Palette[i].G << 7;
					MMXColors[i].B = (INT)Surface.Texture->Palette[i].R << 7;

				}
			}
		}
		else
		{

			QWORD CacheID = MakeCacheID((ECacheIDBase)CID_SurfPalette,Surface.Texture->PaletteCacheID);

			if (IsTranslucent)
			{
				if	( Viewport->ColorBytes==2 )
				{
					if (IsStippled)
					{
						MergePass = MergePass1516Stippled;
					}
					else
					{
						if (Viewport->Caps&CC_RGB565) MergePass = MergePass16Translucent;
						          				else  MergePass = MergePass15Translucent;
					}
				}
				else if	( Viewport->ColorBytes==4 )
				{
					if (IsStippled) MergePass = MergePass32Stippled;
					else			MergePass = MergePass32Translucent;
				}
			}
			else if (IsMasked)
			{
				if	( Viewport->ColorBytes==2 )	MergePass = MergePass1516Masked;
				else if	( Viewport->ColorBytes==4 )	MergePass = MergePass32Masked;
			}
			else if (IsModulated)
			{
				if	( Viewport->ColorBytes==2 )
				{
					if (Surface.LightMap)
					{
						if (Viewport->Caps&CC_RGB565) MergePass = MergePass16Modulated;
											     else MergePass = MergePass15Modulated;
					}
					else
					{
							if (Viewport->Caps&CC_RGB565) MergePass = MergePass16ModulatedUnlit;
													 else MergePass = MergePass15ModulatedUnlit;
					}
				}
				else if	( Viewport->ColorBytes==4 )
				{
					if (Surface.LightMap) MergePass = MergePass32Modulated;
					                 else MergePass = MergePass32ModulatedUnLit;
				}
			}
			else
			{
				if	( Viewport->ColorBytes==2 )	MergePass = MergePass1516;
				else if	( Viewport->ColorBytes==4 )	MergePass = MergePass32;
			}

			DWORD* ColorsPtr = (DWORD*)GCache.Get( CacheID, Item );

			if( !ColorsPtr )
			{
				ColorsPtr = (DWORD*)GCache.Create( CacheID, Item, NUM_PAL_COLORS * sizeof(DWORD) );
				MakeQuadPalette( ColorsPtr, Surface.Texture->Palette );
			}

			static QWORD LastPaletteCacheID=0;
			if ( CacheID != LastPaletteCacheID )
			{
				LastPaletteCacheID = CacheID;
				for( int i=0; i<NUM_PAL_COLORS; i++ )
					Colors[i] = ColorsPtr[i];
			}
			else Colors[0] = ColorsPtr[0];

			if (IsMasked || IsTranslucent) Colors[0] = 0xFFFFFFFF;

		}







		static QWORD TextureDataID = 0;
		static DWORD LastTextureID = 0;


		FMipmapBase* FirstMip = Surface.Texture->Mips[0];
		DWORD ThisTextureID = (FirstMip->UBits) + ((FirstMip->VBits)<<8) + ((Surface.Texture->NumMips)<<16);











		if ( (ThisTextureID != LastTextureID) || RefreshSetupFlag )
		{
			LastTextureID = ThisTextureID;



			if (GIsMMX)
			{
				for( int i=0; i<ARRAY_COUNT(Mips); i++ )
				{
					INT iMip            = Min(i,Surface.Texture->NumMips-1);
					FMipmapBase& Src	= *Surface.Texture->Mips[iMip];
					Mips[i].Data		= Src.DataPtr;
					Mips[i].TexURotate  = 32 - iMip + (FixedBits - 12) - Src.UBits;
					Mips[i].TexVRotate  = 32 - iMip + (FixedBits - 12);
					Mips[i].HybridShift.Q  = 32-Src.UBits;
					Mips[i].HybridMask.DL  = 0x3FFFFFFF >> (30- (Src.UBits + Src.VBits ));
				}
			}
			else

			{
				for( int i=0; i<ARRAY_COUNT(Mips); i++ )
				{
					INT iMip            = Min(i,Surface.Texture->NumMips-1);
					FMipmapBase& Src	= *Surface.Texture->Mips[iMip];
					Mips[i].Data		= Src.DataPtr;
					Mips[i].Mask.DH		= Src.VSize-1;
					Mips[i].RMask.DH	= ~Mips[i].Mask.DH;
					Mips[i].Mask.DL	    = (Src.VSize-1) | (0xffff0000 << ( FixedBits-Src.UBits));
					Mips[i].LVShift		= FixedBits - iMip;
					Mips[i].HUShift		= FixedBits - Src.UBits - iMip;
					Mips[i].Func		= TexturePassFunctions[iMip][Src.UBits];
				}
			}

			TextureDataID = Surface.Texture->CacheID;
		}
		else
		{
			if (TextureDataID != Surface.Texture->CacheID)
			{
				TextureDataID = Surface.Texture->CacheID;
				for( int i=0; i<ARRAY_COUNT(Mips); i++ )
				{
					INT iMip            = Min(i,Surface.Texture->NumMips-1);
					FMipmapBase& Src	= *Surface.Texture->Mips[iMip];
					Mips[i].Data		= Src.DataPtr;
				}
			}
		}


		FLOAT  InvTexUScale,InvTexVScale;
		FLOAT  UScaleFixedMult,VScaleFixedMult;

		if ((Surface.Texture->UScale != 1.f) || (Surface.Texture->VScale != 1.f))
		{

			if ((Surface.Texture->UScale == 2.f) && (Surface.Texture->VScale ==2.f))

			{
				InvTexUScale = 0.5f;
				InvTexVScale = 0.5f;
			}
			else
			{
				InvTexUScale = 1.f/ Surface.Texture->UScale;
				InvTexVScale = 1.f/ Surface.Texture->VScale;
			}
		}
		else
		{
			InvTexUScale = 1.f;
			InvTexVScale = 1.f;
		}


		UScaleFixedMult = FixedMult * InvTexUScale;
		VScaleFixedMult = FixedMult * InvTexVScale;





		static INT LastWasUnlit = 0;

		INT LightUF=0.f, LightVF=0.f;





		LightMip.FogData.PtrVOID = NULL;
		if( Surface.FogMap)
			LightMip.FogData.PtrVOID = Surface.FogMap->Mips[0]->DataPtr;

		LightMip.Data.PtrVOID = NULL;
		if( Surface.LightMap )
		{
			LastWasUnlit = 0;

			LightUF	= UScaleFixedMult * ( Surface.LightMap->Pan.X - Surface.Texture->Pan.X );
			LightVF	= VScaleFixedMult * ( Surface.LightMap->Pan.Y - Surface.Texture->Pan.Y );

			FMipmapBase& SrcMip		= *Surface.LightMap->Mips[0];
			LightMip.Data.PtrVOID	= SrcMip.DataPtr;


			if (GIsMMX)
			{
				LightMip.Mask.DL		= ((SrcMip.USize)-1);
				LightMip.Mask.DH		= ((SrcMip.VSize)-1);

				LightMip.UScale 	= Surface.Texture->UScale / ( Surface.LightMap->UScale );
				LightMip.UScale8	= 8.f * LightMip.UScale;

				LightMip.VScale 	= Surface.Texture->VScale / ( Surface.LightMap->VScale );
				LightMip.VScale8	= 8.f * LightMip.VScale;

				LightMip.Mult.Q		= 1 + ( (SrcMip.USize) << FixedBits);
				LightMip.USize      = SrcMip.USize;
			}
			else

			{

				PrevLitCoordinate.Q      = 0xFFFFFFFFFFFFFFFF;
				LightUBits				= SrcMip.UBits;

				LightMip.Mask.DL		= (SrcMip.VSize-1) | (0xffff0000 << (FixedBits-SrcMip.UBits));
				LightMip.Mask.DH		= (SrcMip.VSize*8)-1;
				LightMip.RMask.DH		= ~LightMip.Mask.DH;

				LightMip.LVShift		= FixedBits + 3;
				LightMip.HUShift		= FixedBits + 3 - SrcMip.UBits;

				LightMip.UScale         = Surface.Texture->UScale / (Surface.LightMap->UScale );
				LightMip.VScale         = Surface.Texture->VScale / (Surface.LightMap->VScale );

				LightMip.UScale8		 = (1.f/8.f) * LightMip.UScale;
				LightMip.VScale8		 = (1.f/8.f) * LightMip.VScale;

				LightMip.Func           = LightPassPentium;


				LightOS[0] = LightOSTable[SrcMip.UBits][0];
				LightOS[1] = LightOSTable[SrcMip.UBits][1];
				LightOS[2] = LightOSTable[SrcMip.UBits][2];
				LightOS[3] = LightOSTable[SrcMip.UBits][3];








				LightUF -= (FLOAT)(KernelDU[0]-2) * (UScaleFixedMult/16.f) * Surface.LightMap->UScale;
				LightVF -= (FLOAT)(KernelDV[0]-2) * (VScaleFixedMult/16.f) * Surface.LightMap->VScale;





			}
		}
		else
		{

			if ( !LastWasUnlit || IsModulated || RefreshSetupFlag)
			{
				LastWasUnlit = 1;

				if (GIsMMX)
				{
					QWORD UnlitQ;

					if (IsModulated)
					{
						UnlitQ = 0x3F003f003f003f00;
						LastWasUnlit = 0;
					}
					else
					{
						UnlitQ = UnlitMMXValue.Q;
					}

					for( int X=0; X<Frame->X; X++ )
					{
						Photon[X].Q = UnlitQ;
					}
				}
				else
				{
					for( int X=0; X<Frame->X; X++ )
					{
						Photon[X].DL = UnlitPentiumValue;
					}
					LightMip.Func = NoLightPass;
				}
			}
		}




		FVector TexBase = FVector(0,0,0).TransformPointBy( Facet.MapCoords ) - Surface.Texture->Pan;
		FCoords Inc = FCoords
		(
			FVector( Frame->Proj.X, Frame->Proj.Y + Facet.Span->StartY, Frame->Proj.Z ),
			Facet.MapCoords.XAxis,
			Facet.MapCoords.YAxis,
			Facet.MapCoords.ZAxis / -TexBase.Z
		).Transpose();



		INT MainSub = Frame->X<800 ? 16 : 24;











		FLOAT MipMult = 0.75f * 80.f * (1.0f + DetailBias) * FastSqrt (
		  (1.f + Square( 120.f / (Facet.MapCoords.Origin | Facet.MapCoords.ZAxis)))
		 *(Facet.MapCoords.XAxis.SizeSquared() + Facet.MapCoords.YAxis.SizeSquared())
		) * Viewport->Actor->FovAngle * (FLOAT)(1.f/90.f) * InvTexUScale;


		if( Frame->X<=400 ) MipMult *= 0.67;















		static INT Bilinearset = -1;

		if ( TextureSmooth && (RenderMode == DRAWNORMAL) && (!(Surface.PolyFlags & PF_NoSmooth)))
		{
			InitBilinearKernel( Surface.Texture->Mips[0]->UBits );
			Bilinearset = 1;
		}
		else
		if (Bilinearset == 1)
		{
			EraseBilinearKernel();
			Bilinearset = 0;
		}




		TexBase.X *= UScaleFixedMult;
		TexBase.Y *= VScaleFixedMult;







		INT Y,TaskStartY,TaskEndY;
		INT Sub,CoherentSubdiv,SharedSubdivs;
		SharedSubdivs = 0;
		CoherentSubdiv = 0;

		Y = Facet.Span->StartY;

		while( Y < Facet.Span->EndY)
		{
			TaskStartY = Y;
			SetupWalker.PtrBYTE = &TexSetupHeap[0];



			if (GIsMMX)
			{
				do
				{
					FSpan* Span = Facet.Span->Index[Y-Facet.Span->StartY];


					if (IsStippled && Span)
					{
						UBOOL DoProcess = false;
						do
						{
							DoProcess = false;
							if ((Span->Start ^ Y) & 1)
							{
								if ( (Span->Start+1) < Span->End)
								{
									Span->Start++;
								}
								else
								{
									Span = Span->Next;
									if (Span) DoProcess = true;
								}
							}
						}while (DoProcess);
					}


					if (! Span)
					{

						*SetupWalker.PtrINT = -3;
						SetupWalker.PtrINT +=  2;
						SetupWalker.PtrINT +=  2;
					}
					else
					do
					{


						INT EndX     = Span->End;
						INT X		 = Span->Start;

						INT XSize    = EndX-X;
						NUMSIZE XF1  = X;

						#if DO_GUARD_SLOW
						if (XSize == 0) appErrorf(TEXT("0-size span detected."));
						#endif

						NUMSIZE TexZ  = Inc.XAxis.Z * XF1 - Inc.Origin.Z;
						NUMSIZE TexX  = Inc.XAxis.X * XF1 - Inc.Origin.X;
						NUMSIZE TexY  = Inc.XAxis.Y * XF1 - Inc.Origin.Y;

						NUMSIZE FZ   = 1.0/TexZ;
						NUMSIZE FX   = FZ *TexX;
						NUMSIZE FY   = FZ *TexY;


						FLOAT UF = FX * UScaleFixedMult + TexBase.X;
						FLOAT VF = FY * VScaleFixedMult + TexBase.Y;

						INT U = appRound(UF);
						INT V = appRound(VF);


						NUMSIZE XF2   = EndX;
						FLOAT   FNX   = XF2-1.0;
						NUMSIZE TexZ2 = Inc.XAxis.Z * FNX - Inc.Origin.Z;

						NUMSIZE HZ    = 1.0/TexZ2;
						NUMSIZE HX    = HZ *(Inc.XAxis.X * FNX - Inc.Origin.X);
						NUMSIZE HY    = HZ *(Inc.XAxis.Y * FNX - Inc.Origin.Y);

						FLOAT FXSize = (FLOAT)(XF2 - XF1);


						FMipSetup* Mip = CalcMip(MipMult*FZ);
						SetupWalker.PtrFTexSetup->CoSetup = Mip;
						SetupWalker.PtrFTexSetup->InitTexMMX( X, Mip, U, V );

						if ( Surface.LightMap )
							SetupWalker.PtrFTexSetup->InitLightMMX( (UF - LightUF), (VF - LightVF) );
						SetupWalker.PtrFTexSetup++;












						if (SharedSubdivs > 0)
						{
							Sub = CoherentSubdiv;
							SharedSubdivs--;
						}
						else
						{
							Sub = MainSub;
							if ( Sub < XSize )
							{
								FLOAT dXdZ;


								if ( DifferenceIsSmall(TexZ,TexZ2) )

								{
									Sub = MaxSub;
								}
								else
								{

									if (TexZ>TexZ2)
									{
										dXdZ =  (FXSize * TexZ2) / (TexZ - TexZ2);
									}
									else
									{
										dXdZ =  (FXSize * TexZ) / (TexZ2 - TexZ);
									}





									FLOAT FSub =  FastSqrt( PErrorSqr + PError*dXdZ) + PError05;
									Sub    =  appRound( FSub ) & ~(DWORD)7;

									if (Sub < 16) Sub = 16;
									else
									{








										if (Sub > MaxSub)
										{
											Sub = MaxSub;
										}
										else
										{
											SharedSubdivs = 16;

											CoherentSubdiv = Sub;
										}
									}
								}
							}
						}


						FLOAT DivEnd;


						if ( Sub < XSize )
						{
							DivSub  =  DivTable[Sub];

							FVector TexInc  =  Inc.XAxis * Sub;

							do
							{
								NUMSIZE GZ =  1.f /(TexZ+=TexInc.Z);
								NUMSIZE GX =  GZ * (TexX+=TexInc.X);
								NUMSIZE GY =  GZ * (TexY+=TexInc.Y);

								FLOAT DUF  = ( GX - FX ) * DivSub * InvTexUScale;
								FLOAT DVF  = ( GY - FY ) * DivSub * InvTexVScale;
								INT DU	   = appRound(DUF);
								INT DV	   = appRound(DVF);

								FMipSetup* NewMip = CalcMip(MipMult*GZ);










								SetupWalker.PtrFTexSetup->InitTexMMX( Sub, Mip, DU, DV );

								if( Surface.LightMap )
									SetupWalker.PtrFTexSetup->InitLightMMXDelta( DUF, DVF );

								SetupWalker.PtrFTexSetup++;

								FX  = GX;
								FY  = GY;
								X  += Sub;

								if ( NewMip != Mip )
								{
									*SetupWalker.PtrINT = -1;
									SetupWalker.PtrINT +=  2;

									Mip = NewMip;
									FLOAT UF = FX*UScaleFixedMult + TexBase.X;
									FLOAT VF = FY*VScaleFixedMult + TexBase.Y;
									INT U = appRound(UF);
									INT V = appRound(VF);

									SetupWalker.PtrFTexSetup->CoSetup = Mip;
									SetupWalker.PtrFTexSetup->InitTexMMX( X, Mip, U, V );
									if( Surface.LightMap )
										SetupWalker.PtrFTexSetup->InitLightMMX( (UF - LightUF), (VF - LightVF) );

									SetupWalker.PtrFTexSetup++;
								}
							}	while( (X+Sub) < EndX );

							INT XLastSize = EndX-X;
							DivEnd = DivTable[XLastSize];
						}
						else
						{
							DivEnd = DivTable[XSize];
						}




						FLOAT DUF		= (HX - FX) * DivEnd * InvTexUScale;
						FLOAT DVF		= (HY - FY) * DivEnd * InvTexVScale;
						INT DU			= appRound( DUF );
						INT DV			= appRound( DVF );

						SetupWalker.PtrFTexSetup->InitTexMMX( EndX-X, Mip, DU, DV );

						if( Surface.LightMap )
							SetupWalker.PtrFTexSetup->InitLightMMXDelta( DUF, DVF );

						SetupWalker.PtrFTexSetup++;

						*SetupWalker.PtrINT = -2;
						SetupWalker.PtrINT +=  2;


						*SetupWalker.PtrDWORD++ = appRound( (( HX * UScaleFixedMult + TexBase.X ) - LightUF ) * LightMip.UScale );
						*SetupWalker.PtrDWORD++ = appRound( (( HY * VScaleFixedMult + TexBase.Y ) - LightVF ) * LightMip.VScale );




       					Span = Span->Next;


						if ((Span) && (IsStippled))
						{
							UBOOL DoProcess = false;
							do
							{
								DoProcess = false;
								if ((Span->Start ^ Y) & 1)
								{
									if ( (Span->Start+1) < Span->End)
									{
										Span->Start++;
									}
									else
									{
										Span = Span->Next;
										if (Span) DoProcess = true;
									}
								}
							}while (DoProcess);
						}

					} while (Span);

					*(SetupWalker.PtrINT - 2 -2 ) = -3;

	  				Inc.Origin -= Inc.YAxis;
    				Y++;

    			} while ( ( Y < Facet.Span->EndY ) && (  SetupWalker.PtrVOID < &TexSetupHeap[SAFEHEAPLIMIT] ) );



				TaskEndY = Y;





				SetupWalker.PtrBYTE = &TexSetupHeap[0];
				ScreenDest.PtrBYTE = Frame->Screen(0,TaskStartY);





				if	(ColorMode == MMX32)
				{
					RenderSurfSpansMMX32( ScreenDest,Surface,TaskStartY,TaskEndY );
				}
				else if (ColorMode == MMX15)
				{
					RenderSurfSpansMMX15( ScreenDest,Surface,TaskStartY,TaskEndY );
				}
				else if (ColorMode == MMX16)
				{
					RenderSurfSpansMMX16( ScreenDest,Surface,TaskStartY,TaskEndY );
				}



				#if ASM
				__asm emms;
				#endif
			}

			else



			{
				do
				{
					FSpan* Span = Facet.Span->Index[Y-Facet.Span->StartY];
					while (Span)
					{

						INT EndX     = Span->End;
						INT X		 = Span->Start;

						INT XSize    = EndX-X;
						NUMSIZE XF1  = X;

						#if DO_GUARD_SLOW
						if (XSize == 0) appErrorf(TEXT("0-size span detected."));
						#endif

						NUMSIZE TexZ  = Inc.XAxis.Z * XF1 - Inc.Origin.Z;
						NUMSIZE TexX  = Inc.XAxis.X * XF1 - Inc.Origin.X;
						NUMSIZE TexY  = Inc.XAxis.Y * XF1 - Inc.Origin.Y;

						NUMSIZE FZ   = 1.0/TexZ;
						NUMSIZE FX   = FZ *TexX;
						NUMSIZE FY   = FZ *TexY;


						FLOAT UF = FX*UScaleFixedMult + TexBase.X;
						FLOAT VF = FY*VScaleFixedMult + TexBase.Y;

						INT U = appRound(UF);
						INT V = appRound(VF);


						NUMSIZE XF2   = EndX;
						FLOAT   FNX   = XF2-1.0;
						NUMSIZE TexZ2 = Inc.XAxis.Z * FNX - Inc.Origin.Z;

						NUMSIZE HZ    = 1.0/TexZ2;
						NUMSIZE HX    = HZ *(Inc.XAxis.X * FNX - Inc.Origin.X);
						NUMSIZE HY    = HZ *(Inc.XAxis.Y * FNX - Inc.Origin.Y);

						FLOAT FXSize = (FLOAT)(XF2 - XF1);


						FMipSetup* Mip = CalcMip(MipMult*FZ);
						*SetupWalker.PtrFTexturePassFunction++ = Mip->Func;
						SetupWalker.PtrFTexSetup->InitTexPentium( X, Mip, U, V );

						if( Surface.LightMap )
							SetupWalker.PtrFTexSetup->InitLightPentium( appRound((UF - LightUF)*LightMip.UScale8), appRound((VF - LightVF)*LightMip.VScale8) );
						SetupWalker.PtrFTexSetup++;












						if (SharedSubdivs > 0)
						{
							Sub = CoherentSubdiv;
							SharedSubdivs--;
						}
						else
						{
							Sub = MainSub;
							if ( Sub < XSize )
							{
								FLOAT dXdZ;


								if ( DifferenceIsSmall(TexZ,TexZ2) )

								{
									Sub = MaxSub;
								}
								else
								{

									if (TexZ>TexZ2)
									{
										dXdZ =  (FXSize * TexZ2) / (TexZ - TexZ2);
									}
									else
									{
										dXdZ =  (FXSize * TexZ) / (TexZ2 - TexZ);
									}



									FLOAT FSub =  FastSqrt( PErrorSqr + PError*dXdZ) + PError05;
									Sub    =  appRound( FSub ) & ~(DWORD)7;

									if (Sub < 16) Sub = 16;
									else
									{
								 		if (Sub > MaxSub)
										{
											Sub = MaxSub;
										}
										else
										{
											SharedSubdivs = 16;
											CoherentSubdiv = Sub;
										}
									}
								}
							}
						}



						FLOAT DivEnd;


						if ( Sub < XSize )
						{
							DivSub  =  DivTable[Sub];

							FVector TexInc  =  Inc.XAxis * Sub;

							do
							{
								NUMSIZE GZ =  1.f /(TexZ+=TexInc.Z);
								NUMSIZE GX =  GZ * (TexX+=TexInc.X);
								NUMSIZE GY =  GZ * (TexY+=TexInc.Y);

								FLOAT DUF  = ( GX - FX ) * DivSub * InvTexUScale;
								FLOAT DVF  = ( GY - FY ) * DivSub * InvTexVScale;
								INT DU	   = appRound(DUF);
								INT DV	   = appRound(DVF);

								FMipSetup* NewMip = CalcMip(MipMult*GZ);










								SetupWalker.PtrFTexSetup->InitTexPentium( Sub, Mip, DU, DV );

								if( Surface.LightMap )
									SetupWalker.PtrFTexSetup->InitLightPentiumDelta( appRound(DUF * LightMip.UScale) , appRound(DVF * LightMip.VScale) );

								SetupWalker.PtrFTexSetup++;

								FX  = GX;
								FY  = GY;
								X  += Sub;

								if ( NewMip != Mip )
								{
									*SetupWalker.PtrINT++ = 0;

									Mip = NewMip;
									FLOAT UF = FX * UScaleFixedMult + TexBase.X;
									FLOAT VF = FY * VScaleFixedMult + TexBase.Y;
									INT U = appRound(UF);
									INT V = appRound(VF);

									*SetupWalker.PtrFTexturePassFunction++ = Mip->Func;
									SetupWalker.PtrFTexSetup->InitTexPentium( X, Mip, U, V );
									if( Surface.LightMap )
										SetupWalker.PtrFTexSetup->InitLightPentium( appRound((UF - LightUF)*LightMip.UScale8), appRound((VF - LightVF)*LightMip.VScale8) );

									SetupWalker.PtrFTexSetup++;
								}
							}	while( (X+Sub) < EndX );

							INT XLastSize = EndX-X;

							DivEnd = DivTable[XLastSize];
						}
						else
						{
							DivEnd = DivTable[XSize];
						}




						FLOAT DUF		= (HX - FX) * DivEnd * InvTexUScale;
						FLOAT DVF		= (HY - FY) * DivEnd * InvTexVScale;
						INT DU			= appRound( DUF );
						INT DV			= appRound( DVF );

						SetupWalker.PtrFTexSetup->InitTexPentium( EndX-X, Mip, DU, DV );

						if( Surface.LightMap )
							SetupWalker.PtrFTexSetup->InitLightPentiumDelta( (DUF*LightMip.UScale), (DVF*LightMip.VScale) );

						SetupWalker.PtrFTexSetup++;
						*SetupWalker.PtrINT++ = 0;
						*SetupWalker.PtrFTexturePassFunction++ = NULL;


       					Span = Span->Next;
       				}


    				Inc.Origin -= Inc.YAxis;

    				Y++;

				} while ( (Y<Facet.Span->EndY) && ( SetupWalker.PtrVOID < &TexSetupHeap[SAFEHEAPLIMIT] ) );

				TaskEndY = Y;





				SetupWalker.PtrBYTE = &TexSetupHeap[0];
				ScreenDest.PtrBYTE = Frame->Screen(0,TaskStartY);

				for( INT YR = TaskStartY;  YR < TaskEndY; YR++ )
				{
					for( FSpan* Span=Facet.Span->Index[YR-Facet.Span->StartY]; Span; Span=Span->Next )
					{
						FTexturePassFunction Func;
						while( (Func=*SetupWalker.PtrFTexturePassFunction++) != NULL )
						{
							LightMip.Func( SetupWalker.PtrFTexSetup );
							SetupWalker.PtrFTexSetup = Func( SetupWalker.PtrFTexSetup );
							SetupWalker.PtrINT++;
						}
						MergePass( YR, Span->Start, Span->End );
					}
					ScreenDest.PtrBYTE += GByteStride;
				}
			}


		}


		Item->Unlock();
	}







	if( GIsEditor && (Surface.PolyFlags & PF_Selected) )
	{
		FColor SelectColor(0,127,255);
		INT     Y     = (Facet.Span->StartY+1)&~1;
		FSpan** Index = Facet.Span->Index;
		if( Viewport->ColorBytes==2 )
		{
			_WORD HiColor = (Viewport->Caps & CC_RGB565) ? SelectColor.HiColor565() : SelectColor.HiColor555();
			_WORD* Line    = (_WORD*)Viewport->_Screen(0,Y);
			while( Y < Facet.Span->EndY )
			{
				FSpan* Span = *Index;
				while( Span )
				{
					INT XOfs      = (Y & 2) * 2;
					INT X         = (((int)Span->Start + XOfs + 7) & ~7) - XOfs;
					_WORD* Screen = Line+X;
					while( X < Span->End )
					{
						*Screen = HiColor;
						Screen += 8;
						X      += 8;
					}
					Span = Span->Next;
				}
				Line  += Viewport->Stride*2;
				Y     += 2;
				Index += 2;
			}
		}
		else
		{
			DWORD TrueColor = SelectColor.TrueColor();
			DWORD* Line = (DWORD*)Viewport->_Screen(0,Y);
			while( Y < Facet.Span->EndY )
			{
				FSpan* Span = *Index;
				while( Span )
				{
					INT    XOfs   = (Y & 2) * 2;
					INT    X      = (((int)Span->Start + XOfs + 7) & ~7) - XOfs;
					DWORD* Screen = Line+X;
					while( X < Span->End )
					{
						*Screen = TrueColor;
						Screen += 8;
						X      += 8;
					}
					Span = Span->Next;
				}
				Line  += Viewport->Stride * 2;
				Y     += 2;
				Index += 2;
			}
		}
	}

	Mark.Pop();
	unguard;
}




