/*=============================================================================
	msstools.c: tools that rewrite sound files in memory.

	DLS collections are merged into an XMIDI file, compressed (each wave
	through an ASI codec or IMA ADPCM) or cut down to the instruments an
	XMIDI file uses; whole wave files are compressed with an ASI codec or
	decompressed into PCM.

	Each tool reports its progress to an optional callback, which can
	cancel it, and (for the ASI tools) set the codec's preferences.
=============================================================================*/

#include "mssint.h"

// The memory files of mssutil.c.
typedef struct MEMDUMP_ MEMDUMP;

MEMDUMP* MEM_open( void );
S32 MEM_close( MEMDUMP* m, void** data, U32* size );
U32 MEM_write( MEMDUMP* m, void const* src, U32 bytes );
U32 MEM_puts( MEMDUMP* m, const char* text );
U32 MEM_seek( MEMDUMP* m, U32 pos );
U32 MEM_size( MEMDUMP* m );

extern S32 mem_file_pos;
extern U8* mem_file_data;
extern S32 mem_file_size;
U32 AILCALLBACK mem_file_read( U32 file_handle, void* buffer, S32 bytes, S32 offset );

typedef char* (AILCALL *ASI_ERROR)( void );

U32 AILCALL MSS_swap32( U32 value );
S32 AILCALL MSS_message_size( S32 status );

// The progress callback of the lengthy operations.
typedef S32 (AILCALLBACK *AILLENGTHYCB)( U32 state, U32 user );

#define AIL_LENGTHY_INIT			0
#define AIL_LENGTHY_SET_PREFERENCE	1
#define AIL_LENGTHY_UPDATE			2
#define AIL_LENGTHY_DONE			3

// Waves with at least this many sample frames get the ASI codec, not ADPCM.
#define DLS_ADPCM_TO_ASI_THRESHOLD	39

#define FOURCC_RIFF		0x46464952		// "RIFF"
#define FOURCC_LIST		0x5453494C		// "LIST"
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
#define FOURCC_WLNK		0x6B6E6C77		// "wlnk"
#define FOURCC_FMT		0x20746D66		// "fmt "
#define FOURCC_DATA		0x61746164		// "data"
#define FOURCC_PCM		0x206D6370		// "pcm "

// The "insh" chunk of a DLS instrument: its region count and its bank and
// patch numbers.
typedef struct
{
	U32		ulBank;
	U32		ulInstrument;
} MIDILOCALE;

typedef struct
{
	U32			cRegions;
	MIDILOCALE	Locale;
} INSTHEADER;

// What the XMIDI files play: the notes of each patch, and the banks
// selected (MSB, LSB) when a note starts.
typedef struct
{
	U8		keys[128][128];
	U8		banks[128][128];
} NOTEMAP;

// The chunk after a RIFF chunk.
#define NEXT_CHUNK( c )		( (U32*)( (U8*)(c) + ( (c)[1] & 1 ) + (c)[1] + 8 ) )

// The header of a compressed wave file: the format chunk carries the name
// of the codec's file type.
#pragma pack( push, 1 )

typedef struct
{
	U32		riff;
	U32		riff_size;
	U32		wave;
	U32		fmt;
	U32		fmt_size;
	S16		format_tag;
	S16		channels;
	S32		rate;
	S32		average_rate;
	S16		block_align;
	S16		bits;
	S16		extra_size;
	char	extra[4];
	U32		fact;
	U32		fact_size;
	U32		samples;
	U32		data;
	U32		data_size;
} ASIWAVE;

// A "fmt " chunk of a DLS wave.
typedef struct
{
	U32		id;
	U32		size;
	S16		format_tag;
	S16		channels;
	S32		rate;
	S32		average_rate;
	S16		block_align;
	S16		bits;
	U8		extra[24];
} FMTCHUNK;

// The header of a PCM wave file.
typedef struct
{
	U32		riff;
	U32		riff_size;
	U32		wave;
	U32		fmt;
	U32		fmt_size;
	U16		format_tag;
	U16		channels;
	U32		rate;
	U32		average_rate;
	U16		block_align;
	U16		bits;
	U32		data;
	U32		data_size;
} PCMWAVE;

#pragma pack( pop )

// The codec the ASI tools use, its stream and how to set its preferences.
// GLOBAL: MSS32 0x21152b8c
static HPROVIDER ASI;

// GLOBAL: MSS32 0x21152b90
static ASI_STREAM_SET_PREFERENCE ASI_set_preference;

// GLOBAL: MSS32 0x21152b94
static HASISTREAM stream;

// Sets a preference of the stream being compressed, by name: the progress
// callback is given this when the codec is ready for its settings.
// FUNCTION: MSS32 0x21130530
static S32 AILCALLBACK set_stream_preference( char const* name, U32 value )
{
	U32 token;

	if( RIB_request_interface_entry( ASI, "ASI stream", RIB_PREFERENCE, name, &token ) )
		return 0;

	ASI_set_preference( stream, token, &value );

	return 1;
}

// Compresses PCM data with the chosen codec.
// FUNCTION: MSS32 0x21130580
static S32 AILCALL compress_wave( const AILSOUNDINFO* info, void** out, U32* out_size, AILLENGTHYCB callback )
{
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
	U8* buffer;
	U8* dest;
	S32 total;
	S32 n;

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

	// The codec reads the PCM data as a file in memory.
	mem_file_data = (U8*)info->data_ptr;
	mem_file_size = info->data_len;
	mem_file_pos = 0;

	stream = open( 0, (AILASIFETCHCB)mem_file_read, mem_file_size );
	if( !stream )
	{
		AIL_set_error( error() );
		return 0;
	}

	set_preference( stream, RAW_RATE, &info->rate );
	set_preference( stream, RAW_BITS, &info->bits );
	set_preference( stream, RAW_CHANNELS, &info->channels );

	if( callback && !callback( AIL_LENGTHY_SET_PREFERENCE, (U32)set_stream_preference ) )
	{
		close( stream );
		stream = 0;
		AIL_set_error( "Compression cancelled." );
		return 0;
	}

	// The compressed data is assumed to be no larger than the PCM.
	buffer = (U8*)AIL_mem_alloc_lock( mem_file_size + 0x10000 );
	if( !buffer )
	{
		close( stream );
		return 0;
	}

	total = 0;
	dest = buffer;

	while( ( n = process( stream, dest, 1024 ) ) != 0 )
	{
		dest += n;
		total += n;
	}

	if( out_size )
		*out_size = total;

	if( out )
		*out = buffer;

	close( stream );

	return 1;
}

// FUNCTION: MSS32 0x21130aa0
S32 AILCALL AIL_merge_DLS_with_XMI( void const* xmi, void const* dls, void** mss, U32* mss_size )
{
	U8 const* x;
	U32 const* d;
	U32 len;
	U32 total;
	U32 size;
	MEMDUMP* m;

	d = (U32 const*)dls;

	if( !xmi || !d )
		return 0;

	if( AIL_strnicmp( (char const*)xmi, "FORM", 4 ) || AIL_strnicmp( (char const*)xmi + 8, "XDIR", 4 ) )
	{
		AIL_set_error( "Not an XMI file." );
		return 0;
	}

	if( d[2] != FOURCC_DLS && d[2] != FOURCC_MLS )
	{
		AIL_set_error( "Not a DLS file." );
		return 0;
	}

	// Everything up to and including the sequences' CAT.
	x = (U8 const*)xmi;
	total = 0;
	len = 0;

	do
	{
		x += len;
		len = MSS_swap32( *(U32*)( x + 4 ) ) + 8;
		total += len;
	}
	while( AIL_strnicmp( (char const*)x, "CAT ", 4 ) );

	m = MEM_open();
	MEM_write( m, xmi, total );

	MEM_puts( m, "FORM" );
	size = MSS_swap32( d[1] + 8 );
	MEM_write( m, &size, 4 );
	MEM_puts( m, "XDLS" );
	MEM_write( m, d, d[1] + 8 );

	MEM_close( m, mss, mss_size );

	return 1;
}

// A LIST being walked through, and where it ends.
typedef struct
{
	U32*	chunk;
	U32*	end;
} NEST;

// Cuts a chunk out of a RIFF image, shrinking the LISTs around it; returns
// how many bytes went, or 0 when the chunk isn't there.
// FUNCTION: MSS32 0x21130bc0
static S32 remove_chunk( U32* target, U32* riff )
{
	NEST stack[256];
	NEST* top;
	U32* end;
	U32* c;
	U32* next;
	S32 size;

	stack[0].chunk = 0;
	stack[0].end = 0;

	top = stack;
	c = riff;
	end = NEXT_CHUNK( c );

	while( 1 )
	{
		size = ( c[1] & 1 ) + c[1] + 8;
		next = (U32*)( (U8*)c + size );

		if( c == target )
		{
			memcpy( c, next, (U8*)end - (U8*)next );

			while( top != stack )
			{
				top->chunk[1] -= size;
				top--;
			}

			return size;
		}

		if( c[0] == FOURCC_LIST || c[0] == FOURCC_RIFF )
		{
			top++;
			top->chunk = c;
			top->end = next;
			c += 3;
			continue;
		}

		c = next;

		while( c >= top->end )
		{
			if( top == stack )
				break;

			c = top->end;
			top--;

			if( top == stack )
				return 0;
		}
	}
}

// Puts a chunk into a RIFF image before another, growing the LISTs around
// it; returns how many bytes it took, or 0 when the place isn't there.
// FUNCTION: MSS32 0x21130c90
static S32 insert_chunk( U32* target, U32* riff, U32* chunk )
{
	NEST stack[256];
	NEST* top;
	U32* end;
	U32* c;
	U32* next;
	S32 size;

	stack[0].chunk = 0;
	stack[0].end = 0;

	top = stack;
	c = riff;
	end = NEXT_CHUNK( c );

	while( 1 )
	{
		next = NEXT_CHUNK( c );

		if( c == target )
		{
			size = ( chunk[1] & 1 ) + chunk[1] + 8;

			memmove( (U8*)c + size, c, (U8*)end - (U8*)c );
			memcpy( c, chunk, chunk[1] + 8 );

			while( top != stack )
			{
				top->chunk[1] += size;
				top--;
			}

			return size;
		}

		if( c[0] == FOURCC_LIST || c[0] == FOURCC_RIFF )
		{
			top++;
			top->chunk = c;
			top->end = next;
			c += 3;
			continue;
		}

		c = next;

		while( c >= top->end )
		{
			if( top == stack )
				break;

			c = top->end;
			top--;

			if( top == stack )
				return 0;
		}
	}
}

// Puts a chunk in place of another; returns how much the image grew.
// FUNCTION: MSS32 0x21130d90
static S32 replace_chunk( U32* target, U32* riff, U32* chunk )
{
	NEST stack[256];
	NEST* top;
	U32* end;
	U32* c;
	U32* next;
	S32 size;
	S32 delta;
	S32 grown;

	stack[0].chunk = 0;
	stack[0].end = 0;

	top = stack;
	c = riff;
	end = NEXT_CHUNK( c );

	while( 1 )
	{
		size = ( c[1] & 1 ) + c[1] + 8;
		next = (U32*)( (U8*)c + size );

		if( c == target )
		{
			grown = ( chunk[1] & 1 ) + chunk[1] + 8;
			delta = grown - size;

			memmove( (U8*)c + grown, next, (U8*)end - (U8*)next );
			memcpy( c, chunk, chunk[1] + 8 );

			while( top != stack )
			{
				top->chunk[1] += delta;
				top--;
			}

			return delta;
		}

		if( c[0] == FOURCC_LIST || c[0] == FOURCC_RIFF )
		{
			top++;
			top->chunk = c;
			top->end = next;
			c += 3;
			continue;
		}

		c = next;

		while( c >= top->end )
		{
			if( top == stack )
				break;

			c = top->end;
			top--;

			if( top == stack )
				return 0;
		}
	}
}

// FUNCTION: MSS32 0x21130e90
S32 AILCALL AIL_compress_DLS( void const* dls, char const* compression_extension, void** mls, U32* mls_size, AILLENGTHYCB callback )
{
	U32* image;
	U32* end;
	U32* image_end;
	U32* wvpl_end;
	U32* c;
	U32* w;
	U32* s;
	U32* list_end;
	U32* wave_end;
	U32* ptbl;
	U32* cues;
	U32 n_cues;
	U32 i;
	U32 index;
	U32 offset;
	U32 total;
	U32 original;
	U32 done;
	U32* fmt;
	U32* data;
	U32* first;
	U32* f;
	U32* d;
	U32* pcm;
	U32* sub;
	U32* fact;
	U32* new_data;
	U32 out_size;
	ASIWAVE* wav;
	AILSOUNDINFO info;
	FMTCHUNK format;

	if( compression_extension == NULL )
		ASI = 0;
	else
		ASI = RIB_find_file_provider( "ASI codec", "Output file types", compression_extension );

	if( ( (U32*)dls )[2] != FOURCC_DLS )
	{
		AIL_set_error( "Not a DLS file." );
		return 0;
	}

	total = ( (U32*)dls )[1] + 8;
	original = total;

	image = (U32*)AIL_mem_alloc_lock( total );
	if( !image )
		return 0;

	if( callback && !callback( AIL_LENGTHY_INIT, 0 ) )
		goto cancelled;

	memcpy( image, dls, total );

	image[2] = FOURCC_MLS;
	image_end = NEXT_CHUNK( image );

	ptbl = NULL;
	for( c = image + 3; c < image_end; c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_PTBL )
		{
			ptbl = c + 2;
			cues = (U32*)( (U8*)ptbl + ptbl[0] );
			break;
		}
	}

	if( !ptbl )
	{
		AIL_set_error( "No PTBL chunk found." );
		return 0;
	}

	// The waves are about to move: number the pool table's entries by
	// wave instead of offset.
	index = 0;
	c = image + 3;
	n_cues = ptbl[1] & 0xFFFFFF;

	for( ; c < image_end; c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_LIST && c[2] == FOURCC_WVPL )
		{
			wvpl_end = NEXT_CHUNK( c );
			for( w = c + 3; w < wvpl_end; w = NEXT_CHUNK( w ) )
			{
				if( w[0] == FOURCC_LIST && w[2] == FOURCC_wave )
				{
					offset = (U8*)w - (U8*)c - 12;

					for( i = 0; i < n_cues; i++ )
					{
						if( cues[i] == offset )
							cues[i] = index;
					}

					index++;
				}
			}
		}
	}

	// Compress the waves one at a time, each time taking the last one
	// not yet done (one with no "pcm " chunk), until none is left.
	done = 0;

	for( ;; )
	{
		U32* out;

		fmt = NULL;
		data = NULL;
		end = NEXT_CHUNK( image );
		c = image + 3;
		first = NULL;

		for( ; c < end; c = NEXT_CHUNK( c ) )
		{
			if( c[0] == FOURCC_LIST && c[2] == FOURCC_WVPL )
			{
				list_end = NEXT_CHUNK( c );
				for( w = c + 3; w < list_end; w = NEXT_CHUNK( w ) )
				{
					if( w[0] == FOURCC_LIST && w[2] == FOURCC_wave )
					{
						d = NULL;
						f = NULL;
						pcm = NULL;
						wave_end = NEXT_CHUNK( w );

						for( sub = s = w + 3; s < wave_end; s = NEXT_CHUNK( s ) )
						{
							if( s[0] == FOURCC_DATA )
								d = s;
							else if( s[0] == FOURCC_FMT )
								f = s;
							else if( s[0] == FOURCC_PCM )
								pcm = s;
						}

						if( !pcm )
						{
							data = d;
							fmt = f;
							first = sub;
						}
					}
				}
			}
		}

		if( !fmt || !data || !first )
			break;

		// The wave's PCM format is kept in a "pcm " chunk.
		memcpy( &format, fmt, fmt[1] + 8 );
		format.id = *(U32*)"pcm ";

		info.format = WAVE_FORMAT_PCM;
		info.data_ptr = data + 2;
		info.data_len = data[1];
		info.rate = format.rate;
		info.bits = format.bits;
		info.channels = format.channels;
		info.block_size = format.block_align;

		done += 100;

		if( callback )
		{
			F32 percent;

			percent = (F32)done / (F32)n_cues;
			if( percent > 100.0F )
				percent = 100.0F;

			if( !callback( AIL_LENGTHY_UPDATE, *(U32*)&percent ) )
				goto cancelled;
		}

		if( ASI && info.data_len / format.block_align >= (U32)AIL_get_preference( DLS_ADPCM_TO_ASI_THRESHOLD ) )
		{
			// The codec's file type, named in the wave's extra format bytes.
			static char mp3[] = "MP3";

			if( !compress_wave( &info, (void**)&out, &out_size, callback ) )
			{
				AIL_mem_free_lock( (void*)info.data_ptr );
				AIL_mem_free_lock( image );
				return 0;
			}

			// Make a wave file of the codec's output.
			wav = (ASIWAVE*)AIL_mem_alloc_lock( out_size + sizeof(ASIWAVE) + 4 );
			if( !wav )
			{
				AIL_mem_free_lock( image );
				return 0;
			}

			memcpy( wav + 1, out, out_size );
			AIL_mem_free_lock( out );

			wav->riff = *(U32*)"RIFF";
			wav->riff_size = sizeof(ASIWAVE) - 8;
			wav->wave = *(U32*)"WAVE";
			wav->fmt = *(U32*)"fmt ";
			wav->format_tag = 0;
			wav->fmt_size = 22;
			wav->channels = (S16)info.channels;
			wav->rate = info.rate;
			wav->average_rate = ( info.bits / 8 ) * info.channels * info.rate;
			wav->bits = 0;
			wav->block_align = 1;
			wav->extra_size = 4;
			wav->fact = *(U32*)"fact";
			wav->fact_size = 4;
			wav->samples = info.data_len / ( info.bits / 8 ) / info.channels;
			wav->data = *(U32*)"data";
			wav->data_size = out_size;
			wav->riff_size = out_size + sizeof(ASIWAVE) - 8;
			strcpy( wav->extra, mp3 );

			out = (U32*)wav;
		}
		else
		{
			if( !AIL_compress_ADPCM( (U32)&info, (U32)&out, 0 ) )
			{
				AIL_mem_free_lock( image );
				return 0;
			}
		}

		// The new wave's chunks go in place of the old ones.
		f = out + 3;
		fact = (U32*)( (U8*)f + f[1] + 8 );
		new_data = (U32*)( (U8*)fact + fact[1] + 8 );

		total += replace_chunk( data, image, new_data );
		total -= remove_chunk( fmt, image );
		total += insert_chunk( first, image, fact );
		total += insert_chunk( first, image, f );
		AIL_mem_free_lock( out );
		total += insert_chunk( first, image, (U32*)&format );
	}

	// Back to offsets in the pool table.
	wave_end = NEXT_CHUNK( image );
	index = 0;
	for( c = image + 3; c < wave_end; c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_LIST && c[2] == FOURCC_WVPL )
		{
			list_end = NEXT_CHUNK( c );
			for( w = c + 3; w < list_end; w = NEXT_CHUNK( w ) )
			{
				if( w[0] == FOURCC_LIST && w[2] == FOURCC_wave )
				{
					offset = (U8*)w - (U8*)c - 12;

					for( i = 0; i < n_cues; i++ )
					{
						if( cues[i] == index )
							cues[i] = offset;
					}

					index++;
				}
			}
		}
	}

	if( mls_size )
		*mls_size = total;

	// The top byte of the cue count holds the compression ratio.
	if( ASI )
		ptbl[1] = ( ( ( total >> 1 ) + original ) / total + 1 ) << 24 | ( ptbl[1] & 0xFFFFFF );

	if( mls )
		*mls = image;
	else
		AIL_mem_free_lock( image );

	if( callback )
		callback( AIL_LENGTHY_DONE, 0 );

	return 1;

cancelled:
	AIL_mem_free_lock( image );
	AIL_set_error( "Compression cancelled." );
	return 0;
}

// Cuts a DLS collection down to what one or more XMIDI files play: the
// instruments of the patches and banks the sequences select, each kept
// only if one of its regions covers a note that is played, and the waves
// those regions use.
// The MIDI events, meta events and controllers an XMI scan cares about.
enum
{
	MIDI_NOTE_OFF			= 0x80,
	MIDI_NOTE_ON			= 0x90,
	MIDI_POLY_PRESSURE		= 0xA0,
	MIDI_CONTROL_CHANGE		= 0xB0,
	MIDI_PROGRAM_CHANGE		= 0xC0,
	MIDI_CHANNEL_PRESSURE	= 0xD0,
	MIDI_PITCH_BEND			= 0xE0,
	MIDI_SYSEX				= 0xF0,
	MIDI_SYSEX_ESCAPE		= 0xF7,
	MIDI_META				= 0xFF,

	META_END_OF_TRACK		= 0x2F,

	CTRL_BANK_SELECT_MSB	= 0,
	CTRL_MODULATION			= 1,
	CTRL_DATA_ENTRY_MSB		= 6,
	CTRL_VOLUME				= 7,
	CTRL_PAN				= 10,
	CTRL_EXPRESSION			= 11,
	CTRL_BANK_SELECT_LSB	= 32,
	CTRL_SUSTAIN			= 64,
	CTRL_RPN_LSB			= 100,
	CTRL_RPN_MSB			= 101,
	CTRL_PATCH_BANK_SEL		= 114,

	RPN_COARSE_TUNE			= 2,

	DRUM_CHANNEL			= 9
};

// FUNCTION: MSS32 0x21131620
S32 AILCALL AIL_filter_DLS_with_XMI( void const* xmi, void const* dls, void** dls_out, U32* dls_out_size, S32 flags, AILLENGTHYCB callback )
{
	U32* image;
	U8* notes;
	U8* banks;
	U8* used_waves;
	void const* one;
	void const* const* list;
	S32 count;
	U8* x;
	U8* evnt;
	U8* form_end;
	S32 seq;
	S32 status;
	S32 type;
	S32 ch;
	S32 key;
	S32 len;
	U32* end;
	U32* c;
	U32* ins;
	U32* s;
	U32* lrgn;
	U32* rgn;
	U32* r;
	U32* colh;
	U32* ptbl;
	U32* cues;
	U32 n_cues;
	U32 i;
	U32 k;
	U32 offset;
	U32 size;
	U32 n;
	S32 drum;
	S32 remove;
	S32 used;
	INSTHEADER header;
	U32 patch[16];
	U8 drum_keys[128];
	U8 used_patch[128];
	S32 bank_lsb[128];
	S32 bank_msb[128];
	S32 rpn_lsb[128];
	S32 rpn_msb[128];
	S32 transpose[128];

	if( xmi == NULL || dls == NULL )
		return 0;

	if( ( (U32*)dls )[2] != FOURCC_DLS && ( (U32*)dls )[2] != FOURCC_MLS )
	{
		AIL_set_error( "Not a DLS file." );
		return 0;
	}

	image = (U32*)AIL_mem_alloc_lock( ( (U32*)dls )[1] );
	if( !image )
		return 0;

	memset( patch, 0, sizeof( patch ) );
	memset( used_patch, 0, sizeof( used_patch ) );

	// The notes played by each patch, then the banks selected.
	notes = (U8*)AIL_mem_alloc_lock( 32768 );
	if( !notes )
		goto no_notes;

	memset( notes, 0, 16384 );
	memset( drum_keys, 0, sizeof( drum_keys ) );
	banks = notes + 16384;
	memset( banks, 0, 16384 );
	memset( bank_lsb, 0, sizeof( bank_lsb ) );
	memset( bank_msb, 0, sizeof( bank_msb ) );
	memset( rpn_lsb, 0, sizeof( rpn_lsb ) );
	memset( rpn_msb, 0, sizeof( rpn_msb ) );
	memset( transpose, 0, sizeof( transpose ) );

	if( flags & 1 )
	{
		count = *(S32*)xmi;
		list = (void const* const*)xmi + 1;
	}
	else
	{
		count = 1;
		list = &one;
		one = xmi;
	}

	if( callback && !callback( AIL_LENGTHY_INIT, 0 ) )
		goto cancelled;

	while( count-- )
	{
		x = (U8*)list[count];

		if( AIL_strnicmp( (char*)x, "FORM", 4 ) || AIL_strnicmp( (char*)x + 8, "XDIR", 4 ) )
		{
			AIL_set_error( "Not an XMI file." );
			return 0;
		}

		seq = 0;
		memcpy( image, dls, ( (U32*)dls )[1] );

		for( ; ( evnt = XMI_find_sequence( x, seq ) ) != NULL; seq++ )
		{
			U8* p;

			form_end = evnt + MSS_swap32( ( (U32*)evnt )[1] ) + 8;

			for( evnt += 12; evnt < form_end; evnt += MSS_swap32( ( (U32*)evnt )[1] ) + 8 )
			{
				if( AIL_strnicmp( (char*)evnt, "EVNT", 4 ) )
					continue;

				p = evnt + 8;

				while( 1 )
				{
					status = *p;

					if( status < MIDI_NOTE_OFF )
					{
						p++;
						continue;
					}

					switch( status )
					{
						case MIDI_SYSEX:
						case MIDI_SYSEX_ESCAPE:
							p++;
							len = XMI_read_VLN( &p );
							p += len;
							break;

						case MIDI_META:
							type = p[1];
							p += 2;
							len = XMI_read_VLN( &p );
							if( type == META_END_OF_TRACK )
								goto next_chunk;
							p += len;
							break;

						default:
							ch = status & 0x0F;
							status &= 0xF0;

							switch( status )
							{
								case MIDI_NOTE_ON:
									key = p[1];

									if( ch == DRUM_CHANNEL )
										drum_keys[key] = 1;
									else
									{
										key += transpose[ch];
										if( key < 0 )
											key = 0;
										else if( key > 127 )
											key = 127;

										notes[patch[ch] * 128 + key] = 1;
									}

									used_patch[patch[ch]] = 1;
									banks[bank_msb[ch] * 128 + bank_lsb[ch]] = 1;
									break;

								case MIDI_CONTROL_CHANGE:
									switch( p[1] )
									{
										case CTRL_BANK_SELECT_MSB:
											bank_msb[ch] = p[2];
											break;

										case CTRL_BANK_SELECT_LSB:
											bank_lsb[ch] = p[2];
											break;

										case CTRL_PATCH_BANK_SEL:
											bank_lsb[ch] = p[2];
											bank_msb[ch] = 0;
											break;

										case CTRL_RPN_LSB:
											rpn_lsb[ch] = p[2];
											break;

										case CTRL_RPN_MSB:
											rpn_msb[ch] = p[2];
											break;

										case CTRL_DATA_ENTRY_MSB:
											if( rpn_lsb[ch] == RPN_COARSE_TUNE && rpn_msb[ch] == 0 )
												transpose[ch] = p[2] - 64;
											break;
									}
									break;

								case MIDI_PROGRAM_CHANGE:
									patch[ch] = p[1];
									break;
							}

							p += MSS_message_size( status );

							if( status == MIDI_NOTE_ON )
								XMI_read_VLN( &p );
							break;
					}
				}

			next_chunk:
				;
			}
		}
	}

	colh = NULL;
	for( c = image + 3, end = NEXT_CHUNK( image ); c < end; c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_COLH )
			colh = c + 2;
	}

	for( c = image + 3; c < end; c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_PTBL )
		{
			ptbl = c + 2;
			cues = (U32*)( (U8*)ptbl + ptbl[0] );
			break;
		}
	}

	n = ptbl[1] & 0xFFFFFF;

	i = 0;
	used_waves = (U8*)AIL_mem_alloc_lock( n );
	if( !used_waves )
	{
		AIL_mem_free_lock( notes );
no_notes:
		AIL_mem_free_lock( image );
		return 0;
	}

	memset( used_waves, 0, n );

	// Drop the instruments nothing plays; mark the waves of the rest.
	for( c = image + 3; c < NEXT_CHUNK( image ); c = NEXT_CHUNK( c ) )
	{
		if( c[0] != FOURCC_LIST || c[2] != FOURCC_LINS )
			continue;

		for( ins = c + 3; ins < NEXT_CHUNK( c ); )
		{
			if( ins[0] == FOURCC_LIST && ins[2] == FOURCC_INS )
			{
				remove = 0;
				drum = 0;
				i++;

				if( callback )
				{
					F32 percent;

					percent = (F32)( i * 50 ) / (F32)n;
					if( percent > 50.0F )
						percent = 50.0F;

					if( !callback( AIL_LENGTHY_UPDATE, *(U32*)&percent ) )
						goto cancelled;
				}

				for( s = ins + 3; s < NEXT_CHUNK( ins ); s = NEXT_CHUNK( s ) )
				{
					if( s[0] == FOURCC_INSH )
					{
						header = *(INSTHEADER*)( s + 2 );

						drum = 0;
						if( header.Locale.ulBank & 0x80000000 )
							drum = 1;

						if( !used_patch[header.Locale.ulInstrument] )
							remove = 1;

						if( !banks[header.Locale.ulBank & 0x3FFF] )
							remove = 1;
					}
				}

				if( remove )
				{
					remove_chunk( ins, image );
					if( colh )
						--*colh;
					continue;
				}

				for( lrgn = ins + 3; lrgn < NEXT_CHUNK( ins ); lrgn = NEXT_CHUNK( lrgn ) )
				{
					if( lrgn[0] != FOURCC_LIST || lrgn[2] != FOURCC_LRGN )
						continue;

					for( rgn = lrgn + 3; rgn < NEXT_CHUNK( lrgn ); rgn = NEXT_CHUNK( rgn ) )
					{
						if( rgn[0] != FOURCC_LIST || rgn[2] != FOURCC_RGN )
							continue;

						used = 0;

						for( r = rgn + 3; r < NEXT_CHUNK( rgn ); r = NEXT_CHUNK( r ) )
						{
							if( r[0] == FOURCC_RGNH )
							{
								for( key = ( (U16*)r )[4]; key <= ( (U16*)r )[5]; key++ )
								{
									if( drum )
									{
										if( drum_keys[key] )
										{
											used = 1;
											break;
										}
									}
									else if( notes[header.Locale.ulInstrument * 128 + key] )
									{
										used = 1;
										break;
									}
								}
							}
						}

						if( used )
						{
							for( r = rgn + 3; r < NEXT_CHUNK( rgn ); r = NEXT_CHUNK( r ) )
							{
								if( r[0] == FOURCC_WLNK )
									used_waves[r[4]] = 1;
							}
						}
					}
				}

			}

			ins = NEXT_CHUNK( ins );
		}
	}

	// Forget the unused waves, then take them out.
	for( c = image + 3; c < NEXT_CHUNK( image ); c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_PTBL )
		{
			ptbl = c + 2;
			cues = (U32*)( (U8*)ptbl + ptbl[0] );
			break;
		}
	}

	n_cues = ptbl[1] & 0xFFFFFF;

	for( k = 0; k < n_cues; k++ )
	{
		if( !used_waves[k] )
			cues[k] = 0;
	}

	i = 0;
	for( c = image + 3; c < NEXT_CHUNK( image ); c = NEXT_CHUNK( c ) )
	{
		if( c[0] == FOURCC_LIST && c[2] == FOURCC_WVPL )
		{
			for( s = c + 3; s < NEXT_CHUNK( c ); )
			{
				if( s[0] == FOURCC_LIST && s[2] == FOURCC_wave )
				{
					offset = (U8*)s - (U8*)c - 12;

					for( k = 0; k < n_cues; k++ )
					{
						if( cues[k] == offset )
							break;
					}

					i++;

					if( callback )
					{
						F32 percent;

						percent = (F32)( i * 50 ) / (F32)n_cues + 50.0F;
						if( percent > 100.0F )
							percent = 100.0F;

						if( !callback( AIL_LENGTHY_UPDATE, *(U32*)&percent ) )
							goto cancelled;
					}

					// No pool table entry is left for this wave.
					if( k == n_cues )
					{
						size = remove_chunk( s, image );

						for( k = 0; k < n_cues; k++ )
						{
							if( used_waves[k] && cues[k] > offset )
								cues[k] -= size;
						}

						continue;
					}
				}

				s = NEXT_CHUNK( s );
			}
		}
	}

	AIL_mem_free_lock( notes );
	AIL_mem_free_lock( used_waves );

	if( dls_out_size )
		*dls_out_size = image[1];

	if( dls_out )
		*dls_out = image;
	else
		AIL_mem_free_lock( image );

	if( callback )
		callback( AIL_LENGTHY_DONE, 0 );

	return 1;

cancelled:
	AIL_mem_free_lock( image );
	AIL_set_error( "Filtering cancelled." );
	return 0;
}

// Compresses a sound with the ASI codec of a file type. IMA ADPCM data is
// decoded to PCM first, and so is data at a rate the codec won't take
// (resampled to the rate it asks for, then the codec is opened again).
// FUNCTION: MSS32 0x211321f0
S32 AILCALL AIL_compress_ASI( AILSOUNDINFO const* info, char const* filename_ext, void** outdata, U32* outsize, AILLENGTHYCB callback )
{
	ASI_ERROR error;
	ASI_STREAM_OPEN open;
	ASI_STREAM_PROCESS process;
	ASI_STREAM_SEEK seek;
	ASI_STREAM_CLOSE close;
	ASI_STREAM_ATTRIBUTE attribute;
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
	MEMDUMP* m;
	void* decoded;
	U32 rate;
	U32 format;
	S32 size;
	S32 len;
	S32 n;
	S32 cancel;
	AILMIXINFO mix;
	U8 buffer[1024];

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
		{ RIB_FUNCTION, "ASI_stream_set_preference", (U32)&ASI_set_preference, 0 },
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

	if( filename_ext == NULL )
		ASI = 0;
	else
		ASI = RIB_find_file_provider( "ASI codec", "Output file types", filename_ext );

	if( ASI == 0 )
	{
		AIL_set_error( "No codec found for requested output type." );
		return 0;
	}

	if( callback && !callback( AIL_LENGTHY_INIT, 0 ) )
		goto cancelled;

	RIB_request_interface( ASI, "ASI codec", 1, ASICODEC );
	RIB_request_interface( ASI, "ASI stream", 24, ASISTR );

	// The codec reads the sound data as a file in memory.
	mem_file_data = (U8*)info->data_ptr;
	mem_file_size = info->data_len;
	rate = info->rate;
	decoded = NULL;

	if( info->format == WAVE_FORMAT_IMA_ADPCM )
		goto decode;

again:
	mem_file_pos = 0;

	stream = open( 0, (AILASIFETCHCB)mem_file_read, mem_file_size );
	if( !stream )
	{
		AIL_set_error( error() );
		goto failed;
	}

	ASI_set_preference( stream, RAW_RATE, &rate );
	ASI_set_preference( stream, RAW_BITS, &info->bits );
	ASI_set_preference( stream, RAW_CHANNELS, &info->channels );

	if( callback && !callback( AIL_LENGTHY_SET_PREFERENCE, (U32)set_stream_preference ) )
	{
		close( stream );
		stream = 0;
		if( decoded )
			AIL_mem_free_lock( decoded );
		goto cancelled;
	}

	m = MEM_open();
	if( !m )
	{
		close( stream );
		stream = 0;

	failed:
		if( decoded )
			AIL_mem_free_lock( decoded );
		return 0;
	}

	n = process( stream, buffer, sizeof( buffer ) );

	// The codec wants another rate: resample to it and start again.
	if( attribute( stream, OUTPUT_SAMPLE_RATE ) != rate )
	{
		rate = attribute( stream, OUTPUT_SAMPLE_RATE );
		close( stream );
		stream = 0;
		MEM_close( m, NULL, NULL );

		if( decoded )
			AIL_mem_free_lock( decoded );

	decode:
		mix.Info = *info;

		format = ( info->bits == 16 ? DIG_F_16BITS_MASK : 0 ) | ( info->channels == 2 ? DIG_F_STEREO_MASK : 0 );

		size = AIL_size_processed_digital_audio( rate, format, 1, &mix );

		decoded = AIL_mem_alloc_lock( size );
		if( !decoded )
			return 0;

		len = AIL_process_digital_audio( decoded, size, rate, format, 1, &mix );
		if( !len )
		{
			AIL_mem_free_lock( decoded );
			return 0;
		}

		mem_file_data = (U8*)decoded;
		mem_file_size = len;
		goto again;
	}

	cancel = 0;

	while( n && !cancel )
	{
		if( callback && !callback( AIL_LENGTHY_UPDATE, attribute( stream, PERCENT_DONE ) ) )
			cancel = 1;

		MEM_write( m, buffer, n );
		n = process( stream, buffer, sizeof( buffer ) );
	}

	MEM_close( m, outdata, outsize );
	close( stream );
	stream = 0;

	if( decoded )
		AIL_mem_free_lock( decoded );

	if( ( callback && !callback( AIL_LENGTHY_DONE, 0 ) ) || cancel )
	{
	cancelled:
		AIL_set_error( "Compression cancelled." );
		return 0;
	}

	return 1;
}

// Decompresses a sound file with the ASI codec of its file type, into a
// PCM wave file.
// FUNCTION: MSS32 0x21132940
S32 AILCALL AIL_decompress_ASI( void const* indata, U32 insize, char const* filename_ext, void** pcm_data, U32* pcm_size, AILLENGTHYCB callback )
{
	ASI_ERROR error;
	ASI_STREAM_OPEN open;
	ASI_STREAM_PROCESS process;
	ASI_STREAM_SEEK seek;
	ASI_STREAM_CLOSE close;
	ASI_STREAM_ATTRIBUTE attribute;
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
	MEMDUMP* m;
	S32 n;
	S32 cancel;
	PCMWAVE header;
	U8 buffer[1024];

	if( indata == NULL || insize == 0 )
		return 0;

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
			{ RIB_FUNCTION, "ASI_stream_set_preference", (U32)&ASI_set_preference, 0 },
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

		if( filename_ext == NULL )
			ASI = 0;
		else
			ASI = RIB_find_file_provider( "ASI codec", "Input file types", filename_ext );

		if( ASI == 0 )
		{
			AIL_set_error( "No codec found for requested input type." );
			return 0;
		}

		if( callback && !callback( AIL_LENGTHY_INIT, 0 ) )
			goto cancelled;

		RIB_request_interface( ASI, "ASI codec", 1, ASICODEC );
		RIB_request_interface( ASI, "ASI stream", 24, ASISTR );
	}

	// The codec reads the file from memory.
	mem_file_data = (U8*)indata;
	mem_file_size = insize;
	mem_file_pos = 0;

	stream = open( 0, (AILASIFETCHCB)mem_file_read, insize );
	if( !stream )
	{
		AIL_set_error( error() );
		return 0;
	}

	if( callback && !callback( AIL_LENGTHY_SET_PREFERENCE, (U32)set_stream_preference ) )
	{
		close( stream );
		stream = 0;
		goto cancelled;
	}

	m = MEM_open();
	if( !m )
	{
		close( stream );
		stream = 0;
		return 0;
	}

	// Room for the header, filled in once the sizes are known.
	MEM_write( m, &header, sizeof( header ) );

	cancel = 0;

	n = process( stream, buffer, sizeof( buffer ) );

	while( n && !cancel )
	{
		if( callback && !callback( AIL_LENGTHY_UPDATE, attribute( stream, PERCENT_DONE ) ) )
			cancel = 1;

		MEM_write( m, buffer, n );
		n = process( stream, buffer, sizeof( buffer ) );
	}

	header.riff = *(U32*)"RIFF";
	header.riff_size = MEM_size( m ) - 8;
	header.wave = *(U32*)"WAVE";
	header.fmt = *(U32*)"fmt ";
	header.fmt_size = 16;
	header.format_tag = WAVE_FORMAT_PCM;
	header.channels = (U16)attribute( stream, OUTPUT_CHANNELS );
	header.rate = attribute( stream, OUTPUT_SAMPLE_RATE );
	header.block_align = (U16)( header.channels * 16U / 8 );
	header.average_rate = header.channels * header.rate * 16 / 8;
	header.bits = 16;
	header.data = *(U32*)"data";
	header.data_size = MEM_size( m ) - sizeof( header );

	MEM_seek( m, 0 );
	MEM_write( m, &header, sizeof( header ) );
	MEM_close( m, pcm_data, pcm_size );

	close( stream );
	stream = 0;

	if( callback )
		callback( AIL_LENGTHY_DONE, 0 );

	if( cancel )
	{
	cancelled:
		AIL_set_error( "Decompression cancelled." );
		return 0;
	}

	return 1;
}
