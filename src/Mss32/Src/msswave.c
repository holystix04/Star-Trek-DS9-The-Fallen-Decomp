/*=============================================================================
	msswave.c: the wave synthesizer.

	A wave synthesizer plays a MIDI driver's notes on digital samples. It
	takes over the driver's event callback: every channel voice message is
	logged in the synthesizer's own controller set, and notes start and stop
	samples of a wave library, an array of recorded instruments keyed by
	bank and patch. Pitch bend, volume, expression and pan follow the
	controllers of the note's channel.
=============================================================================*/

#include "mssint.h"

// One instrument of a wave library. The array ends with a bank of -1.
typedef struct
{
	S32		bank;
	S32		patch;
	S32		root_key;			// the note the recording plays at its own rate
	U32		file_offset;		// of the sample data, from the library's start
	U32		size;
	S32		format;
	U32		flags;
	S32		playback_rate;
} WAVE_ENTRY;

#define MAX_W_VOICES	16
#define MAX_W_ENTRIES	512

typedef struct
{
	HMDIDRIVER		mdi;
	HDIGDRIVER		dig;
	WAVE_ENTRY*		library;
	AILEVENTCB		prev_event_fn;		// the driver's callbacks before ours
	AILTIMBRECB		prev_timb_fn;
	CTRL_LOG		controls;
	WAVE_ENTRY*		wave[NUM_CHANS];	// each channel's current instrument
	HSAMPLE			S[MAX_W_VOICES];
	S32				n_voices;
	S32				chan[MAX_W_VOICES];	// what each voice plays
	S32				note[MAX_W_VOICES];
	S32				root[MAX_W_VOICES];
	S32				rate[MAX_W_VOICES];
	S32				vel[MAX_W_VOICES];
	U32				time[MAX_W_VOICES];	// when each voice started
	U32				event;
} WAVE_SYNTH;

// The frequency of each MIDI note, in Hz.
// GLOBAL: MSS32 0x2113e250
static const S32 pitch[128] =
{
	8, 17, 18, 19, 20, 21, 23, 24, 26, 27, 29, 30, 32, 34, 36, 38,
	41, 43, 46, 49, 51, 55, 58, 61, 65, 69, 73, 77, 82, 87, 92, 98,
	103, 110, 116, 123, 130, 138, 146, 155, 164, 174, 185, 196, 207, 220, 233, 247,
	261, 277, 293, 311, 329, 349, 370, 392, 415, 440, 466, 493, 523, 554, 587, 622,
	659, 698, 740, 784, 830, 880, 932, 987, 1046, 1108, 1174, 1244, 1318, 1396, 1480, 1568,
	1661, 1760, 1864, 1975, 2093, 2217, 2349, 2488, 2636, 2793, 2960, 3136, 3322, 3520, 3729, 3951,
	4186, 4435, 4699, 4977, 5273, 5587, 5920, 6272, 6644, 7040, 7459, 7902, 8372, 8870, 9398, 9955,
	10547, 11174, 11840, 12544, 13289, 14080, 14918, 15804, 16745, 17740, 18796, 19910, 21094, 22348, 23680, 25088
};

/*-----------------------------------------------------------------------------
	Voices.
-----------------------------------------------------------------------------*/

// The library entry of an instrument, or 0.
// FUNCTION: MSS32 0x2111a2d0
static WAVE_ENTRY* WAV_find( WAVE_ENTRY* list, S32 bank, S32 patch )
{
	S32 i;

	for( i = 0; i < MAX_W_ENTRIES; i++, list++ )
	{
		if( list->bank == -1 )
			break;

		if( list->bank == bank && list->patch == patch )
			return list;
	}

	return 0;
}

// FUNCTION: MSS32 0x2111a300
static void WAV_set_volume( WAVE_SYNTH* W, S32 voice )
{
	S32 ch;

	ch = W->chan[(U16)voice];

	AIL_set_sample_volume( W->S[voice], ( ( W->controls.exp[ch] * W->controls.vol[ch] ) / 127 * W->vel[voice] ) / 127 );
	AIL_set_sample_pan( W->S[voice], W->controls.pan[ch] );
}

// FUNCTION: MSS32 0x2111a380
static void WAV_set_pitch( WAVE_SYNTH* W, S32 voice )
{
	S32 ch;
	S32 bend;
	S32 note;
	S32 dir;
	S32 target;
	S32 base;
	S32 freq;
	S32 root;
	S32 rate;

	ch = W->chan[voice];
	bend = ( W->controls.pitch_h[ch] << 7 ) | W->controls.pitch_l[ch];
	note = W->note[voice];
	root = W->root[voice];
	rate = W->rate[voice];

	if( bend > 0x2000 )
	{
		bend -= 0x1FFF;
		dir = 1;
	}
	else if( bend < 0x2000 )
	{
		bend = 0x2000 - bend;
		dir = -1;
	}
	else
	{
		bend = 0;
		dir = 0;
	}

	target = W->controls.bend_range[ch] * dir + note;

	if( target < 0 )
		target = 0;
	else if( target > 127 )
		target = 127;

	base = pitch[note];
	freq = ( ( pitch[target] - base ) * bend ) / 8192 + base;

	// Channel 10 is percussion: its samples keep their own pitch, and only
	// the bend applies.
	if( ch != 9 )
		rate = ( ( base * rate ) / pitch[root] * freq ) / base;
	else
		rate = ( freq * rate ) / base;

	AIL_set_sample_playback_rate( W->S[voice], rate );
}

/*-----------------------------------------------------------------------------
	The driver's callbacks.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x2111a450
static S32 AILCALLBACK WAV_timbre_callback( HMDIDRIVER mdi, S32 bank, S32 patch )
{
	WAVE_SYNTH* W = (WAVE_SYNTH*)mdi->system_data[0];

	return WAV_find( W->library, bank, patch ) != 0;
}

static void WAV_write_log( CTRL_LOG* log, S32 status, S32 data_1, S32 data_2 );

// FUNCTION: MSS32 0x2111a480
static S32 AILCALLBACK WAV_event_callback( HMDIDRIVER mdi, HSEQUENCE S, S32 status, S32 data_1, S32 data_2 )
{
	WAVE_SYNTH* W;
	S32 st;
	S32 ch;
	S32 i;
	S32 j;
	U32 oldest;
	WAVE_ENTRY* wave;

	W = (WAVE_SYNTH*)mdi->system_data[0];

	st = status & 0xF0;
	ch = status & 0x0F;

	if( st == 0xB0 || st == 0xC0 || st == 0xE0 )
		WAV_write_log( &W->controls, status, data_1, data_2 );

	// A note on at velocity 0 is a note off.
	if( st == 0x90 && !data_2 )
		st = 0x80;

	switch( st )
	{
		case 0xB0:
			switch( data_1 )
			{
				case 0x07:
				case 0x0A:
				case 0x0B:
					for( i = 0; i < W->n_voices; i++ )
					{
						if( W->chan[i] == ch && AIL_sample_status( W->S[i] ) == SMP_PLAYING )
							WAV_set_volume( W, i );
					}
					break;

				case 0x06:
					// A new bend range.
					for( i = 0; i < W->n_voices; i++ )
					{
						if( W->chan[i] == ch && AIL_sample_status( W->S[i] ) == SMP_PLAYING )
							WAV_set_pitch( W, i );
					}
					break;

				case 0x7B:
					// All notes off.
					for( i = 0; i < W->n_voices; i++ )
					{
						if( W->chan[i] == ch && AIL_sample_status( W->S[i] ) == SMP_PLAYING )
							AIL_end_sample( W->S[i] );
					}
					break;
			}
			break;

		case 0xC0:
			W->wave[ch] = WAV_find( W->library, W->controls.bank[ch], data_1 );
			break;

		case 0xE0:
			for( i = 0; i < W->n_voices; i++ )
			{
				if( W->chan[i] == ch && AIL_sample_status( W->S[i] ) == SMP_PLAYING )
					WAV_set_pitch( W, i );
			}
			break;

		case 0x90:
			// The percussion channel picks its instrument by note.
			if( ch == 9 )
				W->wave[9] = WAV_find( W->library, 127, data_1 );

			wave = W->wave[ch];
			if( !wave )
				break;

			// A free voice, or else the oldest one.
			for( i = 0; i < W->n_voices; i++ )
			{
				if( AIL_sample_status( W->S[i] ) == SMP_DONE )
					break;
			}

			if( i == W->n_voices )
			{
				oldest = 0xFFFFFFFF;

				for( j = 0; j < W->n_voices; j++ )
				{
					if( W->time[j] <= oldest )
					{
						oldest = W->time[j];
						i = j;
					}
				}

				AIL_end_sample( W->S[i] );
			}

			W->chan[i] = ch;
			W->note[i] = data_1;
			W->root[i] = W->wave[ch]->root_key;
			W->rate[i] = W->wave[ch]->playback_rate;
			W->vel[i] = data_2;
			W->time[i] = W->event++;

			AIL_init_sample( W->S[i] );
			AIL_set_sample_type( W->S[i], W->wave[ch]->format, W->wave[ch]->flags );
			AIL_set_sample_address( W->S[i], (U8*)W->library + W->wave[ch]->file_offset, W->wave[ch]->size );

			WAV_set_pitch( W, i );
			WAV_set_volume( W, i );

			AIL_start_sample( W->S[i] );
			return 1;

		case 0x80:
			if( ch == 9 )
				break;

			for( i = 0; i < W->n_voices; i++ )
			{
				if( W->chan[i] == ch && W->note[i] == data_1 && AIL_sample_status( W->S[i] ) == SMP_PLAYING )
				{
					AIL_end_sample( W->S[i] );
					return 1;
				}
			}
			break;
	}

	return 0;
}

// The controllers the synthesizer follows.
// FUNCTION: MSS32 0x2111a930
static void WAV_write_log( CTRL_LOG* log, S32 status, S32 data_1, S32 data_2 )
{
	S32 st;
	S32 ch;

	st = status & 0xF0;
	ch = status & 0x0F;

	switch( st )
	{
		case 0xB0:
			switch( data_1 )
			{
				case 0x6E:	log->c_lock[ch]		= (S8)data_2;	break;
				case 0x6F:	log->c_prot[ch]		= (S8)data_2;	break;
				case 0x70:	log->c_v_prot[ch]	= (S8)data_2;	break;
				case 0x72:	log->bank[ch]		= (S8)data_2;	break;
				case 0x73:	log->indirect[ch]	= (S8)data_2;	break;
				case 0x77:	log->callback[ch]	= (S8)data_2;	break;
				case 0x01:	log->mod[ch]		= (S8)data_2;	break;
				case 0x07:	log->vol[ch]		= (S8)data_2;	break;
				case 0x0A:	log->pan[ch]		= (S8)data_2;	break;
				case 0x0B:	log->exp[ch]		= (S8)data_2;	break;
				case 0x40:	log->sus[ch]		= (S8)data_2;	break;
				case 0x5B:	log->reverb[ch]		= (S8)data_2;	break;
				case 0x5D:	log->chorus[ch]		= (S8)data_2;	break;
				case 0x06:	log->bend_range[ch]	= (S8)data_2;	break;
			}
			break;

		case 0xC0:
			log->program[ch] = (S8)data_1;
			break;

		case 0xE0:
			log->pitch_l[ch] = (S8)data_1;
			log->pitch_h[ch] = (S8)data_2;
			break;
	}
}

/*-----------------------------------------------------------------------------
	Creation.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x2111ab30
U32 AILCALL AIL_API_create_wave_synthesizer( U32 dig, U32 mdi, U32 wave_lib, S32 polyphony )
{
	WAVE_SYNTH* W;
	S32 i;

	W = (WAVE_SYNTH*)AIL_mem_alloc_lock( sizeof(WAVE_SYNTH) );
	if( !W )
	{
		AIL_set_error( "Insufficient memory for HWAVESYNTH descriptor." );
		return 0;
	}

	W->dig = (HDIGDRIVER)dig;
	W->mdi = (HMDIDRIVER)mdi;
	W->library = (WAVE_ENTRY*)wave_lib;

	( (HMDIDRIVER)mdi )->system_data[0] = (U32)W;

	for( i = 0; i < NUM_CHANS; i++ )
	{
		W->controls.program[i] = 0;
		W->controls.pitch_l[i] = 0;
		W->controls.pitch_h[i] = 0x40;
		W->controls.bank[i] = 0;
		W->controls.vol[i] = 127;
		W->controls.pan[i] = 64;
		W->controls.exp[i] = 127;
		W->controls.bend_range[i] = AIL_preference[MDI_DEFAULT_BEND_RANGE];
	}

	for( W->n_voices = 0; W->n_voices < min( MAX_W_VOICES, polyphony ); W->n_voices++ )
	{
		W->S[W->n_voices] = AIL_allocate_sample_handle( W->dig );

		if( !W->S[W->n_voices] )
		{
			AIL_set_error( "Could not allocate enough SAMPLE handles." );

			while( --W->n_voices >= 0 )
				AIL_release_sample_handle( W->S[W->n_voices] );

			AIL_mem_free_lock( W );
			return 0;
		}
	}

	W->prev_event_fn = AIL_register_event_callback( (HMDIDRIVER)mdi, WAV_event_callback );
	W->prev_timb_fn = AIL_register_timbre_callback( (HMDIDRIVER)mdi, WAV_timbre_callback );

	for( i = 0; i < NUM_CHANS; i++ )
		W->wave[i] = 0;

	for( i = 0; i < W->n_voices; i++ )
		W->chan[i] = -1;

	W->event = 0;

	return (U32)W;
}

// FUNCTION: MSS32 0x2111acb0
void AILCALL AIL_API_destroy_wave_synthesizer( U32 wave_synth )
{
	WAVE_SYNTH* W = (WAVE_SYNTH*)wave_synth;
	S32 i;

	if( !W )
		return;

	for( i = 0; i < W->n_voices; i++ )
		AIL_release_sample_handle( W->S[i] );

	AIL_register_event_callback( W->mdi, W->prev_event_fn );
	AIL_register_timbre_callback( W->mdi, W->prev_timb_fn );

	AIL_mem_free_lock( W );
}
