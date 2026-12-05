/*=============================================================================
	mssfile.c: memory blocks and whole-file reads and writes.
=============================================================================*/

#include "mssint.h"

// The last file function's outcome, for AIL_file_error.
static S32 file_error;

/*-----------------------------------------------------------------------------
	Memory.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211117d0
void* AILCALL AIL_API_mem_alloc_lock( U32 size )
{
	void* p = GlobalLock( GlobalAlloc( GMEM_ZEROINIT, size ) );

	if( !p )
		AIL_set_error( "Out of memory." );

	return p;
}

// FUNCTION: MSS32 0x21111800
void AILCALL AIL_API_mem_free_lock( void* ptr )
{
	HGLOBAL h;

	if( ptr )
	{
		h = GlobalHandle( ptr );
		if( h )
		{
			GlobalUnlock( h );
			GlobalFree( h );
		}
	}
}

/*-----------------------------------------------------------------------------
	Files.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21111830
S32 AILCALL AIL_API_file_error( void )
{
	return file_error;
}

// FUNCTION: MSS32 0x21111840
S32 AILCALL AIL_API_file_size( const char* filename )
{
	HANDLE	h;
	S32		size;

	file_error = AIL_NO_FILE_ERROR;

	h = CreateFileA( filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0 );
	if( h == INVALID_HANDLE_VALUE )
	{
		AIL_set_error( "Unable to open file." );
		file_error = AIL_FILE_NOT_FOUND;
		return -1;
	}

	size = GetFileSize( h, 0 );
	CloseHandle( h );
	return size;
}

// Reads a whole file into dest, or into a new block when dest is 0 (or -1:
// then the block starts with the file's size and the data follows it).
// FUNCTION: MSS32 0x211118b0
void* AILCALL AIL_API_file_read( const char* filename, void* dest )
{
	HANDLE	h;
	U32		size;
	U32*	buf;
	void*	data;
	DWORD	read;

	file_error = AIL_NO_FILE_ERROR;

	h = CreateFileA( filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, 0 );
	if( h == INVALID_HANDLE_VALUE )
	{
		AIL_set_error( "Unable to open file." );
		file_error = AIL_FILE_NOT_FOUND;
		return 0;
	}

	size = GetFileSize( h, 0 );

	if( dest == 0 || dest == FILE_READ_WITH_SIZE )
		buf = (U32*)AIL_mem_alloc_lock( size + 4 );
	else
		buf = (U32*)dest;

	data = buf;

	if( !buf )
	{
		file_error = AIL_OUT_OF_MEMORY;
		AIL_set_error( "Out of memory." );
		CloseHandle( h );
		return 0;
	}

	if( dest == FILE_READ_WITH_SIZE )
	{
		*buf = size;
		data = buf + 1;
	}

	if( !ReadFile( h, data, size, &read, 0 ) || read != size )
	{
		if( dest != buf )
			AIL_mem_free_lock( buf );
		file_error = AIL_CANT_READ_FILE;
		AIL_set_error( "Unable to read file." );
		CloseHandle( h );
		return 0;
	}

	CloseHandle( h );
	return buf;
}

// FUNCTION: MSS32 0x211119a0
S32 AILCALL AIL_API_file_write( const char* filename, const void* buf, U32 len )
{
	HANDLE	h;
	DWORD	written;

	file_error = AIL_NO_FILE_ERROR;

	h = CreateFileA( filename, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0 );
	if( h == INVALID_HANDLE_VALUE )
	{
		file_error = AIL_CANT_WRITE_FILE;
		AIL_set_error( "Unable to create file." );
		return 0;
	}

	// A failed write leaves the file open.
	if( !WriteFile( h, buf, len, &written, 0 ) || written != len )
	{
		file_error = AIL_DISK_FULL;
		AIL_set_error( "Unable to write to file (disk full?)." );
		return 0;
	}

	CloseHandle( h );
	return 1;
}

// The header of a PCM .WAV file.
typedef struct
{
	char	riff_tag[4];
	U32		riff_len;
	char	wave_tag[4];
	char	fmt_tag[4];
	U32		fmt_len;
	U16		format;
	U16		channels;
	U32		rate;
	U32		average_rate;
	U16		block_align;
	U16		bits;
	char	data_tag[4];
	U32		data_len;
} WAVE_HEADER;

// FUNCTION: MSS32 0x21111a40
S32 AILCALL AIL_API_WAV_file_write( const char* filename, const void* buf, U32 len, S32 rate, S32 format )
{
	WAVE_HEADER	header;
	HANDLE		h;
	DWORD		written;

	memcpy( header.riff_tag, "RIFF", 4 );
	header.riff_len = len + sizeof(header) - 8;
	memcpy( header.wave_tag, "WAVE", 4 );
	memcpy( header.fmt_tag, "fmt ", 4 );
	header.fmt_len = 16;
	header.format = WAVE_FORMAT_PCM;
	header.channels = ( format & DIG_F_STEREO_MASK ) ? 2 : 1;
	header.rate = rate;
	header.bits = ( format & DIG_F_16BITS_MASK ) ? 16 : 8;
	header.block_align = ( header.bits * header.channels ) / 8;
	header.average_rate = ( header.bits * header.channels * rate ) / 8;
	memcpy( header.data_tag, "data", 4 );
	header.data_len = len;

	file_error = AIL_NO_FILE_ERROR;

	h = CreateFileA( filename, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0 );
	if( h == INVALID_HANDLE_VALUE )
	{
		file_error = AIL_CANT_WRITE_FILE;
		AIL_set_error( "Unable to create file." );
		return 0;
	}

	WriteFile( h, &header, sizeof(header), &written, 0 );

	if( !WriteFile( h, buf, len, &written, 0 ) || written != len )
	{
		file_error = AIL_DISK_FULL;
		AIL_set_error( "Unable to write to file (disk full?)." );
		return 0;
	}

	CloseHandle( h );
	return 1;
}

/*-----------------------------------------------------------------------------
	Formatting.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21111ba0
S32 __cdecl AIL_sprintf( char* dest, const char* fmt, ... )
{
	return vsprintf( dest, fmt, (va_list)( &fmt + 1 ) );
}
