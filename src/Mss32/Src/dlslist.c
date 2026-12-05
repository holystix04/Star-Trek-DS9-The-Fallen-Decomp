/*=============================================================================
	dlslist.c: a text listing of a DLS collection.

	The collection is loaded into the DLS synthesiser's pools (dlssynth.cpp)
	and every instrument is described in bank order: its regions, their
	sample parameters, loops and wave links and, when asked, the
	articulation connections, each scale shown in its own units.
=============================================================================*/

#include <math.h>

#include "mssint.h"

// The memory files of mssutil.c.
typedef struct MEMDUMP_ MEMDUMP;

MEMDUMP* MEM_open( void );
S32 MEM_close( MEMDUMP* m, void** data, U32* size );
U32 MEM_putc( MEMDUMP* m, char c );
U32 MEM_puts( MEMDUMP* m, const char* text );
U32 __cdecl MEM_printf( MEMDUMP* m, const char* fmt, ... );

// The synthesiser's records, as dlssynth.cpp lays them out.

#define N_ART				29
#define F_INSTRUMENT_DRUMS	0x80000000
#define ABSENT				((S32)0x80000000)

#define DLS_OUT_OF_MEMORY	8
#define DLS_INVALID_FILE	11

// The connection sources and transforms of DLS level 1.
enum
{
	CONN_SRC_NONE			= 0x0000,
	CONN_SRC_LFO			= 0x0001,
	CONN_SRC_KEYONVELOCITY	= 0x0002,
	CONN_SRC_KEYNUMBER		= 0x0003,
	CONN_SRC_EG1			= 0x0004,
	CONN_SRC_EG2			= 0x0005,
	CONN_SRC_PITCHWHEEL		= 0x0006,
	CONN_SRC_CC1			= 0x0081,
	CONN_SRC_CC7			= 0x0087,
	CONN_SRC_CC10			= 0x008a,
	CONN_SRC_CC11			= 0x008b,
	CONN_SRC_RPN0			= 0x0100,
	CONN_SRC_RPN1			= 0x0101,
	CONN_SRC_RPN2			= 0x0102
};

enum
{
	CONN_TRN_NONE		= 0x0000,
	CONN_TRN_CONCAVE	= 0x0001
};

typedef struct
{
	U32		size;
	U16		unity_note;
	S16		fine_tune;
	S32		gain;
	U32		options;
	U32		loops;
} WSMP;

typedef struct
{
	U32		size;
	U32		type;
	U32		start;
	U32		length;
} WLOOP;

typedef struct
{
	S32		valid;
	S32		format;
	F32		rate;
	U8*		data;
	U32		len;
	S32		has_wsmp;
	WSMP	wsmp;
	WLOOP	loop;
} WAVE;

typedef struct DLSFILE_
{
	struct DLSFILE_*	next;
	struct DLSFILE_*	prev;
	struct DLSFILE_*	hash_next;
	struct DLSFILE_*	hash_prev;
	U32				hash;
	S32				index;
	char			name[256];
	U32*			image;
	S32				instruments;
	U32*			ptbl;
	U32*			cues;
	WAVE*			waves;
} DLSFILE;

typedef struct
{
	S32		value[N_ART];
} ART;

typedef struct
{
	U16		key_low;
	U16		key_high;
	U16		vel_low;
	U16		vel_high;
	U16		options;
	U16		key_group;
	WSMP	wsmp;
	WLOOP	loop;
	U16		link_options;
	U16		phase_group;
	U32		channel;
	U32		table_index;
	ART*	art;
	U32*	connections;
} REGION;

typedef struct INSTRUMENT_
{
	struct INSTRUMENT_*	next;
	struct INSTRUMENT_*	prev;
	struct INSTRUMENT_*	hash_next;
	struct INSTRUMENT_*	hash_prev;
	U32				hash;
	S32				index;
	S32				file;
	U32				regions;
	U32				bank;
	U32				patch;
	ART*			art;
	S32				arts;
	REGION*			region;
} INSTRUMENT;

typedef struct
{
	S32			count;
	INSTRUMENT*	used;
	INSTRUMENT*	free;
	INSTRUMENT*	hash[1];
	INSTRUMENT*	array;
} INSTRUMENT_POOL;

#pragma pack( push, 1 )

typedef struct
{
	const char*	name;
	S16			value;
} CONN_NAME;

#pragma pack( pop )

typedef struct
{
	U16		source;
	U16		control;
	U16		destination;
	U16		transform;
} CONNECTION;

extern const CONN_NAME DLS_source_names[12];
extern const CONN_NAME DLS_destination_names[18];
extern const CONNECTION DLS_connections[N_ART];
extern INSTRUMENT_POOL* instruments;

S32 pools_init( void );
void pools_shutdown( void );
S32 load_collection( U32* image, DLSFILE** file, const char* name, U32 flags );

static void show_dB( S32 value );
static void show_time( S32 value );
static void show_percent( S32 value );
static void show_frequency( S32 value );
static void show_cents( S32 value );
static void show_implicit( S32 value );

// The connections the synthesiser knows, in DLS_connections' order, and how
// their scales read.
typedef struct
{
	const char*	name;
	void		(*show)( S32 value );
} ART_NAME;

// GLOBAL: MSS32 0x2114c920
static ART_NAME art_names[N_ART] =
{
	{ "LFO Frequency                     ", show_frequency },
	{ "LFO Start Delay                   ", show_time },
	{ "LFO Attenuation Scale             ", show_dB },
	{ "LFO Pitch Scale                   ", show_cents },
	{ "LFO Modw to Attenuation           ", show_dB },
	{ "LFO Modw to Pitch                 ", show_cents },
	{ "Vol EG Attack Time                ", show_time },
	{ "Vol EG Decay Time                 ", show_time },
	{ "Vol EG Sustain Level              ", show_percent },
	{ "Vol EG Release Time               ", show_time },
	{ "Vol EG Velocity to Attack Time    ", show_time },
	{ "Vol EG Key to Decay Time          ", show_time },
	{ "Pitch EG Attack Time              ", show_time },
	{ "Pitch EG Decay Time               ", show_time },
	{ "Pitch EG Sustain Level            ", show_percent },
	{ "Pitch EG Release Time             ", show_time },
	{ "Pitch EG Velocity to Attack Time  ", show_time },
	{ "Pitch EG Key to Decay Time        ", show_time },
	{ "Default Pan                       ", show_percent },
	{ "Vol EG to Attenuation             ", show_dB },
	{ "Pitch EG to Pitch                 ", show_cents },
	{ "Key On Velocity to Attenuation    ", show_dB },
	{ "Pitch Wheel to Pitch              ", show_implicit },
	{ "Key Number to Pitch               ", show_cents },
	{ "MIDI Controller 7 to Attenuation  ", show_dB },
	{ "MIDI Controller 10 to Pan         ", show_dB },
	{ "MIDI Controller 11 to Attenuation ", show_dB },
	{ "RPN1 to Pitch                     ", show_implicit },
	{ "RPN2 to Pitch                     ", show_implicit },
};

// GLOBAL: MSS32 0x21152b98
static MEMDUMP* list;

static void show_value( const char* text, S32 value );

// FUNCTION: MSS32 0x21132ff0
static void show_dB( S32 value )
{
	char text[256];

	if( value == ABSENT )
		AIL_sprintf( text, "Absolute zero" );
	else
		AIL_sprintf( text, "%.1f dB", (F32)value * ( 1.0F / 655360.0F ) );

	show_value( text, value );
}

// Writes a value's text in a column, followed by its raw scale.
// FUNCTION: MSS32 0x21133050
static void show_value( const char* text, S32 value )
{
	S32 i;

	MEM_puts( list, text );

	for( i = 0; i < 16 - (S32)strlen( text ); i++ )
		MEM_puts( list, " " );

	MEM_printf( list, "(%X)\r\n", value );
}

// FUNCTION: MSS32 0x211330c0
static void show_time( S32 value )
{
	char text[256];

	if( value == ABSENT )
		AIL_sprintf( text, "Absolute zero" );
	else
		AIL_sprintf( text, "%.1f ms", pow( 2.0, (F32)value * ( 1.0F / 78643200.0F ) ) * 1000.0 );

	show_value( text, value );
}

// FUNCTION: MSS32 0x21133130
static void show_percent( S32 value )
{
	char text[256];

	AIL_sprintf( text, "%.1f%%", (F32)value * ( 1.0F / 655360.0F ) );

	show_value( text, value );
}

// FUNCTION: MSS32 0x21133180
static void show_frequency( S32 value )
{
	char text[256];

	AIL_sprintf( text, "%.1f Hz", (F32)pow( 2.0, ( (F32)value * ( 1.0F / 65536.0F ) - 6900.0F ) * ( 1.0F / 1200.0F ) ) * 440.0F );

	show_value( text, value );
}

// FUNCTION: MSS32 0x211331e0
static void show_cents( S32 value )
{
	char text[256];

	AIL_sprintf( text, "%.1f cents", (F32)value * ( 1.0F / 65536.0F ) );

	show_value( text, value );
}

// FUNCTION: MSS32 0x21133230
static void show_implicit( S32 value )
{
	char text[256];

	AIL_sprintf( text, "Implicit" );

	show_value( text, value );
}

// FUNCTION: MSS32 0x21133260
S32 AILCALL AIL_list_DLS( void const* dls, char** lst, U32* lst_size, S32 flags, char* title )
{
	DLSFILE* F;
	S32 result;
	S32 show_art;
	S32 bank;
	S32 b;
	INSTRUMENT* I;
	REGION* R;
	WAVE* W;
	U32 r;
	U32 bytes;
	U32* C;
	U16* block;
	U32 n;
	S32 src;
	S32 ctrl;
	S32 dest;
	U32 j;
	const char* transforms[2];
	char error[128];
	char text[256];

	if( !pools_init() )
		return 0;

	list = MEM_open();
	if( list == NULL )
		goto failed;

	show_art = flags & 1;

	result = load_collection( (U32*)dls, &F, ( title == NULL || !strlen( title ) ) ? "Untitled" : title, flags );
	if( result )
	{
		switch( result )
		{
			case DLS_OUT_OF_MEMORY:
				AIL_set_error( "Out of memory." );
				break;

			case DLS_INVALID_FILE:
				AIL_set_error( "Not a DLS file." );
				break;

			default:
				AIL_sprintf( error, "Error %d parsing file.", result );
				AIL_set_error( error );
				break;
		}
failed:
		pools_shutdown();
		return 0;
	}

	MEM_puts( list, "DLS Listing - Version 6.0d        Copyright (C) 1991-2000, RAD Game Tools, Inc.\r\n" );
	MEM_puts( list, "____________________________________________________________________________\r\n\r\n" );
	MEM_printf( list, "Contents of DLS 1.0 file %s (%d instruments):\r\n", title, F->instruments );

	for( bank = 0; bank < 0x4000; bank++ )
	{
		for( I = instruments->used; I; I = I->next )
		{
			b = I->bank & ~F_INSTRUMENT_DRUMS;
			if( bank != b )
				continue;

			MEM_puts( list, "_______________________________________________________________________________\r\n" );
			MEM_printf( list, "\r\nBank %d (%d:%d), patch %d: ", b, b / 128, b % 128, I->patch );
			MEM_puts( list, ( I->bank & F_INSTRUMENT_DRUMS ) ? "Drum kit" : "Melodic instrument" );
			MEM_printf( list, ", %d region(s)\r\n", I->regions );
			MEM_puts( list, "_______________________________________________________________________________\r\n" );

			R = I->region;
			for( r = 0; r < I->regions; r++, R++ )
			{
				MEM_printf( list, "\r\n  Key region %d - %d, key group %d, option(s) %X", R->key_low, R->key_high, R->key_group, R->options );
				if( R->options & 1 )
					MEM_printf( list, " (Not self-exclusive)" );
				MEM_puts( list, "\r\n" );

				MEM_printf( list, "\r\n       WSMPL: Unity note %d\r\n", R->wsmp.unity_note );
				MEM_printf( list, "              Fine tune %d cents\r\n", R->wsmp.fine_tune );
				MEM_puts( list, "              Attenuation " );
				show_dB( R->wsmp.gain );
				MEM_printf( list, "              Option(s): %X", R->wsmp.options );
				if( R->wsmp.options & 3 )
				{
					if( R->wsmp.options & 1 )
						MEM_puts( list, " (No truncation)" );
					if( R->wsmp.options & 2 )
						MEM_puts( list, " (No compression)" );
				}
				MEM_puts( list, "\r\n" );

				W = &F->waves[R->table_index];
				MEM_printf( list, "\r\n        WAVE: %d bytes, %d Hz %d-bit %s\r\n", W->len, (U32)W->rate,
					( W->format & DIG_F_16BITS_MASK ) ? 16 : 8, ( W->format & DIG_F_STEREO_MASK ) ? "stereo (ILLEGAL)" : "mono" );

				if( R->wsmp.loops > 1 )
					MEM_printf( list, "              *** ILLEGAL LOOP COUNT: %d ***\r\n", R->wsmp.loops );
				else if( R->wsmp.loops == 1 )
				{
					MEM_printf( list, "\r\n       WLOOP: Type %d (%s)\r\n", R->loop.type, !R->loop.type ? "Forward" : "*** ILLEGAL ***" );
					bytes = ( W->format & DIG_F_16BITS_MASK ) ? 2 : 1;
					MEM_printf( list, "              Start %d (Offset %d)\r\n", R->loop.start, R->loop.start * bytes );
					MEM_printf( list, "              Length %d (%d bytes)\r\n", R->loop.length, R->loop.length * bytes );
				}

				MEM_printf( list, "\r\n    WAVELINK: Option(s): %X ", R->link_options );
				if( R->link_options & 1 )
					MEM_puts( list, "(Phase master)" );
				MEM_puts( list, "\r\n" );
				MEM_printf( list, "              Phase group %d\r\n", R->phase_group );
				MEM_printf( list, "              Channel placement %d\r\n", R->channel );
				MEM_printf( list, "              Pool table index %d\r\n", R->table_index );

				if( !show_art )
					continue;

				MEM_puts( list, "\r\n" );

				// A drum kit's regions carry their own articulation; a melodic
				// instrument's is kept with its first region.
				if( I->bank & F_INSTRUMENT_DRUMS )
					C = R->connections;
				else
					C = I->region->connections;

				block = (U16*)( (U8*)C + C[0] );
				for( n = 0; n < C[1]; n++, block += 6 )
				{
					src = -1;
					ctrl = -1;
					dest = -1;

					for( j = 0; j < 12; j++ )
					{
						if( block[0] == (U16)DLS_source_names[j].value )
							src = j;
						if( block[1] == (U16)DLS_source_names[j].value )
							ctrl = j;
					}

					for( j = 0; j < 18; j++ )
					{
						if( block[2] == (U16)DLS_destination_names[j].value )
							dest = j;
					}

					for( j = 0; j < N_ART; j++ )
					{
						if( block[0] == DLS_connections[j].source && block[1] == DLS_connections[j].control &&
							block[2] == DLS_connections[j].destination && block[3] == DLS_connections[j].transform )
							break;
					}

					if( src == -1 || ctrl == -1 || dest == -1 )
					{
						MEM_printf( list, "    *** ILLEGAL SCALAR *** S=%Xh C=%Xh D=%Xh T=%Xh\r\n", block[0], block[1], block[2], block[3] );
						continue;
					}

					transforms[CONN_TRN_NONE] = "TRN_NONE   ";
					transforms[CONN_TRN_CONCAVE] = "TRN_CONCAVE";

					if( j < N_ART )
					{
						MEM_printf( list, "    %s", art_names[j].name );
						art_names[j].show( *(S32*)( block + 4 ) );
					}
					else
					{
						if( block[3] >= 2 )
							AIL_sprintf( text, "TRN_UNKNOWN (%Xh)", block[3] );
						else
							AIL_sprintf( text, transforms[block[3]] );

						MEM_printf( list, "    CID ??: %s %s %s %s = %X\r\n", DLS_source_names[src].name, DLS_source_names[ctrl].name,
							DLS_destination_names[dest].name, text, *(S32*)( block + 4 ) );
					}
				}
			}
		}
	}

	MEM_puts( list, "\r\n(End of list)\r\n" );
	MEM_putc( list, 0 );

	pools_shutdown();

	MEM_close( list, (void**)lst, lst_size );

	return 1;
}
