/*=============================================================================
	mssquick.c: the Quick API.

	One call opens the drivers; files are loaded whole, their type found
	from the data, and played on a sample or a sequence as the type asks.
	XMIDI files may carry their own DLS instruments, loaded into the DLS
	synthesizer when there is one.
=============================================================================*/

#include "mssint.h"

#define DLS_GM_PASSTHROUGH		28		// play on the MIDI device what DLS lacks

// AIL_file_type's answers.
#define AILFILETYPE_PCM_WAV		1
#define AILFILETYPE_ADPCM_WAV	2
#define AILFILETYPE_VOC			4
#define AILFILETYPE_MIDI		5
#define AILFILETYPE_XMIDI		6
#define AILFILETYPE_XMIDI_DLS	7
#define AILFILETYPE_XMIDI_MLS	8
#define AILFILETYPE_MPEG_L3		13

// What a loaded file plays on.
#define QTYPE_SEQUENCE			1
#define QTYPE_SAMPLE			2
#define QTYPE_MP3				4

#define QSTAT_DONE				1
#define QSTAT_LOADED			2
#define QSTAT_PLAYING			3

typedef struct _AUDIO
{
	void*			data;
	S32				size;
	S32				type;
	U32				handle;			// the sample or sequence playing it
	S32				status;
	struct _AUDIO*	next;
	S32				speed;
	S32				volume;
	S32				extravol;
	F32				reverb_level;
	F32				reverb_reflect;
	F32				reverb_damp;
	U32				dls_id;			// its instruments in the DLS synthesizer
	void*			dls_mem;		// those instruments, unpacked
	void*			dls_ptr;		// or still in the file image
	S32				milliseconds;	// where the next play starts
	S32				length;
	S32				user_data;		// the image is the caller's
} AUDIO;

static HDIGDRIVER		dig;
static U32				dls;
static HMDIDRIVER		mdi;
static PCMWAVEFORMAT	wf;
static AUDIO*			audios;			// every loaded file
static S32				started;		// 2: we started Miles, too

// FUNCTION: MSS32 0x21121a20
S32 AILCALL AIL_API_quick_startup( S32 use_digital, S32 use_MIDI, S32 output_rate, S32 output_bits, S32 output_channels )
{
	if( started )
		return 0;

	if( !use_digital && !use_MIDI )
		return 0;

	started = AIL_startup() ? 2 : 1;

	mdi = 0;
	dig = 0;

	if( !output_rate )
		output_rate = 22050;

	if( !output_bits )
		output_bits = 8;

	if( !output_channels )
		output_channels = 1;

	wf.wBitsPerSample = (U16)output_bits;
	wf.wf.nChannels = (U16)output_channels;
	wf.wf.nSamplesPerSec = output_rate;
	wf.wf.wFormatTag = WAVE_FORMAT_PCM;
	wf.wf.nBlockAlign = (U16)( ( wf.wBitsPerSample / 8 ) * output_channels );
	wf.wf.nAvgBytesPerSec = wf.wf.nBlockAlign * output_rate;

	if( use_digital )
	{
		// DirectSound first, unless it is emulated.
		if( !AIL_get_preference( DIG_USE_WAVEOUT ) && use_digital != 2 && !AIL_waveOutOpen( &dig, 0, -1, &wf ) )
		{
			if( !dig->emulated_ds )
				goto open_MIDI;

			AIL_waveOutClose( dig );
			dig = 0;
		}

		AIL_set_preference( DIG_USE_WAVEOUT, 1 );

		if( AIL_waveOutOpen( &dig, 0, -1, &wf ) )
		{
			if( started == 2 )
				AIL_shutdown();

			started = 0;
			return 0;
		}
	}

open_MIDI:
	if( use_MIDI )
	{
		// The low byte of use_MIDI picks the kind of MIDI output.
		if( AIL_midiOutOpen( &mdi, 0, ( ( use_MIDI & 0xFF ) == 3 ) ? MIDI_NULL_DRIVER : MIDI_MAPPER ) )
			goto fail;

		if( ( use_MIDI & 0xFF ) == 4 || ( use_MIDI & 0xFF ) == 5 || ( use_MIDI & 0xFF ) == 2 || ( use_MIDI & 0xFF ) == 3 )
		{
			dls = AIL_DLS_open( (U32)mdi, (U32)dig, ( ( use_MIDI & 0xFF ) == 4 ) ? "vort_dls.dll" : ( ( ( use_MIDI & 0xFF ) == 5 ) ? "s3base.dll" : 0 ), 0, output_rate, output_bits, output_channels );
			if( !dls )
			{
				AIL_midiOutClose( mdi );
				mdi = 0;

			fail:
				if( dig )
					AIL_waveOutClose( dig );

				dig = 0;

				if( started == 2 )
					AIL_shutdown();

				started = 0;
				return 0;
			}
		}
	}

	return 1;
}

// FUNCTION: MSS32 0x21121c40
void AILCALL AIL_API_quick_shutdown( void )
{
	if( !started )
		return;

	if( !mdi && !dig )
		return;

	while( audios )
		AIL_quick_unload( (U32)audios );

	if( dls )
	{
		AIL_DLS_close( dls, 0 );
		dls = 0;
	}

	if( mdi )
	{
		AIL_midiOutClose( mdi );
		mdi = 0;
	}

	if( dig )
	{
		AIL_waveOutClose( dig );
		dig = 0;
	}

	if( started == 2 )
		AIL_shutdown();

	started = 0;
}

// FUNCTION: MSS32 0x21121cd0
void AILCALL AIL_API_quick_handles( U32 pdig, U32 pmdi, U32 pdls )
{
	if( pdig )
		*(HDIGDRIVER*)pdig = dig;

	if( pmdi )
		*(HMDIDRIVER*)pmdi = mdi;

	if( pdls )
		*(U32*)pdls = dls;
}

static AUDIO* quick_prepare( AUDIO* A );

// FUNCTION: MSS32 0x21121d10
U32 AILCALL AIL_API_quick_load( const char* filename )
{
	AUDIO* A;

	A = (AUDIO*)AIL_mem_alloc_lock( sizeof(AUDIO) );
	if( !A )
		return 0;

	memset( A, 0, sizeof(AUDIO) );

	A->data = AIL_file_read( filename, 0 );
	A->size = AIL_file_size( filename );

	return (U32)quick_prepare( A );
}

// Finds what a loaded file is and readies it to play.
// FUNCTION: MSS32 0x21121d50
static AUDIO* quick_prepare( AUDIO* A )
{
	S32 type;

	A->handle = 0;

	if( !A->data )
	{
		AIL_quick_unload( (U32)A );
		return 0;
	}

	type = AIL_file_type( (U32)A->data, A->size );

	switch( type )
	{
		case AILFILETYPE_PCM_WAV:
		case AILFILETYPE_ADPCM_WAV:
		case AILFILETYPE_VOC:
			A->type = QTYPE_SAMPLE;
			break;

		case AILFILETYPE_MPEG_L3:
			A->type = QTYPE_MP3;
			break;

		case AILFILETYPE_MIDI:
		{
			void* xmi;
			U32 xmi_size;

			if( AIL_MIDI_to_XMI( (U32)A->data, A->size, (U32)&xmi, (U32)&xmi_size, 2 ) )
			{
				if( !A->user_data )
					AIL_mem_free_lock( A->data );

				A->data = xmi;
				A->size = xmi_size;
			}
			else
			{
				AIL_quick_unload( (U32)A );
				return 0;
			}
		}

		case AILFILETYPE_XMIDI:
		case AILFILETYPE_XMIDI_DLS:
		case AILFILETYPE_XMIDI_MLS:
			A->type = QTYPE_SEQUENCE;
			break;

		default:
			AIL_quick_unload( (U32)A );
			AIL_set_error( "Unknown file type." );
			return 0;
	}

	if( A->type == QTYPE_SEQUENCE )
	{
		if( !mdi )
		{
			AIL_quick_unload( (U32)A );
			AIL_set_error( "XMIDI support not enabled." );
			return 0;
		}

		if( dls && !A->dls_mem && !A->dls_ptr && ( type == AILFILETYPE_XMIDI_DLS || type == AILFILETYPE_XMIDI_MLS ) )
		{
			if( type == AILFILETYPE_XMIDI_MLS )
			{
				AIL_extract_DLS( (U32)A->data, A->size, 0, 0, (U32)&A->dls_mem, 0, 0 );

				if( A->dls_mem && !A->user_data )
				{
					void* xmi;

					AIL_extract_DLS( (U32)A->data, A->size, (U32)&xmi, 0, 0, 0, 0 );
					AIL_mem_free_lock( A->data );
					A->data = xmi;
				}
			}
			else
				AIL_find_DLS( (U32)A->data, A->size, 0, 0, (U32)&A->dls_ptr, 0 );

			if( A->dls_mem )
				A->dls_id = AIL_DLS_load_memory( dls, (U32)A->dls_mem, 0 );
			else if( A->dls_ptr )
				A->dls_id = AIL_DLS_load_memory( dls, (U32)A->dls_ptr, 0 );

			AIL_set_preference( DLS_GM_PASSTHROUGH, 0 );
		}
		else
		{
			AIL_set_preference( DLS_GM_PASSTHROUGH, 1 );
		}
	}

	if( ( A->type == QTYPE_SAMPLE || A->type == QTYPE_MP3 ) && !dig )
	{
		AIL_quick_unload( (U32)A );
		AIL_set_error( "Digital support not enabled." );
		return 0;
	}

	A->speed = -1;
	A->volume = -1;
	A->extravol = -1;
	A->status = QSTAT_LOADED;
	A->reverb_level = -1.0F;

	A->next = audios;
	audios = A;

	return A;
}

// FUNCTION: MSS32 0x21121f90
U32 AILCALL AIL_API_quick_load_mem( U32 mem, U32 size )
{
	AUDIO* A;

	if( !mem )
		return 0;

	A = (AUDIO*)AIL_mem_alloc_lock( sizeof(AUDIO) );
	if( !A )
		return 0;

	memset( A, 0, sizeof(AUDIO) );

	A->data = (void*)mem;
	A->size = size;
	A->user_data = 1;

	return (U32)quick_prepare( A );
}

// FUNCTION: MSS32 0x21121fe0
U32 AILCALL AIL_API_quick_copy( U32 audio )
{
	AUDIO* src = (AUDIO*)audio;
	AUDIO* A;

	A = (AUDIO*)AIL_mem_alloc_lock( sizeof(AUDIO) );
	if( !A )
		return 0;

	memset( A, 0, sizeof(AUDIO) );

	A->data = src->data;
	A->size = src->size;
	A->user_data = src->user_data;
	A->dls_mem = src->dls_mem;
	A->dls_ptr = src->dls_ptr;
	A->dls_id = src->dls_id;

	return (U32)quick_prepare( A );
}

// FUNCTION: MSS32 0x21122030
void AILCALL AIL_API_quick_unload( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;
	AUDIO* a;

	if( !A )
		return;

	AIL_lock();

	if( A->handle )
	{
		switch( A->type )
		{
			case QTYPE_SEQUENCE:
				AIL_end_sequence( (HSEQUENCE)A->handle );
				break;

			case QTYPE_SAMPLE:
			case QTYPE_MP3:
				AIL_end_sample( (HSAMPLE)A->handle );
				break;
		}

		A->handle = 0;
	}

	AIL_unlock();

	if( A->data )
	{
		// Copies share the data: free it with the last one.
		for( a = audios; a; a = a->next )
		{
			if( a->data == A->data && a != A )
				goto shared;
		}

		if( !A->user_data )
			AIL_mem_free_lock( A->data );

		if( A->dls_id )
			AIL_DLS_unload( dls, A->dls_id );

		if( A->dls_mem )
			AIL_mem_free_lock( A->dls_mem );

	shared:
		A->data = 0;
	}

	if( A == audios )
	{
		audios = A->next;
		AIL_mem_free_lock( A );
		return;
	}

	for( a = audios; a; a = a->next )
	{
		if( A == a->next )
		{
			a->next = a->next->next;
			break;
		}
	}

	AIL_mem_free_lock( A );
}

static void AILCALLBACK quick_sequence_done( HSEQUENCE S );
static void AILCALLBACK quick_sample_done( HSAMPLE S );

// FUNCTION: MSS32 0x21122110
S32 AILCALL AIL_API_quick_play( U32 audio, S32 loop_count )
{
	AUDIO* A = (AUDIO*)audio;

	if( !A )
		return 0;

	if( A->handle )
		AIL_quick_halt( audio );

	switch( A->type )
	{
		case QTYPE_SEQUENCE:
			A->handle = (U32)AIL_allocate_sequence_handle( mdi );
			if( !A->handle )
				return 0;

			if( AIL_init_sequence( (HSEQUENCE)A->handle, A->data, 0 ) != 1 )
			{
				AIL_release_sequence_handle( (HSEQUENCE)A->handle );
				return 0;
			}

			AIL_set_sequence_user_data( (HSEQUENCE)A->handle, 0, (S32)A );
			AIL_register_sequence_callback( (HSEQUENCE)A->handle, quick_sequence_done );

			if( A->speed != -1 )
				AIL_set_sequence_tempo( (HSEQUENCE)A->handle, A->speed, 0 );

			if( A->volume != -1 )
				AIL_set_sequence_volume( (HSEQUENCE)A->handle, A->volume, ( A->extravol == -1 ) ? 0 : A->extravol );

			if( A->reverb_level != -1.0F && dls )
				AIL_DLS_set_reverb( dls, A->reverb_level, A->reverb_reflect, A->reverb_damp );

			AIL_set_sequence_loop_count( (HSEQUENCE)A->handle, loop_count );

			A->status = QSTAT_PLAYING;

			if( A->milliseconds )
			{
				AIL_set_sequence_ms_position( (HSEQUENCE)A->handle, A->milliseconds );
				A->milliseconds = 0;
				AIL_resume_sequence( (HSEQUENCE)A->handle );
				return 1;
			}

			AIL_start_sequence( (HSEQUENCE)A->handle );
			return 1;

		case QTYPE_SAMPLE:
		case QTYPE_MP3:
			A->handle = (U32)AIL_allocate_sample_handle( dig );
			if( !A->handle )
				return 0;

			AIL_init_sample( (HSAMPLE)A->handle );

			if( A->type == QTYPE_SAMPLE )
			{
				if( !AIL_set_sample_file( (HSAMPLE)A->handle, A->data, -1 ) )
				{
					AIL_release_sample_handle( (HSAMPLE)A->handle );
					return 0;
				}
			}
			else
			{
				if( !AIL_set_named_sample_file( (HSAMPLE)A->handle, ".MP3", A->data, A->size, -1 ) )
				{
					AIL_release_sample_handle( (HSAMPLE)A->handle );
					return 0;
				}
			}

			AIL_set_sample_user_data( (HSAMPLE)A->handle, 0, (S32)A );
			AIL_register_EOS_callback( (HSAMPLE)A->handle, quick_sample_done );

			if( A->speed != -1 )
				AIL_set_sample_playback_rate( (HSAMPLE)A->handle, A->speed );

			if( A->volume != -1 )
				AIL_set_sample_volume( (HSAMPLE)A->handle, A->volume );

			if( A->reverb_level != -1.0F )
				AIL_set_sample_reverb( (HSAMPLE)A->handle, A->reverb_level, A->reverb_reflect, A->reverb_damp );

			if( A->extravol != -1 )
				AIL_set_sample_pan( (HSAMPLE)A->handle, A->extravol );

			AIL_set_sample_loop_count( (HSAMPLE)A->handle, loop_count );

			A->status = QSTAT_PLAYING;

			if( A->milliseconds )
			{
				AIL_set_sample_ms_position( (HSAMPLE)A->handle, A->milliseconds );
				A->milliseconds = 0;
				AIL_resume_sample( (HSAMPLE)A->handle );
				return 1;
			}

			AIL_start_sample( (HSAMPLE)A->handle );
			return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x21122380
static void AILCALLBACK quick_sequence_done( HSEQUENCE S )
{
	( (AUDIO*)AIL_sequence_user_data( S, 0 ) )->handle = 0;
	( (AUDIO*)AIL_sequence_user_data( S, 0 ) )->status = QSTAT_DONE;

	AIL_release_sequence_handle( S );
}

// FUNCTION: MSS32 0x211223b0
static void AILCALLBACK quick_sample_done( HSAMPLE S )
{
	( (AUDIO*)AIL_sample_user_data( S, 0 ) )->handle = 0;
	( (AUDIO*)AIL_sample_user_data( S, 0 ) )->status = QSTAT_DONE;

	AIL_release_sample_handle( S );
}

// FUNCTION: MSS32 0x211223e0
void AILCALL AIL_API_quick_halt( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;

	if( !A )
		return;

	AIL_lock();

	if( A->handle )
	{
		switch( A->type )
		{
			case QTYPE_SEQUENCE:
				AIL_end_sequence( (HSEQUENCE)A->handle );
				break;

			case QTYPE_SAMPLE:
			case QTYPE_MP3:
				AIL_end_sample( (HSAMPLE)A->handle );
				break;
		}

		A->handle = 0;
	}

	AIL_unlock();
}

// FUNCTION: MSS32 0x21122430
U32 AILCALL AIL_API_quick_load_and_play( const char* filename, S32 loop_count, S32 wait_request )
{
	AUDIO* A;

	A = (AUDIO*)AIL_quick_load( filename );
	if( !A )
		return 0;

	if( !AIL_quick_play( (U32)A, loop_count ) )
	{
		AIL_quick_unload( (U32)A );
		return 0;
	}

	// Wait for it to end, unless it loops forever.
	if( wait_request && loop_count )
	{
		switch( A->type )
		{
			case QTYPE_SEQUENCE:
				AIL_ms_count();

				while( AIL_sequence_status( (HSEQUENCE)A->handle ) == SEQ_PLAYING )
					Sleep( 1 );
				break;

			case QTYPE_SAMPLE:
			case QTYPE_MP3:
				AIL_ms_count();

				while( AIL_sample_status( (HSAMPLE)A->handle ) == SMP_PLAYING )
					Sleep( 1 );
				break;
		}
	}

	return (U32)A;
}

// FUNCTION: MSS32 0x211224f0
S32 AILCALL AIL_API_quick_status( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;

	if( !A )
		return QSTAT_DONE;

	return A->status;
}

// FUNCTION: MSS32 0x21122510
void AILCALL AIL_API_quick_set_speed( U32 audio, S32 speed )
{
	AUDIO* A = (AUDIO*)audio;

	if( A )
	{
		A->speed = speed;

		if( speed != -1 && AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					AIL_set_sequence_tempo( (HSEQUENCE)A->handle, A->speed, 0 );
					break;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					AIL_set_sample_playback_rate( (HSAMPLE)A->handle, A->speed );
					break;
			}
		}
	}
}

// FUNCTION: MSS32 0x21122570
void AILCALL AIL_API_quick_set_volume( U32 audio, S32 volume, S32 extravol )
{
	AUDIO* A = (AUDIO*)audio;

	if( A )
	{
		A->volume = volume;
		A->extravol = extravol;

		if( AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					if( A->volume != -1 )
						AIL_set_sequence_volume( (HSEQUENCE)A->handle, A->volume, ( A->extravol == -1 ) ? 0 : A->extravol );
					break;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					if( A->volume != -1 )
						AIL_set_sample_volume( (HSAMPLE)A->handle, A->volume );

					if( A->extravol != -1 )
						AIL_set_sample_pan( (HSAMPLE)A->handle, A->extravol );
					break;
			}
		}
	}
}

// FUNCTION: MSS32 0x211225f0
void AILCALL AIL_API_quick_set_reverb( U32 audio, F32 reverb_level, F32 reverb_reflect_time, F32 reverb_damping )
{
	AUDIO* A = (AUDIO*)audio;

	if( A )
	{
		A->reverb_level = reverb_level;
		A->reverb_reflect = reverb_reflect_time;
		A->reverb_damp = reverb_damping;

		if( AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					if( A->reverb_level != -1.0F && dls )
						AIL_DLS_set_reverb( dls, A->reverb_level, A->reverb_reflect, A->reverb_damp );
					break;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					AIL_set_sample_reverb( (HSAMPLE)A->handle, A->reverb_level, A->reverb_reflect, A->reverb_damp );
					break;
			}
		}
	}
}

// FUNCTION: MSS32 0x21122680
void AILCALL AIL_API_quick_set_ms_position( U32 audio, U32 milliseconds )
{
	AUDIO* A = (AUDIO*)audio;

	if( A )
	{
		A->milliseconds = milliseconds;

		if( AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					AIL_set_sequence_ms_position( (HSEQUENCE)A->handle, milliseconds );
					break;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					AIL_set_sample_ms_position( (HSAMPLE)A->handle, milliseconds );
					break;
			}
		}
	}
}

// FUNCTION: MSS32 0x211226d0
S32 AILCALL AIL_API_quick_ms_position( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;
	S32 pos;

	if( A )
	{
		if( AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					AIL_sequence_ms_position( (HSEQUENCE)A->handle, 0, &pos );
					return pos;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					AIL_sample_ms_position( (HSAMPLE)A->handle, 0, &pos );
					return pos;
			}
		}
		else
			return A->milliseconds;
	}

	return 0;
}

// FUNCTION: MSS32 0x21122730
S32 AILCALL AIL_API_quick_ms_length( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;
	S32 len;

	if( A )
	{
		if( AIL_quick_status( audio ) == QSTAT_PLAYING )
		{
			switch( A->type )
			{
				case QTYPE_SEQUENCE:
					AIL_sequence_ms_position( (HSEQUENCE)A->handle, &len, 0 );
					return len;

				case QTYPE_SAMPLE:
				case QTYPE_MP3:
					AIL_sample_ms_position( (HSAMPLE)A->handle, &len, 0 );
					return len;
			}
		}
		else
			return A->milliseconds;
	}

	return 0;
}

// FUNCTION: MSS32 0x21122790
S32 AILCALL AIL_API_quick_type( U32 audio )
{
	AUDIO* A = (AUDIO*)audio;

	if( A )
	{
		// XMIDI with its own instruments.
		if( A->type == QTYPE_SEQUENCE && A->dls_id )
			return 3;

		return A->type;
	}

	return 0;
}
