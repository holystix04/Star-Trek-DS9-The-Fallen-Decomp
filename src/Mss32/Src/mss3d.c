/*=============================================================================
	mss3d.c: 3D audio providers.

	A 3D provider is a RIB provider that registers the "MSS 3D audio
	services" and "MSS 3D sample services" interfaces. Opening one asks the
	broker for all of its entry points and keeps them as the provider's
	system data; the API below hands each call on to the provider, with the
	provider's own handle for the sample, listener or object.
=============================================================================*/

#include "mssint.h"

// What the 3D entry points report.
#define M3D_NOERR			0
#define M3D_INTERNAL_ERR	4
#define M3D_OUT_OF_MEM		5

// What a 3D provider's system data is, when it has been opened.
#define M3D( provider ) ( (M3DPROVIDER*)RIB_provider_system_data( provider, 0 ) )

// FUNCTION: MSS32 0x2112cc30
S32 AILCALL AIL_API_enumerate_3D_providers( U32 next, U32 dest, U32 name )
{
	PROVIDER_QUERY_ATTRIBUTE query;
	RIB_INTERFACE_ENTRY list[2];
	HATTRIB attr;

	query = 0;
	list[0].type = RIB_ATTRIBUTE;
	list[0].entry_name = "Name";
	list[0].token = (U32)&attr;
	list[0].subtype = 0;
	list[1].type = RIB_FUNCTION;
	list[1].entry_name = "PROVIDER_query_attribute";
	list[1].token = (U32)&query;
	list[1].subtype = 0;

	if( RIB_enumerate_providers( "MSS 3D audio services", (HPROENUM*)next, (HPROVIDER*)dest ) )
	{
		RIB_request_interface( *(HPROVIDER*)dest, "MSS 3D audio services", 2, list );

		*(char**)name = (char*)query( attr );
		return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x2112ccc0
S32 AILCALL AIL_API_open_3D_provider( U32 lib )
{
	M3DPROVIDER* M;

	M = (M3DPROVIDER*)AIL_mem_alloc_lock( sizeof(M3DPROVIDER) );
	if( !M )
		return M3D_OUT_OF_MEM;

	memset( M, 0, sizeof(M3DPROVIDER) );

	RIB_set_provider_system_data( lib, 0, (U32)M );

	{
		RIB_INTERFACE_ENTRY SAMPLE[] =
		{
			{ RIB_FUNCTION, "M3D_3D_sample_query_attribute",	(U32)&M->sample_query_attribute,	0 },
			{ RIB_FUNCTION, "M3D_3D_set_sample_preference",		(U32)&M->set_sample_preference,		0 },
			{ RIB_FUNCTION, "M3D_3D_sample_cone",				(U32)&M->sample_cone,				0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_cone",			(U32)&M->set_sample_cone,			0 },
			{ RIB_FUNCTION, "M3D_set_3D_EOS",					(U32)&M->set_EOS,					0 },
			{ RIB_FUNCTION, "M3D_3D_sample_obstruction",		(U32)&M->sample_obstruction,		0 },
			{ RIB_FUNCTION, "M3D_3D_sample_occlusion",			(U32)&M->sample_occlusion,			0 },
			{ RIB_FUNCTION, "M3D_3D_sample_effects_level",		(U32)&M->sample_effects_level,		0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_obstruction",	(U32)&M->set_sample_obstruction,	0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_occlusion",		(U32)&M->set_sample_occlusion,		0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_effects_level",	(U32)&M->set_sample_effects_level,	0 },
			{ RIB_FUNCTION, "M3D_set_3D_room_type",				(U32)&M->set_room_type,				0 },
			{ RIB_FUNCTION, "M3D_3D_room_type",					(U32)&M->room_type,					0 },
			{ RIB_FUNCTION, "M3D_set_3D_speaker_type",			(U32)&M->set_speaker_type,			0 },
			{ RIB_FUNCTION, "M3D_3D_speaker_type",				(U32)&M->speaker_type,				0 },
		};

		RIB_INTERFACE_ENTRY AUDIO[] =
		{
			{ RIB_FUNCTION, "PROVIDER_query_attribute",			(U32)&M->PROVIDER_query_attribute,	0 },
			{ RIB_FUNCTION, "M3D_startup",						(U32)&M->startup,					0 },
			{ RIB_FUNCTION, "M3D_error",						(U32)&M->error,						0 },
			{ RIB_FUNCTION, "M3D_shutdown",						(U32)&M->shutdown,					0 },
			{ RIB_FUNCTION, "M3D_set_provider_preference",		(U32)&M->set_provider_preference,	0 },
			{ RIB_FUNCTION, "M3D_activate",						(U32)&M->activate,					0 },
			{ RIB_FUNCTION, "M3D_allocate_3D_sample_handle",	(U32)&M->allocate_3D_sample_handle,	0 },
			{ RIB_FUNCTION, "M3D_release_3D_sample_handle",		(U32)&M->release_3D_sample_handle,	0 },
			{ RIB_FUNCTION, "M3D_start_3D_sample",				(U32)&M->start_3D_sample,			0 },
			{ RIB_FUNCTION, "M3D_stop_3D_sample",				(U32)&M->stop_3D_sample,			0 },
			{ RIB_FUNCTION, "M3D_resume_3D_sample",				(U32)&M->resume_3D_sample,			0 },
			{ RIB_FUNCTION, "M3D_end_3D_sample",				(U32)&M->end_3D_sample,				0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_data",			(U32)&M->set_3D_sample_data,		0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_volume",			(U32)&M->set_3D_sample_volume,		0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_playback_rate",	(U32)&M->set_3D_sample_playback_rate,	0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_offset",			(U32)&M->set_3D_sample_offset,		0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_loop_count",		(U32)&M->set_3D_sample_loop_count,	0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_loop_block",		(U32)&M->set_3D_sample_loop_block,	0 },
			{ RIB_FUNCTION, "M3D_3D_sample_status",				(U32)&M->sample_status,				0 },
			{ RIB_FUNCTION, "M3D_3D_sample_volume",				(U32)&M->sample_volume,				0 },
			{ RIB_FUNCTION, "M3D_3D_sample_playback_rate",		(U32)&M->sample_playback_rate,		0 },
			{ RIB_FUNCTION, "M3D_3D_sample_offset",				(U32)&M->sample_offset,				0 },
			{ RIB_FUNCTION, "M3D_3D_sample_length",				(U32)&M->sample_length,				0 },
			{ RIB_FUNCTION, "M3D_3D_sample_loop_count",			(U32)&M->sample_loop_count,			0 },
			{ RIB_FUNCTION, "M3D_set_3D_sample_distances",		(U32)&M->set_3D_sample_distances,	0 },
			{ RIB_FUNCTION, "M3D_3D_sample_distances",			(U32)&M->sample_distances,			0 },
			{ RIB_FUNCTION, "M3D_active_3D_sample_count",		(U32)&M->active_3D_sample_count,	0 },
			{ RIB_FUNCTION, "M3D_3D_open_listener",				(U32)&M->open_listener,				0 },
			{ RIB_FUNCTION, "M3D_3D_close_listener",			(U32)&M->close_listener,			0 },
			{ RIB_FUNCTION, "M3D_3D_open_object",				(U32)&M->open_object,				0 },
			{ RIB_FUNCTION, "M3D_3D_close_object",				(U32)&M->close_object,				0 },
			{ RIB_FUNCTION, "M3D_set_3D_position",				(U32)&M->set_3D_position,			0 },
			{ RIB_FUNCTION, "M3D_set_3D_velocity",				(U32)&M->set_3D_velocity,			0 },
			{ RIB_FUNCTION, "M3D_set_3D_velocity_vector",		(U32)&M->set_3D_velocity_vector,	0 },
			{ RIB_FUNCTION, "M3D_set_3D_orientation",			(U32)&M->set_3D_orientation,		0 },
			{ RIB_FUNCTION, "M3D_3D_position",					(U32)&M->position,					0 },
			{ RIB_FUNCTION, "M3D_3D_velocity",					(U32)&M->velocity,					0 },
			{ RIB_FUNCTION, "M3D_3D_orientation",				(U32)&M->orientation,				0 },
			{ RIB_FUNCTION, "M3D_3D_update_position",			(U32)&M->update_position,			0 },
			{ RIB_FUNCTION, "M3D_3D_auto_update_position",		(U32)&M->auto_update_position,		0 },
		};

		if( RIB_request_interface( lib, "MSS 3D audio services", 40, AUDIO ) )
			return M3D_INTERNAL_ERR;

		// The sample services are optional: what is missing stays 0.
		RIB_request_interface( lib, "MSS 3D sample services", 15, SAMPLE );
	}

	return M->activate( 1 );
}

// FUNCTION: MSS32 0x2112d4d0
void AILCALL AIL_API_close_3D_provider( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );

	if( M )
	{
		M->activate( 0 );

		AIL_mem_free_lock( M );

		RIB_set_provider_system_data( lib, 0, 0 );
	}
}

// FUNCTION: MSS32 0x2112d500
U32 AILCALL AIL_API_allocate_3D_sample_handle( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );
	H3DSAMPLE S;

	if( !M )
		return 0;

	S = (H3DSAMPLE)AIL_mem_alloc_lock( sizeof(_3DSAMPLE) );
	if( !S )
		return 0;

	memset( S, 0, sizeof(_3DSAMPLE) );

	S->provider = lib;
	S->sample = M->allocate_3D_sample_handle();

	return S->sample ? (U32)S : 0;
}

// FUNCTION: MSS32 0x2112d550
void AILCALL AIL_API_release_3D_sample_handle( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			M->release_3D_sample_handle( S->sample );
			AIL_mem_free_lock( S );
		}
	}
}

// FUNCTION: MSS32 0x2112d580
void AILCALL AIL_API_start_3D_sample( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->start_3D_sample( S->sample );
	}
}

// FUNCTION: MSS32 0x2112d5b0
void AILCALL AIL_API_stop_3D_sample( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->stop_3D_sample( S->sample );
	}
}

// FUNCTION: MSS32 0x2112d5e0
void AILCALL AIL_API_resume_3D_sample( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->resume_3D_sample( S->sample );
	}
}

// FUNCTION: MSS32 0x2112d610
void AILCALL AIL_API_end_3D_sample( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->end_3D_sample( S->sample );
	}
}

// FUNCTION: MSS32 0x2112d640
S32 AILCALL AIL_API_set_3D_sample_info( U32 samp, U32 info )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->set_3D_sample_data( S->sample, (const void*)info );
}

// FUNCTION: MSS32 0x2112d680
S32 AILCALL AIL_API_set_3D_sample_file( U32 samp, U32 file_image )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;
	AILSOUNDINFO info;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	if( !AIL_WAV_info( (const void*)file_image, &info ) )
	{
		AIL_set_error( "Not a valid .WAV file" );
		return 0;
	}

	return M->set_3D_sample_data( S->sample, &info );
}

// FUNCTION: MSS32 0x2112d6f0
void AILCALL AIL_API_set_3D_sample_volume( U32 samp, S32 volume )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_sample_volume( S->sample, volume );
	}
}

// FUNCTION: MSS32 0x2112d720
void AILCALL AIL_API_set_3D_sample_playback_rate( U32 samp, S32 rate )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_sample_playback_rate( S->sample, rate );
	}
}

// FUNCTION: MSS32 0x2112d750
void AILCALL AIL_API_set_3D_sample_offset( U32 samp, U32 offset )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_sample_offset( S->sample, offset );
	}
}

// FUNCTION: MSS32 0x2112d780
void AILCALL AIL_API_set_3D_sample_loop_count( U32 samp, U32 count )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_sample_loop_count( S->sample, count );
	}
}

// FUNCTION: MSS32 0x2112d7b0
void AILCALL AIL_API_set_3D_sample_loop_block( U32 samp, S32 start, S32 end )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_sample_loop_block( S->sample, start, end );
	}
}

// FUNCTION: MSS32 0x2112d7e0
S32 AILCALL AIL_API_3D_sample_status( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_status( S->sample );
}

// FUNCTION: MSS32 0x2112d810
S32 AILCALL AIL_API_3D_sample_volume( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_volume( S->sample );
}

// FUNCTION: MSS32 0x2112d840
S32 AILCALL AIL_API_3D_sample_playback_rate( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_playback_rate( S->sample );
}

// FUNCTION: MSS32 0x2112d870
S32 AILCALL AIL_API_3D_sample_offset( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_offset( S->sample );
}

// FUNCTION: MSS32 0x2112d8a0
S32 AILCALL AIL_API_3D_sample_length( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_length( S->sample );
}

// FUNCTION: MSS32 0x2112d8d0
S32 AILCALL AIL_API_3D_sample_loop_count( U32 samp )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return M->sample_loop_count( S->sample );
}

// FUNCTION: MSS32 0x2112d900
void AILCALL AIL_API_set_3D_sample_distances( U32 samp, F32 max_dist, F32 min_dist )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;
	F32 t;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			// The larger one is the maximum, whichever way round they came.
			if( min_dist > max_dist )
			{
				t = min_dist;
				min_dist = max_dist;
				max_dist = t;
			}

			M->set_3D_sample_distances( S->sample, max_dist, min_dist );
		}
	}
}

// FUNCTION: MSS32 0x2112d950
void AILCALL AIL_API_3D_sample_distances( U32 samp, U32 max_dist, U32 min_dist )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->sample_distances( S->sample, max_dist, min_dist );
	}
}

// FUNCTION: MSS32 0x2112d980
void AILCALL AIL_API_set_3D_user_data( U32 obj, S32 index, U32 value )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			S->user_data[index] = value;
	}
}

// FUNCTION: MSS32 0x2112d9b0
U32 AILCALL AIL_API_3D_user_data( U32 obj, S32 index )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	return S->user_data[index];
}

// FUNCTION: MSS32 0x2112d9e0
S32 AILCALL AIL_API_active_3D_sample_count( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );

	if( !M )
		return 0;

	return M->active_3D_sample_count();
}

// FUNCTION: MSS32 0x2112da00
U32 AILCALL AIL_API_open_3D_listener( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );
	H3DSAMPLE S;

	if( !M )
		return 0;

	S = (H3DSAMPLE)AIL_mem_alloc_lock( sizeof(_3DSAMPLE) );
	if( !S )
		return 0;

	memset( S, 0, sizeof(_3DSAMPLE) );

	S->provider = lib;
	S->sample = M->open_listener();

	return S->sample ? (U32)S : 0;
}

// FUNCTION: MSS32 0x2112da50
void AILCALL AIL_API_close_3D_listener( U32 listener )
{
	H3DSAMPLE S = (H3DSAMPLE)listener;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			M->close_listener( S->sample );
			AIL_mem_free_lock( S );
		}
	}
}

// FUNCTION: MSS32 0x2112da80
U32 AILCALL AIL_API_open_3D_object( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );
	H3DSAMPLE S;

	if( !M )
		return 0;

	S = (H3DSAMPLE)AIL_mem_alloc_lock( sizeof(_3DSAMPLE) );
	if( !S )
		return 0;

	memset( S, 0, sizeof(_3DSAMPLE) );

	S->provider = lib;
	S->sample = M->open_object();

	return S->sample ? (U32)S : 0;
}

// FUNCTION: MSS32 0x2112dad0
void AILCALL AIL_API_close_3D_object( U32 obj )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			M->close_object( S->sample );
			AIL_mem_free_lock( S );
		}
	}
}

// FUNCTION: MSS32 0x2112db00
void AILCALL AIL_API_set_3D_position( U32 obj, F32 X, F32 Y, F32 Z )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_position( S->sample, X, Y, Z );
	}
}

// FUNCTION: MSS32 0x2112db40
void AILCALL AIL_API_set_3D_velocity( U32 obj, F32 dX, F32 dY, F32 dZ, F32 magnitude )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_velocity( S->sample, dX, dY, dZ, magnitude );
	}
}

// FUNCTION: MSS32 0x2112db80
void AILCALL AIL_API_set_3D_velocity_vector( U32 obj, F32 dX, F32 dY, F32 dZ )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->set_3D_velocity_vector( S->sample, dX, dY, dZ );
	}
}

// FUNCTION: MSS32 0x2112dbc0
void AILCALL AIL_API_set_3D_orientation( U32 obj, F32 X_face, F32 Y_face, F32 Z_face, F32 X_up, F32 Y_up, F32 Z_up )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;
	F32 len;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			// Both vectors go to the provider normalised.
			len = (F32)sqrt( X_face * X_face + Y_face * Y_face + Z_face * Z_face );
			if( len > 0.00001 )
			{
				X_face /= len;
				Y_face /= len;
				Z_face /= len;
			}

			len = (F32)sqrt( X_up * X_up + Y_up * Y_up + Z_up * Z_up );
			if( len > 0.00001 )
			{
				X_up /= len;
				Y_up /= len;
				Z_up /= len;
			}

			M->set_3D_orientation( S->sample, X_face, Y_face, Z_face, X_up, Y_up, Z_up );
		}
	}
}

// FUNCTION: MSS32 0x2112dcb0
void AILCALL AIL_API_3D_position( U32 obj, U32 X, U32 Y, U32 Z )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->position( S->sample, X, Y, Z );
	}
}

// FUNCTION: MSS32 0x2112dcf0
void AILCALL AIL_API_3D_velocity( U32 obj, U32 dX, U32 dY, U32 dZ )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->velocity( S->sample, dX, dY, dZ );
	}
}

// FUNCTION: MSS32 0x2112dd30
void AILCALL AIL_API_3D_orientation( U32 obj, U32 X_face, U32 Y_face, U32 Z_face, U32 X_up, U32 Y_up, U32 Z_up )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->orientation( S->sample, X_face, Y_face, Z_face, X_up, Y_up, Z_up );
	}
}

// FUNCTION: MSS32 0x2112dd80
void AILCALL AIL_API_3D_update_position( U32 obj, F32 dt_milliseconds )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->update_position( S->sample, dt_milliseconds );
	}
}

// FUNCTION: MSS32 0x2112ddb0
void AILCALL AIL_API_3D_auto_update_position( U32 obj, S32 enable )
{
	H3DSAMPLE S = (H3DSAMPLE)obj;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
			M->auto_update_position( S->sample, enable );
	}
}

/*-----------------------------------------------------------------------------
	The optional entry points: not every provider has them.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x2112dde0
S32 AILCALL AIL_API_3D_room_type( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );

	if( !M )
		return 0;

	if( !M->room_type )
		return -1;

	return M->room_type();
}

// FUNCTION: MSS32 0x2112de10
void AILCALL AIL_API_set_3D_room_type( U32 lib, S32 room_type )
{
	M3DPROVIDER* M = M3D( lib );

	if( M && M->set_room_type )
		M->set_room_type( room_type );
}

// FUNCTION: MSS32 0x2112de40
S32 AILCALL AIL_API_3D_speaker_type( U32 lib )
{
	M3DPROVIDER* M = M3D( lib );

	if( !M )
		return 0;

	if( !M->speaker_type )
		return -1;

	return M->speaker_type();
}

// FUNCTION: MSS32 0x2112de70
void AILCALL AIL_API_set_3D_speaker_type( U32 lib, S32 speaker_type )
{
	M3DPROVIDER* M = M3D( lib );

	if( M && M->set_speaker_type )
		M->set_speaker_type( speaker_type );
}

// FUNCTION: MSS32 0x2112dea0
void AILCALL AIL_API_set_3D_sample_obstruction( U32 samp, F32 obstruction )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M && M->set_sample_obstruction )
			M->set_sample_obstruction( S->sample, obstruction );
	}
}

// FUNCTION: MSS32 0x2112ded0
void AILCALL AIL_API_set_3D_sample_occlusion( U32 samp, F32 occlusion )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M && M->set_sample_occlusion )
			M->set_sample_occlusion( S->sample, occlusion );
	}
}

// FUNCTION: MSS32 0x2112df00
void AILCALL AIL_API_set_3D_sample_cone( H3DSAMPLE S, F32 inner_angle, F32 outer_angle, S32 outer_volume )
{
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M && M->set_sample_cone )
			M->set_sample_cone( S->sample, inner_angle, outer_angle, outer_volume );
	}
}

// FUNCTION: MSS32 0x2112df40
void AILCALL AIL_API_set_3D_sample_effects_level( U32 samp, F32 effects_level )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M && M->set_sample_effects_level )
			M->set_sample_effects_level( S->sample, effects_level );
	}
}

// FUNCTION: MSS32 0x2112df70
F32 AILCALL AIL_API_3D_sample_obstruction( H3DSAMPLE S )
{
	M3DPROVIDER* M;

	if( !S )
		return 0.0F;

	M = M3D( S->provider );
	if( !M )
		return 0.0F;

	if( !M->sample_obstruction )
		return -1.0F;

	return M->sample_obstruction( S->sample );
}

// FUNCTION: MSS32 0x2112dfc0
F32 AILCALL AIL_API_3D_sample_occlusion( H3DSAMPLE S )
{
	M3DPROVIDER* M;

	if( !S )
		return 0.0F;

	M = M3D( S->provider );
	if( !M )
		return 0.0F;

	if( !M->sample_occlusion )
		return -1.0F;

	return M->sample_occlusion( S->sample );
}

// FUNCTION: MSS32 0x2112e010
void AILCALL AIL_API_3D_sample_cone( U32 samp, U32 inner_angle, U32 outer_angle, U32 outer_volume )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( S )
	{
		M = M3D( S->provider );
		if( M )
		{
			if( !M->sample_cone )
			{
				// Without cones a sample sounds the same all round.
				if( inner_angle )
					*(F32*)inner_angle = 360.0F;
				if( outer_angle )
					*(F32*)outer_angle = 360.0F;
				if( outer_volume )
					*(S32*)outer_volume = 127;
			}
			else
				M->sample_cone( S->sample, (F32*)inner_angle, (F32*)outer_angle, (S32*)outer_volume );
		}
	}
}

// FUNCTION: MSS32 0x2112e080
F32 AILCALL AIL_API_3D_sample_effects_level( H3DSAMPLE S )
{
	M3DPROVIDER* M;

	if( !S )
		return 0.0F;

	M = M3D( S->provider );
	if( !M )
		return 0.0F;

	if( !M->sample_effects_level )
		return -1.0F;

	return M->sample_effects_level( S->sample );
}

// FUNCTION: MSS32 0x2112e0d0
U32 AILCALL AIL_API_register_3D_EOS_callback( U32 samp, U32 callback )
{
	H3DSAMPLE S = (H3DSAMPLE)samp;
	M3DPROVIDER* M;

	if( !S )
		return 0;

	M = M3D( S->provider );
	if( !M )
		return 0;

	if( !M->set_EOS )
		return 0;

	return M->set_EOS( samp, S->sample, callback );
}
