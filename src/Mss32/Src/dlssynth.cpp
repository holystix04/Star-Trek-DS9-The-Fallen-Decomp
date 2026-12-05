/*=============================================================================
	dlssynth.c: the built-in DLS level 1 synthesiser.

	MSS's DLS device drives this synthesiser through the DLS... entry
	points. It hooks the XMIDI driver's event and timbre callbacks: MIDI
	events for instruments it has loaded are queued, and a timer plays
	them, mixing the voices into the device's buffers with the digital
	mixer's services.

	Loaded collections and their instruments live in two pools of
	fixed-size records that grow by reallocation, as RIB's do. Records are
	linked into a list of those in use, a free list and a hash chain (one
	bucket here); when a pool grows every link is moved along with it.
=============================================================================*/

#include <math.h>

extern "C" {

#include "mssint.h"

S32 WINAPI DLSUnloadFile( U32 handle, U32 id );
S32 WINAPI DLSUnloadAll( U32 handle, U32 flags );

#define FOURCC_WAVE		0x45564157		// "WAVE"
#define FOURCC_DLS		0x20534C44		// "DLS "
#define FOURCC_MLS		0x20534C4D		// "MLS "
#define FOURCC_COLH		0x686C6F63		// "colh"
#define FOURCC_PTBL		0x6C627470		// "ptbl"
#define FOURCC_WVPL		0x6C707677		// "wvpl"
#define FOURCC_wave		0x65766177		// "wave"
#define FOURCC_LINS		0x736E696C		// "lins"
#define FOURCC_INS		0x20736E69		// "ins "
#define FOURCC_INSH		0x68736E69		// "insh"
#define FOURCC_LRGN		0x6E67726C		// "lrgn"
#define FOURCC_RGN		0x206E6772		// "rgn "
#define FOURCC_RGNH		0x686E6772		// "rgnh"
#define FOURCC_LART		0x7472616C		// "lart"
#define FOURCC_ART1		0x31747261		// "art1"
#define FOURCC_WLNK		0x6B6E6C77		// "wlnk"
#define FOURCC_WSMP		0x706D7377		// "wsmp"
#define FOURCC_INFO		0x4F464E49		// "INFO"
#define FOURCC_INAM		0x4D414E49		// "INAM"

// The pools' name hash tables have a single bucket.
#define POOL_HASH_SIZE		1

// Statements that make no code. VC6 still counts them in a function's size,
// which decides where it is expanded inline.
#define EMPTY_STATEMENTS_10		0; 0; 0; 0; 0; 0; 0; 0; 0; 0;
#define EMPTY_STATEMENTS_100	EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 \
								EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10

#define NEXT_CHUNK( c )		( (U32*)( (U8*)(c) + ( (c)[1] & 1 ) + (c)[1] + 8 ) )

// An articulation value the collection leaves out.
#define ABSENT			((S32)0x80000000)

// The bank number's flag for a drum kit.
#define F_INSTRUMENT_DRUMS	0x80000000

// What the entry points return.
#define DLS_NOERR				0
#define DLS_ALREADY_OPEN		3
#define DLS_INVALID_HANDLE		5
#define DLS_TIMER_FAILED		7
#define DLS_OUT_OF_MEMORY		8
#define DLS_FILE_NOT_FOUND		9
#define DLS_FILE_NOT_READABLE	10
#define DLS_INVALID_FILE		11
#define DLS_NOT_SUPPORTED		15
#define DLS_NOT_OPEN			17

#define DLS_TIMEBASE			20
#define DLS_VOICE_LIMIT			21
#define DLS_BANK_SELECT_ALIAS	22
#define DLS_STREAM_BOOTSTRAP	23
#define DLS_VOLUME_BOOST		24
#define DLS_ENABLE_FILTERING	25
#define DLS_GM_PASSTHROUGH		28

#define N_ART			29		// articulation values an instrument keeps
#define N_EVENTS		4096	// queued MIDI events
#define N_BUFFERS		2		// output buffers being built

// The fields of a "wsmp" chunk and its first loop.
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

// A wave of a collection's pool.
typedef struct
{
	S32		valid;
	S32		format;			// DIG_F_... of the samples
	F32		rate;
	U8*		data;
	U32		len;
	S32		has_wsmp;
	WSMP	wsmp;
	WLOOP	loop;
} WAVE;

// A loaded collection.
typedef struct DLSFILE_
{
	struct DLSFILE_*	next;
	struct DLSFILE_*	prev;
	struct DLSFILE_*	hash_next;
	struct DLSFILE_*	hash_prev;
	U32				hash;
	S32				index;			// the file's id, -1 when free
	char			name[256];
	U32*			image;
	S32				instruments;	// from "colh"
	U32*			ptbl;			// the pool table's header
	U32*			cues;			// and its offsets
	WAVE*			waves;
} DLSFILE;

struct FILE_POOL
{
	S32			count;
	DLSFILE*	used;
	DLSFILE*	free;
	DLSFILE*	hash[POOL_HASH_SIZE];
	DLSFILE*	array;

	DLSFILE* alloc( U32 h );
	void release( DLSFILE* F );
};

// An instrument's articulation: the scale of each connection the
// synthesiser knows, in the order of conn_table.
typedef struct
{
	S32		value[N_ART];
} ART;

#define LFO_FREQUENCY		value[0]
#define LFO_DELAY			value[1]
#define LFO_ATTENUATION		value[2]
#define LFO_PITCH			value[3]
#define LFO_CC1_ATTENUATION	value[4]
#define LFO_CC1_PITCH		value[5]
#define EG1_ATTACK			value[6]
#define EG1_DECAY			value[7]
#define EG1_SUSTAIN			value[8]
#define EG1_RELEASE			value[9]
#define EG1_VEL_ATTACK		value[10]
#define EG1_KEY_DECAY		value[11]
#define EG2_ATTACK			value[12]
#define EG2_DECAY			value[13]
#define EG2_SUSTAIN			value[14]
#define EG2_RELEASE			value[15]
#define EG2_VEL_ATTACK		value[16]
#define EG2_KEY_DECAY		value[17]
#define PAN					value[18]
#define EG1_ATTENUATION		value[19]
#define EG2_PITCH			value[20]
#define KEY_PITCH			value[23]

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
	S32				index;			// -1 when free
	S32				file;			// the collection's id
	U32				regions;
	U32				bank;
	U32				patch;
	ART*			art;
	S32				arts;
	REGION*			region;
} INSTRUMENT;

struct INSTRUMENT_POOL
{
	S32			count;
	INSTRUMENT*	used;
	INSTRUMENT*	free;
	INSTRUMENT*	hash[POOL_HASH_SIZE];
	INSTRUMENT*	array;

	INSTRUMENT* alloc( U32 h );
	void release( INSTRUMENT* I );
};

// A queued MIDI event.
typedef struct
{
	U8		status;
	U8		channel;
	U8		data_1;
	U8		data_2;
	S32		instrument;
} EVENT;

typedef struct
{
	S32		bank_lsb;
	S32		bank_msb;
	S32		patch;
	S32		instrument;		// -1 when not one of ours
	S8		controller[128];
	S32		coarse_tune;	// semitones
	F32		fine_tune;		// cents
	F32		bend_range;		// cents
	F32		bend;			// cents
} CHANNEL;

// An envelope generator; levels are in decibels of attenuation for EG1
// and cents for EG2.
typedef struct
{
	S32		on;
	S32		state;			// 0 attack, 1 decay, 2 sustain, 3 release
	F32		range;
	F32		level;
	F32		attack_step;
	S32		attack_count;
	F32		decay_step;
	F32		sustain;
	F32		release_step;
	S32		release_count;
} EG;

typedef struct
{
	S32		active;
	S32		key;
	S32		release;		// a note off waits for the sustain pedal
	WAVE*	wave;
	EVENT	event;
	REGION*	region;
	S32		operation;		// M_... for the mixer
	U32		pos;
	U32		fract;
	S32		left_val;
	S32		right_val;
	S32		loop_start;
	S32		loop_end;
	S32		loop_len;
	F32		pitch;			// cents
	F32		attenuation;	// decibels
	S32		bytes;			// per sample
	S32		lfo_delay;
	F32		lfo_step;
	F32		lfo_phase;
	F32		lfo_attenuation;
	F32		lfo_pitch;
	F32		lfo_cc1_attenuation;
	F32		lfo_cc1_pitch;
	EG		eg1;
	EG		eg2;
	S32		pan;
} VOICE;

typedef struct
{
	void*	data;
	S32		len;			// 0 empty, -1 waiting to be played
} BUILD;

typedef S32 (WINAPI *BUFFER_READY)( U32 user );
typedef void* (WINAPI *BUFFER_ADDRESS)( U32 user, S32 n );
typedef void (WINAPI *BUFFER_LOAD)( U32 user, S32 n );

typedef struct
{
	HMDIDRIVER		mdi;
	U32				format;
	F32				rate;
	S32				channels;
	S32				bytes;
	S32				frame;
	S32				buffer_size;
	U32				user;
	BUFFER_READY	buffer_ready;
	BUFFER_ADDRESS	buffer_address;
	BUFFER_LOAD		buffer_load;
	F32				period;			// microseconds between services
	U32				last_us;
	HTIMER			timer;
	S32				pending;		// samples owed to the output
	BUILD			build[N_BUFFERS];
	S32				build_size;
	void**			extra;
	S32				extras;
	S32				current;
	BUILD*			ready[3];
	S32				ready_in;
	S32				ready_out;
	S32				ready_count;
	AILEVENTCB		old_event;
	AILTIMBRECB		old_timbre;
	CHANNEL			channel[NUM_CHANS];
	EVENT			event[N_EVENTS];
	S32				event_in;
	S32				event_out;
	VOICE*			voice;
	S32				voices;
	U32				MMX;
	S32				enabled;
	U32				cpu_ms;
	U32				cpu_us;
	U32				cpu_last;
	U32				cpu_percent;
	MIXER_FLUSH		flush;
	MIXER_MERGE		merge;
	MIXER_COPY		copy;
} SYNTH;

#pragma pack( push, 1 )

// A connection name, for the collection dump.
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

// The tables are shared with the collection dump in another file, so
// they need external linkage (a C++ const would be file-local).
extern const CONN_NAME DLS_source_names[12];
extern const CONN_NAME DLS_destination_names[18];
extern const CONNECTION DLS_connections[N_ART];
extern const ART default_art;

// GLOBAL: MSS32 0x2113e458
const CONN_NAME DLS_source_names[12] =
{
	{ "CONN_SRC_INVALID      ", -1 },
	{ "CONN_SRC_NONE         ", 0x0000 },
	{ "CONN_SRC_LFO          ", 0x0001 },
	{ "CONN_SRC_KEYONVELOCITY", 0x0002 },
	{ "CONN_SRC_KEYNUMBER    ", 0x0003 },
	{ "CONN_SRC_EG1          ", 0x0004 },
	{ "CONN_SRC_EG2          ", 0x0005 },
	{ "CONN_SRC_PITCHWHEEL   ", 0x0006 },
	{ "CONN_SRC_CC1          ", 0x0081 },
	{ "CONN_SRC_CC7          ", 0x0087 },
	{ "CONN_SRC_CC10         ", 0x008A },
	{ "CONN_SRC_CC11         ", 0x008B },
};

// GLOBAL: MSS32 0x2113e4a0
const CONN_NAME DLS_destination_names[18] =
{
	{ "CONN_DST_INVALID         ", -1 },
	{ "CONN_DST_NONE            ", 0x0000 },
	{ "CONN_DST_ATTENUATION     ", 0x0001 },
	{ "CONN_DST_RESERVED        ", 0x0002 },
	{ "CONN_DST_PITCH           ", 0x0003 },
	{ "CONN_DST_PAN             ", 0x0004 },
	{ "CONN_DST_LFO_FREQUENCY   ", 0x0104 },
	{ "CONN_DST_LFO_STARTDELAY  ", 0x0105 },
	{ "CONN_DST_EG1_ATTACKTIME  ", 0x0206 },
	{ "CONN_DST_EG1_DECAYTIME   ", 0x0207 },
	{ "CONN_DST_EG1_RESERVED    ", 0x0208 },
	{ "CONN_DST_EG1_RELEASETIME ", 0x0209 },
	{ "CONN_DST_EG1_SUSTAINLEVEL", 0x020A },
	{ "CONN_DST_EG2_ATTACKTIME  ", 0x030A },
	{ "CONN_DST_EG2_DECAYTIME   ", 0x030B },
	{ "CONN_DST_EG2_RESERVED    ", 0x030C },
	{ "CONN_DST_EG2_RELEASETIME ", 0x030D },
	{ "CONN_DST_EG2_SUSTAINLEVEL", 0x030E },
};

// The connections the synthesiser knows.
// GLOBAL: MSS32 0x2113e510
const CONNECTION DLS_connections[N_ART] =
{
	{ 0x0000, 0x0000, 0x0104, 0 },
	{ 0x0000, 0x0000, 0x0105, 0 },
	{ 0x0001, 0x0000, 0x0001, 0 },
	{ 0x0001, 0x0000, 0x0003, 0 },
	{ 0x0001, 0x0081, 0x0001, 0 },
	{ 0x0001, 0x0081, 0x0003, 0 },
	{ 0x0000, 0x0000, 0x0206, 0 },
	{ 0x0000, 0x0000, 0x0207, 0 },
	{ 0x0000, 0x0000, 0x020A, 0 },
	{ 0x0000, 0x0000, 0x0209, 0 },
	{ 0x0002, 0x0000, 0x0206, 0 },
	{ 0x0003, 0x0000, 0x0207, 0 },
	{ 0x0000, 0x0000, 0x030A, 0 },
	{ 0x0000, 0x0000, 0x030B, 0 },
	{ 0x0000, 0x0000, 0x030E, 0 },
	{ 0x0000, 0x0000, 0x030D, 0 },
	{ 0x0002, 0x0000, 0x030A, 0 },
	{ 0x0003, 0x0000, 0x030B, 0 },
	{ 0x0000, 0x0000, 0x0004, 0 },
	{ 0x0004, 0x0000, 0x0001, 0 },
	{ 0x0005, 0x0000, 0x0003, 0 },
	{ 0x0002, 0x0000, 0x0001, 1 },
	{ 0x0006, 0xFFFF, 0x0003, 0 },
	{ 0x0003, 0x0000, 0x0003, 0 },
	{ 0x0087, 0x0000, 0x0001, 1 },
	{ 0x008A, 0x0000, 0x0004, 0 },
	{ 0x008B, 0x0000, 0x0001, 1 },
	{ 0xFFFF, 0x0000, 0x0003, 0 },
	{ 0xFFFF, 0x0000, 0x0003, 0 },
};

// The articulation of an instrument that gives none.
// GLOBAL: MSS32 0x2113e5f8
const ART default_art =
{
	{
		(S32)0xFCACAE9C, ABSENT, ABSENT, ABSENT, ABSENT, ABSENT,
		ABSENT, ABSENT, 0x03E80000, ABSENT, ABSENT, ABSENT,
		ABSENT, ABSENT, 0x03E80000, ABSENT, ABSENT, ABSENT,
		0, (S32)0xFC400000, ABSENT, (S32)0xFC400000, -1, 0x3200,
		(S32)0xFC400000, (S32)0xFC400000, (S32)0xFC400000, -1, -1
	}
};

// The sample parameters of a wave that gives none.
// GLOBAL: MSS32 0x2113e670
static const WSMP default_wsmp = { sizeof(WSMP), 60, 0, 0, 0, 0 };

// The system exclusive messages that turn the synthesiser on and off,
// sent a byte at a time through controller 105.
// GLOBAL: MSS32 0x2113e684
static const S32 DLS_sysex[2][7] =
{
	{ 0xF0, 0x7E, 0x7F, 0x0A, 0x01, 0xF7, -1 },
	{ 0xF0, 0x7E, 0x7F, 0x0A, 0x02, 0xF7, -1 },
};

// GLOBAL: MSS32 0x211515d0
static SYNTH* synth;

// GLOBAL: MSS32 0x211515d4
FILE_POOL* files;

// GLOBAL: MSS32 0x211515d8
INSTRUMENT_POOL* instruments;

// GLOBAL: MSS32 0x211515dc
static S32 dumped_samples;

// GLOBAL: MSS32 0x211515e0
static S32 pool_users;

// GLOBAL: MSS32 0x211515e4
static U32 service_calls;

// GLOBAL: MSS32 0x211515e8
static S32 sysex_match[2];

static S32 open_synth( U32* handle, U32 flags, HMDIDRIVER mdi, S32 format, S32 rate, S32 buffer_size, U32 user, BUFFER_READY buffer_ready, BUFFER_ADDRESS buffer_address, BUFFER_LOAD buffer_load );
static S32 close_synth( U32 handle, U32 flags );
S32 load_collection( U32* image, DLSFILE** file, const char* name, U32 flags );

/*-----------------------------------------------------------------------------
	The entry points.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21124ce0
S32 WINAPI DLSMSSOpen( U32* handle, U32 flags, HMDIDRIVER mdi, S32 format, S32 rate, S32 buffer_size, U32 user, BUFFER_READY buffer_ready, BUFFER_ADDRESS buffer_address, BUFFER_LOAD buffer_load )
{
	return open_synth( handle, flags, mdi, format, rate, buffer_size, user, buffer_ready, buffer_address, buffer_load );
}

// FUNCTION: MSS32 0x21124d20
S32 WINAPI DLSClose( U32 handle, U32 flags )
{
	return close_synth( handle, flags );
}

// FUNCTION: MSS32 0x21124d30
S32 WINAPI DLSLoadFile( U32 handle, U32 flags, U32* id, const char* filename )
{
	U32* image;
	DLSFILE* file;
	S32 result;

	if( handle != (U32)synth )
		return DLS_INVALID_HANDLE;

	image = (U32*)AIL_file_read( filename, 0 );

	if( !image )
	{
		switch( AIL_file_error() )
		{
			case AIL_OUT_OF_MEMORY:
				return DLS_OUT_OF_MEMORY;
			case AIL_FILE_NOT_FOUND:
				return DLS_FILE_NOT_READABLE;
			default:
				return DLS_FILE_NOT_FOUND;
		}
	}

	if( image[0] != FOURCC_RIFF || image[2] != FOURCC_DLS )
	{
		AIL_mem_free_lock( image );
		return DLS_INVALID_FILE;
	}

	result = load_collection( image, &file, filename, 0 );
	if( result )
	{
		AIL_mem_free_lock( image );
		return result;
	}

	*id = file->index;
	return DLS_NOERR;
}

// FUNCTION: MSS32 0x21124de0
S32 WINAPI DLSLoadMemFile( U32 handle, U32 flags, U32* id, const void* image )
{
	DLSFILE* file;
	S32 result;

	if( handle != (U32)synth )
		return DLS_INVALID_HANDLE;

	if( ((U32*)image)[0] != FOURCC_RIFF || ((U32*)image)[2] != FOURCC_DLS )
		return DLS_INVALID_FILE;

	result = load_collection( (U32*)image, &file, "(Memory file)", 0 );
	if( !result )
	{
		*id = file->index;
		return DLS_NOERR;
	}

	return result;
}

typedef struct
{
	U32		size;
	U32		version;
	U32		reserved;
	S32		max_memory;
	S32		current_memory;
	S32		largest_size;
	U32		flags;
	S32		gm_bank_size;
} DLSINFO;

// FUNCTION: MSS32 0x21124e40
S32 WINAPI DLSGetInfo( DLSINFO* info )
{
	if( !info )
		return DLS_INVALID_HANDLE;

	info->version = 0x100;
	info->reserved = 0;
	info->max_memory = 0x7FFFFFFF;
	info->largest_size = 0x7FFFFFFF;
	info->flags = 1;
	info->gm_bank_size = 0x7FFFFFFF;

	return DLS_NOERR;
}

// FUNCTION: MSS32 0x21124e80
S32 WINAPI DLSCompactMemory( U32 handle )
{
	return DLS_NOERR;
}

// FUNCTION: MSS32 0x21124e90
S32 WINAPI DLSUnloadAll( U32 handle, U32 flags )
{
	if( handle != (U32)synth )
		return DLS_INVALID_HANDLE;

	while( files->used )
		DLSUnloadFile( handle, files->used->index );

	return DLS_NOERR;
}

/*-----------------------------------------------------------------------------
	Instruments and collections.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21126130
static __inline void instrument_free_data( INSTRUMENT* I )
{
	if( I->region )
	{
		AIL_mem_free_lock( I->region );
		I->region = 0;
	}

	if( I->art )
	{
		AIL_mem_free_lock( I->art );
		I->art = 0;
	}
}

// FUNCTION: MSS32 0x21126160
inline void INSTRUMENT_POOL::release( INSTRUMENT* I )
{
	EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10
	EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10 EMPTY_STATEMENTS_10

	AIL_lock();

	instrument_free_data( I );

	if( I->hash_next )
		I->hash_next->hash_prev = I->hash_prev;
	if( I->hash_prev )
		I->hash_prev->hash_next = I->hash_next;

	I->index = -1;

	if( I->next )
		I->next->prev = I->prev;
	if( I->prev )
		I->prev->next = I->next;
	if( used == I )
		used = I->next;
	if( hash[I->hash] == I )
		hash[I->hash] = I->hash_next;

	I->next = free;
	I->prev = 0;
	if( free )
		free->prev = I;
	free = I;

	AIL_unlock();
}

// Lets go of a collection's instruments and waves; voices playing them
// are stopped first.
// FUNCTION: MSS32 0x21125540
static __inline void file_free_data( DLSFILE* F )
{
	INSTRUMENT* I;
	INSTRUMENT* next;
	VOICE* V;
	S32 stopped;
	S32 i;

	stopped = 0;
	EMPTY_STATEMENTS_100

	if( synth )
	{
		for( i = 0; i < synth->voices; i++ )
		{
			V = &synth->voice[i];

			if( V && V->active && instruments->array[V->event.instrument].file == F->index )
			{
				V->active = 0;
				stopped++;
			}
		}

		if( stopped )
			AIL_delay( 1 );
	}

	for( I = instruments->used; I; I = next )
	{
		next = I->next;

		if( I->file == F->index )
			instruments->release( I );
	}

	if( F->ptbl )
		F->ptbl = 0;

	if( F->cues )
		F->cues = 0;

	if( F->image && strcmp( F->name, "(Memory file)" ) )
	{
		AIL_mem_free_lock( F->image );
		F->image = 0;
	}

	if( F->waves )
	{
		AIL_mem_free_lock( F->waves );
		F->waves = 0;
	}
}

inline void FILE_POOL::release( DLSFILE* F )
{
	file_free_data( F );

	if( F->hash_next )
		F->hash_next->hash_prev = F->hash_prev;
	if( F->hash_prev )
		F->hash_prev->hash_next = F->hash_next;

	F->index = -1;

	if( F->next )
		F->next->prev = F->prev;
	if( F->prev )
		F->prev->next = F->next;
	if( used == F )
		used = F->next;
	if( hash[F->hash] == F )
		hash[F->hash] = F->hash_next;

	F->next = free;
	F->prev = 0;
	if( free )
		free->prev = F;
	free = F;
}

// FUNCTION: MSS32 0x21124ed0
S32 WINAPI DLSUnloadFile( U32 handle, U32 id )
{
	DLSFILE* F;

	if( handle != (U32)synth )
		return DLS_INVALID_HANDLE;

	F = &files->array[id];
	if( !F )
		return DLS_INVALID_HANDLE;

	files->release( F );

	EMPTY_STATEMENTS_100 EMPTY_STATEMENTS_100 EMPTY_STATEMENTS_100

	return DLS_NOERR;
}

// FUNCTION: MSS32 0x21125150
S32 WINAPI DLSSetAttribute( U32 handle, U32 attribute, U32 value )
{
	return DLS_NOT_SUPPORTED;
}

// The synthesiser's share of the CPU, in percent.
// FUNCTION: MSS32 0x21125160
U32 WINAPI DLSMSSGetCPU( U32 handle )
{
	U32 now;
	U32 elapsed;
	U32 percent;

	if( handle != (U32)synth )
		return 0;

	if( !synth )
		return 0;

	now = AIL_ms_count();
	elapsed = now - synth->cpu_last;

	if( elapsed < 150 )
		return synth->cpu_percent;

	synth->cpu_last = now;
	synth->cpu_ms += synth->cpu_us / 1000;
	synth->cpu_us %= 1000;

	if( elapsed )
		percent = ( synth->cpu_ms * 100 ) / elapsed;
	else
		percent = 0;

	synth->cpu_ms = 0;
	synth->cpu_percent = percent;

	if( (S32)percent > 100 )
		percent = 100;

	return percent;
}

/*-----------------------------------------------------------------------------
	The pools.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21125230
S32 pools_init( void )
{
	FILE_POOL* F;
	INSTRUMENT_POOL* I;
	S32 i;

	__asm lock inc pool_users

	if( pool_users == 1 )
	{
		files = (FILE_POOL*)AIL_mem_alloc_lock( sizeof(FILE_POOL) );
		if( !files )
		{
			__asm lock dec pool_users
			return 0;
		}

		instruments = (INSTRUMENT_POOL*)AIL_mem_alloc_lock( sizeof(INSTRUMENT_POOL) );
		if( !instruments )
		{
			AIL_mem_free_lock( files );
			files = 0;
			__asm lock dec pool_users
			return 0;
		}

		F = files;
		F->count = 4;
		F->array = (DLSFILE*)AIL_mem_alloc_lock( F->count * sizeof(DLSFILE) );

		for( i = 0; i < F->count; i++ )
		{
			F->array[i].prev = &F->array[i - 1];
			F->array[i].next = &F->array[i + 1];
			F->array[i].index = -1;
		}

		F->array[0].prev = 0;
		F->array[F->count - 1].next = 0;
		F->used = 0;
		F->free = F->array;
		for( i = 0; i < POOL_HASH_SIZE; i++ )
			F->hash[i] = 0;

		I = instruments;
		I->count = 128;
		I->array = (INSTRUMENT*)AIL_mem_alloc_lock( I->count * sizeof(INSTRUMENT) );

		for( i = 0; i < I->count; i++ )
		{
			I->array[i].prev = &I->array[i - 1];
			I->array[i].next = &I->array[i + 1];
			I->array[i].index = -1;
		}

		I->array[0].prev = 0;
		I->array[I->count - 1].next = 0;
		I->used = 0;
		I->free = I->array;
		for( i = 0; i < POOL_HASH_SIZE; i++ )
			I->hash[i] = 0;
	}

	return 1;
}

// FUNCTION: MSS32 0x21125390
void pools_shutdown( void )
{
	FILE_POOL* F;
	INSTRUMENT_POOL* I;

	__asm lock dec pool_users

	if( !pool_users )
	{
		F = files;

		if( F->array )
		{
			DLSFILE* D;
			for( D = F->used; D; D = F->used )
				F->release( D );

			F->count = 0;
			AIL_mem_free_lock( F->array );
			F->array = 0;
		}

		I = instruments;

		if( I->array )
		{
			while( I->used )
				I->release( I->used );

			I->count = 0;
			AIL_mem_free_lock( I->array );
			I->array = 0;
		}

		AIL_mem_free_lock( files );
		AIL_mem_free_lock( instruments );
		files = 0;
		instruments = 0;
	}
}

inline DLSFILE* FILE_POOL::alloc( U32 h )
{
	DLSFILE* F;
	DLSFILE* old_array;
	DLSFILE* new_array;
	S32 old_count;
	S32 new_count;
	S32 delta;
	S32 i;

	if( !free )
	{
		old_count = count;
		old_array = array;
		new_count = old_count + 4;

		new_array = (DLSFILE*)AIL_mem_alloc_lock( new_count * sizeof(DLSFILE) );
		if( !new_array )
			return 0;

		delta = (U8*)new_array - (U8*)old_array;

		for( i = 0; i < old_count; i++ )
		{
			new_array[i] = old_array[i];

			if( new_array[i].hash_next )
				new_array[i].hash_next = (DLSFILE*)( (U8*)new_array[i].hash_next + delta );
			if( new_array[i].hash_prev )
				new_array[i].hash_prev = (DLSFILE*)( (U8*)new_array[i].hash_prev + delta );
			if( new_array[i].next )
				new_array[i].next = (DLSFILE*)( (U8*)new_array[i].next + delta );
			if( new_array[i].prev )
				new_array[i].prev = (DLSFILE*)( (U8*)new_array[i].prev + delta );
		}

		if( hash[0] )
			hash[0] = (DLSFILE*)( (U8*)hash[0] + delta );

		for( i = old_count; i < new_count; i++ )
		{
			new_array[i].index = -1;
			new_array[i].prev = &new_array[i - 1];
			new_array[i].next = &new_array[i + 1];
		}

		new_array[old_count].prev = 0;
		new_array[new_count - 1].next = 0;
		used = (DLSFILE*)( (U8*)used + delta );
		count = new_count;
		free = &new_array[old_count];

		AIL_mem_free_lock( array );
		array = new_array;
	}

	F = free;
	free = F->next;

	F->next = used;
	F->prev = 0;
	if( used )
		used->prev = F;
	used = F;

	F->hash = h;
	F->hash_next = hash[h];
	F->hash_prev = 0;
	if( hash[h] )
		hash[h]->hash_prev = F;
	hash[h] = F;

	F->index = (U32)( (U8*)F - (U8*)array ) / sizeof(DLSFILE);

	F->name[0] = 0;
	F->image = 0;
	F->ptbl = 0;
	F->cues = 0;
	F->waves = 0;

	return F;
}

inline INSTRUMENT* INSTRUMENT_POOL::alloc( U32 h )
{
	INSTRUMENT* I;
	INSTRUMENT* old_array;
	INSTRUMENT* new_array;
	S32 old_count;
	S32 new_count;
	S32 delta;
	S32 i;

	if( !free )
	{
		old_count = count;
		new_count = old_count + 128;
		old_array = array;

		new_array = (INSTRUMENT*)AIL_mem_alloc_lock( new_count * sizeof(INSTRUMENT) );
		if( !new_array )
			return 0;

		delta = (U8*)new_array - (U8*)old_array;

		for( i = 0; i < old_count; i++ )
		{
			new_array[i] = old_array[i];

			if( new_array[i].hash_next )
				new_array[i].hash_next = (INSTRUMENT*)( (U8*)new_array[i].hash_next + delta );
			if( new_array[i].hash_prev )
				new_array[i].hash_prev = (INSTRUMENT*)( (U8*)new_array[i].hash_prev + delta );
			if( new_array[i].next )
				new_array[i].next = (INSTRUMENT*)( (U8*)new_array[i].next + delta );
			if( new_array[i].prev )
				new_array[i].prev = (INSTRUMENT*)( (U8*)new_array[i].prev + delta );
		}

		if( hash[0] )
			hash[0] = (INSTRUMENT*)( (U8*)hash[0] + delta );

		for( i = old_count; i < new_count; i++ )
		{
			new_array[i].index = -1;
			new_array[i].prev = &new_array[i - 1];
			new_array[i].next = &new_array[i + 1];
		}

		new_array[old_count].prev = 0;
		new_array[new_count - 1].next = 0;

		used = (INSTRUMENT*)( (U8*)used + delta );
		free = &new_array[old_count];
		count = new_count;

		AIL_mem_free_lock( array );
		array = new_array;
	}

	I = free;
	free = I->next;

	I->next = used;
	I->prev = 0;
	if( used )
		used->prev = I;
	used = I;

	I->hash = h;
	I->hash_next = hash[h];
	I->hash_prev = 0;
	if( hash[h] )
		hash[h]->hash_prev = I;
	hash[h] = I;

	I->index = (U32)( (U8*)I - (U8*)array ) / sizeof(INSTRUMENT);

	I->file = -1;
	I->region = 0;
	I->art = 0;

	return I;
}

static void load_wave( DLSFILE* F, U32* list, U32 offset, U32 flags );
static void load_instrument( DLSFILE* F, U32* list );

// FUNCTION: MSS32 0x21125ce0
static S32 chunk_in( U32* chunk, U32* list )
{
	return chunk < NEXT_CHUNK( list );
}

// Loads a collection's image, which the collection then owns.
// FUNCTION: MSS32 0x21125720
S32 load_collection( U32* image, DLSFILE** file, const char* name, U32 flags )
{
	DLSFILE* F;
	INSTRUMENT* I;
	REGION* R;
	U32* chunk;
	U32* sub;
	U32 i;

	F = files->alloc( 0 );
	if( !F )
	{
		AIL_mem_free_lock( image );
		return DLS_OUT_OF_MEMORY;
	}

	strcpy( F->name, name );
	F->image = image;

	if( image[2] != FOURCC_DLS && image[2] != FOURCC_MLS )
	{
		files->release( F );
		return DLS_INVALID_FILE;
	}

	for( chunk = image + 3; chunk_in( chunk, image ); chunk = NEXT_CHUNK( chunk ) )
	{
		if( chunk[0] == FOURCC_PTBL )
		{
			F->ptbl = chunk + 2;
			F->cues = (U32*)( (U8*)F->ptbl + F->ptbl[0] );
		}
	}

	F->ptbl[1] &= 0xFFFFFF;

	F->waves = (WAVE*)AIL_mem_alloc_lock( F->ptbl[1] * sizeof(WAVE) );
	if( !F->waves )
	{
		files->release( F );
		return DLS_OUT_OF_MEMORY;
	}

	memset( F->waves, 0, F->ptbl[1] * sizeof(WAVE) );

	for( chunk = image + 3; chunk_in( chunk, image ); chunk = NEXT_CHUNK( chunk ) )
	{
		switch( chunk[0] )
		{
			case FOURCC_LIST:
				switch( chunk[2] )
				{
					case FOURCC_WVPL:
						for( sub = chunk + 3; chunk_in( sub, chunk ); sub = NEXT_CHUNK( sub ) )
						{
							if( sub[0] == FOURCC_LIST && sub[2] == FOURCC_wave )
								load_wave( F, sub, (U8*)sub - (U8*)( chunk + 3 ), flags );
						}
						break;

					case FOURCC_LINS:
						for( sub = chunk + 3; chunk_in( sub, chunk ); sub = NEXT_CHUNK( sub ) )
						{
							if( sub[0] == FOURCC_LIST && sub[2] == FOURCC_INS )
								load_instrument( F, sub );
						}
						break;
				}
				break;

			case FOURCC_COLH:
				F->instruments = chunk[2];
				break;
		}
	}

	// Regions without sample parameters of their own take their wave's.
	for( I = instruments->used; I; I = I->next )
	{
		for( i = 0; i < I->regions; i++ )
		{
			R = &I->region[i];

			if( !R->wsmp.size )
			{
				WSMP* S = &F->waves[R->table_index].wsmp;

				if( S->size )
				{
					R->wsmp = *S;
					R->loop = F->waves[R->table_index].loop;
				}
				else
					R->wsmp = default_wsmp;
			}
		}
	}

	*file = F;
	return DLS_NOERR;
}

static void load_region( INSTRUMENT* I, U32 n, U32* list );
static void load_articulation( INSTRUMENT* I, U32 n, U32* chunk );

// FUNCTION: MSS32 0x21125d00
static void load_instrument( DLSFILE* F, U32* list )
{
	INSTRUMENT* I;
	U32* chunk;
	U32* sub;
	U32 n;

	I = instruments->alloc( 0 );
	if( !I )
		return;

	I->file = F->index;

	for( chunk = list + 3; chunk_in( chunk, list ); chunk = NEXT_CHUNK( chunk ) )
	{
		if( chunk[0] == FOURCC_INSH )
			memcpy( &I->regions, chunk + 2, 12 );
	}

	I->region = (REGION*)AIL_mem_alloc_lock( I->regions * sizeof(REGION) );
	if( !I->region )
	{
		instruments->release( I );
		return;
	}

	memset( I->region, 0, I->regions * sizeof(REGION) );

	if( I->bank & F_INSTRUMENT_DRUMS )
		I->arts = I->regions;
	else
		I->arts = 1;

	I->art = (ART*)AIL_mem_alloc_lock( I->arts * sizeof(ART) );
	if( !I->art )
	{
		instruments->release( I );
		return;
	}

	memset( I->art, 0, I->arts * sizeof(ART) );

	n = 0;

	for( chunk = list + 3; chunk_in( chunk, list ); chunk = NEXT_CHUNK( chunk ) )
	{
		if( chunk[0] == FOURCC_LIST )
		{
			switch( chunk[2] )
			{
				case FOURCC_LRGN:
					for( sub = chunk + 3; chunk_in( sub, chunk ) && n < I->regions; sub = NEXT_CHUNK( sub ) )
					{
						if( sub[0] == FOURCC_LIST && sub[2] == FOURCC_RGN )
							load_region( I, n++, sub );
					}
					break;

				case FOURCC_LART:
					for( sub = chunk + 3; chunk_in( sub, chunk ); sub = NEXT_CHUNK( sub ) )
					{
						if( sub[0] == FOURCC_ART1 )
						{
							load_articulation( I, 0, sub );
							break;
						}
					}
					break;
			}
		}
	}
}

// FUNCTION: MSS32 0x21126210
static void load_articulation( INSTRUMENT* I, U32 n, U32* chunk )
{
	ART* A;
	U32* header;
	S16* block;
	U32 i;
	U32 j;

	A = &I->art[n];
	*A = default_art;

	header = chunk + 2;
	block = (S16*)( (U8*)header + header[0] );
	I->region[n].connections = header;

	for( i = 0; i < header[1]; i++, block += 6 )
	{
		for( j = 0; j < N_ART; j++ )
		{
			if( block[0] == (S16)DLS_connections[j].source && block[1] == (S16)DLS_connections[j].control &&
				block[2] == (S16)DLS_connections[j].destination && block[3] == (S16)DLS_connections[j].transform )
				break;
		}

		if( j < N_ART )
			I->art[n].value[j] = *(S32*)( block + 4 );
	}
}

// FUNCTION: MSS32 0x211262e0
static void load_region( INSTRUMENT* I, U32 n, U32* list )
{
	U32* chunk;
	U32* sub;

	I->region[n].wsmp.size = 0;

	for( chunk = list + 3; chunk_in( chunk, list ); chunk = NEXT_CHUNK( chunk ) )
	{
		switch( chunk[0] )
		{
			case FOURCC_RGNH:
				memcpy( &I->region[n].key_low, chunk + 2, 12 );
				break;

			case FOURCC_WSMP:
			{
				WSMP* W = (WSMP*)( chunk + 2 );
				I->region[n].wsmp = *W;
				if( W->loops )
					I->region[n].loop = *(WLOOP*)( (U8*)W + W->size );
				break;
			}

			case FOURCC_WLNK:
				memcpy( &I->region[n].link_options, chunk + 2, 12 );
				break;

			case FOURCC_LIST:
				if( chunk[2] == FOURCC_LART )
				{
					for( sub = chunk + 3; chunk_in( sub, chunk ); sub = NEXT_CHUNK( sub ) )
					{
						if( sub[0] == FOURCC_ART1 )
						{
							load_articulation( I, n, sub );
							break;
						}
					}
				}
				break;
		}
	}

	if( I->bank & F_INSTRUMENT_DRUMS )
		I->region[n].art = &I->art[n];
	else
		I->region[n].art = I->art;
}

// FUNCTION: MSS32 0x21126480
static void load_wave( DLSFILE* F, U32* list, U32 offset, U32 flags )
{
	char path[260];
	char name[128];
	U32* chunk;
	U32* sub;
	U32* end;
	U32* sub_end;
	U32* fmt;
	U32* data;
	WSMP* S;
	U32 save_0;
	U32 save_2;
	U32 i;
	S32 format;

	if( flags & 2 )
	{
		// Dump the wave to a file of its own.
		strcpy( path, F->name );

		for( i = 0; i < strlen( path ); i++ )
		{
			if( path[i] == '.' )
				break;
		}

		strcpy( path + i, " Samples" );

		if( CreateDirectoryA( path, 0 ) )
			dumped_samples = 0;

		sprintf( name, "%s\\%d.wav", path, dumped_samples++ );

		end = NEXT_CHUNK( list );
		for( chunk = list + 3; chunk < end; chunk = NEXT_CHUNK( chunk ) )
		{
			if( chunk[0] == FOURCC_LIST && chunk[2] == FOURCC_INFO )
			{
				sub_end = NEXT_CHUNK( chunk );
				for( sub = chunk + 3; sub < sub_end; sub = NEXT_CHUNK( sub ) )
				{
					if( sub[0] == FOURCC_INAM )
						sprintf( name, "%s\\%s.wav", path, (char*)( sub + 2 ) );
				}
			}
		}

		save_0 = list[0];
		save_2 = list[2];
		list[0] = FOURCC_RIFF;
		list[2] = FOURCC_WAVE;
		AIL_file_write( name, list, list[1] + 8 );
		list[0] = save_0;
		list[2] = save_2;
	}

	F->ptbl[1] &= 0xFFFFFF;

	for( i = 0; i < F->ptbl[1]; i++ )
	{
		if( F->cues[i] == offset )
			break;
	}

	if( i == F->ptbl[1] )
		return;

	fmt = list + 3;
	while( AIL_strnicmp( (char*)fmt, "fmt ", 4 ) )
		fmt = NEXT_CHUNK( fmt );

	if( *(S16*)( fmt + 2 ) != WAVE_FORMAT_PCM )
	{
		fmt = list + 3;
		while( AIL_strnicmp( (char*)fmt, "pcm ", 4 ) )
			fmt = NEXT_CHUNK( fmt );
	}

	format = DIG_F_MONO_8;

	if( *(S16*)( (U8*)fmt + 10 ) == 1 && *(S16*)( (U8*)fmt + 22 ) == 8 )
		;
	else if( *(S16*)( (U8*)fmt + 10 ) == 2 && *(S16*)( (U8*)fmt + 22 ) == 8 )
		format = DIG_F_STEREO_8;
	else if( *(S16*)( (U8*)fmt + 10 ) == 1 && *(S16*)( (U8*)fmt + 22 ) == 16 )
		format = DIG_F_MONO_16;
	else if( *(S16*)( (U8*)fmt + 10 ) == 2 && *(S16*)( (U8*)fmt + 22 ) == 16 )
		format = DIG_F_STEREO_16;

	data = list + 3;
	while( AIL_strnicmp( (char*)data, "data", 4 ) )
		data = NEXT_CHUNK( data );

	F->waves[i].format = format;
	F->waves[i].rate = (F32)(S32)fmt[3];
	F->waves[i].len = data[1];
	F->waves[i].data = (U8*)( data + 2 );
	F->waves[i].wsmp.size = 0;

	for( chunk = list + 3; chunk_in( chunk, list ); chunk = NEXT_CHUNK( chunk ) )
	{
		if( chunk[0] == FOURCC_WSMP )
		{
			S = (WSMP*)( chunk + 2 );
			F->waves[i].wsmp = *S;
			if( S->loops )
				F->waves[i].loop = *(WLOOP*)( (U8*)S + S->size );
			F->waves[i].has_wsmp = 1;
		}
	}

	F->waves[i].valid = 1;
}

/*-----------------------------------------------------------------------------
	Rendering.
-----------------------------------------------------------------------------*/

static void all_notes_off( S32 channel );
static void note_on( EVENT* E );
static void note_off( EVENT* E );
static void voice_off( VOICE* V, S32 now );

// Attenuation in decibels for a MIDI level.
#define LEVEL_DB( v )		( 20.0F * (F32)log10( 16129.0 / (double)( (v) * (v) ) ) )

// A time in timecents to service periods.
#define TC_PERIODS( tc )	( pow( 2.0, (tc) * ( 1.0F / ( 1200.0F * 65536.0F ) ) ) * 1000000.0 / synth->period )

// FUNCTION: MSS32 0x21126850
static void AILCALLBACK service( U32 user )
{
	SYNTH* S;
	VOICE* V;
	CHANNEL* C;
	EVENT* E;
	BUILD* B;
	U32 begin;
	U32 end;
	S32 elapsed;
	S32 len;
	S32 i;
	F32 eg1;
	F32 eg2;
	F32 lfo_attenuation;
	F32 lfo_pitch;
	F32 total;
	F32 left;
	F32 right;
	F32 pan_left;
	F32 pan_right;
	S32 ratio;
	S32 vol;
	S32 expr;
	S32 pan;
	S32 scale_left;
	S32 scale_right;
	U8* src_end;
	U8* loop_end;
	S32* dest_end;
	S32* start;
	S32 n;
	S32 up;

	S = (SYNTH*)user;

	begin = AIL_us_count();
	elapsed = begin - S->last_us;
	if( elapsed < 0 )
	{
		// Nothing is done about a counter that wrapped, but the test shapes the code.
	}
	elapsed = ( elapsed + 500 ) / 1000;
	S->last_us = begin;

	if( !( ++service_calls & 31 ) )
		elapsed++;

	S->pending += (S32)( (F32)elapsed * S->rate * 0.001F ) * S->channels * 4;

	// Play the queued events.
	while( S->event_out != S->event_in )
	{
		E = &S->event[S->event_out];

		if( instruments->array[E->instrument].index != -1 )
		{
			switch( E->status )
			{
				case 0x80:
					note_off( E );
					break;

				case 0x90:
					note_on( E );
					break;

				case 0xB0:
					if( E->data_1 == 123 )
						all_notes_off( E->channel );
					break;
			}
		}

		if( S->event_out == N_EVENTS - 1 )
			S->event_out = 0;
		else
			S->event_out++;
	}

	B = &S->build[S->current];

	if( B->len == -1 )
	{
		S->pending = 0;
	}
	else
	{
		if( B->len == 0 )
			S->flush( (S32*)B->data, S->build_size, 0, 0, S->MMX );

		start = (S32*)( (U8*)B->data + B->len );

		if( S->build_size - B->len < S->pending )
			len = S->build_size - B->len;
		else
			len = S->pending;

		for( i = 0; i < S->voices; i++ )
		{
			V = &S->voice[i];

			if( !V->active )
				continue;

			C = &S->channel[V->event.channel];

			if( V->release && C->controller[64] < 64 )
			{
				V->release = 0;
				V->eg1.state = 3;
				V->eg2.state = 3;
			}

			eg1 = 0.0F;

			if( V->eg1.on )
			{
				switch( V->eg1.state )
				{
					case 0:
						if( V->eg1.attack_count > 0 )
						{
							V->eg1.level -= V->eg1.attack_step;
							if( V->eg1.level < 0.0F )
								V->eg1.level = 0.0F;
							V->eg1.attack_count--;
						}
						else
						{
							V->eg1.level = 0.0F;
							V->eg1.state = 1;
						}
						break;

					case 1:
						if( V->eg1.level < V->eg1.sustain )
							V->eg1.level += V->eg1.decay_step;
						else
						{
							V->eg1.level = V->eg1.sustain;
							V->eg1.state = 2;
						}
						break;

					case 3:
						if( V->eg1.release_count > 0 )
						{
							V->eg1.level += V->eg1.release_step;
							V->eg1.release_count--;
						}
						else
							V->active = 0;
						break;
				}

				if( V->eg1.level >= 96.0F )
					V->active = 0;

				if( !V->active )
					continue;

				eg1 = V->eg1.level;
			}

			eg2 = 0.0F;

			if( V->eg2.on )
			{
				switch( V->eg2.state )
				{
					case 0:
						if( V->eg2.attack_count > 0 )
						{
							V->eg2.level -= V->eg2.attack_step;
							if( V->eg2.level < 0.0F )
								V->eg2.level = 0.0F;
							V->eg2.attack_count--;
						}
						else
						{
							V->eg2.level = 0.0F;
							V->eg2.state = 1;
						}
						break;

					case 1:
						if( ( V->eg2.range > 0.0F ) ? ( V->eg2.level < V->eg2.sustain ) : ( V->eg2.level > V->eg2.sustain ) )
							V->eg2.level += V->eg2.decay_step;
						else
						{
							V->eg2.level = V->eg2.sustain;
							V->eg2.state = 2;
						}
						break;

					case 3:
						up = ( V->eg2.range > 0.0F ) ? ( V->eg2.level < V->eg2.range ) : ( V->eg2.level > V->eg2.range );
						if( V->eg2.release_count > 0 )
						{
							if( up )
								V->eg2.level += V->eg2.release_step;
							V->eg2.release_count--;
						}
						else
							V->eg2.level = V->eg2.range;
						break;
				}

				eg2 = V->eg2.range - V->eg2.level;
			}

			if( V->lfo_delay > 0 )
			{
				V->lfo_delay--;
				lfo_attenuation = 0.0F;
				lfo_pitch = 0.0F;
			}
			else
			{
				F32 s = (F32)sin( V->lfo_phase );

				V->lfo_phase += V->lfo_step;
				if( V->lfo_phase >= 6.2831855F )
					V->lfo_phase -= 6.2831855F;

				lfo_attenuation = ( (F32)C->controller[1] * V->lfo_cc1_attenuation * 0.0078125F + V->lfo_attenuation ) * s;
				lfo_pitch = ( (F32)C->controller[1] * V->lfo_cc1_pitch * 0.0078125F + V->lfo_pitch ) * s;
			}

			ratio = (S32)( (F32)pow( 2.0, ( C->bend + C->fine_tune + V->pitch + lfo_pitch + eg2 ) * ( 1.0F / 1200.0F ) ) * V->wave->rate * 65536.0F / S->rate );

			vol = C->controller[7];
			expr = C->controller[11];
			pan = C->controller[10] + V->pan;

			if( pan < 0 )
				pan = 0;
			else if( pan > 127 )
				pan = 127;

			total = ( vol ? LEVEL_DB( vol ) : 999.0F );
			total = ( expr ? LEVEL_DB( expr ) : 999.0F ) + V->attenuation + total + lfo_attenuation + eg1;
			total -= (F32)AIL_get_preference( DLS_VOLUME_BOOST );

			if( total < 0.0F )
				total = 0.0F;

			if( V->operation & M_DEST_STEREO )
			{
				pan_left = ( pan != 127 ) ? 20.0F * (F32)log10( sqrt( 127.0F / (F32)( 127 - pan ) ) ) : 999.0F;
				pan_right = ( pan != 0 ) ? 20.0F * (F32)log10( sqrt( 127.0F / (F32)pan ) ) : 999.0F;

				left = pan_left + total;
				right = pan_right + total;

				scale_left = ( left > 0.0F ) ? (S32)( 2047.0 / pow( 10.0, left * 0.05F ) ) : 2047;
				scale_right = ( right > 0.0F ) ? (S32)( 2047.0 / pow( 10.0, right * 0.05F ) ) : 2047;

				if( V->eg1.state && !scale_left && !scale_right )
				{
					V->active = 0;
					continue;
				}
			}
			else
			{
				scale_right = 0;
				scale_left = ( total > 0.0F ) ? (S32)( 2047.0 / pow( 10.0, total * 0.05F ) ) : 2047;

				if( V->eg1.state && !scale_left )
				{
					V->active = 0;
					continue;
				}
			}

			if( AIL_get_preference( DLS_ENABLE_FILTERING ) )
				V->operation |= M_FILTER;
			else
				V->operation &= ~M_FILTER;

			if( len > 0 )
			{
				U8* src;
				S32* dest;

				dest = start;
				dest_end = (S32*)( (U8*)start + len );

				for(;;)
				{
					src = V->wave->data + V->pos;
					loop_end = 0;

					if( (S32)V->pos < V->loop_end )
					{
						n = V->loop_end - V->pos;
						loop_end = src + n;
					}
					else
						n = V->wave->len - V->pos;

					src_end = src + n;

					S->merge( (const void**)&src, &V->fract, src_end, &dest, dest_end, &V->left_val, &V->right_val, ratio, scale_left, scale_right, V->operation, S->MMX );

					V->pos = src - V->wave->data;

					if( !loop_end )
						break;

					if( src < loop_end && dest >= dest_end )
						break;

					V->pos = V->loop_start;
					if( dest >= dest_end )
						break;
				}
			}

			if( (S32)V->pos >= (S32)V->wave->len )
				V->active = 0;
		}

		B->len += len;
		S->pending -= len;

		if( B->len >= S->build_size )
		{
			B->len = -1;
			S->ready[S->ready_in] = B;

			if( S->ready_in == 2 )
				S->ready_in = 0;
			else
				S->ready_in++;

			S->ready_count++;

			if( S->current == 1 )
				S->current = 0;
			else
				S->current++;
		}
	}

	// While bootstrapping, wait for two finished buffers. This way out skips the timing below.
	if( S->ready_count < 2 && AIL_get_preference( DLS_STREAM_BOOTSTRAP ) )
		return;

	// Hand finished buffers to the output.
	while( S->ready_out != S->ready_in )
	{
		n = S->buffer_ready( S->user );
		if( n == -1 )
			break;

		B = S->ready[S->ready_out];
		{
			S32* data = (S32*)B->data;
			void* out = S->buffer_address( S->user, n );
			S->copy( data, S->build_size, out, S->format, S->MMX );
		}
		S->buffer_load( S->user, n );
		B->len = 0;

		if( S->ready_out == 2 )
			S->ready_out = 0;
		else
			S->ready_out++;
	}

	end = AIL_us_count();
	if( end < begin )
		S->cpu_us += end - begin - 1;
	else
		S->cpu_us += end - begin;
	if( S->cpu_us > 10000000 )
	{
		S->cpu_ms += S->cpu_us / 1000;
		S->cpu_us %= 1000;
	}
}

// FUNCTION: MSS32 0x21127140
static void all_notes_off( S32 channel )
{
	S32 i;

	for( i = 0; i < synth->voices; i++ )
	{
		if( synth->voice[i].active )
			voice_off( &synth->voice[i], 0 );
	}
}

// Stops a voice at once, or lets it go into its release.
// FUNCTION: MSS32 0x21127190
static void voice_off( VOICE* V, S32 now )
{
	if( now )
		V->active = 0;
	else
		V->release = 1;
}

// FUNCTION: MSS32 0x21127430
static void voice_start( VOICE* V, EVENT* E, S32 key, REGION* R )
{
	DLSFILE* F;
	S32 value;
	S32 time;
	S32 time2;
	F32 range;

	F = &files->array[instruments->array[E->instrument].file];

	V->key = key;
	V->wave = &F->waves[R->table_index];
	V->active = 1;
	V->release = 0;
	V->pos = 0;
	V->fract = 0;
	V->left_val = 0;
	V->right_val = 0;
	V->event = *E;
	V->region = R;
	V->bytes = ( V->wave->format & DIG_F_16BITS_MASK ) ? 2 : 1;
	V->lfo_phase = 0.0F;
	V->operation = ( ( ( synth->format & DIG_F_STEREO_MASK ) | 0x60 ) >> 1 ) | ( ( V->wave->format & DIG_F_16BITS_MASK ) << 1 );

	V->pitch = (F32)( ( R->art->KEY_PITCH * V->key ) >> 7 ) + (F32)R->wsmp.fine_tune - (F32)( (S32)( R->wsmp.unity_note * R->art->KEY_PITCH ) >> 7 );

	V->attenuation = LEVEL_DB( E->data_2 );
	if( R->wsmp.gain != ABSENT )
		V->attenuation -= (F32)R->wsmp.gain * ( 1.0F / 655360.0F );

	V->pan = ( (S32)( (F32)R->art->PAN * ( 1.0F / 655360.0F ) ) << 7 ) / 100;

	value = R->art->EG1_ATTENUATION;
	if( value == ABSENT )
		V->eg1.on = 0;
	else
	{
		V->eg1.on = 1;
		V->eg1.state = 0;
		range = (F32)value * ( -1.0F / 655360.0F );
		V->eg1.range = range;
		V->eg1.level = range;

		time = R->art->EG1_ATTACK;
		if( time != ABSENT )
		{
			if( R->art->EG1_VEL_ATTACK != ABSENT )
				time += ( R->art->EG1_VEL_ATTACK / 128 ) * E->data_2;

			time = (S32)TC_PERIODS( time );
			V->eg1.attack_count = time;
			if( time )
				V->eg1.attack_step = range / (F32)time;
		}
		else
			V->eg1.attack_count = 0;

		V->eg1.sustain = range - ( (F32)R->art->EG1_SUSTAIN * ( 1.0F / 655360.0F ) ) * range * 0.01F;

		time = R->art->EG1_DECAY;
		if( time != ABSENT )
		{
			if( R->art->EG1_KEY_DECAY != ABSENT )
				time += ( R->art->EG1_KEY_DECAY / 128 ) * V->key;

			V->eg1.decay_step = range / (F32)TC_PERIODS( time );
		}
		else
			V->eg1.decay_step = V->eg1.sustain;

		time = R->art->EG1_RELEASE;
		if( time != ABSENT )
		{
			time = (S32)TC_PERIODS( time );
			V->eg1.release_count = time;
			if( time )
				V->eg1.release_step = range / (F32)time;
		}
		else
			V->eg1.release_count = 0;
	}

	value = R->art->EG2_PITCH;
	if( value == ABSENT )
		V->eg2.on = 0;
	else
	{
		V->eg2.on = 1;
		V->eg2.state = 0;
		range = (F32)value * ( 1.0F / 65536.0F );
		V->eg2.range = range;
		V->eg2.level = range;

		time2 = R->art->EG2_ATTACK;
		if( time2 != ABSENT )
		{
			if( R->art->EG2_VEL_ATTACK != ABSENT )
				time2 += ( R->art->EG2_VEL_ATTACK / 128 ) * E->data_2;

			time2 = (S32)TC_PERIODS( time2 );
			V->eg2.attack_count = time2;
			if( time2 )
				V->eg2.attack_step = range / (F32)time2;
		}
		else
			V->eg2.attack_count = 0;

		V->eg2.sustain = range - ( (F32)R->art->EG2_SUSTAIN * ( 1.0F / 655360.0F ) ) * range * 0.01F;

		time2 = R->art->EG2_DECAY;
		if( time2 != ABSENT )
		{
			if( R->art->EG2_KEY_DECAY != ABSENT )
				time2 += ( R->art->EG2_KEY_DECAY / 128 ) * V->key;

			V->eg2.decay_step = range / (F32)TC_PERIODS( time2 );
		}
		else
			V->eg2.decay_step = V->eg2.sustain;

		time2 = R->art->EG2_RELEASE;
		if( time2 != ABSENT )
		{
			time2 = (S32)TC_PERIODS( time2 );
			V->eg2.release_count = time2;
			if( time2 )
				V->eg2.release_step = range / (F32)time2;
		}
		else
			V->eg2.release_count = 0;
	}

	V->lfo_phase = 0.0F;

	value = R->art->LFO_DELAY;
	if( value == ABSENT )
		V->lfo_delay = 0;
	else
		V->lfo_delay = (S32)TC_PERIODS( value );

	range = (F32)pow( 2.0, ( (F32)R->art->LFO_FREQUENCY * ( 1.0F / 65536.0F ) - 6900.0F ) * ( 1.0F / 1200.0F ) );
	V->lfo_step = (F32)( (F32)( (F32)( range * 440.0F ) * synth->period ) * 6.2831855F ) * 1E-06F;

	value = R->art->LFO_ATTENUATION;
	time = R->art->LFO_CC1_ATTENUATION;
	V->lfo_attenuation = ( value == ABSENT ) ? 0.0F : (F32)value * ( 1.0F / 655360.0F );
	V->lfo_cc1_attenuation = ( time == ABSENT ) ? 0.0F : (F32)time * ( 1.0F / 655360.0F );
	value = R->art->LFO_PITCH;
	time = R->art->LFO_CC1_PITCH;
	V->lfo_pitch = ( value == ABSENT ) ? 0.0F : (F32)value * ( 1.0F / 65536.0F );
	V->lfo_cc1_pitch = ( time == ABSENT ) ? 0.0F : (F32)time * ( 1.0F / 65536.0F );

	if( !R->wsmp.loops )
	{
		V->loop_len = 0;
		V->loop_start = -1;
		V->loop_end = -1;
	}
	else
	{
		V->loop_start = R->loop.start * V->bytes;
		time = R->loop.length * V->bytes;
		V->loop_len = time;
		V->loop_end = V->loop_start + time;
	}
}

// FUNCTION: MSS32 0x211271b0
static void note_on( EVENT* E )
{
	INSTRUMENT* I;
	REGION* R;
	VOICE* V;
	VOICE* W;
	S32 key;
	S32 first;
	S32 found;
	S32 c;
	U32 i;
	S32 j;

	key = E->data_1;

	if( E->channel != 9 )
	{
		key += synth->channel[E->channel].coarse_tune;

		if( key > 127 )
			key = 127;
		else if( key < 0 )
			key = 0;
	}

	I = &instruments->array[E->instrument];
	R = I->region;

	for( i = 0; i < I->regions; i++, R++ )
	{
		if( key >= (S32)R->key_low && key <= (S32)R->key_high )
			break;
	}

	if( i == I->regions )
		return;

	if( !files->array[I->file].waves[R->table_index].valid )
		return;

	for( j = 0; j < synth->voices; j++ )
	{
		V = &synth->voice[j];
		if( !V->active )
			break;
	}

	if( j == synth->voices )
	{
		// Take a voice from the channel least likely to be missed.
		first = ( E->channel == 9 ) ? 0 : E->channel;
		found = 0;

		for( c = 15; c >= first; c-- )
		{
			if( found )
				break;

			if( c == 9 )
				continue;

			for( j = 0; j < synth->voices; j++ )
			{
				V = &synth->voice[j];
				if( V->event.channel == c )
				{
					V->active = 0;
					found = 1;
					break;
				}
			}
		}

		if( !found )
			return;
	}

	if( !( R->options & 1 ) )
	{
		for( j = 0; j < synth->voices; j++ )
		{
			W = &synth->voice[j];
			if( W->active && W->event.instrument == E->instrument &&
				W->event.channel == E->channel && W->event.data_1 == E->data_1 )
				voice_off( W, 1 );
		}
	}

	if( R->key_group )
	{
		for( j = 0; j < synth->voices; j++ )
		{
			W = &synth->voice[j];
			if( W->active && W->event.instrument == E->instrument &&
				W->region->key_group == R->key_group )
				voice_off( W, 1 );
		}
	}

	voice_start( V, E, key, R );
}

// FUNCTION: MSS32 0x21127a30
static void note_off( EVENT* E )
{
	S32 i;

	for( i = 0; i < synth->voices; i++ )
	{
		if( synth->voice[i].active && synth->voice[i].event.channel == E->channel &&
			synth->voice[i].event.data_1 == E->data_1 )
			voice_off( &synth->voice[i], 0 );
	}
}

static S32 find_instrument( U32 bank, U32 patch, S32 drums );
static void reset_channel( S32 ch, S32 value, S32 patch );
static void data_entry( S32 ch, S32 msb, S32 lsb );
static void AILCALL pitch_bend( S32 ch, S32 lsb, S32 msb );

// The XMIDI driver's event callback: events for our instruments are
// queued for the service timer.
// FUNCTION: MSS32 0x21127a90
static S32 AILCALLBACK event_callback( HMDIDRIVER mdi, HSEQUENCE S, S32 status, S32 data_1, S32 data_2 )
{
	S32 type;
	S32 ch;
	S32 found;
	S32 changed;
	U32 bank;
	U32 patch;
	S32 i;

	ch = status;
	type = status & 0xF0;
	ch &= 0x0F;

	if( type == 0xB0 && data_1 == 105 )
	{
		data_2 |= ch << 7;
		found = -1;

		for( i = 0; i < 2; i++ )
		{
			if( DLS_sysex[i][sysex_match[i]] == data_2 )
			{
				if( DLS_sysex[i][++sysex_match[i]] == -1 )
				{
					sysex_match[i] = 0;
					found = i;
					break;
				}
			}
			else
				sysex_match[i] = 0;
		}

		switch( found )
		{
			case 0:
				synth->enabled = 1;
				break;

			case 1:
				synth->enabled = 0;
				break;
		}
	}
	else if( synth->enabled && type < 0xF0 && type >= 0x80 && type != 0xA0 )
	{
		if( type == 0x90 && !data_2 )
			type = 0x80;

		changed = 0;

		if( type == 0xC0 )
		{
			synth->channel[ch].patch = data_1;
			changed = 1;
		}
		else if( type == 0xB0 )
		{
			if( data_1 == 0x72 )
			{
				if( AIL_get_preference( DLS_BANK_SELECT_ALIAS ) )
				{
					synth->channel[ch].bank_msb = 0;
					synth->channel[ch].bank_lsb = data_2;
					changed = 1;
				}
			}
			else if( data_1 == 0x20 )
			{
				synth->channel[ch].bank_lsb = data_2;
				changed = 1;
			}
			else if( data_1 == 0 )
			{
				synth->channel[ch].bank_msb = data_2;
				changed = 1;
			}
		}

		if( synth->channel[ch].instrument == -1 || changed )
		{
			bank = synth->channel[ch].bank_msb * 128 + synth->channel[ch].bank_lsb;
			patch = synth->channel[ch].patch;
			synth->channel[ch].instrument = find_instrument( bank, patch, ch == 9 );
		}

		switch( type )
		{
			case 0xB0:
				synth->channel[ch].controller[data_1] = (S8)data_2;

				switch( data_1 )
				{
					case 6:
						data_entry( ch, data_2, -1 );
						break;

					case 38:
						data_entry( ch, -1, data_2 );
						break;

					case 121:
						reset_channel( ch, data_2, 0 );
						break;
				}
				break;

			case 0xE0:
				pitch_bend( ch, data_1, data_2 );
				break;
		}

		if( synth->channel[ch].instrument != -1 )
		{
			synth->event[synth->event_in].status = (U8)type;
			synth->event[synth->event_in].channel = (U8)ch;
			synth->event[synth->event_in].data_1 = (U8)data_1;
			synth->event[synth->event_in].data_2 = (U8)data_2;
			synth->event[synth->event_in].instrument = synth->channel[ch].instrument;

			if( synth->event_in == N_EVENTS - 1 )
				synth->event_in = 0;
			else
				synth->event_in++;
		}

		if( ( type == 0x90 || type == 0x80 ) && synth->channel[ch].instrument != -1 )
			return 1;

		if( AIL_get_preference( DLS_GM_PASSTHROUGH ) )
		{
			if( synth->old_event )
				return synth->old_event( mdi, S, status, data_1, data_2 );

			return 0;
		}

		return 1;
	}

	return !AIL_get_preference( DLS_GM_PASSTHROUGH );
}

// FUNCTION: MSS32 0x21127e30
static S32 find_instrument( U32 bank, U32 patch, S32 drums )
{
	INSTRUMENT* I;

	if( drums )
		bank |= F_INSTRUMENT_DRUMS;

	for( I = instruments->used; I; I = I->next )
	{
		if( I->bank == bank && I->patch == patch )
			return I->index;
	}

	// Any kit will do for drums.
	if( drums )
	{
		for( I = instruments->used; I; I = I->next )
		{
			if( I->bank == F_INSTRUMENT_DRUMS && I->patch == patch )
				return I->index;
		}
	}

	return -1;
}

// FUNCTION: MSS32 0x21127ea0
static void reset_channel( S32 ch, S32 value, S32 patch )
{
	synth->channel[ch].bend = 0.0F;
	synth->channel[ch].bend_range = (F32)AIL_get_preference( MDI_DEFAULT_BEND_RANGE ) * 100.0F;
	synth->channel[ch].coarse_tune = 0;
	synth->channel[ch].fine_tune = 0.0F;
	synth->channel[ch].controller[1] = 0;
	synth->channel[ch].controller[6] = 0;
	synth->channel[ch].controller[38] = 0;
	synth->channel[ch].controller[64] = 0;
	synth->channel[ch].controller[91] = 40;
	synth->channel[ch].controller[93] = 0;
	synth->channel[ch].controller[100] = 0;
	synth->channel[ch].controller[101] = 0;
	synth->channel[ch].controller[0] = 0;
	synth->channel[ch].controller[32] = 0;

	if( value == 127 )
	{
		synth->channel[ch].controller[7] = 100;
		synth->channel[ch].controller[10] = 64;
		synth->channel[ch].controller[11] = 127;
	}

	if( patch )
	{
		synth->channel[ch].bank_lsb = 0;
		synth->channel[ch].bank_msb = 0;
		synth->channel[ch].patch = 0;
		synth->channel[ch].instrument = find_instrument( 0, 0, ch == 9 );
	}
}

// FUNCTION: MSS32 0x21128000
static void data_entry( S32 ch, S32 msb, S32 lsb )
{
	CHANNEL* C;
	S32 value;
	S32 rpn;

	if( msb == -1 )
		msb = synth->channel[ch].controller[6];

	if( lsb == -1 )
		lsb = synth->channel[ch].controller[38];

	value = ( msb << 7 ) | lsb;

	C = &synth->channel[ch];
	rpn = ( synth->channel[ch].controller[101] << 7 ) | C->controller[100];

	switch( rpn )
	{
		case 0:
			C->bend_range = (F32)value * 0.78125F;
			break;

		case 1:
			C->fine_tune = (F32)( value - 8192 ) * 0.012207031F;
			break;

		case 2:
			C->coarse_tune = msb - 64;
			break;
	}
}

// FUNCTION: MSS32 0x211280b0
static void AILCALL pitch_bend( S32 ch, S32 lsb, S32 msb )
{
	CHANNEL* C = &synth->channel[ch];

	C->bend = ( (F32)( ( msb - 64 ) * 128 + lsb ) * ( 1.0F / 8192.0F ) ) * C->bend_range;
}

// The XMIDI driver's timbre callback: our instruments are always there.
// FUNCTION: MSS32 0x21128100
static S32 AILCALLBACK timbre_callback( HMDIDRIVER mdi, S32 bank, S32 patch )
{
	if( find_instrument( bank, patch, 0 ) == -1 )
	{
		if( synth->old_timbre )
			return synth->old_timbre( mdi, bank, patch );

		return 0;
	}

	return 1;
}

// FUNCTION: MSS32 0x21128150
static S32 open_synth( U32* handle, U32 flags, HMDIDRIVER mdi, S32 format, S32 rate, S32 buffer_size, U32 user, BUFFER_READY buffer_ready, BUFFER_ADDRESS buffer_address, BUFFER_LOAD buffer_load )
{
	HPROVIDER mixer;
	MIXER_FLUSH flush;
	MIXER_MERGE merge;
	MIXER_COPY copy;
	S32 i;

	if( synth )
		return DLS_ALREADY_OPEN;

	synth = (SYNTH*)AIL_mem_alloc_lock( sizeof(SYNTH) );
	if( !synth )
		return DLS_OUT_OF_MEMORY;

	if( handle )
		*handle = (U32)synth;

	memset( synth, 0, sizeof(SYNTH) );

	if( !pools_init() )
		return DLS_OUT_OF_MEMORY;

	synth->mdi = mdi;
	synth->format = format;
	synth->rate = (F32)rate;
	synth->buffer_size = buffer_size;
	synth->user = user;
	synth->buffer_ready = buffer_ready;
	synth->buffer_address = buffer_address;
	synth->buffer_load = buffer_load;
	synth->channels = ( format & DIG_F_STEREO_MASK ) ? 2 : 1;
	synth->bytes = ( format & DIG_F_16BITS_MASK ) ? 2 : 1;
	synth->frame = synth->bytes * synth->channels;

	RIB_INTERFACE_ENTRY MIXER[] =
	{
		{ RIB_FUNCTION, "MIXER_flush", (U32)&flush, 0 },
		{ RIB_FUNCTION, "MIXER_merge", (U32)&merge, 0 },
		{ RIB_FUNCTION, "MIXER_copy", (U32)&copy, 0 },
	};

	RIB_enumerate_providers( "MSS mixer services", 0, &mixer );
	RIB_request_interface( mixer, "MSS mixer services", 3, MIXER );

	synth->merge = merge;
	synth->flush = flush;
	synth->copy = copy;

	for( i = 0; i < NUM_CHANS; i++ )
		reset_channel( i, 127, 1 );

	synth->event_in = 0;
	synth->event_out = 0;

	synth->voices = AIL_get_preference( DLS_VOICE_LIMIT );
	synth->voice = (VOICE*)AIL_mem_alloc_lock( synth->voices * sizeof(VOICE) );
	if( !synth->voice )
	{
		close_synth( *handle, 0 );
		return DLS_OUT_OF_MEMORY;
	}

	memset( synth->voice, 0, synth->voices * sizeof(VOICE) );

	synth->period = 1000000.0F / (F32)AIL_get_preference( DLS_TIMEBASE );

	synth->timer = AIL_register_timer( service );
	if( synth->timer == -1 )
	{
		close_synth( *handle, 0 );
		return DLS_TIMER_FAILED;
	}

	AIL_set_timer_user( synth->timer, (U32)synth );
	AIL_set_timer_period( synth->timer, (U32)synth->period );

	synth->build_size = ( synth->buffer_size / synth->bytes ) << 2;

	for( i = 0; i < N_BUFFERS; i++ )
	{
		synth->build[i].len = 0;
		synth->build[i].data = AIL_mem_alloc_lock( synth->build_size );

		if( !synth->build[i].data )
		{
			close_synth( *handle, 0 );
			return DLS_OUT_OF_MEMORY;
		}
	}

	synth->ready_in = 0;
	synth->ready_out = 0;
	synth->ready_count = 0;
	synth->current = 0;
	synth->extras = 0;
	synth->extra = 0;

	synth->old_event = AIL_register_event_callback( synth->mdi, event_callback );
	synth->old_timbre = AIL_register_timbre_callback( synth->mdi, timbre_callback );

	synth->MMX = AIL_MMX_available();
	synth->pending = 0;
	synth->last_us = AIL_us_count();
	synth->enabled = 1;

	AIL_start_timer( synth->timer );

	return DLS_NOERR;
}

// FUNCTION: MSS32 0x21128530
static S32 close_synth( U32 handle, U32 flags )
{
	S32 i;

	if( !synth )
		return DLS_NOT_OPEN;

	if( handle != (U32)synth )
		return DLS_INVALID_HANDLE;

	AIL_register_event_callback( synth->mdi, synth->old_event );
	synth->old_event = 0;

	AIL_register_timbre_callback( synth->mdi, synth->old_timbre );
	synth->old_timbre = 0;

	if( synth->timer != -1 )
	{
		AIL_release_timer_handle( synth->timer );
		synth->timer = -1;
	}

	AIL_delay( 1 );

	DLSUnloadAll( handle, 0 );
	pools_shutdown();

	for( i = 0; i < N_BUFFERS; i++ )
	{
		if( synth->build[i].data )
		{
			AIL_mem_free_lock( synth->build[i].data );
			synth->build[i].data = 0;
		}
	}

	if( synth->extra )
	{
		for( i = 0; i < synth->extras; i++ )
		{
			if( synth->extra[i] )
			{
				AIL_mem_free_lock( synth->extra[i] );
				synth->extra[i] = 0;
			}
		}

		AIL_mem_free_lock( synth->extra );
		synth->extra = 0;
	}

	if( synth->voice )
	{
		AIL_mem_free_lock( synth->voice );
		synth->voice = 0;
	}

	AIL_mem_free_lock( synth );
	synth = 0;

	return DLS_NOERR;
}

}
