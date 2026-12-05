/*=============================================================================
	mssapi.h: the tracing that wraps every exported AIL_ function.

	When the MSSDebug entry of WIN.INI's [MSS] section names a file,
	AIL_startup opens it as a log and every top-level call (and, with
	MSSSysDebug set, every nested one) is written to it with its arguments
	and result. Calls made from a timer callback are not logged.
=============================================================================*/

#ifndef _INC_MSSAPI
#define _INC_MSSAPI

extern S16		AIL_debug;		// logging to AIL_debugfile
extern S16		AIL_sys_debug;	// logging nested calls too
extern S16		AIL_indent;		// call depth
extern FILE*	AIL_debugfile;
extern U32		MSS_thunked;	// running on Win32s, through MSS16.DLL

S32 AIL_trace_prefix( void );
S32 AIL_trace_background( void );
void outresint( U32 value );
void outreshex( U32 value );
U32 MSS_call16( U32 index, U32* args );

// Whether this call is logged.
#define AIL_TRACING		( AIL_debug && ( AIL_indent == 1 || AIL_sys_debug ) && !AIL_trace_background() )

// START { log the call } ... RESULT { log the result } END;
#define START			++AIL_indent; if( AIL_TRACING && AIL_trace_prefix() )
#define RESULT			if( AIL_TRACING )
#define END				--AIL_indent

#endif
