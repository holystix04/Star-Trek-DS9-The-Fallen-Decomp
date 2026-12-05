/*=============================================================================
	mssapi.c: the exported AIL_ API.

	Each exported function logs the call when asked (mssapi.h), takes the
	Miles mutex, and calls the AIL_API_ function that does the work. Under
	Win32s the work is done by the 16-bit MSS16.DLL instead, through a
	universal thunk (MSS_call16). Also here: the millisecond and microsecond
	clocks, and AIL_startup and AIL_shutdown, which open and close the log.
=============================================================================*/

#include "mssint.h"
#include "mssapi.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// The log's indentation: blanks, then one dot per nesting level.
static char AIL_indent_blanks[] = "               ";
static char AIL_indent_dots[] =
	"\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa"
	"\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa";

// How MSS_call16 passes each function's arguments to MSS16.DLL, by the
// function's index: 'd' a value, 'p' a pointer (translated to a 16-bit
// one), 't' a Miles handle (replaced by its 16-bit counterpart).
static char* thunk_args[] =
{
	"d", "t", "", "p", "pt", "ptd", "ptddd", "",
	"", "dd", "p", "", "d", "ppdp", "d", "d",
	"d", "d", "d", "", "d", "dtd", "d", "d",
	"dtd", "dttdd", "ddd", "ddd", "dtd", "ddd", "d", "d",
	"d", "d", "dd", "dd", "dd", "dd", "ddd", "d",
	"d", "d", "d", "d", "dd", "dddd", "dppp", "d",
	"ddd", "d", "ddtd", "dpppp", "dd", "d", "ddd", "dd",
	"d", "dppp", "ppd", "d", "d", "d", "d", "d",
	"dtd", "d", "d", "d", "d", "ddd", "ddd", "dd",
	"d", "d", "d", "d", "dd", "d", "d", "ddd",
	"dd", "dpp", "dd", "ddd", "dd", "d", "dd", "ddd",
	"dd", "ddddd", "dp", "ddtd", "d", "dd", "dd", "dd",
	"dd", "dd", "dd", "dd", "d", "d", "", "dd",
	"d", "", "d", "", "dt", "dd", "dd", "dd",
	"dd", "dd", "dd", "d", "d", "d", "d", "d",
	"d", "d", "ddpp", "d", "d", "ddd", "d", "d",
	"d", "d", "dd", "ddddd", "", "ppp", "p", "td",
	"d", "d", "dd", "d", "pdd", "d", "dd", "ddd",
	"dddd", "dd", "d", "d", "d", "dpd", "d", "dd",
	"d", "dd", "dd", "dd", "d", "d", "dd", "d",
	"dd", "d", "ddd", "d", "dd", "d", "dpppp", "dd",
	"dd", "ddd", "dd", "dd", "d", "d", "ddpdddd", "dd",
	"dpd", "dtd", "dd", "d", "dddd", "dppp", "dpp", "dd",
	"dpp", "dd", "dpp", "dd", "dpp", "dddd", "dppp", "p",
	"d", "d", "dd",
};

static char	AIL_debug_format[2048] = { 0 };
static char	AIL_debug_filename[256] = { 0 };
static LARGE_INTEGER AIL_QPC_start = { 0 };
static char	AIL_sys_debug_setting[8] = { 0 };
static struct tm* AIL_start_tm = 0;
static char	AIL_debug_output[2048] = { 0 };
static time_t AIL_start_time_t = 0;
static LARGE_INTEGER AIL_QPC_frequency = { 0 };
static char	AIL_start_date[32] = { 0 };

S16		AIL_debug = 0;
S16		AIL_sys_debug = 0;
S16		AIL_indent = 0;
HANDLE	AIL_mutex = 0;
static S32 AIL_started = 0;
U32		MSS_thunked = 0;
static S32 AIL_use_QPC = 0;

// Kernel32's universal thunk entry points (Win32s only).
static BOOL (WINAPI *pUTRegister)( HANDLE, LPCSTR, LPCSTR, LPCSTR, LPVOID*, FARPROC, LPVOID ) = 0;
static VOID (WINAPI *pUTUnRegister)( HANDLE ) = 0;
static DWORD (WINAPI *MSS_thunk_entry)( LPVOID, DWORD, LPVOID* ) = 0;

FILE*	AIL_debugfile;
U32		AIL_start_time;

// Logs a result.
#define OUTRES( fmt, value )											\
	{																	\
		fprintf( AIL_debugfile, "%s%s", AIL_indent_blanks, &AIL_indent_dots[33 - (U16)AIL_indent] ); \
		fprintf( AIL_debugfile, fmt, value );							\
	}

/*-----------------------------------------------------------------------------
	Win32s.
-----------------------------------------------------------------------------*/

// The callbacks MSS16.DLL queued for the 32-bit side: each record is a
// count byte, the function, then that many arguments.
typedef struct
{
	U32		unknown00;
	U8*		buffer;
	U32		unknown08;
	S32		head;
	U32		unknown10;
	S32		size;
	S32		used;
} CB_QUEUE;

typedef void (AILCALLBACK *CB1)( U32 );
typedef void (AILCALLBACK *CB2)( U32, U32 );
typedef void (AILCALLBACK *CB3)( U32, U32, U32 );
typedef void (AILCALLBACK *CB4)( U32, U32, U32, U32 );
typedef void (AILCALLBACK *CB5)( U32, U32, U32, U32, U32 );

#define CB_FN( p )		( *(U32*)( (p) + 1 ) )
#define CB_ARG( p, n )	( *(U32*)( (p) + 5 + 4 * (n) ) )

// FUNCTION: MSS32 0x21101df0
static DWORD WINAPI thunk_callback( LPVOID buffer, DWORD user )
{
	CB_QUEUE*	q = (CB_QUEUE*)user;
	U8*			p = q->buffer + q->head;

	while( q->used < q->size )
	{
		switch( *p )
		{
			case 1: ((CB1)CB_FN( p ))( CB_ARG( p, 0 ) ); break;
			case 2: ((CB2)CB_FN( p ))( CB_ARG( p, 0 ), CB_ARG( p, 1 ) ); break;
			case 3: ((CB3)CB_FN( p ))( CB_ARG( p, 0 ), CB_ARG( p, 1 ), CB_ARG( p, 2 ) ); break;
			case 4: ((CB4)CB_FN( p ))( CB_ARG( p, 0 ), CB_ARG( p, 1 ), CB_ARG( p, 2 ), CB_ARG( p, 3 ) ); break;
			case 5: ((CB5)CB_FN( p ))( CB_ARG( p, 0 ), CB_ARG( p, 1 ), CB_ARG( p, 2 ), CB_ARG( p, 3 ), CB_ARG( p, 4 ) ); break;
		}
		q->used += *p * 4 + 5;
		q->head += *p * 4 + 5;
		p += *p * 4 + 5;
		if( q->head >= q->size )
		{
			p = q->buffer;
			q->head = 0;
		}
	}
	return 0;
}

// Under Win32s, loads MSS16.DLL through a universal thunk; elsewhere,
// starts the high-resolution clock.
// FUNCTION: MSS32 0x21101ee0
S32 MSS_thunk_startup( HINSTANCE instance )
{
	U32				version = 0x20002;
	OSVERSIONINFOA	info;
	S32				result;

	if( MSS_thunked )
	{
		MSS_thunked++;
		return 1;
	}

	info.dwOSVersionInfoSize = sizeof(info);
	GetVersionExA( &info );
	if( info.dwPlatformId != VER_PLATFORM_WIN32s )
	{
		if( QueryPerformanceFrequency( &AIL_QPC_frequency ) )
		{
			AIL_use_QPC = 1;
			QueryPerformanceCounter( &AIL_QPC_start );
		}
		return 1;
	}

	*(FARPROC*)&pUTRegister   = GetProcAddress( GetModuleHandleA( "KERNEL32" ), "UTRegister" );
	*(FARPROC*)&pUTUnRegister = GetProcAddress( GetModuleHandleA( "KERNEL32" ), "UTUnRegister" );
	if( !pUTRegister || !pUTUnRegister )
	{
		MessageBoxA( 0, "Unable to load the 32 bit thunking DLL (KERNEL32.DLL).", "Error from MSS", 0 );
		return 0;
	}
	result = pUTRegister( instance, "MSS16.DLL", "WAIL16INIT", "WAIL16CALL", (LPVOID*)&MSS_thunk_entry, (FARPROC)thunk_callback, &version );
	if( result )
		MSS_thunked = 1;
	return result;
}

// FUNCTION: MSS32 0x21102000
void MSS_thunk_shutdown( HINSTANCE instance )
{
	if( MSS_thunked && --MSS_thunked == 0 )
		pUTUnRegister( instance );
}

/*-----------------------------------------------------------------------------
	Clocks.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21102020
U32 AILCALL AIL_ms_count( void )
{
	LARGE_INTEGER now;
	if( AIL_use_QPC )
	{
		QueryPerformanceCounter( &now );
		return (U32)( ( ( now.QuadPart - AIL_QPC_start.QuadPart ) * 1000 ) / AIL_QPC_frequency.QuadPart );
	}
	return timeGetTime();
}

// FUNCTION: MSS32 0x21102080
U32 AILCALL AIL_us_count( void )
{
	LARGE_INTEGER now;
	if( AIL_use_QPC )
	{
		QueryPerformanceCounter( &now );
		return (U32)( ( ( now.QuadPart - AIL_QPC_start.QuadPart ) * 1000000 ) / AIL_QPC_frequency.QuadPart );
	}
	return timeGetTime() * 1000;
}

/*-----------------------------------------------------------------------------
	The log.
-----------------------------------------------------------------------------*/

// Starts a line of the log: the time since AIL_startup for a top-level
// call, indentation for a nested one.
// FUNCTION: MSS32 0x211020f0
S32 AIL_trace_prefix( void )
{
	U32 t = AIL_ms_count() - AIL_start_time;
	if( AIL_indent == 1 )
		fprintf( AIL_debugfile, "[%.02d:%.02d:%.02d.%.03d] %s",
			(U16)( t / 3600000 ), (U16)( ( t / 60000 ) % 60 ), (U16)( ( t / 1000 ) % 60 ), (U16)( t % 1000 ),
			&AIL_indent_dots[33 - (U16)AIL_indent] );
	else
		fprintf( AIL_debugfile, "%s%s", AIL_indent_blanks, &AIL_indent_dots[33 - (U16)AIL_indent] );
	return 1;
}

// FUNCTION: MSS32 0x211021b0
S32 AILCALL AIL_MMX_available( void )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_MMX_available()\r\n" );
	}

	if( !AIL_get_preference( AIL_ENABLE_MMX_SUPPORT ) )
		result = 0;
	else
		result = MSS_detect_MMX();

	RESULT
	{
		outresint( result );
	}
	END;
	return result;
}

// FUNCTION: MSS32 0x21102250
void outresint( U32 value )
{
	fprintf( AIL_debugfile, "%s%s", AIL_indent_blanks, &AIL_indent_dots[33 - (U16)AIL_indent] );
	fprintf( AIL_debugfile, "Result = %d\r\n", value );
}

// Whether this is a timer callback, which is never logged.
// FUNCTION: MSS32 0x211022a0
S32 AIL_trace_background( void )
{
	if( MSS_thunked )
		return 0;
	return AIL_API_background();
}

// FUNCTION: MSS32 0x211022c0
void __cdecl AIL_debug_printf( char* fmt, ... )
{
	S32 i;

	for( i = 0; i < 2048; i++ )
	{
		AIL_debug_format[i] = fmt[i];
		if( !fmt[i] )
			break;
	}
	AIL_debug_format[2047] = 0;

	vsprintf( AIL_debug_output, AIL_debug_format, (va_list)( &fmt + 1 ) );
	OutputDebugStringA( AIL_debug_output );
}

/*-----------------------------------------------------------------------------
	Start-up and shut-down.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21102310
S32 AILCALL AIL_startup( void )
{
	char* date;

	if( AIL_started )
		return 0;
	AIL_started = 1;

	if( !MSS_thunked )
		DuplicateHandle( GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &MSS_main_thread, 0, FALSE, DUPLICATE_SAME_ACCESS );

	AIL_debug = 0;
	AIL_sys_debug = 0;

	GetProfileStringA( "MSS", "MSSDebug", "None", AIL_debug_filename, sizeof(AIL_debug_filename) );
	if( !AIL_strnicmp( AIL_debug_filename, "None", 4 ) )
	{
		if( MSS_thunked )
			MSS_call16( 7, 0 );
		else
			AIL_API_startup();
		return 1;
	}

	GetProfileStringA( "MSS", "MSSSysDebug", "0", AIL_sys_debug_setting, sizeof(AIL_sys_debug_setting) );
	if( AIL_strnicmp( AIL_sys_debug_setting, "0", 1 ) )
		AIL_sys_debug = 1;

	AIL_debugfile = fopen( AIL_debug_filename, "w+t" );
	if( !AIL_debugfile )
	{
		if( MSS_thunked )
			MSS_call16( 7, 0 );
		else
			AIL_API_startup();
		return 1;
	}

	time( &AIL_start_time_t );
	AIL_start_tm = localtime( &AIL_start_time_t );
	date = asctime( AIL_start_tm );
	strcpy( AIL_start_date, date );
	AIL_start_date[24] = 0;

	fprintf( AIL_debugfile,
		"-------------------------------------------------------------------------------\r\n"
		"Miles Sound System usage script generated by MSS V6.0d\r\n"
		"Start time: %s\r\n"
		"-------------------------------------------------------------------------------\r\n\r\n",
		AIL_start_date );

	IN_AIL;
	if( MSS_thunked )
		MSS_call16( 7, 0 );
	else
		AIL_API_startup();
	OUT_AIL;

	AIL_start_time = AIL_ms_count();
	AIL_debug = 1;
	AIL_indent = 1;
	AIL_trace_prefix();
	AIL_indent = 0;
	fprintf( AIL_debugfile, "AIL_startup()\r\n" );
	return 1;
}

// Calls a function of MSS16.DLL by its index, passing its arguments the way
// thunk_args says.
// FUNCTION: MSS32 0x21102530
U32 MSS_call16( U32 index, U32* argp )
{
	char*	kinds = thunk_args[index];
	U32		values[13];
	U32*	pointers[14];
	U8		n_values = 0;
	U8		n_pointers = 0;
	U32		h;
	S32		c;
	U32*	args = argp;	// walked from a copy of the parameter

	while( *kinds )
	{
		c = *kinds++;
		switch( c )
		{
			case 't':
			{
				h = *args++;
				if( h == 0 || h == 0xFFFFFFFF )
					values[n_values++] = h;
				else if( ((U32*)h)[-1] == 'WSSM' && ((U32*)h)[-4] == ((U32*)h)[-3] )
					values[n_values++] = ((U32*)h)[-4];
				else if( ((U32*)h)[-2] == 'WSSM' && ((U32*)h)[-5] == ((U32*)h)[-4] )
					values[n_values++] = ((U32*)h)[-5] + 4;
				else
				{
					MessageBoxA( 0, "Bad pointer passed to Miles Sound System for Win32s.", "Error from MSS", 0 );
					return 0;
				}
				break;
			}
			case 'p':
				pointers[n_pointers++] = &values[n_values];
				// fall through
			case 'd':
				values[n_values++] = *args++;
				break;
		}
	}
	pointers[n_pointers] = 0;

	return MSS_thunk_entry( n_values ? values : 0, index, n_pointers ? (LPVOID*)pointers : 0 );
}

// FUNCTION: MSS32 0x21102680
void AILCALL AIL_shutdown( void )
{
	if( AIL_started )
		AIL_started = 0;

	START
	{
		fprintf( AIL_debugfile, "AIL_shutdown()\r\n" );
	}

	IN_AIL;
	if( MSS_thunked )
		MSS_call16( 8, 0 );
	else
		AIL_API_shutdown();
	OUT_AIL;

	if( AIL_debug )
		fclose( AIL_debugfile );

	END;

	if( !MSS_thunked && MSS_main_thread )
	{
		CloseHandle( MSS_main_thread );
		MSS_main_thread = 0;
	}
}

// FUNCTION: MSS32 0x21102790
HWND AILCALL AIL_HWND( void )
{
	HWND result;

	START
	{
		fprintf( AIL_debugfile, "AIL_HWND()\r\n" );
	}

	result = AIL_API_HWND();

	RESULT
	{
		outreshex( (U32)result );
	}
	END;
	return result;
}

// FUNCTION: MSS32 0x21102820
void outreshex( U32 value )
{
	fprintf( AIL_debugfile, "%s%s", AIL_indent_blanks, &AIL_indent_dots[33 - (U16)AIL_indent] );
	fprintf( AIL_debugfile, "Result = 0x%X\r\n", value );
}

/*-----------------------------------------------------------------------------
	The API.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21102870
void* AILCALL AIL_mem_alloc_lock( U32 size )
{
	void* result;

	START
	{
		fprintf( AIL_debugfile, "AIL_mem_alloc_lock(%li)\r\n", size );
	}

	if( MSS_thunked )
		result = (void*)MSS_call16( 0x0, (U32*)&size );
	else
		result = AIL_API_mem_alloc_lock( size );

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21102920
void AILCALL AIL_mem_free_lock( void* ptr )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_mem_free_lock(0x%lX)\r\n", ptr );
	}

	if( MSS_thunked )
		MSS_call16( 0x1, (U32*)&ptr );
	else
		AIL_API_mem_free_lock( ptr );

	END;
}

// FUNCTION: MSS32 0x211029b0
S32 AILCALL AIL_set_preference( S32 p1, S32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_preference(%ld,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x9, (U32*)&p1 );
	else
		result = AIL_API_set_preference( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21102ab0
char* AILCALL AIL_last_error( void )
{
	char* result;

	START
	{
		fprintf( AIL_debugfile, "AIL_last_error()\r\n" );
	}

	if( MSS_thunked )
		result = (char*)MSS_call16( 0xb, 0 );
	else
		result = AIL_API_last_error(  );

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21102b60
void AILCALL AIL_set_error( const char* p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_error(%s)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0xa, (U32*)&p1 );
	else
		AIL_API_set_error( p1 );

	END;
}

// FUNCTION: MSS32 0x21102bf0
void AILCALL AIL_delay( S32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_delay(%ld)\r\n", p1 );
	}

	// p1 is in 60ths of a second.
	Sleep( p1 * 100 / 6 );

	END;
}

// FUNCTION: MSS32 0x21102c70
S32 AILCALL AIL_background( void )
{
	return AIL_trace_background();
}

// FUNCTION: MSS32 0x21102c80
HTIMER AILCALL AIL_register_timer( AILTIMERCB callback )
{
	HTIMER result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_timer(0x%lX)\r\n", callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HTIMER)MSS_call16( 0x64, (U32*)&callback );
	else
		result = AIL_API_register_timer( callback );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21102d80
S32 AILCALL AIL_set_timer_user( S32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_timer_user(%ld,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x67, (U32*)&p1 );
	else
		result = AIL_API_set_timer_user( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21102e80
void AILCALL AIL_set_timer_period( S32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_timer_period(%ld,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x61, (U32*)&p1 );
	else
		AIL_API_set_timer_period( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21102f50
void AILCALL AIL_set_timer_frequency( S32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_timer_frequency(%ld,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x62, (U32*)&p1 );
	else
		AIL_API_set_timer_frequency( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103020
void AILCALL AIL_set_timer_divisor( S32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_timer_divisor(%ld,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x63, (U32*)&p1 );
	else
		AIL_API_set_timer_divisor( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211030f0
void AILCALL AIL_start_timer( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_timer(%lu)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x65, (U32*)&p1 );
	else
		AIL_API_start_timer( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211031c0
void AILCALL AIL_start_all_timers( void )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_all_timers()\r\n" );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x66, 0 );
	else
		AIL_API_start_all_timers(  );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103280
void AILCALL AIL_stop_timer( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stop_timer(%lu)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x68, (U32*)&p1 );
	else
		AIL_API_stop_timer( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103350
void AILCALL AIL_stop_all_timers( void )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stop_all_timers()\r\n" );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x69, 0 );
	else
		AIL_API_stop_all_timers(  );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103410
void AILCALL AIL_release_timer_handle( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_timer_handle(%lu)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x6a, (U32*)&p1 );
	else
		AIL_API_release_timer_handle( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211034e0
void AILCALL AIL_release_all_timers( void )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_all_timers()\r\n" );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x6b, 0 );
	else
		AIL_API_release_all_timers(  );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211035a0
S32 AILCALL AIL_waveOutOpen( HDIGDRIVER* drvr, LPHWAVEOUT* lphWaveOut, S32 wDeviceID, LPPCMWAVEFORMAT lpFormat )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_waveOutOpen(0x%lX, 0x%lX, %d, 0x%lX)\r\n", drvr, lphWaveOut, wDeviceID, lpFormat );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xd, (U32*)&drvr );
	else
		result = AIL_API_waveOutOpen( drvr, lphWaveOut, wDeviceID, lpFormat );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211036b0
void AILCALL AIL_waveOutClose( HDIGDRIVER dig )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_waveOutClose(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xe, (U32*)&dig );
	else
		AIL_API_waveOutClose( dig );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103780
S32 AILCALL AIL_digital_handle_release( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_digital_handle_release(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xf, (U32*)&dig );
	else
		result = AIL_API_digital_handle_release( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103880
S32 AILCALL AIL_digital_handle_reacquire( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_digital_handle_reacquire(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x10, (U32*)&dig );
	else
		result = AIL_API_digital_handle_reacquire( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103980
U32 AILCALL AIL_open_input( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_input(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xbf, (U32*)&p1 );
	else
		result = AIL_API_open_input( p1 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103a80
void AILCALL AIL_close_input( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_input(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xc0, (U32*)&p1 );
	else
		AIL_API_close_input( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21103b50
U32 AILCALL AIL_input_info( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_input_info(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xc1, (U32*)&p1 );
	else
		result = AIL_API_input_info( p1 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103c50
S32 AILCALL AIL_set_input_state( U32 p1, S32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_input_state(0x%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xc2, (U32*)&p1 );
	else
		result = AIL_API_set_input_state( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103d50
S32 AILCALL AIL_digital_CPU_percent( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_digital_CPU_percent(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x11, (U32*)&dig );
	else
		result = AIL_API_digital_CPU_percent( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103e50
S32 AILCALL AIL_digital_latency( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_digital_latency(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x12, (U32*)&dig );
	else
		result = AIL_API_digital_latency( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21103f50
HSAMPLE AILCALL AIL_allocate_sample_handle( HDIGDRIVER dig )
{
	HSAMPLE result;

	START
	{
		fprintf( AIL_debugfile, "AIL_allocate_sample_handle(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HSAMPLE)MSS_call16( 0x14, (U32*)&dig );
	else
		result = AIL_API_allocate_sample_handle( dig );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104050
HSAMPLE AILCALL AIL_allocate_file_sample( HDIGDRIVER dig, const void* file_image, S32 block )
{
	HSAMPLE result;

	START
	{
		fprintf( AIL_debugfile, "AIL_allocate_file_sample(0x%lX,0x%lX,%ld)\r\n", dig, file_image, block );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HSAMPLE)MSS_call16( 0x15, (U32*)&dig );
	else
		result = AIL_API_allocate_file_sample( dig, file_image, block );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104160
void AILCALL AIL_release_sample_handle( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_sample_handle(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x16, (U32*)&S );
	else
		AIL_API_release_sample_handle( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104230
void AILCALL AIL_init_sample( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_init_sample(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x17, (U32*)&S );
	else
		AIL_API_init_sample( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104300
S32 AILCALL AIL_set_sample_file( HSAMPLE S, const void* file_image, S32 block )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_file(0x%lX,0x%lX,%ld)\r\n", S, file_image, block );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x18, (U32*)&S );
	else
		result = AIL_API_set_sample_file( S, file_image, block );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104410
S32 AILCALL AIL_set_named_sample_file( HSAMPLE S, const char* file_type_suffix, const void* file_image, S32 file_size, S32 block )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_named_sample_file(0x%lX,%s,0x%lX,%ld,%ld)\r\n", S, file_type_suffix, file_image, file_size, block );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x19, (U32*)&S );
	else
		result = AIL_API_set_named_sample_file( S, file_type_suffix, file_image, file_size, block );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104530
HPROVIDER AILCALL AIL_set_sample_processor( HSAMPLE S, S32 pipeline_stage, HPROVIDER provider )
{
	HPROVIDER result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_processor(0x%lX,%ld,0x%lX)\r\n", S, pipeline_stage, provider );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HPROVIDER)MSS_call16( 0x1a, (U32*)&S );
	else
		result = AIL_API_set_sample_processor( S, pipeline_stage, provider );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104640
HPROVIDER AILCALL AIL_set_digital_driver_processor( HDIGDRIVER dig, S32 pipeline_stage, HPROVIDER provider )
{
	HPROVIDER result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_digital_driver_processor(0x%lX,%ld,0x%lX)\r\n", dig, pipeline_stage, provider );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HPROVIDER)MSS_call16( 0x1b, (U32*)&dig );
	else
		result = AIL_API_set_digital_driver_processor( dig, pipeline_stage, provider );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21104750
void AILCALL AIL_set_sample_address( HSAMPLE S, const void* start, U32 len )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_address(0x%lX,0x%lX,%lu)\r\n", S, start, len );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x1c, (U32*)&S );
	else
		AIL_API_set_sample_address( S, start, len );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104830
void AILCALL AIL_set_sample_type( HSAMPLE S, S32 format, U32 flags )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_type(0x%lX,%ld,%lu)\r\n", S, format, flags );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x1d, (U32*)&S );
	else
		AIL_API_set_sample_type( S, format, flags );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104910
void AILCALL AIL_set_sample_adpcm_block_size( HSAMPLE S, U32 blocksize )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_adpcm_block_size(0x%lX,%lu)\r\n", S, blocksize );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xab, (U32*)&S );
	else
		AIL_API_set_sample_adpcm_block_size( S, blocksize );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211049e0
void AILCALL AIL_start_sample( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_sample(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x1e, (U32*)&S );
	else
		AIL_API_start_sample( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104ab0
void AILCALL AIL_stop_sample( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stop_sample(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x1f, (U32*)&S );
	else
		AIL_API_stop_sample( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104b80
void AILCALL AIL_resume_sample( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_resume_sample(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x20, (U32*)&S );
	else
		AIL_API_resume_sample( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104c50
void AILCALL AIL_end_sample( HSAMPLE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_end_sample(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x21, (U32*)&S );
	else
		AIL_API_end_sample( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104d20
void AILCALL AIL_set_sample_playback_rate( HSAMPLE S, S32 playback_rate )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_playback_rate(0x%lX,%ld)\r\n", S, playback_rate );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x22, (U32*)&S );
	else
		AIL_API_set_sample_playback_rate( S, playback_rate );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104df0
void AILCALL AIL_set_sample_volume( HSAMPLE S, S32 volume )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_volume(0x%lX,%ld)\r\n", S, volume );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x23, (U32*)&S );
	else
		AIL_API_set_sample_volume( S, volume );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104ec0
void AILCALL AIL_set_sample_pan( HSAMPLE S, S32 pan )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_pan(0x%lX,%ld)\r\n", S, pan );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x24, (U32*)&S );
	else
		AIL_API_set_sample_pan( S, pan );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21104f90
void AILCALL AIL_set_sample_loop_count( HSAMPLE S, S32 loop_count )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_loop_count(0x%lX,%ld)\r\n", S, loop_count );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x25, (U32*)&S );
	else
		AIL_API_set_sample_loop_count( S, loop_count );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105060
void AILCALL AIL_set_sample_loop_block( HSAMPLE S, S32 loop_start_offset, S32 loop_end_offset )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_loop_block(0x%lX,%ld,%ld)\r\n", S, loop_start_offset, loop_end_offset );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x26, (U32*)&S );
	else
		AIL_API_set_sample_loop_block( S, loop_start_offset, loop_end_offset );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105140
S32 AILCALL AIL_sample_status( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_status(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x27, (U32*)&S );
	else
		result = AIL_API_sample_status( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105240
S32 AILCALL AIL_sample_playback_rate( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_playback_rate(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x28, (U32*)&S );
	else
		result = AIL_API_sample_playback_rate( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105340
S32 AILCALL AIL_sample_volume( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_volume(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x29, (U32*)&S );
	else
		result = AIL_API_sample_volume( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105440
S32 AILCALL AIL_sample_pan( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_pan(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x2a, (U32*)&S );
	else
		result = AIL_API_sample_pan( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105540
S32 AILCALL AIL_sample_loop_count( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_loop_count(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x2b, (U32*)&S );
	else
		result = AIL_API_sample_loop_count( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105640
void AILCALL AIL_set_sample_reverb( HSAMPLE S, F32 reverb_level, F32 reverb_reflect_time, F32 reverb_decay_time )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_reverb(0x%X,%f,%f,%f)\r\n", S, reverb_level, reverb_reflect_time, reverb_decay_time );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x2d, (U32*)&S );
	else
		AIL_API_set_sample_reverb( S, reverb_level, reverb_reflect_time, reverb_decay_time );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105740
void AILCALL AIL_sample_reverb( HSAMPLE S, F32* reverb_level, F32* reverb_reflect_time, F32* reverb_decay_time )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_sample_reverb(0x%X,%X,%X,%X)\r\n", S, reverb_level, reverb_reflect_time, reverb_decay_time );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x2e, (U32*)&S );
	else
		AIL_API_sample_reverb( S, reverb_level, reverb_reflect_time, reverb_decay_time );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105820
void AILCALL AIL_set_digital_master_volume( HDIGDRIVER dig, S32 master_volume )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_digital_master_volume(0x%X,%d)\r\n", dig, master_volume );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x2c, (U32*)&dig );
	else
		AIL_API_set_digital_master_volume( dig, master_volume );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211058f0
S32 AILCALL AIL_digital_master_volume( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_digital_master_volume(0x%X)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x2f, (U32*)&dig );
	else
		result = AIL_API_digital_master_volume( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211059f0
S32 AILCALL AIL_minimum_sample_buffer_size( HDIGDRIVER dig, S32 playback_rate, S32 format )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_minimum_sample_buffer_size(0x%lX,%ld,%ld)\r\n", dig, playback_rate, format );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x30, (U32*)&dig );
	else
		result = AIL_API_minimum_sample_buffer_size( dig, playback_rate, format );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105b00
S32 AILCALL AIL_sample_buffer_ready( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_buffer_ready(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x31, (U32*)&S );
	else
		result = AIL_API_sample_buffer_ready( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105c00
void AILCALL AIL_load_sample_buffer( HSAMPLE S, U32 buff_num, const void* buffer, U32 len )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_load_sample_buffer(0x%lX,%ld,0x%lX,%lu)\r\n", S, buff_num, buffer, len );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x32, (U32*)&S );
	else
		AIL_API_load_sample_buffer( S, buff_num, buffer, len );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105ce0
S32 AILCALL AIL_sample_buffer_info( HSAMPLE S, U32* pos0, U32* len0, U32* pos1, U32* len1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_buffer_info(0x%lX,0x%lX,0x%lX,0x%lX,0x%lX)\r\n", S, pos0, len0, pos1, len1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x33, (U32*)&S );
	else
		result = AIL_API_sample_buffer_info( S, pos0, len0, pos1, len1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105e00
S32 AILCALL AIL_sample_granularity( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_granularity(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xad, (U32*)&S );
	else
		result = AIL_API_sample_granularity( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21105f00
void AILCALL AIL_set_sample_position( HSAMPLE S, U32 pos )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_position(0x%lX,%lu)\r\n", S, pos );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x34, (U32*)&S );
	else
		AIL_API_set_sample_position( S, pos );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21105fd0
S32 AILCALL AIL_sample_position( HSAMPLE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_position(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x35, (U32*)&S );
	else
		result = AIL_API_sample_position( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211060d0
AILSAMPLECB AILCALL AIL_register_SOB_callback( HSAMPLE S, AILSAMPLECB SOB )
{
	AILSAMPLECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_SOB_callback(0x%lX,0x%lX)\r\n", S, SOB );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILSAMPLECB)MSS_call16( 0x5d, (U32*)&S );
	else
		result = AIL_API_register_SOB_callback( S, SOB );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211061d0
AILSAMPLECB AILCALL AIL_register_EOB_callback( HSAMPLE S, AILSAMPLECB EOB )
{
	AILSAMPLECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_EOB_callback(0x%lX,0x%lX)\r\n", S, EOB );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILSAMPLECB)MSS_call16( 0x5e, (U32*)&S );
	else
		result = AIL_API_register_EOB_callback( S, EOB );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211062d0
AILSAMPLECB AILCALL AIL_register_EOS_callback( HSAMPLE S, AILSAMPLECB EOS )
{
	AILSAMPLECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_EOS_callback(0x%lX,0x%lX)\r\n", S, EOS );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILSAMPLECB)MSS_call16( 0x5f, (U32*)&S );
	else
		result = AIL_API_register_EOS_callback( S, EOS );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211063d0
AILSAMPLECB AILCALL AIL_register_EOF_callback( HSAMPLE S, AILSAMPLECB EOFILE )
{
	AILSAMPLECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_EOF_callback(0x%lX,0x%lX)\r\n", S, EOFILE );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILSAMPLECB)MSS_call16( 0x60, (U32*)&S );
	else
		result = AIL_API_register_EOF_callback( S, EOFILE );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211064d0
void AILCALL AIL_set_sample_user_data( HSAMPLE S, U32 index, S32 value )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_user_data(0x%lX,%ld,%ld)\r\n", S, index, value );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x36, (U32*)&S );
	else
		AIL_API_set_sample_user_data( S, index, value );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211065b0
S32 AILCALL AIL_sample_user_data( HSAMPLE S, U32 index )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sample_user_data(0x%lX,%lu)\r\n", S, index );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x37, (U32*)&S );
	else
		result = AIL_API_sample_user_data( S, index );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211066b0
S32 AILCALL AIL_active_sample_count( HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_active_sample_count(0x%lX)\r\n", dig );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x38, (U32*)&dig );
	else
		result = AIL_API_active_sample_count( dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211067b0
void AILCALL AIL_digital_configuration( HDIGDRIVER dig, S32* rate, S32* format, char* string )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_digital_configuration(0x%lX,0x%lX,0x%lX,0xlX)\r\n", dig, rate, format, string );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x39, (U32*)&dig );
	else
		AIL_API_digital_configuration( dig, rate, format, string );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21106890
void AILCALL AIL_get_DirectSound_info( HSAMPLE S, AILLPDIRECTSOUND* lplpDS, AILLPDIRECTSOUNDBUFFER* lplpDSB )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_get_DirectSound_info(0x%lX,0x%lX,0x%lX)\r\n", S, lplpDS, lplpDSB );
	}

	IN_AIL;

	if( !AIL_preference[DIG_USE_WAVEOUT] )
		AIL_API_get_DirectSound_info( S, lplpDS, lplpDSB );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21106960
S32 AILCALL AIL_set_DirectSound_HWND( HDIGDRIVER dig, HWND wnd )
{
	S32 result = 0;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_DirectSound_HWND(0x%lX, 0x%lX)\r\n", dig, wnd );
	}

	IN_AIL;

	// Only DirectSound output has a window to attach to.
	if( !AIL_preference[DIG_USE_WAVEOUT] )
		result = AIL_API_set_DirectSound_HWND( dig, wnd );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21106a50
U32 AILCALL AIL_midiOutOpen( HMDIDRIVER* drvr, LPHMIDIOUT* lphMidiOut, S32 dwDeviceID )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_midiOutOpen(0x%lX, 0x%lX, %d)\r\n", drvr, lphMidiOut, dwDeviceID );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x3a, (U32*)&drvr );
	else
		result = AIL_API_midiOutOpen( drvr, lphMidiOut, dwDeviceID );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21106b60
void AILCALL AIL_midiOutClose( HMDIDRIVER mdi )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_midiOutClose(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x3b, (U32*)&mdi );
	else
		AIL_API_midiOutClose( mdi );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21106c30
S32 AILCALL AIL_MIDI_handle_release( HMDIDRIVER mdi )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_MIDI_handle_release(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x3c, (U32*)&mdi );
	else
		result = AIL_API_MIDI_handle_release( mdi );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21106d30
U32 AILCALL AIL_MIDI_handle_reacquire( HMDIDRIVER mdi )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_MIDI_handle_reacquire(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x3d, (U32*)&mdi );
	else
		result = AIL_API_MIDI_handle_reacquire( mdi );

	OUT_AIL;

	RESULT
	{
		OUTRES( "Result = %lu\r\n", result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21106e60
HSEQUENCE AILCALL AIL_allocate_sequence_handle( HMDIDRIVER mdi )
{
	HSEQUENCE result;

	START
	{
		fprintf( AIL_debugfile, "AIL_allocate_sequence_handle(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (HSEQUENCE)MSS_call16( 0x3e, (U32*)&mdi );
	else
		result = AIL_API_allocate_sequence_handle( mdi );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21106f60
void AILCALL AIL_release_sequence_handle( HSEQUENCE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_sequence_handle(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x3f, (U32*)&S );
	else
		AIL_API_release_sequence_handle( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107030
S32 AILCALL AIL_init_sequence( HSEQUENCE S, const void* start, S32 sequence_num )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_init_sequence(0x%lX,0x%lX,%ld)\r\n", S, start, sequence_num );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x40, (U32*)&S );
	else
		result = AIL_API_init_sequence( S, start, sequence_num );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107140
void AILCALL AIL_start_sequence( HSEQUENCE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_sequence(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x41, (U32*)&S );
	else
		AIL_API_start_sequence( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107210
void AILCALL AIL_stop_sequence( HSEQUENCE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stop_sequence(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x42, (U32*)&S );
	else
		AIL_API_stop_sequence( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211072e0
void AILCALL AIL_resume_sequence( HSEQUENCE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_resume_sequence(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x43, (U32*)&S );
	else
		AIL_API_resume_sequence( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211073b0
void AILCALL AIL_end_sequence( HSEQUENCE S )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_end_sequence(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x44, (U32*)&S );
	else
		AIL_API_end_sequence( S );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107480
void AILCALL AIL_set_sequence_tempo( HSEQUENCE S, S32 tempo, S32 milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sequence_tempo(0x%lX,%ld,%ld)\r\n", S, tempo, milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x45, (U32*)&S );
	else
		AIL_API_set_sequence_tempo( S, tempo, milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107560
void AILCALL AIL_set_sequence_volume( HSEQUENCE S, S32 volume, S32 milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sequence_volume(0x%lX,%ld,%ld)\r\n", S, volume, milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x46, (U32*)&S );
	else
		AIL_API_set_sequence_volume( S, volume, milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107640
void AILCALL AIL_set_sequence_loop_count( HSEQUENCE S, S32 loop_count )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sequence_loop_count(0x%lX,%ld)\r\n", S, loop_count );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x47, (U32*)&S );
	else
		AIL_API_set_sequence_loop_count( S, loop_count );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107710
S32 AILCALL AIL_sequence_status( HSEQUENCE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_status(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x48, (U32*)&S );
	else
		result = AIL_API_sequence_status( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107810
S32 AILCALL AIL_sequence_tempo( HSEQUENCE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_tempo(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x49, (U32*)&S );
	else
		result = AIL_API_sequence_tempo( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107910
S32 AILCALL AIL_sequence_volume( HSEQUENCE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_volume(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x4a, (U32*)&S );
	else
		result = AIL_API_sequence_volume( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107a10
S32 AILCALL AIL_sequence_loop_count( HSEQUENCE S )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_loop_count(0x%lX)\r\n", S );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x4b, (U32*)&S );
	else
		result = AIL_API_sequence_loop_count( S );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107b10
void AILCALL AIL_set_XMIDI_master_volume( HMDIDRIVER mdi, S32 master_volume )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_XMIDI_master_volume(0x%X,%d)\r\n", mdi, master_volume );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x4c, (U32*)&mdi );
	else
		AIL_API_set_XMIDI_master_volume( mdi, master_volume );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21107be0
S32 AILCALL AIL_XMIDI_master_volume( HMDIDRIVER mdi )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_XMIDI_master_volume(0x%X)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x4d, (U32*)&mdi );
	else
		result = AIL_API_XMIDI_master_volume( mdi );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107ce0
S32 AILCALL AIL_active_sequence_count( HMDIDRIVER mdi )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_active_sequence_count(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x4e, (U32*)&mdi );
	else
		result = AIL_API_active_sequence_count( mdi );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107de0
S32 AILCALL AIL_controller_value( HSEQUENCE S, S32 channel, S32 controller_num )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_controller_value(0x%lX,%ld,%ld)\r\n", S, channel, controller_num );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x4f, (U32*)&S );
	else
		result = AIL_API_controller_value( S, channel, controller_num );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107ef0
S32 AILCALL AIL_channel_notes( HSEQUENCE S, S32 channel )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_channel_notes(0x%lX,%ld)\r\n", S, channel );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x50, (U32*)&S );
	else
		result = AIL_API_channel_notes( S, channel );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21107ff0
void AILCALL AIL_sequence_position( HSEQUENCE S, S32* beat, S32* measure )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_position(0x%lX,0x%lX,0x%lX)\r\n", S, beat, measure );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x51, (U32*)&S );
	else
		AIL_API_sequence_position( S, beat, measure );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211080d0
void AILCALL AIL_branch_index( HSEQUENCE S, U32 marker )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_branch_index(0x%lX,%lu)\r\n", S, marker );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x52, (U32*)&S );
	else
		AIL_API_branch_index( S, marker );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211081a0
AILPREFIXCB AILCALL AIL_register_prefix_callback( HSEQUENCE S, AILPREFIXCB callback )
{
	AILPREFIXCB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_prefix_callback(0x%lX,0x%lX)\r\n", S, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILPREFIXCB)MSS_call16( 0x6d, (U32*)&S );
	else
		result = AIL_API_register_prefix_callback( S, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211082a0
AILTRIGGERCB AILCALL AIL_register_trigger_callback( HSEQUENCE S, AILTRIGGERCB callback )
{
	AILTRIGGERCB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_trigger_callback(0x%lX,0x%lX)\r\n", S, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILTRIGGERCB)MSS_call16( 0x6e, (U32*)&S );
	else
		result = AIL_API_register_trigger_callback( S, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211083a0
AILSEQUENCECB AILCALL AIL_register_sequence_callback( HSEQUENCE S, AILSEQUENCECB callback )
{
	AILSEQUENCECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_sequence_callback(0x%lX,0x%lX)\r\n", S, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILSEQUENCECB)MSS_call16( 0x6f, (U32*)&S );
	else
		result = AIL_API_register_sequence_callback( S, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211084a0
AILBEATCB AILCALL AIL_register_beat_callback( HSEQUENCE S, AILBEATCB callback )
{
	AILBEATCB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_beat_callback(0x%lX,0x%lX)\r\n", S, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILBEATCB)MSS_call16( 0x70, (U32*)&S );
	else
		result = AIL_API_register_beat_callback( S, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211085a0
AILEVENTCB AILCALL AIL_register_event_callback( HMDIDRIVER mdi, AILEVENTCB callback )
{
	AILEVENTCB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_event_callback(0x%lX,0x%lX)\r\n", mdi, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILEVENTCB)MSS_call16( 0x71, (U32*)&mdi );
	else
		result = AIL_API_register_event_callback( mdi, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211086a0
AILTIMBRECB AILCALL AIL_register_timbre_callback( HMDIDRIVER mdi, AILTIMBRECB callback )
{
	AILTIMBRECB result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_timbre_callback(0x%lX,0x%lX)\r\n", mdi, callback );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (AILTIMBRECB)MSS_call16( 0x72, (U32*)&mdi );
	else
		result = AIL_API_register_timbre_callback( mdi, callback );

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211087a0
void AILCALL AIL_set_sequence_user_data( HSEQUENCE S, U32 index, S32 value )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sequence_user_data(0x%lX,%ld,%ld)\r\n", S, index, value );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x53, (U32*)&S );
	else
		AIL_API_set_sequence_user_data( S, index, value );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108880
S32 AILCALL AIL_sequence_user_data( HSEQUENCE S, U32 index )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_user_data(0x%lX,%lu)\r\n", S, index );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x54, (U32*)&S );
	else
		result = AIL_API_sequence_user_data( S, index );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21108980
void AILCALL AIL_register_ICA_array( HSEQUENCE S, U8* array )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_register_ICA_array(0x%lX,0x%lX)\r\n", S, array );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x6c, (U32*)&S );
	else
		AIL_API_register_ICA_array( S, array );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108a50
S32 AILCALL AIL_lock_channel( HMDIDRIVER mdi )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_lock_channel(0x%lX)\r\n", mdi );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x55, (U32*)&mdi );
	else
		result = AIL_API_lock_channel( mdi );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21108b50
void AILCALL AIL_release_channel( HMDIDRIVER mdi, S32 channel )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_channel(0x%lX,%ld)\r\n", mdi, channel );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x56, (U32*)&mdi );
	else
		AIL_API_release_channel( mdi, channel );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108c20
void AILCALL AIL_map_sequence_channel( HSEQUENCE S, S32 seq_channel, S32 new_channel )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_map_sequence_channel(0x%lX,%ld,%ld)\r\n", S, seq_channel, new_channel );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x57, (U32*)&S );
	else
		AIL_API_map_sequence_channel( S, seq_channel, new_channel );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108d00
S32 AILCALL AIL_true_sequence_channel( HSEQUENCE S, S32 seq_channel )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_true_sequence_channel(0x%lX,%ld)\r\n", S, seq_channel );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x58, (U32*)&S );
	else
		result = AIL_API_true_sequence_channel( S, seq_channel );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21108e00
void AILCALL AIL_send_channel_voice_message( HMDIDRIVER mdi, HSEQUENCE S, S32 status, S32 data_1, S32 data_2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_send_channel_voice_message(0x%lX,0x%lX,0x%lX,0x%lX,0x%lX)\r\n", mdi, S, status, data_1, data_2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x59, (U32*)&mdi );
	else
		AIL_API_send_channel_voice_message( mdi, S, status, data_1, data_2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108ef0
void AILCALL AIL_send_sysex_message( HMDIDRIVER mdi, const void* buffer )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_send_sysex_message(0x%lX,0x%lX)\r\n", mdi, buffer );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x5a, (U32*)&mdi );
	else
		AIL_API_send_sysex_message( mdi, buffer );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21108fc0
U32 AILCALL AIL_create_wave_synthesizer( U32 p1, U32 p2, U32 p3, S32 p4 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_create_wave_synthesizer(0x%lX,0x%lX,0x%lX,%ld)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x5b, (U32*)&p1 );
	else
		result = AIL_API_create_wave_synthesizer( p1, p2, p3, p4 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211090d0
void AILCALL AIL_destroy_wave_synthesizer( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_destroy_wave_synthesizer(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x5c, (U32*)&p1 );
	else
		AIL_API_destroy_wave_synthesizer( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211091a0
S32 AILCALL AIL_file_error( void )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_file_error()\r\n" );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x2, 0 );
	else
		result = AIL_API_file_error(  );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109250
S32 AILCALL AIL_file_size( const char* filename )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_file_size(%s)\r\n", filename );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x3, (U32*)&filename );
	else
		result = AIL_API_file_size( filename );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109310
void* AILCALL AIL_file_read( const char* filename, void* dest )
{
	void* result;

	START
	{
		fprintf( AIL_debugfile, "AIL_file_read(%s,0x%lX)\r\n", filename, dest );
	}

	if( MSS_thunked )
		result = (void*)MSS_call16( 0x4, (U32*)&filename );
	else
		result = AIL_API_file_read( filename, dest );

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211093d0
S32 AILCALL AIL_file_write( const char* filename, const void* buf, U32 len )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_file_write(%s,0x%lX,%ld)\r\n", filename, buf, len );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x5, (U32*)&filename );
	else
		result = AIL_API_file_write( filename, buf, len );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109490
S32 AILCALL AIL_WAV_file_write( const char* filename, const void* buf, U32 len, S32 rate, S32 format )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_WAV_file_write(%s,0x%lX,%ld,%ld,%ld)\r\n", filename, buf, len, rate, format );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x6, (U32*)&filename );
	else
		result = AIL_API_WAV_file_write( filename, buf, len, rate, format );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109560
void AILCALL AIL_serve( void )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_serve()\r\n" );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x13, 0 );
	else
		AIL_API_serve(  );

	OUT_AIL;

	// Give the service threads a turn.
	Sleep( 1 );

	END;
}

// FUNCTION: MSS32 0x21109620
U32 AILCALL AIL_redbook_open( S32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_open(%ld)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x73, (U32*)&p1 );
	else
		result = AIL_API_redbook_open( p1 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211096e0
U32 AILCALL AIL_redbook_open_drive( S32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_open_drive(%c:)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xac, (U32*)&p1 );
	else
		result = AIL_API_redbook_open_drive( p1 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211097a0
void AILCALL AIL_redbook_close( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_close(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0x74, (U32*)&p1 );
	else
		AIL_API_redbook_close( p1 );

	END;
}

// FUNCTION: MSS32 0x21109830
void AILCALL AIL_redbook_eject( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_eject(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0x75, (U32*)&p1 );
	else
		AIL_API_redbook_eject( p1 );

	END;
}

// FUNCTION: MSS32 0x211098c0
void AILCALL AIL_redbook_retract( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_retract(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0x76, (U32*)&p1 );
	else
		AIL_API_redbook_retract( p1 );

	END;
}

// FUNCTION: MSS32 0x21109950
S32 AILCALL AIL_redbook_status( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_status(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x77, (U32*)&p1 );
	else
		result = AIL_API_redbook_status( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109a10
U32 AILCALL AIL_redbook_tracks( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_tracks(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x78, (U32*)&p1 );
	else
		result = AIL_API_redbook_tracks( p1 );

	RESULT
	{
		OUTRES( "Result = %ld\r\n", result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109b00
S32 AILCALL AIL_redbook_track( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_track(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x79, (U32*)&p1 );
	else
		result = AIL_API_redbook_track( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109bc0
void AILCALL AIL_redbook_track_info( U32 p1, S32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_track_info(0x%lX, %ld, 0x%lX, 0x%lX)\r\n", p1, p2, p3, p4 );
	}

	if( MSS_thunked )
		MSS_call16( 0x7a, (U32*)&p1 );
	else
		AIL_API_redbook_track_info( p1, p2, p3, p4 );

	END;
}

// FUNCTION: MSS32 0x21109c60
S32 AILCALL AIL_redbook_id( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_id(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x7b, (U32*)&p1 );
	else
		result = AIL_API_redbook_id( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109d20
S32 AILCALL AIL_redbook_position( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_position(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x7c, (U32*)&p1 );
	else
		result = AIL_API_redbook_position( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109de0
S32 AILCALL AIL_redbook_play( U32 p1, S32 p2, S32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_play(0x%lX, %ld, %ld)\r\n", p1, p2, p3 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x7d, (U32*)&p1 );
	else
		result = AIL_API_redbook_play( p1, p2, p3 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109ea0
S32 AILCALL AIL_redbook_stop( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_stop(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x7e, (U32*)&p1 );
	else
		result = AIL_API_redbook_stop( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21109f60
S32 AILCALL AIL_redbook_pause( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_pause(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x7f, (U32*)&p1 );
	else
		result = AIL_API_redbook_pause( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a020
S32 AILCALL AIL_redbook_resume( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_resume(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x80, (U32*)&p1 );
	else
		result = AIL_API_redbook_resume( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a0e0
S32 AILCALL AIL_redbook_volume( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_volume(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x81, (U32*)&p1 );
	else
		result = AIL_API_redbook_volume( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a1a0
S32 AILCALL AIL_redbook_set_volume( U32 p1, S32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_redbook_set_volume(0x%lX,%ld)\r\n", p1, p2 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x82, (U32*)&p1 );
	else
		result = AIL_API_redbook_set_volume( p1, p2 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a260
S32 AILCALL AIL_quick_startup( S32 p1, S32 p2, S32 p3, S32 p4, S32 p5 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_startup(%ld, %ld, %ld, %ld, %ld )\r\n", p1, p2, p3, p4, p5 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x83, (U32*)&p1 );
	else
		result = AIL_API_quick_startup( p1, p2, p3, p4, p5 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a330
void AILCALL AIL_quick_shutdown( void )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_shutdown()\r\n" );
	}

	if( MSS_thunked )
		MSS_call16( 0x84, 0 );
	else
		AIL_API_quick_shutdown(  );

	END;
}

// FUNCTION: MSS32 0x2110a3b0
void AILCALL AIL_quick_handles( U32 p1, U32 p2, U32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_handles( 0x%lX, 0x%lX , 0x%lX )\r\n", p1, p2, p3 );
	}

	if( MSS_thunked )
		MSS_call16( 0x85, (U32*)&p1 );
	else
		AIL_API_quick_handles( p1, p2, p3 );

	END;
}

// FUNCTION: MSS32 0x2110a450
U32 AILCALL AIL_quick_load( const char* p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_load(%s)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x86, (U32*)&p1 );
	else
		result = AIL_API_quick_load( p1 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a510
U32 AILCALL AIL_quick_load_mem( U32 p1, U32 p2 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_load_mem(0x%lX,%lu)\r\n", p1, p2 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x87, (U32*)&p1 );
	else
		result = AIL_API_quick_load_mem( p1, p2 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a5d0
U32 AILCALL AIL_quick_copy( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_copy(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x88, (U32*)&p1 );
	else
		result = AIL_API_quick_copy( p1 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a690
void AILCALL AIL_quick_unload( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_unload(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0x89, (U32*)&p1 );
	else
		AIL_API_quick_unload( p1 );

	END;
}

// FUNCTION: MSS32 0x2110a720
S32 AILCALL AIL_quick_play( U32 p1, S32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_play(0x%lX, %ld)\r\n", p1, p2 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x8a, (U32*)&p1 );
	else
		result = AIL_API_quick_play( p1, p2 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a7e0
void AILCALL AIL_quick_halt( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_halt(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		MSS_call16( 0x8b, (U32*)&p1 );
	else
		AIL_API_quick_halt( p1 );

	END;
}

// FUNCTION: MSS32 0x2110a870
S32 AILCALL AIL_quick_status( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_status(0x%lX)\r\n", p1 );
	}

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x8d, (U32*)&p1 );
	else
		result = AIL_API_quick_status( p1 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a930
U32 AILCALL AIL_quick_load_and_play( const char* p1, S32 p2, S32 p3 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_load_and_play(%s, %ld, %ld)\r\n", p1, p2, p3 );
	}

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x8c, (U32*)&p1 );
	else
		result = AIL_API_quick_load_and_play( p1, p2, p3 );

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110a9f0
void AILCALL AIL_quick_set_speed( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_set_speed(0x%lX, %ld)\r\n", p1, p2 );
	}

	if( MSS_thunked )
		MSS_call16( 0x8e, (U32*)&p1 );
	else
		AIL_API_quick_set_speed( p1, p2 );

	END;
}

// FUNCTION: MSS32 0x2110aa80
void AILCALL AIL_quick_set_volume( U32 p1, S32 p2, S32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_set_volume(0x%lX, %ld, %ld)\r\n", p1, p2, p3 );
	}

	if( MSS_thunked )
		MSS_call16( 0x8f, (U32*)&p1 );
	else
		AIL_API_quick_set_volume( p1, p2, p3 );

	END;
}

// FUNCTION: MSS32 0x2110ab20
void AILCALL AIL_quick_set_reverb( U32 p1, F32 p2, F32 p3, F32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_set_reverb(0x%lX, %f, %f, %f)\r\n", p1, p2, p3, p4 );
	}

	if( MSS_thunked )
		MSS_call16( 0x90, (U32*)&p1 );
	else
		AIL_API_quick_set_reverb( p1, p2, p3, p4 );

	END;
}

// FUNCTION: MSS32 0x2110abe0
U32 AILCALL AIL_open_stream( U32 p1, const char* p2, S32 p3 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_stream(0x%lX, %s, %ld, %ld)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0x95, (U32*)&p1 );
	else
		result = AIL_API_open_stream( p1, p2, p3 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110acf0
void AILCALL AIL_close_stream( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_stream(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x96, (U32*)&p1 );
	else
		AIL_API_close_stream( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110adc0
S32 AILCALL AIL_service_stream( HSTREAM stream, S32 fillup )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_service_stream(0x%lX, %ld)\r\n", stream, fillup );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x97, (U32*)&stream );
	else
		result = AIL_API_service_stream( stream, fillup );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110aec0
void AILCALL AIL_start_stream( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_stream(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x98, (U32*)&p1 );
	else
		AIL_API_start_stream( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110af90
void AILCALL AIL_pause_stream( HSTREAM stream, S32 onoff )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_pause_stream(0x%lX, %ld)\r\n", stream, onoff );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x99, (U32*)&stream );
	else
		AIL_API_pause_stream( stream, onoff );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b060
void AILCALL AIL_set_stream_volume( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_volume(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x9a, (U32*)&p1 );
	else
		AIL_API_set_stream_volume( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b130
void AILCALL AIL_set_stream_pan( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_pan(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x9b, (U32*)&p1 );
	else
		AIL_API_set_stream_pan( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b200
S32 AILCALL AIL_stream_volume( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_volume(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x9c, (U32*)&p1 );
	else
		result = AIL_API_stream_volume( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110b300
S32 AILCALL AIL_stream_pan( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_pan(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x9d, (U32*)&p1 );
	else
		result = AIL_API_stream_pan( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110b400
void AILCALL AIL_set_stream_playback_rate( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_playback_rate(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x9e, (U32*)&p1 );
	else
		AIL_API_set_stream_playback_rate( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b4d0
S32 AILCALL AIL_stream_playback_rate( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_playback_rate(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x9f, (U32*)&p1 );
	else
		result = AIL_API_stream_playback_rate( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110b5d0
S32 AILCALL AIL_stream_loop_count( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_loop_count(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xa1, (U32*)&p1 );
	else
		result = AIL_API_stream_loop_count( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110b6d0
void AILCALL AIL_set_stream_loop_block( U32 p1, S32 p2, S32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_loop_block(0x%lX,%ld,%ld)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa2, (U32*)&p1 );
	else
		AIL_API_set_stream_loop_block( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b7b0
void AILCALL AIL_set_stream_loop_count( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_loop_count(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa0, (U32*)&p1 );
	else
		AIL_API_set_stream_loop_count( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110b880
S32 AILCALL AIL_stream_status( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_status(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xa3, (U32*)&p1 );
	else
		result = AIL_API_stream_status( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110b980
void AILCALL AIL_set_stream_position( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_position(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa4, (U32*)&p1 );
	else
		AIL_API_set_stream_position( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ba50
S32 AILCALL AIL_stream_position( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_position(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xa5, (U32*)&p1 );
	else
		result = AIL_API_stream_position( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110bb50
void AILCALL AIL_stream_info( U32 p1, U32 p2, U32 p3, U32 p4, U32 p5 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_info(0x%lX, 0x%lX, 0x%lX, 0x%lX, 0x%lX)\r\n", p1, p2, p3, p4, p5 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa6, (U32*)&p1 );
	else
		AIL_API_stream_info( p1, p2, p3, p4, p5 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110bc40
S32 AILCALL AIL_register_stream_callback( U32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_stream_callback(0x%lX, 0x%lX)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xa7, (U32*)&p1 );
	else
		result = AIL_API_register_stream_callback( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110bd40
void AILCALL AIL_auto_service_stream( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_auto_service_stream(0x%lX, %ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa8, (U32*)&p1 );
	else
		AIL_API_auto_service_stream( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110be10
void AILCALL AIL_set_stream_user_data( U32 p1, S32 p2, S32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_user_data(0x%lX,%ld,%ld)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xa9, (U32*)&p1 );
	else
		AIL_API_set_stream_user_data( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110bef0
S32 AILCALL AIL_stream_user_data( U32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_stream_user_data(0x%lX,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0xaa, (U32*)&p1 );
	else
		result = AIL_API_stream_user_data( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110bff0
void AILCALL AIL_set_stream_reverb( U32 p1, F32 p2, F32 p3, F32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_reverb(0x%X,%f,%f,%f)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xbd, (U32*)&p1 );
	else
		AIL_API_set_stream_reverb( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c0f0
void AILCALL AIL_stream_reverb( U32 p1, U32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stream_reverb(0x%X,%X,%X,%X)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xbe, (U32*)&p1 );
	else
		AIL_API_stream_reverb( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c1d0
U32 AILCALL AIL_DLS_open( U32 p1, U32 p2, const char* p3, U32 p4, U32 p5, U32 p6, U32 p7 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_open(0x%lX,0x%lX,%s,0x%lX,%lu,%lu,%lu)\r\n", p1, p2, p3, p4, p5, p6, p7 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xae, (U32*)&p1 );
	else
		result = AIL_API_DLS_open( p1, p2, p3, p4, p5, p6, p7 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110c300
void AILCALL AIL_DLS_close( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_close(0x%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xaf, (U32*)&p1 );
	else
		AIL_API_DLS_close( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c3d0
U32 AILCALL AIL_DLS_load_file( U32 p1, const char* p2, U32 p3 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_load_file(0x%lX,%s,%lu)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xb0, (U32*)&p1 );
	else
		result = AIL_API_DLS_load_file( p1, p2, p3 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110c4e0
U32 AILCALL AIL_DLS_load_memory( U32 p1, U32 p2, U32 p3 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_load_memory(0x%lX,0x%lX,%lu)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (U32)MSS_call16( 0xb1, (U32*)&p1 );
	else
		result = AIL_API_DLS_load_memory( p1, p2, p3 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110c5f0
void AILCALL AIL_DLS_unload( U32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_unload(0x%lX,0x%lX)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb2, (U32*)&p1 );
	else
		AIL_API_DLS_unload( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c6c0
void AILCALL AIL_DLS_compact( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_compact(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb3, (U32*)&p1 );
	else
		AIL_API_DLS_compact( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c790
void AILCALL AIL_DLS_set_reverb( U32 p1, F32 p2, F32 p3, F32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_set_reverb(0x%lX, %f, %f, %f)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb4, (U32*)&p1 );
	else
		AIL_API_DLS_set_reverb( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c890
void AILCALL AIL_DLS_get_reverb( U32 p1, U32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_get_reverb(0x%lX, 0x%lX, 0x%lX, 0x%lX)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb5, (U32*)&p1 );
	else
		AIL_API_DLS_get_reverb( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110c970
void AILCALL AIL_DLS_get_info( U32 p1, U32 p2, U32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_get_info(0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb6, (U32*)&p1 );
	else
		AIL_API_DLS_get_info( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ca50
void AILCALL AIL_set_sequence_ms_position( HSEQUENCE S, S32 milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sequence_ms_position(0x%lX,0x%lu)\r\n", S, milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb9, (U32*)&S );
	else
		AIL_API_set_sequence_ms_position( S, milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110cb20
void AILCALL AIL_sequence_ms_position( HSEQUENCE S, S32* total_milliseconds, S32* current_milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_sequence_ms_position(0x%lX,0x%lX,0x%lX)\r\n", S, total_milliseconds, current_milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xba, (U32*)&S );
	else
		AIL_API_sequence_ms_position( S, total_milliseconds, current_milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110cc00
void AILCALL AIL_sample_ms_position( HSAMPLE S, S32* total_milliseconds, S32* current_milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_sample_ms_position(0x%lX,0x%lX,0x%lX)\r\n", S, total_milliseconds, current_milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb8, (U32*)&S );
	else
		AIL_API_sample_ms_position( S, total_milliseconds, current_milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110cce0
void AILCALL AIL_set_sample_ms_position( HSAMPLE S, S32 milliseconds )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_sample_ms_position(0x%lX,0x%lu)\r\n", S, milliseconds );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xb7, (U32*)&S );
	else
		AIL_API_set_sample_ms_position( S, milliseconds );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110cdb0
void AILCALL AIL_stream_ms_position( U32 p1, U32 p2, U32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stream_ms_position(0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xbc, (U32*)&p1 );
	else
		AIL_API_stream_ms_position( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ce90
void AILCALL AIL_set_stream_ms_position( U32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_stream_ms_position(0x%lX,0x%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0xbb, (U32*)&p1 );
	else
		AIL_API_set_stream_ms_position( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110cf60
void AILCALL AIL_quick_set_ms_position( U32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_quick_set_ms_position(0x%lX,0x%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	if( MSS_thunked )
		MSS_call16( 0x91, (U32*)&p1 );
	else
		AIL_API_quick_set_ms_position( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110d030
S32 AILCALL AIL_quick_ms_position( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_ms_position(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x92, (U32*)&p1 );
	else
		result = AIL_API_quick_ms_position( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d130
S32 AILCALL AIL_quick_ms_length( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_ms_length(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x93, (U32*)&p1 );
	else
		result = AIL_API_quick_ms_length( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d230
S32 AILCALL AIL_quick_type( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_quick_type(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	if( MSS_thunked )
		result = (S32)MSS_call16( 0x94, (U32*)&p1 );
	else
		result = AIL_API_quick_type( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d330
S32 AILCALL AIL_MIDI_to_XMI( U32 p1, U32 p2, U32 p3, U32 p4, U32 p5 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_MIDI_to_XMI(0x%lX,%lu,0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3, p4, p5 );
	}

	result = AIL_API_MIDI_to_XMI( (const void*)p1, p2, (void**)p3, (U32*)p4, p5 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d3f0
S32 AILCALL AIL_compress_ADPCM( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_compress_ADPCM(0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3 );
	}

	result = AIL_API_compress_ADPCM( (const AILSOUNDINFO*)p1, (void**)p2, (U32*)p3 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d4a0
S32 AILCALL AIL_decompress_ADPCM( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_decompress_ADPCM(0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3 );
	}

	result = AIL_API_decompress_ADPCM( (const AILSOUNDINFO*)p1, (void**)p2, (U32*)p3 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d550
S32 AILCALL AIL_WAV_info( const void* data, AILSOUNDINFO* info )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_WAV_info(0x%lX,0x%lX)\r\n", data, info );
	}

	result = AIL_API_WAV_info( data, info );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d5f0
S32 AILCALL AIL_file_type( U32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_file_type(0x%lX,%lu)\r\n", p1, p2 );
	}

	result = AIL_API_file_type( (const void*)p1, p2 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d690
S32 AILCALL AIL_find_DLS( U32 p1, U32 p2, U32 p3, U32 p4, U32 p5, U32 p6 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_find_DLS_in_XMI(0x%lX,%lu,0x%lX,0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3, p4, p5, p6 );
	}

	result = AIL_API_find_DLS( (const void*)p1, p2, (void**)p3, (U32*)p4, (void**)p5, (U32*)p6 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d750
S32 AILCALL AIL_extract_DLS( U32 p1, U32 p2, U32 p3, U32 p4, U32 p5, U32 p6, U32 p7 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_DLS_extract_image(0x%lX,0x%lu,0x%lX,0x%lX,0x%lX,0x%lX,0x%lX)\r\n", p1, p2, p3, p4, p5, p6, p7 );
	}

	result = AIL_API_extract_DLS( (const void*)p1, p2, (void**)p3, (U32*)p4, (void**)p5, (U32*)p6, (S32 (AILCALLBACK*)( U32, U32 ))p7 );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d820
HDIGDRIVER AILCALL AIL_primary_digital_driver( HDIGDRIVER new_primary )
{
	HDIGDRIVER result;

	START
	{
		fprintf( AIL_debugfile, "AIL_primary_digital_driver(%lX)\r\n", new_primary );
	}

	IN_AIL;

	result = DIG_primary_driver;

	if( new_primary )
		DIG_primary_driver = (HDIGDRIVER)new_primary;

	OUT_AIL;

	RESULT
	{
		outreshex( (U32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110d910
S32 AILCALL AIL_enumerate_filters( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_filters(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = AIL_API_enumerate_filters( p1, p2, p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110da00
S32 AILCALL AIL_open_filter( HPROVIDER lib, HDIGDRIVER dig )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_filter(%lX,%lX)\r\n", lib, dig );
	}

	IN_AIL;

	result = AIL_API_open_filter( lib, dig );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110daf0
void AILCALL AIL_close_filter( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_filter(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_close_filter( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110dba0
S32 AILCALL AIL_enumerate_filter_attributes( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_filter_attributes(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = RIB_enumerate_interface( p1, "MSS pipeline filter", RIB_ATTRIBUTE, (HINTENUM*)p2, (RIB_INTERFACE_ENTRY*)p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110dca0
S32 AILCALL AIL_enumerate_filter_sample_attributes( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_filter_sample_attributes(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = RIB_enumerate_interface( p1, "Pipeline filter sample services", RIB_ATTRIBUTE, (HINTENUM*)p2, (RIB_INTERFACE_ENTRY*)p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110dda0
void AILCALL AIL_filter_attribute( HPROVIDER lib, const char* name, S32* val )
{
	PROVIDER_QUERY_ATTRIBUTE query_attribute = 0;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_filter_attribute(%lX,%s,%lX)\r\n", lib, name, val );
	}

	IN_AIL;

	*val = -1;

	RIB_request_interface_entry( lib, "MSS pipeline filter", RIB_FUNCTION, "PROVIDER_query_attribute", (U32*)&query_attribute );

	if( !RIB_request_interface_entry( lib, "MSS pipeline filter", RIB_ATTRIBUTE, name, &token ) )
		*val = query_attribute( token );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110dea0
void AILCALL AIL_filter_sample_attribute( HSAMPLE S, const char* name, S32* val )
{
	FLTSMP_SAMPLE_ATTRIBUTE sample_attribute = 0;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_filter_sample_attribute(%lX,%s,%lX)\r\n", S, name, val );
	}

	IN_AIL;

	*val = -1;

	if( S )
	{
		HPROVIDER lib = S->pipeline[DP_FILTER].provider;

		RIB_request_interface_entry( lib, "Pipeline filter sample services", RIB_FUNCTION, "FLTSMP_sample_attribute", (U32*)&sample_attribute );

		if( sample_attribute )
		{
			if( !RIB_request_interface_entry( lib, "Pipeline filter sample services", RIB_ATTRIBUTE, name, &token ) )
				*val = sample_attribute( S->pipeline[DP_FILTER].TYPE.FLT.sample_state, token );
		}
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110dfc0
void AILCALL AIL_filter_stream_attribute( HSTREAM stream, const char* name, S32* val )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_filter_stream_attribute(%lX,%s,%lX)\r\n", stream, name, val );
	}

	IN_AIL;

	AIL_filter_sample_attribute( stream->samp, name, val );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e080
void AILCALL AIL_filter_DLS_attribute( HDLSDEVICE dls, const char* name, S32* val )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_filter_DLS_attribute(%lX,%s,%lX)\r\n", dls, name, val );
	}

	IN_AIL;

	AIL_filter_sample_attribute( dls->samp, name, val );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e140
void AILCALL AIL_set_filter_preference( HPROVIDER lib, const char* name, const void* val )
{
	FLT_SET_PROVIDER_PREFERENCE set_preference = 0;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_filter_preference(%lX,%s,%lX)\r\n", lib, name, val );
	}

	IN_AIL;

	RIB_request_interface_entry( lib, "MSS pipeline filter", RIB_FUNCTION, "FLT_set_provider_preference", (U32*)&set_preference );

	if( set_preference )
	{
		if( !RIB_request_interface_entry( lib, "MSS pipeline filter", RIB_PREFERENCE, name, &token ) )
			set_preference( token, val );
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e240
void AILCALL AIL_set_filter_sample_preference( HSAMPLE S, const char* name, const void* val )
{
	FLTSMP_SET_SAMPLE_PREFERENCE set_preference = 0;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_filter_sample_preference(%lX,%s,%lX)\r\n", S, name, val );
	}

	IN_AIL;

	if( S )
	{
		HPROVIDER lib = S->pipeline[DP_FILTER].provider;

		RIB_request_interface_entry( lib, "Pipeline filter sample services", RIB_FUNCTION, "FLTSMP_set_sample_preference", (U32*)&set_preference );

		if( set_preference )
		{
			if( !RIB_request_interface_entry( lib, "Pipeline filter sample services", RIB_PREFERENCE, name, &token ) )
				set_preference( S->pipeline[DP_FILTER].TYPE.FLT.sample_state, token, val );
		}
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e350
void AILCALL AIL_set_filter_stream_preference( HSTREAM stream, const char* name, const void* val )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_filter_stream_preference(%lX,%s,%lX)\r\n", stream, name, val );
	}

	IN_AIL;

	AIL_set_filter_sample_preference( stream->samp, name, val );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e410
void AILCALL AIL_set_filter_DLS_preference( HDLSDEVICE dls, const char* name, const void* val )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_filter_DLS_preference(%lX,%s,%lX)\r\n", dls, name, val );
	}

	IN_AIL;

	AIL_set_filter_sample_preference( dls->samp, name, val );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e4d0
S32 AILCALL AIL_enumerate_3D_providers( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_3D_providers(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = AIL_API_enumerate_3D_providers( p1, p2, p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110e5c0
S32 AILCALL AIL_open_3D_provider( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_3D_provider(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_open_3D_provider( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110e6a0
void AILCALL AIL_close_3D_provider( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_3D_provider(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_close_3D_provider( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110e750
S32 AILCALL AIL_enumerate_3D_provider_attributes( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_3D_provider_attributes(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = RIB_enumerate_interface( p1, "MSS 3D audio services", RIB_ATTRIBUTE, (HINTENUM*)p2, (RIB_INTERFACE_ENTRY*)p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110e850
S32 AILCALL AIL_enumerate_3D_sample_attributes( U32 p1, U32 p2, U32 p3 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_enumerate_3D_sample_attributes(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	result = RIB_enumerate_interface( p1, "MSS 3D sample services", RIB_ATTRIBUTE, (HINTENUM*)p2, (RIB_INTERFACE_ENTRY*)p3 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110e950
void AILCALL AIL_3D_provider_attribute( HPROVIDER lib, const char* name, S32* val )
{
	PROVIDER_QUERY_ATTRIBUTE query_attribute;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_provider_attribute(%lX,%s,%lX)\r\n", lib, name, val );
	}

	IN_AIL;

	if( val )
	{
		*val = -1;

		if( !RIB_request_interface_entry( lib, "MSS 3D audio services", RIB_ATTRIBUTE, name, &token ) )
		{
			if( !RIB_request_interface_entry( lib, "MSS 3D audio services", RIB_FUNCTION, "PROVIDER_query_attribute", (U32*)&query_attribute ) )
				*val = query_attribute( token );
		}
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ea50
void AILCALL AIL_3D_sample_attribute( H3DSAMPLE samp, const char* name, S32* val )
{
	HPROVIDER lib;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_attribute(%lX,%s,%lX)\r\n", samp, name, val );
	}

	IN_AIL;

	*val = -1;
	lib = samp->provider;

	if( !RIB_request_interface_entry( lib, "MSS 3D sample services", RIB_ATTRIBUTE, name, &token ) )
	{
		M3DPROVIDER* M3D = (M3DPROVIDER*)RIB_provider_system_data( lib, 0 );

		*val = M3D->sample_query_attribute( samp->sample, token );
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110eb40
void AILCALL AIL_set_3D_provider_preference( HPROVIDER lib, const char* name, const void* val )
{
	M3D_SET_PROVIDER_PREFERENCE set_preference;
	HATTRIB token;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_provider_preference(%lX,%s,%lX)\r\n", lib, name, val );
	}

	IN_AIL;

	if( !RIB_request_interface_entry( lib, "MSS 3D audio services", RIB_PREFERENCE, name, &token ) )
	{
		if( !RIB_request_interface_entry( lib, "MSS 3D audio services", RIB_FUNCTION, "M3D_set_provider_preference", (U32*)&set_preference ) )
			set_preference( token, val );
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ec30
void AILCALL AIL_set_3D_sample_preference( H3DSAMPLE samp, const char* name, const void* val )
{
	HATTRIB token;
	HPROVIDER lib;

	// The log line reuses the provider preference's name.
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_provider_preference(%lX,%s,%lX)\r\n", samp, name, val );
	}

	IN_AIL;

	lib = samp->provider;

	if( !RIB_request_interface_entry( lib, "MSS 3D sample services", RIB_PREFERENCE, name, &token ) )
	{
		((M3DPROVIDER*)RIB_provider_system_data( lib, 0 ))->set_sample_preference( samp->sample, token, val );
	}

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ed20
U32 AILCALL AIL_allocate_3D_sample_handle( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_allocate_3D_sample_handle(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_allocate_3D_sample_handle( p1 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110ee00
void AILCALL AIL_release_3D_sample_handle( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_release_3D_sample_handle(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_release_3D_sample_handle( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110eeb0
void AILCALL AIL_start_3D_sample( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_start_3D_sample(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_start_3D_sample( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110ef60
void AILCALL AIL_stop_3D_sample( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_stop_3D_sample(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_stop_3D_sample( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f010
void AILCALL AIL_resume_3D_sample( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_resume_3D_sample(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_resume_3D_sample( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f0c0
void AILCALL AIL_end_3D_sample( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_end_3D_sample(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_end_3D_sample( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f170
S32 AILCALL AIL_set_3D_sample_info( U32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_info(%lX,%lX)\r\n", p1, p2 );
	}

	IN_AIL;

	result = AIL_API_set_3D_sample_info( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110f260
S32 AILCALL AIL_set_3D_sample_file( U32 p1, U32 p2 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_file(%lX,%lX)\r\n", p1, p2 );
	}

	IN_AIL;

	result = AIL_API_set_3D_sample_file( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110f350
void AILCALL AIL_set_3D_sample_volume( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_volume(%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_volume( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f410
void AILCALL AIL_set_3D_sample_playback_rate( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_playback_rate(%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_playback_rate( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f4d0
void AILCALL AIL_set_3D_sample_offset( U32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_offset(%lX,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_offset( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f590
void AILCALL AIL_set_3D_sample_loop_count( U32 p1, U32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_loop_count(%lX,%lu)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_loop_count( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f650
void AILCALL AIL_set_3D_sample_loop_block( U32 p1, S32 p2, S32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_loop_block(%lX,%ld,%ld)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_loop_block( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f710
void AILCALL AIL_set_3D_sample_obstruction( U32 p1, F32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_obstruction(%lX,%f)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_obstruction( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f7d0
void AILCALL AIL_set_3D_sample_occlusion( U32 p1, F32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_occlusion(%lX,%f)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_occlusion( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f890
void AILCALL AIL_set_3D_sample_cone( H3DSAMPLE samp, F32 inner_angle, F32 outer_angle, S32 outer_volume )
{
	// The log's format takes the outer angle for a string.
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_cone(%lX,%f,%s,%u)\r\n", samp, inner_angle, outer_angle, outer_volume );
	}

	IN_AIL;

	AIL_API_set_3D_sample_cone( samp, inner_angle, outer_angle, outer_volume );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110f960
void AILCALL AIL_set_3D_sample_effects_level( U32 p1, F32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_effects_level(%lX,%f)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_effects_level( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110fa20
U32 AILCALL AIL_register_3D_EOS_callback( U32 p1, U32 p2 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_register_3D_EOS_callback(%lX,%lX)\r\n", p1, p2 );
	}

	IN_AIL;

	result = AIL_API_register_3D_EOS_callback( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110fb10
F32 AILCALL AIL_3D_sample_obstruction( H3DSAMPLE samp )
{
	F32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_obstruction(%lX)\r\n", samp );
	}

	IN_AIL;

	result = AIL_API_3D_sample_obstruction( samp );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110fc10
F32 AILCALL AIL_3D_sample_occlusion( H3DSAMPLE samp )
{
	F32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_occlusion(%lX)\r\n", samp );
	}

	IN_AIL;

	result = AIL_API_3D_sample_occlusion( samp );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110fd10
void AILCALL AIL_3D_sample_cone( U32 p1, U32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_cone(%lX,%lX,%lX,%lX)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	AIL_API_3D_sample_cone( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x2110fde0
F32 AILCALL AIL_3D_sample_effects_level( H3DSAMPLE samp )
{
	F32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_effects_level(%lX)\r\n", samp );
	}

	IN_AIL;

	result = AIL_API_3D_sample_effects_level( samp );

	OUT_AIL;

	RESULT
	{
		outresint( (S32)result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110fee0
S32 AILCALL AIL_3D_sample_status( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_status(0x%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_status( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x2110ffc0
S32 AILCALL AIL_3D_sample_volume( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_volume(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_volume( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x211100a0
S32 AILCALL AIL_3D_sample_playback_rate( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_playback_rate(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_playback_rate( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110180
S32 AILCALL AIL_3D_sample_offset( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_offset(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_offset( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110260
S32 AILCALL AIL_3D_sample_length( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_length(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_length( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110340
S32 AILCALL AIL_3D_sample_loop_count( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_loop_count(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_sample_loop_count( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110420
void AILCALL AIL_set_3D_sample_distances( U32 p1, F32 p2, F32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_sample_distances(%lX,%f,%f)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	AIL_API_set_3D_sample_distances( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211104f0
void AILCALL AIL_3D_sample_distances( U32 p1, U32 p2, U32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_sample_distances(%lX,%lX,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	AIL_API_3D_sample_distances( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211105b0
void AILCALL AIL_set_3D_user_data( U32 p1, S32 p2, U32 p3 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_user_data(%lX,%ld,%lX)\r\n", p1, p2, p3 );
	}

	IN_AIL;

	AIL_API_set_3D_user_data( p1, p2, p3 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21110670
U32 AILCALL AIL_3D_user_data( U32 p1, S32 p2 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_user_data(%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	result = AIL_API_3D_user_data( p1, p2 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110760
S32 AILCALL AIL_active_3D_sample_count( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_active_3D_sample_count(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_active_3D_sample_count( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110840
S32 AILCALL AIL_3D_room_type( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_room_type(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_room_type( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110920
void AILCALL AIL_set_3D_room_type( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_room_type(%lX,%d)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_room_type( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211109e0
S32 AILCALL AIL_3D_speaker_type( U32 p1 )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_3D_speaker_type(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_3D_speaker_type( p1 );

	OUT_AIL;

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110ac0
void AILCALL AIL_set_3D_speaker_type( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_speaker_type(%lX,%d)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_set_3D_speaker_type( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21110b80
U32 AILCALL AIL_open_3D_listener( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_3D_listener(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_open_3D_listener( p1 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110c60
void AILCALL AIL_close_3D_listener( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_3D_listener(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_close_3D_listener( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21110d10
U32 AILCALL AIL_open_3D_object( U32 p1 )
{
	U32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_open_3D_object(%lX)\r\n", p1 );
	}

	IN_AIL;

	result = AIL_API_open_3D_object( p1 );

	OUT_AIL;

	RESULT
	{
		outreshex( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21110df0
void AILCALL AIL_close_3D_object( U32 p1 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_close_3D_object(%lX)\r\n", p1 );
	}

	IN_AIL;

	AIL_API_close_3D_object( p1 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21110ea0
void AILCALL AIL_set_3D_position( U32 p1, F32 p2, F32 p3, F32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_position(%lX,%f,%f,%f)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	AIL_API_set_3D_position( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21110f80
void AILCALL AIL_set_3D_velocity( U32 p1, F32 p2, F32 p3, F32 p4, F32 p5 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_velocity(%lX,%f,%f,%f,%f)\r\n", p1, p2, p3, p4, p5 );
	}

	IN_AIL;

	AIL_API_set_3D_velocity( p1, p2, p3, p4, p5 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111070
void AILCALL AIL_set_3D_velocity_vector( U32 p1, F32 p2, F32 p3, F32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_velocity_vector(%lX,%f,%f,%f)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	AIL_API_set_3D_velocity_vector( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111150
void AILCALL AIL_set_3D_orientation( U32 p1, F32 p2, F32 p3, F32 p4, F32 p5, F32 p6, F32 p7 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_set_3D_orientation(%lX,%f,%f,%f,%f,%f,%f)\r\n", p1, p2, p3, p4, p5, p6, p7 );
	}

	IN_AIL;

	AIL_API_set_3D_orientation( p1, p2, p3, p4, p5, p6, p7 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111260
void AILCALL AIL_3D_position( U32 p1, U32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_position(%lX,%lX,%lX,%lX)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	AIL_API_3D_position( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111330
void AILCALL AIL_3D_velocity( U32 p1, U32 p2, U32 p3, U32 p4 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_velocity(%lX,%lX,%lX,%lX)\r\n", p1, p2, p3, p4 );
	}

	IN_AIL;

	AIL_API_3D_velocity( p1, p2, p3, p4 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111400
void AILCALL AIL_3D_orientation( U32 p1, U32 p2, U32 p3, U32 p4, U32 p5, U32 p6, U32 p7 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_orientation(%lX,%lX,%lX,%lX,%lX,%lX,%lX)\r\n", p1, p2, p3, p4, p5, p6, p7 );
	}

	IN_AIL;

	AIL_API_3D_orientation( p1, p2, p3, p4, p5, p6, p7 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211114e0
void AILCALL AIL_3D_update_position( U32 p1, F32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_update_position(%lX,%f)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_3D_update_position( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x211115a0
void AILCALL AIL_3D_auto_update_position( U32 p1, S32 p2 )
{
	START
	{
		fprintf( AIL_debugfile, "AIL_3D_auto_update_position(%lX,%ld)\r\n", p1, p2 );
	}

	IN_AIL;

	AIL_API_3D_auto_update_position( p1, p2 );

	OUT_AIL;

	END;
}

// FUNCTION: MSS32 0x21111660
S32 AILCALL AIL_size_processed_digital_audio( U32 dest_rate, U32 dest_format, S32 num_srcs, const AILMIXINFO* src )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_size_processed_digital_audio(%li,%li,%li,%lX)\r\n", dest_rate, dest_format, num_srcs, src );
	}

	result = AIL_API_size_processed_digital_audio( dest_rate, dest_format, num_srcs, src );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}

// FUNCTION: MSS32 0x21111710
S32 AILCALL AIL_process_digital_audio( void* dest_buffer, S32 dest_buffer_size, U32 dest_rate, U32 dest_format, S32 num_srcs, AILMIXINFO* src )
{
	S32 result;

	START
	{
		fprintf( AIL_debugfile, "AIL_process_digital_audio(%lX,%li,%li,%li,%li,%lX)\r\n", dest_buffer, dest_buffer_size, dest_rate, dest_format, num_srcs, src );
	}

	result = AIL_API_process_digital_audio( dest_buffer, dest_buffer_size, dest_rate, dest_format, num_srcs, src );

	RESULT
	{
		outresint( result );
	}

	END;
	return result;
}
