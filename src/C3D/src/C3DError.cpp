/*=============================================================================
	C3DError.cpp: error reporting and logging.
=============================================================================*/

#include "C3DPrivate.h"
#include <stdio.h>
#include <stdarg.h>
#include <typeinfo.h>
#include "C3DString.h"
#include "C3DVect3.h"
#include "C3DError.h"

// FUNCTION: MILES 0x10633750
void C3DError( char* File, int Line, char* Msg )
{
	GError->Logf( appFromAnsi(*C3DSTRING("ERROR: %s", Msg)) );
}

// Formats at most 1023 characters.
// FUNCTION: MILES 0x106337d0
void C3DLogf( char* Fmt, ... )
{
	char Buffer[1024];
	va_list Args;
	va_start( Args, Fmt );
	vsprintf( Buffer, Fmt, Args );
	GLog->Logf( appFromAnsi(Buffer) );
}

// FUNCTION: MILES 0x10633810
void C3DLog( C3DSTRING& S )
{
	C3DLogf( "%s", S.Data );
}

// FUNCTION: MILES 0x10633830
void C3DLog( C3DVECT3& V )
{
	C3DLogf( "%f %f %f", V.x, V.y, V.z );
}

// A matrix's four rows (three axes and the origin), one line each.
// FUNCTION: MILES 0x10633860
void C3DLog( C3DTRMATRIX& M )
{
	C3DVECT3* Rows = (C3DVECT3*)&M;
	C3DLog( Rows[0] );
	C3DLog( Rows[1] );
	C3DLog( Rows[2] );
	C3DLog( Rows[3] );
}
