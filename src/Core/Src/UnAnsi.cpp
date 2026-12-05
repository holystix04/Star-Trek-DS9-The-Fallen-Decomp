/*=============================================================================
	UnAnsi.cpp: Core's wrappers around the C runtime (strings, memory, maths).

	The 8-bit build: TCHAR is char, so these map straight onto the ANSI
	C library.
=============================================================================*/

#include <time.h>
#include <stdio.h>
#include <stdarg.h>
#include <float.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	Time.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101228F0
CORE_API const TCHAR* appTimestamp()
{
	guard(appTimestamp);
	static TCHAR Result[1024];
	*Result = 0;
	ANSICHAR Temp[1024]="";
	_strdate( Temp );
	appStrcpy( Result, appFromAnsi(Temp) );
	appStrcat( Result, TEXT(" ") );
	_strtime( Temp );
	appStrcat( Result, appFromAnsi(Temp) );
	return Result;
	unguard;
}

// The offset of local time from GMT, in hours, as a string.
// FUNCTION: CORE 0x10122A20
CORE_API FString appGetGMTRef()
{
	guard(appGetGMTRef);
	TCHAR* Result = appStaticString1024();
	time_t CurrentTime;
	time( &CurrentTime );
	FLOAT Hours = (CurrentTime - mktime(gmtime(&CurrentTime))) / 3600;
	appSprintf( Result, Hours>0 ? TEXT("+%1.1f") : TEXT("%1.1f"), Hours );
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Maths.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10122B60
CORE_API DOUBLE appExp( DOUBLE Value )
{
	return exp(Value);
}

// FUNCTION: CORE 0x10122B80
CORE_API DOUBLE appLoge( DOUBLE Value )
{
	return log(Value);
}

// FUNCTION: CORE 0x10122B90
CORE_API DOUBLE appFmod( DOUBLE Y, DOUBLE X )
{
	return fmod(Y,X);
}

// FUNCTION: CORE 0x10122BA0
CORE_API DOUBLE appSin( DOUBLE Value )
{
	return sin(Value);
}

// FUNCTION: CORE 0x10122BB0
CORE_API DOUBLE appCos( DOUBLE Value )
{
	return cos(Value);
}

// FUNCTION: CORE 0x10122BC0
CORE_API DOUBLE appTan( DOUBLE Value )
{
	return tan(Value);
}

// FUNCTION: CORE 0x10122BD0
CORE_API DOUBLE appAtan( DOUBLE Value )
{
	return atan(Value);
}

// FUNCTION: CORE 0x10122BE0
CORE_API DOUBLE appAtan2( DOUBLE Y, DOUBLE X )
{
	return atan2(Y,X);
}

// FUNCTION: CORE 0x10122BF0
CORE_API DOUBLE appSqrt( DOUBLE Value )
{
	return sqrt(Value);
}

// FUNCTION: CORE 0x10122C00
CORE_API DOUBLE appPow( DOUBLE A, DOUBLE B )
{
	return pow(A,B);
}

// FUNCTION: CORE 0x10122C10
CORE_API UBOOL appIsNan( DOUBLE A )
{
	return _isnan(A)==1;
}

// FUNCTION: CORE 0x10122C30
CORE_API INT appRand()
{
	return rand();
}

// FUNCTION: CORE 0x10122C40
CORE_API FLOAT appFrand()
{
	return rand() / (FLOAT)RAND_MAX;
}

// FUNCTION: CORE 0x10122C60
CORE_API INT appCeil( FLOAT Value )
{
	return (INT)ceil(Value);
}

/*-----------------------------------------------------------------------------
	Memory.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10122C80
CORE_API INT appMemcmp( const void* Buf1, const void* Buf2, INT Count )
{
	return memcmp( Buf1, Buf2, Count );
}

// FUNCTION: CORE 0x10122CA0
CORE_API UBOOL appMemIsZero( const void* V, int Count )
{
	BYTE* B = (BYTE*)V;
	while( Count-- > 0 )
		if( *B++ != 0 )
			return 0;
	return 1;
}

// FUNCTION: CORE 0x10122CD0
CORE_API void* appMemmove( void* Dest, const void* Src, INT Count )
{
	return memmove( Dest, Src, Count );
}

// FUNCTION: CORE 0x10122CF0
CORE_API void appMemset( void* Dest, INT C, INT Count )
{
	memset( Dest, C, Count );
}

/*-----------------------------------------------------------------------------
	Strings.
-----------------------------------------------------------------------------*/

// Copies at most MaxLen characters, the terminator included. (The guard
// costs nothing here, but it keeps callers from inlining it.)
// FUNCTION: CORE 0x10122D20
CORE_API TCHAR* appStrncpy( TCHAR* Dest, const TCHAR* Src, INT MaxLen )
{
	guard(appStrncpy);
	strncpy( Dest, Src, MaxLen );
	Dest[MaxLen-1]=0;
	return Dest;
	unguard;
}

// Appends Src while the whole string stays under MaxLen characters.
// FUNCTION: CORE 0x10122D50
CORE_API TCHAR* appStrncat( TCHAR* Dest, const TCHAR* Src, INT MaxLen )
{
	guard(appStrncat);
	INT Len = appStrlen(Dest);
	TCHAR* NewDest = Dest + Len;
	if( (MaxLen-=Len) > 0 )
	{
		appStrncpy( NewDest, Src, MaxLen );
		NewDest[MaxLen-1] = 0;
	}
	return Dest;
	unguard;
}

// FUNCTION: CORE 0x10122DF0
CORE_API INT appSprintf( TCHAR* Dest, const TCHAR* Fmt, ... )
{
	va_list ArgPtr;
	va_start( ArgPtr, Fmt );
	INT Result = _vsnprintf( Dest, 1024, Fmt, ArgPtr );
	va_end( ArgPtr );
	return Result;
}

// FUNCTION: CORE 0x10122E10
CORE_API INT appGetVarArgs( TCHAR* Dest, INT Count, const TCHAR*& Fmt )
{
	va_list ArgPtr;
	va_start( ArgPtr, Fmt );
	INT Result = _vsnprintf( Dest, Count, Fmt, ArgPtr );
	va_end( ArgPtr );
	return Result;
}

// FUNCTION: CORE 0x10122E30
CORE_API INT appStrlen( const TCHAR* String )
{
	return strlen( String );
}

// FUNCTION: CORE 0x10122E50
CORE_API TCHAR* appStrstr( const TCHAR* String, const TCHAR* Find )
{
	return (TCHAR*)strstr( String, Find );
}

// FUNCTION: CORE 0x10122E70
CORE_API TCHAR* appStrchr( const TCHAR* String, INT c )
{
	return (TCHAR*)strchr( String, c );
}

// FUNCTION: CORE 0x10122E90
CORE_API TCHAR* appStrcat( TCHAR* Dest, const TCHAR* Src )
{
	return strcat( Dest, Src );
}

// FUNCTION: CORE 0x10122ED0
CORE_API INT appStrcmp( const TCHAR* String1, const TCHAR* String2 )
{
	return strcmp( String1, String2 );
}

// FUNCTION: CORE 0x10122F10
CORE_API INT appStricmp( const TCHAR* String1, const TCHAR* String2 )
{
	return _stricmp( String1, String2 );
}

// FUNCTION: CORE 0x10122F30
CORE_API TCHAR* appStrcpy( TCHAR* Dest, const TCHAR* Src )
{
	return strcpy( Dest, Src );
}

// FUNCTION: CORE 0x10122F60
CORE_API TCHAR* appStrupr( TCHAR* String )
{
	return _strupr( String );
}

// FUNCTION: CORE 0x10122F70
CORE_API INT appAtoi( const TCHAR* Str )
{
	return atoi( Str );
}

// FUNCTION: CORE 0x10122F80
CORE_API FLOAT appAtof( const TCHAR* Str )
{
	return atof( appToAnsi(Str) );
}

// FUNCTION: CORE 0x10122FA0
CORE_API INT appStrtoi( const TCHAR* Start, TCHAR** End, INT Base )
{
	return strtoul( Start, End, Base );
}

// FUNCTION: CORE 0x10122FC0
CORE_API INT appStrncmp( const TCHAR* A, const TCHAR* B, INT Count )
{
	return strncmp( A, B, Count );
}

// FUNCTION: CORE 0x10122FE0
CORE_API INT appStrnicmp( const TCHAR* A, const TCHAR* B, INT Count )
{
	return _strnicmp( A, B, Count );
}

/*-----------------------------------------------------------------------------
	Sorting.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10123000
CORE_API void appQsort( void* Base, INT Num, INT Width, QSORT_COMPARE Compare )
{
	qsort( Base, Num, Width, Compare );
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
