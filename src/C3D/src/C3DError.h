/*=============================================================================
	C3DError.h: error reporting and logging.
=============================================================================*/

#ifndef _INC_C3DERROR
#define _INC_C3DERROR

class C3DSTRING;
class C3DVECT3;
class C3DTRMATRIX;

// Errors go to GError as "ERROR: <Msg>"; File and Line are not shown.
void C3DError( char* File, int Line, char* Msg );

// Logging to GLog.
void C3DLogf( char* Fmt, ... );
void C3DLog( C3DSTRING& S );
void C3DLog( C3DVECT3& V );
void C3DLog( C3DTRMATRIX& M );

#endif
