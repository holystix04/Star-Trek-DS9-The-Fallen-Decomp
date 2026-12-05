/*=============================================================================
	mssdig.c: digital output drivers and the sample API.

	A driver plays through waveOut or, by default, DirectSound. Both are
	reached through the same small set of waveOut-shaped functions, so the
	mixer's buffer handling does not care which one is underneath.
=============================================================================*/

#include "mssint.h"
#include "mssds.h"

/*-----------------------------------------------------------------------------
	DirectSound.
-----------------------------------------------------------------------------*/

// Nesting of the DirectSound shutdown, which the service checks.
static volatile S32 DS_shutting_down;

// DSOUND.DLL, loaded while any driver uses it.
static S32 DS_users;
static HMODULE DS_library;
static LPDIRECTSOUNDCREATE pDirectSoundCreate;
static FARPROC pDirectSoundEnumerate;

// FUNCTION: MSS32 0x21111bc0
static U8 DS_load( void )
{
	UINT mode;

	// Only the first user loads the DLL.
	if( !DS_users++ )
	{
		OUT_AIL;

		mode = SetErrorMode( SEM_NOOPENFILEERRORBOX );
		DS_library = LoadLibraryA( "DSOUND.DLL" );
		SetErrorMode( mode );

		Sleep( 1 );

		IN_AIL;

		if( !DS_library )
		{
			DS_users--;
			return 0;
		}

		pDirectSoundCreate = (LPDIRECTSOUNDCREATE)GetProcAddress( DS_library, "DirectSoundCreate" );
		pDirectSoundEnumerate = GetProcAddress( DS_library, "DirectSoundEnumerateA" );

		if( !pDirectSoundCreate || !pDirectSoundEnumerate )
		{
			FreeLibrary( DS_library );
			DS_users--;
			return 0;
		}
	}

	return 1;
}

// FUNCTION: MSS32 0x21111cb0
static void DS_unload( void )
{
	OUT_AIL;

	if( DS_users )
	{
		if( !--DS_users )
		{
			pDirectSoundCreate = 0;
			FreeLibrary( DS_library );
			DS_library = 0;
		}
	}

	Sleep( 1 );

	IN_AIL;
}

typedef HRESULT (WINAPI *DS_CREATION_HANDLER)( LPGUID guid, IDirectSound** ds, void* outer );

static S32 DS_clear_buffer( IDirectSoundBuffer* buffer, U32 bits );

// Creates the DirectSound object and its primary buffer and sets the output
// format. When the device will not take the format (or, writing the primary
// buffer, Miles may not), it retries at priority level and takes whatever
// format the primary buffer ends up with.
// FUNCTION: MSS32 0x21111d40
static S32 DS_open( HDIGDRIVER dig )
{
	S32						no_wom;
	S32						level;
	S32						set_format;
	DS_CREATION_HANDLER		handler;
	DSCAPS					caps;
	DSBUFFERDESC			desc;
	WAVEFORMATEX			format;

	if( !dig->DS_hwnd )
		dig->DS_hwnd = AIL_HWND();

	if( AIL_preference[DIG_DS_USE_PRIMARY] )
	{
		set_format = !dig->no_wom_done;
		level = DSSCL_WRITEPRIMARY;
	}
	else
	{
		set_format = 0;
		level = DSSCL_NORMAL;
	}

	for( ;; )
	{
		if( dig->lpDSPB )
		{
			dig->lpDSPB->lpVtbl->Release( dig->lpDSPB );
			dig->lpDSPB = 0;
		}

		if( dig->lpDS )
		{
			dig->lpDS->lpVtbl->Release( dig->lpDS );
			dig->lpDS = 0;
		}

		OUT_AIL;
		handler = (DS_CREATION_HANDLER)AIL_preference[DIG_DS_CREATION_HANDLER];
		IN_AIL;

		if( !handler )
		{
			OUT_AIL;
			if( pDirectSoundCreate( dig->DS_device, &dig->lpDS, 0 ) < 0 )
			{
				IN_AIL;
				AIL_set_error( "DirectSoundCreate() failed." );
				return 0;
			}
			IN_AIL;
		}
		else
		{
			OUT_AIL;
			if( handler( dig->DS_device, &dig->lpDS, 0 ) < 0 )
			{
				IN_AIL;
				AIL_set_error( "DirectSoundCreate() custom handler failed." );
				return 0;
			}
			IN_AIL;
		}

		memset( &caps, 0, sizeof(caps) );
		dig->emulated_ds = 0;
		caps.dwSize = sizeof(caps);

		if( dig->lpDS->lpVtbl->GetCaps( dig->lpDS, &caps ) == DS_OK )
			dig->emulated_ds = ( caps.dwFlags >> 5 ) & 1;

		// Emulated devices have no primary buffer to write.
		if( dig->emulated_ds && level == DSSCL_WRITEPRIMARY )
			level = DSSCL_PRIORITY;

		OUT_AIL;
		if( dig->lpDS->lpVtbl->SetCooperativeLevel( dig->lpDS, dig->DS_hwnd, level ) < 0 )
		{
			dig->lpDS->lpVtbl->Release( dig->lpDS );
			IN_AIL;
			AIL_set_error( "SetCooperativeLevel() failed." );
			return 0;
		}
		IN_AIL;

		memset( &desc, 0, sizeof(desc) );
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
		if( AIL_preference[DIG_DS_DSBCAPS_CTRL3D] )
			desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
		desc.dwBufferBytes = 0;
		desc.lpwfxFormat = 0;

		OUT_AIL;
		if( dig->lpDS->lpVtbl->CreateSoundBuffer( dig->lpDS, &desc, &dig->lpDSPB, 0 ) < 0 )
		{
			dig->lpDS->lpVtbl->Release( dig->lpDS );
			IN_AIL;
			AIL_set_error( "CreateSoundBuffer() failed on primary buffer." );
			return 0;
		}
		IN_AIL;

		if( set_format )
		{
			dig->wformat.wf.wFormatTag = WAVE_FORMAT_PCM;
			dig->wformat.wf.nAvgBytesPerSec = dig->wformat.wf.nBlockAlign * dig->wformat.wf.nSamplesPerSec;

			OUT_AIL;
			if( dig->lpDSPB->lpVtbl->SetFormat( dig->lpDSPB, (LPWAVEFORMATEX)&dig->wformat ) < 0 )
			{
				dig->lpDS->lpVtbl->Release( dig->lpDS );
				IN_AIL;
				AIL_set_error( "SetFormat() failed on primary buffer." );
				return 0;
			}
			IN_AIL;
		}

		dig->lpDSPB->lpVtbl->GetFormat( dig->lpDSPB, &format, sizeof(format), 0 );

		no_wom = dig->no_wom_done;

		if( ( format.nChannels == dig->wformat.wf.nChannels &&
			  format.nSamplesPerSec == dig->wformat.wf.nSamplesPerSec &&
			  format.nBlockAlign == dig->wformat.wf.nBlockAlign &&
			  format.wBitsPerSample == dig->wformat.wBitsPerSample &&
			  format.wFormatTag == dig->wformat.wf.wFormatTag ) )
			break;

		if( no_wom || set_format )
			break;

		set_format = 1;
		level = DSSCL_PRIORITY;
	}

	dig->wformat.wf.nChannels = format.nChannels;
	dig->wformat.wf.nSamplesPerSec = format.nSamplesPerSec;
	dig->wformat.wBitsPerSample = format.wBitsPerSample;
	dig->wformat.wf.wFormatTag = WAVE_FORMAT_PCM;
	dig->wformat.wf.nBlockAlign = ( ( format.wBitsPerSample == 16 ) + 1 ) * ( ( format.nChannels == 2 ) + 1 );
	dig->wformat.wf.nAvgBytesPerSec = dig->wformat.wf.nBlockAlign * format.nSamplesPerSec;

	if( level == DSSCL_WRITEPRIMARY )
		DS_clear_buffer( dig->lpDSPB, format.wBitsPerSample );

	OUT_AIL;
	dig->lpDSPB->lpVtbl->Play( dig->lpDSPB, 0, 0, DSBPLAY_LOOPING );
	IN_AIL;

	return 1;
}

// Fills a buffer with silence.
// FUNCTION: MSS32 0x21112330
static S32 DS_clear_buffer( IDirectSoundBuffer* buffer, U32 bits )
{
	DSBCAPS		caps;
	void*		p1;
	DWORD		n1;
	void*		p2;
	DWORD		n2;
	HRESULT		result;

	memset( &caps, 0, sizeof(caps) );
	caps.dwSize = sizeof(caps);
	buffer->lpVtbl->GetCaps( buffer, &caps );

	while( ( result = buffer->lpVtbl->Lock( buffer, 0, caps.dwBufferBytes, &p1, &n1, &p2, &n2, 0 ) ) == DSERR_BUFFERLOST )
	{
		if( buffer->lpVtbl->Restore( buffer ) < 0 )
			return 0;
	}

	if( result == DS_OK )
	{
		if( p1 && n1 )
			memset( p1, ( bits == 16 ) ? 0 : 0x80, n1 );

		if( p2 && n2 )
			memset( p2, ( bits == 16 ) ? 0 : 0x80, n2 );

		buffer->lpVtbl->Unlock( buffer, p1, n1, p2, n2 );
		return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x21112470
S32 AILCALL AIL_API_set_DirectSound_HWND( HDIGDRIVER dig, HWND wnd )
{
	if( !dig )
		return 0;

	dig->DS_hwnd = wnd;

	// Reopening the device attaches it to the new window.
	AIL_digital_handle_release( dig );
	AIL_digital_handle_reacquire( dig );

	MSS_HWND = wnd;
	return 1;
}

// FUNCTION: MSS32 0x211124b0
void AILCALL AIL_API_get_DirectSound_info( HSAMPLE S, AILLPDIRECTSOUND* lplpDS, AILLPDIRECTSOUNDBUFFER* lplpDSB )
{
	HDIGDRIVER	dig;
	S32			buffer;

	if( !S )
	{
		if( DIG_first )
		{
			if( lplpDS )
				*lplpDS = DIG_first->lpDS;
			if( lplpDSB )
				*lplpDSB = DIG_first->lpDSPB;
		}
		return;
	}

	dig = S->driver;
	buffer = S->DS_buffer;

	if( lplpDS )
		*lplpDS = dig->lpDS;

	if( lplpDSB && buffer != -1 )
		*lplpDSB = dig->DS_sample_buffers[buffer];
}

// FUNCTION: MSS32 0x21112530
static void DS_lock( void )
{
	if( AIL_preference[AIL_LOCK_PROTECTION] )
		AIL_lock();
}

// FUNCTION: MSS32 0x21112540
static void DS_unlock( void )
{
	if( AIL_preference[AIL_LOCK_PROTECTION] )
		AIL_unlock();
}

// FUNCTION: MSS32 0x21112550
static void DS_close( HDIGDRIVER dig )
{
	DS_lock();

	__asm lock inc DS_shutting_down

	if( !dig->released )
	{
		if( dig->lpDSB )
		{
			dig->lpDSB->lpVtbl->Release( dig->lpDSB );
			dig->lpDSB = 0;
		}

		if( dig->lpDSPB )
		{
			dig->lpDSPB->lpVtbl->Release( dig->lpDSPB );
			dig->lpDSPB = 0;
		}

		if( dig->lpDS )
		{
			dig->lpDS->lpVtbl->Release( dig->lpDS );
			dig->lpDS = 0;
		}
	}

	DS_unload();

	__asm lock dec DS_shutting_down

	// Called from the asm so the release stays a plain call and return.
	__asm call DS_unlock
}

/*-----------------------------------------------------------------------------
	waveOut, or DirectSound behind the same calls.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211125d0
static MMRESULT WOM_prepare_header( HDIGDRIVER dig, HWAVEOUT hwo, LPWAVEHDR pwh, UINT cbwh )
{
	if( AIL_preference[DIG_USE_WAVEOUT] )
		return waveOutPrepareHeader( hwo, pwh, cbwh );

	return 0;
}

// FUNCTION: MSS32 0x21112600
static MMRESULT WOM_unprepare_header( HDIGDRIVER dig, HWAVEOUT hwo, LPWAVEHDR pwh, UINT cbwh )
{
	if( AIL_preference[DIG_USE_WAVEOUT] )
		return waveOutUnprepareHeader( hwo, pwh, cbwh );

	return 0;
}

// FUNCTION: MSS32 0x21112630
static MMRESULT WOM_get_dev_caps( HDIGDRIVER dig, UINT id, LPWAVEOUTCAPSA caps, UINT size )
{
	if( AIL_preference[DIG_USE_WAVEOUT] )
		return waveOutGetDevCapsA( id, caps, size );

	strcpy( caps->szPname, dig->emulated_ds ? "Emulated DirectSound - MSS Mixer" : "DirectSound - MSS Mixer" );
	return 0;
}

// FUNCTION: MSS32 0x21112690
static MMRESULT WOM_get_ID( HDIGDRIVER dig, HWAVEOUT hwo, UINT* id )
{
	if( AIL_preference[DIG_USE_WAVEOUT] )
		return waveOutGetID( hwo, id );

	*id = 0;
	return 0;
}

static void DIG_start( HDIGDRIVER dig );

// Returns 0 on success, as waveOutOpen does.
// FUNCTION: MSS32 0x211126c0
static MMRESULT WOM_open( HDIGDRIVER dig, LPHWAVEOUT phwo, UINT id, LPWAVEFORMATEX format, DWORD callback, DWORD instance, DWORD flags )
{
	MMRESULT		result;
	DWORD			play;
	DWORD			write;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		OUT_AIL;
		result = waveOutOpen( phwo, id, format, callback, instance, flags );
		IN_AIL;
		return result;
	}

	if( dig->DS_initialized )
	{
		AIL_set_error( "DirectSound already initialized." );
		return 1;
	}

	DS_lock();

	dig->lpDSB = 0;
	dig->lpDSplay = 0;
	dig->lpDSPB = 0;
	dig->lpDS = 0;

	if( !DS_load() )
	{
		AIL_set_error( "The DirectSound DLL could not be loaded." );
		DS_unlock();
		return 1;
	}

	if( id == WAVE_MAPPER || id == 0xffff )
		id = 0;
	dig->DS_device = (LPGUID)id;

	if( !DS_open( dig ) )
	{
		DS_close( dig );
		DS_unlock();
		return 1;
	}

	if( AIL_preference[DIG_DS_USE_PRIMARY] && !dig->emulated_ds )
	{
		// Mix straight into the primary buffer, in fragments that divide
		// it evenly.
		DSBCAPS caps;

		dig->lpDSplay = dig->lpDSPB;

		memset( &caps, 0, sizeof(caps) );
		caps.dwSize = sizeof(caps);
		dig->lpDSplay->lpVtbl->GetCaps( dig->lpDSplay, &caps );

		dig->DS_buffer_size = caps.dwBufferBytes;
		dig->DS_frag_size = ( dig->wformat.wf.nAvgBytesPerSec * AIL_preference[DIG_DS_FRAGMENT_SIZE] ) / 1000;
		dig->DS_frag_cnt = dig->DS_buffer_size / dig->DS_frag_size;

		while( dig->DS_frag_cnt >= 2 )
		{
			dig->DS_frag_size = dig->DS_buffer_size / dig->DS_frag_cnt;

			if( dig->DS_frag_size & ( dig->wformat.wf.nBlockAlign - 1 ) )
				dig->DS_frag_cnt--;
			else if( dig->DS_frag_size * dig->DS_frag_cnt == dig->DS_buffer_size )
				break;
			else
				dig->DS_frag_cnt--;
		}

		if( dig->DS_frag_cnt < 2 )
		{
			dig->DS_frag_cnt = 2;
			dig->DS_frag_size = dig->DS_buffer_size / 2;
		}
	}
	else
	{
		DSBUFFERDESC desc;

		dig->DS_frag_cnt = AIL_preference[DIG_DS_FRAGMENT_CNT];
		if( dig->DS_frag_cnt < AIL_preference[DIG_DS_MIX_FRAGMENT_CNT] * 3 )
			dig->DS_frag_cnt = AIL_preference[DIG_DS_MIX_FRAGMENT_CNT] * 3;

		dig->DS_frag_size = ( dig->wformat.wf.nAvgBytesPerSec * AIL_preference[DIG_DS_FRAGMENT_SIZE] ) / 1000;
		if( dig->emulated_ds )
			dig->DS_frag_size *= 2;

		dig->DS_frag_size = ( dig->DS_frag_size + 15 ) & ~15;
		dig->DS_buffer_size = dig->DS_frag_cnt * dig->DS_frag_size;

		memset( &desc, 0, sizeof(desc) );
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_GLOBALFOCUS | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_CTRLFREQUENCY;
		desc.dwBufferBytes = dig->DS_buffer_size;
		desc.lpwfxFormat = (LPWAVEFORMATEX)&dig->wformat;

		OUT_AIL;
		if( dig->lpDS->lpVtbl->CreateSoundBuffer( dig->lpDS, &desc, &dig->lpDSB, 0 ) < 0 )
		{
			IN_AIL;
			DS_close( dig );
			AIL_set_error( "Could not create secondary buffer" );
			DS_unlock();
			return 1;
		}
		IN_AIL;

		dig->lpDSplay = dig->lpDSB;
		DIG_start( dig );
	}

	if( dig->lpDSplay->lpVtbl->GetCurrentPosition( dig->lpDSplay, &play, &write ) < 0 )
	{
		DS_close( dig );
		AIL_set_error( "Could not get buffer position" );
		DS_unlock();
		return 1;
	}

	dig->DS_last_write = dig->DS_last_frag = write / dig->DS_frag_size + 1;
	dig->DS_skip_time = AIL_preference[DIG_DS_FRAGMENT_CNT] * AIL_preference[DIG_DS_FRAGMENT_SIZE];
	dig->DS_initialized = 1;

	DS_unlock();
	return 0;
}

// FUNCTION: MSS32 0x21112ae0
static MMRESULT WOM_close( HDIGDRIVER dig, HWAVEOUT hwo )
{
	MMRESULT result;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		OUT_AIL;
		result = waveOutClose( hwo );
		IN_AIL;
		return result;
	}

	if( !dig->DS_initialized )
		return 1;

	DS_close( dig );
	dig->DS_initialized = 0;
	return 0;
}

// FUNCTION: MSS32 0x21112b70
static MMRESULT WOM_reset( HDIGDRIVER dig, HWAVEOUT hwo )
{
	MMRESULT result;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		OUT_AIL;
		result = waveOutReset( hwo );
		IN_AIL;
		return result;
	}

	DS_lock();

	do
	{
		result = dig->lpDSplay->lpVtbl->Stop( dig->lpDSplay );
		if( result == DSERR_BUFFERLOST )
		{
			dig->lpDSplay->lpVtbl->Restore( dig->lpDSplay );
			OUT_AIL;
			Sleep( 10 );
			IN_AIL;
		}
	}
	while( result == DSERR_BUFFERLOST );

	DS_unlock();
	return 0;
}

// FUNCTION: MSS32 0x21112c60
static MMRESULT WOM_write( HDIGDRIVER dig, HWAVEOUT hwo, LPWAVEHDR pwh, UINT cbwh )
{
	MMRESULT result;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		OUT_AIL;
		result = waveOutWrite( hwo, pwh, cbwh );
		IN_AIL;
		return result;
	}

	return 0;
}

/*-----------------------------------------------------------------------------
	Mixing.
-----------------------------------------------------------------------------*/

#define CLAMP_TO_ZERO(x)	( (x) > 0 ? (x) : 0 )

// Mixes the echoes of a sample's source into the driver's reverb buffer:
// one tap per reflection, each quieter than the last.
// FUNCTION: MSS32 0x21112ce0
static void SS_reverb( HSAMPLE S, const void* src, U32 src_fract, const void* src_end, S32* dest, S32* dest_end, S32 playback_ratio, U32 operation )
{
	HDIGDRIVER	dig = S->driver;
	S32			pos;
	S32			limit;
	S32			delay;
	S32			taps;
	S32			step;
	S32			len;
	S32			reverb_end;
	S32			left;
	S32			right;
	S32			scale;
	S32			over;
	S32			d;
	S32			e;
	const void*	s;
	U32			sf;
	S32			lv;
	S32			rv;

	if( S->reverb_reflect_time < 0.0001F || S->reverb_level < 0.001F )
		return;

	pos = dig->reverb_buffer_position - (S32)dig->build_buffer + (S32)dest;
	limit = (S32)dig->reverb_buffer + pos;

	delay = (S32)( S->playback_rate * S->reverb_reflect_time ) * ( ( operation & M_DEST_STEREO ) ? 8 : 4 );

	taps = (S32)( S->reverb_decay_time / S->reverb_reflect_time );
	if( !taps )
		taps = 1;

	step = ( S->base_scale - 2 ) / taps;
	if( !step )
		step = 1;

	len = (S32)dest_end - (S32)dest;
	reverb_end = (S32)dig->reverb_buffer + dig->reverb_buffer_size;

	left = (S32)( ( (F32)S->left_scale ) * S->reverb_level );
	operation = ( operation & ~M_FILTER ) | M_VOL_SCALING;
	right = (S32)( S->right_scale * S->reverb_level );
	scale = (S32)( S->base_scale * S->reverb_level );

	for( ;; )
	{
		pos += delay;
		if( pos >= dig->reverb_buffer_size )
			pos -= dig->reverb_buffer_size;

		scale = CLAMP_TO_ZERO( scale - step );
		left = CLAMP_TO_ZERO( left - step );
		right = CLAMP_TO_ZERO( right - step );

		if( scale <= 2 )
			return;

		lv = S->left_val;
		d = (S32)dig->reverb_buffer + pos;
		rv = S->right_val;
		e = d + len;
		s = src;
		sf = src_fract;

	piece:
		{
			if( d - reverb_end == 0 )
			{
				e -= d;
				d = (S32)dig->reverb_buffer;
				e += d;
				goto piece;
			}

			over = e - reverb_end;
			if( over > 0 )
				e = reverb_end;

			// Stop short of the part of the buffer this mix is writing.
			if( limit - d > 0 && e - limit > 0 )
			{
				e = limit;
				over = 0;
			}

			S->pipeline[DP_MERGE].TYPE.MIX.merge( &s, &sf, src_end, (S32**)&d, (void*)e, &lv, &rv, playback_ratio, left, right, operation, S->driver->use_MMX );

			if( over > 0 )
			{
				d = (S32)dig->reverb_buffer;
				e = d + over;
				goto piece;
			}
		}
	}
}

// Hands a decoder the sample's data.
// FUNCTION: MSS32 0x21112f40
static S32 AILCALLBACK SS_fetch( U32 user, void* dest, S32 bytes_requested, S32 offset )
{
	HSAMPLE	S = (HSAMPLE)user;
	S32		cur = S->current_buffer;
	S32		n;
	S32		total;

	if( offset != -1 )
		S->pos[cur] = offset;

	n = bytes_requested;
	if( S->pos[cur] + n > S->len[cur] )
		n = S->len[cur] - S->pos[cur];

	memcpy( dest, (U8*)S->start[cur] + S->pos[cur], n );
	dest = (U8*)dest + n;
	S->pos[cur] += n;
	total = n;
	bytes_requested -= n;

	if( bytes_requested > 0 )
	{
		if( S->EOB )
			S->doeob++;

		if( S->service_type == 2 )
		{
			cur ^= 1;

			if( S->done[cur] )
				return total;

			if( !S->len[cur] )
			{
				S->starved = 1;
				return total;
			}

			if( S->pos[cur] )
			{
				S->starved = 1;
				return total;
			}

			S->current_buffer = cur;

			n = bytes_requested;
			if( S->pos[cur] + n > S->len[cur] )
				n = S->len[cur] - S->pos[cur];

			memcpy( dest, (U8*)S->start[cur] + S->pos[cur], n );
			S->pos[cur] += n;
			total += n;
		}
	}

	return total;
}

// Bytes in one frame of an output format.
// FUNCTION: MSS32 0x21113030
static S32 DIG_frame_size( U32 format )
{
	switch( format )
	{
		case 1:
		case 2:
			return 2;
		case 3:
			return 4;
	}
	return 1;
}

// Starts the output, if it is not running.
// FUNCTION: MSS32 0x21113050
static void DIG_start( HDIGDRIVER dig )
{
	WAVEHDR*	hdr;
	S32			i;
	HRESULT		result;

	dig->stop_pending = 0;

	if( dig->playing )
		return;

	dig->playing = 1;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		// Mark every buffer for writing; the next service sends them.
		hdr = dig->first;
		for( i = 0; i < dig->n_buffers; i++ )
		{
			((HDR_USER*)hdr->dwUser)->flags |= 1;
			hdr = HDR_NEXT( hdr );
		}

		if( !in_background )
			AIL_serve();
		return;
	}

	DS_lock();

	DS_clear_buffer( dig->lpDSplay, dig->wformat.wBitsPerSample );

	do
	{
		result = dig->lpDSplay->lpVtbl->Play( dig->lpDSplay, 0, 0, DSBPLAY_LOOPING );
		if( result == DSERR_BUFFERLOST )
		{
			dig->lpDSplay->lpVtbl->Restore( dig->lpDSplay );
			OUT_AIL;
			Sleep( 10 );
			IN_AIL;
		}
	}
	while( result == DSERR_BUFFERLOST );

	if( result )
		AIL_set_error( "Could not start output buffer" );

	DS_unlock();
}

static S32 SS_merge( HSAMPLE S, S32 avail, S32 dest_offset );

// Mixes one sample into the build buffer, moving through its buffers and
// loops, then makes the callbacks the mix owes.
// FUNCTION: MSS32 0x21113160
static void SS_serve( HSAMPLE S )
{
	S32 dest_offset;
	S32 cur;
	S32 n;

	S->dosob = 0;
	S->doeob = 0;
	S->doeos = 0;

	if( S->status != SMP_PLAYING )
		return;

	dest_offset = 0;

	while( dest_offset < S->driver->build_size )
	{
		cur = S->current_buffer;

		n = S->len[cur] - S->pos[cur];

		if( S->loop_count != 1 && S->loop_end != -1 && (U32)S->loop_end < S->len[cur] )
			n = S->loop_end - S->pos[cur];

		if( n <= 0 )
		{
			if( S->EOB )
				S->doeob++;

			if( S->loop_count != 1 )
			{
				S->pos[cur] = S->loop_start;

				if( S->format & DIG_F_ADPCM_MASK )
				{
					S->adpcm.blockleft = 0;
					S->adpcm.extrasamples = 0;
				}

				if( S->pipeline[DP_ASI_DECODER].active )
					S->pipeline[DP_ASI_DECODER].TYPE.ASI.seek( S->pipeline[DP_ASI_DECODER].TYPE.ASI.stream, -2 );

				if( S->loop_count )
					S->loop_count--;

				continue;
			}

			if( S->service_type == 2 )
			{
				cur ^= 1;

				if( !S->done[cur] )
				{
					if( !S->len[cur] || S->pos[cur] )
					{
						S->starved = 1;
						break;
					}

					S->current_buffer = cur;
					continue;
				}
			}

			S->status = SMP_DONE;
			S->starved = 1;
			if( S->EOS )
				S->doeos++;
			break;
		}

		if( S->SOB )
			S->dosob++;

		dest_offset = SS_merge( S, n, dest_offset );
	}

	while( S->dosob-- )
		S->SOB( S );

	while( S->doeob-- )
		S->EOB( S );

	while( S->doeos-- )
		S->EOS( S );
}

// Mixes what it can of one buffer of a sample into the build buffer from
// dest_offset on, and returns where the mix ended.
// FUNCTION: MSS32 0x21113310
static S32 SS_merge( HSAMPLE S, S32 avail, S32 dest_offset )
{
	HDIGDRIVER	dig = S->driver;
	U32			op;
	S32			playback_ratio;
	S32			src_rate;
	S32			dest_rate;
	S32			left;
	S32			needed;
	const void*	src;
	const void*	src_end;
	S32*		dest;
	S32*		dest_end;
	const void*	f_src;
	U32			f_fract;
	S32*		f_dest;
	S32			f_left;
	S32			f_right;
	FLTPROVIDER*	F;
	S32			size;

	op = 0;
	if( dig->hw_format & DIG_F_STEREO_MASK )
	{
		op |= M_DEST_STEREO;
		if( S->flags & DIG_PCM_ORDER )
			op |= M_ORDER;
	}

	if( S->format & DIG_F_STEREO_MASK )
		op |= M_SRC_STEREO;

	if( S->format & ( DIG_F_16BITS_MASK | DIG_F_ADPCM_MASK ) )
		op |= M_SRC_16;

	if( ( ( op & M_SRC_STEREO ) && !( op & M_DEST_STEREO ) ) || S->left_scale != 2047 || S->right_scale != 2047 )
		op |= M_VOL_SCALING;

	playback_ratio = (S32)( ( (F32)S->playback_rate * 65536.0F ) / dig->DMA_rate );

	if( playback_ratio > 65536 + AIL_preference[DIG_RESAMPLING_TOLERANCE] || playback_ratio < 65536 - AIL_preference[DIG_RESAMPLING_TOLERANCE] )
		op |= M_RESAMPLE;

	// How much source this buffer's rest needs, at 16 bits.
	src_rate = ( ( S->format & DIG_F_STEREO_MASK ) ? 4 : 2 ) * S->playback_rate;
	dest_rate = DIG_frame_size( dig->hw_format ) * S->driver->DMA_rate;
	left = S->driver->hardware_buffer_size - dest_offset / ( S->driver->build_size / S->driver->hardware_buffer_size );
	needed = ( (S32)( (F32)left * src_rate / dest_rate ) + 3 ) & ~3;
	if( !needed )
		needed = 4;
	if( S->driver->decode_buffer_size < needed )
		needed = S->driver->decode_buffer_size;

	if( S->pipeline[DP_ASI_DECODER].active )
	{
		needed = S->pipeline[DP_ASI_DECODER].TYPE.ASI.process( S->pipeline[DP_ASI_DECODER].TYPE.ASI.stream, S->driver->decode_buffer, needed );
		src = S->driver->decode_buffer;
		src_end = (U8*)src + needed;
	}
	else
	{
		void*		decode_dest;
		const void*	decode_src;

		src = (U8*)S->start[S->current_buffer] + S->pos[S->current_buffer];
		src_end = (U8*)src + avail;

		if( S->format & DIG_F_ADPCM_MASK )
		{
			decode_src = src;
			decode_dest = S->driver->decode_buffer;

			if( S->format & DIG_F_STEREO_MASK )
				DecodeADPCM_STEREO( &decode_dest, &decode_src, needed, avail, &S->adpcm );
			else
				DecodeADPCM_MONO( &decode_dest, &decode_src, needed, avail, &S->adpcm );

			src = S->driver->decode_buffer;
			src_end = decode_dest;
			S->pos[S->current_buffer] = (U8*)decode_src - (U8*)S->start[S->current_buffer];
		}
	}

	dest = (S32*)( (U8*)S->driver->build_buffer + dest_offset );
	size = S->driver->build_size;
	dest_end = (S32*)( (U8*)S->driver->build_buffer + size );

	if( (U8*)dest_end - (U8*)dest <= 0 || (U8*)src_end - (U8*)src <= 0 )
		return size;

	if( AIL_preference[DIG_ENABLE_RESAMPLE_FILTER] )
		op |= M_FILTER;

	if( S->playback_rate == S->driver->DMA_rate )
		op &= ~M_FILTER;

	if( S->driver->reverb_buffer_size )
		SS_reverb( S, src, S->src_fract, src_end, dest, dest_end, playback_ratio, op );

	f_src = src;
	f_fract = S->src_fract;
	f_dest = dest;
	f_left = S->left_val;
	f_right = S->right_val;

	if( !S->pipeline[DP_FILTER].active )
		goto merge;

	F = S->pipeline[DP_FILTER].TYPE.FLT.provider;
	if( F->sample_process( S->pipeline[DP_FILTER].TYPE.FLT.sample_state, &f_src, &f_fract, src_end, &f_dest, dest_end, &f_left, &f_right, playback_ratio, S->left_scale, S->right_scale, S->base_scale, &S->pipeline[DP_MERGE].TYPE, op ) )
	{
merge:
		S->pipeline[DP_MERGE].TYPE.MIX.merge( &src, &S->src_fract, src_end, &dest, dest_end, &S->left_val, &S->right_val, playback_ratio, S->left_scale, S->right_scale, op, S->driver->use_MMX );
	}
	else
	{
		src = f_src;
		S->src_fract = f_fract;
		dest = f_dest;
		S->left_val = f_left;
		S->right_val = f_right;
	}

	if( !S->pipeline[DP_ASI_DECODER].active && !( S->format & DIG_F_ADPCM_MASK ) )
		S->pos[S->current_buffer] = (U8*)src - (U8*)S->start[S->current_buffer];

	return (U8*)dest - (U8*)S->driver->build_buffer;
}

/*-----------------------------------------------------------------------------
	The service.
-----------------------------------------------------------------------------*/

// Nesting of the driver service and of AIL_serve.
static volatile S32 service_nest;
static S32 serve_nest;

// Counts services, to check the waveOut buffers every eighth.
static S32 service_count;

// The mix loop keeps its place here.
static S32 mix_count;
static HSAMPLE mix_sample;
static S32 mix_active;

// The buffer the waveOut service is filling.
static WAVEHDR* serve_hdr;
static S32 serve_index;

HDIGDRIVER DIG_primary_driver;

static void DIG_serve_waveOut( void );
static void DIG_mix( HDIGDRIVER dig, void* dest );

// Keeps the output running while the application sits in its message loop.
// FUNCTION: MSS32 0x21113680
static void CALLBACK foreground_timer( HWND wnd, UINT msg, UINT id, DWORD time )
{
	IN_AIL;
	AIL_API_serve();
	OUT_AIL;
}

// A driver's timer: refills whatever output has been played.
// FUNCTION: MSS32 0x211136e0
static void AILCALLBACK DIG_serve( U32 user )
{
	HDIGDRIVER	dig;
	S32			frag;
	S32			now;
	S32			ahead;
	S32			max;
	HRESULT		result;
	S32			size;
	S32			offset;

	NAMED_SYMBOLS_256

	if( DS_shutting_down )
		return;

	dig = (HDIGDRIVER)user;
	if( !dig->playing )
		return;

	__asm lock inc service_nest

	if( service_nest == 1 )
	{
		__asm lock inc in_background

		if( AIL_preference[DIG_USE_WAVEOUT] )
		{
			// Fill the buffers waveOut has handed back, four ahead.
			while( dig->return_tail != dig->return_head )
			{
				serve_index = dig->return_tail;
				serve_hdr = dig->return_list[serve_index];
				serve_index = ( serve_index + 1 ) % dig->n_buffers;
				dig->return_tail = serve_index;

				serve_hdr = HDR_NEXT( serve_hdr );
				serve_hdr = HDR_NEXT( serve_hdr );
				serve_hdr = HDR_NEXT( serve_hdr );
				serve_hdr = HDR_NEXT( serve_hdr );

				DIG_mix( dig, serve_hdr->lpData );
			}
		}
		else
		{
			DWORD	play;
			DWORD	write;

			DS_lock();
			dig->lpDSplay->lpVtbl->GetCurrentPosition( dig->lpDSplay, &play, &write );
			DS_unlock();

			frag = write / dig->DS_frag_size + 1;

			if( frag < dig->DS_last_write )
				dig->DS_last_frag = dig->DS_last_frag % dig->DS_frag_cnt;

			dig->DS_last_write = frag;

			now = AIL_ms_count();

			if( (S32)( now - dig->DS_last_timer ) > dig->DS_skip_time || dig->DS_last_frag < frag )
			{
				ahead = 0;
				dig->DS_last_frag = frag;
			}
			else
			{
				ahead = dig->DS_last_frag - frag;
			}

			dig->DS_last_timer = now;

			max = AIL_preference[DIG_DS_MIX_FRAGMENT_CNT];
			if( max >= dig->DS_frag_cnt )
				max = dig->DS_frag_cnt - 1;

			for( ; ahead < max; ahead++ )
			{
				{
					DWORD	n1;
					void*	p2;
					DWORD	n2;

					size = dig->DS_frag_size;
					offset = ( ( dig->DS_frag_cnt + dig->DS_last_frag ) % dig->DS_frag_cnt ) * size;

					DS_lock();
					result = dig->lpDSplay->lpVtbl->Lock( dig->lpDSplay, offset, size, (void**)&user, &n1, &p2, &n2, 0 );
					DS_unlock();

					if( result == DSERR_BUFFERLOST )
					{
						DS_lock();
						dig->lpDSplay->lpVtbl->Restore( dig->lpDSplay );
						DS_unlock();
					}
					else if( result == DS_OK )
					{
						DIG_mix( dig, (void*)user );
						DS_lock();
						dig->lpDSplay->lpVtbl->Unlock( dig->lpDSplay, (void*)user, n1, p2, n2 );
						DS_unlock();
					}

					dig->DS_last_frag++;
				}
			}
		}

		__asm lock dec in_background
	}

	__asm lock dec service_nest

	if( !( service_count++ & 7 ) )
		DIG_serve_waveOut();
}

static void DIG_flush( HDIGDRIVER dig );
static void DIG_copy( HDIGDRIVER dig, void* dest );
static void DIG_stop( HDIGDRIVER dig );

// Mixes every playing sample into one output buffer.
// FUNCTION: MSS32 0x21113940
static void DIG_mix( HDIGDRIVER dig, void* dest )
{
	U32 start;
	U32 end;

	start = AIL_us_count();

	DIG_flush( dig );

	mix_active = 0;
	for( mix_count = dig->n_samples, mix_sample = dig->samples; mix_count; mix_count--, mix_sample++ )
	{
		if( mix_sample->status == SMP_PLAYING )
		{
			mix_active++;
			SS_serve( mix_sample );
		}
	}

	dig->n_active_samples = mix_active;

	DIG_copy( dig, dest );

	// Stop waveOut after a few silent buffers.
	if( dig->n_active_samples )
		dig->quiet = 0;
	else if( dig->quiet++ == 3 && dig->reset_works && AIL_preference[DIG_USE_WAVEOUT] )
		DIG_stop( dig );

	end = AIL_us_count();
	if( end < start )
		dig->us_count += end - start - 1;
	else
		dig->us_count += end - start;

	if( dig->us_count > 10000000 )
	{
		dig->ms_count += dig->us_count / 1000;
		dig->us_count %= 1000;
	}
}

// FUNCTION: MSS32 0x21113a40
static void DIG_stop( HDIGDRIVER dig )
{
	if( dig->playing )
	{
		// A callback cannot stop waveOut; the next service does.
		if( !AIL_background() )
		{
			dig->playing = 0;
			WOM_reset( dig, dig->hWaveOut );
		}
		else
		{
			dig->stop_pending = 1;
		}
	}
}

// FUNCTION: MSS32 0x21113a70
static void DIG_flush( HDIGDRIVER dig )
{
	dig->pipeline[DP_FLUSH].TYPE.MIX.flush( dig->build_buffer, dig->build_size, 0, 0, dig->use_MMX );
	FLT_call_premix_processors( dig );
}

// Adds the reverb into the mix and converts it to the output format.
// FUNCTION: MSS32 0x21113aa0
static void DIG_copy( HDIGDRIVER dig, void* dest )
{
	S32*	reverb;
	S32*	build;
	U32		i;

	if( dig->reverb_buffer_size )
	{
		reverb = (S32*)( (U8*)dig->reverb_buffer + dig->reverb_buffer_position );
		build = dig->build_buffer;

		for( i = (U32)dig->build_size / 4; i--; )
			build[i] += reverb[i];

		memset( reverb, 0, dig->build_size );

		dig->reverb_buffer_position += dig->build_size;
		if( dig->reverb_buffer_position >= dig->reverb_buffer_size )
			dig->reverb_buffer_position = 0;
	}

	FLT_call_postmix_processors( dig );

	dig->pipeline[DP_COPY].TYPE.MIX.copy( dig->build_buffer, dig->build_size, dest, dig->hw_format, dig->use_MMX );
}

// Restarts stopped waveOut drivers and sends the buffers the mix has filled.
// FUNCTION: MSS32 0x21113b50
static void DIG_serve_waveOut( void )
{
	HDIGDRIVER	dig;
	WAVEHDR*	hdr;
	WAVEHDR*	first;
	WAVEHDR*	start;

	if( DS_shutting_down || !AIL_preference[DIG_USE_WAVEOUT] )
		return;

	__asm lock inc service_nest

	if( service_nest == 1 )
	{
		AIL_lock();

		dig = DIG_first;
		while( dig )
		{
			if( dig->stop_pending )
			{
				dig->stop_pending = 0;
				dig->playing = 0;
				WOM_reset( dig, dig->hWaveOut );
			}

			if( !dig->playing )
			{
				dig = dig->next;
				continue;
			}

			// With every buffer back, start over by filling all of them.
			first = dig->first;
			hdr = dig->first;
			start = hdr;
			while( ( hdr->dwFlags & WHDR_DONE ) || ( ((HDR_USER*)hdr->dwUser)->flags & 1 ) )
			{
				hdr = HDR_NEXT( hdr );
				if( hdr == start )
					break;
			}

			if( ( hdr->dwFlags & WHDR_DONE ) || ( ((HDR_USER*)hdr->dwUser)->flags & 1 ) )
			{
				DIG_mix( dig, first->lpData );
				hdr = HDR_NEXT( first );
				DIG_mix( dig, hdr->lpData );
				hdr = HDR_NEXT( hdr );
				DIG_mix( dig, hdr->lpData );
				DIG_mix( dig, HDR_NEXT( hdr )->lpData );

				hdr = dig->first;
			}

			// Send the filled ones, in order.
			start = hdr;
			while( !( hdr->dwFlags & WHDR_DONE ) && !( ((HDR_USER*)hdr->dwUser)->flags & 1 ) )
			{
				hdr = HDR_NEXT( hdr );
				if( hdr == start )
					break;
			}

			start = hdr;
			do
			{
				if( !( hdr->dwFlags & WHDR_DONE ) && !( ((HDR_USER*)hdr->dwUser)->flags & 1 ) )
					break;

				((HDR_USER*)hdr->dwUser)->flags &= ~1;
				WOM_write( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
				hdr = HDR_NEXT( hdr );
			}
			while( hdr != start );

			dig = dig->next;
		}

		AIL_unlock();
	}

	__asm lock dec service_nest
}

// waveOut hands a played buffer back.
// FUNCTION: MSS32 0x21113c90
static void CALLBACK waveOut_callback( HWAVEOUT hwo, UINT msg, DWORD instance, DWORD param1, DWORD param2 )
{
	WAVEHDR*	hdr;
	HDIGDRIVER	dig;
	U32			head;

	AIL_lock();
	IN_AIL;

	if( msg == WOM_DONE )
	{
		if( !AIL_preference[AIL_LOCK_PROTECTION] || SuspendThread( timer_thread_handle ) != 0xFFFFFFFF )
		{
			hdr = (WAVEHDR*)param1;
			if( hdr->dwUser )
			{
				dig = ((HDR_USER*)hdr->dwUser)->owner;
				if( dig->playing )
				{
					head = dig->return_head;
					dig->return_list[head] = hdr;
					dig->return_head = ( head + 1 ) % (U32)dig->n_buffers;
				}
			}

			if( AIL_preference[AIL_LOCK_PROTECTION] )
				ResumeThread( timer_thread_handle );
		}
	}

	OUT_AIL;
	AIL_unlock();
}

/*-----------------------------------------------------------------------------
	Opening and closing drivers.
-----------------------------------------------------------------------------*/

// What AIL_waveOutOpen's Reset entry in WIN.INI said.
static char reset_string[128];

// FUNCTION: MSS32 0x21113d50
S32 AILCALL AIL_API_waveOutOpen( HDIGDRIVER* drvr, LPHWAVEOUT* lphWaveOut, S32 wDeviceID, LPPCMWAVEFORMAT lpFormat )
{
	HDIGDRIVER			dig;
	S32					result;
	U32					silence;
	LPWAVEHDR volatile	hdr;
	LPWAVEHDR volatile	next;
	U32					start;
	U32					elapsed;
	U32					total;
	WAVEHDR**			link;
	HPROVIDER			mixer;
	S32					i;
	HWAVEOUT*			hwo;
	S32					ch;

	NAMED_SYMBOLS_16 NAMED_SYMBOLS_16

	if( lpFormat )
	{
		if( lpFormat->wf.wFormatTag != WAVE_FORMAT_PCM )
		{
			AIL_set_error( "Non-PCM wave data type not supported." );
			return 1;
		}

		if( lpFormat->wf.nChannels < 1 || lpFormat->wf.nChannels > 2 ||
			( lpFormat->wBitsPerSample != 8 && lpFormat->wBitsPerSample != 16 ) )
		{
			AIL_set_error( "Unsupported PCM data format." );
			return 1;
		}
	}

	dig = (HDIGDRIVER)AIL_mem_alloc_lock( sizeof(struct _DIG_DRIVER) );
	if( !dig )
	{
		AIL_set_error( "Could not allocate memory for driver descriptor." );
		return 7;
	}

	memset( dig, 0, sizeof(struct _DIG_DRIVER) );
	memcpy( dig->tag, "HDIG", 4 );
	*drvr = dig;

	dig->use_MMX = AIL_MMX_available();

	if( lpFormat )
	{
		dig->wformat = *lpFormat;
		dig->no_wom_done = 0;
	}
	else
	{
		// No format given: let DirectSound pick one, starting from this.
		dig->wformat.wf.wFormatTag = WAVE_FORMAT_PCM;
		dig->wformat.wf.nChannels = 2;
		dig->wformat.wf.nSamplesPerSec = 22050;
		dig->wformat.wf.nBlockAlign = 2;
		dig->wformat.wBitsPerSample = 8;
		dig->no_wom_done = 1;
	}

	dig->deviceID = wDeviceID;

	hwo = &dig->hWaveOut;
	result = WOM_open( dig, hwo, wDeviceID, (LPWAVEFORMATEX)&dig->wformat, (DWORD)waveOut_callback, 0, CALLBACK_FUNCTION );
	if( result )
	{
		AIL_set_error( "waveOutOpen() failed." );
		AIL_mem_free_lock( dig );
		return result;
	}

	if( lphWaveOut )
		*lphWaveOut = hwo;

	dig->stop_pending = 0;
	dig->playing = 0;
	dig->released = 0;
	dig->quiet = 0;

	// Some drivers hang on waveOutReset; WIN.INI can say which.
	dig->reset_works = 1;
	GetProfileStringA( "MSS", "Reset", "None", reset_string, sizeof(reset_string) );
	if( !AIL_strnicmp( reset_string, "1", 1 ) )
		dig->reset_works = 1;
	if( !AIL_strnicmp( reset_string, "0", 1 ) )
		dig->reset_works = 0;

	dig->DMA_rate = dig->wformat.wf.nSamplesPerSec;
	dig->channels = dig->wformat.wf.nChannels;
	dig->bytes_per_channel = dig->wformat.wBitsPerSample / 8;

	if( dig->bytes_per_channel == 1 )
	{
		silence = 0x80808080;
		dig->bits16 = 0;
		if( dig->channels == 1 )
			dig->hw_format = DIG_F_MONO_8;
		else
			dig->hw_format = DIG_F_STEREO_8;
	}
	else
	{
		silence = 0;
		dig->bits16 = 1;
		if( dig->channels == 1 )
			dig->hw_format = DIG_F_MONO_16;
		else
			dig->hw_format = DIG_F_STEREO_16;
	}

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		// Time one tiny buffer to see how long the device takes to hand a
		// buffer back, and make the buffers that much longer.
		hdr = (LPWAVEHDR)AIL_mem_alloc_lock( sizeof(WAVEHDR) );
		if( !hdr )
		{
			AIL_set_error( "Could not allocate memory for test WAVEHDR." );
			WOM_close( dig, dig->hWaveOut );
			AIL_mem_free_lock( dig );
			return 7;
		}

		hdr->lpData = (LPSTR)&silence;
		hdr->dwBufferLength = 4;
		hdr->dwFlags = 0;
		hdr->dwLoops = 0;
		hdr->dwUser = 0;

		WOM_prepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );

		__asm lock inc DS_shutting_down

		WOM_write( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
		while( !( hdr->dwFlags & WHDR_DONE ) )
			;

		WOM_reset( dig, dig->hWaveOut );
		OUT_AIL;
		Sleep( 1 );
		IN_AIL;

		do
		{
			start = AIL_ms_count();
			WOM_write( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
			while( !( hdr->dwFlags & WHDR_DONE ) )
				;
			elapsed = AIL_ms_count() - start;
		}
		while( elapsed > 2000 );

		if( elapsed < 20 )
			elapsed = 20;

		WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
		WOM_reset( dig, dig->hWaveOut );
		OUT_AIL;
		Sleep( 1 );
		IN_AIL;

		__asm lock dec DS_shutting_down

		AIL_mem_free_lock( hdr );

		ch = dig->channels;
		total = dig->wformat.wf.nSamplesPerSec * elapsed;
		do
		{
			total += dig->wformat.wf.nSamplesPerSec * 5;
			dig->frames_per_buffer = ( total / 1000 + 3 ) & ~3;
			dig->samples_per_buffer = ch * dig->frames_per_buffer;
			dig->hardware_buffer_size = dig->bytes_per_channel * dig->samples_per_buffer;
		}
		while( dig->hardware_buffer_size < AIL_preference[DIG_MIN_CHAIN_ELEMENT_SIZE] );
	}
	else
	{
		dig->hardware_buffer_size = dig->DS_frag_size;
		dig->samples_per_buffer = dig->DS_frag_size / dig->bytes_per_channel;
		dig->frames_per_buffer = dig->samples_per_buffer / dig->channels;
	}

	dig->build_size = dig->samples_per_buffer * 4;
	dig->build_buffer = (S32*)AIL_mem_alloc_lock( dig->build_size );
	if( !dig->build_buffer )
	{
		AIL_set_error( "Could not allocate build buffer." );
		goto fail_close_hwo;
	}

	dig->decode_buffer_size = AIL_preference[DIG_DECODE_BUFFER_SIZE];
	dig->decode_buffer = AIL_mem_alloc_lock( dig->decode_buffer_size );
	if( !dig->decode_buffer )
	{
		AIL_set_error( "Could not allocate decode buffer." );
		WOM_close( dig, dig->hWaveOut );
		AIL_mem_free_lock( dig->build_buffer );
		AIL_mem_free_lock( dig );
		goto no_memory;
	}

	dig->reverb_buffer_size = AIL_preference[DIG_REVERB_BUFFER_SIZE];
	dig->reverb_buffer_position = 0;
	if( !dig->reverb_buffer_size )
	{
		dig->reverb_buffer = 0;
	}
	else
	{
		dig->reverb_buffer_size = ( ( dig->reverb_buffer_size + dig->build_size - 1 ) / dig->build_size ) * dig->build_size;
		dig->reverb_buffer = AIL_mem_alloc_lock( dig->reverb_buffer_size );
		if( !dig->reverb_buffer )
		{
			AIL_set_error( "Could not allocate reverb buffer." );
			WOM_close( dig, dig->hWaveOut );
			AIL_mem_free_lock( dig->build_buffer );
			AIL_mem_free_lock( dig->decode_buffer );
			AIL_mem_free_lock( dig );
			return 7;
		}
		memset( dig->reverb_buffer, 0, dig->reverb_buffer_size );
	}

	dig->n_samples = AIL_get_preference( DIG_MIXER_CHANNELS );
	dig->n_active_samples = 0;
	dig->master_volume = 127;

	dig->samples = (HSAMPLE)AIL_mem_alloc_lock( dig->n_samples * sizeof(struct _SAMPLE) );
	if( !dig->samples )
	{
		AIL_set_error( "Could not allocate SAMPLE structures." );
		AIL_mem_free_lock( dig->build_buffer );
		AIL_mem_free_lock( dig->decode_buffer );
		if( dig->reverb_buffer_size )
			AIL_mem_free_lock( dig->reverb_buffer );
		goto fail_close_hwo;
	}

	for( i = 0; i < dig->n_samples; i++ )
	{
		memset( &dig->samples[i], 0, sizeof(struct _SAMPLE) );
		memcpy( dig->samples[i].tag, "HSAM", 4 );
		dig->samples[i].status = SMP_FREE;
		dig->samples[i].driver = dig;
	}

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		dig->n_buffers = AIL_get_preference( DIG_OUTPUT_BUFFER_SIZE ) / dig->hardware_buffer_size;
		if( dig->n_buffers < 4 )
			dig->n_buffers = 4;

		dig->return_list = (WAVEHDR**)AIL_mem_alloc_lock( dig->n_buffers * sizeof(WAVEHDR*) );
		dig->return_head = 0;
		dig->return_tail = 0;

		// The headers, linked into a ring through their user data.
		link = &dig->first;
		for( i = 0; i < dig->n_buffers; i++ )
		{
			hdr = (LPWAVEHDR)AIL_mem_alloc_lock( sizeof(WAVEHDR) );
			*link = hdr;
			if( !hdr )
			{
				AIL_set_error( "Could not allocate WAVEHDR structures." );
				i = -1;
				break;
			}

			hdr->dwUser = (DWORD)AIL_mem_alloc_lock( sizeof(HDR_USER) );
			if( !hdr->dwUser )
			{
				AIL_set_error( "Could not allocate HDR_USER structures." );
				i = -1;
				break;
			}

			((HDR_USER*)hdr->dwUser)->owner = dig;
			link = &((HDR_USER*)hdr->dwUser)->next;
		}

		if( i == -1 )
		{
			hdr = dig->first;
			while( hdr )
			{
				if( !hdr->dwUser )
				{
					AIL_mem_free_lock( hdr );
					break;
				}

				next = HDR_NEXT( hdr );
				AIL_mem_free_lock( (void*)hdr->dwUser );
				AIL_mem_free_lock( hdr );
				hdr = next;
			}

			AIL_mem_free_lock( dig->return_list );
			AIL_mem_free_lock( dig->samples );
			AIL_mem_free_lock( dig->build_buffer );
			AIL_mem_free_lock( dig->decode_buffer );
			if( dig->reverb_buffer_size )
				AIL_mem_free_lock( dig->reverb_buffer );
			goto fail_close_hwo;
		}

		*link = dig->first;

		hdr = dig->first;
		for( i = 0; i < dig->n_buffers; i++ )
		{
			hdr->lpData = (LPSTR)AIL_mem_alloc_lock( dig->hardware_buffer_size );
			if( !hdr->lpData )
			{
				AIL_set_error( "Could not allocate output buffer." );
				i = -1;
				break;
			}

			hdr->dwBufferLength = dig->hardware_buffer_size;
			hdr->dwFlags = 0;
			hdr->dwLoops = 0;

			WOM_prepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );

			hdr = HDR_NEXT( hdr );
		}

		if( i == -1 )
		{
			hdr = dig->first;
			for( i = 0; i < dig->n_buffers; i++ )
			{
				if( hdr->lpData )
				{
					WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
					AIL_mem_free_lock( hdr->lpData );
				}

				next = HDR_NEXT( hdr );
				AIL_mem_free_lock( (void*)hdr->dwUser );
				AIL_mem_free_lock( hdr );
				hdr = next;
			}

			AIL_mem_free_lock( dig->return_list );
			AIL_mem_free_lock( dig->samples );
			AIL_mem_free_lock( dig->build_buffer );
			AIL_mem_free_lock( dig->decode_buffer );
			if( dig->reverb_buffer_size )
				AIL_mem_free_lock( dig->reverb_buffer );
			goto fail_close_hwo;
		}
	}

	// The first driver also gets the foreground timer.
	if( DIG_first )
	{
		dig->next = DIG_first;
	}
	else
	{
		dig->next = 0;
		AIL_primary_digital_driver( dig );

		dig->foreground_timer = SetTimer( 0, 0, 50, (TIMERPROC)foreground_timer );
		if( !dig->foreground_timer )
		{
			if( !DIG_first )
				AIL_release_timer_handle( dig->timer );

			if( AIL_preference[DIG_USE_WAVEOUT] )
			{
				hdr = dig->first;
				for( i = 0; i < dig->n_buffers; i++ )
				{
					WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
					AIL_mem_free_lock( hdr->lpData );
					next = HDR_NEXT( hdr );
					AIL_mem_free_lock( (void*)hdr->dwUser );
					AIL_mem_free_lock( hdr );
					hdr = next;
				}

				AIL_mem_free_lock( dig->return_list );
			}

			AIL_mem_free_lock( dig->samples );
			AIL_mem_free_lock( dig->build_buffer );
			AIL_mem_free_lock( dig->decode_buffer );
			if( dig->reverb_buffer_size )
				AIL_mem_free_lock( dig->reverb_buffer );
			WOM_close( dig, dig->hWaveOut );
			AIL_mem_free_lock( dig );
			return 1;
		}
	}

	DIG_first = dig;

	dig->timer = AIL_register_timer( DIG_serve );
	if( dig->timer == -1 )
	{
		AIL_set_error( "Out of timer handles." );

		if( AIL_preference[DIG_USE_WAVEOUT] )
		{
			hdr = dig->first;
			for( i = 0; i < dig->n_buffers; i++ )
			{
				WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
				AIL_mem_free_lock( hdr->lpData );
				next = HDR_NEXT( hdr );
				AIL_mem_free_lock( (void*)hdr->dwUser );
				AIL_mem_free_lock( hdr );
				hdr = next;
			}

			AIL_mem_free_lock( dig->return_list );
		}

		KillTimer( 0, dig->foreground_timer );
		AIL_mem_free_lock( dig->samples );
		AIL_mem_free_lock( dig->build_buffer );
		AIL_mem_free_lock( dig->decode_buffer );
		if( dig->reverb_buffer_size )
			AIL_mem_free_lock( dig->reverb_buffer );
		WOM_close( dig, dig->hWaveOut );
		AIL_mem_free_lock( dig );
		return 1;
	}

	for( i = 0; i < N_DIGDRV_STAGES; i++ )
		dig->pipeline[i].active = 0;

	RIB_enumerate_providers( "MSS mixer services", 0, &mixer );

	AIL_set_digital_driver_processor( dig, DP_DEFAULT_FILTER, 0 );
	AIL_set_digital_driver_processor( dig, DP_DEFAULT_MERGE, mixer );
	AIL_set_digital_driver_processor( dig, DP_FLUSH, mixer );
	AIL_set_digital_driver_processor( dig, DP_COPY, mixer );

	AIL_set_timer_frequency( dig->timer, 100 );
	AIL_set_timer_user( dig->timer, (U32)dig );
	AIL_start_timer( dig->timer );

	return 0;

fail_close_hwo:
	WOM_close( dig, dig->hWaveOut );
	AIL_mem_free_lock( dig );
no_memory:
	return 7;
}

// FUNCTION: MSS32 0x21114820
void AILCALL AIL_API_waveOutClose( HDIGDRIVER dig )
{
	HDIGDRIVER	prev;
	HDIGDRIVER	cur;
	WAVEHDR*	hdr;
	WAVEHDR*	next;
	S32			i;

	if( !dig || !DIG_first )
		return;

	stream_release_driver( dig );

	__asm lock inc DS_shutting_down

	if( !dig->released )
		DIG_stop( dig );

	for( i = 0; i < dig->n_samples; i++ )
	{
		if( dig->samples[i].status != SMP_FREE )
			AIL_release_sample_handle( &dig->samples[i] );
	}

	FLT_close_driver_filters( dig );

	AIL_release_timer_handle( dig->timer );

	if( dig == DIG_first )
	{
		DIG_first = dig->next;
		if( !DIG_first )
			KillTimer( 0, dig->foreground_timer );
	}
	else
	{
		prev = DIG_first;
		cur = prev->next;
		while( cur != dig )
		{
			if( !cur )
			{
				__asm lock dec DS_shutting_down
				return;
			}

			prev = cur;
			cur = cur->next;
		}

		prev->next = cur->next;
	}

	if( !dig->released )
		WOM_reset( dig, dig->hWaveOut );

	OUT_AIL;
	Sleep( 1 );
	IN_AIL;

	if( AIL_preference[DIG_USE_WAVEOUT] )
	{
		hdr = dig->first;
		for( i = 0; i < dig->n_buffers; i++ )
		{
			if( !dig->released )
				WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );

			AIL_mem_free_lock( hdr->lpData );
			next = HDR_NEXT( hdr );
			AIL_mem_free_lock( (void*)hdr->dwUser );
			AIL_mem_free_lock( hdr );
			hdr = next;
		}
	}

	if( !dig->released )
		WOM_close( dig, dig->hWaveOut );

	if( AIL_preference[DIG_USE_WAVEOUT] )
		AIL_mem_free_lock( dig->return_list );

	AIL_mem_free_lock( dig->samples );
	AIL_mem_free_lock( dig->build_buffer );
	AIL_mem_free_lock( dig->decode_buffer );
	if( dig->reverb_buffer_size )
		AIL_mem_free_lock( dig->reverb_buffer );

	__asm lock dec DS_shutting_down

	AIL_mem_free_lock( dig );

	OUT_AIL;
	Sleep( 1 );
	IN_AIL;
}

// Gives the output device up (to another application), keeping the
// driver's state.
// FUNCTION: MSS32 0x21114a80
S32 AILCALL AIL_API_digital_handle_release( HDIGDRIVER dig )
{
	WAVEHDR*	hdr;
	S32			i;

	if( ( dig || ( dig = DIG_primary_driver ) || ( dig = DIG_first ) ) && DIG_first )
	{
		if( dig->released )
			return 1;

		__asm lock inc DS_shutting_down

		DIG_stop( dig );
		WOM_reset( dig, dig->hWaveOut );

		OUT_AIL;
		Sleep( 1 );
		IN_AIL;

		for( i = 0; i < dig->n_samples; i++ )
		{
			if( dig->samples[i].status == SMP_PLAYING )
				dig->samples[i].status = SMP_PLAYINGBUTRELEASED;
		}

		if( AIL_preference[DIG_USE_WAVEOUT] )
		{
			hdr = dig->first;
			for( i = 0; i < dig->n_buffers; i++ )
			{
				WOM_unprepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
				hdr = HDR_NEXT( hdr );
			}
		}

		WOM_close( dig, dig->hWaveOut );

		dig->hWaveOut = 0;
		dig->released = 1;
		dig->playing = 0;

		__asm lock dec DS_shutting_down

		OUT_AIL;
		Sleep( 1 );
		IN_AIL;

		return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x21114c10
S32 AILCALL AIL_API_digital_handle_reacquire( HDIGDRIVER dig )
{
	WAVEHDR*	hdr;
	S32			i;
	S32			j = 0;
	S32			restart = 0;

	if( ( dig || ( dig = DIG_primary_driver ) || ( dig = DIG_first ) ) && DIG_first )
	{
		if( !dig->released )
			return 1;

		__asm lock inc DS_shutting_down

		if( WOM_open( dig, &dig->hWaveOut, dig->deviceID, (LPWAVEFORMATEX)&dig->wformat, (DWORD)waveOut_callback, 0, CALLBACK_FUNCTION ) )
		{
			AIL_set_error( "waveOutOpen() failed." );
			__asm lock dec DS_shutting_down
			return 0;
		}

		for( i = 0; i < dig->n_samples; i++ )
		{
			if( dig->samples[i].status == SMP_PLAYINGBUTRELEASED )
			{
				dig->samples[i].status = SMP_PLAYING;
				restart = 1;
			}
		}

		if( AIL_preference[DIG_USE_WAVEOUT] )
		{
			hdr = dig->first;
			for( ; j < dig->n_buffers; j++ )
			{
				WOM_prepare_header( dig, dig->hWaveOut, hdr, sizeof(WAVEHDR) );
				hdr = HDR_NEXT( hdr );
			}
		}

		dig->released = 0;

		if( restart )
			DIG_start( dig );

		__asm lock dec DS_shutting_down

		return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x21114d30
void AILCALL AIL_API_serve( void )
{
	HDIGDRIVER dig;

	__asm lock inc serve_nest

	if( serve_nest == 1 )
	{
		if( AIL_preference[DIG_USE_WAVEOUT] == 1 )
			DIG_serve_waveOut();

		stream_background();
	}

	__asm lock dec serve_nest

	for( dig = DIG_first; dig; dig = dig->next )
		DIG_serve( (U32)dig );
}

/*-----------------------------------------------------------------------------
	Samples.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21114d80
S32 AILCALL AIL_API_active_sample_count( HDIGDRIVER dig )
{
	S32 i;
	S32 n = 0;

	for( i = 0; i < dig->n_samples; i++ )
	{
		if( dig->samples[i].status == SMP_PLAYING || dig->samples[i].status == SMP_PLAYINGBUTRELEASED )
			n++;
	}

	return n;
}

// FUNCTION: MSS32 0x21114db0
HSAMPLE AILCALL AIL_API_allocate_sample_handle( HDIGDRIVER dig )
{
	S32		i;
	HSAMPLE	S;

	if( !dig )
		return 0;

	AIL_lock();

	for( i = 0; i < dig->n_samples; i++ )
	{
		if( dig->samples[i].status == SMP_FREE )
			break;
	}

	if( i == dig->n_samples )
	{
		AIL_set_error( "Out of sample handles." );
		AIL_unlock();
		return 0;
	}

	S = &dig->samples[i];
	AIL_init_sample( S );

	AIL_unlock();
	return S;
}

// FUNCTION: MSS32 0x21114e20
void AILCALL AIL_API_release_sample_handle( HSAMPLE S )
{
	if( S )
	{
		S->status = SMP_FREE;
		AIL_set_sample_processor( S, SAMPLE_ALL_STAGES, 0 );
	}
}

static void SS_update_volume( HSAMPLE S );

// FUNCTION: MSS32 0x21114e40
void AILCALL AIL_API_init_sample( HSAMPLE S )
{
	if( !S )
		return;

	S->status = SMP_FREE;
	AIL_set_sample_processor( S, SAMPLE_ALL_STAGES, 0 );

	S->start[0] = 0;
	S->len[0] = 0;
	S->pos[0] = 0;
	S->done[0] = 0;
	S->start[1] = 0;
	S->len[1] = 0;
	S->pos[1] = 0;
	S->done[1] = 1;
	S->left_val = 0;
	S->right_val = 0;
	S->src_fract = 0;
	S->current_buffer = 0;
	S->last_buffer = -2;
	S->starved = 1;
	S->loop_count = 1;
	S->loop_start = 0;
	S->loop_end = -1;
	S->format = DIG_F_MONO_8;
	S->flags = 0;
	S->playback_rate = 11025;
	S->volume = AIL_preference[DIG_DEFAULT_VOLUME];
	S->adpcm.blocksize = 256;
	S->adpcm.blockleft = 0;
	S->adpcm.extrasamples = 0;

	if( S->driver->hw_format == DIG_F_MONO_8 || S->driver->hw_format == DIG_F_MONO_16 )
		S->pan = 0;
	else
		S->pan = 64;

	S->SOB = 0;
	S->EOB = 0;
	S->EOS = 0;
	S->dosob = 0;
	S->doeob = 0;
	S->doeos = 0;

	S->reverb_level = 0.0F;
	S->reverb_reflect_time = 0.03F;
	S->reverb_decay_time = 1.493F;

	SS_update_volume( S );

	AIL_set_sample_processor( S, DP_MERGE, S->driver->pipeline[DP_DEFAULT_MERGE].provider );
	AIL_set_sample_processor( S, DP_FILTER, S->driver->pipeline[DP_DEFAULT_FILTER].provider );

	S->status = SMP_DONE;
}

// How loud each side is at each pan position.
static const U8 pan_table[128] =
{
	  0,   2,   4,   6,   8,  10,  12,  14,  16,  18,  20,  22,  24,  26,  28,  30,
	 32,  34,  36,  38,  40,  42,  44,  46,  48,  50,  52,  54,  56,  58,  60,  62,
	 64,  66,  68,  70,  72,  74,  76,  78,  80,  82,  84,  86,  88,  90,  92,  94,
	 96,  98, 100, 102, 104, 106, 108, 110, 112, 114, 116, 118, 120, 122, 124, 128,
	128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
	128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
	128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
	128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
};

// Works out the mixer's scales from the volume, the pan and the master
// volume.
// FUNCTION: MSS32 0x21114f50
static void SS_update_volume( HSAMPLE S )
{
	S32 volume;
	S32 pan;

	if( S->volume > 127 )
		S->volume = 127;
	else if( S->volume < 0 )
		S->volume = 0;

	if( S->pan > 127 )
		S->pan = 127;
	else if( S->pan < 0 )
		S->pan = 0;

	volume = ( S->driver->master_volume * S->volume ) / 127;
	pan = S->pan;

	if( volume < 0 )
		volume = 0;
	else if( volume > 127 )
		volume = 127;

	S->left_scale = ( pan_table[127 - pan] * volume ) / 8;
	S->right_scale = ( pan_table[pan] * volume ) / 8;

	if( S->left_scale >= 2032 )
		S->left_scale = 2047;
	if( S->right_scale >= 2032 )
		S->right_scale = 2047;

	S->base_scale = volume * 16;
	if( S->base_scale >= 2032 )
		S->base_scale = 2047;
}

// FUNCTION: MSS32 0x21115020
S32 AILCALL AIL_API_sample_status( HSAMPLE S )
{
	if( !S )
		return 0;

	return S->status;
}

// FUNCTION: MSS32 0x21115040
void AILCALL AIL_API_set_sample_adpcm_block_size( HSAMPLE S, U32 blocksize )
{
	if( S )
		S->adpcm.blocksize = blocksize;
}

// FUNCTION: MSS32 0x21115060
void AILCALL AIL_API_set_sample_address( HSAMPLE S, const void* start, U32 len )
{
	if( S )
	{
		S->start[0] = start;
		S->len[0] = len;
		S->start[1] = 0;
		S->len[1] = 0;
	}
}

// FUNCTION: MSS32 0x21115090
void AILCALL AIL_API_set_sample_type( HSAMPLE S, S32 format, U32 flags )
{
	if( !S )
		return;

	if( format != S->format || flags != S->flags )
	{
		S->format = format;
		S->flags = flags;

		if( format & DIG_F_ADPCM_MASK )
		{
			S->adpcm.blockleft = 0;
			S->adpcm.extrasamples = 0;
		}

		SS_update_volume( S );
	}
}

// FUNCTION: MSS32 0x211150e0
S32 AILCALL AIL_API_sample_playback_rate( HSAMPLE S )
{
	if( !S )
		return 0;

	return S->playback_rate;
}

// FUNCTION: MSS32 0x21115100
void AILCALL AIL_API_set_sample_playback_rate( HSAMPLE S, S32 playback_rate )
{
	if( S )
		S->playback_rate = playback_rate;
}

// FUNCTION: MSS32 0x21115120
S32 AILCALL AIL_API_sample_volume( HSAMPLE S )
{
	if( !S )
		return 0;

	return S->volume;
}

// FUNCTION: MSS32 0x21115140
void AILCALL AIL_API_set_sample_volume( HSAMPLE S, S32 volume )
{
	if( S && volume != S->volume )
	{
		S->volume = volume;
		SS_update_volume( S );
	}
}

// FUNCTION: MSS32 0x21115160
S32 AILCALL AIL_API_sample_pan( HSAMPLE S )
{
	if( !S )
		return 0;

	return S->pan;
}

// FUNCTION: MSS32 0x21115180
void AILCALL AIL_API_set_sample_pan( HSAMPLE S, S32 pan )
{
	if( S && pan != S->pan )
	{
		S->pan = pan;
		SS_update_volume( S );
	}
}

// FUNCTION: MSS32 0x211151a0
S32 AILCALL AIL_API_sample_granularity( HSAMPLE S )
{
	if( !S )
		return 0;

	if( S->pipeline[DP_ASI_DECODER].active )
		return 1;

	if( S->format == DIG_F_ADPCM_MONO_16 || S->format == DIG_F_ADPCM_STEREO_16 )
		return S->adpcm.blocksize;

	return DIG_frame_size( S->format );
}

// FUNCTION: MSS32 0x211151e0
S32 AILCALL AIL_API_sample_position( HSAMPLE S )
{
	if( !S )
		return 0;

	return S->pos[S->current_buffer];
}

// FUNCTION: MSS32 0x21115200
void AILCALL AIL_API_set_sample_position( HSAMPLE S, U32 pos )
{
	U32 granularity;

	if( !S )
		return;

	granularity = AIL_sample_granularity( S );
	pos = ( ( pos + granularity / 2 ) / granularity ) * granularity;

	if( S->format & DIG_F_ADPCM_MASK )
	{
		S->adpcm.blockleft = 0;
		S->adpcm.extrasamples = 0;
	}

	if( S->pipeline[DP_ASI_DECODER].active )
		S->pipeline[DP_ASI_DECODER].TYPE.ASI.seek( S->pipeline[DP_ASI_DECODER].TYPE.ASI.stream, -1 );

	S->pos[S->current_buffer] = pos;
}

// FUNCTION: MSS32 0x21115270
S32 AILCALL AIL_API_sample_loop_count( HSAMPLE S )
{
	if( !S )
		return -1;

	return S->loop_count;
}

// FUNCTION: MSS32 0x21115290
void AILCALL AIL_API_set_sample_loop_count( HSAMPLE S, S32 loop_count )
{
	if( S )
		S->loop_count = loop_count;
}

// FUNCTION: MSS32 0x211152b0
void AILCALL AIL_API_set_sample_loop_block( HSAMPLE S, S32 loop_start_offset, S32 loop_end_offset )
{
	U32 granularity;

	if( !S )
		return;

	granularity = AIL_sample_granularity( S );

	S->loop_start = ( ( loop_start_offset + granularity / 2 ) / granularity ) * granularity;
	S->loop_end = loop_end_offset;
}

// FUNCTION: MSS32 0x211152e0
void AILCALL AIL_API_start_sample( HSAMPLE S )
{
	if( !S || S->status == SMP_FREE )
		return;

	if( !S->len[S->current_buffer] || !S->start[S->current_buffer] )
		return;

	S->adpcm.blockleft = 0;
	S->adpcm.extrasamples = 0;
	S->pos[S->current_buffer] = 0;
	S->service_type = 1;

	if( S->driver->released )
	{
		S->status = SMP_PLAYINGBUTRELEASED;
		return;
	}

	S->status = SMP_PLAYING;
	DIG_start( S->driver );
}

// FUNCTION: MSS32 0x21115340
void AILCALL AIL_API_stop_sample( HSAMPLE S )
{
	if( S && S->status == SMP_PLAYING )
		S->status = SMP_STOPPED;
}

// FUNCTION: MSS32 0x21115360
void AILCALL AIL_API_resume_sample( HSAMPLE S )
{
	if( !S )
		return;

	if( S->status != SMP_STOPPED )
	{
		if( S->status != SMP_DONE )
			return;

		if( !S->len[S->current_buffer] || !S->start[S->current_buffer] )
			return;

		S->service_type = 1;
	}

	if( S->driver->released )
	{
		S->status = SMP_PLAYINGBUTRELEASED;
		return;
	}

	S->status = SMP_PLAYING;
	DIG_start( S->driver );
}

// FUNCTION: MSS32 0x211153c0
void AILCALL AIL_API_end_sample( HSAMPLE S )
{
	if( !S || S->status == SMP_FREE || S->status == SMP_DONE )
		return;

	S->status = SMP_DONE;
	S->starved = 1;

	if( S->EOB )
		S->EOB( S );

	if( S->EOS )
		S->EOS( S );
}

// FUNCTION: MSS32 0x21115400
AILSAMPLECB AILCALL AIL_API_register_SOB_callback( HSAMPLE S, AILSAMPLECB SOB )
{
	AILSAMPLECB old;

	if( !S )
		return 0;

	old = S->SOB;
	S->SOB = SOB;
	return old;
}

// FUNCTION: MSS32 0x21115420
AILSAMPLECB AILCALL AIL_API_register_EOB_callback( HSAMPLE S, AILSAMPLECB EOB )
{
	AILSAMPLECB old;

	if( !S )
		return 0;

	old = S->EOB;
	S->EOB = EOB;
	return old;
}

// FUNCTION: MSS32 0x21115440
AILSAMPLECB AILCALL AIL_API_register_EOS_callback( HSAMPLE S, AILSAMPLECB EOS )
{
	AILSAMPLECB old;

	if( !S )
		return 0;

	old = S->EOS;
	S->EOS = EOS;
	return old;
}

// FUNCTION: MSS32 0x21115460
void AILCALL AIL_API_set_sample_user_data( HSAMPLE S, U32 index, S32 value )
{
	if( S )
		S->user_data[index] = value;
}

// FUNCTION: MSS32 0x21115480
S32 AILCALL AIL_API_sample_user_data( HSAMPLE S, U32 index )
{
	if( !S )
		return 0;

	return S->user_data[index];
}

// FUNCTION: MSS32 0x211154a0
void AILCALL AIL_API_set_digital_master_volume( HDIGDRIVER dig, S32 master_volume )
{
	S32 i;

	dig->master_volume = master_volume;

	for( i = 0; i < dig->n_samples; i++ )
	{
		if( dig->samples[i].status != SMP_FREE )
			SS_update_volume( &dig->samples[i] );
	}
}

// FUNCTION: MSS32 0x211154e0
S32 AILCALL AIL_API_digital_master_volume( HDIGDRIVER dig )
{
	return dig->master_volume;
}

static S32 sample_nybbles( U32 format );

// FUNCTION: MSS32 0x211154f0
S32 AILCALL AIL_API_minimum_sample_buffer_size( HDIGDRIVER dig, S32 playback_rate, S32 format )
{
	S32 n;
	S32 size;
	S32 frags;

	n = sample_nybbles( format );

	// Source bytes for one output buffer, with room for the resampling
	// tolerance and a little more when the rates are not simple ratios.
	size = ( ( ( dig->hardware_buffer_size * n ) / ( dig->bytes_per_channel * dig->channels * 2 ) ) * playback_rate ) / dig->DMA_rate;
	size += ( AIL_preference[DIG_RESAMPLING_TOLERANCE] * size ) / 32768;

	if( dig->DMA_rate != playback_rate && dig->DMA_rate != playback_rate * 2 && dig->DMA_rate != playback_rate * 4 )
		size += 4;

	size = ( size + 255 ) & ~255;

	if( AIL_preference[DIG_USE_WAVEOUT] )
		return size * 4;

	frags = AIL_preference[DIG_DS_MIX_FRAGMENT_CNT];
	if( frags >= dig->DS_frag_cnt )
		frags = dig->DS_frag_cnt - 1;

	return frags * size;
}

// Twice the bytes in one frame of a sample format (ADPCM takes a nybble).
// FUNCTION: MSS32 0x21115590
static S32 sample_nybbles( U32 format )
{
	switch( format )
	{
		case DIG_F_ADPCM_MONO_16:
			return 1;
		case DIG_F_MONO_8:
		case DIG_F_ADPCM_STEREO_16:
			return 2;
		case DIG_F_MONO_16:
		case DIG_F_STEREO_8:
			return 4;
	}
	return 8;
}

// FUNCTION: MSS32 0x211155e0
void AILCALL AIL_API_load_sample_buffer( HSAMPLE S, U32 buff_num, const void* buffer, U32 len )
{
	if( !S )
		return;

	S->done[buff_num] = ( len == 0 );
	S->start[buff_num] = buffer;
	S->len[buff_num] = len;
	S->pos[buff_num] = 0;
	S->starved = 0;

	if( len && S->status != SMP_PLAYING )
	{
		S->service_type = 2;

		if( S->driver->released )
		{
			S->status = SMP_PLAYINGBUTRELEASED;
			return;
		}

		S->status = SMP_PLAYING;
		DIG_start( S->driver );
	}
}

// FUNCTION: MSS32 0x21115660
S32 AILCALL AIL_API_sample_buffer_ready( HSAMPLE S )
{

	if( !S )
		return -1;

	switch( S->last_buffer )
	{
		case -2:
			// The first call: both buffers are free.
			S->done[1] = 0;
			S->last_buffer = -1;
			return 0;

		case -1:
			S->last_buffer = S->current_buffer;
			return 1;
	}

	if( S->last_buffer == S->current_buffer )
		return -1;

	S->last_buffer = S->current_buffer;
	return S->current_buffer ^ 1;
}

// FUNCTION: MSS32 0x211156b0
void AILCALL AIL_API_digital_configuration( HDIGDRIVER dig, S32* rate, S32* format, char* string )
{
	WAVEOUTCAPSA	caps;
	UINT			id;

	if( !dig )
		return;

	if( rate )
		*rate = dig->DMA_rate;

	if( format )
		*format = dig->hw_format;

	if( string )
	{
		WOM_get_ID( dig, dig->hWaveOut, &id );
		WOM_get_dev_caps( dig, id, &caps, sizeof(caps) );

		*string = 0;
		if( AIL_preference[DIG_USE_WAVEOUT] )
			lstrcatA( string, "WaveOut - " );
		lstrcatA( string, caps.szPname );
	}
}

// FUNCTION: MSS32 0x21115730
S32 AILCALL AIL_API_sample_buffer_info( HSAMPLE S, U32* pos0, U32* len0, U32* pos1, U32* len1 )
{
	if( pos0 )
		*pos0 = S->pos[0];
	if( pos1 )
		*pos1 = S->pos[1];
	if( len0 )
		*len0 = S->len[0];
	if( len1 )
		*len1 = S->len[1];

	return S->starved;
}

// FUNCTION: MSS32 0x21115770
void AILCALL AIL_API_sample_ms_position( HSAMPLE S, S32* total_milliseconds, S32* current_milliseconds )
{
	U32 rate;
	U32 align;

	if( !S )
		return;

	// Source bytes per second.
	if( S->format & DIG_F_ADPCM_MASK )
	{
		align = 4 << ( ( S->format >> 1 ) & 1 );
		rate = ( S->playback_rate * S->adpcm.blocksize ) / ( ( ( S->adpcm.blocksize - align ) * 8 ) / align + 1 );
	}
	else if( S->pipeline[DP_ASI_DECODER].active )
	{
		rate = S->pipeline[DP_ASI_DECODER].TYPE.ASI.attribute( S->pipeline[DP_ASI_DECODER].TYPE.ASI.stream, S->pipeline[DP_ASI_DECODER].TYPE.ASI.INPUT_BIT_RATE ) / 8;
	}
	else
	{
		rate = ( sample_nybbles( S->format ) * S->playback_rate ) / 2;
	}

	if( total_milliseconds )
		*total_milliseconds = (S32)( ( (double)S->len[S->current_buffer] * 1000.0 ) / (F32)rate );

	if( current_milliseconds )
		*current_milliseconds = (S32)( ( (double)S->pos[S->current_buffer] * 1000.0 ) / (F32)rate );
}

// FUNCTION: MSS32 0x21115870
void AILCALL AIL_API_set_sample_ms_position( HSAMPLE S, S32 milliseconds )
{
	U32 rate;
	U32 align;

	if( !S )
		return;

	if( S->format & DIG_F_ADPCM_MASK )
	{
		align = 4 << ( ( S->format >> 1 ) & 1 );
		rate = ( S->playback_rate * S->adpcm.blocksize ) / ( ( ( S->adpcm.blocksize - align ) * 8 ) / align + 1 );
	}
	else if( S->pipeline[DP_ASI_DECODER].active )
	{
		rate = S->pipeline[DP_ASI_DECODER].TYPE.ASI.attribute( S->pipeline[DP_ASI_DECODER].TYPE.ASI.stream, S->pipeline[DP_ASI_DECODER].TYPE.ASI.INPUT_BIT_RATE ) / 8;
	}
	else
	{
		rate = ( sample_nybbles( S->format ) * S->playback_rate ) / 2;
	}

	AIL_set_sample_position( S, (S32)( (double)rate * (double)milliseconds * 0.001 ) );
}

// FUNCTION: MSS32 0x21115930
void AILCALL AIL_API_set_sample_reverb( HSAMPLE S, F32 reverb_level, F32 reverb_reflect_time, F32 reverb_decay_time )
{
	if( S )
	{
		S->reverb_level = reverb_level;
		S->reverb_reflect_time = reverb_reflect_time;
		S->reverb_decay_time = reverb_decay_time;
	}
}

// FUNCTION: MSS32 0x21115960
void AILCALL AIL_API_sample_reverb( HSAMPLE S, F32* reverb_level, F32* reverb_reflect_time, F32* reverb_decay_time )
{
	if( S )
	{
		if( reverb_level )
			*reverb_level = S->reverb_level;
		if( reverb_reflect_time )
			*reverb_reflect_time = S->reverb_reflect_time;
		if( reverb_decay_time )
			*reverb_decay_time = S->reverb_decay_time;
	}
}

static U32 mult_div( U32 a, U32 b, U32 c );

// FUNCTION: MSS32 0x211159a0
S32 AILCALL AIL_API_digital_latency( HDIGDRIVER dig )
{
	if( dig )
	{
		if( AIL_preference[DIG_USE_WAVEOUT] )
		{
			// All four buffers ahead, plus the service period.
			if( dig->playing )
				return mult_div( dig->hardware_buffer_size * 4, 1000, dig->wformat.wf.nAvgBytesPerSec ) + 10;
			return 10;
		}

		if( dig->emulated_ds )
			return mult_div( dig->DS_frag_size, 1000, dig->wformat.wf.nAvgBytesPerSec ) * AIL_preference[DIG_DS_MIX_FRAGMENT_CNT] + 200;

		if( AIL_preference[DIG_DS_USE_PRIMARY] )
			return mult_div( dig->DS_frag_size, 1000, dig->wformat.wf.nAvgBytesPerSec ) * AIL_preference[DIG_DS_MIX_FRAGMENT_CNT];

		return mult_div( dig->DS_frag_size, 1000, dig->wformat.wf.nAvgBytesPerSec ) * AIL_preference[DIG_DS_MIX_FRAGMENT_CNT] + 20;
	}

	return 0;
}

// FUNCTION: MSS32 0x21115a70
static U32 mult_div( U32 a, U32 b, U32 c )
{
	return (U32)( ( (double)a * (double)b ) / (double)c );
}

/*-----------------------------------------------------------------------------
	File samples.
-----------------------------------------------------------------------------*/

static void VOC_process( HSAMPLE S, S32 play );

// FUNCTION: MSS32 0x21115ab0
static void AILCALLBACK VOC_EOS( HSAMPLE S )
{
	VOC_process( S, 1 );
}

static U32 VOC_block_len( const void* block );
static void VOC_terminate( HSAMPLE S );

// Walks a .VOC file's blocks up to the next one with sound in it.
// FUNCTION: MSS32 0x21115ad0
static void VOC_process( HSAMPLE S, S32 play )
{
	S32		done = 0;
	U8*		b;

	while( !done )
	{
		b = (U8*)S->system_data[VOC_BLK_PTR];

		switch( *b )
		{
			case 0:
				// Terminator.
				VOC_terminate( S );
				return;

			case 1:
				// Sound data.
				if( !S->system_data[VOC_MARKER_FOUND] )
					break;

				AIL_set_sample_address( S, b + 6, VOC_block_len( b ) - 2 );
				AIL_set_sample_playback_rate( S, 1000000U / ( 256 - b[4] ) );
				AIL_set_sample_type( S, DIG_F_MONO_8, 0 );

				if( play )
					AIL_start_sample( S );
				done = 1;
				break;

			case 4:
				// Marker.
				if( S->system_data[VOC_MARKER] == -1 )
					break;

				if( S->system_data[VOC_MARKER] == *(S16*)( b + 4 ) )
					S->system_data[VOC_MARKER_FOUND] = 1;
				else
					S->system_data[VOC_MARKER_FOUND] = 0;
				break;

			case 6:
				// Repeat start.
				S->system_data[VOC_REP_BLK] = (S32)b;
				S->system_data[VOC_N_REPS] = *(U16*)( b + 4 );
				break;

			case 7:
				// Repeat end.
				if( S->system_data[VOC_N_REPS] == 0xFFFF || S->system_data[VOC_N_REPS]-- )
					b = (U8*)S->system_data[VOC_REP_BLK];
				break;

			case 8:
				// Extended: the format, for the sound block that follows.
				if( !S->system_data[VOC_MARKER_FOUND] )
					break;

				if( b[7] )
				{
					AIL_set_sample_type( S, DIG_F_STEREO_8, 0 );
					AIL_set_sample_playback_rate( S, 128000000U / ( 65536 - *(U16*)( b + 4 ) ) );
				}
				else
				{
					AIL_set_sample_type( S, DIG_F_MONO_8, 0 );
					AIL_set_sample_playback_rate( S, 256000000U / ( 65536 - *(U16*)( b + 4 ) ) );
				}

				b += VOC_block_len( b ) + 4;

				AIL_set_sample_address( S, b + 6, VOC_block_len( b ) - 2 );

				if( play )
					AIL_start_sample( S );
				done = 1;
				break;

			case 9:
				// New-style sound data.
				if( !S->system_data[VOC_MARKER_FOUND] )
					break;

				AIL_set_sample_address( S, b + 16, VOC_block_len( b ) - 12 );
				AIL_set_sample_playback_rate( S, *(U32*)( b + 4 ) );

				if( b[9] == 1 && *(S16*)( b + 10 ) == 0 )
					AIL_set_sample_type( S, DIG_F_MONO_8, 0 );
				else if( b[9] == 2 && *(S16*)( b + 10 ) == 0 )
					AIL_set_sample_type( S, DIG_F_STEREO_8, 0 );
				else if( b[9] == 1 && *(S16*)( b + 10 ) == 4 )
					AIL_set_sample_type( S, DIG_F_MONO_16, DIG_PCM_SIGN );
				else if( b[9] == 2 && *(S16*)( b + 10 ) == 4 )
					AIL_set_sample_type( S, DIG_F_STEREO_16, DIG_PCM_SIGN );

				if( play )
					AIL_start_sample( S );
				done = 1;
				break;
		}

		S->system_data[VOC_BLK_PTR] = (S32)( b + VOC_block_len( b ) + 4 );
	}
}

// FUNCTION: MSS32 0x21115d30
static U32 VOC_block_len( const void* block )
{
	return *(U32*)block >> 8;
}

// FUNCTION: MSS32 0x21115d40
static void VOC_terminate( HSAMPLE S )
{
	if( S->system_data[SSD_EOD_CALLBACK] )
		((AILSAMPLECB)S->system_data[SSD_EOD_CALLBACK])( S );

	if( S->system_data[SSD_RELEASE] > 0 )
		AIL_release_sample_handle( S );

	S->system_data[SSD_RELEASE] = -1;
}

// Sets the error text without the trace AIL_set_error makes.
static __inline void WAV_error( const char* error )
{
	strcpy( AIL_error, error );
}

// FUNCTION: MSS32 0x21115d70
S32 AILCALL AIL_API_WAV_info( const void* data, AILSOUNDINFO* info )
{
	U8*		end;
	U8*		chunk;
	U32		align;

	NAMED_SYMBOLS_256 NAMED_SYMBOLS_64 NAMED_SYMBOLS_64 NAMED_SYMBOLS_64 NAMED_SYMBOLS_16

	if( !data )
		goto failed;

	end = (U8*)data + ((U32*)data)[1];
	if( AIL_strnicmp( (char*)data + 8, "WAVE", 4 ) )
		goto failed;

	chunk = (U8*)data + 12;
	while( AIL_strnicmp( (char*)chunk, "fmt ", 4 ) )
	{
		chunk += ((U32*)chunk)[1] + ( ((U32*)chunk)[1] & 1 ) + 8;
		if( chunk - end >= 0 )
			goto failed;
	}

	info->format = *(S16*)( chunk + 8 );
	info->rate = *(U32*)( chunk + 12 );
	info->bits = *(S16*)( chunk + 22 );
	info->channels = *(S16*)( chunk + 10 );
	info->block_size = *(S16*)( chunk + 20 );

	chunk = (U8*)data + 12;
	while( AIL_strnicmp( (char*)chunk, "data", 4 ) )
	{
		chunk += ((U32*)chunk)[1] + ( ((U32*)chunk)[1] & 1 ) + 8;
		if( chunk - end >= 0 )
			goto failed;
	}

	info->data_ptr = chunk + 8;
	info->data_len = ((U32*)chunk)[1];

	if( info->format == WAVE_FORMAT_IMA_ADPCM && info->bits == 4 )
	{
		chunk = (U8*)data + 12;
		while( AIL_strnicmp( (char*)chunk, "fact", 4 ) )
		{
			chunk += ((U32*)chunk)[1] + ( ((U32*)chunk)[1] & 1 ) + 8;
			if( chunk - end >= 0 )
			{
				// No fact chunk: count the samples in the blocks.
				align = 4 << ( info->channels / 2 );
				info->samples = ( ( ( info->block_size - align ) * 8 ) / align + 1 ) * ( ( info->block_size - 1 + info->data_len ) / info->block_size );
				goto done;
			}
		}

		info->samples = ((U32*)chunk)[2];
		goto done;
	}

	info->samples = !info->bits ? 0 : ( info->data_len * 8 ) / info->bits;

done:
	info->initial_ptr = info->data_ptr;
	return 1;

failed:
	WAV_error( "Not a WAV file." );
	return 0;
}

// FUNCTION: MSS32 0x21115f60
static void AILCALLBACK WAV_EOS( HSAMPLE S )
{
	if( S->system_data[SSD_EOD_CALLBACK] )
		((AILSAMPLECB)S->system_data[SSD_EOD_CALLBACK])( S );

	if( S->system_data[SSD_RELEASE] > 0 )
		AIL_release_sample_handle( S );

	S->system_data[SSD_RELEASE] = -1;
}

static void WAV_set( AILSOUNDINFO* info, HSAMPLE S );

// FUNCTION: MSS32 0x21115f90
HSAMPLE AILCALL AIL_API_allocate_file_sample( HDIGDRIVER dig, const void* file_image, S32 block )
{
	AILSOUNDINFO	info;
	S32				type;
	HSAMPLE			S;

	if( file_image )
	{
		if( !AIL_strnicmp( (char*)file_image, "Creative", 8 ) )
		{
			type = 0;
		}
		else if( AIL_WAV_info( file_image, &info ) )
		{
			if( info.format == WAVE_FORMAT_PCM || ( info.format == WAVE_FORMAT_IMA_ADPCM && info.bits == 4 ) )
			{
				type = 1;
			}
			else if( info.format == WAVE_FORMAT_MPEGLAYER3 )
			{
				type = 2;
			}
			else
			{
				AIL_set_error( "Unsupported wave file format." );
				return 0;
			}
		}
		else
		{
			AIL_set_error( "Unknown file type." );
			goto fail;
		}

		S = AIL_allocate_sample_handle( dig );
		if( S )
		{
			AIL_init_sample( S );
			S->system_data[SSD_EOD_CALLBACK] = 0;

			switch( type )
			{
				case 0:
					S->system_data[VOC_BLK_PTR] = (S32)file_image + *(U16*)( (U8*)file_image + 20 );
					S->system_data[VOC_MARKER] = block;
					S->system_data[SSD_RELEASE] = 1;
					S->system_data[VOC_MARKER_FOUND] = ( block == -1 );
					AIL_register_EOS_callback( S, VOC_EOS );
					VOC_process( S, 0 );
					break;

				case 1:
					S->system_data[SSD_RELEASE] = 1;
					AIL_register_EOS_callback( S, WAV_EOS );
					WAV_set( &info, S );
					break;

				case 2:
					S->system_data[SSD_RELEASE] = 1;
					AIL_register_EOS_callback( S, WAV_EOS );
					AIL_set_named_sample_file( S, ".mp3", info.data_ptr, info.data_len, block );
					break;
			}

			if( S->system_data[SSD_RELEASE] == -1 )
			{
				AIL_set_error( "Invalid or missing data block." );
				return 0;
			}

			return S;
		}
	}

fail:
	return 0;
}

// Sets a sample up from a .WAV file's description.
// FUNCTION: MSS32 0x21116110
static void WAV_set( AILSOUNDINFO* info, HSAMPLE S )
{
	U32 format = 0;
	U32 flags = 0;

	if( info->channels == 2 )
		format = DIG_F_STEREO_MASK;

	switch( info->bits )
	{
		case 4:
			format |= DIG_F_ADPCM_MASK;
			// fall through: ADPCM decodes to 16 bits.
		case 16:
			format |= DIG_F_16BITS_MASK;
			flags = DIG_PCM_SIGN;
			break;
	}

	AIL_set_sample_type( S, format, flags );
	AIL_set_sample_playback_rate( S, info->rate );

	if( format & DIG_F_ADPCM_MASK )
		AIL_set_sample_adpcm_block_size( S, info->block_size );

	AIL_set_sample_address( S, info->data_ptr, info->data_len );
}

// FUNCTION: MSS32 0x21116180
S32 AILCALL AIL_API_set_sample_file( HSAMPLE S, const void* file_image, S32 block )
{
	AILSOUNDINFO	info;
	S32				type;

	if( S && file_image )
	{
		if( !AIL_strnicmp( (char*)file_image, "Creative", 8 ) )
		{
			type = 0;
		}
		else if( AIL_WAV_info( file_image, &info ) )
		{
			if( info.format == WAVE_FORMAT_PCM || info.format == WAVE_FORMAT_IMA_ADPCM )
			{
				type = 1;
			}
			else if( info.format == WAVE_FORMAT_MPEGLAYER3 )
			{
				return AIL_set_named_sample_file( S, ".mp3", info.data_ptr, info.data_len, block );
			}
			else
			{
				AIL_set_error( "Unsupported wave file format." );
				return 0;
			}
		}
		else
		{
			AIL_set_error( "Unknown file type." );
			goto fail;
		}

		S->left_val = 0;
		S->right_val = 0;
		S->src_fract = 0;
		S->adpcm.blocksize = 256;
		S->adpcm.blockleft = 0;
		S->adpcm.extrasamples = 0;

		switch( type )
		{
			case 0:
				S->system_data[VOC_BLK_PTR] = (S32)file_image + *(U16*)( (U8*)file_image + 20 );
				S->system_data[VOC_MARKER] = block;
				S->system_data[SSD_RELEASE] = 0;
				S->system_data[VOC_MARKER_FOUND] = ( block == -1 );
				VOC_process( S, 0 );
				break;

			case 1:
				S->system_data[SSD_RELEASE] = 0;
				WAV_set( &info, S );
				break;
		}

		if( S->system_data[SSD_RELEASE] == -1 )
		{
			AIL_set_error( "Invalid or missing data block." );
			return 0;
		}

		return 1;
	}

fail:
	return 0;
}

// FUNCTION: MSS32 0x211162d0
S32 AILCALL AIL_API_set_named_sample_file( HSAMPLE S, const char* file_type_suffix, const void* file_image, S32 file_size, S32 block )
{
	HPROVIDER ASI;

	if( file_type_suffix && strlen( file_type_suffix ) )
	{
		// A decoder for the type?
		ASI = RIB_find_file_provider( "ASI codec", "Input file types", file_type_suffix );
		if( !ASI )
		{
			// No decoder: only the types the sample code reads itself.
			if( strlen( file_type_suffix ) >= 4 )
			{
				if( !_strcmpi( file_type_suffix + strlen( file_type_suffix ) - 4, ".WAV" ) ||
					!_strcmpi( file_type_suffix + strlen( file_type_suffix ) - 4, ".VOC" ) )
					return AIL_set_sample_file( S, file_image, block );
			}

			return 0;
		}

		S->left_val = 0;
		S->right_val = 0;
		S->src_fract = 0;
		AIL_set_sample_address( S, file_image, file_size );
		AIL_set_sample_processor( S, DP_ASI_DECODER, ASI );
		return 1;
	}

	return AIL_set_sample_file( S, file_image, block );
}

/*-----------------------------------------------------------------------------
	Pipelines.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211163d0
HPROVIDER AILCALL AIL_API_set_sample_processor( HSAMPLE S, S32 pipeline_stage, HPROVIDER provider )
{
	S32					stage;
	SPINFO*				SP;
	HPROVIDER			old;
	FLTPROVIDER*		F;
	S32					channels;
	S32					bits;
	S32					rate;
	S32					nch;
	S32					nbits;
	ASISTAGE*			ASI;

	stage = pipeline_stage;
	if( pipeline_stage == SAMPLE_ALL_STAGES )
		stage = DP_ASI_DECODER;

	do
	{
		SP = &S->pipeline[stage];

		if( SP->active )
		{
			switch( stage )
			{
				case DP_ASI_DECODER:
					OUT_AIL;
					SP->TYPE.ASI.close( SP->TYPE.ASI.stream );
					IN_AIL;
					break;

				case DP_FILTER:
					OUT_AIL;
					SP->TYPE.FLT.provider->close_sample( SP->TYPE.FLT.sample_state );
					IN_AIL;
					SP->TYPE.FLT.sample_state = 0;
					break;
			}

			SP->active = 0;
		}
	}
	while( pipeline_stage == SAMPLE_ALL_STAGES && ++stage < N_SAMPLE_STAGES );

	old = SP->provider;
	SP->provider = provider;

	if( !provider )
	{
		return old;
	}

	switch( stage )
	{
		case DP_ASI_DECODER:
		{
			ASI = &SP->TYPE.ASI;
			{
			RIB_INTERFACE_ENTRY ASISTR[] =
			{
				{ RIB_FUNCTION, "ASI_stream_attribute", (U32)&ASI->attribute, 0 },
				{ RIB_FUNCTION, "ASI_stream_open", (U32)&ASI->open, 0 },
				{ RIB_FUNCTION, "ASI_stream_seek", (U32)&ASI->seek, 0 },
				{ RIB_FUNCTION, "ASI_stream_close", (U32)&ASI->close, 0 },
				{ RIB_FUNCTION, "ASI_stream_process", (U32)&ASI->process, 0 },
				{ RIB_FUNCTION, "ASI_stream_set_preference", (U32)&ASI->set_preference, 0 },
				{ RIB_ATTRIBUTE, "Input bit rate", (U32)&ASI->INPUT_BIT_RATE, 0 },
				{ RIB_ATTRIBUTE, "Input sample rate", (U32)&ASI->INPUT_SAMPLE_RATE, 0 },
				{ RIB_ATTRIBUTE, "Input sample width", (U32)&ASI->INPUT_BITS, 0 },
				{ RIB_ATTRIBUTE, "Input channels", (U32)&ASI->INPUT_CHANNELS, 0 },
				{ RIB_ATTRIBUTE, "Output bit rate", (U32)&ASI->OUTPUT_BIT_RATE, 0 },
				{ RIB_ATTRIBUTE, "Output sample rate", (U32)&ASI->OUTPUT_SAMPLE_RATE, 0 },
				{ RIB_ATTRIBUTE, "Output sample width", (U32)&ASI->OUTPUT_BITS, 0 },
				{ RIB_ATTRIBUTE, "Output channels", (U32)&ASI->OUTPUT_CHANNELS, 0 },
				{ RIB_ATTRIBUTE, "Position", (U32)&ASI->POSITION, 0 },
				{ RIB_ATTRIBUTE, "Percent done", (U32)&ASI->PERCENT_DONE, 0 },
				{ RIB_ATTRIBUTE, "Minimum input block size", (U32)&ASI->MIN_INPUT_BLOCK_SIZE, 0 },
				{ RIB_PREFERENCE, "Raw source sample rate", (U32)&ASI->RAW_RATE, 0 },
				{ RIB_PREFERENCE, "Raw source sample width", (U32)&ASI->RAW_BITS, 0 },
				{ RIB_PREFERENCE, "Raw source channels", (U32)&ASI->RAW_CHANNELS, 0 },
				{ RIB_PREFERENCE, "Requested sample rate", (U32)&ASI->REQUESTED_RATE, 0 },
				{ RIB_PREFERENCE, "Requested sample width", (U32)&ASI->REQUESTED_BITS, 0 },
				{ RIB_PREFERENCE, "Requested channels", (U32)&ASI->REQUESTED_CHANS, 0 },
			};

			RIB_request_interface( provider, "ASI stream", 23, ASISTR );
			}

			OUT_AIL;
			ASI->stream = ASI->open( (U32)S, SS_fetch, S->len[0] );
			IN_AIL;

			if( !ASI->stream )
			{
				SP->provider = 0;
				return old;
			}

			// Ask for the output format; take what the decoder gives.
			ASI->set_preference( ASI->stream, ASI->REQUESTED_RATE, &S->driver->DMA_rate );
			channels = ( ( S->driver->hw_format >> 1 ) & 1 ) + 1;
			ASI->set_preference( ASI->stream, ASI->REQUESTED_CHANS, &channels );
			bits = ( S->driver->hw_format & 1 ) * 8 + 8;
			ASI->set_preference( ASI->stream, ASI->REQUESTED_BITS, &bits );

			nch = ASI->attribute( ASI->stream, ASI->OUTPUT_CHANNELS );
			rate = ASI->attribute( ASI->stream, ASI->OUTPUT_SAMPLE_RATE );
			nbits = ASI->attribute( ASI->stream, ASI->OUTPUT_BITS );

			AIL_set_sample_playback_rate( S, rate );

			if( nch == 2 )
				AIL_set_sample_type( S, nch + ( (U32)nbits == 16 ), nbits == 16 );
			else
				AIL_set_sample_type( S, nbits == 16, nbits == 16 );

			SP->active = 1;
			break;
		}

		case DP_FILTER:
			AIL_open_filter( provider, S->driver );

			F = FLT_find( provider, S->driver );
			if( !F || !F->open_sample )
				return 0;

			SP->TYPE.FLT.sample_state = F->open_sample( F->driver_state, S );
			if( !SP->TYPE.FLT.sample_state )
				return 0;

			SP->TYPE.FLT.provider = F;
			SP->active = 1;
			return old;

		case DP_MERGE:
		{
			RIB_INTERFACE_ENTRY MIXER[] =
			{
				{ RIB_FUNCTION, "MIXER_merge", (U32)&SP->TYPE.MIX.merge, 0 },
			};

			RIB_request_interface( provider, "MSS mixer services", 1, MIXER );

			SP->active = 1;
			break;
		}
	}

	return old;
}

// FUNCTION: MSS32 0x21116a00
HPROVIDER AILCALL AIL_API_set_digital_driver_processor( HDIGDRIVER dig, S32 pipeline_stage, HPROVIDER provider )
{
	S32			stage;
	SPINFO*		SP;
	HPROVIDER	old;

	stage = pipeline_stage;
	if( pipeline_stage == DIGDRV_ALL_STAGES )
		stage = DP_FLUSH;

	if( stage != DP_DEFAULT_FILTER )
	{
		do
		{
			SP = &dig->pipeline[stage];

			if( SP->active )
				SP->active = 0;

			if( pipeline_stage != DIGDRV_ALL_STAGES )
				break;
		}
		while( ++stage < N_DIGDRV_STAGES );

		if( !provider )
			return 0;

		old = SP->provider;
		SP->provider = provider;

		switch( stage )
		{
			case DP_FLUSH:
			{
				RIB_INTERFACE_ENTRY MIXER[] =
				{
					{ RIB_FUNCTION, "MIXER_flush", (U32)&SP->TYPE.MIX.flush, 0 },
				};

				RIB_request_interface( provider, "MSS mixer services", 1, MIXER );

				SP->active = 1;
				break;
			}

			case DP_COPY:
			{
				RIB_INTERFACE_ENTRY MIXER[] =
				{
					{ RIB_FUNCTION, "MIXER_copy", (U32)&SP->TYPE.MIX.copy, 0 },
				};

				RIB_request_interface( provider, "MSS mixer services", 1, MIXER );

				SP->active = 1;
				break;
			}
		}

		return old;
	}

	// The default filter is only a provider for new samples to take.
	old = dig->pipeline[DP_DEFAULT_FILTER].provider;
	dig->pipeline[DP_DEFAULT_FILTER].provider = provider;
	return old;
}

// FUNCTION: MSS32 0x21116ae0
AILSAMPLECB AILCALL AIL_API_register_EOF_callback( HSAMPLE S, AILSAMPLECB EOFILE )
{
	AILSAMPLECB old;

	if( !S )
		return 0;

	old = (AILSAMPLECB)S->system_data[SSD_EOD_CALLBACK];
	S->system_data[SSD_EOD_CALLBACK] = (S32)EOFILE;
	return old;
}

// FUNCTION: MSS32 0x21116b00
S32 AILCALL AIL_API_digital_CPU_percent( HDIGDRIVER dig )
{
	U32 now;
	U32 elapsed;
	U32 percent;

	if( !dig )
		return 0;

	now = AIL_ms_count();
	elapsed = now - dig->last_ms_polled;
	if( elapsed < 150 )
		return dig->last_percent;

	dig->last_ms_polled = now;
	dig->ms_count += dig->us_count / 1000;
	dig->us_count %= 1000;

	percent = elapsed ? ( dig->ms_count * 100 ) / elapsed : 0;

	dig->ms_count = 0;
	dig->last_percent = percent;

	if( (S32)percent > 100 )
		percent = 100;

	return percent;
}

/*-----------------------------------------------------------------------------
	Mixing into memory.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21116bb0
S32 AILCALL AIL_API_size_processed_digital_audio( U32 dest_rate, U32 dest_format, S32 num_srcs, const AILMIXINFO* src )
{
	S32 i;
	S32 len;
	S32 n;
	S32 max;

	if( !src || !num_srcs )
		return 0;

	// The longest source, in output frames.
	max = 0;
	for( i = 0; i < num_srcs; i++ )
	{
		// Bytes of 16-bit mono.
		len = src[i].Info.data_len;
		if( src[i].Info.format == WAVE_FORMAT_IMA_ADPCM )
			len <<= 1;
		else if( src[i].Info.bits != 8 )
			len >>= 1;

		if( src[i].Info.channels == 2 )
			len >>= 1;

		n = (S32)( ( (double)len * dest_rate ) / src[i].Info.rate );
		if( n > max )
			max = n;
	}

	return ( ( dest_format & DIG_F_STEREO_MASK ) ? 2 : 1 ) * ( ( dest_format & DIG_F_16BITS_MASK ) ? 2 : 1 ) * max + 256;
}

static U32 mix_operation( U32 dest_rate, U32 dest_format, U32 src_rate, S32 src_bits, S32 src_channels );

// FUNCTION: MSS32 0x21116c80
S32 AILCALL AIL_API_process_digital_audio( void* dest_buffer, S32 dest_buffer_size, U32 dest_rate, U32 dest_format, S32 num_srcs, AILMIXINFO* src )
{
	S32					total = 0;
	S32					dest_chans;
	S32					frame_size;
	S32					i;
	S32					len;
	S32					n;
	S32					max;
	S32					frames;
	S32					chunk;
	S32					chunk_max;
	S32					bytes;
	S32					built;
	S32					max_built;
	U8*					dest;
	HPROVIDER			HP;
	MIXER_FLUSH			flush;
	MIXER_MERGE			merge;
	MIXER_COPY			copy;
	void*				decode_buf;
	S32					decode_size;
	void*				out;
	const void*			s;
	const void*			start;
	void*				d;
	U32					op[256];
	S32					build[2048];

	if( !src || !dest_buffer || !num_srcs )
		return 0;

	dest_chans = ( dest_format & DIG_F_STEREO_MASK ) ? 2 : 1;
	decode_size = 0;
	decode_buf = 0;

	do
	{
		// The longest source, in output frames.
		max = 0;
		for( i = 0; i < num_srcs; i++ )
		{
			len = src[i].Info.data_len;
			if( src[i].Info.format == WAVE_FORMAT_IMA_ADPCM )
				len <<= 1;
			else if( src[i].Info.bits != 8 )
				len >>= 1;

			if( src[i].Info.channels == 2 )
				len >>= 1;

			n = (S32)( ( (double)len * dest_rate ) / src[i].Info.rate );
			if( n > max )
				max = n;
		}

		frame_size = ( ( dest_format & DIG_F_16BITS_MASK ) ? 2 : 1 ) * dest_chans;
		frames = dest_buffer_size / frame_size;
		if( max < frames )
			frames = max;

		if( !frames )
			return total;

		RIB_enumerate_providers( "MSS mixer services", 0, &HP );
		{
			RIB_INTERFACE_ENTRY MIXER[] =
			{
				{ RIB_FUNCTION, "MIXER_merge", (U32)&merge, 0 },
				{ RIB_FUNCTION, "MIXER_flush", (U32)&flush, 0 },
				{ RIB_FUNCTION, "MIXER_copy", (U32)&copy, 0 },
			};

			RIB_request_interface( HP, "MSS mixer services", 3, MIXER );
		}

		// Start the sources whose data is new.
		for( i = 0; i < num_srcs; i++ )
		{
			if( src[i].mss_adpcm.blocksize != src[i].Info.block_size || src[i].Info.initial_ptr == src[i].Info.data_ptr )
			{
				src[i].mss_adpcm.blocksize = src[i].Info.block_size;
				src[i].mss_adpcm.blockleft = 0;
				src[i].mss_adpcm.extrasamples = 0;
				src[i].src_fract = 0;
				src[i].left_val = 0;
				src[i].right_val = 0;
			}
		}

		for( i = 0; i < num_srcs; i++ )
			op[i] = mix_operation( dest_rate, dest_format, src[i].Info.rate, src[i].Info.bits, src[i].Info.channels );

		chunk_max = 2048 / dest_chans;
		dest = (U8*)dest_buffer;

		do
		{
			chunk = chunk_max;
			if( chunk > frames )
				chunk = frames;

			bytes = chunk * dest_chans * sizeof( S32 );
			flush( build, bytes, 0, 0, AIL_get_preference( DIG_MIX_USE_MMX ) );

			max_built = 0;
			for( i = 0; i < num_srcs; i++ )
			{
				if( !src[i].Info.data_len )
					continue;

				if( src[i].Info.format == WAVE_FORMAT_IMA_ADPCM )
				{
					// Decode as much as this chunk needs into the work buffer.
					start = src[i].Info.data_ptr;
					len = (U32)( ( ( (double)src[i].Info.rate ) * ( (double)chunk ) ) / dest_rate + 0.5 ) * src[i].Info.channels * 2;
					if( len > decode_size )
					{
						if( decode_buf )
							AIL_mem_free_lock( decode_buf );
						decode_size = len;
						decode_buf = AIL_mem_alloc_lock( len );
						if( !decode_buf )
							return 0;
					}

					out = decode_buf;
					if( src[i].Info.channels == 2 )
						DecodeADPCM_STEREO( &out, &src[i].Info.data_ptr, len, src[i].Info.data_len, &src[i].mss_adpcm );
					else
						DecodeADPCM_MONO( &out, &src[i].Info.data_ptr, len, src[i].Info.data_len, &src[i].mss_adpcm );

					n = (U8*)src[i].Info.data_ptr - (U8*)start;
					src[i].Info.data_len = ( src[i].Info.data_len <= (U32)n ) ? 0 : src[i].Info.data_len - n;

					s = decode_buf;
					src[i].src_fract = 0;
				}
				else
				{
					// Plain PCM is mixed straight from the caller's buffer.
					s = src[i].Info.data_ptr;
					len = src[i].Info.data_len;
				}

				start = s;
				d = build;
				merge( &s, &src[i].src_fract, (U8*)s + len, (S32**)&d, (U8*)d + bytes, &src[i].left_val, &src[i].right_val,
					(S32)( ( ( (double)src[i].Info.rate ) * 65536.0 ) / dest_rate ), 2047, 2047, op[i], AIL_get_preference( DIG_MIX_USE_MMX ) );

				built = (U8*)d - (U8*)build;
				n = (U8*)s - (U8*)start;
				if( src[i].Info.format != WAVE_FORMAT_IMA_ADPCM )
				{
					src[i].Info.data_ptr = (U8*)src[i].Info.data_ptr + n;
					src[i].Info.data_len = ( src[i].Info.data_len <= (U32)n ) ? 0 : src[i].Info.data_len - n;
				}

				if( built > max_built )
					max_built = built;
			}

			if( !max_built )
				break;

			copy( build, max_built, dest, dest_format, AIL_get_preference( DIG_MIX_USE_MMX ) );

			dest += chunk * frame_size;
			frames -= chunk;
		}
		while( frames );

		n = dest - (U8*)dest_buffer;
		dest_buffer = dest;
		total += n;
		dest_buffer_size -= n;
	}
	while( dest_buffer_size );

	if( decode_buf )
		AIL_mem_free_lock( decode_buf );

	return total;
}

// The mixer flags for one source.
// FUNCTION: MSS32 0x211171c0
static U32 mix_operation( U32 dest_rate, U32 dest_format, U32 src_rate, S32 src_bits, S32 src_channels )
{
	U32 op = 0;

	if( dest_format & DIG_F_STEREO_MASK )
		op = M_DEST_STEREO;

	if( src_channels == 2 )
		op |= M_SRC_STEREO;

	if( src_bits != 8 )
		op |= M_SRC_16;

	if( ( op & M_SRC_STEREO ) && !( op & M_DEST_STEREO ) )
		op |= M_VOL_SCALING;

	if( src_rate != dest_rate )
		op |= M_RESAMPLE;

	if( AIL_get_preference( DIG_ENABLE_RESAMPLE_FILTER ) && src_rate != dest_rate )
		op |= M_FILTER;

	return op;
}
