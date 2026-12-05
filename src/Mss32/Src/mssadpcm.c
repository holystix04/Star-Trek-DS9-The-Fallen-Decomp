/*=============================================================================
	mssadpcm.c: IMA ADPCM compression and decompression of .WAV images.

	Compression writes an IMA ADPCM .WAV file from 8- or 16-bit PCM, one
	block at a time; decompression runs the mixer's ADPCM decoders over a
	whole file into a 16-bit PCM .WAV file.
=============================================================================*/

#include "mssint.h"

// The header of the IMA ADPCM files written here.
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
	U32		average_data_rate;
	U16		alignment;
	U16		bits;
	U16		extra;
	U16		samples_per_block;
	U32		fact;
	U32		fact_size;
	U32		samples;
	U32		data;
	U32		data_size;
} IMAWAV;

// The header of the PCM files written here.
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
	U32		average_data_rate;
	U16		alignment;
	U16		bits;
	U32		data;
	U32		data_size;
} PCMWAV;

// How far the step size moves after each code.
// GLOBAL: MSS32 0x2113e750
static const S16 index_table[16] =
{
	-1, -1, -1, -1, 2, 4, 6, 8,
	-1, -1, -1, -1, 2, 4, 6, 8
};

// The step sizes.
// GLOBAL: MSS32 0x2113e770
static const S16 step_table[89] =
{
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
	19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
	50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
	130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
	337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
	876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
	2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
	5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
	15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

// Unsigned 8-bit samples to signed 16-bit ones.
// FUNCTION: MSS32 0x2112ada0
static S16* expand_8( S16* dest, const U8* src, U32 count )
{
	S16* d = dest;

	while( count )
	{
		*d++ = (S16)( ( *src++ ^ 0x80 ) << 8 );
		count--;
	}

	return dest;
}

// Encodes one block from 16-bit samples: a header word per channel (the
// first sample and the step index), then eight codes to a word, the
// channels' words in turn. Returns the bytes written.
// FUNCTION: MSS32 0x2112add0
static S32 encode_block( U32* dest, const S16* src, S32 bytes, S32 channels, S32* index_left, S32* index_right )
{
	S32 samples;
	S32 n;
	S32 i;
	S32 shift;
	S32 sample;
	S32 step;
	S32 diff;
	S32 code;
	U32 word;
	U32* out;
	S32 pred_left, index_left_v;
	S32 pred_right, index_right_v;

	pred_left = src[0];
	samples = bytes / ( channels * 2 );

	index_left_v = *index_left;
	dest[0] = ( index_left_v << 16 ) | (U16)pred_left;

	if( channels > 1 )
	{
		pred_right = src[1];
		index_right_v = *index_right;
		dest[1] = ( index_right_v << 16 ) | (U16)pred_right;
	}

	src += channels;
	out = dest + channels;

	// The first sample went in the header.
	n = ( samples + 6 ) & ~7;

	for( i = 0; i < n; i += 8 )
	{
		word = 0;

		for( shift = 0; shift < 32; shift += 4 )
		{
			sample = *src;
			src += channels;

			step = step_table[index_left_v];
			diff = sample - pred_left;
			code = 0;

			if( diff < 0 )
			{
				code = 8;
				diff = -diff;
			}

			if( diff >= step )
			{
				code |= 4;
				diff -= step;
			}
			step >>= 1;

			if( diff >= step )
			{
				code |= 2;
				diff -= step;
			}
			step >>= 1;

			if( diff >= step )
			{
				code |= 1;
				diff -= step;
			}

			// The decoder's value, which the next difference is taken from.
			if( code & 8 )
				pred_left = diff - ( step >> 1 ) + sample;
			else
				pred_left = ( step >> 1 ) - diff + sample;

			if( pred_left > 32767 )
				pred_left = 32767;
			else if( pred_left < -32768 )
				pred_left = -32768;

			index_left_v += index_table[code];
			if( index_left_v < 0 )
				index_left_v = 0;
			else if( index_left_v > 88 )
				index_left_v = 88;

			word |= code << shift;
		}

		*out++ = word;

		if( channels > 1 )
		{
			// Back to the right channel's first sample of the group.
			src -= 15;

			word = 0;

			for( shift = 0; shift < 32; shift += 4 )
			{
				sample = *src;
				src += channels;

				step = step_table[index_right_v];
				diff = sample - pred_right;
				code = 0;

				if( diff < 0 )
				{
					code = 8;
					diff = -diff;
				}

				if( diff >= step )
				{
					code |= 4;
					diff -= step;
				}
				step >>= 1;

				if( diff >= step )
				{
					code |= 2;
					diff -= step;
				}
				step >>= 1;

				if( diff >= step )
				{
					code |= 1;
					diff -= step;
				}

				if( code & 8 )
					pred_right = diff - ( step >> 1 ) + sample;
				else
					pred_right = ( step >> 1 ) - diff + sample;

				if( pred_right > 32767 )
					pred_right = 32767;
				else if( pred_right < -32768 )
					pred_right = -32768;

				index_right_v += index_table[code];
				if( index_right_v < 0 )
					index_right_v = 0;
				else if( index_right_v > 88 )
					index_right_v = 88;

				word |= code << shift;
			}

			src -= 1;

			*out++ = word;
		}
	}

	*index_left = index_left_v;
	if( channels > 1 )
		*index_right = index_right_v;

	return ( n / 2 + 4 ) * channels;
}

// FUNCTION: MSS32 0x2112aa90
S32 AILCALL AIL_API_compress_ADPCM( const AILSOUNDINFO* info, void** outdata, U32* outsize )
{
	IMAWAV* wav;
	U8* out;
	S16* temp;
	const U8* src;
	S32 shift;
	S32 block_size;
	S32 samples_per_block;
	U32 bytes_per_block;
	U32 size;
	U32 left;
	U32 n;
	S32 index_left;
	S32 index_right;

	if( !info && info->data_ptr )
		return 0;

	if( info->format != WAVE_FORMAT_PCM )
	{
		AIL_set_error( "Data is already compressed." );
		return 0;
	}

	if( ( info->bits != 8 && info->bits != 16 ) || ( info->channels != 1 && info->channels != 2 ) )
	{
		AIL_set_error( "Unsupported PCM data format." );
		return 0;
	}

	// Blocks of 256 bytes a channel at 11 kHz, longer at higher rates.
	shift = info->channels / 2;

	block_size = 256 << shift;
	if( info->rate > 11025 )
		block_size = ( info->rate / 11025 ) * block_size;

	samples_per_block = ( ( block_size - ( 4 << shift ) ) * 8 ) / ( 4 << shift ) + 1;

	left = info->data_len;
	bytes_per_block = info->channels * samples_per_block * 2;

	size = ( ( left + samples_per_block ) / samples_per_block ) * block_size + 1024;

	wav = (IMAWAV*)AIL_mem_alloc_lock( size + bytes_per_block + 256 + sizeof(IMAWAV) );
	if( !wav )
		return 0;

	out = (U8*)( wav + 1 );
	temp = (S16*)( out + size + sizeof(IMAWAV) );

	wav->riff = *(U32*)"RIFF";
	wav->riff_size = 0x34;
	wav->wave = *(U32*)"WAVE";
	wav->fmt = *(U32*)"fmt ";
	wav->fmt_size = 20;
	wav->format_tag = WAVE_FORMAT_IMA_ADPCM;
	wav->channels = (U16)info->channels;
	wav->rate = info->rate;
	wav->average_data_rate = ( block_size * info->rate ) / samples_per_block;
	wav->alignment = (U16)block_size;
	wav->bits = 4;
	wav->extra = 2;
	wav->samples_per_block = (U16)samples_per_block;
	wav->fact = *(U32*)"fact";
	wav->fact_size = 4;
	wav->samples = ( left / ( info->bits / 8 ) ) / info->channels;
	wav->data = *(U32*)"data";

	src = (const U8*)info->data_ptr;
	index_right = 0;
	index_left = 0;

	while( left )
	{
		n = bytes_per_block / ( 16 / info->bits );

		if( n > left )
		{
			// The last block: what is left, padded with silence.
			memset( temp, 0, bytes_per_block );

			n = left;

			if( info->bits == 16 )
				memcpy( temp, src, n );
			else
				expand_8( temp, src, n );

			out += encode_block( (U32*)out, temp, ( 16 / info->bits ) * n, info->channels, &index_left, &index_right );
		}
		else
		{
			out += encode_block( (U32*)out, ( info->bits == 8 ) ? expand_8( temp, src, n ) : (const S16*)src, ( 16 / info->bits ) * n, info->channels, &index_left, &index_right );
		}

		src += n;
		left -= n;
	}

	wav->data_size = ( out - (U8*)wav ) - sizeof(IMAWAV);
	wav->riff_size += wav->data_size;

	if( outsize )
		*outsize = out - (U8*)wav;

	if( outdata )
	{
		*outdata = wav;
		return 1;
	}

	AIL_mem_free_lock( wav );
	return 1;
}

// FUNCTION: MSS32 0x2112b070
S32 AILCALL AIL_API_decompress_ADPCM( const AILSOUNDINFO* info, void** outdata, U32* outsize )
{
	PCMWAV* wav;
	U32 size;
	void* dest;
	const void* src;
	ADPCMDATA adpcm;

	if( info && info->data_ptr && info->samples )
	{
		if( info->format == WAVE_FORMAT_IMA_ADPCM && info->bits == 4 )
		{
			size = ( info->samples * info->channels * 16 ) / 8;

			wav = (PCMWAV*)AIL_mem_alloc_lock( size + sizeof(PCMWAV) );
			if( wav )
			{
				wav->riff = *(U32*)"RIFF";
				wav->riff_size = size + sizeof(PCMWAV) - 8;
				wav->wave = *(U32*)"WAVE";
				wav->fmt = *(U32*)"fmt ";
				wav->fmt_size = 16;
				wav->format_tag = WAVE_FORMAT_PCM;
				wav->channels = (U16)info->channels;
				wav->rate = info->rate;
				wav->alignment = (U16)( ( info->channels * 16 ) / 8 );
				wav->average_data_rate = ( info->channels * info->rate * 16 ) / 8;
				wav->bits = 16;
				wav->data = *(U32*)"data";
				wav->data_size = size;

				adpcm.blockleft = 0;
				adpcm.extrasamples = 0;
				adpcm.blocksize = info->block_size;

				dest = wav + 1;
				src = info->data_ptr;

				if( info->channels == 2 )
					DecodeADPCM_STEREO( &dest, &src, size, info->data_len, &adpcm );
				else
					DecodeADPCM_MONO( &dest, &src, size, info->data_len, &adpcm );

				if( outsize )
					*outsize = size + sizeof(PCMWAV);

				if( outdata )
				{
					*outdata = wav;
					return 1;
				}

				AIL_mem_free_lock( wav );
				return 1;
			}
		}
		else
			AIL_set_error( "Data is not IMA compressed." );
	}

	return 0;
}
