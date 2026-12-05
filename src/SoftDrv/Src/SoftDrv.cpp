/*=============================================================================
	SoftDrv.cpp: the software rendering device's class, setup and per-frame
	locking.
=============================================================================*/

#include "SoftDrvPrivate.h"


// The package and its one class.
// FUNCTION: SOFTDRV 0x10D4C6A0
// GLOBAL: SOFTDRV 0x10D56CD4
IMPLEMENT_PACKAGE(SoftDrv);
IMPLEMENT_CLASS(USoftwareRenderDevice);


// Config properties the class adds; they are read from the [SoftDrv.
// SoftwareRenderDevice] section of the ini file.
// FUNCTION: SOFTDRV 0x10D4C7B0
void USoftwareRenderDevice::StaticConstructor()
{
	guard(USoftwareRenderDevice::StaticConstructor);

	new(GetClass(),TEXT("HighResTextureSmooth"),RF_Public)UBoolProperty (CPP_PROPERTY(HighResTextureSmooth), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("LowResTextureSmooth"), RF_Public)UBoolProperty (CPP_PROPERTY(LowResTextureSmooth ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("FastTranslucency"),    RF_Public)UBoolProperty (CPP_PROPERTY(FastTranslucency    ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("DetailBias"),		    RF_Public)UFloatProperty(CPP_PROPERTY(DetailBias          ), TEXT("Options"), CPF_Config );

	unguard;
}
// FUNCTION: SOFTDRV 0x10D4C9E0
UBOOL USoftwareRenderDevice::Init( UViewport* InViewport, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(USoftwareRenderDevice::Init);

	// Reset the counters and build the square root table.
	Viewport			= InViewport;
	FrameLocksCounter	= 0;
	SurfPalBuilds		= 0;
	SetupFastSqrt();

	// What the renderer may expect of this device.
	SpanBased			= 1;
	FullscreenOnly		= 0;
	SupportsFogMaps		= GIsMMX;
	SupportsDistanceFog	= 0;
	InitDrawSurf();

	// Open the window at the size asked for.
	return SetRes( NewX, NewY, NewColorBytes, Fullscreen );

	unguard;
}
// FUNCTION: SOFTDRV 0x10D4CB60
UBOOL USoftwareRenderDevice::SetRes( INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(USoftwareRenderDevice::SetRes);
	if( NewColorBytes!=2 && NewColorBytes!=4 )
		NewColorBytes = 4;
	if( !GIsEditor )
	{
		NewX = Clamp(NewX,320,MaximumXScreenSize);
		NewY = Clamp(NewY,200,MaximumYScreenSize);
	}
	return Viewport->ResizeViewport( Fullscreen ? (BLIT_Fullscreen|BLIT_DirectDraw) : BLIT_DibSection, Align(NewX,2), NewY, NewColorBytes );
	unguard;
}
// FUNCTION: SOFTDRV 0x10D4CC90
void USoftwareRenderDevice::Exit()
{
	guard(USoftwareRenderDevice::Exit);
	unguard;
}
// FUNCTION: SOFTDRV 0x10D4CCB0
void USoftwareRenderDevice::Flush()
{
	guard(USoftwareRenderDevice::Flush);
	unguard;
}
// FUNCTION: SOFTDRV 0x10D4CCD0
UBOOL USoftwareRenderDevice::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(USoftwareRenderDevice::Exec);
	return 0;
	unguard;
}

// Start of a frame: pick the inner loops for this CPU and pixel format,
// clear the screen if asked, and set up the frame's flash and fog colours.
// FUNCTION: SOFTDRV 0x10D4CCF0
void USoftwareRenderDevice::Lock( FPlane InFlashScale, FPlane InFlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* InHitData, INT* InHitSize )
{
	guard(USoftwareRenderDevice::Lock);
	check(Viewport);

	FrameLocksCounter++;

	GByteStride = Viewport->Stride * Viewport->ColorBytes ;



	if (GIsMMX)
	{
		if (Viewport->ColorBytes==4) ColorMode = MMX32;
		else ColorMode = (Viewport->Caps & CC_RGB565) ? MMX16 : MMX15;
	}
	else
	{
		if (Viewport->ColorBytes==4) ColorMode = Pentium32;
		else ColorMode = (Viewport->Caps & CC_RGB565) ? Pentium16 : Pentium15;
	}

	FlashScale = InFlashScale * 255.0f;
	FlashFog   = InFlashFog   * 255.0f;

	HitCount   = 0;
	HitData    = InHitData;
	HitSize    = InHitSize;

	guardSlow(Cleanings);
	// Per pixel format: the brightest value a channel can take, and the clear.

	if( Viewport->ColorBytes==2 && (Viewport->Caps & CC_RGB565) )
	{

		GMaxColor.X = (31*8)/256.0f;
		GMaxColor.Y = (63*4)/256.0f;
		GMaxColor.Z = (31*8)/256.0f;


		if( RenderLockFlags & LOCKR_ClearScreen )
		{
			_WORD ColorWord = FColor(ScreenClear).HiColor565(), *Dest=(_WORD*)Viewport->ScreenPointer;
			ClearScreenFast16(Dest,ColorWord);
		}
	}
	else if( Viewport->ColorBytes==2 )
	{
		GMaxColor.X = (31*8)/256.0f;
		GMaxColor.Y = (31*8)/256.0f;
		GMaxColor.Z = (31*8)/256.0f;


		if( RenderLockFlags & LOCKR_ClearScreen )
		{
			_WORD ColorWord = FColor(ScreenClear).HiColor555(), *Dest=(_WORD*)Viewport->ScreenPointer;
			ClearScreenFast16(Dest,ColorWord);
		}
	}
	else  if( Viewport->ColorBytes==4 )
	{
		GMaxColor.X = 1.0f;
		GMaxColor.Y = 1.0f;
		GMaxColor.Z = 1.0f;


		if( RenderLockFlags & LOCKR_ClearScreen )
		{
			DWORD ColorDWord = FColor(ScreenClear).TrueColor(), *Dest=(DWORD*)Viewport->ScreenPointer;
			ClearScreenFast32(Dest,ColorDWord);
		}
	}

	unguardSlow;

	// 128 in FlashScale is no flash at all.
	GMasterScale = ( 0.5 + Viewport->GetOuterUClient()->Brightness );
	FLOAT BrightScale = (1.0f/128.0f)*GMasterScale;


	GFloatFog.X =  MinPositiveFloat( InFlashFog.X , GMaxColor.X );
	GFloatFog.Y =  MinPositiveFloat( InFlashFog.Y , GMaxColor.Y );
	GFloatFog.Z =  MinPositiveFloat( InFlashFog.Z , GMaxColor.Z );

	GFloatScale.X = BrightScale * FlashScale.X;
	GFloatScale.Y = BrightScale * FlashScale.Y;
	GFloatScale.Z = BrightScale * FlashScale.Z;

	// What is left of each channel once the global fog is added, so that
	// light plus fog never overflows.


	GFloatRange.X = GMaxColor.X - GFloatFog.X;
	GFloatRange.Y = GMaxColor.Y - GFloatFog.Y;
	GFloatRange.Z = GMaxColor.Z - GFloatFog.Z;

	unguard;
}

// End of a frame: the hit stack must be empty again; report how much hit
// data was written.
// FUNCTION: SOFTDRV 0x10D4D440
void USoftwareRenderDevice::Unlock( UBOOL Blit )
{
	guard(USoftwareRenderDevice::Unlock);

	check(HitStack.Num()==0);
	if( HitSize )
		*HitSize = HitCount;

	unguard;
}

// This device keeps no statistics.
// FUNCTION: SOFTDRV 0x10D4D520

void USoftwareRenderDevice::GetStats( TCHAR* Result )
{
	guard(USoftwareRenderDevice::GetStats);
	appSprintf( Result, TEXT("No stats available") );
	unguard;
}
// Table for FastSqrt: the square roots of 1.0 to 2.0 and of 2.0 to 4.0,
// with the exponent bias taken out (FastSqrt adds half the exponent back).
// GLOBAL: SOFTDRV 0x10DAFD40
// FUNCTION: SOFTDRV 0x10D4D5C0
FLOAT FastSqrtTbl[2 << FASTAPPROX_MAN_BITS];
void SetupFastSqrt()
{

	for( DWORD D=0; D< (1 << FASTAPPROX_MAN_BITS ); D++ )
	{
		union {FLOAT F; DWORD D;} Temp;
		Temp.F = 1.0;
		Temp.D = (Temp.D & 0xff800000 ) + (D << (23 - FASTAPPROX_MAN_BITS));
		Temp.F = appSqrt(Temp.F);
		Temp.D = (Temp.D - ( 64 << 23 ) );
		FastSqrtTbl[ D ] = (FLOAT)(Temp.F * appSqrt(2.0));
		FastSqrtTbl[ D + (1 << FASTAPPROX_MAN_BITS) ] =  (FLOAT) (Temp.F * 2.0);
	}
}

/*-----------------------------------------------------------------------------
	The end.
-----------------------------------------------------------------------------*/

