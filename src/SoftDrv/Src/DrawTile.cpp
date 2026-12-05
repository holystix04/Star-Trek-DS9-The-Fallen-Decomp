/*=============================================================================
	DrawTile.cpp: sprites and tiles, screen clears and hit-pixel reads.
=============================================================================*/





























#include "SoftDrvPrivate.h"

#pragma warning( disable : 4799 )

#define TESTMASKALL  0
#define MODINDICATOR 0

static DWORD SavedESP, SavedEBP, SavedEAX;
static DWORD ModLut[1024];
static DWORD ModLutInit = 0;


struct LitPalette
{
	FVector PalFog;
	FVector PalLight;
	DWORD Flags;
	FRainbowPtr OutPalette;
};

struct SpriteTexSetup
{
	INT VCo;
	INT UCo;
	INT UCoDelta;
	INT VCoDelta;
	INT UMask;
	INT VMask;
	INT USize;
	INT VSize;
	INT UBits;
	BYTE* TexBase;
	FRainbowPtr Palette;
	FRainbowPtr Screen;
	INT MinX,SizeX,MinY,SizeY,MaxX,MaxY;
};

static SpriteTexSetup Spr;

static DWORD UCoordTable[MaximumXScreenSize + 16];




// Copies the screen into Pixels as 32-bit colours (for screenshots).
// FUNCTION: SOFTDRV 0x10D40F30
void USoftwareRenderDevice::ReadPixels( FColor* Pixels, INT BitCount )
{
	guard(USoftwareRenderDevice::ReadPixels);
	Lock( FPlane(0,0,0,0), FPlane(0,0,0,0), FPlane(0,0,0,0), 0, NULL, NULL );
	for( INT i=0; i<Viewport->SizeY; i++ )
	{
		if (Viewport->ColorBytes==2)
		{
			if (Viewport->Caps & CC_RGB565)
			{

				_WORD* W = (_WORD*)Viewport->_Screen(0,i);
				for( INT j=0; j<Viewport->SizeX; j++ )
				{
					_WORD WCol = *W++;
					*Pixels++ = FColor( (WCol << 3) & 0xF8, (WCol >> 3) & 0xFC, (WCol >> 8) & 0xF8 );
				}
			}
			else
			{

				_WORD* W = (_WORD*)Viewport->_Screen(0,i);
				for( INT j=0; j<Viewport->SizeX; j++ )
				{
					_WORD WCol = *W++;
					*Pixels++ = FColor( (WCol << 3) & 0xF8, (WCol >> 2) & 0xF8, (WCol >> 7) & 0xF8 );
				}
			}
		}
		else if( Viewport->ColorBytes==4 )
		{
			DWORD* D = (DWORD*)Viewport->_Screen(0,i);
			for( INT j=0; j<Viewport->SizeX; j++ )
			{
				FColor C = *(FColor*)D++;
				*Pixels++ = C;
			}
		}
	}
	Unlock( 0 );
	unguard;
}





// Fills the whole 32-bit screen with Color.
// FUNCTION: SOFTDRV 0x10D41190
void USoftwareRenderDevice::ClearScreenFast32(DWORD* Dest, DWORD Color)
{

	guardSlow(USoftwareRenderDevice::ClearScreenFast32);

#if !ASM
	for( int i=0; i< Viewport->SizeY; i++,Dest+= Viewport->Stride )
		for( int j=0; j< Viewport->SizeX; j++ )
	 		Dest[j]=Color;
#endif

#if ASM
			DWORD SizeX = Viewport->SizeX;
			DWORD SizeY = Viewport->SizeY;
			DWORD Stride = Viewport->Stride;


			__asm
			{
				mov     ecx,[SizeX]
				mov		esi,[Dest]
				test    ecx,ecx
				jz		Clear32End
				xor     eax,eax
				mov     edi,GIsMMX
				mov     eax,[Color]
				mov     edx,[SizeY]
				mov     ebx,[Stride]
				add     ebx,ebx
				add     ebx,ebx
				test    edx,edx
				mov     edi,[edi]
				jz      Clear32End
				test    edi,edi
				jnz      MMXCLEAR32



				align 16
				YLoop32Pentium:
				    mov     edi,esi
					mov     ecx,[SizeX]
				    add     esi,ebx

					test    ecx,ecx
					jz      SkipLoop32
					rep     stosd
				SkipLoop32:

					dec     edx
					jnz     YLoop32Pentium
				jmp Clear32End



				MMXCLEAR32:

				    movd    mm0,eax
					movd    mm1,eax
				    psllq   mm0,32
					por     mm0,mm1

				align 16
				YLoop32MMXPentium:
				    mov     edi,esi
					mov     ecx,[SizeX]
				    add     esi,ebx


					test    edi,4
					jz      SkipPad32MMX
					mov     [edi],eax
					add     edi,4
					dec     ecx
					jz      Line32MMXEnd
				SkipPad32MMX:

					push    ecx
					and     ecx,~1
					jz      SkipLoop32MMX
					shr     ecx,1


					align 16
				InnerLoop32MMX:
					movq    [edi],mm0
					add     edi,8
					dec     ecx
					jnz     InnerLoop32MMX



				SkipLoop32MMX:
					pop		ecx
					and     ecx,1
					jz      Line32MMXEnd
					mov     [edi],eax

					Line32MMXEnd:
					dec     edx
					jnz     YLoop32MMXPentium

					emms

				jmp Clear32End


				Clear32End:
			}
#endif
	unguardSlow;
}


// Fills the whole 16-bit screen with Color.
// FUNCTION: SOFTDRV 0x10D41280
void USoftwareRenderDevice::ClearScreenFast16(_WORD* Dest, DWORD Color)
{
	guardSlow(USoftwareRenderDevice::ClearScreenFast16);

#if !ASM

	for( int i=0; i<Viewport->SizeY; i++,Dest+=Viewport->Stride )
		for( int j=0; j<Viewport->SizeX; j++ )
			Dest[j]=(_WORD)Color;

#endif

#if ASM
		DWORD SizeX  = Viewport->SizeX;
		DWORD SizeY  = Viewport->SizeY;
		DWORD Stride = Viewport->Stride;

			__asm
			{
				mov     ecx,[SizeX]
				mov		esi,[Dest]
				test    ecx,ecx
				jz		Clear16End
				xor     eax,eax
				mov     eax,[Color]
				mov     ebx,eax
				mov     edi,GIsMMX
				mov     edx,[SizeY]
				and     ebx,0x0000ffff
				shl     eax,16
				add     eax,ebx
				mov     ebx,[Stride]
				add     ebx,ebx
				test    edx,edx
				mov     edi,[edi]
				jz      Clear16End
				test    edi,edi
				jnz     MMXCLEAR16



				align 16
				YLoop16Pentium:
				    mov     edi,esi
					mov     ecx,[SizeX]
				    add     esi,ebx

					test    edi,2
					jz      SkipPad16
					mov     [edi],ax
					dec     ecx
					add     edi,2
				SkipPad16:
					push    ecx
					and     ecx,0xfffffffe
					jz      SkipLoop16
					shr     ecx,1
					rep     stosd
				SkipLoop16:
					pop		ecx
					and     ecx,1
					jz      Line16End
					mov     [edi],ax

					Line16End:
					dec     edx
					jnz     YLoop16Pentium
				jmp Clear16End



				MMXCLEAR16:

				    movd    mm0,eax
					movd    mm1,eax
				    psllq   mm0,32
					por     mm0,mm1

				align 16
				YLoop16MMXPentium:
				    mov     edi,esi
					mov     ecx,[SizeX]
				    add     esi,ebx


					test    edi,6
					jz      SkipPad16MMX
					mov     [edi],ax
					add     edi,2
					dec     ecx
					jz      Line16MMXEnd

					test    edi,6
					jz      SkipPad16MMX
					mov     [edi],ax
					add     edi,2
					dec     ecx
					jz      Line16MMXEnd

					test	edi,6
					jz      SkipPad16MMX
					mov     [edi],ax
					add     edi,2
					dec     ecx
					jnz     Line16MMXEnd

				SkipPad16MMX:
					push    ecx
					and     ecx,~3
					jz      SkipLoop16MMX
					shr     ecx,2


					align 16
				InnerLoop16MMX:
					movq    [edi],mm0
					add     edi,8
					dec     ecx
					jnz     InnerLoop16MMX



				SkipLoop16MMX:
					pop		ecx
					and     ecx,3
					jz      Line16MMXEnd

					mov     [edi],ax
					dec     ecx
					jz      Line16MMXEnd

					mov     [edi+2],ax
					dec     ecx
					jz      Line16MMXEnd

					mov     [edi+4],ax

					Line16MMXEnd:
					dec     edx
					jnz     YLoop16MMXPentium

					emms


				Clear16End:
			}
#endif
	unguardSlow;
}












// Draws a solid tile into a 32-bit screen through the span buffer.
// FUNCTION: SOFTDRV 0x10D413F0
void USoftwareRenderDevice::BlitTile32(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitTile32);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{

		if (  ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo + Spr.SizeY) > (Spr.VSize) ) )
		{


#if !ASM
			for ( INT L = Spr.MinY; L < Spr.MaxY; L++, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );
					Spr.Screen.PtrDWORD[J] =  Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif

#if ASM
			static DWORD Stride, TexMapMask;
			static INT NegativeXPixels;
			static BYTE* TexelLimit;

			Spr.Screen.PtrDWORD += Spr.MinX;
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			TexelLimit = &Spr.TexBase[0] + ( Spr.VSize << Spr.UBits );

			Stride = GByteStride;
			NegativeXPixels = - Spr.SizeX + 1;

			__asm
			{




				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette

				lea     edx, [edx+ecx*4-4]

				mov		[SavedESP],esp
				mov		[SavedEBP],ebp

				mov     esp,[Spr]SpriteTexSetup.UMask

			align 16
			Blit32ReloopY:
				mov     eax,[Spr]SpriteTexSetup.UCo
				mov     ebp,[NegativeXPixels]


				xor     ebx,ebx
				mov     bl,[esi+eax]
				test    ebp,ebp
				jz      EndLineBlitWrap
				add     eax,1
				and     eax,esp


				align 16
				Blit32ReloopX:

				mov ecx,[edi+ebx*4]
				xor ebx,ebx

				mov bl,[esi+eax]
				add eax,1

				mov [edx+ebp*4],ecx
				and  eax,esp

				add  ebp,1
 				jnz  Blit32ReloopX

				EndLineBlitWrap:


					mov     ecx,[edi+ebx*4]
					mov     [edx+ebp*4],ecx


					mov     ebx,[Spr]SpriteTexSetup.USize
					mov     ecx,[Stride]
					mov     eax,[Spr]SpriteTexSetup.SizeY
					add     esi,ebx
					mov     ebx,[TexelLimit]
					cmp     esi,ebx
					jb      NoYWrap
					mov     esi,[Spr]SpriteTexSetup.TexBase
					NoYWrap:

					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
				jnz     Blit32ReloopY

				mov		ebp,[SavedEBP]
				mov		esp,[SavedESP]

			}
#endif

		}
		else
		{


#if  !ASM

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];
					Spr.Screen.PtrDWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif


#if ASM
			BYTE* TexelPtr = &Spr.TexBase[0] + (Spr.VCo << Spr.UBits ) + Spr.UCo +  Spr.SizeX;
			DWORD Stride = GByteStride;
			Spr.Screen.PtrDWORD += Spr.MinX;
			INT NegativeXPixels = -Spr.SizeX + 1;

			__asm
			{



				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette
				lea     edx, [edx+ecx*4-4]

			align 16
			BlitWrap32ReloopY:
				mov     eax,[NegativeXPixels]


				xor     ebx,ebx
				test    eax,eax
				mov     bl,[esi+eax-1]
				je      EndLineWrap


				align 16
				BlitWrap32ReloopX:
					mov		ecx,[edi+ebx*4]
					xor     ebx,ebx

					mov		[edx+eax*4],ecx
					mov		bl,[esi+eax]

					add     eax,1
					jnz     BlitWrap32ReloopX

				EndLineWrap:


					mov     ebx,[edi+ebx*4]


					mov     ecx,[Stride]
					mov     [edx+eax*4],ebx
					mov     eax,[Spr]SpriteTexSetup.SizeY
					add     esi,[Spr]SpriteTexSetup.USize
					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
					jnz     BlitWrap32ReloopY

			}
#endif

		}
	}
	else
	{


		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}

				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );
						Spr.Screen.PtrDWORD[J] =  Spr.Palette.PtrDWORD[Texel];
					}
				}
			}
		}
	}
	unguardSlow;
}




// Draws a masked tile (colour 0 is see-through) into a 32-bit screen.
// FUNCTION: SOFTDRV 0x10D417F0
void USoftwareRenderDevice::BlitMask32(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitMask32);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{

		if (  ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo+Spr.SizeY) > (Spr.VSize) ) )
		{

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );

				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );
					if (Texel) Spr.Screen.PtrDWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
		}
		else
		{



#if  !ASM

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];
					if (Texel) Spr.Screen.PtrDWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif


#if ASM
			BYTE* TexelPtr = &Spr.TexBase[0] + (Spr.VCo << Spr.UBits ) + Spr.UCo +  Spr.SizeX;
			DWORD Stride = GByteStride;
			Spr.Screen.PtrDWORD += Spr.MinX;
			INT NegativeXPixels = -Spr.SizeX + 1;

			__asm
			{



				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette
				lea     edx,[edx+ecx*4-4]

			align 16
			Blit32ReloopY:
				mov     eax,[NegativeXPixels]


				xor     ebx,ebx
				test    eax,eax
				mov     bl,[esi+eax-1]
				je      EndLineMask


				align 16
				Blit32ReloopX:
					test    ebx,ebx
					jz      DontTexel
				DoTexel:
					mov		ecx,[edi+ebx*4]
					xor     ebx,ebx

					mov		[edx+eax*4],ecx
					mov		bl,[esi+eax]

					add     eax,1
					jnz     Blit32ReloopX
				EndLineMask:


					test    ebx,ebx
					jz      DontDoLastTexel
					mov     ecx,[edi+ebx*4]

					mov     [edx+eax*4],ecx
					DontDoLastTexel:


					mov     eax,[Spr]SpriteTexSetup.SizeY
					mov     ecx,[Stride]
					add     esi,[Spr]SpriteTexSetup.USize
					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
					jnz     Blit32ReloopY
					jmp     EndOfBlit



				align 16
				InMask32Reloop:
					test	ebx,ebx
					jnz		DoTexel

				DontTexel:
					xor		ebx,ebx
					mov		bl,[esi+eax]

					add		eax,1
					jnz		InMask32Reloop

				jmp EndLineMask


				EndOfBlit:

			}

#endif
		}

	}
	else
	{


		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}

				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );
						if (Texel) Spr.Screen.PtrDWORD[J] = Spr.Palette.PtrDWORD[Texel];
					}
				}
			}
		}
	}
	unguardSlow;
}


inline void AlphaBlendPixel32(INT J, INT Texel)
{
	if (Texel == NUM_PAL_COLORS)
	{
		Spr.Screen.PtrDWORD[J] = Spr.Palette.PtrDWORD[Texel];
	}
	else
	{
		DWORD Alpha = NUM_PAL_COLORS - Texel;
		FColor AlphaPixel,TexPix;

		GET_COLOR_DWORD(AlphaPixel) = Spr.Screen.PtrDWORD[J];
		GET_COLOR_DWORD(TexPix)     = Spr.Palette.PtrDWORD[Texel];


		AlphaPixel.R = Min(((INT)(AlphaPixel.R * Alpha) >> 8) + TexPix.R, 255);
		AlphaPixel.G = Min(((INT)(AlphaPixel.G * Alpha) >> 8) + TexPix.G, 255);
		AlphaPixel.B = Min(((INT)(AlphaPixel.B * Alpha) >> 8) + TexPix.B, 255);
		Spr.Screen.PtrDWORD[J] = GET_COLOR_DWORD(AlphaPixel);
	}
}


// Draws an alpha-blended tile into a 32-bit screen.
// FUNCTION: SOFTDRV 0x10D41BE0
void USoftwareRenderDevice::BlitAlpha32(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitAlpha32);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{

		if (  ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo+Spr.SizeY) > (Spr.VSize) ) )
		{

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );

				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );
					if (Texel) AlphaBlendPixel32(J,Texel);
				}
			}
		}
		else
		{

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];
					if (Texel) AlphaBlendPixel32(J,Texel);
				}
			}
		}
	}
	else
	{


		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}

				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );

						if (Texel) AlphaBlendPixel32(J,Texel);
					}
				}
			}
		}
	}
	unguardSlow;
}





// Draws a solid tile into a 15- or 16-bit screen.
// FUNCTION: SOFTDRV 0x10D42250
void USoftwareRenderDevice::BlitTile1516(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitTile1516);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{

		if (  ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo + Spr.SizeY) > (Spr.VSize) ) )
		{


#if !ASM
			for ( INT L = Spr.MinY; L < Spr.MaxY; L++, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );
					Spr.Screen.PtrWORD[J] =  Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif


#if ASM
			static DWORD Stride, TexMapMask;
			static INT NegativeXPixels;
			static BYTE* TexelLimit;

			Spr.Screen.PtrWORD += Spr.MinX;
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			TexelLimit = &Spr.TexBase[0] + ( Spr.VSize << Spr.UBits );

			Stride = GByteStride;
			NegativeXPixels = - Spr.SizeX + 1;

			__asm
			{




				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette

				lea     edx, [edx+ecx*2-2]

				mov		[SavedESP],esp
				mov		[SavedEBP],ebp

				mov     esp,[Spr]SpriteTexSetup.UMask

			align 16
			Blit1516ReloopY:
				mov     eax,[Spr]SpriteTexSetup.UCo
				mov     ebp,[NegativeXPixels]


				xor     ebx,ebx
				mov     bl,[esi+eax]
				test    ebp,ebp
				jz      EndLineBlitWrap
				add     eax,1
				and     eax,esp


				align 16
				Blit1516ReloopX:

				mov ecx,[edi+ebx*4]
				xor ebx,ebx

				mov bl,[esi+eax]
				add eax,1

				mov [edx+ebp*2],cx
				and  eax,esp

				add  ebp,1
 				jnz  Blit1516ReloopX

				EndLineBlitWrap:


					mov     ecx,[edi+ebx*4]
					mov     [edx+ebp*2],cx


					mov     ebx,[Spr]SpriteTexSetup.USize
					mov     ecx,[Stride]
					mov     eax,[Spr]SpriteTexSetup.SizeY
					add     esi,ebx
					mov     ebx,[TexelLimit]
					cmp     esi,ebx
					jb      NoYWrap
					mov     esi,[Spr]SpriteTexSetup.TexBase
					NoYWrap:

					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
				jnz     Blit1516ReloopY

				mov		ebp,[SavedEBP]
				mov		esp,[SavedESP]

			}
#endif

		}
		else
		{


#if  !ASM

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];
					Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif


#if ASM
			BYTE* TexelPtr = &Spr.TexBase[0] + (Spr.VCo << Spr.UBits ) + Spr.UCo +  Spr.SizeX;
			DWORD Stride = GByteStride;
			Spr.Screen.PtrWORD += Spr.MinX;
			INT NegativeXPixels = -Spr.SizeX + 1;

			__asm
			{



				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette
				lea     edx, [edx+ecx*2-2]

			align 16
			BlitWrap1516ReloopY:
				mov     eax,[NegativeXPixels]


				xor     ebx,ebx
				test    eax,eax
				mov     bl,[esi+eax-1]
				je      EndLineWrap


				align 16
				BlitWrap1516ReloopX:
					mov		ecx,[edi+ebx*4]
					xor     ebx,ebx

					mov		[edx+eax*2],cx
					mov		bl,[esi+eax]

					add     eax,1
					jnz     BlitWrap1516ReloopX

				EndLineWrap:


					mov     ebx,[edi+ebx*4]


					mov     ecx,[Stride]
					mov     [edx+eax*2],bx
					mov     eax,[Spr]SpriteTexSetup.SizeY
					add     esi,[Spr]SpriteTexSetup.USize
					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
					jnz     BlitWrap1516ReloopY

			}
#endif

		}
	}
	else
	{


		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}

				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );
						Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
					}
				}
			}
		}
	}
	unguardSlow;
}




// Draws a masked tile into a 15- or 16-bit screen.
// FUNCTION: SOFTDRV 0x10D42650
void USoftwareRenderDevice::BlitMask1516(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitMask1516);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{



		if ( ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo+Spr.SizeY) > (Spr.VSize) ) )
		{
			for ( INT L = Spr.MinY; L < Spr.MaxY; L++, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );

				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );
					if (Texel) Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
		}
		else
		{


#if !ASM
			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];
					if (Texel) Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
				}
			}
#endif


#if ASM
			BYTE* TexelPtr = &Spr.TexBase[0] + (Spr.VCo << Spr.UBits ) + Spr.UCo +  Spr.SizeX;
			DWORD Stride = GByteStride;
			Spr.Screen.PtrWORD += Spr.MinX;
			INT NegativeXPixels = -Spr.SizeX + 1;

			__asm
			{



				mov     ecx, [Spr]SpriteTexSetup.SizeX
				mov		edx, [Spr]SpriteTexSetup.Screen
				mov		esi, [TexelPtr]
				mov		edi, [Spr]SpriteTexSetup.Palette
				lea     edx,[edx+ecx*2-2]

			align 16
			Blit1516ReloopY:
				mov     eax,[NegativeXPixels]


				xor     ebx,ebx
				test    eax,eax
				mov     bl,[esi+eax-1]
				je      EndLineMask


				align 16
				Blit1516ReloopX:
					test    ebx,ebx
					jz      DontTexel
				DoTexel:
					mov		ecx,[edi+ebx*4]
					xor     ebx,ebx

					mov		[edx+eax*2],cx
					mov		bl,[esi+eax]

					add     eax,1
					jnz     Blit1516ReloopX
				EndLineMask:


					test    ebx,ebx
					jz      DontDoLastTexel
					mov     ecx,[edi+ebx*4]

					mov     [edx+eax*2],cx
					DontDoLastTexel:


					mov     eax,[Spr]SpriteTexSetup.SizeY
					mov     ecx,[Stride]
					add     esi,[Spr]SpriteTexSetup.USize
					add		edx,ecx
					dec     eax
					mov     [Spr]SpriteTexSetup.SizeY,eax
					jnz     Blit1516ReloopY
					jmp     EndOfBlit



				align 16
				InMask1516Reloop:
					test	ebx,ebx
					jnz		DoTexel

				DontTexel:
					xor		ebx,ebx
					mov		bl,[esi+eax]

					add		eax,1
					jnz		InMask1516Reloop

				jmp EndLineMask


				EndOfBlit:

			}
#endif

		}


	}
	else
	{


		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}

				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );
						if (Texel) Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
					}
				}
			}
		}
	}
	unguardSlow;
}



inline void AlphaBlendPixel16(INT J, INT Texel)
{

	if (Texel == NUM_PAL_COLORS)
	{
		Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
	}
	else
	{
		DWORD Alpha = NUM_PAL_COLORS - Texel;


		DWORD Screen16 = Spr.Screen.PtrWORD[J];


		DWORD ScreenR = Screen16 & EHiColor565_R;
		DWORD ScreenG = Screen16 & EHiColor565_G;
		DWORD ScreenB = Screen16 & EHiColor565_B;


		ScreenR = ((ScreenR * Alpha) >> 8) & 0xf000;
		ScreenG = ((ScreenG * Alpha) >> 8) & 0x07C0;
		ScreenB = ((ScreenB * Alpha) >> 8) & 0x001F;

		DWORD TestSat =  ScreenR + ScreenG + ScreenB + Spr.Palette.PtrDWORD[Texel];
		DWORD TestMask = TestSat & 0x10820;
		if (TestMask)
		{
			TestSat |= (TestMask - (TestMask >> 5));
		}
		Spr.Screen.PtrWORD[J] = TestSat;
	}
}




inline void AlphaBlendPixel15(INT J, INT Texel)
{

	if (Texel == NUM_PAL_COLORS)
	{
		Spr.Screen.PtrWORD[J] = Spr.Palette.PtrDWORD[Texel];
	}
	else
	{
		DWORD Alpha = NUM_PAL_COLORS - Texel;


		DWORD Screen15 = Spr.Screen.PtrWORD[J];


		DWORD ScreenR = Screen15 & EHiColor555_R;
		DWORD ScreenG = Screen15 & EHiColor555_G;
		DWORD ScreenB = Screen15 & EHiColor555_B;


		ScreenR = ((ScreenR * Alpha) >> 8) & 0x7800;
		ScreenG = ((ScreenG * Alpha) >> 8) & 0x03C0;
		ScreenB = ((ScreenB * Alpha) >> 8) & 0x001E;

		DWORD TestSat = ScreenR + ScreenG + ScreenB + Spr.Palette.PtrDWORD[Texel];
		DWORD TestMask = TestSat & 0x08420;
		if (TestMask)
		{
			TestSat |= (TestMask - (TestMask >> 5));
		}
		Spr.Screen.PtrWORD[J] = TestSat;
	}
}


inline void USoftwareRenderDevice::BlitAlpha16(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitAlpha16);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{


		if ( ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo+Spr.SizeY) > (Spr.VSize) ) )
		{
			for ( INT L = Spr.MinY; L < Spr.MaxY; L++, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );

				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );

					if (Texel) AlphaBlendPixel16(J,Texel);
				}
			}
		}
		else
		{

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];

					if (Texel) AlphaBlendPixel16(J,Texel);
				}
			}
		}
	}
	else
	{

		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}
				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );

						if (Texel) AlphaBlendPixel16(J,Texel);
					}
				}
			}
		}
	}
	unguardSlow;
}


// Draws an alpha-blended tile into a 5-5-5 screen.
// FUNCTION: SOFTDRV 0x10D43020
void USoftwareRenderDevice::BlitAlpha15(FSpanBuffer* Span)
{
	guardSlow(USoftwareRenderDevice::BlitAlpha15);

	Spr.VCo &= Spr.VMask;
	Spr.UCo &= Spr.UMask;

	if (!Span)
	{


		if ( ( (Spr.UCo + Spr.SizeX) > (Spr.USize) ) || ( (Spr.VCo+Spr.SizeY) > (Spr.VSize) ) )
		{
			for ( INT L = Spr.MinY; L < Spr.MaxY; L++, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
				Spr.VCo = ( ++Spr.VCo & Spr.VMask );

				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk];
					UWalk = ( (++UWalk) & Spr.UMask );

					if (Texel) AlphaBlendPixel15(J,Texel);
				}
			}
		}
		else
		{

			for ( INT L = Spr.SizeY; L > 0; L--, Spr.Screen.PtrBYTE += GByteStride )
			{
				INT UWalk = Spr.UCo;
				BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo++ << Spr.UBits );
				for ( INT J = Spr.MinX; J < Spr.MaxX; J++ )
				{
					BYTE Texel = TexelPtr[UWalk++];

					if (Texel) AlphaBlendPixel15(J,Texel);
				}
			}
		}
	}
	else
	{

		FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

		for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
		{
			BYTE* TexelPtr = &Spr.TexBase[0] + ( Spr.VCo << Spr.UBits );
			Spr.VCo = ( (++Spr.VCo) & Spr.VMask );

			INT UWalk = Spr.UCo;

			for( FSpan* Span=*Index++; Span; Span=Span->Next )
			{
				INT SpanX0 = Spr.MinX;
				INT SpanX1 = Spr.MaxX;

				if ( SpanX1 > Span->End ) SpanX1 = Span->End;

				if ( SpanX0 < Span->Start )
				{
					UWalk = (Spr.UCo + (Span->Start - SpanX0)) & Spr.UMask;
					SpanX0 = Span->Start;
				}
				if (SpanX1 > SpanX0)
				{
					for ( INT J = SpanX0; J < SpanX1; J++)
					{
						BYTE Texel = TexelPtr[UWalk];
						UWalk = ( (++UWalk) & Spr.UMask );

						if (Texel) AlphaBlendPixel15(J,Texel);
					}
				}
			}
		}
	}
	unguardSlow;
}





inline void FlashSprite32Normal
(
	 FSpanBuffer* Span,
	 INT GByteStride
)
{
	guardSlow(FlashSprite32Normal);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					Spr.Screen.PtrDWORD[ J+SpanX0 ] = Spr.Palette.PtrDWORD[Texel];
				}
#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrDWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrDWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx

					shr		ebp,1
					shr     ecx,1

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					align 16

					Reloop32Normal:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					mov		esp,[edi+ebx*4]
					xor     ebx,ebx

					mov		[ebp*2-4],esp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Normal


					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}





inline void FlashSprite32Masked
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite32Masked);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (Texel) Spr.Screen.PtrDWORD[ J+SpanX0 ] = Spr.Palette.PtrDWORD[Texel];
				}
#endif


#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrDWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrDWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx

					shr		ebp,1
					shr     ecx,1

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop32Masked

					align 16

					Reloop32Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Skipped

					jmp		EndSpan


					align 16

					Reloop32Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:
					mov		esp,[edi+ebx*4]
					xor     ebx,ebx

					mov		[ebp*2-4],esp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Masked


					EndSpan:
					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}






inline void FlashSprite32Modulated(FSpanBuffer* Span, INT GByteStride)
{
	guardSlow(FlashSprite32Modulated);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{
		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if (1)

				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (1)
					{

						DWORD ScreenRGB = Spr.Screen.PtrDWORD[J+SpanX0];
						DWORD ColourRGB = Spr.Palette.PtrDWORD[Texel];
						DWORD ModulatedRGB = (ModLut[ ((ColourRGB&0xF0)<<2)      + ((ScreenRGB&0xFC)>>2)	 ] & 0xff)
										   + (ModLut[ ((ColourRGB&0xF000)>>6)    + ((ScreenRGB&0xFC00)>>10)  ] & 0xff00)
										   + (ModLut[ ((ColourRGB&0xF00000)>>14) + ((ScreenRGB&0xFC0000)>>18)] & 0xff0000);
						Spr.Screen.PtrDWORD[ J+SpanX0 ] = ModulatedRGB;
					}
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}





inline void FlashSprite32TranslucentMMX
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite32TranslucentMMX);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;


#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{

					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (Texel)
					{
						DWORD TestSat = Spr.Palette.PtrDWORD[Texel] + ( 0xfefeff & Spr.Screen.PtrDWORD[J+SpanX0]);

						if ( DWORD TestMask = TestSat & 0x1010100 )
						{
							TestSat |= ( TestMask - (TestMask >> 8));
						}
						Spr.Screen.PtrDWORD[ J+SpanX0 ] = TestSat;
					}
				}

#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrDWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrDWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp

					mov		ebp,ebx
					sub     edx,ebx

					shr		ebp,1
					shr     ecx,1

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop32Masked

					align 16

					Reloop32Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Skipped

					jmp		EndSpan


					align 16

					Reloop32Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:
					movd	mm1,[edi+ebx*4]
					movd    mm2,[ebp*2-4]

					xor     ebx,ebx
					paddusb mm1,mm2

					mov		bl,[esi+eax]
					cmp     ebp,ecx

					movd	[ebp*2-4],mm1
					jb      Reloop32Masked


					EndSpan:
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}

#if ASM
	{
		__asm emms;
	}
#endif

	unguardSlow;
}





inline void FlashSprite32ModulatedMMX
(
	 FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite32ModulatedMMX);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (1)
					{

						DWORD ScreenRGB = Spr.Screen.PtrDWORD[J+SpanX0];
						DWORD ColourRGB = Spr.Palette.PtrDWORD[Texel];
						DWORD ModulatedRGB = (ModLut[ ((ColourRGB&0xF0)<<2)      + ((ScreenRGB&0xFC)>>2)	 ] & 0xff)
										   + (ModLut[ ((ColourRGB&0xF000)>>6)    + ((ScreenRGB&0xFC00)>>10)  ] & 0xff00)
										   + (ModLut[ ((ColourRGB&0xF00000)>>14) + ((ScreenRGB&0xFC0000)>>18)] & 0xff0000);
						Spr.Screen.PtrDWORD[ J+SpanX0 ] = ModulatedRGB;
					}
				}
#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrDWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrDWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp

					mov		ebp,ebx
					sub     edx,ebx

					shr		ebp,1
					shr     ecx,1

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					psubd       mm1,mm1

					jmp Reloop32Masked

					align 16

					Reloop32Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel


					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Skipped

					jmp		EndSpan


					align 16

					Reloop32Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2




					DoTexel:
					punpcklbw	mm1,[edi+ebx*4]
					psubd		mm2,mm2


					punpcklbw	mm2,[ebp*2-4]

#if MODINDICATOR
					pcmpeqd     mm2,mm2
#endif
					psrlw       mm1,1
					psrlw       mm2,1
					pmulhw      mm2,mm1
					xor			ebx,ebx
					psrlw       mm2,5
					mov			bl,[esi+eax]
					packuswb    mm2,mm2
					cmp			ebp,ecx
					movd		[ebp*2-4],mm2
					psubd		mm1,mm1
					jb			Reloop32Masked


					EndSpan:
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}

#if ASM
	{
		__asm emms;
	}
#endif
	unguardSlow;
}



















inline void FlashSprite32TranslucentPentium
(
    FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite32TranslucentPentium);


	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{

					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (Texel)
					{
						DWORD TestSat = Spr.Palette.PtrDWORD[Texel] + ( 0xfefeff & Spr.Screen.PtrDWORD[J+SpanX0]);

						if ( DWORD TestMask = TestSat & 0x1010100 )
						{
							TestSat |= ( TestMask - (TestMask >> 8));
						}
						Spr.Screen.PtrDWORD[ J+SpanX0 ] = TestSat;
					}
				}
#endif


#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrDWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrDWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx

					shr		ebp,1
					shr     ecx,1

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop32Masked

					align 16

					Reloop32Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Skipped

					jmp		EndSpan

					align 16

					Overflow32Normal:
					mov     ebx,esp
					and     esp,0x1010100
					mov     [SavedEAX],eax
					mov     eax,esp
					shr     esp,8
					sub     eax,esp
					or      ebx,eax
					mov     eax,[SavedEAX]
					mov     [ebp*2-4],ebx
					xor     ebx,ebx
					cmp     ebp,ecx
					mov     bl,[esi+eax]
					jb      Reloop32Masked

					jmp		EndSpan

					align 16

					Reloop32Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:
					mov		esp,[edi+ebx*4]
					mov     ebx,[ebp*2-4]

					and     ebx,0x0fefeff

					add     esp,ebx
					xor     ebx,ebx

					test    esp,0x1010100
					jnz		Overflow32Normal

					mov		[ebp*2-4],esp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop32Masked

					EndSpan:
					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}

	unguardSlow;
}





inline void FlashSprite1516Normal
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite1516Normal);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					Spr.Screen.PtrWORD[ J+SpanX0 ] = (_WORD) Spr.Palette.PtrDWORD[Texel];
				}
#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx

					sub     edx,ebx
					sub     edx,ebx




					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					align 16

					Reloop1516Normal:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					mov		esp,[edi+ebx*4]
					xor     ebx,ebx

					mov		[ebp-2],sp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop1516Normal


					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}



inline void FlashSprite1516Masked
(
	 FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite1516Masked);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (Texel) Spr.Screen.PtrWORD[ J+SpanX0 ] = (_WORD) Spr.Palette.PtrDWORD[Texel];
				}
#endif


#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {
					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx
					sub     edx,ebx

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop1516Masked

					align 16

					Reloop1516Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop1516Skipped

					jmp		EndSpan


					align 16

					Reloop1516Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:
					mov		esp,[edi+ebx*4]
					xor     ebx,ebx

					mov		[ebp-2],sp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop1516Masked


					EndSpan:
					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}



inline void FlashSprite15Translucent
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite15Translucent);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];

					if (Texel)
					{
						DWORD TestSat = Spr.Palette.PtrDWORD[Texel] + ((0xFFFFFFFF - 0x08420) & Spr.Screen.PtrWORD[J+SpanX0]);
						DWORD TestMask = TestSat & 0x08420;
						if (TestMask)
						{
							TestSat |= (TestMask - (TestMask >> 5));
						}
						Spr.Screen.PtrWORD[ J+SpanX0 ] = TestSat;
					}
				}
#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx
					sub     edx,ebx

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop15Masked

					align 16

					Reloop15Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop15Skipped

					jmp		EndSpan

					align 16

					Overflow15Normal:
					mov     ebx,esp
					and     esp,0x8420
					mov     [SavedEAX],eax
					mov     eax,esp
					shr     esp,5
					sub     eax,esp
					or      ebx,eax
					mov     eax,[SavedEAX]
					mov     [ebp-2],bx
					xor     ebx,ebx
					cmp     ebp,ecx
					mov     bl,[esi+eax]
					jb      Reloop15Masked

					jmp		EndSpan


					align 16

					Reloop15Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:

					mov		esp,[edi+ebx*4]
					mov      bx,[ebp-2]

					and     ebx,(0xffff - 0x8420)
					add     esp,ebx
					xor     ebx,ebx

					test    esp,0x8420
					jnz		Overflow15Normal

					mov		[ebp-2],sp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop15Masked


					EndSpan:
					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}



inline void FlashSprite15Modulated
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite15Modulated);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;
#if (1)
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{

					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (1)
					{

						DWORD ScreenRGB = Spr.Screen.PtrWORD[J+SpanX0];
						DWORD ColourRGB = Spr.Palette.PtrDWORD[Texel];
						DWORD ModulatedRGB = (ModLut[ ((ColourRGB&0xF8)<<2)      + ((ScreenRGB&0x001F)>>0) ] & 0x001F)
										   + (ModLut[ ((ColourRGB&0xF800)>>6)    + ((ScreenRGB&0x03E0)>>5) ] & 0x03E0)
										   + (ModLut[ ((ColourRGB&0xF80000)>>14) + ((ScreenRGB&0x7C00)>>10)] & 0x7C00);
						Spr.Screen.PtrWORD[ J+SpanX0 ] = ModulatedRGB;
					}
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}




inline void FlashSprite16Translucent
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite16Translucent);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;

#if !ASM
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{
					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];

					if (Texel)
					{
						DWORD TestSat = Spr.Palette.PtrDWORD[Texel] + ((0xFFFFFFFF - 0x10820) & Spr.Screen.PtrWORD[J+SpanX0]);
						DWORD TestMask = TestSat & 0x10820;
						if (TestMask)
						{
							TestSat |= (TestMask - (TestMask >> 5));
						}
						Spr.Screen.PtrWORD[ J+SpanX0 ] = TestSat;
					}
				}
#endif

#if ASM
				FRainbowPtr PaletteBase		= Spr.Palette;
				FRainbowPtr StartCIndex		= &UCoordTable[UIndex];
				FRainbowPtr StartScreenPix	= &Spr.Screen.PtrWORD[SpanX0];
				FRainbowPtr EndScreenPix    = &Spr.Screen.PtrWORD[SpanX1];
				FRainbowPtr TexVOffset      = &Spr.TexBase[VOffset];

 				__asm {

					mov     edi,[PaletteBase]
					mov     edx,[StartCIndex]
					mov     ebx,[StartScreenPix]
					mov		ecx,[EndScreenPix]
					mov     esi,[TexVOffset]

					mov		[SavedEBP],ebp
					mov		[SavedESP],esp

					mov		ebp,ebx
					sub     edx,ebx
					sub     edx,ebx

					xor     ebx,ebx
					mov		eax,[edx+ebp*2]
					mov		bl,[esi+eax]

					jmp Reloop16Masked

					align 16

					Reloop16Skipped:
					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jnz     DoTexel

					DontTexel:
					xor     ebx,ebx
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop16Skipped

					jmp		EndSpan

					align 16

					Overflow16Normal:
					mov     ebx,esp
					and     esp,0x10820
					mov     [SavedEAX],eax
					mov     eax,esp
					shr     esp,5
					sub     eax,esp
					or      ebx,eax
					mov     eax,[SavedEAX]
					mov     [ebp-2],bx
					xor     ebx,ebx
					cmp     ebp,ecx
					mov     bl,[esi+eax]
					jb      Reloop16Masked

					jmp		EndSpan


					align 16

					Reloop16Masked:

					mov		eax,[edx+ebp*2+4]
					add     ebp,2

					test    ebx,ebx
					jz      DontTexel

					DoTexel:

					mov		esp,[edi+ebx*4]
					mov      bx,[ebp-2]

					and     ebx,(0xfffff - 0x10820)
					add     esp,ebx
					xor     ebx,ebx

					test    esp,0x10820
					jnz		Overflow16Normal

					mov		[ebp-2],sp
					cmp     ebp,ecx

					mov		bl,[esi+eax]
					jb      Reloop16Masked


					EndSpan:
					mov		esp,[SavedESP]
					mov		ebp,[SavedEBP]
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}


inline void FlashSprite16Modulated
(
	FSpanBuffer* Span,
	INT GByteStride
)
{
	guardSlow(FlashSprite16Modulated);

	FSpan** Index   = Span->Index + Spr.MinY - Span->StartY;

	for( INT L=Spr.MinY; L<Spr.MaxY; L++, Spr.Screen.PtrBYTE+= GByteStride )
	{

		for( FSpan* Span=*Index++; Span; Span=Span->Next )
		{
			INT SpanX0 = Spr.MinX;
			INT SpanX1 = Spr.MaxX;

			INT UIndex = 0;

			if ( SpanX1 > Span->End ) SpanX1 = Span->End;

			if ( SpanX0 < Span->Start )
			{
				UIndex = Span->Start - Spr.MinX;
				SpanX0 = Span->Start;
			}

			if (SpanX1 > SpanX0)
			{
				INT VOffset = ( (Spr.VCo >> 18) & Spr.VMask) << Spr.UBits ;
#if (1)
				INT JSize = SpanX1 - SpanX0;
				for (INT J = 0; J < JSize; J++)
				{

					BYTE Texel = Spr.TexBase[ VOffset + UCoordTable[J+UIndex]];
					if (1)
					{

						DWORD ScreenRGB = Spr.Screen.PtrWORD[J+SpanX0];
						DWORD ColourRGB = Spr.Palette.PtrDWORD[Texel];
						DWORD ModulatedRGB = (ModLut[ ((ColourRGB&0xF8)<<2)      + ((ScreenRGB&0x001F)>>0) ] & 0x001F)
										   + (ModLut[ ((ColourRGB&0xF800)>>6)    + ((ScreenRGB&0x07C0)>>6) ] & 0x07E0)
										   + (ModLut[ ((ColourRGB&0xF80000)>>14) + ((ScreenRGB&0xF800)>>11)] & 0xF800);

						Spr.Screen.PtrWORD[ J+SpanX0 ] = (_WORD) ModulatedRGB;
					}
				}
#endif
			}
		}

		Spr.VCo += Spr.VCoDelta;
	}
	unguardSlow;
}

// Draws a screen-aligned textured rectangle (sprites, HUD and font tiles),
// picking the blitter for the pixel format and blend mode.
// FUNCTION: SOFTDRV 0x10D435F0
void USoftwareRenderDevice::DrawTile( FSceneNode* Frame, FTextureInfo& Texture, FLOAT X, FLOAT Y, FLOAT XL, FLOAT YL, FLOAT U, FLOAT V, FLOAT UL, FLOAT VL, FSpanBuffer* Span, FLOAT Z, FPlane Light, FPlane Fog, DWORD PolyFlags )
{
	guard(USoftwareRenderDevice::DrawTile);











	FSpanBuffer* InitialSpan = Span;
	FVector FinalLight,FinalFog;

	if ( Z < 2.0)
	{
		FinalLight.X = MinPositiveFloat(GMasterScale*Light.X, GMaxColor.X);
		FinalLight.Y = MinPositiveFloat(GMasterScale*Light.Y, GMaxColor.Y);
		FinalLight.Z = MinPositiveFloat(GMasterScale*Light.Z, GMaxColor.Z);
		FinalFog.X = 0.f;
		FinalFog.Y = 0.f;
		FinalFog.Z = 0.f;
	}
	else
	if (PolyFlags & PF_RenderFog)
	{
		FinalFog.X		= MinPositiveFloat( Fog.X * GFloatScale.X + GFloatFog.X, GMaxColor.X );
		FinalFog.Y		= MinPositiveFloat( Fog.Y * GFloatScale.Y + GFloatFog.Y, GMaxColor.Y );
		FinalFog.Z		= MinPositiveFloat( Fog.Z * GFloatScale.Z + GFloatFog.Z, GMaxColor.Z );
		FinalLight.X	= MinPositiveFloat( Light.X * GFloatScale.X, GMaxColor.X - FinalFog.X );
		FinalLight.Y	= MinPositiveFloat( Light.Y * GFloatScale.Y, GMaxColor.Y - FinalFog.Y );
		FinalLight.Z	= MinPositiveFloat( Light.Z * GFloatScale.Z, GMaxColor.Z - FinalFog.Z );
	}
	else
	{
		FinalFog.X		= GFloatFog.X;
		FinalFog.Y		= GFloatFog.Y;
		FinalFog.Z		= GFloatFog.Z;
		FinalLight.X	= MinPositiveFloat( Light.X * GFloatScale.X, GFloatRange.X );
		FinalLight.Y	= MinPositiveFloat( Light.Y * GFloatScale.Y, GFloatRange.Y );
		FinalLight.Z	= MinPositiveFloat( Light.Z * GFloatScale.Z, GFloatRange.Z );
	}




	if ( !Span )
	{
		static FSpanBuffer TempSpanBuffer;
		static INT SavedX=0, SavedY=0;
		static FSpan *SpanIndex[1200], DefaultSpan;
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
		Span = &TempSpanBuffer;
	}



	Spr.MinX = appRound(X);
	Spr.MaxX = appRound(X+XL);
	Spr.MinY = appRound(Y);
	Spr.MaxY = appRound(Y+YL);






#if DO_GUARD_SLOW

	if (Spr.MinX == 0x80000000) appErrorf(TEXT("-Maxint coordinate MinX detected."));
	if (Spr.MaxX == 0x80000000) appErrorf(TEXT("-Maxint coordinate MaxX detected."));
	if (Spr.MinY == 0x80000000) appErrorf(TEXT("-Maxint coordinate MinY detected."));
	if (Spr.MaxY == 0x80000000) appErrorf(TEXT("-Maxint coordinate MaxY detected."));


	if ( (Spr.MinX < 0) ||
		 (Spr.MinY < 0) ||
		 (Spr.MaxX >Viewport->SizeX) ||
		 (Spr.MaxY >Viewport->SizeY) )
		appErrorf(TEXT(" Warning - BAD tile clipping detected: X Y X1 Y1  %i %i %i %i "), Spr.MinX, Spr.MinY, Spr.MaxX, Spr.MaxY );

	if ( (Spr.MinX > Spr.MaxX) || (Spr.MinY > Spr.MaxY) )
		appErrorf(TEXT(" Warning - BAD tile size detected: X Y X1 Y1  %i %i %i %i "), Spr.MinX, Spr.MinY, Spr.MaxX, Spr.MaxY );



































#endif

	INT OldMinY = Spr.MinY;
	Spr.MinY	= Max( Spr.MinY,(INT)Span->StartY);
	INT ClipY   = Spr.MinY - OldMinY;
	Spr.MaxY	= Min( Spr.MaxY,(INT)Span->EndY);

	Spr.SizeX	= Spr.MaxX-Spr.MinX;
	Spr.SizeY	= Spr.MaxY-Spr.MinY;


	if ( (Spr.SizeX <= 0) || (Spr.SizeY <= 0) || (! (&Texture)) || (! Texture.Palette) )  return;

	LitPalette* SpritePalet = NULL;
	INT RemakeColors = 0;
	INT NewPaletteSize = NUM_PAL_COLORS * 4;
	UBOOL AlphaFlag = false;



	if ( (1.f != Texture.UScale) || (1.f != Texture.VScale) )
	{
		FLOAT InvTexUScale = 1.f/Texture.UScale;
		FLOAT InvTexVScale = 1.f/Texture.VScale;

		U  *=InvTexUScale;
		UL *=InvTexUScale;
		V  *=InvTexVScale;
		VL *=InvTexVScale;
	}

	if ( EqualPositiveFloat(XL,UL) && EqualPositiveFloat(YL,VL) ) PolyFlags |= PF_RenderHint;

	FCacheItem* Item;
	BYTE PaletteCID = CID_LitTilePal;

	if (PolyFlags & (PF_Translucent | PF_Modulated))
	{
		if (PolyFlags & PF_Translucent)
		{
			PaletteCID = CID_LitTileTrans;
		}
		else
		{
			PaletteCID = CID_LitTileMod;
		}
	}
	else if ( (PolyFlags & PF_RenderHint) && (PolyFlags & PF_Masked) && (Texture.Palette[128].A != 255) )
	{

		AlphaFlag = true;
		PaletteCID = CID_LitTileTrans;
	}


	QWORD CacheID = ((Texture.PaletteCacheID)&~(QWORD)255) + PaletteCID + ((QWORD)Viewport->ByteID()<<16);
	SpritePalet = (LitPalette*)GCache.Get(CacheID,Item);

	if ( SpritePalet )
	{
		RemakeColors = 0;
		if ( (SpritePalet->PalLight != FinalLight) ||(SpritePalet->PalFog != FinalFog) )
			RemakeColors = 1;
	}
	else
	{

		SpritePalet = (LitPalette*)GCache.Create( CacheID, Item, sizeof( LitPalette ) +  NewPaletteSize );
		SpritePalet->OutPalette.PtrVOID =  ((BYTE*)&SpritePalet->OutPalette + 4) ;
		RemakeColors = 1;
	}















	if (RemakeColors)
	{


		if ( !(PolyFlags  & (PF_Modulated|PF_Translucent)) && (Z >= 2.0) )
		{
			FinalFog.X =  255.0f * FinalFog.X;
			FinalFog.Y =  255.0f * FinalFog.Y;
			FinalFog.Z =  255.0f * FinalFog.Z;
		}
		else FinalFog = FVector(0,0,0);

		if (PaletteCID == CID_LitTileMMX)
		{
			for (INT C=0; C<NUM_PAL_COLORS; C++)
			{
				SpritePalet->OutPalette.PtrWORD[C*4+0] = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255) << 7;
				SpritePalet->OutPalette.PtrWORD[C*4+1] = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255) << 7;
				SpritePalet->OutPalette.PtrWORD[C*4+2] = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255) << 7;
			}
		}
		else if (PaletteCID == CID_LitTileMod)
		{
			for (INT C=0; C<NUM_PAL_COLORS; C++)
			{

				SpritePalet->OutPalette.PtrBYTE[C*4+0] = Texture.Palette[C].B ;
				SpritePalet->OutPalette.PtrBYTE[C*4+1] = Texture.Palette[C].G ;
				SpritePalet->OutPalette.PtrBYTE[C*4+2] = Texture.Palette[C].R ;
				SpritePalet->OutPalette.PtrBYTE[C*4+3] = 0;
			}
		}
		else if (Viewport->ColorBytes == 4)
		{
			if (PaletteCID == CID_LitTilePal)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					SpritePalet->OutPalette.PtrBYTE[C*4+0] = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrBYTE[C*4+1] = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					SpritePalet->OutPalette.PtrBYTE[C*4+2] = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
				}
			else if (PaletteCID == CID_LitTileTrans)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					SpritePalet->OutPalette.PtrBYTE[C*4+0] =       Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrBYTE[C*4+1] = 254 & Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					SpritePalet->OutPalette.PtrBYTE[C*4+2] = 254 & Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
					SpritePalet->OutPalette.PtrBYTE[C*4+3] = 0;
				}
		}
		else if (Viewport->Caps & CC_RGB565)
		{
			if (PaletteCID == CID_LitTilePal)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					DWORD R = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
					DWORD G = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					DWORD B = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrDWORD[C] = (_WORD) ( (DWORD)((R&0xf8)<<8 ) + (DWORD)((G&0xfc)<< 3) + (DWORD)((B&0xf8)>>3) );
				}
			else if (PaletteCID == CID_LitTileTrans)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					DWORD R = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
					DWORD G = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					DWORD B = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrDWORD[C] = (_WORD) ( (DWORD)((R&0xf0)<<8 ) + (DWORD)((G&0xf8)<< 3) + (DWORD)((B&0xf8)>>3) );
				}
		}
		else
		{
			if (PaletteCID == CID_LitTilePal)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					DWORD R = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
					DWORD G = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					DWORD B = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrDWORD[C] = (_WORD) ( (DWORD)((R&0xf8)<<7 ) + (DWORD)((G&0xf8)<< 2) + (DWORD)((B&0xf8)>>3) );
				}
			else if (PaletteCID == CID_LitTileTrans)
				for (INT C=0; C<NUM_PAL_COLORS; C++)
				{
					DWORD R = Min( appRound(FinalLight.X * Texture.Palette[C].R + FinalFog.X),255);
					DWORD G = Min( appRound(FinalLight.Y * Texture.Palette[C].G + FinalFog.Y),255);
					DWORD B = Min( appRound(FinalLight.Z * Texture.Palette[C].B + FinalFog.Z),255);
					SpritePalet->OutPalette.PtrDWORD[C] = (_WORD) ( (DWORD)((R&0xf0)<<7 ) + (DWORD)((G&0xf0)<< 2) + (DWORD)((B&0xf8)>>3) );
				}
		}
		SpritePalet->PalFog   = FinalFog;
		SpritePalet->PalLight = FinalLight;
	}

	guardSlow(USoftwareRenderDevice::PrepareSpr);


	if ( (PolyFlags & PF_RenderHint) && !(PolyFlags & (PF_Translucent|PF_Modulated)) )
	{

		Spr.UCo		 = appRound(U);
		Spr.VCo		 = appRound(V);
		Spr.USize    = Texture.Mips[0]->USize;
		Spr.VSize    = Texture.Mips[0]->VSize;
		Spr.UMask    = Texture.Mips[0]->USize-1;
		Spr.VMask    = Texture.Mips[0]->VSize-1;
		Spr.TexBase	 = Texture.Mips[0]->DataPtr;
		Spr.UBits    = Texture.Mips[0]->UBits;
		Spr.Palette  = SpritePalet->OutPalette;
		Spr.Screen   = Frame->Screen(0, Spr.MinY );


		if (PolyFlags & PF_Masked)
		{
			if (AlphaFlag)
			{

				if( Viewport->ColorBytes == 4 )
					BlitAlpha32( InitialSpan );
				else
				{
					if (Viewport->Caps & CC_RGB565)
						BlitAlpha16( InitialSpan );
					else
					    BlitAlpha15( InitialSpan );
				}
			}
			else
			{
				if( Viewport->ColorBytes == 4 )
					BlitMask32( InitialSpan );
				else
					BlitMask1516( InitialSpan );
			}
		}
		else
		{
			if( Viewport->ColorBytes == 4 )
				BlitTile32( InitialSpan );
			else
				BlitTile1516( InitialSpan );
		}
		Item->Unlock();
		return;
	}
	else
	{







		int iMip = 0;
		FLOAT FUDelta	= (UL/XL);
		FLOAT FVDelta   = (VL/YL);


		if (Texture.NumMips > 1)
		{
			INT MipFactor = Max( ( ( (*(DWORD*)&FUDelta) &0x7FFFFFFF) + 0x600000 ) >> 23,
				                 ( ( (*(DWORD*)&FVDelta) &0x7FFFFFFF) + 0x600000 ) >> 23 );
			iMip = Clamp( (MipFactor-127), 0, Texture.NumMips-1 );
		}


		FLOAT  MipScale = (1 << (18- iMip));
		Spr.UCoDelta	= appRound ( FUDelta * MipScale );
		Spr.VCoDelta	= appRound ( FVDelta * MipScale );
		Spr.UCo			= appRound ( U * MipScale );
		Spr.VCo			= appRound ( ( (FLOAT)ClipY * FVDelta + V )* MipScale );
		FMipmapBase* Mip= Texture.Mips[iMip];

		Spr.UMask		= Mip->USize - 1;
		Spr.VMask		= Mip->VSize - 1;
		Spr.USize		= Mip->USize;
		Spr.VSize		= Mip->VSize;
		Spr.UBits		= Mip->UBits;
		Spr.TexBase		= Mip->DataPtr;
		Spr.Palette     = SpritePalet->OutPalette;
		Spr.Screen      = Frame->Screen(0,Spr.MinY);

		INT UCoWalk		= Spr.UCo;

		for (int CS	= 0; CS <= ( Spr.MaxX - Spr.MinX); CS++ )
		{
			UCoordTable[CS] = (UCoWalk >> 18) & Spr.UMask;
			UCoWalk += Spr.UCoDelta;
		}
	}


	unguardSlow;

	guardSlow( USoftwareRenderDevice::DrawTile_ActualBlitting);




	if ( !(PolyFlags & (PF_Translucent|PF_Masked|PF_Modulated)) )
	{
		if (Viewport->ColorBytes == 4)
			FlashSprite32Normal( Span, GByteStride);
		else
			FlashSprite1516Normal( Span, GByteStride);
		Item->Unlock();
		return;
	}



#if TESTMASKALL
	PolyFlags &= ~PF_Modulated;
	PolyFlags &= ~PF_Translucent;
	PolyFlags |=  PF_Masked;
#endif





	if ( !(PolyFlags & (PF_Translucent|PF_Modulated)))
	{
		if (Viewport->ColorBytes == 4)
			FlashSprite32Masked( Span, GByteStride);
		else
			FlashSprite1516Masked( Span, GByteStride);
		Item->Unlock();
		return;
	}






	if (GIsMMX)
	{
		if (Viewport->ColorBytes == 4)
		{

			if (PolyFlags & PF_Translucent)
				FlashSprite32TranslucentMMX(Span, GByteStride);
			else if (PolyFlags & PF_Modulated)
			{
#if !ASM
			if (ModLutInit !=32)
				{
					for (DWORD M=0; M< 1024; M++)
						ModLut[M] =  Min((DWORD)( (M&0x03F) * (M&0x3C0)) >> 7,(DWORD)255) * 0x010101;
					ModLutInit = 32;
				}
#endif
			    FlashSprite32ModulatedMMX(Span, GByteStride);
			}
		}
		else if (Viewport->Caps & CC_RGB565)
		{

			if (PolyFlags & PF_Translucent)
				FlashSprite16Translucent(Span, GByteStride);
			else if (PolyFlags & PF_Modulated)
			{
				if (ModLutInit !=16)
				{
					for (DWORD M=0; M<1024; M++)
					{
						ModLut[M] =    (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9, (DWORD)31 )      )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>8, (DWORD)63 ) <<5  )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9, (DWORD)31 ) <<11 );
					}
					ModLutInit = 16;
				}
				FlashSprite16Modulated(Span, GByteStride);
			}
		}
		else
		{

			if (PolyFlags & PF_Translucent)
				FlashSprite15Translucent(Span, GByteStride);
			else if (PolyFlags & PF_Modulated)
			{
				if (ModLutInit !=15)
				{
					for (DWORD M=0; M< 1024; M++)
					{
						ModLut[M] =    (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 )      )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 ) <<5  )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 ) <<10 );
					}
					ModLutInit = 15;
				}
			    FlashSprite15Modulated(Span, GByteStride);
			}
		}
	}
	else
	{

		if (Viewport->ColorBytes == 4)
		{

			if (PolyFlags & PF_Translucent)
			{
				FlashSprite32TranslucentPentium(Span, GByteStride);
			}
			else if (PolyFlags & PF_Modulated)
			{
				if (ModLutInit !=32)
				{
					for (DWORD M=0; M< 1024; M++)
						ModLut[M] =  Min((DWORD)( (M&0x03F) * (M&0x3C0)) >> 7,(DWORD)255) * 0x010101;
					ModLutInit = 32;
				}
			    FlashSprite32Modulated(Span, GByteStride);
			}
		}
		else if (Viewport->Caps & CC_RGB565)
		{


			if (PolyFlags & PF_Translucent)
				FlashSprite16Translucent(Span, GByteStride);
			else if (PolyFlags & PF_Modulated)
			{
				if (ModLutInit !=16)
				{
					for (DWORD M=0; M<1024; M++)
					{
						ModLut[M] =    (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9, (DWORD)31 )      )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>8, (DWORD)63 ) <<5  )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9, (DWORD)31 ) <<11 );
					}
					ModLutInit = 16;
				}
				FlashSprite16Modulated(Span, GByteStride);
			}
		}
		else
		{


			if (PolyFlags & PF_Translucent)
				FlashSprite15Translucent(Span, GByteStride);
			else if (PolyFlags & PF_Modulated)
			{
				if (ModLutInit !=15)
				{
					for (DWORD M=0; M< 1024; M++)
					{
						ModLut[M] =    (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 )      )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 ) <<5  )
									|  (Min((DWORD)( (M&0x01F) * (M&0x3E0)) >>9,(DWORD)31 ) <<10 );
					}
					ModLutInit = 15;
				}
				FlashSprite15Modulated( Span, GByteStride );
			}
		}
	}

	unguardSlow;

	Item->Unlock();

	unguard;
}





