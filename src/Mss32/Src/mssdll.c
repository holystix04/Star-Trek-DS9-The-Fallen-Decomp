/*=============================================================================
	mssdll.c: the DLL's entry point, preferences, service timers, and the
	start-up and shut-down of Miles and its providers.
=============================================================================*/

#include "mssint.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// Whether the timer service suspends the application's main thread while
// it runs callbacks (AIL_LOCK_PROTECTION), as read at the start of a tick.
static S32 timer_suspends = 0;

// The application's main thread (AIL_startup duplicates its handle).
HANDLE MSS_main_thread = 0;

// What a tick adds to each timer when it is the first one: nothing.
static S32 first_tick_us = 0;

// Where Mss32.dll was loaded from.
char MSS_Directory[260] = { 0 };

// Where the providers (.asi, .m3d, .flt, .mix) are looked for.
char AIL_redist_directory[260] = { 0 };

// Timers: how many slots, the event that stops the service thread, and
// the slot being serviced.
static S32 n_timers = 0;
static HANDLE timer_event = 0;
static S32 current_timer = 0;

S32 AIL_preference[N_PREFS] = { 0 };

HINSTANCE MSS_Instance = 0;

// The provider handle of the built-in mixer.
static HPROVIDER mixer_provider = 0;

// The application's window (AIL_HWND).
HWND MSS_HWND = 0;

// How many timer callbacks are running.
S32 in_background = 0;

// Open drivers, newest first.
HMDIDRIVER MDI_first = 0;
HDIGDRIVER DIG_first = 0;

static AIL_TIMER* timers = 0;

// AIL_lock() nesting: the timer service stays out while it is above zero.
static S32 lock_count = 0;

// When the timer service last ran, and the longest gap seen.
static U32 last_tick = 0;
static S32 in_tick = 0;
static U32 highest_delay = 0;

HANDLE timer_thread_handle = 0;

// The last error message.
char AIL_error[256] = { 0 };

/*-----------------------------------------------------------------------------
	Preferences.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21101000
S32 AILCALL AIL_API_set_preference( U32 number, S32 value )
{
	S32 old = AIL_preference[number];
	AIL_preference[number] = value;
	return old;
}

// FUNCTION: MSS32 0x21101020
S32 AILCALL AIL_get_preference( U32 number )
{
	return AIL_preference[number];
}

/*-----------------------------------------------------------------------------
	Start-up.
-----------------------------------------------------------------------------*/

static void AIL_set_default_preferences( void );

// Calls every provider's entry point of one kind (FOO_startup, ...).
#define CALL_PROVIDERS( iface, entry )									\
	next = 0;															\
	while( RIB_enumerate_providers( iface, &next, &provider ) )			\
	{																	\
		if( !RIB_request_interface_entry( provider, iface, RIB_FUNCTION, entry, (U32*)&fn ) ) \
			fn();														\
	}

// FUNCTION: MSS32 0x21101030
void AILCALL AIL_API_startup( void )
{
	HPROENUM			next;
	HPROVIDER			provider;
	void				(AILCALL *fn)( void );
	RIB_INTERFACE_ENTRY	mixer[5];

	AIL_set_default_preferences();

	mixer_provider = RIB_alloc_provider_handle( 0 );
	mixer[0].type = RIB_FUNCTION; mixer[0].entry_name = "MIXER_startup";  mixer[0].token = (U32)MIXER_startup;  mixer[0].subtype = 0;
	mixer[1].type = RIB_FUNCTION; mixer[1].entry_name = "MIXER_shutdown"; mixer[1].token = (U32)MIXER_shutdown; mixer[1].subtype = 0;
	mixer[2].type = RIB_FUNCTION; mixer[2].entry_name = "MIXER_flush";    mixer[2].token = (U32)MIXER_flush;    mixer[2].subtype = 0;
	mixer[3].type = RIB_FUNCTION; mixer[3].entry_name = "MIXER_merge";    mixer[3].token = (U32)MIXER_merge;    mixer[3].subtype = 0;
	mixer[4].type = RIB_FUNCTION; mixer[4].entry_name = "MIXER_copy";     mixer[4].token = (U32)MIXER_copy;     mixer[4].subtype = 0;
	RIB_register_interface( mixer_provider, "MSS mixer services", 5, mixer );

	RIB_load_application_providers( "*.mix" );
	CALL_PROVIDERS( "MSS mixer services", "MIXER_startup" );

	RIB_load_application_providers( "*.asi" );
	CALL_PROVIDERS( "ASI codec", "ASI_startup" );

	RIB_load_application_providers( "*.m3d" );
	CALL_PROVIDERS( "MSS 3D audio services", "M3D_startup" );

	MSS_init_3D();

	RIB_load_application_providers( "*.flt" );
	CALL_PROVIDERS( "MSS pipeline filter", "FLT_startup" );
}

// FUNCTION: MSS32 0x21101260
static void AIL_set_default_preferences( void )
{
	AIL_preference[DIG_MIXER_CHANNELS]			= 64;
	AIL_preference[DIG_DEFAULT_VOLUME]			= 127;
	AIL_preference[DIG_RESAMPLING_TOLERANCE]	= 655;
	AIL_preference[DIG_OUTPUT_BUFFER_SIZE]		= 0xC000;
	AIL_preference[31]							= 1;
	AIL_preference[32]							= 2048;
	AIL_preference[DIG_MIN_CHAIN_ELEMENT_SIZE]	= 4096;
	AIL_preference[37]							= 0;
	AIL_preference[DIG_DS_SECONDARY_SIZE]		= 0x8000;
	AIL_preference[DIG_USE_WAVEOUT]				= 0;
	AIL_preference[34]							= 8;
	AIL_preference[35]							= 96;
	AIL_preference[42]							= 8;
	AIL_preference[36]							= 0;
	AIL_preference[DIG_DS_SAMPLE_CEILING]		= 44100;
	AIL_preference[38]							= 0;
	AIL_preference[MDI_SERVICE_RATE]			= 120;
	AIL_preference[MDI_SEQUENCES]				= 8;
	AIL_preference[MDI_DEFAULT_VOLUME]			= 127;
	AIL_preference[MDI_QUANT_ADVANCE]			= 1;
	AIL_preference[MDI_ALLOW_LOOP_BRANCHING]	= 0;
	AIL_preference[MDI_DEFAULT_BEND_RANGE]		= 2;
	AIL_preference[MDI_SYSEX_BUFFER_SIZE]		= 1536;
	AIL_preference[MDI_DOUBLE_NOTE_OFF]			= 0;
	AIL_preference[AIL_MM_PERIOD]				= 5;
	AIL_preference[AIL_TIMERS]					= 16;
	AIL_preference[AIL_LOCK_PROTECTION]			= 0;
	AIL_preference[AIL_MUTEX_PROTECTION]		= 1;
	AIL_preference[19]							= 4096;
	AIL_preference[20]							= 120;
	AIL_preference[21]							= 24;
	AIL_preference[22]							= 0;
	AIL_preference[23]							= 1;
	AIL_preference[24]							= 0;
	AIL_preference[25]							= 1;
	AIL_preference[27]							= 1;
	AIL_preference[28]							= 1;
	AIL_preference[39]							= 0x8000;
	AIL_preference[40]							= 0;
	AIL_preference[41]							= 250;
	AIL_preference[43]							= 1;

	AIL_redist_directory[0] = 0;
}

/*-----------------------------------------------------------------------------
	The timer service.
-----------------------------------------------------------------------------*/

// One tick of the timer service: advances every running timer by the time
// since the last tick and calls it once per period that has passed.
// FUNCTION: MSS32 0x211013b0
static void CALLBACK timer_callback( UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2 )
{
	U32 now = AIL_ms_count();
	S32 delta;

	if( (timer_suspends = AIL_preference[AIL_LOCK_PROTECTION]) != 0 )
	{
		if( SuspendThread( MSS_main_thread ) == 0xFFFFFFFF )
			return;
	}

	__asm lock inc in_tick

	if( timers && lock_count <= 0 && in_tick == 1 )
	{
		__asm lock inc in_background

		if( last_tick == 0 )
			delta = first_tick_us;
		else
		{
			U32 d = now - last_tick;
			if( d > highest_delay )
				highest_delay = d;
			if( d > 100 )
				d = 100;
			delta = d * 1000;
		}
		last_tick = now;

		for( current_timer = 0; current_timer < n_timers; current_timer++ )
		{
			if( timers[current_timer].status == AILT_RUNNING )
			{
				timers[current_timer].elapsed += delta;
				while( timers[current_timer].elapsed >= timers[current_timer].period )
				{
					timers[current_timer].elapsed -= timers[current_timer].period;
					timers[current_timer].callback( timers[current_timer].user );
				}
			}
		}

		__asm lock dec in_background
	}

	__asm lock dec in_tick

	if( timer_suspends )
		ResumeThread( MSS_main_thread );
}

// The thread that drives the timer service every AIL_MM_PERIOD
// milliseconds, until timer_event is set.
// FUNCTION: MSS32 0x21101520
static DWORD WINAPI timer_thread( LPVOID param )
{
	HANDLE	handles[2];
	S32		result;

	handles[0] = timer_event;
	handles[1] = AIL_mutex;

	while( WaitForSingleObject( timer_event, AIL_preference[AIL_MM_PERIOD] ) == WAIT_TIMEOUT )
	{
		if( !AIL_preference[AIL_MUTEX_PROTECTION] )
		{
			timer_callback( 0, 0, 0, 0, 0 );
			continue;
		}
		if( WaitForSingleObject( AIL_mutex, 1 ) == 0 )
		{
			timer_callback( 0, 0, 0, 0, 0 );
			ReleaseMutex( AIL_mutex );
			continue;
		}
		result = WaitForMultipleObjects( 2, handles, FALSE, 5 );
		if( result == 0 )
			break;
		if( result == 1 )
		{
			timer_callback( 0, 0, 0, 0, 0 );
			ReleaseMutex( AIL_mutex );
		}
	}
	return 0;
}

/*-----------------------------------------------------------------------------
	Shut-down.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211015f0
void AILCALL AIL_API_shutdown( void )
{
	HPROENUM	next;
	HPROVIDER	provider;
	void		(AILCALL *fn)( void );
	S32			i;
	HMDIDRIVER	mdi, mdi_next;
	HDIGDRIVER	dig, dig_next;

	// Closing a driver takes it off its list.
	for( mdi = MDI_first; mdi; mdi = mdi_next )
	{
		mdi_next = mdi->next;
		AIL_midiOutClose( (U32)mdi );
	}

	CALL_PROVIDERS( "MSS 3D audio services", "M3D_shutdown" );

	AIL_lock();

	for( dig = DIG_first; dig; dig = dig_next )
	{
		dig_next = dig->next;
		AIL_waveOutClose( dig );
	}

	CALL_PROVIDERS( "MSS pipeline filter", "FLT_shutdown" );
	CALL_PROVIDERS( "ASI codec", "ASI_shutdown" );
	CALL_PROVIDERS( "MSS mixer services", "MIXER_shutdown" );

	RIB_unregister_interface( mixer_provider, 0, 0, 0 );
	RIB_free_provider_library( 0 );

	if( timers )
	{
		AIL_release_all_timers();
		for( i = 0; i < n_timers; i++ )
			if( timers[i].status != AILT_FREE )
				goto done;

		if( timer_thread_handle )
		{
			SetEvent( timer_event );
			WaitForSingleObject( timer_thread_handle, INFINITE );
			CloseHandle( timer_thread_handle );
			CloseHandle( timer_event );
			timer_thread_handle = 0;
		}
		AIL_mem_free_lock( timers );
		timers = 0;
	}
done:
	AIL_unlock();
}

/*-----------------------------------------------------------------------------
	Locks.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21101830
void AILCALL AIL_lock( void )
{
	__asm lock inc lock_count
}

// FUNCTION: MSS32 0x21101840
void AILCALL AIL_unlock( void )
{
	__asm lock dec lock_count
}

// FUNCTION: MSS32 0x21101850
void AILCALL AIL_lock_mutex( void )
{
	if( AIL_preference[AIL_MUTEX_PROTECTION] )
	{
		while( !AIL_mutex )
			AIL_mutex = CreateMutexA( 0, 0, 0 );
		WaitForSingleObject( AIL_mutex, INFINITE );
	}
}

// FUNCTION: MSS32 0x21101890
void AILCALL AIL_unlock_mutex( void )
{
	if( AIL_preference[AIL_MUTEX_PROTECTION] )
		ReleaseMutex( AIL_mutex );
}

// FUNCTION: MSS32 0x211018b0
S32 AILCALL AIL_API_background( void )
{
	return in_background;
}

/*-----------------------------------------------------------------------------
	Timers.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211018c0
HTIMER AILCALL AIL_API_register_timer( AILTIMERCB callback )
{
	HTIMER i;

	if( !timers )
	{
		n_timers = AIL_preference[AIL_TIMERS];
		timers = (AIL_TIMER*)AIL_mem_alloc_lock( n_timers * sizeof(AIL_TIMER) );
		if( !timers )
			return -1;
		for( i = 0; i < n_timers; i++ )
			timers[i].status = AILT_FREE;
		timer_event = CreateEventA( 0, 1, 0, 0 );
		timer_thread_handle = CreateThread( 0, 0, timer_thread, 0, 0, (LPDWORD)&i );
		SetThreadPriority( timer_thread_handle, THREAD_PRIORITY_TIME_CRITICAL );
	}

	for( i = 0; i < n_timers; i++ )
		if( timers[i].status == AILT_FREE )
			break;
	if( i == n_timers )
		return -1;

	timers[i].status   = AILT_STOPPED;
	timers[i].callback = callback;
	timers[i].period   = 10000;
	timers[i].elapsed  = 0;
	return i;
}

// FUNCTION: MSS32 0x211019f0
U32 AILCALL AIL_API_set_timer_user( HTIMER timer, U32 user )
{
	U32 old;
	if( timer == -1 )
		return 0;
	old = timers[timer].user;
	timers[timer].user = user;
	return old;
}

// FUNCTION: MSS32 0x21101a20
void AILCALL AIL_API_set_timer_period( HTIMER timer, U32 microseconds )
{
	if( timer == -1 )
		return;
	AIL_lock();
	timers[timer].elapsed = 0;
	timers[timer].period = microseconds;
	AIL_unlock();
}

// FUNCTION: MSS32 0x21101a60
void AILCALL AIL_API_set_timer_frequency( HTIMER timer, U32 hertz )
{
	if( timer == -1 )
		return;
	AIL_set_timer_period( timer, 1000000 / hertz );
}

// The PC timer's divisor, as the period of its 1193180 Hz clock.
// FUNCTION: MSS32 0x21101a80
void AILCALL AIL_API_set_timer_divisor( HTIMER timer, U32 PIT_divisor )
{
	if( timer == -1 )
		return;
	if( PIT_divisor == 0 )
		AIL_set_timer_period( timer, 54925 );
	else
		AIL_set_timer_period( timer, PIT_divisor * 10000 / 11932 );
}

// FUNCTION: MSS32 0x21101ad0
void AILCALL AIL_API_start_timer( HTIMER timer )
{
	if( timer == -1 )
		return;
	if( timers[timer].status == AILT_STOPPED )
		timers[timer].status = AILT_RUNNING;
}

// FUNCTION: MSS32 0x21101b00
void AILCALL AIL_API_start_all_timers( void )
{
	S32 i;
	for( i = 0; i < n_timers; i++ )
		AIL_start_timer( i );
}

// FUNCTION: MSS32 0x21101b20
void AILCALL AIL_API_stop_timer( HTIMER timer )
{
	if( timer == -1 )
		return;
	if( timers[timer].status == AILT_RUNNING )
		timers[timer].status = AILT_STOPPED;
}

// FUNCTION: MSS32 0x21101b50
void AILCALL AIL_API_stop_all_timers( void )
{
	S32 i;
	for( i = 0; i < n_timers; i++ )
		AIL_stop_timer( i );
}

// FUNCTION: MSS32 0x21101b70
void AILCALL AIL_API_release_timer_handle( HTIMER timer )
{
	if( timer == -1 )
		return;
	timers[timer].status = AILT_FREE;
}

// FUNCTION: MSS32 0x21101b90
void AILCALL AIL_API_release_all_timers( void )
{
	S32 i;
	for( i = 0; i < n_timers; i++ )
		AIL_release_timer_handle( i );
}

// FUNCTION: MSS32 0x21101bb0
U32 AILCALL AIL_get_timer_highest_delay( void )
{
	U32 result;
	if( highest_delay < (U32)AIL_preference[AIL_MM_PERIOD] )
		return 0;
	result = highest_delay - AIL_preference[AIL_MM_PERIOD];
	highest_delay = 0;
	return result;
}

/*-----------------------------------------------------------------------------
	The application's window, errors.
-----------------------------------------------------------------------------*/

// The application's main window: a top-level window of this process,
// preferably one belonging to the executable that is not a child.
// FUNCTION: MSS32 0x21101bd0
HWND AILCALL AIL_API_HWND( void )
{
	DWORD	pid = GetCurrentProcessId();
	HMODULE	exe = GetModuleHandleA( 0 );

	if( !MSS_HWND )
	{
		HWND w = GetTopWindow( 0 );
		while( w )
		{
			DWORD wpid;
			GetWindowThreadProcessId( w, &wpid );
			if( wpid == pid )
			{
				if( (HMODULE)GetWindowLongA( w, GWL_HINSTANCE ) == exe
				&&	!(GetWindowLongA( w, GWL_STYLE ) & WS_CHILD) )
					MSS_HWND = w;
				if( !MSS_HWND )
					MSS_HWND = w;
			}
			w = GetWindow( w, GW_HWNDNEXT );
		}
		if( !MSS_HWND )
			MSS_HWND = GetActiveWindow();
	}
	return MSS_HWND;
}

// FUNCTION: MSS32 0x21101c80
void AILCALL AIL_API_set_error( const char* error )
{
	strcpy( AIL_error, error );
}

// FUNCTION: MSS32 0x21101cb0
char* AILCALL AIL_API_last_error( void )
{
	return AIL_error;
}

/*-----------------------------------------------------------------------------
	DLL entry point.
-----------------------------------------------------------------------------*/

// Refuses to run from the Windows or Windows system directory, where an
// old copy would shadow the application's own. (Each check reports the
// other directory's message.)
// FUNCTION: MSS32 0x21101cc0
static S32 check_DLL_location( HINSTANCE instance )
{
	char	dir[260];
	S32		i;

	GetModuleFileNameA( instance, MSS_Directory, sizeof(MSS_Directory) - 1 );
	for( i = strlen( MSS_Directory ); i; i-- )
		if( MSS_Directory[i] == '\\' || MSS_Directory[i] == ':' )
			break;
	MSS_Directory[i] = 0;

	GetSystemDirectoryA( dir, sizeof(dir) - 1 );
	if( !AIL_strnicmp( MSS_Directory, dir, sizeof(dir) - 1 ) )
	{
		MessageBoxA( 0, "The MSS DLL is incorrectly installed in the Windows directory.", "Miles Error", MB_ICONHAND );
		return 0;
	}

	GetWindowsDirectoryA( dir, sizeof(dir) - 1 );
	if( !AIL_strnicmp( MSS_Directory, dir, sizeof(dir) - 1 ) )
	{
		MessageBoxA( 0, "The MSS DLL is incorrectly installed in the Windows system directory.", "Miles Error", MB_ICONHAND );
		return 0;
	}
	return 1;
}

// FUNCTION: MSS32 0x21101da0
BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, LPVOID reserved )
{
	MSS_Instance = instance;
	switch( reason )
	{
		case DLL_PROCESS_ATTACH:
			AIL_set_default_preferences();
			if( !check_DLL_location( instance ) )
				return FALSE;
			return MSS_thunk_startup( instance );

		case DLL_PROCESS_DETACH:
			AIL_shutdown();
			MSS_thunk_shutdown( instance );
			break;
	}
	return TRUE;
}
