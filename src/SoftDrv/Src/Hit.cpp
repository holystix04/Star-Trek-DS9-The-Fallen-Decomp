/*=============================================================================
	Hit.cpp: hit testing for the software renderer.

	A hit test draws the scene with the pixels under the cursor first set to
	a value no colour produces; any object that writes one of them was hit,
	and the data pushed for it is what gets reported.
=============================================================================*/

#include "SoftDrvPrivate.h"



// Pixels a hit test covers, and the marker painted over them.
#define HIT_SIZE 8
// GLOBAL: SOFTDRV 0x10DAFC08
INT Pixels[HIT_SIZE][HIT_SIZE];
#define IGNORE 0xfe0d





// Pushes an object's hit data and paints the pixels under the cursor with
// the marker value.
// FUNCTION: SOFTDRV 0x10D472B0
void USoftwareRenderDevice::PushHit( const BYTE* Data, INT Count )
{
	guard(USoftwareRenderDevice::PushHit);
	check(Viewport->HitYL<=HIT_SIZE);
	check(Viewport->HitXL<=HIT_SIZE);


	INT Index = HitStack.Add(Count);
	appMemcpy( &HitStack(Index), Data, Count );


	if( Viewport->ColorBytes==2 )
	{
		_WORD* W = (_WORD*)Viewport->_Screen(Viewport->HitX,Viewport->HitY);
		for( INT Y=0; Y<Viewport->HitYL; Y++,W+=Viewport->Stride )
		{
			for( INT X=0; X<Viewport->HitXL; X++ )
			{
				Pixels[X][Y] = W[X];
				W[X] = IGNORE;
			}
		}
	}
	else if( Viewport->ColorBytes==4 )
	{
		DWORD* W = (DWORD*)Viewport->_Screen(Viewport->HitX,Viewport->HitY);
		for( INT Y=0; Y<Viewport->HitYL; Y++,W+=Viewport->Stride )
		{
			for( INT X=0; X<Viewport->HitXL; X++ )
			{
				Pixels[X][Y] = W[X];
				W[X] = IGNORE;
			}
		}
	}
	else appErrorf( TEXT("Invalid color bytes") );

	unguard;
}

// Pops hit data: if anything drew over the marker pixels (or the caller
// forces it), reports the stack as it stands. The screen is restored.
// FUNCTION: SOFTDRV 0x10D47520
void USoftwareRenderDevice::PopHit( INT Count, UBOOL bForce )
{
	guard(USoftwareRenderDevice::PopHit);
	check(Count<=HitStack.Num());
	UBOOL Hit=0;


	if( Viewport->ColorBytes==2 )
	{
		_WORD* W = (_WORD*)Viewport->_Screen(Viewport->HitX,Viewport->HitY);
		for( INT Y=0; Y<Viewport->HitYL; Y++,W+=Viewport->Stride )
		{
			for( INT X=0; X<Viewport->HitXL; X++ )
			{
				if( W[X] != IGNORE )
					Hit=1;
				W[X] = Pixels[X][Y];
			}
		}
	}
	else if( Viewport->ColorBytes==4 )
	{
		DWORD* W = (DWORD*)Viewport->_Screen(Viewport->HitX,Viewport->HitY);
		for( INT Y=0; Y<Viewport->HitYL; Y++,W+=Viewport->Stride )
		{
			for( INT X=0; X<Viewport->HitXL; X++ )
			{
				if( W[X] != IGNORE )
					Hit=1;
				W[X] = Pixels[X][Y];
			}
		}
	}
	else appErrorf( TEXT("Invalid color bytes") );


	if( Hit || bForce )
	{
		if( HitStack.Num() <= *HitSize )
		{
			HitCount = HitStack.Num();
			appMemcpy( HitData, &HitStack(0), HitCount );
		}
		else HitCount = 0;
	}


	HitStack.Remove( HitStack.Num()-Count, Count );

	unguard;
}





