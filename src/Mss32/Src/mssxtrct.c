/*=============================================================================
	mssxtrct.c: DLS collections in XMIDI files, and file type detection.

	An XMIDI file can carry its instruments: a FORM XDLS chunk holding a DLS
	collection after the sequences. The collection may be compressed (an
	"MLS " RIFF form), with each wave's samples coded as IMA ADPCM or as a
	stream an ASI codec decodes; extracting it decompresses the samples in
	place and rewrites the wave pool's table of offsets to match.
=============================================================================*/

#include "mssint.h"

// What AIL_file_type reports.
enum
{
	FT_UNKNOWN,
	FT_PCM_WAV,
	FT_ADPCM_WAV,
	FT_OTHER_WAV,
	FT_VOC,
	FT_MIDI,
	FT_XMIDI,
	FT_XMIDI_DLS,
	FT_XMIDI_MLS,
	FT_DLS,
	FT_MLS,
	FT_MPEG_L1,
	FT_MPEG_L2,
	FT_MPEG_L3
};

// The chunk after a RIFF chunk: its data is padded to an even size.
#define NEXT_CHUNK( c )		( (U32*)( (U8*)(c) + ( (c)[1] & 1 ) + (c)[1] + 8 ) )

#define FOURCC_WVPL		0x6C707677		// "wvpl"
#define FOURCC_WAVE		0x65766177		// "wave"
#define FOURCC_PTBL		0x6C627470		// "ptbl"
#define FOURCC_PCM		0x206D6370		// "pcm "
#define FOURCC_FMT		0x20746D66		// "fmt "
#define FOURCC_FACT		0x74636166		// "fact"
#define FOURCC_DATA		0x61746164		// "data"
#define FOURCC_JUNK		0x6B6E756A		// "junk"
#define FOURCC_DLS		0x20534C44		// "DLS "
#define FOURCC_MLS		0x20534C4D		// "MLS "

// The progress callback of the lengthy operations.
typedef S32 (AILCALLBACK *AILLENGTHYCB)( U32 state, U32 user );

#define AIL_LENGTHY_INIT	0
#define AIL_LENGTHY_UPDATE	2
#define AIL_LENGTHY_DONE	3

typedef char* (AILCALL *ASI_ERROR)( void );

void __cdecl AIL_debug_printf( char* fmt, ... );
U32 AILCALL MSS_swap32( U32 value );

// The 8-bit flavour of the mixer's ADPCM decoder.
void __cdecl DecodeADPCM_MONO_8( void** out, const void** in, U32 out_len, U32 in_len, ADPCMDATA* adpcm );

extern S32 mem_file_pos;
extern U8* mem_file_data;
extern S32 mem_file_size;
U32 AILCALLBACK mem_file_read( U32 file_handle, void* buffer, S32 bytes, S32 offset );

// What an ASI codec decodes into before it is narrowed to 8 bits.
// GLOBAL: MSS32 0x211515f0
static U16 decode_buffer[1024];

// FUNCTION: MSS32 0x21128660
static U8* form_address( U8* form, U8* file )
{
	return form;
}

// Finds the FORM of a type in an IFF file: at its top level, or as the
// first FORM of a CAT.
// FUNCTION: MSS32 0x21128890
static U8* find_form( U8* file, S32 size, const char* type )
{
	U8* p;
	U8* end;
	S32 step;

	step = 0;
	p = file;
	end = file + size;

	while( 1 )
	{
		p += step;
		if( p >= end )
			return 0;

		if( AIL_strnicmp( (const char*)p, "FORM", 4 ) && AIL_strnicmp( (const char*)p, "CAT ", 4 ) )
			return 0;

		step = MSS_swap32( *(U32*)( p + 4 ) ) + 8;

		if( !AIL_strnicmp( (const char*)p + 8, type, 4 ) )
			break;
	}

	return form_address( p, file );
}

// The size a compressed collection grows to: the ratio is kept in the top
// byte of the wave pool table's count.
// FUNCTION: MSS32 0x21128910
static U32 expanded_size( U32* dls, U32 size )
{
	U32* end = NEXT_CHUNK( dls );
	U32* p;
	U32 ratio;

	for( p = dls + 3; p < end; p = NEXT_CHUNK( p ) )
	{
		if( *p == FOURCC_PTBL )
		{
			ratio = p[3] >> 24;
			p[3] &= 0xFFFFFF;

			if( !ratio )
				return size * 4;

			return ratio * size;
		}
	}

	return 0;
}

static S32 decode_ASI( const char* suffix, const void* src, S32 src_size, U8* dest_ptr, S32 dest_size, S32 bits );

// Decompresses the waves of a collection in place, growing it; *size is
// the collection's size. The wave pool table holds offsets, which change:
// they are turned into wave numbers first and back afterwards.
// FUNCTION: MSS32 0x21128970
static S32 decompress_DLS( U32* dls, U32* size, AILLENGTHYCB callback )
{
	U32* end;
	U32* dls_end;
	U32* p;
	U32* ptbl;
	U32* table;
	U32 count;
	U32 n;
	U32 index;
	U32 offset;
	U32 done;
	U32* list;
	U32* list_end;
	U32* wave;
	U32* wave_end;
	U32* sub;
	U32* buf;
	F32 f;
	S32 block;
	S32 bits;
	S32 samples;
	S32 coded;
	S32 len;
	S32 grow;
	S32 old_size;
	S32 new_size;
	U8* from;
	struct
	{
		U32		tag;
		U32		size;
		U16		format;
		U16		channels;
		U32		rate;
		U32		data_rate;
		U16		alignment;
		U16		bits;
		U16		extra;
		char	suffix[4];
	} fmt;

	end = NEXT_CHUNK( dls );

	ptbl = 0;

	for( p = dls + 3; p < end; p = NEXT_CHUNK( p ) )
	{
		if( *p == FOURCC_PTBL )
		{
			ptbl = p + 2;
			table = (U32*)( (U8*)ptbl + ptbl[0] );
			break;
		}
	}

	if( !ptbl )
		return 0;

	count = ptbl[1] & 0xFFFFFF;

	// Offsets to wave numbers.
	index = 0;
	done = 0;

	for( list = dls + 3; list < end; list = NEXT_CHUNK( list ) )
	{
		if( list[0] == FOURCC_LIST && list[2] == FOURCC_WVPL )
		{
			list_end = NEXT_CHUNK( list );

			for( wave = list + 3; wave < list_end; wave = NEXT_CHUNK( wave ) )
			{
				if( wave[0] == FOURCC_LIST && wave[2] == FOURCC_WAVE )
				{
					offset = (U8*)wave - (U8*)list - 12;

					for( n = 0; n < count; n++ )
					{
						if( table[n] == offset )
							table[n] = index;
					}

					index++;
				}
			}
		}
	}

	// Each wave's samples.
	for( list = dls + 3; list < NEXT_CHUNK( dls ); list = NEXT_CHUNK( list ) )
	{
		if( list[0] == FOURCC_LIST && list[2] == FOURCC_WVPL )
		{
			list_end = NEXT_CHUNK( list );

			for( wave = list + 3; wave < list_end; wave = NEXT_CHUNK( wave ) )
			{
				if( wave[0] == FOURCC_LIST && wave[2] == FOURCC_WAVE )
				{
					wave_end = NEXT_CHUNK( wave );
					sub = wave + 3;
					done++;

					if( callback )
					{
						f = (F32)( done * 100 ) / (F32)count;
						if( f > 100.0F )
							f = 100.0F;

						if( !callback( AIL_LENGTHY_UPDATE, *(U32*)&f ) )
						{
							AIL_set_error( "Decompression cancelled." );
							return 0;
						}
					}

					samples = 0;
					bits = 0;
					block = 0;
					coded = 0;

					for( ; sub < wave_end; sub = NEXT_CHUNK( sub ) )
					{
						if( sub[0] == FOURCC_PCM )
						{
							// The format the samples decompress to.
							sub[0] = FOURCC_FMT;
							bits = *(S16*)( (U8*)sub + 0x16 );
						}
						else if( sub[0] == FOURCC_FMT )
						{
							// The compressed format: no longer needed.
							sub[0] = FOURCC_JUNK;

							if( *(S16*)( sub + 2 ) == WAVE_FORMAT_IMA_ADPCM )
							{
								coded = 0;
								block = *(S16*)( sub + 5 );
							}
							else if( *(S16*)( sub + 2 ) == 0 )
							{
								coded = 1;
								memcpy( &fmt, sub, 30 );
							}
						}
						else if( sub[0] == FOURCC_FACT )
						{
							sub[0] = FOURCC_JUNK;
							samples = sub[2];
						}
						else if( sub[0] == FOURCC_DATA )
						{
							const void* src;

							len = ( bits / 8 ) * samples;

							buf = (U32*)AIL_mem_alloc_lock( len + 9 );
							if( !buf )
								return 0;

							buf[0] = *(U32*)"data";
							buf[1] = len;

							src = sub + 2;

							if( coded == 1 )
							{
								if( !decode_ASI( fmt.suffix, src, sub[1], (U8*)( buf + 2 ), buf[1], bits ) )
									return 0;
							}
							else if( bits == 16 )
							{
								void* dest;
								ADPCMDATA adpcm16;

								dest = buf + 2;
								adpcm16.blocksize = block;
								adpcm16.extrasamples = 0;
								adpcm16.blockleft = 0;
								DecodeADPCM_MONO( &dest, &src, len, sub[1], &adpcm16 );
							}
							else
							{
								void* dest;
								ADPCMDATA adpcm8;

								dest = buf + 2;
								adpcm8.blocksize = block;
								adpcm8.extrasamples = 0;
								adpcm8.blockleft = 0;
								DecodeADPCM_MONO_8( &dest, &src, len, sub[1], &adpcm8 );
							}

							// Make room for the bigger chunk and put it in.
							old_size = ( sub[1] & 1 ) + sub[1] + 8;
							new_size = ( buf[1] & 1 ) + buf[1] + 8;
							from = (U8*)sub + old_size;
							grow = new_size - old_size;

							memmove( (U8*)sub + new_size, from, (U8*)NEXT_CHUNK( dls ) - from );
							memcpy( sub, buf, buf[1] + 8 );

							*size += grow;
							wave_end = (U32*)( (U8*)wave_end + grow );
							list_end = (U32*)( (U8*)list_end + grow );
							dls[1] += grow;
							list[1] += grow;
							wave[1] += grow;

							AIL_mem_free_lock( buf );
						}
					}
				}
			}
		}
	}

	// Wave numbers back to offsets.
	index = 0;
	dls_end = NEXT_CHUNK( dls );

	for( list = dls + 3; list < dls_end; list = NEXT_CHUNK( list ) )
	{
		if( list[0] == FOURCC_LIST && list[2] == FOURCC_WVPL )
		{
			list_end = NEXT_CHUNK( list );

			for( wave = list + 3; wave < list_end; wave = NEXT_CHUNK( wave ) )
			{
				if( wave[0] == FOURCC_LIST && wave[2] == FOURCC_WAVE )
				{
					offset = (U8*)wave - (U8*)list - 12;

					for( n = 0; n < count; n++ )
					{
						if( table[n] == index )
							table[n] = offset;
					}

					index++;
				}
			}
		}
	}

	return 1;
}

// Decodes a wave's samples with the ASI codec for its file type.
// FUNCTION: MSS32 0x21128f10
static S32 decode_ASI( const char* suffix, const void* src, S32 src_size, U8* dest_ptr, S32 dest_size, S32 bits )
{
	HPROVIDER ASI;
	HASISTREAM stream;
	S32 left;
	U8* dest;
	S32 n;
	S32 got;
	S32 i;
	S16 v;
	ASI_ERROR error;
	ASI_STREAM_OPEN open;
	ASI_STREAM_PROCESS process;
	ASI_STREAM_SEEK seek;
	ASI_STREAM_CLOSE close;
	ASI_STREAM_ATTRIBUTE attribute;
	ASI_STREAM_SET_PREFERENCE set_preference;
	HATTRIB INPUT_BIT_RATE;
	HATTRIB INPUT_SAMPLE_RATE;
	HATTRIB INPUT_BITS;
	HATTRIB INPUT_CHANNELS;
	HATTRIB OUTPUT_BIT_RATE;
	HATTRIB OUTPUT_SAMPLE_RATE;
	HATTRIB OUTPUT_BITS;
	HATTRIB OUTPUT_CHANNELS;
	HATTRIB POSITION;
	HATTRIB PERCENT_DONE;
	HATTRIB MIN_INPUT_BLOCK_SIZE;
	HATTRIB RAW_RATE;
	HATTRIB RAW_BITS;
	HATTRIB RAW_CHANNELS;
	HATTRIB REQUESTED_BIT_RATE;
	HATTRIB REQUESTED_RATE;
	HATTRIB REQUESTED_BITS;
	HATTRIB REQUESTED_CHANS;

	ASI = RIB_find_file_provider( "ASI codec", "Input file types", suffix );
	if( !ASI )
	{
		AIL_debug_printf( "DLSFILE: No ASI provider available for file type %s\n", suffix );
		return 0;
	}

	{
		RIB_INTERFACE_ENTRY ASICODEC[] =
		{
			{ RIB_FUNCTION, "ASI_error", (U32)&error, 0 },
		};

		RIB_INTERFACE_ENTRY ASISTR[] =
		{
			{ RIB_FUNCTION, "ASI_stream_attribute", (U32)&attribute, 0 },
			{ RIB_FUNCTION, "ASI_stream_open", (U32)&open, 0 },
			{ RIB_FUNCTION, "ASI_stream_seek", (U32)&seek, 0 },
			{ RIB_FUNCTION, "ASI_stream_close", (U32)&close, 0 },
			{ RIB_FUNCTION, "ASI_stream_process", (U32)&process, 0 },
			{ RIB_FUNCTION, "ASI_stream_set_preference", (U32)&set_preference, 0 },
			{ RIB_ATTRIBUTE, "Input bit rate", (U32)&INPUT_BIT_RATE, 0 },
			{ RIB_ATTRIBUTE, "Input sample rate", (U32)&INPUT_SAMPLE_RATE, 0 },
			{ RIB_ATTRIBUTE, "Input sample width", (U32)&INPUT_BITS, 0 },
			{ RIB_ATTRIBUTE, "Input channels", (U32)&INPUT_CHANNELS, 0 },
			{ RIB_ATTRIBUTE, "Output bit rate", (U32)&OUTPUT_BIT_RATE, 0 },
			{ RIB_ATTRIBUTE, "Output sample rate", (U32)&OUTPUT_SAMPLE_RATE, 0 },
			{ RIB_ATTRIBUTE, "Output sample width", (U32)&OUTPUT_BITS, 0 },
			{ RIB_ATTRIBUTE, "Output channels", (U32)&OUTPUT_CHANNELS, 0 },
			{ RIB_ATTRIBUTE, "Position", (U32)&POSITION, 0 },
			{ RIB_ATTRIBUTE, "Percent done", (U32)&PERCENT_DONE, 0 },
			{ RIB_ATTRIBUTE, "Minimum input block size", (U32)&MIN_INPUT_BLOCK_SIZE, 0 },
			{ RIB_PREFERENCE, "Raw source sample rate", (U32)&RAW_RATE, 0 },
			{ RIB_PREFERENCE, "Raw source sample width", (U32)&RAW_BITS, 0 },
			{ RIB_PREFERENCE, "Raw source channels", (U32)&RAW_CHANNELS, 0 },
			{ RIB_PREFERENCE, "Requested bit rate", (U32)&REQUESTED_BIT_RATE, 0 },
			{ RIB_PREFERENCE, "Requested sample rate", (U32)&REQUESTED_RATE, 0 },
			{ RIB_PREFERENCE, "Requested sample width", (U32)&REQUESTED_BITS, 0 },
			{ RIB_PREFERENCE, "Requested channels", (U32)&REQUESTED_CHANS, 0 },
		};

		RIB_request_interface( ASI, "ASI codec", 1, ASICODEC );
		RIB_request_interface( ASI, "ASI stream", 24, ASISTR );
	}

	// The codec reads the compressed data as a file in memory.
	mem_file_size = src_size;
	mem_file_data = (U8*)src;
	mem_file_pos = 0;

	stream = open( 0, (AILASIFETCHCB)mem_file_read, src_size );
	if( !stream )
	{
		AIL_debug_printf( "DLSFILE: Could not open stream (%s)\n", error() );
		return 0;
	}

	dest = dest_ptr;
	left = dest_size;

	if( bits == 16 )
	{
		while( left )
		{
			n = ( left > 1024 ) ? 1024 : left;

			got = process( stream, dest, n );
			if( !got )
			{
				// Silence for what the codec didn't give.
				if( left )
					memset( dest, 0, left );
				break;
			}

			dest += got;
			left -= got;
		}
	}
	else
	{
		while( left )
		{
			n = left * 2;
			if( (U32)n > sizeof(decode_buffer) )
				n = sizeof(decode_buffer);

			got = process( stream, decode_buffer, n ) >> 1;
			if( !got )
			{
				if( left )
					memset( dest, 0x80, left );
				break;
			}

			for( i = 0; i < got; i++ )
			{
				v = decode_buffer[i];
				dest[i] = (U8)( ( v >> 8 ) ^ 0x80 );
			}

			dest += got;
			left -= got;
		}
	}

	close( stream );

	return 1;
}

// FUNCTION: MSS32 0x21128670
S32 AILCALL AIL_API_extract_DLS( const void* source_image, U32 source_size, void** XMI_output_data, U32* XMI_output_size, void** DLS_output_data, U32* DLS_output_size, AILLENGTHYCB callback )
{
	U8* xmi;
	U8* xdls;
	U8* dls;
	U32 len;
	U32 dls_size;
	U8* out;
	U32 n;

	if( XMI_output_data )
		*XMI_output_data = 0;
	if( DLS_output_data )
		*DLS_output_data = 0;
	if( XMI_output_size )
		*XMI_output_size = 0;
	if( DLS_output_size )
		*DLS_output_size = 0;

	xmi = 0;
	len = 0;
	xdls = 0;
	dls = 0;

	if( !AIL_strnicmp( (const char*)source_image, "FORM", 4 ) )
		goto iff;
	if( !AIL_strnicmp( (const char*)source_image, "CAT ", 4 ) )
	{
	iff:
		xmi = find_form( (U8*)source_image, source_size, "XDIR" );
		if( !xmi )
			xmi = find_form( (U8*)source_image, source_size, "XMID" );

		xdls = find_form( (U8*)source_image, source_size, "XDLS" );
		if( xdls )
		{
			dls = xdls + 12;
			len = MSS_swap32( *(U32*)( xdls + 4 ) );
		}
	}
	else
	{
		dls = (U8*)source_image;
		len = source_size;
	}

	if( callback && !callback( AIL_LENGTHY_INIT, 0 ) )
	{
		AIL_set_error( "Decompression cancelled." );
		return 0;
	}

	dls_size = 0;

	if( dls )
	{
		if( *(U32*)( dls + 8 ) == FOURCC_MLS )
		{
			n = expanded_size( (U32*)dls, len );

			*(U32*)( dls + 8 ) = FOURCC_DLS;

			out = (U8*)AIL_mem_alloc_lock( n );
			dls_size = len;
			if( !out )
				return 0;

			memcpy( out, dls, len );

			decompress_DLS( (U32*)out, &dls_size, callback );

			if( DLS_output_data )
				*DLS_output_data = out;
			if( DLS_output_size )
				*DLS_output_size = dls_size;
		}
		else if( *(U32*)( dls + 8 ) == FOURCC_DLS )
		{
			out = (U8*)AIL_mem_alloc_lock( len );
			if( !out )
				return 0;

			memcpy( out, dls, len );

			if( DLS_output_data )
				*DLS_output_data = out;
			if( DLS_output_size )
				*DLS_output_size = len;
		}

		if( xmi )
		{
			if( xdls )
				n = xdls - xmi;
			else
				n = source_size;

			out = (U8*)AIL_mem_alloc_lock( n );
			if( !out )
				return 0;

			memcpy( out, xmi, n );

			if( XMI_output_data )
				*XMI_output_data = out;
			if( XMI_output_size )
				*XMI_output_size = n;
		}

		if( callback )
			callback( AIL_LENGTHY_DONE, 0 );

		return 1;
	}

	AIL_set_error( "Unknown file type." );
	return 0;
}

// FUNCTION: MSS32 0x21129430
S32 AILCALL AIL_API_file_type( const void* data, U32 size )
{
	AILSOUNDINFO info;
	const U8* p;
	U32 left;
	U8* xdls;

	if( !data || size < 8 )
		return FT_UNKNOWN;

	if( AIL_WAV_info( data, &info ) )
	{
		switch( info.format )
		{
			case WAVE_FORMAT_PCM:
				return FT_PCM_WAV;

			case WAVE_FORMAT_IMA_ADPCM:
				return ( info.bits == 4 ) ? FT_ADPCM_WAV : FT_OTHER_WAV;

			case 0x55:
				// MPEG audio in a WAV file: look at the data itself.
				data = info.data_ptr;
				size = info.data_len;
				break;

			default:
				return FT_OTHER_WAV;
		}
	}

	if( !AIL_strnicmp( (const char*)data, "Creative", 8 ) )
		return FT_VOC;

	if( !AIL_strnicmp( (const char*)data, "FORM", 4 ) && !AIL_strnicmp( (const char*)data + 8, "XDIR", 4 ) )
	{
		xdls = find_form( (U8*)data, size, "XDLS" );
		if( xdls )
		{
			if( *(U32*)( xdls + 0x14 ) == FOURCC_DLS )
				return FT_XMIDI_DLS;

			if( *(U32*)( xdls + 0x14 ) == FOURCC_MLS )
				return FT_XMIDI_MLS;
		}

		return FT_XMIDI;
	}

	if( ((U32*)data)[0] == FOURCC_RIFF )
	{
		if( ((U32*)data)[2] == FOURCC_DLS )
			return FT_DLS;

		if( ((U32*)data)[2] == FOURCC_MLS )
			return FT_MLS;
	}

	// An MPEG audio frame header in the first 3K.
	p = (const U8*)data;
	left = size;
	if( left > 0xC00 )
		left = 0xC00;

	while( left-- >= 4 )
	{
		if( ( *(U16*)p & 0xF0FF ) == 0xF0FF )
		{
			if( *(U32*)p != 0xFFFFFFFF && ( *(U32*)p & 0xFC0000 ) != 0xFC0000 )
			{
				switch( ( *(U16*)p & 0x600 ) >> 9 )
				{
					case 1:
						return FT_MPEG_L3;

					case 2:
						return FT_MPEG_L2;

					case 3:
						return FT_MPEG_L1;
				}
			}

			p += 3;
		}

		p++;
	}

	left = size;
	p = (const U8*)data;
	while( left-- >= 4 )
	{
		if( !AIL_strnicmp( (const char*)p, "MThd", 4 ) )
			return FT_MIDI;

		p++;
	}

	return FT_UNKNOWN;
}

// FUNCTION: MSS32 0x21129650
S32 AILCALL AIL_API_find_DLS( const void* data, U32 size, void** xmi, U32* xmi_size, void** dls, U32* dls_size )
{
	U8* xdls;
	U8* p;
	U32 total;
	S32 step;

	if( ((U32*)data)[0] == FOURCC_RIFF && ( ((U32*)data)[2] == FOURCC_DLS || ((U32*)data)[2] == FOURCC_MLS ) )
	{
		if( dls )
			*dls = (void*)data;
		if( dls_size )
			*dls_size = ((U32*)data)[1] + 8;

		return 1;
	}

	if( !AIL_strnicmp( (const char*)data, "FORM", 4 ) && !AIL_strnicmp( (const char*)data + 8, "XDIR", 4 ) )
	{
		xdls = find_form( (U8*)data, size, "XDLS" );

		if( xdls )
		{
			// The RIFF DLS form inside it.
			xdls += 12;

			if( dls )
				*dls = xdls;
			if( dls_size )
				*dls_size = ((U32*)xdls)[1] + 8;
		}
		else
		{
			if( dls )
				*dls = 0;
			if( dls_size )
				*dls_size = 0;
		}

		if( xmi )
			*xmi = (void*)data;

		if( xmi_size )
		{
			// The XDIR form and the CAT after it.
			total = 0;
			step = 0;
			p = (U8*)data;

			do
			{
				p += step;
				step = MSS_swap32( *(U32*)( p + 4 ) ) + 8;
				total += step;
			}
			while( AIL_strnicmp( (const char*)p, "CAT ", 4 ) );

			*xmi_size = total;
		}

		return 1;
	}

	AIL_set_error( "Not an XMI file." );
	return 0;
}
