/*=============================================================================
	UnTest.cpp: small pieces of code whose compilation was being looked at.
=============================================================================*/

#include "Render.h"

// GLOBAL: RENDER 0x10BB79E0
INT GTestInt;
// GLOBAL: RENDER 0x10BB79C0
FVector GTestVector( 2, 3, 4 );

class DLL_EXPORT myclass
{
public:
	// FUNCTION: RENDER 0x10B30570
	virtual void STDCALL xyzzy( const FString& Text, INT Value )
	{
		GTestInt = Value;
	}
	// FUNCTION: RENDER 0x10B30590
	virtual void timtim()
	{
		xyzzy( TEXT("abc"), 456 );
	}
};

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
