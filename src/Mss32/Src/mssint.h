/*=============================================================================
	mssint.h: Miles Sound System 6.0d internals, as Mss32.dll needs them.

	Our own declarations. Exported names and their argument sizes come from
	Mss32.dll's export table; everything else (types, layouts, internal
	names) is reconstructed from the binary.
=============================================================================*/

#ifndef _INC_MSSINT
#define _INC_MSSINT

#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

/*-----------------------------------------------------------------------------
	Basic types and conventions.
-----------------------------------------------------------------------------*/

typedef signed char		S8;
typedef unsigned char	U8;
typedef signed short	S16;
typedef unsigned short	U16;
typedef signed long		S32;
typedef unsigned long	U32;
typedef float			F32;

// Exported entry points and the AIL_API_ functions behind them are stdcall;
// everything else uses the module's default, fastcall (/Gr).
#define AILCALL			__stdcall
#define AILCALLBACK		__stdcall

/*-----------------------------------------------------------------------------
	Preferences.
-----------------------------------------------------------------------------*/

#define N_PREFS						45

#define DIG_RESAMPLING_TOLERANCE	0
#define DIG_MIXER_CHANNELS			1
#define DIG_DEFAULT_VOLUME			2
#define MDI_SERVICE_RATE			3
#define MDI_SEQUENCES				4
#define MDI_DEFAULT_VOLUME			5
#define MDI_QUANT_ADVANCE			6
#define MDI_ALLOW_LOOP_BRANCHING	7
#define MDI_DEFAULT_BEND_RANGE		8
#define MDI_DOUBLE_NOTE_OFF			9
#define MDI_SYSEX_BUFFER_SIZE		10
#define DIG_OUTPUT_BUFFER_SIZE		11
#define AIL_MM_PERIOD				12
#define AIL_TIMERS					13
#define DIG_MIN_CHAIN_ELEMENT_SIZE	14
#define DIG_USE_WAVEOUT				15
#define DIG_DS_SECONDARY_SIZE		16
#define DIG_DS_SAMPLE_CEILING		17
#define AIL_LOCK_PROTECTION			18
#define DIG_MIX_USE_MMX				27		// let AIL_process_digital_audio's mixer use MMX
#define DIG_ENABLE_RESAMPLE_FILTER	31
#define DIG_DECODE_BUFFER_SIZE		32
#define DIG_DS_FRAGMENT_SIZE		34
#define DIG_DS_FRAGMENT_CNT			35
#define DIG_DS_USE_PRIMARY			36
#define DIG_DS_DSBCAPS_CTRL3D		37
#define DIG_DS_CREATION_HANDLER		38
#define DIG_REVERB_BUFFER_SIZE		40
#define DIG_DS_MIX_FRAGMENT_CNT		42
#define AIL_MUTEX_PROTECTION		44

extern S32 AIL_preference[N_PREFS];

/*-----------------------------------------------------------------------------
	Errors and formats.
-----------------------------------------------------------------------------*/

// What AIL_file_error reports.
#define AIL_NO_FILE_ERROR			0
#define AIL_OUT_OF_MEMORY			2
#define AIL_FILE_NOT_FOUND			3
#define AIL_CANT_WRITE_FILE			4
#define AIL_CANT_READ_FILE			5
#define AIL_DISK_FULL				6

// AIL_file_read's destination: a new block that starts with the size.
#define FILE_READ_WITH_SIZE			((void*)-1)

// Sample format flags.
#define DIG_F_16BITS_MASK			1
#define DIG_F_STEREO_MASK			2
#define DIG_F_ADPCM_MASK			4

#define DIG_F_MONO_8				0
#define DIG_F_MONO_16				DIG_F_16BITS_MASK
#define DIG_F_STEREO_8				DIG_F_STEREO_MASK
#define DIG_F_STEREO_16				( DIG_F_STEREO_MASK | DIG_F_16BITS_MASK )
#define DIG_F_ADPCM_MONO_16			( DIG_F_ADPCM_MASK | DIG_F_16BITS_MASK )
#define DIG_F_ADPCM_STEREO_16		( DIG_F_ADPCM_MASK | DIG_F_16BITS_MASK | DIG_F_STEREO_MASK )

// Sample data flags.
#define DIG_PCM_SIGN				0x0001
#define DIG_PCM_ORDER				0x0002

// Wave formats the file loaders know, beyond PCM.
#ifndef WAVE_FORMAT_IMA_ADPCM
#define WAVE_FORMAT_IMA_ADPCM		0x0011
#endif
#ifndef WAVE_FORMAT_MPEGLAYER3
#define WAVE_FORMAT_MPEGLAYER3		0x0055
#endif

/*-----------------------------------------------------------------------------
	Timers.
-----------------------------------------------------------------------------*/

typedef S32 HTIMER;
typedef void (AILCALLBACK *AILTIMERCB)( U32 user );

// One timer slot (32 bytes).
typedef struct
{
	S32			status;		// 0 free, 1 stopped, 2 running
	AILTIMERCB	callback;
	U32			user;
	S32			elapsed;	// microseconds since it last fired
	S32			period;		// microseconds between calls
	S32			unused[3];
} AIL_TIMER;

#define AILT_FREE		0
#define AILT_STOPPED	1
#define AILT_RUNNING	2

/*-----------------------------------------------------------------------------
	The Run-time Interface Broker (providers).
-----------------------------------------------------------------------------*/

typedef U32 HPROVIDER;
typedef U32 HPROENUM;
typedef U32 HINTENUM;
typedef U32 HATTRIB;

#define RIB_FUNCTION	0
#define RIB_ATTRIBUTE	1
#define RIB_PREFERENCE	2

typedef struct
{
	S32			type;
	const char*	entry_name;
	U32			token;
	S32			subtype;
} RIB_INTERFACE_ENTRY;

HPROVIDER AILCALL RIB_alloc_provider_handle( U32 module );
S32 AILCALL RIB_register_interface( HPROVIDER provider, const char* name, S32 count, const RIB_INTERFACE_ENTRY* list );
S32 AILCALL RIB_unregister_interface( HPROVIDER provider, const char* name, S32 count, const RIB_INTERFACE_ENTRY* list );
S32 AILCALL RIB_request_interface_entry( HPROVIDER provider, const char* name, S32 type, const char* entry, U32* token );
S32 AILCALL RIB_enumerate_providers( const char* name, HPROENUM* next, HPROVIDER* dest );
S32 AILCALL RIB_load_application_providers( const char* filespec );
void AILCALL RIB_free_provider_library( HPROVIDER provider );
S32 AILCALL RIB_enumerate_interface( HPROVIDER provider, const char* name, S32 type, HINTENUM* next, RIB_INTERFACE_ENTRY* dest );
U32 AILCALL RIB_provider_system_data( HPROVIDER provider, S32 index );
void AILCALL RIB_set_provider_system_data( HPROVIDER provider, S32 index, U32 value );

// Entry points the filter and 3D providers export through the broker.
typedef S32 (AILCALL *PROVIDER_QUERY_ATTRIBUTE)( HATTRIB index );
typedef S32 (AILCALL *FLT_SET_PROVIDER_PREFERENCE)( HATTRIB preference, const void* value );
typedef S32 (AILCALL *FLTSMP_SAMPLE_ATTRIBUTE)( U32 state, HATTRIB index );
typedef S32 (AILCALL *FLTSMP_SET_SAMPLE_PREFERENCE)( U32 state, HATTRIB preference, const void* value );
typedef S32 (AILCALL *M3D_SET_PROVIDER_PREFERENCE)( HATTRIB preference, const void* value );
typedef S32 (AILCALL *M3D_SAMPLE_QUERY_ATTRIBUTE)( U32 sample, HATTRIB index );
typedef S32 (AILCALL *M3D_SET_SAMPLE_PREFERENCE)( U32 sample, HATTRIB preference, const void* value );

// What a 3D provider keeps as its system data: its entry points, from its
// "MSS 3D audio services" and "MSS 3D sample services" interfaces.
typedef struct
{
	PROVIDER_QUERY_ATTRIBUTE	PROVIDER_query_attribute;
	S32		(AILCALL *startup)( void );
	char*	(AILCALL *error)( void );
	S32		(AILCALL *shutdown)( void );
	M3D_SET_PROVIDER_PREFERENCE	set_provider_preference;
	S32		(AILCALL *activate)( S32 enable );
	U32		(AILCALL *allocate_3D_sample_handle)( void );
	void	(AILCALL *release_3D_sample_handle)( U32 sample );
	void	(AILCALL *start_3D_sample)( U32 sample );
	void	(AILCALL *stop_3D_sample)( U32 sample );
	void	(AILCALL *resume_3D_sample)( U32 sample );
	void	(AILCALL *end_3D_sample)( U32 sample );
	S32		(AILCALL *set_3D_sample_data)( U32 sample, const void* info );
	void	(AILCALL *set_3D_sample_volume)( U32 sample, S32 volume );
	void	(AILCALL *set_3D_sample_playback_rate)( U32 sample, S32 rate );
	void	(AILCALL *set_3D_sample_offset)( U32 sample, U32 offset );
	void	(AILCALL *set_3D_sample_loop_count)( U32 sample, U32 count );
	void	(AILCALL *set_3D_sample_loop_block)( U32 sample, S32 start, S32 end );
	S32		(AILCALL *sample_status)( U32 sample );
	S32		(AILCALL *sample_volume)( U32 sample );
	S32		(AILCALL *sample_playback_rate)( U32 sample );
	S32		(AILCALL *sample_offset)( U32 sample );
	S32		(AILCALL *sample_length)( U32 sample );
	S32		(AILCALL *sample_loop_count)( U32 sample );
	void	(AILCALL *set_3D_sample_distances)( U32 sample, F32 max_dist, F32 min_dist );
	void	(AILCALL *sample_distances)( U32 sample, U32 max_dist, U32 min_dist );
	S32		(AILCALL *active_3D_sample_count)( void );
	U32		(AILCALL *open_listener)( void );
	void	(AILCALL *close_listener)( U32 listener );
	U32		(AILCALL *open_object)( void );
	void	(AILCALL *close_object)( U32 object );
	void	(AILCALL *set_3D_position)( U32 object, F32 X, F32 Y, F32 Z );
	void	(AILCALL *set_3D_velocity)( U32 object, F32 dX, F32 dY, F32 dZ, F32 magnitude );
	void	(AILCALL *set_3D_velocity_vector)( U32 object, F32 dX, F32 dY, F32 dZ );
	void	(AILCALL *set_3D_orientation)( U32 object, F32 X_face, F32 Y_face, F32 Z_face, F32 X_up, F32 Y_up, F32 Z_up );
	void	(AILCALL *position)( U32 object, U32 X, U32 Y, U32 Z );
	void	(AILCALL *velocity)( U32 object, U32 dX, U32 dY, U32 dZ );
	void	(AILCALL *orientation)( U32 object, U32 X_face, U32 Y_face, U32 Z_face, U32 X_up, U32 Y_up, U32 Z_up );
	void	(AILCALL *update_position)( U32 object, F32 dt_milliseconds );
	void	(AILCALL *auto_update_position)( U32 object, S32 enable );
	M3D_SAMPLE_QUERY_ATTRIBUTE	sample_query_attribute;
	M3D_SET_SAMPLE_PREFERENCE	set_sample_preference;
	S32		(AILCALL *room_type)( void );
	void	(AILCALL *set_room_type)( S32 room_type );
	S32		(AILCALL *speaker_type)( void );
	void	(AILCALL *set_speaker_type)( S32 speaker_type );
	void	(AILCALL *set_sample_obstruction)( U32 sample, F32 obstruction );
	void	(AILCALL *set_sample_occlusion)( U32 sample, F32 occlusion );
	void	(AILCALL *set_sample_cone)( U32 sample, F32 inner_angle, F32 outer_angle, S32 outer_volume );
	void	(AILCALL *set_sample_effects_level)( U32 sample, F32 effects_level );
	F32		(AILCALL *sample_obstruction)( U32 sample );
	F32		(AILCALL *sample_occlusion)( U32 sample );
	void	(AILCALL *sample_cone)( U32 sample, F32* inner_angle, F32* outer_angle, S32* outer_volume );
	F32		(AILCALL *sample_effects_level)( U32 sample );
	U32		(AILCALL *set_EOS)( U32 client, U32 sample, U32 callback );
} M3DPROVIDER;

// The assembly mixer's entry points, registered as an interface (only
// their addresses are taken here).
void __cdecl MIXER_startup( void );
void __cdecl MIXER_shutdown( void );
void __cdecl MIXER_flush( void );
void __cdecl MIXER_merge( void );
void __cdecl MIXER_copy( void );

/*-----------------------------------------------------------------------------
	Drivers.
-----------------------------------------------------------------------------*/

typedef struct _DIG_DRIVER* HDIGDRIVER;
typedef struct _MDI_DRIVER* HMDIDRIVER;

typedef struct _SAMPLE* HSAMPLE;

// DirectSound objects, as the API hands them out.
typedef void* AILLPDIRECTSOUND;
typedef void* AILLPDIRECTSOUNDBUFFER;

// The mixer's entry points ("MSS mixer services").
typedef void (AILCALL *MIXER_FLUSH)( S32* dest, S32 len, S32* reverb, S32 reverb_level, U32 MMX );
typedef void (AILCALL *MIXER_MERGE)( const void** src, U32* src_fract, const void* src_end, S32** dest, void* dest_end, S32* left_val, S32* right_val, S32 playback_ratio, S32 scale_left, S32 scale_right, U32 operation, U32 MMX );
typedef void (AILCALL *MIXER_COPY)( const S32* src, S32 src_len, void* dest, U32 operation, U32 MMX );

// Mixer operation flags.
#define M_DEST_STEREO	0x01
#define M_SRC_16		0x02
#define M_FILTER		0x04
#define M_SRC_STEREO	0x08
#define M_VOL_SCALING	0x10
#define M_RESAMPLE		0x20
#define M_ORDER			0x40

// A decoder's entry points ("ASI stream").
typedef U32 HASISTREAM;
typedef S32 (AILCALLBACK *AILASIFETCHCB)( U32 user, void* dest, S32 bytes_requested, S32 offset );
typedef HASISTREAM (AILCALL *ASI_STREAM_OPEN)( U32 user, AILASIFETCHCB fetch, U32 total_size );
typedef S32 (AILCALL *ASI_STREAM_PROCESS)( HASISTREAM stream, void* buffer, S32 size );
typedef S32 (AILCALL *ASI_STREAM_SEEK)( HASISTREAM stream, S32 offset );
typedef S32 (AILCALL *ASI_STREAM_CLOSE)( HASISTREAM stream );
typedef S32 (AILCALL *ASI_STREAM_ATTRIBUTE)( HASISTREAM stream, HATTRIB attrib );
typedef S32 (AILCALL *ASI_STREAM_SET_PREFERENCE)( HASISTREAM stream, HATTRIB preference, const void* value );

// An open pipeline filter, one per driver it is used on.
typedef struct _FLTPROVIDER
{
	PROVIDER_QUERY_ATTRIBUTE	PROVIDER_query_attribute;
	S32			(AILCALL *startup)( void );
	char*		(AILCALL *error)( void );
	S32			(AILCALL *shutdown)( void );
	FLT_SET_PROVIDER_PREFERENCE	set_provider_preference;
	U32			(AILCALL *open_driver)( HDIGDRIVER dig, S32* build_buffer, S32 build_size );
	void		(AILCALL *close_driver)( U32 driver_state );
	void		(AILCALL *premix_process)( U32 driver_state );
	void		(AILCALL *postmix_process)( U32 driver_state );
	U32			(AILCALL *open_sample)( U32 driver_state, HSAMPLE S );
	void		(AILCALL *close_sample)( U32 sample_state );
	S32			(AILCALL *sample_process)( U32 sample_state, const void** src, U32* src_fract, const void* src_end, S32** dest, void* dest_end, S32* left_val, S32* right_val, S32 playback_ratio, S32 scale_left, S32 scale_right, S32 base_scale, void* mixer, U32 operation );
	FLTSMP_SAMPLE_ATTRIBUTE		sample_attribute;
	FLTSMP_SET_SAMPLE_PREFERENCE	set_sample_preference;
	HDIGDRIVER	driver;
	HPROVIDER	provider;
	U32			driver_state;
	struct _FLTPROVIDER* next;
} FLTPROVIDER;

// The entry points and attributes of a sample's ASI decoder.
typedef struct
{
	ASI_STREAM_OPEN				open;
	ASI_STREAM_PROCESS			process;
	ASI_STREAM_SEEK				seek;
	ASI_STREAM_CLOSE			close;
	ASI_STREAM_ATTRIBUTE		attribute;
	ASI_STREAM_SET_PREFERENCE	set_preference;
	HATTRIB		INPUT_BIT_RATE;
	HATTRIB		INPUT_SAMPLE_RATE;
	HATTRIB		INPUT_BITS;
	HATTRIB		INPUT_CHANNELS;
	HATTRIB		OUTPUT_BIT_RATE;
	HATTRIB		OUTPUT_SAMPLE_RATE;
	HATTRIB		OUTPUT_BITS;
	HATTRIB		OUTPUT_CHANNELS;
	HATTRIB		POSITION;
	HATTRIB		PERCENT_DONE;
	HATTRIB		MIN_INPUT_BLOCK_SIZE;
	HATTRIB		RAW_RATE;
	HATTRIB		RAW_BITS;
	HATTRIB		RAW_CHANNELS;
	HATTRIB		REQUESTED_RATE;
	HATTRIB		REQUESTED_BITS;
	HATTRIB		REQUESTED_CHANS;
	HASISTREAM	stream;
} ASISTAGE;

// One stage of a sample's or a driver's processing pipeline.
typedef struct
{
	S32			active;
	HPROVIDER	provider;
	union
	{
		ASISTAGE	ASI;
		struct
		{
			FLTPROVIDER*	provider;
			U32				sample_state;
		} FLT;
		struct
		{
			MIXER_FLUSH		flush;
			MIXER_MERGE		merge;
			MIXER_COPY		copy;
		} MIX;
	} TYPE;
} SPINFO;

// A sample's stages.
#define DP_ASI_DECODER		0
#define DP_FILTER			1
#define DP_MERGE			2
#define N_SAMPLE_STAGES		3
#define SAMPLE_ALL_STAGES	4

// A driver's stages.
#define DP_FLUSH			0
#define DP_DEFAULT_FILTER	1
#define DP_DEFAULT_MERGE	2
#define DP_COPY				3
#define N_DIGDRV_STAGES		4
#define DIGDRV_ALL_STAGES	5

// A waveOut buffer's dwUser: its driver and the next buffer of the ring.
typedef struct
{
	HDIGDRIVER	owner;
	WAVEHDR*	next;
	U32			flags;		// 1: mixed, waiting to be written
} HDR_USER;

#define HDR_NEXT(h)		( ((HDR_USER*)(h)->dwUser)->next )

// A digital output driver: a waveOut device, or DirectSound with Miles'
// own mixer writing into a secondary (or the primary) buffer.
struct _DIG_DRIVER
{
	char			tag[4];				// "HDIG"
	HTIMER			timer;				// the service timer
	S32				quiet;				// services in a row with nothing playing
	S32				n_active_samples;
	S32				master_volume;		// 0-127
	S32				DMA_rate;			// output rate in Hz
	U32				hw_format;			// 0 8-bit mono ... 3 16-bit stereo
	S32				bits16;				// 16-bit output
	S32				channels;			// 1 or 2
	S32				bytes_per_channel;	// 1 or 2
	S32				samples_per_buffer;	// one output buffer, all channels
	S32				frames_per_buffer;
	S32				playing;			// output running
	HSAMPLE			samples;			// the sample handles
	S32				n_samples;
	S32				build_size;			// the 32-bit mix buffer
	S32*			build_buffer;
	U8				unknown44[0x20];
	S32				hardware_buffer_size;	// bytes in one output buffer
	HWAVEOUT		hWaveOut;
	S32				reset_works;		// waveOutReset may be called
	S32				stop_pending;		// stop asked for from a callback
	WAVEHDR*		first;				// the waveOut buffers, in a ring
	S32				n_buffers;
	WAVEHDR**		return_list;		// buffers waveOut has handed back
	volatile S32	return_head;
	volatile S32	return_tail;
	U32				deviceID;
	PCMWAVEFORMAT	wformat;			// the output format
	LPGUID			DS_device;			// DirectSound's device (0: default)
	struct IDirectSound*		lpDS;
	S32				emulated_ds;		// DirectSound runs on waveOut emulation
	struct IDirectSoundBuffer*	lpDSPB;	// the primary buffer
	HWND			DS_hwnd;
	struct IDirectSoundBuffer**	DS_sample_buffers;
	U8				unknownB4[0x0C];
	S32				released;			// handle given up by digital_handle_release
	UINT			foreground_timer;
	HDIGDRIVER		next;
	S32				unknownCC;
	S32				unknownD0;
	S32				DS_initialized;
	struct IDirectSoundBuffer*	lpDSB;	// the secondary buffer, when Miles owns one
	struct IDirectSoundBuffer*	lpDSplay;	// the one it writes into
	S32				DS_buffer_size;
	S32				DS_frag_cnt;
	S32				DS_frag_size;
	S32				DS_last_frag;
	S32				DS_last_write;
	U32				DS_last_timer;
	S32				DS_skip_time;
	S32				no_wom_done;		// no format was given: Miles chose one
	S32				use_MMX;
	void*			decode_buffer;
	S32				decode_buffer_size;
	U32				us_count;			// time spent mixing, for the CPU load
	U32				ms_count;
	U32				last_ms_polled;
	U32				last_percent;
	SPINFO			pipeline[N_DIGDRV_STAGES];
	void*			reverb_buffer;
	S32				reverb_buffer_size;
	S32				reverb_buffer_position;
};

/*-----------------------------------------------------------------------------
	XMIDI.
-----------------------------------------------------------------------------*/

#define NUM_CHANS		16		// MIDI channels
#define MAX_NOTES		32		// notes a sequence can hold at once
#define FOR_NEST		4		// nesting depth of FOR...NEXT loops

typedef struct _SEQUENCE* HSEQUENCE;

typedef S32 (AILCALLBACK *AILPREFIXCB)( HSEQUENCE S, S32 log, S32 data );
typedef void (AILCALLBACK *AILTRIGGERCB)( HSEQUENCE S, S32 log, S32 data );
typedef void (AILCALLBACK *AILBEATCB)( HMDIDRIVER mdi, HSEQUENCE S, S32 beat, S32 measure );
typedef void (AILCALLBACK *AILSEQUENCECB)( HSEQUENCE S );
typedef S32 (AILCALLBACK *AILEVENTCB)( HMDIDRIVER mdi, HSEQUENCE S, S32 status, S32 data_1, S32 data_2 );
typedef S32 (AILCALLBACK *AILTIMBRECB)( HMDIDRIVER mdi, S32 bank, S32 patch );

// The last value each controller was set to, per channel; -1 for never.
typedef struct
{
	S32		program[NUM_CHANS];
	S32		pitch_l[NUM_CHANS];
	S32		pitch_h[NUM_CHANS];
	S32		c_lock[NUM_CHANS];
	S32		c_prot[NUM_CHANS];
	S32		c_mute[NUM_CHANS];
	S32		c_v_prot[NUM_CHANS];
	S32		bank[NUM_CHANS];
	S32		gm_bank_l[NUM_CHANS];
	S32		gm_bank_m[NUM_CHANS];
	S32		indirect[NUM_CHANS];
	S32		callback[NUM_CHANS];
	S32		mod[NUM_CHANS];
	S32		vol[NUM_CHANS];
	S32		pan[NUM_CHANS];
	S32		exp[NUM_CHANS];
	S32		sus[NUM_CHANS];
	S32		reverb[NUM_CHANS];
	S32		chorus[NUM_CHANS];
	S32		bend_range[NUM_CHANS];
	S32		RPN_L[NUM_CHANS];
	S32		RPN_M[NUM_CHANS];
} CTRL_LOG;

// Sequence states.
#define SEQ_FREE		0x0001
#define SEQ_DONE		0x0002
#define SEQ_PLAYING		0x0004
#define SEQ_STOPPED		0x0008
#define SEQ_PLAYINGBUTRELEASED	0x0010

// One XMIDI sequence of a MIDI driver.
typedef struct _SEQUENCE
{
	char			tag[4];				// "HSEQ"
	HMDIDRIVER		driver;
	S32				status;
	void*			TIMB;				// the file's chunks
	void*			RBRN;
	void*			EVNT;
	U8*				EVNT_ptr;			// the next event
	U8*				ICA;				// indirect controller array
	AILPREFIXCB		prefix_callback;
	AILTRIGGERCB	trigger_callback;
	AILBEATCB		beat_callback;
	AILSEQUENCECB	EOS;
	S32				loop_count;
	S32				interval_count;		// intervals to the next event
	S32				interval_num;		// intervals played
	S32				volume;
	S32				volume_target;
	S32				volume_accum;
	S32				volume_period;
	S32				tempo_percent;
	S32				tempo_target;
	S32				tempo_accum;
	S32				tempo_period;
	S32				tempo_error;
	S32				beat_count;
	S32				measure_count;
	S32				time_numerator;
	S32				time_fraction;
	S32				beat_fraction;
	S32				time_per_beat;
	U8*				FOR_ptrs[FOR_NEST];
	S32				FOR_loop_count[FOR_NEST];
	S32				chan_map[NUM_CHANS];	// logical to physical channel
	CTRL_LOG		shadow;
	S32				note_count;
	S32				note_chan[MAX_NOTES];	// -1: free slot
	S32				note_num[MAX_NOTES];
	S32				note_time[MAX_NOTES];
	S32				user_data[8];
	S32				system_data[8];
	S32				unknown81C[4];
} SEQUENCE;

// Channel lock states.
#define CHAN_FREE		0
#define CHAN_LOCKED		1
#define CHAN_PROTECTED	2

struct _MDI_DRIVER
{
	char			tag[4];				// "HMDI"
	HTIMER			timer;
	S32				interval_time;		// microseconds per service call
	S32				disable;			// the service stays out while above zero
	HSEQUENCE		sequences;
	S32				n_sequences;
	S32				lock[NUM_CHANS];
	HSEQUENCE		locker[NUM_CHANS];
	HSEQUENCE		owner[NUM_CHANS];
	HSEQUENCE		user[NUM_CHANS];
	S32				state[NUM_CHANS];
	S32				notes[NUM_CHANS];
	AILEVENTCB		event_trap;
	AILTIMBRECB		timbre_trap;
	S32				master_volume;
	S32				system_data[8];
	S32				unknown1C4[2];
	MIDIHDR*		mhdr;				// for system exclusive messages
	U8*				sysex_buffer;
	HMDIDRIVER		next;
	S32				unknown1D8[2];
	HMIDIOUT		hMidiOut;
	S32				deviceid;			// MIDI_NULL_DRIVER: no device
	S32				released;
};

#define MIDI_NULL_DRIVER	-2

// A sample: one voice of the digital mixer.
#define SMP_FREE		0x0001
#define SMP_DONE		0x0002
#define SMP_PLAYING		0x0004
#define SMP_STOPPED		0x0008
#define SMP_PLAYINGBUTRELEASED	0x0010

typedef void (AILCALLBACK *AILSAMPLECB)( HSAMPLE S );

// The IMA ADPCM decoder's state.
typedef struct
{
	U32		blocksize;
	U32		extrasamples;
	U32		blockleft;
	U32		step;
	U32		savesrc;
	U32		sample;
	U32		destend;
	U32		srcend;
	U32		samplesL;
	U32		samplesR;
	U16		moresamples[16];
} ADPCMDATA;

struct _SAMPLE
{
	char		tag[4];				// "HSAM"
	HDIGDRIVER	driver;
	U32			status;				// SMP_
	const void*	start[2];			// the two buffers
	U32			len[2];
	U32			pos[2];
	U32			done[2];
	U32			src_fract;			// the mixer's position between source samples
	S32			left_val;
	S32			right_val;
	S32			current_buffer;
	S32			last_buffer;
	S32			starved;
	S32			loop_count;
	S32			loop_start;
	S32			loop_end;
	U32			format;
	U32			flags;
	S32			playback_rate;
	S32			volume;
	S32			pan;
	S32			left_scale;
	S32			right_scale;
	S32			service_type;		// 1 one buffer, 2 double buffered
	AILSAMPLECB	SOB;
	AILSAMPLECB	EOB;
	AILSAMPLECB	EOS;
	S32			user_data[8];
	S32			system_data[8];
	ADPCMDATA	adpcm;
	U8			unknown104[0x0C];
	S32			DS_buffer;			// its DirectSound buffer, or -1
	U8			unknown114[0x1C];
	S32			doeob;				// callbacks owed after the mix
	S32			dosob;
	S32			doeos;
	SPINFO		pipeline[N_SAMPLE_STAGES];
	F32			reverb_level;
	F32			reverb_reflect_time;
	F32			reverb_decay_time;
	S32			base_scale;			// volume without pan, 0-0x7FF
};

// What AIL_WAV_info reports about a file image.
typedef struct
{
	S32			format;			// WAVE_FORMAT_
	const void*	data_ptr;
	U32			data_len;
	U32			rate;
	S32			bits;
	S32			channels;
	U32			samples;
	U32			block_size;
	const void*	initial_ptr;
} AILSOUNDINFO;

// One source for AIL_process_digital_audio.
typedef struct
{
	AILSOUNDINFO	Info;
	ADPCMDATA		mss_adpcm;
	U32				src_fract;
	S32				left_val;
	S32				right_val;
} AILMIXINFO;

// What a file sample keeps in its system_data.
#define SSD_EOD_CALLBACK	0		// the application's end-of-file callback
#define VOC_BLK_PTR			1		// the current .VOC block
#define VOC_REP_BLK			2		// where a repeat starts
#define VOC_N_REPS			3		// repeats left
#define VOC_MARKER			4		// the marker to play from (-1: all)
#define VOC_MARKER_FOUND	5
#define SSD_RELEASE			6		// release the handle at the end (-1: bad data)

// A stream plays a file through a sample of its own (mssstr.c).
typedef struct _STREAM* HSTREAM;
typedef void (AILCALLBACK *AILSTREAMCB)( HSTREAM stream );

typedef struct _STREAM
{
	S32			block_oriented;		// ADPCM or decoded data: whole blocks only
	S32			using_ASI;			// an ASI decoder turns it into PCM
	ASISTAGE*	ASI;				// the sample's decoder stage
	HSAMPLE		samp;
	U32			fileh;
	U8*			bufs[3];
	U32			bufsizes[3];
	S32			bufsize;			// bytes in each buffer
	S32			readsize;			// most bytes one read takes
	U32			buf1;				// the buffer the sample gets next
	S32			size1;				// bytes in it
	U32			buf2;
	S32			size2;
	U32			buf3;
	S32			size3;
	U32			datarate;			// bytes per second on disk
	S32			filerate;			// samples per second
	U32			filetype;			// DIG_F_ flags
	U32			fileflags;			// DIG_PCM_ flags
	S32			totallen;			// bytes of sound data
	S32			substart;			// the loop block
	S32			sublen;
	S32			subpadding;			// zeros after the loop block, to a whole block
	U32			blocksize;
	S32			padding;			// zeros after the data, to a whole block
	S32			padded;				// of those, written so far (-1: none yet)
	S32			queued;				// where the data the sample was given ends
	S32			primed;				// the sample has data
	U32			startpos;			// where the data starts in the file
	S32			totalread;			// bytes of data read
	U32			loopsleft;
	S32			error;
	S32			preload;			// read whole into one buffer
	S32			own_handle;			// the application opened the file
	S32			lock;				// a service pass is using it
	S32			done;				// read to the end
	S32			primeamount;		// bytes to read after a seek
	S32			readatleast;		// bytes the next service must read
	S32			playcontrol;		// 1 started; |8 paused, |16 the sample stopped too
	AILSTREAMCB	callback;
	S32			user_data[8];
	struct _STREAM*	next;
	S32			autostreaming;		// 1 asked for, 2 running
	S32			unknownD8;
	S32			docallback;			// the end callback is due
} _STREAM;

// A DLS synthesiser: the built-in one, or a DLL's. Its entry points are
// all __stdcall.

typedef S32 (WINAPI *DLSMSSOPEN)( U32* handle, U32 flags, HMDIDRIVER mdi, S32 format, S32 rate, S32 buffer_size, void* user, void* buffer_ready, void* buffer_address, void* buffer_load );
typedef S32 (WINAPI *DLSOPEN)( U32* handle, U32 flags );
typedef S32 (WINAPI *DLSCLOSE)( U32 handle, U32 flags );
typedef S32 (WINAPI *DLSLOADFILE)( U32 handle, U32 flags, U32* id, const char* filename );
typedef S32 (WINAPI *DLSLOADMEMFILE)( U32 handle, U32 flags, U32* id, const void* image );
typedef S32 (WINAPI *DLSUNLOADFILE)( U32 handle, U32 id );
typedef S32 (WINAPI *DLSUNLOADALL)( U32 handle, U32 flags );
typedef S32 (WINAPI *DLSGETINFO)( void* info );
typedef S32 (WINAPI *DLSCOMPACTMEMORY)( U32 handle );
typedef S32 (WINAPI *DLSSETATTRIBUTE)( U32 handle, U32 attribute, U32 value );

// One instrument file loaded into a synthesiser.
typedef struct _DLSFILEID
{
	U32					id;
	struct _DLSFILEID*	next;
} DLSFILEID;

typedef struct _DLSDEVICE
{
	U32					unknown00;
	U32					unknown04;
	DLSMSSOPEN			pDLSMSSOpen;		// the built-in synthesiser's way in
	DLSOPEN				pDLSOpen;			// a hardware synthesiser's
	DLSCLOSE			pDLSClose;
	DLSLOADFILE			pDLSLoadFile;
	DLSLOADMEMFILE		pDLSLoadMemFile;
	DLSUNLOADFILE		pDLSUnloadFile;
	DLSUNLOADALL		pDLSUnloadAll;
	DLSGETINFO			pDLSGetInfo;
	DLSCOMPACTMEMORY	pDLSCompactMemory;
	DLSSETATTRIBUTE		pDLSSetAttribute;
	U32					DLSHandle;
	U32					format;				// of the output sample
	U32					buffer_size;
	void*				buffer[2];
	HSAMPLE				samp;				// the synthesiser plays through it
	HMDIDRIVER			mdi;
	HDIGDRIVER			dig;
	DLSFILEID*			first;
	HMODULE				lib;				// 0: the built-in synthesiser
} _DLSDEVICE, *HDLSDEVICE;

// A 3D sample: the provider's own handle and the provider.
typedef struct
{
	U32			sample;
	HPROVIDER	provider;
	U32			user_data[8];
} _3DSAMPLE, *H3DSAMPLE;

extern HDIGDRIVER	DIG_first;
extern HMDIDRIVER	MDI_first;
extern HDIGDRIVER	DIG_primary_driver;	// the driver the quick API and streams use

/*-----------------------------------------------------------------------------
	Shared state and helpers.
-----------------------------------------------------------------------------*/

extern HINSTANCE	MSS_Instance;
extern HANDLE		MSS_main_thread;
extern char			MSS_Directory[260];
extern char			AIL_redist_directory[260];
extern HANDLE		AIL_mutex;
extern HWND			MSS_HWND;
extern S32			in_background;	// inside a timer callback
extern HANDLE		timer_thread_handle;
extern char			AIL_error[256];

// Calls from other threads wait for each other, if asked to.
#define IN_AIL															\
	if( AIL_preference[AIL_MUTEX_PROTECTION] )							\
	{																	\
		while( !AIL_mutex )												\
			AIL_mutex = CreateMutexA( 0, 0, 0 );						\
		WaitForSingleObject( AIL_mutex, INFINITE );						\
	}

#define OUT_AIL															\
	if( AIL_preference[AIL_MUTEX_PROTECTION] )							\
		ReleaseMutex( AIL_mutex )

S32 AIL_strnicmp( const char* a, const char* b, S32 n );
S32 __cdecl AIL_sprintf( char* dest, const char* fmt, ... );
S32 MSS_thunk_startup( HINSTANCE instance );
void MSS_thunk_shutdown( HINSTANCE instance );
void MSS_init_3D( void );

/*-----------------------------------------------------------------------------
	Functions.
-----------------------------------------------------------------------------*/

#define AIL_ENABLE_MMX_SUPPORT		27

// What another object defines.
void stream_release_driver( HDIGDRIVER dig );
void stream_background( void );
FLTPROVIDER* FLT_find( HPROVIDER provider, HDIGDRIVER dig );
void FLT_close_driver_filters( HDIGDRIVER dig );
void FLT_call_premix_processors( HDIGDRIVER dig );
void FLT_call_postmix_processors( HDIGDRIVER dig );
void __cdecl DecodeADPCM_MONO( void** out, const void** in, U32 out_len, U32 in_len, ADPCMDATA* adpcm );
void __cdecl DecodeADPCM_STEREO( void** out, const void** in, U32 out_len, U32 in_len, ADPCMDATA* adpcm );
HPROVIDER AILCALL RIB_find_file_provider( const char* interface_name, const char* attribute_name, const char* file_suffix );
S32 AILCALL RIB_request_interface( HPROVIDER provider, const char* name, S32 count, RIB_INTERFACE_ENTRY* list );
S32 __cdecl MSS_detect_MMX( void );

// XMIDI files (mssxmidi.c and the file utilities).
extern char AIL_application_directory[260];
S32 AILCALL XMI_message_size( S32 status );
S32 AILCALL XMI_read_VLN( U8** ptr );
U8* AILCALL XMI_find_sequence( const void* image, S32 sequence );

// mssdll.c and mssapi.c.
void AILCALL AIL_lock( void );
void AILCALL AIL_unlock( void );
S32 AILCALL AIL_get_preference( U32 number );
S32 AILCALL AIL_startup( void );
void AILCALL AIL_shutdown( void );
U32 AILCALL AIL_ms_count( void );
U32 AILCALL AIL_us_count( void );
void AILCALL AIL_API_startup( void );
void AILCALL AIL_API_shutdown( void );
S32 AILCALL AIL_API_background( void );
HWND AILCALL AIL_API_HWND( void );
HWND AILCALL AIL_HWND( void );
S32 AILCALL AIL_background( void );
S32 AILCALL AIL_MMX_available( void );

// Calibration. VC6 numbers every symbol a function names, and the order it
// gives the operands of + and * follows those numbers. Where the original's
// numbers ran higher than ours, these blocks name the missing symbols: each
// block names one local and makes no code.
#define NAMED_SYMBOLS_4		{ S32 z; z; } { S32 z; z; } { S32 z; z; } { S32 z; z; }
#define NAMED_SYMBOLS_16	NAMED_SYMBOLS_4 NAMED_SYMBOLS_4 NAMED_SYMBOLS_4 NAMED_SYMBOLS_4
#define NAMED_SYMBOLS_64	NAMED_SYMBOLS_16 NAMED_SYMBOLS_16 NAMED_SYMBOLS_16 NAMED_SYMBOLS_16
#define NAMED_SYMBOLS_256	NAMED_SYMBOLS_64 NAMED_SYMBOLS_64 NAMED_SYMBOLS_64 NAMED_SYMBOLS_64

#include "mssfn.h"

#endif
