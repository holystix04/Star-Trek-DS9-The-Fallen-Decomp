/*=============================================================================
	mssdls.c: the DLS API.

	A DLS device drives a DLS synthesiser: the one built into MSS, which
	renders through a sample of the digital driver, or one in a DLL named
	by the caller. Loaded instrument files are kept in a list so that they
	can all be let go together.
=============================================================================*/

#include "mssint.h"

// The built-in synthesiser.
S32 WINAPI DLSMSSOpen( U32* handle, U32 flags, HMDIDRIVER mdi, S32 format, S32 rate, S32 buffer_size, void* user, void* buffer_ready, void* buffer_address, void* buffer_load );
S32 WINAPI DLSClose( U32 handle, U32 flags );
S32 WINAPI DLSLoadFile( U32 handle, U32 flags, U32* id, const char* filename );
S32 WINAPI DLSLoadMemFile( U32 handle, U32 flags, U32* id, const void* image );
S32 WINAPI DLSUnloadFile( U32 handle, U32 id );
S32 WINAPI DLSUnloadAll( U32 handle, U32 flags );
S32 WINAPI DLSGetInfo( void* info );
S32 WINAPI DLSCompactMemory( U32 handle );
S32 WINAPI DLSSetAttribute( U32 handle, U32 attribute, U32 value );
U32 WINAPI DLSMSSGetCPU( U32 handle );

// What a synthesiser's DLSGetInfo fills in.
typedef struct
{
	U32		size;
	U32		version;
	U32		reserved;
	S32		max_memory;
	S32		current_memory;
	S32		largest_size;
	U32		flags;				// 1: General MIDI instruments built in
	S32		gm_bank_size;
} DLSINFO;

// What AIL_DLS_get_info hands back.
typedef struct
{
	char	description[128];
	S32		max_memory;
	S32		current_memory;
	S32		largest_size;
	S32		gm_available;
	S32		gm_bank_size;
} AILDLSINFO;

/*-----------------------------------------------------------------------------
	The built-in synthesiser's output, through the device's sample: two
	buffers, refilled as the sample plays them.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211242f0
static S32 WINAPI DLS_buffer_ready( HDLSDEVICE dls )
{
	return AIL_sample_buffer_ready( dls->samp );
}

// FUNCTION: MSS32 0x21124300
static void* WINAPI DLS_buffer_address( HDLSDEVICE dls, S32 n )
{
	return dls->buffer[n];
}

// FUNCTION: MSS32 0x21124310
static void WINAPI DLS_buffer_load( HDLSDEVICE dls, S32 n )
{
	AIL_load_sample_buffer( dls->samp, n, dls->buffer[n], dls->buffer_size );
}

/*-----------------------------------------------------------------------------
	The API.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21124330
U32 AILCALL AIL_API_DLS_open( U32 mdi, U32 dig, const char* libname, U32 flags, U32 rate, U32 bits, U32 channels )
{
	HDLSDEVICE dls;
	HMODULE lib;

	if( !libname )
		lib = 0;
	else
	{
		OUT_AIL;

		lib = LoadLibraryA( libname );

		IN_AIL;

		if( (U32)lib <= HINSTANCE_ERROR )
		{
			AIL_set_error( "Error loading DLS library." );
			return 0;
		}
	}

	dls = (HDLSDEVICE)AIL_mem_alloc_lock( sizeof(_DLSDEVICE) );
	if( !dls )
		return 0;

	memset( dls, 0, sizeof(_DLSDEVICE) );

	dls->mdi = (HMDIDRIVER)mdi;
	dls->dig = (HDIGDRIVER)dig;
	dls->lib = lib;

	if( !lib )
	{
		dls->pDLSMSSOpen = DLSMSSOpen;
		dls->pDLSOpen = 0;
		dls->pDLSClose = DLSClose;
		dls->pDLSLoadFile = DLSLoadFile;
		dls->pDLSLoadMemFile = DLSLoadMemFile;
		dls->pDLSUnloadFile = DLSUnloadFile;
		dls->pDLSUnloadAll = DLSUnloadAll;
		dls->pDLSGetInfo = DLSGetInfo;
		dls->pDLSCompactMemory = DLSCompactMemory;
		dls->pDLSSetAttribute = DLSSetAttribute;
	}
	else
	{
		dls->pDLSMSSOpen = (DLSMSSOPEN)GetProcAddress( lib, "DLSMSSOpen" );
		dls->pDLSOpen = (DLSOPEN)GetProcAddress( lib, "DLSOpen" );
		dls->pDLSClose = (DLSCLOSE)GetProcAddress( lib, "DLSClose" );
		dls->pDLSLoadFile = (DLSLOADFILE)GetProcAddress( lib, "DLSLoadFile" );
		dls->pDLSLoadMemFile = (DLSLOADMEMFILE)GetProcAddress( lib, "DLSLoadMemFile" );
		dls->pDLSUnloadFile = (DLSUNLOADFILE)GetProcAddress( lib, "DLSUnloadFile" );
		dls->pDLSUnloadAll = (DLSUNLOADALL)GetProcAddress( lib, "DLSUnloadAll" );
		dls->pDLSGetInfo = (DLSGETINFO)GetProcAddress( lib, "DLSGetInfo" );
		dls->pDLSCompactMemory = (DLSCOMPACTMEMORY)GetProcAddress( lib, "DLSCompactMemory" );
		dls->pDLSSetAttribute = (DLSSETATTRIBUTE)GetProcAddress( lib, "DLSSetAttribute" );
	}

	if( dls->pDLSMSSOpen )
	{
		// A software synthesiser: it renders into a sample of the driver.
		if( !mdi || !dig )
		{
			AIL_set_error( "Trying to use the MSS DLS library with a null driver." );
			goto fail;
		}

		dls->format = ( bits == 16 ? DIG_F_16BITS_MASK : 0 ) | ( channels == 2 ? DIG_F_STEREO_MASK : 0 );
		dls->buffer_size = AIL_minimum_sample_buffer_size( (HDIGDRIVER)dig, rate, dls->format );

		dls->buffer[0] = AIL_mem_alloc_lock( dls->buffer_size );
		if( !dls->buffer[0] )
			goto fail;

		dls->buffer[1] = AIL_mem_alloc_lock( dls->buffer_size );
		if( !dls->buffer[1] )
		{
			AIL_mem_free_lock( dls->buffer[0] );
			goto fail;
		}

		dls->samp = AIL_allocate_sample_handle( (HDIGDRIVER)dig );
		if( !dls->samp )
		{
			AIL_set_error( "Unable to allocate a sample handle." );
			goto free_buffers;
		}

		AIL_init_sample( dls->samp );
		AIL_set_sample_type( dls->samp, dls->format, dls->format & DIG_F_16BITS_MASK );
		AIL_set_sample_playback_rate( dls->samp, rate );

		OUT_AIL;

		if( dls->pDLSMSSOpen( &dls->DLSHandle, 0, (HMDIDRIVER)mdi, dls->format, rate, dls->buffer_size, dls, DLS_buffer_ready, DLS_buffer_address, DLS_buffer_load ) )
		{
			IN_AIL;

			AIL_set_error( "DLSMSSOpen call failed." );

		free_buffers:
			AIL_mem_free_lock( dls->buffer[0] );
			AIL_mem_free_lock( dls->buffer[1] );
			goto fail;
		}

		IN_AIL;

		return (U32)dls;
	}
	else if( dls->pDLSOpen )
	{
		if( dls->pDLSOpen( &dls->DLSHandle, 0 ) )
			AIL_set_error( "DLSOpen call failed." );
		else
			return (U32)dls;
	}
	else
		AIL_set_error( "DLS library functions not found - probably not a DLS DLL." );

fail:
	if( lib )
		FreeLibrary( lib );

	AIL_mem_free_lock( dls );
	return 0;
}

// FUNCTION: MSS32 0x21124660
void AILCALL AIL_API_DLS_close( U32 device, S32 flags )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;
	DLSFILEID* f;
	DLSFILEID* next;

	if( dls )
	{
		OUT_AIL;

		dls->pDLSClose( dls->DLSHandle, flags );

		IN_AIL;

		if( dls->lib )
		{
			OUT_AIL;

			FreeLibrary( dls->lib );

			IN_AIL;
		}

		if( dls->samp )
			AIL_release_sample_handle( dls->samp );

		if( dls->buffer[0] )
			AIL_mem_free_lock( dls->buffer[0] );

		if( dls->buffer[1] )
			AIL_mem_free_lock( dls->buffer[1] );

		for( f = dls->first; f; f = next )
		{
			next = f->next;
			memset( f, 0, sizeof(DLSFILEID) );
			AIL_mem_free_lock( f );
		}

		memset( dls, 0, sizeof(_DLSDEVICE) );
		AIL_mem_free_lock( dls );
	}
}

U32 AILCALL AIL_API_DLS_load_file( U32 device, const char* filename, U32 flags );

// A synthesiser that cannot take an image from memory gets it through a
// temporary file.
// FUNCTION: MSS32 0x21124770
U32 AILCALL AIL_API_DLS_load_memory( U32 device, U32 image, U32 flags )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;
	DLSFILEID* f;
	U32 id;
	U32 size;
	U32 result;
	char path[128];
	OFSTRUCT of;

	if( dls && image )
	{
		if( !dls->pDLSLoadMemFile )
		{
			if( *(U32*)image != 'FFIR' )
				goto bad;

			size = ( (U32*)image )[1] + 8;

			GetTempPathA( 127, path );
			strcat( path, "temp.dls" );

			OUT_AIL;

			if( !AIL_file_write( path, (void*)image, size ) )
			{
				AIL_set_error( "Could not write temporary DLS file." );

				IN_AIL;

				return 0;
			}

			result = AIL_DLS_load_file( device, path, flags );

			OpenFile( path, &of, OF_DELETE );

			IN_AIL;

			return result;
		}
		else
		{
			if( dls->pDLSLoadMemFile( dls->DLSHandle, flags | 1, &id, (void*)image ) )
			{
			bad:
				AIL_set_error( "Unable to load DLS memory file." );
				return 0;
			}

			f = (DLSFILEID*)AIL_mem_alloc_lock( sizeof(DLSFILEID) );
			if( f )
			{
				memset( f, 0, sizeof(DLSFILEID) );
				f->id = id;
				f->next = dls->first;
				dls->first = f;
				return (U32)f;
			}
		}
	}

	return 0;
}

// FUNCTION: MSS32 0x21124940
U32 AILCALL AIL_API_DLS_load_file( U32 device, const char* filename, U32 flags )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;
	DLSFILEID* f;
	U32 id;

	if( dls && filename )
	{
		if( dls->pDLSLoadFile( dls->DLSHandle, flags | 1, &id, filename ) )
			AIL_set_error( "Unable to load DLS memory." );
		else
		{
			f = (DLSFILEID*)AIL_mem_alloc_lock( sizeof(DLSFILEID) );
			if( f )
			{
				memset( f, 0, sizeof(DLSFILEID) );
				f->id = id;
				f->next = dls->first;
				dls->first = f;
				return (U32)f;
			}
		}
	}

	return 0;
}

// One file, or all of them: 0 also drops the synthesiser's built-in
// instruments, -1 keeps them.
// FUNCTION: MSS32 0x211249b0
void AILCALL AIL_API_DLS_unload( U32 device, U32 file )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;
	DLSFILEID* f = (DLSFILEID*)file;
	DLSFILEID* p;
	DLSFILEID* next;

	if( !dls )
		return;

	if( !file )
	{
		OUT_AIL;

		if( dls->pDLSUnloadAll )
			dls->pDLSUnloadAll( dls->DLSHandle, 1 );

		IN_AIL;
	}
	else if( file == (U32)-1 )
	{
		OUT_AIL;

		if( dls->pDLSUnloadAll )
			dls->pDLSUnloadAll( dls->DLSHandle, 0 );

		IN_AIL;
	}
	else
	{
		if( !dls->first )
			return;

		if( dls->first == f )
			dls->first = f->next;
		else
		{
			for( p = dls->first; p; p = p->next )
			{
				if( p->next == f )
					break;
			}

			if( p )
				p->next = p->next->next;
		}

		OUT_AIL;

		if( dls->pDLSUnloadFile )
			dls->pDLSUnloadFile( dls->DLSHandle, f->id );

		IN_AIL;

		memset( f, 0, sizeof(DLSFILEID) );
		AIL_mem_free_lock( f );
		return;
	}

	for( p = dls->first; p; p = next )
	{
		next = p->next;
		memset( p, 0, sizeof(DLSFILEID) );
		AIL_mem_free_lock( p );
	}
}

// FUNCTION: MSS32 0x21124b50
void AILCALL AIL_API_DLS_compact( U32 device )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;

	if( dls )
	{
		OUT_AIL;

		if( dls->pDLSCompactMemory )
			dls->pDLSCompactMemory( dls->DLSHandle );

		IN_AIL;
	}
}

// FUNCTION: MSS32 0x21124bc0
void AILCALL AIL_API_DLS_get_info( U32 device, U32 info, U32 cpu )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;
	AILDLSINFO* i = (AILDLSINFO*)info;
	DLSINFO di;

	if( dls )
	{
		if( i && dls->pDLSGetInfo )
		{
			if( !dls->lib )
				strcpy( i->description, "Miles DLS Software Synthesizer" );
			else
				GetModuleFileNameA( dls->lib, i->description, 127 );

			di.size = sizeof(DLSINFO);
			if( !dls->pDLSGetInfo( &di ) )
			{
				i->max_memory = di.max_memory;
				i->current_memory = di.current_memory;
				i->largest_size = di.largest_size;
				i->gm_available = di.flags & 1;
				i->gm_bank_size = di.gm_bank_size;
			}
		}

		if( cpu )
		{
			*(S32*)cpu = !dls->lib ? DLSMSSGetCPU( dls->DLSHandle ) : 0;
		}
	}
}

// Reverb only for the built-in synthesiser: it is the device's sample's.
// FUNCTION: MSS32 0x21124c80
void AILCALL AIL_API_DLS_set_reverb( U32 device, F32 room_type, F32 level, F32 reflect_time )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;

	if( dls && !dls->lib )
		AIL_set_sample_reverb( dls->samp, room_type, level, reflect_time );
}

// FUNCTION: MSS32 0x21124cb0
void AILCALL AIL_API_DLS_get_reverb( U32 device, U32 room_type, U32 level, U32 reflect_time )
{
	HDLSDEVICE dls = (HDLSDEVICE)device;

	if( dls && !dls->lib )
		AIL_sample_reverb( dls->samp, (F32*)room_type, (F32*)level, (F32*)reflect_time );
}
