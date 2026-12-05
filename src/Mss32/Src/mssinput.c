/*=============================================================================
	mssinput.c: digital input through waveIn.

	An input driver records into two buffers in turn. A service timer looks
	for a buffer that waveIn has filled, hands it to the application's
	callback, clears it and queues it again.
=============================================================================*/

#include "mssint.h"

typedef void (AILCALLBACK *AILINCB)( const void* data, S32 len, U32 user_data );

// What the application asks for.
typedef struct
{
	U32		device_ID;			// the waveIn device
	U32		hardware_format;	// DIG_F_ flags
	U32		hardware_rate;
	AILINCB	callback;
	S32		buffer_size;
	U32		user_data;
} AIL_INPUT_INFO;

#pragma pack(push, 1)

// An open input driver.
typedef struct
{
	char			tag[4];				// "HDIN"
	HTIMER			timer;				// the service timer
	AIL_INPUT_INFO	info;
	U32				user;				// handed to the callback
	S32				buffer_size;
	void*			buffer[2];
	U8				silence;			// the value of a silent sample
	S32				input_enabled;		// passing data to the callback
	S32				device_active;		// buffers are being queued
	HWAVEIN			hWaveIn;
	volatile WAVEHDR	hdr[2];
} DIG_INPUT_DRIVER, *HDIGINPUT;

#pragma pack(pop)

// The top bit of a header's dwUser: queued and not yet handed back.
#define HDR_QUEUED	0x80000000

// FUNCTION: MSS32 0x21133980
static void CALLBACK input_callback( HWAVEIN hWaveIn, UINT msg, DWORD instance, DWORD param1, DWORD param2 )
{
	if( msg == WIM_DATA )
		((WAVEHDR*)param1)->dwUser &= ~HDR_QUEUED;
}

static void clear_buffer( HDIGINPUT I, S32 n );

// FUNCTION: MSS32 0x211339a0
static void AILCALLBACK input_timer( U32 user )
{
	HDIGINPUT I = (HDIGINPUT)user;
	S32 n;
	MMRESULT result;

	for( n = 0; n < 2; n++ )
	{
		if( I->hdr[n].dwFlags & WHDR_DONE )
			break;
	}

	if( n == 2 )
		return;

	if( I->input_enabled )
		I->info.callback( I->hdr[n].lpData, I->info.buffer_size, I->user );

	clear_buffer( I, n );

	I->hdr[n].dwBytesRecorded = 0;

	if( I->device_active )
	{
		result = waveInAddBuffer( I->hWaveIn, (WAVEHDR*)&I->hdr[n], sizeof(WAVEHDR) );
		if( (U16)result )
			wsprintfA( AIL_error, "waveInAddBuffer() failed, code = 0x%X\n", (U16)result );

		I->hdr[n].dwUser |= HDR_QUEUED;
	}
}

// FUNCTION: MSS32 0x21133a40
static void clear_buffer( HDIGINPUT I, S32 n )
{
	memset( I->hdr[n].lpData, I->silence, I->buffer_size );
}

// FUNCTION: MSS32 0x21133a80
U32 AILCALL AIL_API_open_input( U32 info_ptr )
{
	AIL_INPUT_INFO* info = (AIL_INPUT_INFO*)info_ptr;
	HDIGINPUT I;
	WAVEFORMATEX wf;
	U16 result;
	S32 i;

	I = (HDIGINPUT)AIL_mem_alloc_lock( sizeof(DIG_INPUT_DRIVER) );
	if( !I )
	{
		AIL_set_error( "Could not allocate memory for input driver descriptor." );
		return 0;
	}

	memset( I, 0, sizeof(DIG_INPUT_DRIVER) );

	*(U32*)I->tag = *(U32*)"HDIN";

	I->user = info->user_data;
	I->info = *info;

	I->timer = AIL_register_timer( input_timer );
	if( I->timer == -1 )
	{
		AIL_set_error( "Out of timer handles" );
		AIL_close_input( (U32)I );
		return 0;
	}

	wf.wFormatTag = WAVE_FORMAT_PCM;
	wf.nChannels = (U16)( ( info->hardware_format & DIG_F_STEREO_MASK ) ? 2 : 1 );
	wf.nSamplesPerSec = info->hardware_rate;
	wf.wBitsPerSample = (U16)( ( info->hardware_format & DIG_F_16BITS_MASK ) ? 16 : 8 );
	wf.nBlockAlign = (U16)( ( wf.wBitsPerSample / 8 ) * wf.nChannels );
	wf.nAvgBytesPerSec = wf.nBlockAlign * info->hardware_rate;
	wf.cbSize = 0;

	OUT_AIL;

	result = (U16)waveInOpen( &I->hWaveIn, info->device_ID, &wf, (DWORD)input_callback, 0, CALLBACK_FUNCTION );

	IN_AIL;

	if( result )
	{
		wsprintfA( AIL_error, "waveInOpen() failed, code = 0x%X\n", result );
		I->hWaveIn = 0;
		AIL_close_input( (U32)I );
		return 0;
	}

	I->buffer_size = info->buffer_size;

	for( i = 0; i < 2; i++ )
	{
		I->buffer[i] = AIL_mem_alloc_lock( info->buffer_size );
		if( !I->buffer[i] )
		{
			AIL_set_error( "Insufficient memory for input buffer" );
			AIL_close_input( (U32)I );
			return 0;
		}
	}

	I->hdr[0].lpData = (LPSTR)I->buffer[0];
	I->hdr[0].dwBufferLength = I->buffer_size;
	I->hdr[0].dwBytesRecorded = 0;
	I->hdr[0].dwUser = 0;
	I->hdr[0].dwFlags = 0;
	I->hdr[0].dwLoops = 0;
	I->hdr[0].lpNext = 0;
	I->hdr[0].reserved = 0;

	result = (U16)waveInPrepareHeader( I->hWaveIn, (WAVEHDR*)&I->hdr[0], sizeof(WAVEHDR) );
	if( !result )
	{
		I->hdr[1].lpData = (LPSTR)I->buffer[1];
		I->hdr[1].dwBufferLength = I->buffer_size;
		I->hdr[1].dwBytesRecorded = 0;
		I->hdr[1].dwUser = 0;
		I->hdr[1].dwFlags = 0;
		I->hdr[1].dwLoops = 0;
		I->hdr[1].lpNext = 0;
		I->hdr[1].reserved = 0;

		result = (U16)waveInPrepareHeader( I->hWaveIn, (WAVEHDR*)&I->hdr[1], sizeof(WAVEHDR) );
	}

	if( result )
	{
		wsprintfA( AIL_error, "waveInPrepareHeader() failed, code = 0x%X\n", result );
		AIL_close_input( (U32)I );
		return 0;
	}

	// Unsigned 8-bit data is silent at its midpoint.
	if( wf.wBitsPerSample == 16 )
		I->silence = 0;
	else
		I->silence = 0x80;

	clear_buffer( I, 0 );
	clear_buffer( I, 1 );

	AIL_set_timer_frequency( I->timer, 200 );
	AIL_set_timer_user( I->timer, (U32)I );
	AIL_start_timer( I->timer );

	return (U32)I;
}

// FUNCTION: MSS32 0x21133d20
void AILCALL AIL_API_close_input( U32 input )
{
	HDIGINPUT I = (HDIGINPUT)input;
	S32 i;

	if( I->timer != -1 )
	{
		AIL_stop_timer( I->timer );
		AIL_release_timer_handle( I->timer );
		I->timer = -1;
	}

	if( I->hWaveIn )
	{
		AIL_set_input_state( input, 0 );

		waveInUnprepareHeader( I->hWaveIn, (WAVEHDR*)&I->hdr[0], sizeof(WAVEHDR) );
		waveInUnprepareHeader( I->hWaveIn, (WAVEHDR*)&I->hdr[1], sizeof(WAVEHDR) );
		waveInClose( I->hWaveIn );
		I->hWaveIn = 0;
	}

	for( i = 0; i < 2; i++ )
	{
		if( I->buffer[i] )
		{
			free( I->buffer[i] );
			I->buffer[i] = 0;
		}
	}
}

// FUNCTION: MSS32 0x21133db0
U32 AILCALL AIL_API_input_info( U32 input )
{
	return (U32)&((HDIGINPUT)input)->info;
}

// FUNCTION: MSS32 0x21133dc0
S32 AILCALL AIL_API_set_input_state( U32 input, S32 enable )
{
	HDIGINPUT I = (HDIGINPUT)input;
	U16 result;
	U32 timeout;

	if( I->input_enabled == enable )
		return I->input_enabled;

	if( enable )
	{
		I->hdr[0].dwBytesRecorded = 0;
		result = (U16)waveInAddBuffer( I->hWaveIn, (WAVEHDR*)&I->hdr[0], sizeof(WAVEHDR) );
		if( result )
			goto add_failed;

		I->hdr[0].dwUser |= HDR_QUEUED;

		I->hdr[1].dwBytesRecorded = 0;
		result = (U16)waveInAddBuffer( I->hWaveIn, (WAVEHDR*)&I->hdr[1], sizeof(WAVEHDR) );
		if( result )
		{
			wsprintfA( AIL_error, "waveInAddBuffer() failed, code = 0x%X\n", result );
			return 0;
		}

		I->hdr[1].dwUser |= HDR_QUEUED;

		result = (U16)waveInStart( I->hWaveIn );
		if( result )
		{
			wsprintfA( AIL_error, "waveInStart() failed, code = 0x%X\n", result );
			return 0;
		}

		I->device_active = 1;
		I->input_enabled = 1;
		return 1;

	add_failed:
		wsprintfA( AIL_error, "waveInAddBuffer() failed, code = 0x%X\n", result );
		return 0;
	}

	// Stop queueing, and give waveIn a second to hand back what it has.
	I->device_active = 0;

	waveInReset( I->hWaveIn );

	timeout = AIL_ms_count() + 1000;

	while( timeout > AIL_ms_count() )
	{
		Sleep( 1 );

		if( ( !( I->hdr[0].dwUser & HDR_QUEUED ) || ( I->hdr[0].dwFlags & WHDR_DONE ) ) &&
			( !( I->hdr[1].dwUser & HDR_QUEUED ) || ( I->hdr[1].dwFlags & WHDR_DONE ) ) )
			break;
	}

	I->input_enabled = 0;
	return 1;
}
