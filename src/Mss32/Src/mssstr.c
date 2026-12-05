/*=============================================================================
	mssstr.c: streams.

	A stream plays a file from disk through a sample of its own, double
	buffered: three buffers are read ahead in turn and handed to the
	sample as it asks for them. A short file is read whole into one buffer
	and played as a plain sample instead. Reads happen on a timer, on a
	thread of the stream code's own, and from AIL_service_stream.
=============================================================================*/

#include "mssint.h"

#define STREAM_PROBE	4096	// bytes read to start an ASI decoder
#define DIG_F_USING_ASI	16		// AIL_stream_info: decoded by an ASI provider

static HTIMER	timer = -1;		// the service timer, while streams are open

static U8		probe[STREAM_PROBE];
static HANDLE	thread;			// the service thread
static HANDLE	quit_event;		// tells it to end
static HSTREAM	streams;		// the open streams
static S32		busy;			// a service pass is running
static S32		closing;		// a stream is being closed
static S32		servicing;		// inside AIL_service_stream

void lock_increment( S32* value );
static void stream_unlock( S32* value );
static S32 stream_feed( HSTREAM S );

// Hands every stream's next buffer to its sample. Both the service timer
// and the samples' end-of-buffer callbacks call it.
// FUNCTION: MSS32 0x211227c0
static void AILCALLBACK stream_timer( U32 user )
{
	HSTREAM S = streams;

	__asm lock inc dword ptr [busy]

	if( busy == 1 )
	{
		for( ; S; S = S->next )
		{
			lock_increment( &S->lock );

			if( S->lock == 1 && stream_feed( S ) != -1 )
				stream_feed( S );

			stream_unlock( &S->lock );
		}
	}

	__asm lock dec dword ptr [busy]
}

// FUNCTION: MSS32 0x21122820
static void stream_unlock( S32* value )
{
	__asm
	{
		mov eax, value
		lock dec dword ptr [eax]
	}
}

// Gives the sample the next full buffer, if it has room for one; the
// buffer it was given, or -1.
// FUNCTION: MSS32 0x21122840
static S32 stream_feed( HSTREAM S )
{
	S32 n;
	S32 b;

	n = -1;

	if( ( S->size1 || S->done == 1 ) && S->playcontrol == 1 )
	{
		if( S->preload )
		{
			AIL_set_sample_address( S->samp, S->bufs[0], S->size1 );
			AIL_start_sample( S->samp );
			S->lock = 4;
			S->primed = 1;
		}
		else
		{
			n = AIL_sample_buffer_ready( S->samp );

			if( n != -1 )
			{
				AIL_load_sample_buffer( S->samp, n, S->bufs[S->buf1], S->size1 );

				S->queued += S->size1;
				S->primed = 1;

				if( S->done == 1 && S->size1 == 0 )
				{
					S->done = 2;

					if( S->callback )
						S->docallback = 1;
				}

				// The buffers move up one.
				b = S->buf1;
				S->buf1 = S->buf2;
				S->buf2 = S->buf3;
				if( ++S->buf3 == 3 )
					S->buf3 = 0;

				S->size1 = S->size2;
				S->size2 = S->size3;
				S->size3 = 0;
			}
		}
	}

	if( S->docallback && S->callback )
	{
		if( AIL_sample_status( S->samp ) != SMP_PLAYING )
		{
			S->docallback = 0;
			S->callback( S );
		}
	}

	return n;
}

// The service thread: serves the auto-serviced streams every 50 ms
// until it is told to quit.
// FUNCTION: MSS32 0x21122970
static DWORD WINAPI stream_thread( LPVOID user )
{
	HSTREAM S;

	while( WaitForSingleObject( quit_event, 50 ) == WAIT_TIMEOUT )
	{
		IN_AIL;

		__asm lock inc dword ptr [busy]

		if( busy == 1 )
		{
			for( S = streams; !closing && S; S = S->next )
			{
				if( S->autostreaming == 2 )
					AIL_service_stream( S, 0 );
			}
		}

		__asm lock dec dword ptr [busy]

		OUT_AIL;
	}

	return 0;
}

// Serves the auto-serviced streams; AIL_serve calls it.
// FUNCTION: MSS32 0x21122a40
void stream_background( void )
{
	HSTREAM S;

	for( S = streams; S; S = S->next )
	{
		if( S->autostreaming == 2 )
			AIL_service_stream( S, 0 );
	}
}

static S32 stream_open_file( HSTREAM S, const char* filename );

// FUNCTION: MSS32 0x21122a70
U32 AILCALL AIL_API_open_stream( U32 dig, const char* filename, S32 stream_mem )
{
	HSTREAM S;
	S32 min_size;

	if( !dig || !filename )
		return 0;

	S = (HSTREAM)AIL_mem_alloc_lock( sizeof(_STREAM) );
	if( !S )
	{
		AIL_set_error( "Out of memory." );
		return (U32)S;
	}

	memset( S, 0, sizeof(_STREAM) );

	OUT_AIL;

	// "\\\\" and a number: a file handle the application opened.
	if( !AIL_strnicmp( filename, "\\\\\\\\", 4 ) )
	{
		S->fileh = atoi( filename + 4 );
		S->own_handle = 1;
	}
	else
		S->fileh = (U32)CreateFileA( filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, 0 );

	IN_AIL;

	if( S->fileh == (U32)INVALID_HANDLE_VALUE )
	{
		AIL_set_error( "Unable to open file." );
		goto free_stream;
	}

	S->samp = AIL_allocate_sample_handle( (HDIGDRIVER)dig );
	if( !S->samp )
	{
		AIL_set_error( "Unable to obtain a sample handle." );
		goto close;
	}

	AIL_init_sample( S->samp );

	OUT_AIL;

	if( !stream_open_file( S, filename ) )
	{
		AIL_set_error( "Error getting sound format." );
		goto release;
	}

	IN_AIL;

	min_size = AIL_minimum_sample_buffer_size( (HDIGDRIVER)dig, S->filerate, S->filetype );

	// Each of the three buffers holds a quarter second, or a third of
	// what the caller asked for, in whole pages.
	if( !stream_mem )
	{
		S->bufsize = S->datarate / 4;
		if( S->bufsize < min_size )
			S->bufsize = min_size;

		S->bufsize = ( S->bufsize + 0xFFF ) & ~0xFFF;
	}
	else
		S->bufsize = ( stream_mem / 3 + 0xFFF ) & ~0xFFF;

	if( !S->bufsize )
		S->bufsize = 0x1000;

	if( S->totallen - S->bufsize * 3 < 0x3000 )
	{
		// Short enough to read whole.
		S->bufsize = S->totallen;
		S->primeamount = S->totallen;

		S->bufs[0] = (U8*)AIL_mem_alloc_lock( S->totallen );
		if( !S->bufs[0] )
			goto nomem;

		S->preload = 1;
	}
	else
	{
		S->primeamount = min_size * 2;
		if( S->primeamount < S->bufsize * 2 )
			S->primeamount = S->bufsize * 2;

		S->bufs[0] = (U8*)AIL_mem_alloc_lock( S->bufsize );
		if( !S->bufs[0] )
			goto nomem;

		S->bufs[1] = (U8*)AIL_mem_alloc_lock( S->bufsize );
		if( !S->bufs[1] )
		{
			AIL_mem_free_lock( S->bufs[0] );
			goto nomem;
		}

		S->bufs[2] = (U8*)AIL_mem_alloc_lock( S->bufsize );
		if( !S->bufs[2] )
			goto free_two;
	}

	AIL_register_EOB_callback( S->samp, (AILSAMPLECB)stream_timer );
	AIL_set_sample_user_data( S->samp, 4, (S32)S );

	S->readsize = S->bufsize / 2;
	S->sublen = 0x7FFFFFFF;
	S->substart = 0;
	S->buf2 = 1;
	S->buf3 = 2;
	S->loopsleft = 1;
	S->readatleast = S->primeamount;
	S->autostreaming = 1;

	if( !streams )
	{
		// The first stream starts the timer and the thread.
		streams = S;

		timer = AIL_register_timer( stream_timer );
		if( timer == -1 )
		{
			AIL_set_error( "Out of timer handles." );
			AIL_mem_free_lock( S->bufs[2] );

		free_two:
			AIL_mem_free_lock( S->bufs[0] );
			AIL_mem_free_lock( S->bufs[1] );

		nomem:
			AIL_set_error( "Out of memory." );

		release:
			AIL_release_sample_handle( S->samp );

		close:
			if( !S->own_handle )
				CloseHandle( (HANDLE)S->fileh );

		free_stream:
			AIL_mem_free_lock( S );
			return 0;
		}

		AIL_set_timer_frequency( timer, 16 );
		AIL_start_timer( timer );

		quit_event = CreateEventA( 0, TRUE, FALSE, 0 );
		thread = CreateThread( 0, 0, stream_thread, 0, 0, (DWORD*)&min_size );

		return (U32)S;
	}

	S->next = streams;
	streams = S;
	return (U32)S;
}

static S32 stream_set_format( HSTREAM S, U32 bits, U32 channels );

// Finds the sound data and its format: a .WAV file's header, or an ASI
// decoder's attributes.
// FUNCTION: MSS32 0x21122e20
static S32 stream_open_file( HSTREAM S, const char* filename )
{
	U32 tag;
	DWORD got;
	U32 format;
	S32 next;
	U32 channels;
	S32 rate;
	U32 bits;
	HPROVIDER ASI;
	S32 chans;
	S32 bits_out;

	S->block_oriented = 0;
	S->using_ASI = 0;

	ASI = RIB_find_file_provider( "ASI codec", "Input file types", filename );

	if( ASI )
	{
		S->startpos = SetFilePointer( (HANDLE)S->fileh, 0, 0, FILE_CURRENT );
		S->totallen = SetFilePointer( (HANDLE)S->fileh, 0, 0, FILE_END ) - S->startpos;
		SetFilePointer( (HANDLE)S->fileh, S->startpos, 0, FILE_BEGIN );
	}
	else
	{
		ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		if( tag == 'FFIR' )
		{
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
			if( tag != 'EVAW' )
				return 0;
		}
		else
			return 0;

		// The format chunk.
		ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		while( tag != ' tmf' )
		{
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
			if( got != 4 )
				return 0;

			tag = ( tag + 1 ) & ~1;
			SetFilePointer( (HANDLE)S->fileh, tag, 0, FILE_CURRENT );
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		}

		ReadFile( (HANDLE)S->fileh, &next, 4, &got, 0 );
		next += SetFilePointer( (HANDLE)S->fileh, 0, 0, FILE_CURRENT );

		ReadFile( (HANDLE)S->fileh, &format, 4, &got, 0 );
		channels = format >> 16;
		format &= 0xFFFF;

		ReadFile( (HANDLE)S->fileh, &rate, 4, &got, 0 );
		ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );

		bits = tag >> 16;
		S->blocksize = tag & 0xFFFF;

		if( format != WAVE_FORMAT_PCM )
		{
			if( format == WAVE_FORMAT_IMA_ADPCM )
			{
				if( bits != 4 )
					return 0;
			}
			else if( format != 0x55 )
				return 0;
		}

		// The data chunk.
		SetFilePointer( (HANDLE)S->fileh, next, 0, FILE_BEGIN );
		ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		while( tag != 'atad' )
		{
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
			if( got != 4 )
				return 0;

			tag = ( tag + 1 ) & ~1;
			SetFilePointer( (HANDLE)S->fileh, tag, 0, FILE_CURRENT );
			ReadFile( (HANDLE)S->fileh, &tag, 4, &got, 0 );
		}

		ReadFile( (HANDLE)S->fileh, &S->totallen, 4, &got, 0 );
		S->startpos = SetFilePointer( (HANDLE)S->fileh, 0, 0, FILE_CURRENT );

		S->filerate = rate;
		S->datarate = ( bits * rate * channels ) >> 3;

		if( bits != 8 && bits != 16 )
			S->block_oriented = 1;

		if( format == 0x55 )
		{
			// MPEG audio in a .WAV file.
			ASI = RIB_find_file_provider( "ASI codec", "Input file types", ".mp3" );
			if( !ASI )
				return 0;
		}
		else
			return stream_set_format( S, bits, channels );
	}

	// Let the decoder look at the start of the data.
	ReadFile( (HANDLE)S->fileh, probe, STREAM_PROBE, &got, 0 );
	if( !got )
		return 0;

	SetFilePointer( (HANDLE)S->fileh, S->startpos, 0, FILE_BEGIN );

	AIL_set_sample_address( S->samp, probe, got );
	AIL_set_sample_processor( S->samp, DP_ASI_DECODER, ASI );

	S->ASI = &S->samp->pipeline[DP_ASI_DECODER].TYPE.ASI;

	if( !S->ASI->stream )
		return 0;

	S->blocksize = S->ASI->attribute( S->ASI->stream, S->ASI->MIN_INPUT_BLOCK_SIZE );

	SetFilePointer( (HANDLE)S->fileh, S->startpos, 0, FILE_BEGIN );

	S->filerate = S->ASI->attribute( S->ASI->stream, S->ASI->OUTPUT_SAMPLE_RATE );
	S->datarate = S->ASI->attribute( S->ASI->stream, S->ASI->INPUT_BIT_RATE ) / 8;
	chans = S->ASI->attribute( S->ASI->stream, S->ASI->OUTPUT_CHANNELS );
	bits_out = S->ASI->attribute( S->ASI->stream, S->ASI->OUTPUT_BITS );

	if( !S->datarate || !chans )
		return 0;

	if( bits_out == 16 )
	{
		S->fileflags = 1;
		S->filetype = DIG_F_16BITS_MASK;
	}
	else if( bits_out == 8 )
	{
		S->fileflags = 0;
		S->filetype = 0;
	}

	if( chans == 2 )
		S->filetype |= DIG_F_STEREO_MASK;

	S->padding = S->totallen % S->blocksize;
	if( S->padding )
		S->padding = S->blocksize - S->padding;

	S->padded = -1;
	S->using_ASI = 1;
	S->block_oriented = 1;

	return 1;
}

// Sets the sample's format from a .WAV file's.
// FUNCTION: MSS32 0x21123270
static S32 stream_set_format( HSTREAM S, U32 bits, U32 channels )
{
	if( bits == 4 )
	{
		S->totallen &= ~( channels * 4 - 1 );
		S->fileflags = 1;
		S->filetype = DIG_F_ADPCM_MASK | DIG_F_16BITS_MASK;
	}
	else
	{
		S->totallen &= ~( ( ( bits * channels ) >> 3 ) - 1 );

		if( bits == 16 )
		{
			S->fileflags = 1;
			S->filetype = DIG_F_16BITS_MASK;
		}
		else if( bits == 8 )
		{
			S->fileflags = 0;
			S->filetype = 0;
		}
		else
			return 0;
	}

	if( channels == 2 )
		S->filetype |= DIG_F_STEREO_MASK;

	if( S->filetype & DIG_F_ADPCM_MASK )
	{
		S->padding = S->totallen % S->blocksize;
		if( S->padding )
			S->padding = S->blocksize - S->padding;
	}
	else
		S->padding = 0;

	S->padded = -1;

	AIL_set_sample_playback_rate( S->samp, S->filerate );
	AIL_set_sample_type( S->samp, S->filetype, S->fileflags );
	AIL_set_sample_adpcm_block_size( S->samp, S->blocksize );

	return 1;
}

// FUNCTION: MSS32 0x21123350
void AILCALL AIL_API_close_stream( U32 stream )
{
	HSTREAM S = (HSTREAM)stream;
	HSTREAM s;

	if( !S || !S->samp )
		return;

	__asm lock inc dword ptr [busy]
	__asm lock inc dword ptr [closing]

	if( streams == S )
		streams = streams->next;
	else
	{
		for( s = streams; s; s = s->next )
		{
			if( s->next == S )
			{
				s->next = S->next;
				break;
			}
		}
	}

	if( !streams )
	{
		// The last one: stop the timer and the thread.
		AIL_release_timer_handle( timer );
		timer = 0;

		OUT_AIL;

		SetEvent( quit_event );
		WaitForSingleObject( thread, INFINITE );
		CloseHandle( quit_event );
		CloseHandle( thread );

		IN_AIL;
	}
	else
	{
		// Wait for a service pass on another thread to finish.
		while( busy != 1 )
			Sleep( 1 );
	}

	__asm lock dec dword ptr [closing]
	__asm lock dec dword ptr [busy]

	AIL_release_sample_handle( S->samp );

	if( S->bufs[0] )
		AIL_mem_free_lock( S->bufs[0] );

	if( S->bufs[1] )
		AIL_mem_free_lock( S->bufs[1] );

	if( S->bufs[2] )
		AIL_mem_free_lock( S->bufs[2] );

	if( !S->own_handle )
	{
		OUT_AIL;

		CloseHandle( (HANDLE)S->fileh );

		IN_AIL;
	}

	memset( S, 0, sizeof(_STREAM) );

	AIL_mem_free_lock( S );
}

// FUNCTION: MSS32 0x21123520
S32 AILCALL AIL_API_stream_status( U32 stream )
{
	HSTREAM S = (HSTREAM)stream;

	if( !S || S->error )
		return -1;

	if( S->playcontrol == 1 && !S->primed )
		return SMP_PLAYING;

	return AIL_sample_status( S->samp );
}

static S32 stream_read( HSTREAM S, U32 buf, S32* size );

// Reads ahead into the free buffers; the bytes read, or -1.
// FUNCTION: MSS32 0x21123560
S32 AILCALL AIL_API_service_stream( HSTREAM S, S32 fillup )
{
	S32 total;
	S32 more;
	S32 empty;
	S32 n;
	U32 left2;

	total = 0;
	more = 0;
	empty = 0;

	if( !S )
		return -1;

	__asm lock inc dword ptr [servicing]

	if( servicing == 1 && !S->error && !S->done && S->samp )
	{
		U32 pos1;
		U32 left1;
		U32 pos2;

		lock_increment( &S->lock );

		if( S->lock == 1 )
		{
			AIL_sample_buffer_info( S->samp, &pos1, &left1, &pos2, &left2 );

			// One of the sample's buffers empty: read more than usual;
			// both empty, more again.
			if( pos1 == left1 && pos2 == left2 )
			{
				S->readatleast = S->primeamount;
				more = 1;
				empty = 1;
			}
			else if( pos1 == left1 || pos2 == left2 )
			{
				S->readatleast = S->primeamount;
				more = 1;
			}

			do
			{
				n = stream_read( S, S->buf1, &S->size1 );
				if( S->error )
					goto failed;
				total += n;
			}
			while( n && ( total < S->readatleast || fillup ) );

			if( more )
			{
				do
				{
					n = stream_read( S, S->buf2, &S->size2 );
					if( S->error )
						goto failed;
					total += n;
				}
				while( n && ( total < S->readatleast || fillup ) );
			}

			if( empty )
			{
				do
				{
					n = stream_read( S, S->buf3, &S->size3 );
					if( S->error )
					{
					failed:
						stream_unlock( &S->lock );
						__asm lock dec dword ptr [servicing]
						return -1;
					}
					total += n;
				}
				while( n && ( total < S->readatleast || fillup ) );
			}

		done:
			S->readatleast = 0;

			// A short file is in memory now: let the handle go.
			if( S->preload && !S->own_handle )
			{
				S->autostreaming = 0;
				S->own_handle = 1;
				CloseHandle( (HANDLE)S->fileh );
				S->fileh = (U32)INVALID_HANDLE_VALUE;
			}

			if( S->autostreaming == 1 )
				S->autostreaming = 2;
		}

		stream_unlock( &S->lock );
		__asm lock dec dword ptr [servicing]

		return total;
	}

	__asm lock dec dword ptr [servicing]
	return -1;
}

// Reads into one buffer up to the next stopping point: the buffer full,
// a read's worth, the loop's end or the file's end. At the end of a loop
// it pads a block-oriented stream with zeros and starts over. The bytes
// read.
// FUNCTION: MSS32 0x211237a0
static S32 stream_read( HSTREAM S, U32 buf, S32* size )
{
	S32 amt;
	S32 got;
	U32 pad;

	while( 1 )
	{
		amt = S->totallen - S->totalread;
		if( (U32)amt > (U32)( S->sublen - S->totalread ) )
			amt = S->sublen - S->totalread;

		if( (U32)amt > (U32)S->readsize )
			amt = S->readsize;

		got = S->bufsize - *size;
		if( (U32)amt > (U32)got )
			amt = got;

		if( amt )
			ReadFile( (HANDLE)S->fileh, S->bufs[buf] + *size, amt, (LPDWORD)&got, 0 );
		else
			got = 0;

		S->totalread += got;
		*size += got;

		if( got != amt )
			S->error = 1;

		if( S->sublen != S->totalread )
			break;

		// The end of the loop block.
		if( S->loopsleft == 1 )
		{
			S->sublen = 0x7FFFFFFF;
			continue;
		}

		if( S->block_oriented )
		{
			if( S->padded == -1 )
				S->padded = 0;

			pad = S->subpadding - S->padded;
			if( pad > (U32)( S->bufsize - *size ) )
				pad = S->bufsize - *size;

			memset( S->bufs[buf] + *size, 0, pad );

			got += pad;
			*size += pad;
			S->padded += pad;

			if( S->padded != S->subpadding )
				break;
		}

		if( S->loopsleft )
			S->loopsleft--;

		S->totalread = S->substart;
		S->queued = S->substart;
		S->padded = -1;

		SetFilePointer( (HANDLE)S->fileh, S->startpos + S->substart, 0, FILE_BEGIN );

		if( S->using_ASI )
			S->ASI->seek( S->ASI->stream, -2 );

		break;
	}

	if( S->totallen == S->totalread )
	{
		// The end of the file.
		if( S->loopsleft == 1 )
		{
			S->done = 1;
			return got;
		}

		if( S->block_oriented )
		{
			if( S->padded == -1 )
				S->padded = 0;

			pad = S->padding - S->padded;
			if( pad > (U32)( S->bufsize - *size ) )
				pad = S->bufsize - *size;

			memset( S->bufs[buf] + *size, 0, pad );

			got += pad;
			*size += pad;
			S->padded += pad;

			if( S->padded != S->padding )
				return got;
		}

		if( S->loopsleft )
			S->loopsleft--;

		S->padded = -1;
		S->totalread = 0;

		SetFilePointer( (HANDLE)S->fileh, S->startpos, 0, FILE_BEGIN );

		if( S->using_ASI )
			S->ASI->seek( S->ASI->stream, -2 );
	}

	return got;
}

static U32 stream_align( HSTREAM S, U32 pos );

// FUNCTION: MSS32 0x211239f0
void AILCALL AIL_API_set_stream_position( U32 stream, S32 offset )
{
	HSTREAM S = (HSTREAM)stream;
	S32 rate;
	S32 volume;
	S32 pan;
	SPINFO pipeline[N_SAMPLE_STAGES];

	if( !S )
		return;

	S->padded = -1;

	offset = stream_align( S, offset );

	if( S->preload )
	{
		AIL_set_sample_position( S->samp, offset );
		return;
	}

	if( S->primed )
	{
		// Restart the sample, keeping its settings and its decoder.
		rate = AIL_sample_playback_rate( S->samp );
		volume = AIL_sample_volume( S->samp );
		pan = AIL_sample_pan( S->samp );

		memcpy( pipeline, S->samp->pipeline, sizeof(pipeline) );
		memset( S->samp->pipeline, 0, sizeof(pipeline) );

		AIL_end_sample( S->samp );
		AIL_init_sample( S->samp );

		memcpy( S->samp->pipeline, pipeline, sizeof(pipeline) );

		AIL_set_sample_playback_rate( S->samp, rate );
		AIL_set_sample_type( S->samp, S->filetype, S->fileflags );
		AIL_set_sample_adpcm_block_size( S->samp, S->blocksize );
		AIL_set_sample_volume( S->samp, volume );
		AIL_set_sample_pan( S->samp, pan );

		if( S->using_ASI )
			S->ASI->seek( S->ASI->stream, -1 );
	}

	S->totalread = offset;
	S->queued = offset;

	SetFilePointer( (HANDLE)S->fileh, S->startpos + offset, 0, FILE_BEGIN );

	lock_increment( &S->lock );

	S->buf1 = 0;
	S->buf2 = 1;
	S->buf3 = 2;
	S->size1 = 0;
	S->size2 = 0;
	S->size3 = 0;
	S->primed = 0;
	S->readatleast = S->primeamount;

	if( S->playcontrol != 1 )
		S->playcontrol = 0;

	S->done = 0;

	stream_unlock( &S->lock );
}

// An offset rounded to a whole block, and to the data.
// FUNCTION: MSS32 0x21123ba0
static U32 stream_align( HSTREAM S, U32 pos )
{
	U32 p;

	if( S->block_oriented && !S->using_ASI )
	{
		p = ( pos / S->blocksize ) * S->blocksize;
		if( (S32)( pos - p ) > (S32)S->blocksize / 2 )
			p += S->blocksize;

		pos = p;
	}

	if( (S32)pos > S->totallen )
		return S->totallen;

	return pos;
}

// FUNCTION: MSS32 0x21123be0
S32 AILCALL AIL_API_stream_position( U32 stream )
{
	HSTREAM S;
	U32 pos1;
	U32 left1;
	U32 pos2;
	U32 left2;

	S = (HSTREAM)stream;

	if( !S || S->error )
		return -1;

	if( S->preload )
		return AIL_sample_position( S->samp );

	AIL_sample_buffer_info( S->samp, &pos1, &left1, &pos2, &left2 );

	if( S->queued > S->totallen + S->bufsize * 2 )
		S->queued %= S->totallen;

	left1 = pos1 - left1 - left2 + pos2 + S->queued;
	return left1 % ( S->totallen + 1 );
}

// FUNCTION: MSS32 0x21123c70
void AILCALL AIL_API_start_stream( U32 stream )
{
	HSTREAM S = (HSTREAM)stream;

	if( !S )
		return;

	if( S->autostreaming == 1 )
		S->autostreaming = 2;

	if( S->preload )
	{
		if( S->primed )
		{
			AIL_start_sample( S->samp );
			S->playcontrol = 1;
			return;
		}
	}
	else
	{
		if( S->primed )
		{
			AIL_stop_sample( S->samp );
			AIL_set_stream_position( stream, 0 );
		}

		OUT_AIL;

		stream_timer( 0 );

		IN_AIL;
	}

	S->playcontrol = 1;
}

// FUNCTION: MSS32 0x21123d30
void AILCALL AIL_API_pause_stream( HSTREAM S, S32 onoff )
{
	if( !S )
		return;

	if( onoff )
	{
		if( AIL_stream_status( (U32)S ) == SMP_PLAYING )
		{
			AIL_stop_sample( S->samp );
			S->playcontrol |= 0x18;
			return;
		}

		S->playcontrol |= 8;
		return;
	}

	if( !( S->playcontrol & 7 ) )
	{
		AIL_start_stream( (U32)S );
		return;
	}

	if( S->playcontrol & 0x10 )
		AIL_resume_sample( S->samp );

	S->playcontrol &= ~0x18;

	OUT_AIL;

	stream_timer( 0 );

	IN_AIL;
}

// FUNCTION: MSS32 0x21123df0
void AILCALL AIL_API_set_stream_volume( U32 stream, S32 volume )
{
	if( stream )
		AIL_set_sample_volume( ( (HSTREAM)stream )->samp, volume );
}

// FUNCTION: MSS32 0x21123e10
void AILCALL AIL_API_set_stream_pan( U32 stream, S32 pan )
{
	if( stream )
		AIL_set_sample_pan( ( (HSTREAM)stream )->samp, pan );
}

// FUNCTION: MSS32 0x21123e30
S32 AILCALL AIL_API_stream_volume( U32 stream )
{
	if( stream )
		return AIL_sample_volume( ( (HSTREAM)stream )->samp );

	return -1;
}

// FUNCTION: MSS32 0x21123e50
S32 AILCALL AIL_API_stream_pan( U32 stream )
{
	if( stream )
		return AIL_sample_pan( ( (HSTREAM)stream )->samp );

	return -1;
}

// FUNCTION: MSS32 0x21123e70
void AILCALL AIL_API_set_stream_playback_rate( U32 stream, S32 rate )
{
	if( stream )
		AIL_set_sample_playback_rate( ( (HSTREAM)stream )->samp, rate );
}

// FUNCTION: MSS32 0x21123e90
S32 AILCALL AIL_API_stream_playback_rate( U32 stream )
{
	if( stream )
		return AIL_sample_playback_rate( ( (HSTREAM)stream )->samp );

	return -1;
}

// FUNCTION: MSS32 0x21123eb0
void AILCALL AIL_API_set_stream_loop_count( U32 stream, S32 count )
{
	HSTREAM S = (HSTREAM)stream;

	if( S )
	{
		if( S->preload )
			AIL_set_sample_loop_count( S->samp, count );
		else
			S->loopsleft = count;
	}
}

// FUNCTION: MSS32 0x21123ee0
void AILCALL AIL_API_set_stream_loop_block( U32 stream, S32 loop_start_offset, S32 loop_end_offset )
{
	HSTREAM S = (HSTREAM)stream;

	if( S )
	{
		if( S->preload )
		{
			AIL_set_sample_loop_block( S->samp, loop_start_offset, loop_end_offset );
			return;
		}

		S->substart = stream_align( S, loop_start_offset );
		S->sublen = stream_align( S, loop_end_offset );

		if( S->filetype & DIG_F_ADPCM_MASK )
		{
			S->subpadding = S->sublen % S->blocksize;
			if( S->subpadding )
				S->subpadding = S->blocksize - S->subpadding;
		}
		else
			S->subpadding = 0;
	}
}

// FUNCTION: MSS32 0x21123f50
S32 AILCALL AIL_API_stream_loop_count( U32 stream )
{
	HSTREAM S = (HSTREAM)stream;

	if( S )
	{
		if( S->preload )
			return AIL_sample_loop_count( S->samp );

		return S->loopsleft;
	}

	return -1;
}

// FUNCTION: MSS32 0x21123f80
void AILCALL AIL_API_stream_info( U32 stream, U32 datarate, U32 sndtype, U32 length, U32 memory )
{
	HSTREAM S = (HSTREAM)stream;

	if( S )
	{
		if( datarate )
			*(S32*)datarate = S->filerate;

		if( sndtype )
			*(S32*)sndtype = S->filetype | ( S->using_ASI ? DIG_F_USING_ASI : 0 );

		if( length )
			*(S32*)length = S->totallen;

		if( memory )
			*(S32*)memory = ( S->preload ? 1 : 3 ) * S->bufsize;
	}
}

static void AILCALLBACK stream_EOS( HSAMPLE samp );

// FUNCTION: MSS32 0x21123fe0
S32 AILCALL AIL_API_register_stream_callback( U32 stream, U32 callback )
{
	HSTREAM S = (HSTREAM)stream;
	S32 old;

	old = -1;

	if( S )
	{
		old = (S32)S->callback;

		if( S->preload )
			AIL_register_EOS_callback( S->samp, stream_EOS );

		S->callback = (AILSTREAMCB)callback;
	}

	return old;
}

// A preloaded stream's sample ended: the stream's own callback.
// FUNCTION: MSS32 0x21124020
static void AILCALLBACK stream_EOS( HSAMPLE samp )
{
	HSTREAM S = (HSTREAM)AIL_sample_user_data( samp, 4 );

	if( S )
		S->callback( S );
}

// FUNCTION: MSS32 0x21124040
void AILCALL AIL_API_set_stream_user_data( U32 stream, S32 index, S32 value )
{
	if( stream )
		( (HSTREAM)stream )->user_data[index] = value;
}

// FUNCTION: MSS32 0x21124060
S32 AILCALL AIL_API_stream_user_data( U32 stream, U32 index )
{
	if( stream )
		return ( (HSTREAM)stream )->user_data[index];

	return 0;
}

// FUNCTION: MSS32 0x21124080
void AILCALL AIL_API_auto_service_stream( U32 stream, S32 onoff )
{
	if( stream )
		( (HSTREAM)stream )->autostreaming = onoff ? 2 : 0;
}

// Bytes per second of the stream's data as it is on disk.
#define STREAM_RATE( S, r )																	\
	if( ( S )->filetype & DIG_F_ADPCM_MASK )												\
	{																						\
		r = 4 << ( ( ( S )->filetype >> 1 ) & 1 );											\
		r = ( (U32)( ( S )->filerate * ( S )->blocksize ) ) / ( ( ( r * 0x1FFFFFFF + ( S )->blocksize ) * 8 ) / r + 1 );	\
	}																						\
	else if( ( S )->block_oriented )														\
		r = ( S )->datarate;																\
	else																					\
		r = ( ( ( S )->filetype & DIG_F_STEREO_MASK ) ? 2 : 1 ) * ( ( ( S )->filetype & DIG_F_16BITS_MASK ) ? 2 : 1 ) * ( S )->filerate

// FUNCTION: MSS32 0x211240a0
void AILCALL AIL_API_stream_ms_position( U32 stream, U32 total_milliseconds, U32 current_milliseconds )
{
	HSTREAM S = (HSTREAM)stream;
	U32 rate;
	S32 ms;

	if( S )
	{
		STREAM_RATE( S, rate );

		if( total_milliseconds )
		{
			if( !rate )
				ms = 1;
			else
				ms = (S32)( ( (double)S->totallen * 1000.0 ) / (F32)rate );

			*(S32*)total_milliseconds = ms;
		}

		if( current_milliseconds )
		{
			if( !rate )
				ms = 1;
			else
				ms = (S32)( ( (double)AIL_stream_position( stream ) * 1000.0 ) / (F32)rate );

			*(S32*)current_milliseconds = ms;
		}
	}
}

// FUNCTION: MSS32 0x211241a0
void AILCALL AIL_API_set_stream_ms_position( U32 stream, U32 milliseconds )
{
	HSTREAM S = (HSTREAM)stream;
	U32 rate;

	if( S )
	{
		STREAM_RATE( S, rate );

		AIL_set_stream_position( stream, (S32)( (double)rate * (double)(S32)milliseconds * 0.001 ) );
	}
}

// FUNCTION: MSS32 0x21124250
void AILCALL AIL_API_set_stream_reverb( U32 stream, F32 reverb_level, F32 reverb_reflect_time, F32 reverb_decay_time )
{
	if( stream )
		AIL_set_sample_reverb( ( (HSTREAM)stream )->samp, reverb_level, reverb_reflect_time, reverb_decay_time );
}

// FUNCTION: MSS32 0x21124280
void AILCALL AIL_API_stream_reverb( U32 stream, U32 reverb_level, U32 reverb_reflect_time, U32 reverb_decay_time )
{
	if( stream )
		AIL_sample_reverb( ( (HSTREAM)stream )->samp, (F32*)reverb_level, (F32*)reverb_reflect_time, (F32*)reverb_decay_time );
}

// A driver is going away: its streams stop and lose their samples.
// FUNCTION: MSS32 0x211242b0
void stream_release_driver( HDIGDRIVER dig )
{
	HSTREAM S;

	for( S = streams; S; S = S->next )
	{
		if( S->samp->driver == dig )
		{
			AIL_pause_stream( S, 1 );
			S->samp = 0;
		}
	}
}
