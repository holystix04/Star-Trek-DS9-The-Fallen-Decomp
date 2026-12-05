/*=============================================================================
	mssutil.c: helpers shared by the file converters.

	Reading a file image held in memory, IFF and MIDI parsing, a case-blind
	string compare, and the memory dump: a growable output stream kept in
	fixed-size blocks, that the converters write their results into.
=============================================================================*/

#include "mssint.h"

/*-----------------------------------------------------------------------------
	A file image in memory, read through a file callback.
-----------------------------------------------------------------------------*/

S32 mem_file_pos;
U8* mem_file_data;
S32 mem_file_size;

// FUNCTION: MSS32 0x211212a0
U32 AILCALLBACK mem_file_read( U32 file_handle, void* buffer, S32 bytes, S32 offset )
{
	if( offset != -1 )
		mem_file_pos = offset;

	if( mem_file_pos + bytes > mem_file_size )
		bytes = mem_file_size - mem_file_pos;

	memcpy( buffer, mem_file_data + mem_file_pos, bytes );

	mem_file_pos += bytes;

	return bytes;
}

/*-----------------------------------------------------------------------------
	MIDI and IFF.
-----------------------------------------------------------------------------*/

// A variable-length number of up to four bytes, seven bits each.
// FUNCTION: MSS32 0x21121300
S32 AILCALL XMI_read_VLN( U8** ptr )
{
	S32 value;
	S32 i;
	S32 c;

	i = 4;
	c = *( *ptr )++;
	value = c & 0x7F;

	while( ( c & 0x80 ) && --i )
	{
		c = *( *ptr )++;
		value = ( value << 7 ) | ( c & 0x7F );
	}

	return value;
}

// FUNCTION: MSS32 0x21121340
U32 AILCALL MSS_swap32( U32 value )
{
	return ( ( value & 0xFF ) << 24 ) + ( ( value & 0xFF00 ) << 8 ) + ( ( ( value >> 16 ) & 0xFF ) << 8 ) + ( value >> 24 );
}

// The bytes a channel message takes, status included.
// FUNCTION: MSS32 0x21121370
S32 AILCALL MSS_message_size( S32 status )
{
	switch( status & 0xF0 )
	{
		case 0x80:
		case 0x90:
		case 0xA0:
		case 0xB0:
		case 0xE0:
			return 3;

		case 0xC0:
		case 0xD0:
			return 2;
	}

	return 0;
}

// The FORM XMID chunk of a sequence in an XMIDI file (a FORM, or a CAT of
// them after a FORM XDIR), or 0.
// FUNCTION: MSS32 0x21121420
U8* AILCALL XMI_find_sequence( const void* image, S32 sequence )
{
	U8* p;
	U8* end;
	U32 len;

	p = (U8*)image;
	len = 0;

	while( 1 )
	{
		p += len;

		if( AIL_strnicmp( (char*)p, "FORM", 4 ) && AIL_strnicmp( (char*)p, "CAT ", 4 ) )
			return 0;

		len = MSS_swap32( *(U32*)( p + 4 ) ) + 8;

		if( !AIL_strnicmp( (char*)p + 8, "XMID", 4 ) )
			break;
	}

	if( !AIL_strnicmp( (char*)p, "FORM", 4 ) )
		return sequence ? 0 : p;

	end = p + len;

	for( p += 12; p < end; p += MSS_swap32( *(U32*)( p + 4 ) ) + 8 )
	{
		if( !AIL_strnicmp( (char*)p + 8, "XMID", 4 ) )
		{
			if( !sequence-- )
				return p;
		}
	}

	return 0;
}

// FUNCTION: MSS32 0x211214e0
S32 AIL_strnicmp( const char* s1, const char* s2, S32 count )
{
	char c1;
	char c2;
	S32 n;
	const char* p1;
	const char* p2;

	// Both strings are walked through local copies; the compiler then keeps
	// one moving pointer and reads the other string at a fixed offset from it.
	p1 = s1;
	p2 = s2;
	n = count;
	while( n )
	{
		c1 = (char)toupper( *p1 );
		c2 = (char)toupper( *p2 );

		if( c1 < c2 )
			return -1;

		if( c1 > c2 )
			return 1;

		if( !c1 )
			return 0;

		p1++;
		p2++;
		n--;
	}

	return 0;
}

/*-----------------------------------------------------------------------------
	The memory dump.
-----------------------------------------------------------------------------*/

#define MEM_BLOCK		0xFC00
#define MEM_MAX_BLOCKS	1024

typedef struct
{
	U8*		blocks[MEM_MAX_BLOCKS];
	U8*		current;			// the write or read point
	U32		offset;				// of current in its block
	U32		size;				// bytes written
	U32		block;				// current's block
	U32		last_block;
	U32		pos;				// of current in the stream
	S32		error;				// a block could not be had
	S32		expandable;
	U32		block_size;
} MEMDUMP;

// FUNCTION: MSS32 0x21121540
MEMDUMP* MEM_open( void )
{
	MEMDUMP* m;

	m = (MEMDUMP*)AIL_mem_alloc_lock( sizeof(MEMDUMP) );
	if( !m )
		return 0;

	m->blocks[0] = (U8*)AIL_mem_alloc_lock( MEM_BLOCK );
	if( !m->blocks[0] )
	{
		AIL_mem_free_lock( m->blocks[0] );
		return 0;
	}

	m->offset = 0;
	m->error = 0;
	m->block = 0;
	m->last_block = 0;
	m->size = 0;
	m->pos = 0;
	m->current = m->blocks[0];
	m->expandable = 1;
	m->block_size = MEM_BLOCK;

	return m;
}

// Frees a dump, first copying its contents to one new block if asked.
// FUNCTION: MSS32 0x211215c0
S32 MEM_close( MEMDUMP* m, void** data, U32* size )
{
	S32 result;
	U8* dest;
	U32 amt;
	U32 i;

	result = 1;

	if( m )
	{
		if( size )
			*size = m->size;

		if( data )
		{
			dest = (U8*)AIL_mem_alloc_lock( m->size );
			*data = dest;

			if( dest )
			{
				i = 0;

				while( m->size )
				{
					amt = m->size;
					if( amt >= m->block_size )
						amt = m->block_size;

					memcpy( dest, m->blocks[i++], amt );

					dest += amt;
					m->size -= amt;
				}
			}
			else
				result = 0;
		}

		for( i = 0; i <= m->last_block; i++ )
			AIL_mem_free_lock( m->blocks[i] );

		AIL_mem_free_lock( m );
	}

	return result;
}

static void MEM_write_block( MEMDUMP* m, void const* src, U32 bytes );

// FUNCTION: MSS32 0x21121690
U32 MEM_write( MEMDUMP* m, void const* src, U32 bytes )
{
	U32 total;
	U32 amt;

	if( !m || !bytes || m->error )
		return 0;

	total = 0;

	while( 1 )
	{
		amt = m->block_size - m->offset;
		if( bytes < amt )
			amt = bytes;

		if( amt )
		{
			MEM_write_block( m, src, amt );
			bytes -= amt;
			total += amt;
		}

		if( !bytes )
			break;

		src = (U8*)src + amt;

		if( m->block == m->last_block )
		{
			if( m->block >= MEM_MAX_BLOCKS || !m->expandable )
			{
				m->error = 1;
				return 0;
			}

			m->blocks[m->block + 1] = (U8*)AIL_mem_alloc_lock( MEM_BLOCK );
			if( !m->blocks[m->block + 1] )
			{
				m->error = 1;
				return 0;
			}

			m->last_block++;
		}

		m->block++;
		m->current = m->blocks[m->block];
		m->offset = 0;
	}

	return total;
}

// FUNCTION: MSS32 0x21121780
static void MEM_write_block( MEMDUMP* m, void const* src, U32 bytes )
{
	memcpy( m->current, src, bytes );

	m->current += bytes;
	m->offset += bytes;
	m->pos += bytes;

	if( m->pos > m->size )
		m->size = m->pos;
}

static void MEM_read_block( MEMDUMP* m, void* dest, U32 bytes );

// FUNCTION: MSS32 0x211217f0
U32 MEM_read( MEMDUMP* m, void* dest, U32 bytes )
{
	U32 total;
	U32 amt;

	if( !m || !bytes || m->error )
		return 0;

	total = 0;

	while( 1 )
	{
		amt = m->block_size - m->offset;
		if( bytes < amt )
			amt = bytes;

		if( amt )
		{
			MEM_read_block( m, dest, amt );
			bytes -= amt;
			total += amt;
		}

		if( !bytes )
			break;

		dest = (U8*)dest + amt;

		if( m->block == m->last_block )
			return amt;

		m->block++;
		m->current = m->blocks[m->block];
		m->offset = 0;
	}

	return total;
}

// FUNCTION: MSS32 0x211218a0
static void MEM_read_block( MEMDUMP* m, void* dest, U32 bytes )
{
	memcpy( dest, m->current, bytes );

	m->current += bytes;
	m->offset += bytes;
	m->pos += bytes;
}

// FUNCTION: MSS32 0x21121900
U32 __cdecl MEM_printf( MEMDUMP* m, const char* fmt, ... )
{
	char text[1024];

	vsprintf( text, fmt, (va_list)( &fmt + 1 ) );

	return MEM_write( m, text, strlen( text ) );
}

// FUNCTION: MSS32 0x21121950
U32 MEM_putc( MEMDUMP* m, char c )
{
	return MEM_write( m, &c, 1 );
}

// FUNCTION: MSS32 0x21121970
U32 MEM_puts( MEMDUMP* m, const char* text )
{
	return MEM_write( m, text, strlen( text ) );
}

// FUNCTION: MSS32 0x21121990
U32 MEM_seek( MEMDUMP* m, U32 pos )
{
	if( m )
	{
		if( pos > m->size )
			pos = m->size;

		m->block = pos / MEM_BLOCK;
		m->offset = pos % MEM_BLOCK;
		m->current = m->blocks[pos / MEM_BLOCK] + pos % MEM_BLOCK;
		m->pos = pos;

		return pos;
	}

	return 0;
}

// FUNCTION: MSS32 0x211219f0
U32 MEM_size( MEMDUMP* m )
{
	if( m )
		return m->size;

	return 0;
}

// FUNCTION: MSS32 0x21121a00
U32 MEM_pos( MEMDUMP* m )
{
	if( m )
		return m->pos;

	return 0;
}

// FUNCTION: MSS32 0x21121a10
S32 MEM_error( MEMDUMP* m )
{
	if( m )
		return m->error;

	return 0;
}
