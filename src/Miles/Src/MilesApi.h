/*=============================================================================
	MilesApi.h: the part of RAD's Miles Sound System that UnMiles.cpp calls.

	Our own declarations: the names and argument sizes come from Miles.dll's
	import table (every function is stdcall and imported from mss32.dll), the
	argument types from the way UnMiles.cpp calls them. Handles are opaque.
=============================================================================*/

#ifndef _INC_MILESAPI
#define _INC_MILESAPI

// Every Miles function is imported from mss32.dll.
#define MILESAPI(ret) extern "C" __declspec(dllimport) ret __stdcall

/*-----------------------------------------------------------------------------
	Handles.
-----------------------------------------------------------------------------*/

// A 3D sample (positional object) of a 3D provider. UMilesAudioSubsystem's
// export ApplyRoomType fixes this tag name.
struct h3DPOBJECT;
typedef h3DPOBJECT*		MSS3DSAMPLE;

struct MSSDRIVERTAG;	typedef MSSDRIVERTAG*	MSSDRIVER;		// The digital output driver.
struct MSSSTREAMTAG;	typedef MSSSTREAMTAG*	MSSSTREAM;		// A sound streamed from a file.
struct MSSSAMPLETAG;	typedef MSSSAMPLETAG*	MSSSAMPLE;		// A 2D sample of the driver.
struct MSSFILTERTAG;	typedef MSSFILTERTAG*	MSSFILTERSTATE;	// A filter opened on a driver.

// A sound loaded by the "quick" API. Only the 2D sample that plays it, at
// 0x0C, is used directly.
struct MSSQUICKTAG
{
	DWORD		Unknown00[3];
	MSSSAMPLE	Sample;
};
typedef MSSQUICKTAG*	MSSQUICK;
typedef DWORD			MSSPROVIDER;							// A 3D provider or filter.
typedef DWORD			MSSENUM;								// Enumeration cursor (start with 0).

// A wave file in memory as AIL_WAV_info describes it (36 bytes; LoadSample
// reads the sample size and channel count at 0x10 and 0x14).
struct MSSSOUNDINFO
{
	INT		Format;
	void*	Data;
	DWORD	Size;
	DWORD	Rate;
	INT		Bits;
	INT		Channels;
	DWORD	NumSamples;
	DWORD	BlockSize;
	void*	Start;
};

// Status values of samples and streams, and of quick-API sounds.
#define SMP_DONE		2
#define QSTAT_DONE		1

// File types AIL_file_type tells apart.
#define AILFILETYPE_PCM_WAV			1
#define AILFILETYPE_ADPCM_WAV		2
#define AILFILETYPE_MPEG_L3_AUDIO	13

// The processing stage of a 2D sample a filter is set for.
#define DP_FILTER		1

// Decompression progress callback.
typedef INT (__stdcall *MSSPROGRESS)( DWORD State, DWORD User );

/*-----------------------------------------------------------------------------
	Functions.
-----------------------------------------------------------------------------*/

// Start-up and shut-down.
MILESAPI(char*)			AIL_set_redist_directory( const char* Dir );
MILESAPI(INT)			AIL_quick_startup( INT UseDigital, INT UseMidi, DWORD Rate, INT Bits, INT Channels );
MILESAPI(void)			AIL_quick_handles( MSSDRIVER* Digital, void** Midi, void** Dls );
MILESAPI(void)			AIL_quick_shutdown();
MILESAPI(char*)			AIL_last_error();
MILESAPI(void)			AIL_set_digital_master_volume( MSSDRIVER Driver, INT Volume );

// Memory and sound data.
MILESAPI(void*)			AIL_mem_alloc_lock( DWORD Size );
MILESAPI(void)			AIL_mem_free_lock( void* Ptr );
MILESAPI(INT)			AIL_file_type( void* Data, DWORD Size );
MILESAPI(INT)			AIL_WAV_info( void* Data, MSSSOUNDINFO* Info );
MILESAPI(INT)			AIL_compress_ADPCM( MSSSOUNDINFO* Info, void** OutData, DWORD* OutSize );
MILESAPI(INT)			AIL_decompress_ADPCM( MSSSOUNDINFO* Info, void** OutData, DWORD* OutSize );
MILESAPI(INT)			AIL_decompress_ASI( void* Data, DWORD Size, const char* FileName, void** OutData, DWORD* OutSize, MSSPROGRESS Callback );

// Quick-API sounds.
MILESAPI(MSSQUICK)		AIL_quick_load_mem( void* Data, DWORD Size );
MILESAPI(void)			AIL_quick_unload( MSSQUICK Sound );
MILESAPI(INT)			AIL_quick_play( MSSQUICK Sound, DWORD LoopCount );
MILESAPI(void)			AIL_quick_halt( MSSQUICK Sound );
MILESAPI(INT)			AIL_quick_status( MSSQUICK Sound );
MILESAPI(void)			AIL_quick_set_volume( MSSQUICK Sound, INT Volume, INT Extra );
MILESAPI(void)			AIL_quick_set_speed( MSSQUICK Sound, INT Speed );
MILESAPI(void)			AIL_quick_set_ms_position( MSSQUICK Sound, INT Position );

// 2D samples and filters.
MILESAPI(void)			AIL_stop_sample( MSSSAMPLE Sample );
MILESAPI(void)			AIL_resume_sample( MSSSAMPLE Sample );
MILESAPI(MSSPROVIDER)	AIL_set_sample_processor( MSSSAMPLE Sample, INT Stage, MSSPROVIDER Provider );
MILESAPI(void)			AIL_set_filter_sample_preference( MSSSAMPLE Sample, const char* Name, const void* Value );
MILESAPI(INT)			AIL_enumerate_filters( MSSENUM* Next, MSSPROVIDER* Provider, char** Name );
MILESAPI(MSSFILTERSTATE) AIL_open_filter( MSSPROVIDER Provider, MSSDRIVER Driver );

// Streams.
MILESAPI(MSSSTREAM)		AIL_open_stream( MSSDRIVER Driver, const char* FileName, INT StreamMem );
MILESAPI(void)			AIL_close_stream( MSSSTREAM Stream );
MILESAPI(INT)			AIL_stream_status( MSSSTREAM Stream );
MILESAPI(INT)			AIL_stream_playback_rate( MSSSTREAM Stream );
MILESAPI(void)			AIL_pause_stream( MSSSTREAM Stream, INT OnOff );
MILESAPI(void)			AIL_set_stream_loop_count( MSSSTREAM Stream, INT Count );
MILESAPI(void)			AIL_set_stream_ms_position( MSSSTREAM Stream, INT Position );
MILESAPI(void)			AIL_set_stream_volume( MSSSTREAM Stream, INT Volume );
MILESAPI(void)			AIL_set_stream_pan( MSSSTREAM Stream, INT Pan );

// 3D providers.
MILESAPI(INT)			AIL_enumerate_3D_providers( MSSENUM* Next, MSSPROVIDER* Provider, char** Name );
MILESAPI(INT)			AIL_open_3D_provider( MSSPROVIDER Provider );
MILESAPI(void)			AIL_close_3D_provider( MSSPROVIDER Provider );
MILESAPI(INT)			AIL_3D_room_type( MSSPROVIDER Provider );
MILESAPI(void)			AIL_set_3D_room_type( MSSPROVIDER Provider, INT RoomType );
MILESAPI(void)			AIL_set_3D_speaker_type( MSSPROVIDER Provider, INT SpeakerType );

// 3D samples.
MILESAPI(MSS3DSAMPLE)	AIL_allocate_3D_sample_handle( MSSPROVIDER Provider );
MILESAPI(void)			AIL_release_3D_sample_handle( MSS3DSAMPLE Sample );
MILESAPI(DWORD)			AIL_set_3D_sample_file( MSS3DSAMPLE Sample, void* Data );
MILESAPI(void)			AIL_set_3D_sample_loop_count( MSS3DSAMPLE Sample, DWORD Count );
MILESAPI(void)			AIL_set_3D_sample_loop_block( MSS3DSAMPLE Sample, INT Start, INT End );
MILESAPI(void)			AIL_set_3D_sample_offset( MSS3DSAMPLE Sample, DWORD Offset );
MILESAPI(DWORD)			AIL_3D_sample_length( MSS3DSAMPLE Sample );
MILESAPI(DWORD)			AIL_3D_sample_status( MSS3DSAMPLE Sample );
MILESAPI(INT)			AIL_3D_sample_playback_rate( MSS3DSAMPLE Sample );
MILESAPI(void)			AIL_set_3D_sample_playback_rate( MSS3DSAMPLE Sample, INT Rate );
MILESAPI(void)			AIL_set_3D_sample_volume( MSS3DSAMPLE Sample, INT Volume );
MILESAPI(void)			AIL_set_3D_sample_distances( MSS3DSAMPLE Sample, FLOAT Max, FLOAT Min );
MILESAPI(void)			AIL_set_3D_sample_effects_level( MSS3DSAMPLE Sample, FLOAT Level );
MILESAPI(void)			AIL_set_3D_sample_obstruction( MSS3DSAMPLE Sample, FLOAT Obstruction );
MILESAPI(void)			AIL_set_3D_position( MSS3DSAMPLE Object, FLOAT X, FLOAT Y, FLOAT Z );
MILESAPI(void)			AIL_set_3D_velocity_vector( MSS3DSAMPLE Object, FLOAT X, FLOAT Y, FLOAT Z );
MILESAPI(void)			AIL_resume_3D_sample( MSS3DSAMPLE Sample );
MILESAPI(void)			AIL_stop_3D_sample( MSS3DSAMPLE Sample );
MILESAPI(void)			AIL_end_3D_sample( MSS3DSAMPLE Sample );

#endif
