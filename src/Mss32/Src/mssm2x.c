/*=============================================================================
	mssm2x.c: standard MIDI files to XMIDI.

	The tracks of the MIDI file are merged into one stream of events, timed
	in intervals of the MIDI service rate instead of MIDI ticks. Note-ons
	carry their own durations, so note-offs are dropped; patch changes and
	bank selects are collected into a TIMB chunk and controller 120 marks
	into an RBRN chunk.

	A fatal error anywhere in the conversion longjmps back to the entry
	point, which frees what it has made and fails.
=============================================================================*/

#include "mssint.h"
#include <setjmp.h>

// The memory files of mssutil.c.
typedef struct MEMDUMP_ MEMDUMP;

MEMDUMP* MEM_open( void );
S32 MEM_close( MEMDUMP* m, void** data, U32* size );
U32 MEM_write( MEMDUMP* m, void const* src, U32 bytes );
U32 MEM_read( MEMDUMP* m, void* dest, U32 bytes );
U32 MEM_putc( MEMDUMP* m, char c );
U32 MEM_puts( MEMDUMP* m, const char* text );
U32 MEM_seek( MEMDUMP* m, U32 pos );
U32 MEM_size( MEMDUMP* m );
U32 MEM_pos( MEMDUMP* m );
S32 MEM_error( MEMDUMP* m );

#define MAX_TRACKS		64
#define MAX_EVENT		0x600
#define MAX_NOTES		32
#define MAX_BRANCHES	128
#define MAX_TIMBRES		16384
#define EVNT_SIZE		0x40000

// What can go wrong.
enum
{
	M2X_OK,
	M2X_NO_MEMORY,
	M2X_NOT_MIDI,
	M2X_EVENT_TOO_LONG,
	M2X_BAD_STATUS,
	M2X_BAD_EVENT,
	M2X_TOO_MANY_TRACKS,
	M2X_EVNT_FULL,
	M2X_UNPAIRED_NOTE,
	M2X_TOO_MANY_NOTES,
	M2X_TOO_MANY_BRANCHES,
	M2X_TOO_MANY_TIMBRES,
	M2X_DUPLICATE_BRANCH
};

#pragma pack( push, 1 )

// The MIDI file being read.
typedef struct
{
	const U8*	data;
	U32			size;
	U32			format;
	S32			tracks;
	U32			division;				// ticks per quarter note
	U32			tick_time;				// in units of 10 ns
	U8			event[MAX_EVENT];		// the current event as it goes out
	U32			event_len;
	U32			event_time;				// ticks since the last event
	U32			event_channel;
	S32			track;					// the current event's track
	const U8*	ptr[MAX_TRACKS];		// each track's read point
	U8			status[MAX_TRACKS];		// each track's running status
	U8			active[MAX_TRACKS];		// not yet at its end
	U32			time[MAX_TRACKS];		// ticks to each track's next event
} MIDI_READER;

// A chunk being built.
typedef struct
{
	U32			len;
	U32			size;
	const char*	tag;
	U8*			data;
	U8*			ptr;
} CHUNK;

typedef struct
{
	U16		marker;
	U32		offset;
} BRANCH;

typedef struct
{
	U8		patch;
	U8		bank;
} TIMBRE;

// The XMIDI sequence being written.
typedef struct
{
	U32			interval;				// one service interval, in 10 ns
	double			time;					// MIDI time not yet counted
	U32			intervals;				// since the start
	U32			delay;					// to the next event
	U8			note_channel[MAX_NOTES];	// 0xFF when free
	U8			note_key[MAX_NOTES];
	U32			note_start[MAX_NOTES];
	U8*			note_duration[MAX_NOTES];	// just after its place in EVNT
	U8			bank[16];				// each channel's patch bank
	U32			key_bank[16];			// banks of keyed timbres (percussion)
	U32			rate;					// the service rate
	U16			branches;
	BRANCH		branch[MAX_BRANCHES];
	U16			timbres;
	TIMBRE		timbre[MAX_TIMBRES];
	CHUNK		evnt;
} XMI_WRITER;

#pragma pack( pop )

// Where the conversion goes back to when it fails.
// GLOBAL: MSS32 0x21151df0
static jmp_buf M2X_env;

// GLOBAL: MSS32 0x21151e30
static U32 M2X_form_size;

// Errors that only lose a note or a marker don't stop the conversion.
// GLOBAL: MSS32 0x21151e34
static S32 M2X_tolerant;

// GLOBAL: MSS32 0x21151e38
static U8 M2X_buffer[512];

// GLOBAL: MSS32 0x21152038
static U32 M2X_cat_size;

static U32 swap32( U32 x );

// Sets the error for a result; unless the conversion can go on, fails it.
// FUNCTION: MSS32 0x21129770
static void check( S32 result, S32 why )
{
	if( !result )
		return;

	switch( result )
	{
		case M2X_NO_MEMORY:
			switch( why )
			{
				case 2:
					AIL_set_error( "Out of memory." );
					break;

				default:
					AIL_set_error( "Undefined file error." );
					break;
			}
			break;

		case M2X_NOT_MIDI:
			AIL_set_error( "File not a standard MIDI file." );
			break;

		case M2X_EVENT_TOO_LONG:
			AIL_set_error( "MIDI event too long in file." );
			break;

		case M2X_BAD_STATUS:
			AIL_set_error( "Illegal MIDI status byte in file." );
			break;

		case M2X_BAD_EVENT:
			AIL_set_error( "Illegal MIDI event in file." );
			break;

		case M2X_TOO_MANY_TRACKS:
			AIL_set_error( "Too many tracks in MIDI file." );
			break;

		case M2X_EVNT_FULL:
			AIL_set_error( "Insufficient memory to convert." );
			break;

		case M2X_UNPAIRED_NOTE:
			AIL_set_error( "Unpaired MIDI note-on event in file." );
			if( M2X_tolerant )
				return;
			break;

		case M2X_TOO_MANY_NOTES:
			AIL_set_error( "Too many simultaneous notes in file." );
			if( M2X_tolerant )
				return;
			break;

		case M2X_TOO_MANY_BRANCHES:
			AIL_set_error( "Too many branch point controllers in file." );
			if( M2X_tolerant )
				return;
			break;

		case M2X_TOO_MANY_TIMBRES:
			AIL_set_error( "Too many timbre request controller pairs in file." );
			break;

		case M2X_DUPLICATE_BRANCH:
			AIL_set_error( "Duplicate branch point controller in file." );
			if( M2X_tolerant )
				return;
			break;
	}

	longjmp( M2X_env, 1 );
}

// Starts a CAT chunk; its size is filled in by end_cat.
// FUNCTION: MSS32 0x21129880
static S32 begin_cat( MEMDUMP* m, const char* type )
{
	MEM_puts( m, "CAT " );
	MEM_write( m, &M2X_cat_size, 4 );
	MEM_puts( m, type );

	return !MEM_error( m );
}

// FUNCTION: MSS32 0x211298c0
static void end_cat( MEMDUMP* m, U32 start )
{
	M2X_form_size = swap32( MEM_pos( m ) + 4 - start );

	MEM_seek( m, start - 8 );
	MEM_write( m, &M2X_form_size, 4 );
}

// FUNCTION: MSS32 0x21129900
static U32 swap32( U32 x )
{
	return ( ( x & 0xFF ) << 24 ) + ( ( x & 0xFF00 ) << 8 ) + ( ( x >> 8 ) & 0xFF00 ) + ( x >> 24 );
}

// FUNCTION: MSS32 0x21129930
static S32 chunk_reset( CHUNK* c )
{
	c->ptr = c->data;
	c->len = 0;
	return 0;
}

// FUNCTION: MSS32 0x21129940
static S32 write_chunk( MEMDUMP* m, CHUNK* c )
{
	U32 len = c->len;
	U8* data = c->data;
	U32 size;

	size = swap32( len + ( len & 1 ) );

	MEM_puts( m, c->tag );
	MEM_write( m, &size, 4 );
	MEM_write( m, data, len );

	if( size & 1 )
		MEM_putc( m, 0 );

	return !MEM_error( m );
}

// Writes a FORM chunk holding what another memory file has.
// FUNCTION: MSS32 0x211299b0
static S32 write_form( MEMDUMP* m, const char* type, MEMDUMP* src )
{
	U32 len;
	U32 size;

	MEM_seek( src, 0 );
	len = MEM_size( src );

	size = swap32( len + ( len & 1 ) + 4 );

	MEM_puts( m, "FORM" );
	MEM_write( m, &size, 4 );
	MEM_puts( m, type );

	size = len;

	while( len > sizeof(M2X_buffer) )
	{
		MEM_read( src, M2X_buffer, sizeof(M2X_buffer) );
		MEM_write( m, M2X_buffer, sizeof(M2X_buffer) );
		len -= sizeof(M2X_buffer);
	}

	MEM_read( src, M2X_buffer, len );
	MEM_write( m, M2X_buffer, len );

	if( size & 1 )
		MEM_putc( m, 0 );

	return !MEM_error( m );
}

// FUNCTION: MSS32 0x21129a80
static void chunk_putc( U32 c, CHUNK* chunk )
{
	*chunk->ptr++ = (U8)c;
	chunk->len++;
}

// FUNCTION: MSS32 0x21129aa0
static U32 next_byte( MIDI_READER* M, S32 track )
{
	return *M->ptr[track]++;
}

// FUNCTION: MSS32 0x21129ac0
static U32 peek_byte( MIDI_READER* M, S32 track )
{
	return *M->ptr[track];
}

// FUNCTION: MSS32 0x21129ad0
static U32 read_VLN( MIDI_READER* M, S32 track )
{
	U32 value = 0;
	U32 b;
	S32 i;

	for( i = 4; i; i-- )
	{
		b = next_byte( M, track );
		value = ( value << 7 ) | ( b & 0x7F );

		if( !( b & 0x80 ) )
			break;
	}

	return value;
}

// FUNCTION: MSS32 0x21129b00
static U32 VLN_size( U32 value )
{
	U32 n = 0;

	do
	{
		n++;
		value >>= 7;
	}
	while( value );

	return n;
}

// FUNCTION: MSS32 0x21129b10
static U32 write_VLN( U32 value, U8* dest )
{
	U8 out[4];
	U32 i;
	U32 start;
	U32 n;

	out[3] = (U8)( value & 0x7F );
	out[2] = (U8)( ( value >> 7 ) | 0x80 );
	out[1] = (U8)( ( value >> 14 ) | 0x80 );
	out[0] = (U8)( ( value >> 21 ) | 0x80 );

	start = 3;

	for( i = 0; i <= 3; i++ )
	{
		if( out[i] & 0x7F )
		{
			start = i;
			break;
		}
	}

	n = 0;

	if( start <= 3 )
	{
		n = 4 - start;
		memcpy( dest, &out[start++], n );
	}

	return n;
}

// FUNCTION: MSS32 0x21129b80
static U32 read_24( MIDI_READER* M, S32 track )
{
	U32 value;

	value = next_byte( M, track );
	value = ( value << 8 ) | next_byte( M, track );
	value = ( value << 8 ) | next_byte( M, track );

	return value;
}

static U32 swap16( U32 x );

// FUNCTION: MSS32 0x21129bc0
static S32 MIDI_init( MIDI_READER* M )
{
	const U8* p;
	U32 left;
	U32 len;
	U32 i;

	left = M->size;
	p = M->data;

	for( ;; )
	{
		if( left-- < 4 )
			return M2X_NOT_MIDI;

		if( !AIL_strnicmp( (const char*)p, "MThd", 4 ) )
			break;

		p++;
	}

	len = swap32( *(U32*)( p + 4 ) );

	M->tracks = swap16( *(U16*)( p + 10 ) );
	if( (U32)M->tracks > MAX_TRACKS )
		return M2X_TOO_MANY_TRACKS;

	M->format = swap16( *(U16*)( p + 8 ) );
	M->division = swap16( *(U16*)( p + 12 ) );

	M->event_time = 0;
	p += len + 8;

	// 120 beats a minute until a tempo event says otherwise.
	M->tick_time = 50000000 / M->division;
	M->track = M->tracks - 1;

	i = 0;

	do
	{
		len = swap32( *(U32*)( p + 4 ) );

		if( !AIL_strnicmp( (const char*)p, "MTrk", 4 ) )
		{
			M->ptr[i] = p + 8;
			M->status[i] = 0;
			M->active[i] = 1;
			M->time[i] = read_VLN( M, i );
			i++;
		}

		p += len + 8;
	}
	while( i < (U32)M->tracks );

	return M2X_OK;
}

// FUNCTION: MSS32 0x21129cd0
static U32 swap16( U32 x )
{
	return ( ( x & 0xFF ) << 8 ) + ( ( x >> 8 ) & 0xFF );
}

// The kind of the current event: its status without the channel, with
// note-ons of no velocity as note-offs.
// FUNCTION: MSS32 0x21129cf0
static U32 event_type( MIDI_READER* M )
{
	switch( M->event[0] & 0xF0 )
	{
		case 0x80:
			return 0x80;

		case 0x90:
			return M->event[2] ? 0x90 : 0x80;

		case 0xA0:
			return 0xA0;

		case 0xB0:
			return 0xB0;

		case 0xC0:
			return 0xC0;

		case 0xD0:
			return 0xD0;

		case 0xE0:
			return 0xE0;

		case 0xF0:
			switch( M->event[0] )
			{
				case 0xF0:
				case 0xF7:
					return 0xF0;

				case 0xFF:
					return 0xFF;
			}
	}

	return 0;
}

// Reads a track's next event into the event buffer, and the time to the
// one after it.
// FUNCTION: MSS32 0x21129e20
static S32 read_event( MIDI_READER* M, S32 track )
{
	U32 i;
	U32 len;
	U32 type;
	const U8* save;

	if( peek_byte( M, track ) >= 0x80 )
		M->status[track] = (U8)next_byte( M, track );

	if( M->status[track] < 0x80 )
		return M2X_BAD_EVENT;

	M->event_len = 0;
	M->event[M->event_len++] = M->status[track];

	switch( M->status[track] & 0xF0 )
	{
		case 0x80:
		case 0x90:
		case 0xA0:
		case 0xB0:
		case 0xE0:
			M->event[M->event_len++] = (U8)next_byte( M, track );

		case 0xC0:
		case 0xD0:
			M->event[M->event_len++] = (U8)next_byte( M, track );
			break;

		case 0xF0:
			switch( M->status[track] )
			{
				case 0xF0:
				case 0xF7:
					break;

				case 0xFF:
					type = next_byte( M, track );
					M->event[M->event_len++] = (U8)type;

					switch( type )
					{
						case 0x2F:
							M->active[track] = 0;
							break;

						case 0x51:
							// A tempo: take it, and leave it to be read again.
							save = M->ptr[track];
							read_VLN( M, track );
							M->tick_time = ( read_24( M, track ) * 100 ) / M->division;
							M->ptr[track] = save;
							break;
					}
					break;

				default:
					return M2X_BAD_STATUS;
			}

			len = read_VLN( M, track );
			M->event_len += write_VLN( len, &M->event[M->event_len] );

			for( i = 0; i < len; i++ )
			{
				if( M->event_len >= MAX_EVENT )
					return M2X_EVENT_TOO_LONG;

				M->event[M->event_len++] = (U8)next_byte( M, track );
			}
			break;
	}

	M->time[track] = read_VLN( M, track );
	M->event_channel = M->event[0] & 0x0F;

	return M2X_OK;
}

// Reads the next event of the file: the soonest of the tracks', ties to
// the last track read. Returns 0 when every track has ended.
// FUNCTION: MSS32 0x2112a070
static S32 next_event( MIDI_READER* M )
{
	S32 track;
	S32 n;
	S32 best;
	U32 min;
	S32 i;

	track = M->track;
	n = M->tracks;
	best = -1;
	i = n;
	min = 0xFFFFFFFF;

	do
	{
		if( M->active[track] && M->time[track] <= min )
		{
			min = M->time[track];
			best = track;
		}

		if( !track-- )
			track = n - 1;
	}
	while( --i );

	if( best == -1 )
		return 0;

	M->track = best;
	M->event_time = min;

	for( i = 0; i < M->tracks; i++ )
	{
		if( M->active[i] )
			M->time[i] -= min;
	}

	check( read_event( M, best ), 0 );

	return 1;
}

// FUNCTION: MSS32 0x2112a100
static S32 XMI_init( XMI_WRITER* X )
{
	U32 i;
	U8* p;

	X->branches = 0;
	X->timbres = 0;
	X->time = 0.0;
	X->intervals = 0;
	X->delay = 0;
	X->interval = 100000000 / X->rate;

	p = X->note_channel;
	memset( p++, 0xFF, sizeof(X->note_channel) );

	for( i = 0; i < 16; i++ )
	{
		X->key_bank[i] = 0;
		X->bank[i] = 0;
	}

	// The percussion channel's keys are its timbres.
	X->key_bank[9] = 127;

	X->evnt.data = (U8*)AIL_mem_alloc_lock( X->evnt.size );
	check( X->evnt.data == 0, 2 );

	chunk_reset( &X->evnt );

	return 0;
}

// FUNCTION: MSS32 0x2112a1a0
static void XMI_free( XMI_WRITER* X )
{
	AIL_mem_free_lock( X->evnt.data );
}

// Counts the intervals the current event comes after the last one.
// FUNCTION: MSS32 0x2112a1b0
static void XMI_advance( XMI_WRITER* X, MIDI_READER* M )
{
	X->time += (double)M->event_time * (double)M->tick_time;

	while( X->time >= (double)X->interval )
	{
		X->time -= (double)X->interval;
		X->intervals++;
		X->delay++;
	}
}

// FUNCTION: MSS32 0x2112a230
static void XMI_put_delay( XMI_WRITER* X )
{
	while( X->delay > 127 )
	{
		chunk_putc( 127, &X->evnt );
		X->delay -= 127;
	}

	if( X->delay )
		chunk_putc( X->delay, &X->evnt );

	X->delay = 0;
}

// FUNCTION: MSS32 0x2112a280
static void XMI_put_event( XMI_WRITER* X, MIDI_READER* M )
{
	U32 i;

	if( X->delay )
		XMI_put_delay( X );

	for( i = 0; i < M->event_len; i++ )
		chunk_putc( M->event[i], &X->evnt );
}

// FUNCTION: MSS32 0x2112a2d0
static S32 XMI_branch( XMI_WRITER* X, MIDI_READER* M )
{
	U32 n = X->branches;
	U32 i;

	if( n >= MAX_BRANCHES )
		return M2X_TOO_MANY_BRANCHES;

	for( i = 0; i < n; i++ )
	{
		if( X->branch[i].marker == M->event[2] )
			return M2X_DUPLICATE_BRANCH;
	}

	X->branch[n].offset = X->evnt.ptr - X->evnt.data;
	X->branch[n].marker = M->event[2];
	X->branches++;

	return M2X_OK;
}

// Notes a timbre the sequence needs, once.
// FUNCTION: MSS32 0x2112a350
static S32 XMI_timbre( XMI_WRITER* X, MIDI_READER* M )
{
	U32 n = X->timbres;
	U32 channel = M->event_channel;
	U32 i;
	U32 bank;

	if( n >= MAX_TIMBRES )
		return M2X_TOO_MANY_TIMBRES;

	switch( event_type( M ) )
	{
		case 0x90:
			bank = X->key_bank[channel];

			for( i = 0; i < n; i++ )
			{
				if( X->timbre[i].bank == bank && X->timbre[i].patch == M->event[1] )
					break;
			}

			if( i != n )
				return M2X_OK;

			X->timbre[n].bank = (U8)bank;
			X->timbre[n].patch = M->event[1];
			X->timbres++;
			return M2X_OK;

		case 0xB0:
			if( M->event[1] != 114 )
				return M2X_OK;

			X->bank[channel] = M->event[2];
			return M2X_OK;

		case 0xC0:
			for( i = 0; i < n; i++ )
			{
				if( X->timbre[i].bank == X->bank[channel] && X->timbre[i].patch == M->event[1] )
					break;
			}

			if( i != n )
				return M2X_OK;

			X->timbre[n].bank = X->bank[channel];
			X->timbre[n].patch = M->event[1];
			X->timbres++;
			return M2X_OK;
	}

	return M2X_OK;
}

// Ends a note: writes its duration into its note-on, making room when
// that takes more than the one byte left for it.
// FUNCTION: MSS32 0x2112a440
static void XMI_note_off( XMI_WRITER* X, MIDI_READER* M )
{
	U32 channel = M->event_channel;
	U32 key = M->event[1];
	U32 i;
	U32 j;
	U32 duration;
	S32 extra;
	U8* p;

	for( i = 0; i < MAX_NOTES; i++ )
	{
		if( X->note_channel[i] == channel && X->note_key[i] == key )
		{
			X->note_channel[i] = 0xFF;

			duration = X->intervals - X->note_start[i];

			extra = VLN_size( duration ) - 1;

			if( extra )
			{
				p = X->note_duration[i];

				memmove( p + extra, p, X->evnt.ptr - p );

				X->evnt.ptr += extra;
				X->evnt.len += extra;

				for( j = 0; j < MAX_NOTES; j++ )
				{
					if( X->note_channel[j] != 0xFF && X->note_duration[j] - p >= 0 )
						X->note_duration[j] += extra;
				}

				for( j = 0; j < X->branches; j++ )
				{
					if( (S32)( X->branch[j].offset - ( p - X->evnt.data ) ) >= 0 )
						X->branch[j].offset += extra;
				}
			}

			write_VLN( duration, X->note_duration[i] - 1 );
		}
	}
}

// FUNCTION: MSS32 0x2112a570
static S32 XMI_note_on( XMI_WRITER* X, MIDI_READER* M )
{
	U32 i;

	for( i = 0; i < MAX_NOTES; i++ )
	{
		if( X->note_channel[i] == 0xFF )
		{
			XMI_put_event( X, M );
			chunk_putc( 0, &X->evnt );

			X->note_channel[i] = (U8)M->event_channel;
			X->note_key[i] = M->event[1];
			X->note_start[i] = X->intervals;
			X->note_duration[i] = X->evnt.ptr;

			return 0;
		}
	}

	return 1;
}

// FUNCTION: MSS32 0x2112a5e0
static S32 XMI_check_notes( XMI_WRITER* X )
{
	U32 i;

	for( i = 0; i < MAX_NOTES; i++ )
	{
		if( X->note_channel[i] != 0xFF )
			return M2X_UNPAIRED_NOTE;
	}

	return M2X_OK;
}

// Writes the TIMB, RBRN and EVNT chunks. Returns nonzero on failure.
// FUNCTION: MSS32 0x2112a600
static S32 XMI_write( XMI_WRITER* X, MEMDUMP* m )
{
	CHUNK rbrn;
	CHUNK timb;

	timb.data = (U8*)&X->timbres;
	timb.tag = "TIMB";
	rbrn.tag = "RBRN";
	rbrn.data = (U8*)&X->branches;
	timb.len = X->timbres * sizeof(TIMBRE) + 2;
	rbrn.len = X->branches * sizeof(BRANCH) + 2;

	if( X->timbres && !write_chunk( m, &timb ) )
		return 1;

	if( X->branches && !write_chunk( m, &rbrn ) )
		return 1;

	return !write_chunk( m, &X->evnt );
}

// Converts a MIDI file into the events of an XMIDI sequence.
// FUNCTION: MSS32 0x2112a6b0
static void convert( const void* data, U32 size, MEMDUMP* out, U32 rate )
{
	jmp_buf save;
	MIDI_READER* M;
	XMI_WRITER* X;

	M = (MIDI_READER*)AIL_mem_alloc_lock( sizeof(MIDI_READER) );
	if( !M )
		check( M2X_NO_MEMORY, 2 );

	X = (XMI_WRITER*)AIL_mem_alloc_lock( sizeof(XMI_WRITER) );
	if( !X )
	{
		AIL_mem_free_lock( M );
		check( M2X_NO_MEMORY, 2 );
	}

	// Free these on the way out of a failure.
	memcpy( save, M2X_env, sizeof(jmp_buf) );

	if( setjmp( M2X_env ) )
	{
		AIL_mem_free_lock( M );
		AIL_mem_free_lock( X );
		memcpy( M2X_env, save, sizeof(jmp_buf) );
		longjmp( M2X_env, 1 );
	}

	M->size = size;
	M->data = (const U8*)data;

	check( MIDI_init( M ), 0 );

	X->evnt.size = EVNT_SIZE;
	X->evnt.tag = "EVNT";
	X->rate = rate;

	XMI_init( X );

	while( next_event( M ) )
	{
		if( X->evnt.size - X->evnt.len < MAX_EVENT + 16 )
			check( M2X_EVNT_FULL, 0 );

		XMI_advance( X, M );

		switch( event_type( M ) )
		{
			case 0:
				break;

			case 0x80:
				XMI_note_off( X, M );
				break;

			case 0x90:
				if( X->key_bank[M->event_channel] )
					check( XMI_timbre( X, M ), 0 );

				if( XMI_note_on( X, M ) )
					check( M2X_TOO_MANY_NOTES, 0 );
				break;

			case 0xB0:
				XMI_put_event( X, M );

				switch( M->event[1] )
				{
					case 114:
						check( XMI_timbre( X, M ), 0 );
						break;

					case 120:
						check( XMI_branch( X, M ), 0 );
						break;
				}
				break;

			case 0xC0:
				check( XMI_timbre( X, M ), 0 );
				XMI_put_event( X, M );
				break;

			case 0xFF:
				// Names and the end of a track are left out.
				switch( M->event[1] )
				{
					case 3:
					case 4:
					case 0x2F:
						break;

					default:
						XMI_put_event( X, M );
						break;
				}
				break;

			default:
				XMI_put_event( X, M );
				break;
		}
	}

	XMI_put_delay( X );

	chunk_putc( 0xFF, &X->evnt );
	chunk_putc( 0x2F, &X->evnt );
	chunk_putc( 0, &X->evnt );

	check( XMI_check_notes( X ), 0 );
	check( XMI_write( X, out ), 6 );

	XMI_free( X );

	AIL_mem_free_lock( M );
	AIL_mem_free_lock( X );

	memcpy( M2X_env, save, sizeof(jmp_buf) );
}

// FUNCTION: MSS32 0x2112a950
S32 AILCALL AIL_API_MIDI_to_XMI( const void* midi, U32 midi_size, void** xmidi, U32* xmidi_size, U32 flags )
{
	MEMDUMP* part = 0;
	MEMDUMP* out = 0;
	U32 start;

	if( setjmp( M2X_env ) )
	{
		if( part )
		{
			MEM_close( part, 0, 0 );
			part = 0;
		}

		if( out )
			MEM_close( out, 0, 0 );

		return 0;
	}

	M2X_tolerant = ( flags >> 1 ) & 1;

	out = MEM_open();

	// FORM XDIR: one sequence.
	part = MEM_open();
	MEM_puts( part, "INFO" );
	MEM_putc( part, 0 );
	MEM_putc( part, 0 );
	MEM_putc( part, 0 );
	MEM_putc( part, 2 );
	MEM_putc( part, 1 );
	MEM_putc( part, 0 );
	write_form( out, "XDIR", part );
	MEM_close( part, 0, 0 );

	begin_cat( out, "XMID" );
	start = MEM_size( out );

	part = MEM_open();
	convert( midi, midi_size, part, AIL_get_preference( MDI_SERVICE_RATE ) );
	write_form( out, "XMID", part );
	MEM_close( part, 0, 0 );

	end_cat( out, start );

	return MEM_close( out, xmidi, xmidi_size );
}
