/*=============================================================================
	mssxmidi.c: the XMIDI sequencer and the MIDI output driver.

	A MIDI driver plays through a midiOut device (or none at all, for a
	driver that only feeds an event callback). A timer advances every
	playing sequence of the driver: it sends the events that fall due,
	turns finished notes off, counts beats and ramps volume and tempo.

	The timer runs on another thread: the service's working variables are
	file statics, and a driver's "disable" count (bumped with a locked
	increment) keeps the service out while the API changes its state.
=============================================================================*/

#include "mssint.h"

// Where the application's providers are looked for first.
char AIL_application_directory[260];

// A sequence's branch points: the controller 120 values it may be sent to
// and where they are in the EVNT chunk.
#pragma pack( push, 1 )

typedef struct
{
	U16		marker;
	S32		offset;
} RBRN_ENTRY;

typedef struct
{
	char		tag[4];
	U32			size;
	S16			count;
	RBRN_ENTRY	entry[1];
} RBRN_CHUNK;

#pragma pack( pop )

/*-----------------------------------------------------------------------------
	Service state.
-----------------------------------------------------------------------------*/

static HSEQUENCE	S;					// the sequence being serviced
static U32			meta_type;
static S32			i;
static S32			j;
static S32			n;
static S32			beat_period;
static S32			value;
static S32			len;
static U8*			ptr;
static CTRL_LOG		reset_log;			// every controller unset
static S32			done;				// the sequence stopped or ended
static char			error_text[80];
static U8*			event;
static U8			TIMB_copy[1024];
static U32			status;
static U32			channel;
static S32			XMI_busy;			// nesting of the service

static void XMI_send_channel_voice_message( HSEQUENCE S, S32 status, S32 data_1, S32 data_2, S32 ICA_enable );
static void XMI_send_sysex_message( HMDIDRIVER mdi, U8* message, S32 size );
static void XMI_update_volume( HSEQUENCE S );

void lock_increment( S32* value );
void lock_decrement( S32* value );

// FUNCTION: MSS32 0x21117220
char* AILCALL AIL_set_redist_directory( const char* dir )
{
	S32 len;

	if( !dir )
	{
		AIL_application_directory[0] = 0;
		return AIL_application_directory;
	}

	strcpy( AIL_application_directory, dir );

	len = strlen( AIL_application_directory );
	if( len )
	{
		if( AIL_application_directory[len - 1] != '\\' && AIL_application_directory[len - 1] != ':' )
		{
			AIL_application_directory[len] = '\\';
			AIL_application_directory[len + 1] = 0;
		}
	}

	return AIL_application_directory;
}

/*-----------------------------------------------------------------------------
	The service.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211172a0
static void AILCALLBACK XMI_serve( U32 user )
{
	HMDIDRIVER mdi = (HMDIDRIVER)user;

	if( mdi->disable )
		return;

	lock_increment( &XMI_busy );

	if( XMI_busy == 1 )
	{
		for( n = mdi->n_sequences, S = mdi->sequences; n; n--, S++ )
		{
			if( S->status != SEQ_PLAYING )
				continue;

			done = 0;

			S->interval_num++;

			// Run as many sequencer ticks as the tempo asks for.
			S->tempo_error += S->tempo_percent;

			while( S->tempo_error >= 100 )
			{
				S->tempo_error -= 100;

				// Notes whose time is up.
				if( S->note_count > 0 )
				{
					for( i = 0; i < MAX_NOTES; i++ )
					{
						if( S->note_chan[i] == -1 )
							continue;

						if( --S->note_time[i] > 0 )
							continue;

						XMI_send_channel_voice_message( S, S->note_chan[i] | 0x80, S->note_num[i], 0, 0 );
						S->note_chan[i] = -1;

						if( --S->note_count == 0 )
							break;
					}
				}

				// The events that fall due.
				if( --S->interval_count <= 0 )
				{
					while( !done )
					{
						status = *S->EVNT_ptr;

						if( status < 0x80 )
						{
							S->interval_count = *S->EVNT_ptr;
							S->EVNT_ptr++;
							break;
						}

						switch( status )
						{
							case 0xF0:
							case 0xF7:
								ptr = S->EVNT_ptr + 1;
								len = XMI_read_VLN( &ptr );
								len += ptr - S->EVNT_ptr;

								XMI_send_sysex_message( mdi, S->EVNT_ptr, len );

								S->EVNT_ptr += len;
								break;

							case 0xFF:
								S->EVNT_ptr++;
								meta_type = *S->EVNT_ptr;
								S->EVNT_ptr++;
								len = XMI_read_VLN( &S->EVNT_ptr );

								switch( meta_type )
								{
									case 0x2F:
										// End of the sequence: loop or stop.
										done = 1;

										if( S->loop_count )
										{
											S->loop_count--;

											if( !S->loop_count )
											{
												S->loop_count = 1;

												AIL_stop_sequence( S );
												S->status = SEQ_DONE;

												if( S->EOS )
													S->EOS( S );
												break;
											}
										}

										S->EVNT_ptr = (U8*)S->EVNT + 8;
										S->beat_count = 0;
										S->measure_count = -1;
										S->beat_fraction = 0;

										if( S->beat_callback )
											S->beat_callback( S->driver, S, 0, 0 );
										break;

									case 0x51:
										// Tempo: microseconds per quarter note.
										value = ( ( ( S->EVNT_ptr[0] << 8 ) + S->EVNT_ptr[1] ) << 8 ) + S->EVNT_ptr[2];
										S->time_per_beat = value * 16;
										break;

									case 0x58:
										// Time signature.
										S->time_numerator = *S->EVNT_ptr;

										value = S->EVNT_ptr[1] - 2;
										beat_period = 16000000 / AIL_preference[MDI_SERVICE_RATE];

										if( value < 0 )
										{
											value = -value;
											S->time_fraction = beat_period >> value;
										}
										else
											S->time_fraction = beat_period << value;

										S->beat_fraction = 0;
										S->beat_fraction -= S->time_fraction;
										S->beat_count = 0;
										S->measure_count++;

										if( S->beat_callback )
											S->beat_callback( S->driver, S, S->beat_count, S->measure_count );
										break;
								}

								S->EVNT_ptr += len;
								break;

							default:
								event = S->EVNT_ptr;
								channel = status & 0x0F;
								status &= 0xF0;

								XMI_send_channel_voice_message( S, S->EVNT_ptr[0], S->EVNT_ptr[1], S->EVNT_ptr[2], 1 );

								if( status != 0x90 )
								{
									// A callback may have stopped the sequence or
									// moved it on.
									if( S->status != SEQ_PLAYING )
									{
										done = 1;
										break;
									}

									if( event == S->EVNT_ptr )
										S->EVNT_ptr += XMI_message_size( *S->EVNT_ptr );
								}
								else
								{
									// A note on: queue its note off.
									for( i = 0; i < MAX_NOTES; i++ )
									{
										if( S->note_chan[i] == -1 )
											break;
									}

									if( i == MAX_NOTES )
									{
										AIL_set_error( "Internal note queue overflow." );
										AIL_stop_sequence( S );
										S->status = SEQ_DONE;
										XMI_busy = 0;
										return;
									}

									S->note_count++;
									S->note_chan[i] = channel;
									S->EVNT_ptr++;
									S->note_num[i] = *S->EVNT_ptr;
									S->EVNT_ptr += 2;
									S->note_time[i] = XMI_read_VLN( &S->EVNT_ptr );
								}
								break;
						}
					}
				}

				// Beats and measures.
				if( !done )
				{
					S->beat_fraction += S->time_fraction;

					if( S->beat_fraction >= S->time_per_beat )
					{
						S->beat_fraction -= S->time_per_beat;
						S->beat_count++;

						if( S->beat_count >= S->time_numerator )
						{
							S->beat_count = 0;
							S->measure_count++;
						}

						if( S->beat_callback )
						{
							AIL_sequence_position( S, &i, &j );
							S->beat_callback( S->driver, S, i, j );
						}
					}
				}
			}

			if( done )
				continue;

			// Volume and tempo ramps.
			if( S->volume != S->volume_target )
			{
				S->volume_accum += S->driver->interval_time;

				while( S->volume_accum >= S->volume_period )
				{
					S->volume_accum -= S->volume_period;

					if( S->volume_target > S->volume )
						S->volume++;
					else
						S->volume--;

					if( S->volume == S->volume_target )
						break;
				}

				if( !( S->interval_num & 7 ) )
					XMI_update_volume( S );
			}

			if( S->tempo_percent != S->tempo_target )
			{
				S->tempo_accum += S->driver->interval_time;

				while( S->tempo_accum >= S->tempo_period )
				{
					S->tempo_accum -= S->tempo_period;

					if( S->tempo_target > S->tempo_percent )
						S->tempo_percent++;
					else
						S->tempo_percent--;

					if( S->tempo_percent == S->tempo_target )
						break;
				}
			}
		}
	}

	lock_decrement( &XMI_busy );
}

// FUNCTION: MSS32 0x211178f0
void lock_increment( S32* value )
{
	__asm
	{
		mov eax, value
		lock inc dword ptr [eax]
	}
}

// FUNCTION: MSS32 0x21117910
void lock_decrement( S32* value )
{
	__asm
	{
		mov eax, value
		lock dec dword ptr [eax]
	}
}

// How many bytes a channel voice message takes, status included.
// FUNCTION: MSS32 0x21117930
S32 AILCALL XMI_message_size( S32 status )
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

/*-----------------------------------------------------------------------------
	Sending messages.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211179e0
static void XMI_send_sysex_message( HMDIDRIVER mdi, U8* message, S32 size )
{
	U8* data;
	S32 k;
	U8 byte;
	U8 high;

	data = message + 1;
	XMI_read_VLN( &data );

	size = size + 1 - ( data - message );

	mdi->mhdr->lpData[0] = *message;

	if( size >= AIL_preference[MDI_SYSEX_BUFFER_SIZE] )
		size = AIL_preference[MDI_SYSEX_BUFFER_SIZE];

	memcpy( mdi->mhdr->lpData + 1, data, size );

	// The event callback sees the message a byte at a time, as controller
	// 0x69 values.
	if( mdi->event_trap )
	{
		for( k = 0; k < size; k++ )
		{
			byte = mdi->mhdr->lpData[k];
			high = 0;

			if( byte > 0x80 )
			{
				byte &= 0x7F;
				high = 1;
			}

			mdi->event_trap( mdi, 0, high | 0xB0, 0x69, byte );
		}
	}

	mdi->mhdr->dwBufferLength = size;

	if( !mdi->released && mdi->deviceid != MIDI_NULL_DRIVER )
		midiOutLongMsg( mdi->hMidiOut, mdi->mhdr, sizeof(MIDIHDR) );
}

static void XMI_MIDI_message( HMDIDRIVER mdi, S32 status, S32 data_1, S32 data_2 );
static void XMI_write_log( CTRL_LOG* log, S32 status, S32 data_1, S32 data_2 );
static void XMI_flush_channel_notes( HSEQUENCE S, S32 channel );

// Sends a channel voice message of a sequence: logs it, acts on the XMIDI
// controllers and maps the channel.
// FUNCTION: MSS32 0x21117ae0
static void XMI_send_channel_voice_message( HSEQUENCE S, S32 status, S32 data_1, S32 data_2, S32 ICA_enable )
{
	S32 type;
	S32 ch;
	S32 phys;
	S32 k;
	S32 lock;
	HMDIDRIVER mdi;

	type = status & 0xF0;
	ch = status & 0x0F;
	phys = S->chan_map[ch];
	mdi = S->driver;

	if( type == 0xB0 )
	{
		if( ICA_enable && S->shadow.indirect[ch] != -1 )
		{
			data_2 = S->shadow.indirect[ch];
			S->shadow.indirect[ch] = -1;
		}
	}

	if( type == 0xB0 || type == 0xC0 || type == 0xE0 )
		XMI_write_log( &S->shadow, type | ch, data_1, data_2 );

	if( type == 0xB0 )
	{
		switch( data_1 )
		{
			case 0x73:
				if( S->ICA )
					S->shadow.indirect[ch] = S->ICA[data_2];
				break;

			case 0x6C:
				if( S->prefix_callback )
					S->shadow.indirect[ch] = S->prefix_callback( S, ch, data_2 );
				break;

			case 0x6A:
				// Pitch bend range: point RPN 0 at it.
				XMI_send_channel_voice_message( S, ch | 0xB0, 0x64, 0, 0 );
				XMI_send_channel_voice_message( S, ch | 0xB0, 0x65, 0, 0 );
				XMI_send_channel_voice_message( S, ch | 0xB0, 0x26, 0, 0 );
				break;

			case 0x07:
				data_2 = ( mdi->master_volume * S->volume * data_2 ) / ( 127 * 127 );

				if( data_2 > 127 )
					data_2 = 127;
				else if( data_2 < 0 )
					data_2 = 0;
				break;

			case 0x76:
				// Clear the beat and bar counts.
				S->beat_count = 0;
				S->measure_count = 0;
				S->beat_fraction = -S->time_fraction;

				if( S->beat_callback )
					S->beat_callback( mdi, S, 0, 0 );
				return;

			case 0x77:
				if( S->trigger_callback )
					S->trigger_callback( S, ch, data_2 );
				return;

			case 0x74:
				// FOR: the first free loop slot.
				for( k = 0; k < FOR_NEST; k++ )
				{
					if( S->FOR_loop_count[k] == -1 )
						break;
				}

				if( k == FOR_NEST )
					return;

				S->FOR_loop_count[k] = data_2;
				S->FOR_ptrs[k] = S->EVNT_ptr;
				return;

			case 0x75:
				// NEXT: the innermost open loop.
				for( k = FOR_NEST - 1; k >= 0; k-- )
				{
					if( S->FOR_loop_count[k] != -1 )
						break;
				}

				if( data_2 < 64 )
				{
					S->FOR_loop_count[k] = -1;
					return;
				}

				if( k == -1 )
					return;

				if( S->FOR_loop_count[k] == 0 )
				{
					S->EVNT_ptr = S->FOR_ptrs[k];
					return;
				}

				if( --S->FOR_loop_count[k] )
				{
					S->EVNT_ptr = S->FOR_ptrs[k];
					return;
				}

				S->FOR_loop_count[k] = -1;
				return;

			case 0x6D:
				AIL_branch_index( S, data_2 );
				return;

			case 0x6F:
				// Channel lock protection.
				if( mdi->lock[phys] != CHAN_LOCKED )
					mdi->lock[phys] = ( data_2 < 64 ) ? CHAN_FREE : CHAN_PROTECTED;
				return;

			case 0x6E:
				// Channel lock.
				if( data_2 >= 64 )
				{
					if( mdi->lock[phys] == CHAN_LOCKED )
						return;

					lock = AIL_lock_channel( mdi );
					if( !lock )
						return;

					AIL_map_sequence_channel( S, ch + 1, lock );
					mdi->locker[lock - 1] = S;
				}
				else
				{
					if( mdi->lock[phys] != CHAN_LOCKED )
						return;

					XMI_flush_channel_notes( S, ch );
					AIL_release_channel( mdi, phys + 1 );
					AIL_map_sequence_channel( S, ch + 1, ch + 1 );
				}
				return;
		}
	}

	// A channel another sequence has locked plays only for that one.
	if( mdi->lock[phys] == CHAN_LOCKED && mdi->locker[phys] != S )
		return;

	if( type == 0x90 )
		mdi->notes[phys]++;
	else if( type == 0x80 )
		mdi->notes[phys]--;

	mdi->user[phys] = S;

	if( type == 0x90 && S->shadow.c_mute[ch] >= 64 )
		return;

	if( mdi->event_trap && mdi->event_trap( mdi, S, phys | type, data_1, data_2 ) )
		return;

	XMI_MIDI_message( mdi, phys | type, data_1, data_2 );
}

// FUNCTION: MSS32 0x21117f20
static void XMI_MIDI_message( HMDIDRIVER mdi, S32 status, S32 data_1, S32 data_2 )
{
	U32 message;

	message = ( ( ( data_2 & 0x7F ) << 8 | ( data_1 & 0x7F ) ) << 8 ) | ( status & 0xFF );

	if( mdi->released )
		return;

	if( mdi->deviceid != MIDI_NULL_DRIVER )
		midiOutShortMsg( mdi->hMidiOut, message );

	// Some devices miss a note off: send those twice, if asked to.
	if( AIL_preference[MDI_DOUBLE_NOTE_OFF] )
	{
		if( ( status & 0xF0 ) == 0x80 || ( ( status & 0xF0 ) == 0x90 && !data_2 ) )
		{
			if( mdi->deviceid != MIDI_NULL_DRIVER )
				midiOutShortMsg( mdi->hMidiOut, message );
		}
	}
}

// FUNCTION: MSS32 0x21117fb0
static void XMI_write_log( CTRL_LOG* log, S32 status, S32 data_1, S32 data_2 )
{
	S32 st;
	S32 ch;

	st = status & 0xF0;
	ch = status & 0x0F;

	switch( st )
	{
		case 0xB0:
			switch( data_1 )
			{
				case 0x6E:	log->c_lock[ch]		= (S8)data_2;	break;
				case 0x6F:	log->c_prot[ch]		= (S8)data_2;	break;
				case 0x6B:	log->c_mute[ch]		= (S8)data_2;	break;
				case 0x70:	log->c_v_prot[ch]	= (S8)data_2;	break;
				case 0x72:	log->bank[ch]		= (S8)data_2;	break;
				case 0x20:	log->gm_bank_l[ch]	= (S8)data_2;	break;
				case 0x00:	log->gm_bank_m[ch]	= (S8)data_2;	break;
				case 0x73:	log->indirect[ch]	= (S8)data_2;	break;
				case 0x77:	log->callback[ch]	= (S8)data_2;	break;
				case 0x01:	log->mod[ch]		= (S8)data_2;	break;
				case 0x07:	log->vol[ch]		= (S8)data_2;	break;
				case 0x0A:	log->pan[ch]		= (S8)data_2;	break;
				case 0x0B:	log->exp[ch]		= (S8)data_2;	break;
				case 0x40:	log->sus[ch]		= (S8)data_2;	break;
				case 0x5B:	log->reverb[ch]		= (S8)data_2;	break;
				case 0x5D:	log->chorus[ch]		= (S8)data_2;	break;
				case 0x64:	log->RPN_L[ch]		= (S8)data_2;	break;
				case 0x65:	log->RPN_M[ch]		= (S8)data_2;	break;

				case 0x06:
					// Data entry: the pitch bend range, when RPN 0 is selected.
					if( log->RPN_L[ch] || log->RPN_M[ch] )
						break;

				case 0x6A:
					log->bend_range[ch] = (S8)data_2;
					break;
			}
			break;

		case 0xC0:
			log->program[ch] = (S8)data_1;
			break;

		case 0xE0:
			log->pitch_l[ch] = (S8)data_1;
			log->pitch_h[ch] = (S8)data_2;
			break;
	}
}

// Turns off the notes a sequence plays on one of its channels.
// FUNCTION: MSS32 0x21118230
static void XMI_flush_channel_notes( HSEQUENCE S, S32 channel )
{
	S32 k;

	for( k = 0; k < MAX_NOTES; k++ )
	{
		if( S->note_chan[k] == channel )
		{
			XMI_send_channel_voice_message( S, S->note_chan[k] | 0x80, S->note_num[k], 0, 0 );
			S->note_chan[k] = -1;
		}
	}
}

// Sends the channel volumes again, scaled by the sequence's volume.
// FUNCTION: MSS32 0x21118280
static void XMI_update_volume( HSEQUENCE S )
{
	S32 k;

	for( k = 0; k < NUM_CHANS; k++ )
	{
		if( S->shadow.vol[k] != -1 )
			XMI_send_channel_voice_message( S, k | 0xB0, 0x07, S->shadow.vol[k], 0 );
	}
}

// Puts every channel of the device in its default state.
// FUNCTION: MSS32 0x211182c0
static void XMI_init_channels( HMDIDRIVER mdi )
{
	S32 k;

	for( k = 0; k < NUM_CHANS; k++ )
	{
		XMI_MIDI_message( mdi, k | 0xB0, 0x72, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x20, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x00, 0 );
		XMI_MIDI_message( mdi, k | 0xC0, 0, 0 );
		XMI_MIDI_message( mdi, k | 0xE0, 0, 0x40 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x70, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x01, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x07, AIL_preference[MDI_DEFAULT_VOLUME] );
		XMI_MIDI_message( mdi, k | 0xB0, 0x0A, 0x40 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x0B, 0x7F );
		XMI_MIDI_message( mdi, k | 0xB0, 0x40, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x5B, 0x28 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x5D, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x64, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x65, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x26, 0 );
		XMI_MIDI_message( mdi, k | 0xB0, 0x06, AIL_preference[MDI_DEFAULT_BEND_RANGE] );

		// Give slow devices time to keep up.
		if( !( k & 3 ) )
			AIL_delay( 1 );
	}
}

/*-----------------------------------------------------------------------------
	Drivers.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x211183e0
void AILCALL AIL_API_midiOutClose( HMDIDRIVER mdi )
{
	HMDIDRIVER prev;
	HMDIDRIVER cur;
	S32 k;

	for( k = 0; k < mdi->n_sequences; k++ )
		AIL_end_sequence( &mdi->sequences[k] );

	if( mdi == MDI_first )
		MDI_first = mdi->next;
	else
	{
		prev = MDI_first;
		cur = prev->next;
		while( cur != mdi )
		{
			if( !cur )
				return;

			prev = cur;
			cur = cur->next;
		}

		prev->next = cur->next;
	}

	if( !mdi->released && mdi->deviceid != MIDI_NULL_DRIVER )
		midiOutUnprepareHeader( mdi->hMidiOut, mdi->mhdr, sizeof(MIDIHDR) );

	if( !mdi->released && mdi->deviceid != MIDI_NULL_DRIVER )
	{
		midiOutReset( mdi->hMidiOut );
		midiOutClose( mdi->hMidiOut );
	}

	AIL_release_timer_handle( mdi->timer );

	AIL_mem_free_lock( mdi->sysex_buffer );
	AIL_mem_free_lock( mdi->mhdr );
	AIL_mem_free_lock( mdi->sequences );
	AIL_mem_free_lock( mdi );
}

// FUNCTION: MSS32 0x211184e0
S32 AILCALL AIL_API_MIDI_handle_release( HMDIDRIVER mdi )
{
	if( !mdi || !MDI_first )
		return 0;

	if( mdi->released )
		return 1;

	lock_increment( &XMI_busy );

	for( i = 0; i < mdi->n_sequences; i++ )
	{
		if( mdi->sequences[i].status == SEQ_PLAYING )
		{
			AIL_stop_sequence( &mdi->sequences[i] );
			mdi->sequences[i].status = SEQ_PLAYINGBUTRELEASED;
		}
	}

	if( mdi->deviceid != MIDI_NULL_DRIVER )
		midiOutUnprepareHeader( mdi->hMidiOut, mdi->mhdr, sizeof(MIDIHDR) );

	if( mdi->deviceid != MIDI_NULL_DRIVER )
	{
		midiOutReset( mdi->hMidiOut );
		midiOutClose( mdi->hMidiOut );
	}

	mdi->hMidiOut = 0;
	mdi->released = 1;

	lock_decrement( &XMI_busy );

	return 1;
}

// FUNCTION: MSS32 0x211185e0
U32 AILCALL AIL_API_MIDI_handle_reacquire( HMDIDRIVER mdi )
{
	MMRESULT result;
	S32 k;

	if( !mdi || !MDI_first )
		return 0;

	if( !mdi->released )
		return 1;

	lock_increment( &XMI_busy );

	if( mdi->deviceid != MIDI_NULL_DRIVER )
	{
		OUT_AIL;
		result = midiOutOpen( &mdi->hMidiOut, mdi->deviceid, 0, 0, 0 );
		IN_AIL;

		if( result )
		{
			XMI_busy--;
			return 0;
		}

		midiOutPrepareHeader( mdi->hMidiOut, mdi->mhdr, sizeof(MIDIHDR) );
	}

	mdi->released = 0;

	lock_decrement( &XMI_busy );

	XMI_init_channels( mdi );

	for( k = 0; k < mdi->n_sequences; k++ )
	{
		if( mdi->sequences[k].status == SEQ_PLAYINGBUTRELEASED )
		{
			mdi->sequences[k].status = SEQ_STOPPED;
			AIL_resume_sequence( &mdi->sequences[k] );
		}
	}

	return 1;
}

// FUNCTION: MSS32 0x21118710
U32 AILCALL AIL_API_midiOutOpen( HMDIDRIVER* drvr, LPHMIDIOUT* lphMidiOut, S32 dwDeviceID )
{
	HMDIDRIVER mdi;
	MMRESULT result;
	S32 k;

	mdi = (HMDIDRIVER)AIL_mem_alloc_lock( sizeof(*mdi) );
	if( !mdi )
	{
		AIL_set_error( "Could not allocate memory for driver descriptor." );
		return 1;
	}

	memcpy( mdi->tag, "HMDI", 4 );

	*drvr = mdi;

	mdi->deviceid = dwDeviceID;

	if( dwDeviceID == MIDI_NULL_DRIVER )
	{
		if( lphMidiOut )
			*lphMidiOut = 0;
	}
	else
	{
		OUT_AIL;
		result = midiOutOpen( &mdi->hMidiOut, mdi->deviceid, 0, 0, 0 );
		IN_AIL;

		if( result )
		{
			AIL_set_error( "midiOutOpen() failed." );
			AIL_mem_free_lock( mdi );
			return result;
		}

		if( lphMidiOut )
			*lphMidiOut = &mdi->hMidiOut;
	}

	mdi->n_sequences = AIL_preference[MDI_SEQUENCES];

	mdi->sequences = (HSEQUENCE)AIL_mem_alloc_lock( mdi->n_sequences * sizeof(SEQUENCE) );
	if( !mdi->sequences )
	{
		AIL_set_error( "Could not allocate SEQUENCE structures." );

		if( mdi->deviceid != MIDI_NULL_DRIVER )
			midiOutClose( mdi->hMidiOut );

		AIL_mem_free_lock( mdi );
		return 1;
	}

	for( k = 0; k < mdi->n_sequences; k++ )
	{
		memcpy( mdi->sequences[k].tag, "HSEQ", 4 );
		mdi->sequences[k].status = SEQ_FREE;
		mdi->sequences[k].driver = mdi;
	}

	mdi->event_trap = 0;
	mdi->timbre_trap = 0;
	mdi->interval_time = 1000000 / AIL_preference[MDI_SERVICE_RATE];
	mdi->disable = 0;
	mdi->released = 0;
	mdi->master_volume = 127;

	for( k = 0; k < NUM_CHANS; k++ )
	{
		mdi->lock[k] = CHAN_FREE;
		mdi->locker[k] = 0;
		mdi->owner[k] = 0;
		mdi->user[k] = 0;
		mdi->state[k] = 0;
		mdi->notes[k] = 0;
	}

	mdi->timer = AIL_register_timer( XMI_serve );
	if( mdi->timer == -1 )
	{
		AIL_set_error( "Out of timer handles." );
		AIL_mem_free_lock( mdi->sequences );

		if( mdi->deviceid != MIDI_NULL_DRIVER )
			midiOutClose( mdi->hMidiOut );

		AIL_mem_free_lock( mdi );
		return 1;
	}

	AIL_set_timer_user( mdi->timer, (U32)mdi );

	mdi->mhdr = (MIDIHDR*)AIL_mem_alloc_lock( sizeof(MIDIHDR) );
	if( !mdi->mhdr )
	{
		AIL_set_error( "Could not allocate MIDIHDR structure." );
		AIL_release_timer_handle( mdi->timer );
		AIL_mem_free_lock( mdi->sequences );

		if( mdi->deviceid != MIDI_NULL_DRIVER )
			midiOutClose( mdi->hMidiOut );

		AIL_mem_free_lock( mdi );
		return 1;
	}

	memset( mdi->mhdr, 0, sizeof(MIDIHDR) );

	mdi->sysex_buffer = (U8*)AIL_mem_alloc_lock( AIL_preference[MDI_SYSEX_BUFFER_SIZE] );
	if( !mdi->sysex_buffer )
	{
		AIL_set_error( "Could not allocate system exclusive buffer." );
		AIL_mem_free_lock( mdi->mhdr );
		AIL_release_timer_handle( mdi->timer );
		AIL_mem_free_lock( mdi->sequences );

		if( mdi->deviceid != MIDI_NULL_DRIVER )
			midiOutClose( mdi->hMidiOut );

		AIL_mem_free_lock( mdi );
		return 1;
	}

	memset( mdi->sysex_buffer, 0, AIL_preference[MDI_SYSEX_BUFFER_SIZE] );

	mdi->mhdr->lpData = (LPSTR)mdi->sysex_buffer;
	mdi->mhdr->dwBufferLength = AIL_preference[MDI_SYSEX_BUFFER_SIZE];

	if( mdi->deviceid != MIDI_NULL_DRIVER )
	{
		result = midiOutPrepareHeader( mdi->hMidiOut, mdi->mhdr, sizeof(MIDIHDR) );
		if( result )
		{
			AIL_sprintf( error_text, "midiOutPrepareHeader() failed, code $%X\n", result );
			AIL_set_error( error_text );

			AIL_mem_free_lock( mdi->sysex_buffer );
			AIL_mem_free_lock( mdi->mhdr );
			AIL_release_timer_handle( mdi->timer );
			AIL_mem_free_lock( mdi->sequences );
			midiOutClose( mdi->hMidiOut );
			AIL_mem_free_lock( mdi );
			return result;
		}
	}

	XMI_init_channels( mdi );

	AIL_set_timer_frequency( mdi->timer, AIL_preference[MDI_SERVICE_RATE] );
	AIL_start_timer( mdi->timer );

	if( MDI_first )
		mdi->next = MDI_first;
	else
		mdi->next = 0;

	MDI_first = mdi;
	return 0;
}

/*-----------------------------------------------------------------------------
	Sequences.
-----------------------------------------------------------------------------*/

static void XMI_reset_sequence( HSEQUENCE S );

// FUNCTION: MSS32 0x21118af0
HSEQUENCE AILCALL AIL_API_allocate_sequence_handle( HMDIDRIVER mdi )
{
	S32 k;
	HSEQUENCE seq;

	AIL_lock();

	for( k = 0; k < mdi->n_sequences; k++ )
	{
		if( mdi->sequences[k].status == SEQ_FREE )
			break;
	}

	if( k == mdi->n_sequences )
	{
		AIL_set_error( "Out of sequence handles." );
		AIL_unlock();
		return 0;
	}

	seq = &mdi->sequences[k];
	seq->status = SEQ_DONE;

	XMI_reset_sequence( seq );

	seq->EOS = 0;

	AIL_unlock();
	return seq;
}

// FUNCTION: MSS32 0x21118b70
static void XMI_reset_sequence( HSEQUENCE S )
{
	S32 k;

	for( k = 0; k < NUM_CHANS; k++ )
		S->chan_map[k] = k;

	memset( &reset_log, -1, sizeof(reset_log) );
	S->shadow = reset_log;

	for( k = 0; k < FOR_NEST; k++ )
		S->FOR_loop_count[k] = -1;

	for( k = 0; k < MAX_NOTES; k++ )
		S->note_chan[k] = -1;

	S->note_count = 0;
	S->interval_count = 0;
	S->beat_count = 0;
	S->beat_fraction = 0;
	S->time_fraction = 0;
	S->interval_num = 0;
	S->measure_count = -1;
	S->time_numerator = 4;
	S->time_per_beat = 8000000;
}

// FUNCTION: MSS32 0x21118c00
void AILCALL AIL_API_release_sequence_handle( HSEQUENCE S )
{
	if( !S )
		return;

	AIL_stop_sequence( S );
	S->status = SEQ_FREE;
}

static U32 AILCALL XMI_swap32( U32 value );
static void XMI_rewind_sequence( HSEQUENCE S );

// FUNCTION: MSS32 0x21118c20
S32 AILCALL AIL_API_init_sequence( HSEQUENCE S, const void* start, S32 sequence_num )
{
	U8* image;
	U8* chunk;
	U8* end;
	U32 k;
	U32 m;
	U32 bank;
	U32 patch;

	if( !S )
		return 0;

	AIL_lock();

	S->status = SEQ_DONE;

	image = XMI_find_sequence( start, sequence_num );
	if( !image )
	{
		AIL_set_error( "No valid XMIDI sequences present in file." );
		AIL_unlock();
		return 0;
	}

	end = image + XMI_swap32( *(U32*)( image + 4 ) ) + 8;

	S->TIMB = 0;
	S->RBRN = 0;
	S->EVNT = 0;

	for( chunk = image + 12; chunk < end; chunk += XMI_swap32( *(U32*)( chunk + 4 ) ) + 8 )
	{
		if( !AIL_strnicmp( (char*)chunk, "TIMB", 4 ) )
			S->TIMB = chunk;

		if( !AIL_strnicmp( (char*)chunk, "RBRN", 4 ) )
			S->RBRN = chunk;

		if( !AIL_strnicmp( (char*)chunk, "EVNT", 4 ) )
			S->EVNT = chunk;
	}

	if( !S->EVNT )
	{
		AIL_set_error( "Invalid XMIDI sequence." );
		AIL_unlock();
		return 0;
	}

	S->ICA = 0;
	S->prefix_callback = 0;
	S->trigger_callback = 0;
	S->beat_callback = 0;
	S->EOS = 0;
	S->loop_count = 1;

	XMI_rewind_sequence( S );

	S->volume = AIL_preference[MDI_DEFAULT_VOLUME];
	S->volume_target = AIL_preference[MDI_DEFAULT_VOLUME];
	S->volume_period = 0;
	S->volume_accum = 0;
	S->tempo_percent = 100;
	S->tempo_target = 100;
	S->tempo_period = 0;
	S->tempo_accum = 0;
	S->tempo_error = 0;

	// Ask the application for the timbres the sequence uses, and drop the
	// ones it takes care of.
	if( S->TIMB )
	{
		memcpy( TIMB_copy, S->TIMB, ( XMI_swap32( *(U32*)( (U8*)S->TIMB + 4 ) ) + 8 > sizeof(TIMB_copy) ) ? sizeof(TIMB_copy) : XMI_swap32( *(U32*)( (U8*)S->TIMB + 4 ) ) + 8 );

		if( S->driver->timbre_trap )
		{
			for( k = 0; k < *(U16*)( TIMB_copy + 8 ); )
			{
				patch = ((U16*)( TIMB_copy + 10 ))[k] & 0xFF;
				bank = ((U16*)( TIMB_copy + 10 ))[k] >> 8;
				if( !S->driver->timbre_trap( S->driver, bank, patch ) )
					k++;
				else
				{
					for( m = k + 1; m < *(U16*)( TIMB_copy + 8 ); m++ )
						((U16*)( TIMB_copy + 10 ))[m - 1] = ((U16*)( TIMB_copy + 10 ))[m];

					( *(U16*)( TIMB_copy + 8 ) )--;

					if( TIMB_copy[5] < 2 )
					{
						TIMB_copy[5] -= 2;
						TIMB_copy[4]--;
					}
					else
						TIMB_copy[5] -= 2;
				}
			}
		}
	}

	AIL_unlock();
	return 1;
}

// The chunk sizes of an IFF file are big-endian.
// FUNCTION: MSS32 0x21118e60
static U32 AILCALL XMI_swap32( U32 value )
{
	return ( ( value & 0xFF ) << 24 ) + ( ( value & 0xFF00 ) << 8 ) + ( ( ( value >> 16 ) & 0xFF ) << 8 ) + ( value >> 24 );
}

// FUNCTION: MSS32 0x21118e90
static void XMI_rewind_sequence( HSEQUENCE S )
{
	XMI_reset_sequence( S );
	S->EVNT_ptr = (U8*)S->EVNT + 8;
}

// FUNCTION: MSS32 0x21118eb0
void AILCALL AIL_API_start_sequence( HSEQUENCE S )
{
	if( !S || S->status == SEQ_FREE )
		return;

	AIL_stop_sequence( S );

	XMI_rewind_sequence( S );

	S->status = SEQ_PLAYING;

	if( S->driver->released )
	{
		AIL_stop_sequence( S );
		S->status = SEQ_PLAYINGBUTRELEASED;
	}
}

static void XMI_flush_note_queue( HSEQUENCE S );

// FUNCTION: MSS32 0x21118f00
void AILCALL AIL_API_stop_sequence( HSEQUENCE S )
{
	HMDIDRIVER mdi;
	S32 k;
	S32 phys;

	if( !S || ( S->status != SEQ_PLAYING && S->status != SEQ_PLAYINGBUTRELEASED ) )
		return;

	S->status = SEQ_STOPPED;

	XMI_flush_note_queue( S );

	mdi = S->driver;

	// Let go of what the sequence held on to.
	for( k = 0; k < NUM_CHANS; k++ )
	{
		phys = S->chan_map[k];

		if( S->shadow.sus[k] >= 64 )
			XMI_MIDI_message( mdi, phys | 0xB0, 0x40, 0 );

		if( S->shadow.c_prot[k] >= 64 )
			mdi->lock[phys] = CHAN_FREE;

		if( S->shadow.c_v_prot[k] >= 64 )
			XMI_MIDI_message( mdi, phys | 0xB0, 0x70, 0 );

		if( S->shadow.c_lock[k] >= 64 )
			AIL_release_channel( mdi, phys + 1 );
	}
}

// FUNCTION: MSS32 0x21118fc0
static void XMI_flush_note_queue( HSEQUENCE S )
{
	S32 k;
	S32 flushed;

	flushed = 0;

	for( k = 0; k < MAX_NOTES; k++ )
	{
		if( S->note_chan[k] != -1 )
		{
			XMI_send_channel_voice_message( S, S->note_chan[k] | 0x80, S->note_num[k], 0, 0 );
			S->note_chan[k] = -1;
			flushed++;
		}
	}

	S->note_count = 0;

	// Give the device time to turn the notes off.
	if( flushed && !AIL_background() )
		AIL_delay( 3 );
}

static void XMI_refresh_channel( HSEQUENCE S, S32 channel );

// FUNCTION: MSS32 0x21119030
void AILCALL AIL_API_resume_sequence( HSEQUENCE S )
{
	HMDIDRIVER mdi;
	S32 k;
	S32 lock;

	if( !S )
		return;

	if( S->status == SEQ_STOPPED )
	{
		mdi = S->driver;

		// Lock the channels the sequence had locked again, where it can.
		for( k = 0; k < NUM_CHANS; k++ )
		{
			if( S->shadow.c_lock[k] >= 64 )
			{
				lock = AIL_lock_channel( mdi ) - 1;
				if( lock == -1 )
					lock = k;

				S->chan_map[k] = lock;
			}
		}

		for( k = 0; k < NUM_CHANS; k++ )
			XMI_refresh_channel( S, k );
	}
	else if( S->status != SEQ_DONE )
		return;

	S->status = SEQ_PLAYING;

	if( S->driver->released )
	{
		AIL_stop_sequence( S );
		S->status = SEQ_PLAYINGBUTRELEASED;
	}
}

// Sends a channel's logged controllers again.
// FUNCTION: MSS32 0x211190c0
static void XMI_refresh_channel( HSEQUENCE S, S32 channel )
{
	if( S->shadow.gm_bank_l[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x20, S->shadow.gm_bank_l[channel], 0 );

	if( S->shadow.gm_bank_m[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x00, S->shadow.gm_bank_m[channel], 0 );

	if( S->shadow.bank[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x72, S->shadow.bank[channel], 0 );

	if( S->shadow.program[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xC0, S->shadow.program[channel], 0, 0 );

	if( S->shadow.pitch_h[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xE0, S->shadow.pitch_l[channel], S->shadow.pitch_h[channel], 0 );

	if( S->shadow.c_mute[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x6B, S->shadow.c_mute[channel], 0 );

	if( S->shadow.c_prot[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x6F, S->shadow.c_prot[channel], 0 );

	if( S->shadow.c_v_prot[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x70, S->shadow.c_v_prot[channel], 0 );

	if( S->shadow.mod[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x01, S->shadow.mod[channel], 0 );

	if( S->shadow.vol[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x07, S->shadow.vol[channel], 0 );

	if( S->shadow.pan[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x0A, S->shadow.pan[channel], 0 );

	if( S->shadow.exp[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x0B, S->shadow.exp[channel], 0 );

	if( S->shadow.sus[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x40, S->shadow.sus[channel], 0 );

	if( S->shadow.reverb[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x5B, S->shadow.reverb[channel], 0 );

	if( S->shadow.chorus[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x5D, S->shadow.chorus[channel], 0 );

	if( S->shadow.bend_range[channel] != -1 )
		XMI_send_channel_voice_message( S, channel | 0xB0, 0x6A, S->shadow.bend_range[channel], 0 );
}

// FUNCTION: MSS32 0x211192d0
void AILCALL AIL_API_end_sequence( HSEQUENCE S )
{
	if( !S || S->status == SEQ_FREE || S->status == SEQ_DONE )
		return;

	AIL_stop_sequence( S );

	S->status = SEQ_DONE;

	if( S->EOS )
		S->EOS( S );
}

// FUNCTION: MSS32 0x21119310
void AILCALL AIL_API_set_sequence_loop_count( HSEQUENCE S, S32 loop_count )
{
	if( S )
		S->loop_count = loop_count;
}

// FUNCTION: MSS32 0x21119330
void AILCALL AIL_API_set_sequence_tempo( HSEQUENCE S, S32 tempo, S32 milliseconds )
{
	if( !S )
		return;

	lock_increment( &S->driver->disable );

	S->tempo_target = tempo;

	if( S->tempo_percent != tempo )
	{
		if( !milliseconds )
			S->tempo_percent = tempo;
		else
		{
			S->tempo_accum = 0;
			S->tempo_period = ( milliseconds * 1000 ) / abs( S->tempo_percent - tempo );
		}
	}

	lock_decrement( &S->driver->disable );
}

// FUNCTION: MSS32 0x211193a0
void AILCALL AIL_API_set_sequence_volume( HSEQUENCE S, S32 volume, S32 milliseconds )
{
	if( !S )
		return;

	lock_increment( &S->driver->disable );

	S->volume_target = volume;

	if( S->volume != volume )
	{
		if( !milliseconds )
			S->volume = volume;
		else
		{
			S->volume_accum = 0;
			S->volume_period = ( milliseconds * 1000 ) / abs( S->volume - volume );
		}

		XMI_update_volume( S );
	}

	lock_decrement( &S->driver->disable );
}

// FUNCTION: MSS32 0x21119410
S32 AILCALL AIL_API_sequence_loop_count( HSEQUENCE S )
{
	if( !S )
		return -1;

	return S->loop_count;
}

// FUNCTION: MSS32 0x21119430
void AILCALL AIL_API_set_XMIDI_master_volume( HMDIDRIVER mdi, S32 master_volume )
{
	HSEQUENCE seq;
	S32 k;

	if( mdi->master_volume == master_volume )
		return;

	mdi->master_volume = master_volume;

	lock_increment( &mdi->disable );

	for( k = mdi->n_sequences, seq = mdi->sequences; k; k--, seq++ )
	{
		if( seq->status == SEQ_PLAYING || seq->status == SEQ_PLAYINGBUTRELEASED )
			XMI_update_volume( seq );
	}

	lock_decrement( &mdi->disable );
}

// FUNCTION: MSS32 0x21119490
S32 AILCALL AIL_API_XMIDI_master_volume( HMDIDRIVER mdi )
{
	return mdi->master_volume;
}

// FUNCTION: MSS32 0x211194a0
S32 AILCALL AIL_API_sequence_tempo( HSEQUENCE S )
{
	if( !S )
		return 0;

	return S->tempo_percent;
}

// FUNCTION: MSS32 0x211194c0
S32 AILCALL AIL_API_sequence_volume( HSEQUENCE S )
{
	if( !S )
		return 0;

	return S->volume;
}

// FUNCTION: MSS32 0x211194e0
S32 AILCALL AIL_API_active_sequence_count( HMDIDRIVER mdi )
{
	S32 k;
	S32 active;

	active = 0;

	for( k = 0; k < mdi->n_sequences; k++ )
	{
		if( mdi->sequences[k].status == SEQ_PLAYING || mdi->sequences[k].status == SEQ_PLAYINGBUTRELEASED )
			active++;
	}

	return active;
}

static S32 XMI_read_log( CTRL_LOG* log, S32 status, S32 data_1 );

// FUNCTION: MSS32 0x21119510
S32 AILCALL AIL_API_controller_value( HSEQUENCE S, S32 channel, S32 controller_num )
{
	if( !S )
		return -1;

	return XMI_read_log( &S->shadow, ( channel - 1 ) | 0xB0, controller_num );
}

// FUNCTION: MSS32 0x21119540
static S32 XMI_read_log( CTRL_LOG* log, S32 status, S32 data_1 )
{
	S32 st;
	S32 ch;

	st = status & 0xF0;
	ch = status & 0x0F;

	switch( st )
	{
		case 0xB0:
			switch( data_1 )
			{
				case 0x6E:	return log->c_lock[ch];
				case 0x6F:	return log->c_prot[ch];
				case 0x6B:	return log->c_mute[ch];
				case 0x70:	return log->c_v_prot[ch];
				case 0x72:	return log->bank[ch];
				case 0x20:	return log->gm_bank_l[ch];
				case 0x00:	return log->gm_bank_m[ch];
				case 0x73:	return log->indirect[ch];
				case 0x77:	return log->callback[ch];
				case 0x01:	return log->mod[ch];
				case 0x07:	return log->vol[ch];
				case 0x0A:	return log->pan[ch];
				case 0x0B:	return log->exp[ch];
				case 0x40:	return log->sus[ch];
				case 0x5B:	return log->reverb[ch];
				case 0x5D:	return log->chorus[ch];
				case 0x64:	return log->RPN_L[ch];
				case 0x65:	return log->RPN_M[ch];
				case 0x6A:	return log->bend_range[ch];
			}
			break;

		case 0xC0:
			return log->program[ch];

		case 0xE0:
			return log->pitch_l[ch] | ( log->pitch_h[ch] << 7 );
	}

	return -1;
}

// FUNCTION: MSS32 0x21119740
S32 AILCALL AIL_API_channel_notes( HSEQUENCE S, S32 channel )
{
	S32 k;
	S32 count;

	if( !S )
		return 0;

	count = 0;

	for( k = 0; k < NUM_CHANS; k++ )
	{
		if( S->note_chan[k] == channel - 1 )
			count++;
	}

	return count;
}

// FUNCTION: MSS32 0x21119780
void AILCALL AIL_API_sequence_position( HSEQUENCE S, S32* beat, S32* measure )
{
	S32 b;
	S32 m;
	S32 fraction;
	S32 k;

	if( !S )
		return;

	lock_increment( &S->driver->disable );

	// Where the sequence will be once the quantisation advance is played.
	b = S->beat_count;
	m = S->measure_count;
	fraction = S->beat_fraction;

	for( k = 0; k < AIL_preference[MDI_QUANT_ADVANCE]; k++ )
	{
		fraction += S->time_fraction;

		if( fraction >= S->time_per_beat )
		{
			fraction -= S->time_per_beat;

			if( ++b >= S->time_numerator )
			{
				b = 0;
				m++;
			}
		}
	}

	if( m < 0 )
		m = 0;

	if( measure )
		*measure = m;

	if( beat )
		*beat = b;

	lock_decrement( &S->driver->disable );
}

// FUNCTION: MSS32 0x211197f0
void AILCALL AIL_API_branch_index( HSEQUENCE S, U32 marker )
{
	RBRN_CHUNK* RBRN;
	RBRN_ENTRY* entry;
	S32 count;
	S32 k;

	if( !S || !( RBRN = (RBRN_CHUNK*)S->RBRN ) )
		return;

	count = RBRN->count;
	entry = RBRN->entry;

	for( k = 0; k < count; k++ )
	{
		if( entry[k].marker == marker )
			break;
	}

	if( k == count )
		return;

	S->EVNT_ptr = (U8*)S->EVNT + entry[k].offset + 8;
	S->interval_count = 0;

	if( !AIL_preference[MDI_ALLOW_LOOP_BRANCHING] )
	{
		for( k = 0; k < FOR_NEST; k++ )
			S->FOR_loop_count[k] = -1;
	}
}

// FUNCTION: MSS32 0x21119870
AILPREFIXCB AILCALL AIL_API_register_prefix_callback( HSEQUENCE S, AILPREFIXCB callback )
{
	AILPREFIXCB old;

	if( !S )
		return 0;

	old = S->prefix_callback;
	S->prefix_callback = callback;
	return old;
}

// FUNCTION: MSS32 0x21119890
AILTRIGGERCB AILCALL AIL_API_register_trigger_callback( HSEQUENCE S, AILTRIGGERCB callback )
{
	AILTRIGGERCB old;

	if( !S )
		return 0;

	old = S->trigger_callback;
	S->trigger_callback = callback;
	return old;
}

// FUNCTION: MSS32 0x211198b0
AILSEQUENCECB AILCALL AIL_API_register_sequence_callback( HSEQUENCE S, AILSEQUENCECB callback )
{
	AILSEQUENCECB old;

	if( !S )
		return 0;

	old = S->EOS;
	S->EOS = callback;
	return old;
}

// FUNCTION: MSS32 0x211198d0
AILBEATCB AILCALL AIL_API_register_beat_callback( HSEQUENCE S, AILBEATCB callback )
{
	AILBEATCB old;

	if( !S )
		return 0;

	old = S->beat_callback;
	S->beat_callback = callback;
	return old;
}

// FUNCTION: MSS32 0x211198f0
AILEVENTCB AILCALL AIL_API_register_event_callback( HMDIDRIVER mdi, AILEVENTCB callback )
{
	AILEVENTCB old;

	old = mdi->event_trap;
	mdi->event_trap = callback;
	return old;
}

// FUNCTION: MSS32 0x21119910
AILTIMBRECB AILCALL AIL_API_register_timbre_callback( HMDIDRIVER mdi, AILTIMBRECB callback )
{
	AILTIMBRECB old;

	old = mdi->timbre_trap;
	mdi->timbre_trap = callback;
	return old;
}

// FUNCTION: MSS32 0x21119930
void AILCALL AIL_API_set_sequence_user_data( HSEQUENCE S, U32 index, S32 value )
{
	if( S )
		S->user_data[index] = value;
}

// FUNCTION: MSS32 0x21119950
S32 AILCALL AIL_API_sequence_user_data( HSEQUENCE S, U32 index )
{
	if( !S )
		return 0;

	return S->user_data[index];
}

// FUNCTION: MSS32 0x21119970
void AILCALL AIL_API_register_ICA_array( HSEQUENCE S, U8* array )
{
	if( S )
		S->ICA = array;
}

/*-----------------------------------------------------------------------------
	Channels.
-----------------------------------------------------------------------------*/

// Takes the physical channel that matters least for the application's own
// use: the one least recently turned to by a sequence, preferring channels
// nothing protects. Returns it counted from 1, or 0.
// FUNCTION: MSS32 0x21119990
S32 AILCALL AIL_API_lock_channel( HMDIDRIVER mdi )
{
	S32 k;
	S32 ch;
	S32 best;
	HSEQUENCE seq;
	S32 left;

	lock_increment( &mdi->disable );

	ch = -1;
	best = 0x7FFFFFFF;

	for( k = 8; k >= 1; k-- )
	{
		if( k == 9 )
			continue;

		if( mdi->lock[k] != CHAN_LOCKED && mdi->lock[k] != CHAN_PROTECTED && mdi->notes[k] < best )
		{
			best = mdi->notes[k];
			ch = k;
		}
	}

	if( ch == -1 )
	{
		for( k = 8; k >= 1; k-- )
		{
			if( k == 9 )
				continue;

			if( mdi->lock[k] != CHAN_LOCKED && mdi->notes[k] < best )
			{
				best = mdi->notes[k];
				ch = k;
			}
		}

		if( ch == -1 )
		{
			lock_decrement( &mdi->disable );
			return 0;
		}
	}

	XMI_MIDI_message( mdi, ch | 0xB0, 0x40, 0 );

	// Turn off the notes sequences play on the channel.
	for( left = mdi->n_sequences, seq = mdi->sequences; left; left--, seq++ )
	{
		if( seq->status == SEQ_FREE )
			continue;

		for( k = 0; k < MAX_NOTES; k++ )
		{
			if( seq->note_chan[k] != -1 && seq->chan_map[seq->note_chan[k]] == ch )
			{
				XMI_send_channel_voice_message( seq, seq->note_chan[k] | 0x80, seq->note_num[k], 0, 0 );
				seq->note_chan[k] = -1;
			}
		}
	}

	mdi->state[ch] = mdi->lock[ch];
	mdi->lock[ch] = CHAN_LOCKED;
	mdi->locker[ch] = 0;
	mdi->owner[ch] = mdi->user[ch];

	lock_decrement( &mdi->disable );

	return ch + 1;
}

// FUNCTION: MSS32 0x21119af0
void AILCALL AIL_API_release_channel( HMDIDRIVER mdi, S32 channel )
{
	S32 ch;
	HSEQUENCE seq;
	S32 left;
	S32 k;

	ch = channel - 1;

	if( mdi->lock[ch] != CHAN_LOCKED )
		return;

	lock_increment( &mdi->disable );

	mdi->lock[ch] = mdi->state[ch];
	mdi->user[ch] = mdi->owner[ch];

	XMI_MIDI_message( mdi, ch | 0xB0, 0x40, 0 );

	for( left = mdi->n_sequences, seq = mdi->sequences; left; left--, seq++ )
	{
		if( seq->status == SEQ_FREE )
			continue;

		for( k = 0; k < MAX_NOTES; k++ )
		{
			if( seq->note_chan[k] != -1 && seq->chan_map[seq->note_chan[k]] == ch )
			{
				XMI_send_channel_voice_message( seq, seq->note_chan[k] | 0x80, seq->note_num[k], 0, 0 );
				seq->note_chan[k] = -1;
			}
		}
	}

	// Give the channel's state back to the sequence that owned it.
	seq = mdi->owner[ch];
	if( seq && seq->status != SEQ_FREE )
		XMI_refresh_channel( seq, ch );

	lock_decrement( &mdi->disable );
}

// FUNCTION: MSS32 0x21119bf0
void AILCALL AIL_API_map_sequence_channel( HSEQUENCE S, S32 seq_channel, S32 new_channel )
{
	HMDIDRIVER mdi;

	if( !S )
		return;

	S->chan_map[seq_channel - 1] = new_channel - 1;

	mdi = S->driver;

	if( mdi->lock[new_channel - 1] == CHAN_LOCKED && mdi->locker[new_channel - 1] != S )
		mdi->locker[new_channel - 1] = S;
}

// FUNCTION: MSS32 0x21119c30
S32 AILCALL AIL_API_true_sequence_channel( HSEQUENCE S, S32 seq_channel )
{
	if( !S )
		return 0;

	return S->chan_map[seq_channel - 1] + 1;
}

// FUNCTION: MSS32 0x21119c50
void AILCALL AIL_API_send_channel_voice_message( HMDIDRIVER mdi, HSEQUENCE S, S32 status, S32 data_1, S32 data_2 )
{
	if( !mdi )
	{
		if( !S )
			return;

		mdi = S->driver;
	}

	lock_increment( &mdi->disable );

	if( !S )
	{
		// Without a sequence the master volume still applies.
		if( ( status & 0xF0 ) == 0xB0 && data_1 == 0x07 )
		{
			data_2 = ( mdi->master_volume * data_2 ) / 127;

			if( data_2 > 127 )
				data_2 = 127;
			else if( data_2 < 0 )
				data_2 = 0;
		}

		if( !mdi->event_trap || !mdi->event_trap( mdi, 0, status, data_1, data_2 ) )
			XMI_MIDI_message( mdi, status, data_1, data_2 );
	}
	else
		XMI_send_channel_voice_message( S, status, data_1, data_2, 0 );

	lock_decrement( &mdi->disable );
}

// FUNCTION: MSS32 0x21119d30
void AILCALL AIL_API_send_sysex_message( HMDIDRIVER mdi, const void* buffer )
{
	U8* data;
	S32 size;

	lock_increment( &mdi->disable );

	data = (U8*)buffer + 1;
	size = XMI_read_VLN( &data );

	XMI_send_sysex_message( mdi, (U8*)buffer, data + size - (U8*)buffer );

	lock_decrement( &mdi->disable );
}

/*-----------------------------------------------------------------------------
	Positions in milliseconds.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x21119d80
void AILCALL AIL_API_sequence_ms_position( HSEQUENCE S, S32* total_milliseconds, S32* current_milliseconds )
{
	U8* p;
	S32 st;
	S32 total;
	S32 current;
	S32 size;

	total = 0;
	current = -1;

	p = (U8*)S->EVNT + 8;

	// Add up the intervals of the whole sequence, noting where the play
	// position is passed.
	for( ;; )
	{
		st = *p;

		if( p - S->EVNT_ptr >= 0 && current == -1 )
		{
			current = total;
			if( S->interval_count >= 0 )
				current = total - S->interval_count;
		}

		if( st < 0x80 )
		{
			total += st;
			p++;
			continue;
		}

		switch( st )
		{
			case 0xF0:
			case 0xF7:
				p++;
				p += XMI_read_VLN( &p );
				break;

			case 0xFF:
				p++;
				st = *p++;
				size = XMI_read_VLN( &p );

				if( st == 0x2F )
					goto done;

				p += size;
				break;

			default:
				p += XMI_message_size( st & 0xF0 );

				if( ( st & 0xF0 ) == 0x90 )
					XMI_read_VLN( &p );
				break;
		}
	}

done:
	if( total_milliseconds )
		*total_milliseconds = ( total * 1000 ) / AIL_get_preference( MDI_SERVICE_RATE );

	if( current_milliseconds )
		*current_milliseconds = ( current * 1000 ) / AIL_get_preference( MDI_SERVICE_RATE );
}

static void XMI_update_channels( HSEQUENCE S, CTRL_LOG* old_log, CTRL_LOG* new_log );

// FUNCTION: MSS32 0x21119ea0
void AILCALL AIL_API_set_sequence_ms_position( HSEQUENCE S, S32 milliseconds )
{
	U8* p;
	S32 now;
	S32 target;
	S32 st;
	S32 size;
	S32 k;
	HMDIDRIVER mdi;
	CTRL_LOG log;

	p = (U8*)S->EVNT + 8;
	target = ( AIL_get_preference( MDI_SERVICE_RATE ) * milliseconds ) / 1000;

	log = S->shadow;
	now = 0;

	XMI_flush_note_queue( S );

	mdi = S->driver;

	for( k = 0; k < NUM_CHANS; k++ )
	{
		if( S->shadow.sus[k] >= 64 )
			XMI_MIDI_message( mdi, S->chan_map[k] | 0xB0, 0x40, 0 );
	}

	// Run through the events up to the new position, logging the
	// controllers without playing anything.
	while( 1 )
	{
		st = *p;

		if( now >= target )
			break;

		if( st < 0x80 )
		{
			now += st;
			p++;
			continue;
		}

		switch( st )
		{
			case 0xF0:
			case 0xF7:
				p++;
				p += XMI_read_VLN( &p );
				break;

			case 0xFF:
				p++;
				st = *p++;
				size = XMI_read_VLN( &p );

				if( st == 0x2F )
					goto update;

				p += size;
				break;

			default:
				XMI_write_log( &S->shadow, st, p[1], p[2] );

				p += XMI_message_size( st );

				if( ( st & 0xF0 ) == 0x90 )
					XMI_read_VLN( &p );
				break;
		}
	}

	S->EVNT_ptr = p;

update:
	XMI_update_channels( S, &log, &S->shadow );
}

// Sends the controllers that differ between two logs.
// FUNCTION: MSS32 0x2111a020
static void XMI_update_channels( HSEQUENCE S, CTRL_LOG* old_log, CTRL_LOG* new_log )
{
	S32 ch;

	for( ch = 0; ch <= NUM_CHANS - 1; ch++ )
	{
		if( new_log->gm_bank_l[ch] != old_log->gm_bank_l[ch] && new_log->gm_bank_l[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x20, new_log->gm_bank_l[ch], 0 );

		if( new_log->gm_bank_m[ch] != old_log->gm_bank_m[ch] && new_log->gm_bank_m[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x00, new_log->gm_bank_m[ch], 0 );

		if( new_log->bank[ch] != old_log->bank[ch] && new_log->bank[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x72, new_log->bank[ch], 0 );

		if( new_log->program[ch] != old_log->program[ch] && new_log->program[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xC0, new_log->program[ch], 0, 0 );

		if( new_log->pitch_h[ch] != old_log->pitch_h[ch] && new_log->pitch_h[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xE0, new_log->pitch_l[ch], new_log->pitch_h[ch], 0 );

		if( new_log->c_mute[ch] != old_log->c_mute[ch] && new_log->c_mute[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x6B, new_log->c_mute[ch], 0 );

		if( new_log->c_prot[ch] != old_log->c_prot[ch] && new_log->c_prot[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x6F, new_log->c_prot[ch], 0 );

		if( new_log->c_v_prot[ch] != old_log->c_v_prot[ch] && new_log->c_v_prot[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x70, new_log->c_v_prot[ch], 0 );

		if( new_log->mod[ch] != old_log->mod[ch] && new_log->mod[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x01, new_log->mod[ch], 0 );

		if( new_log->vol[ch] != old_log->vol[ch] && new_log->vol[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x07, new_log->vol[ch], 0 );

		if( new_log->pan[ch] != old_log->pan[ch] && new_log->pan[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x0A, new_log->pan[ch], 0 );

		if( new_log->exp[ch] != old_log->exp[ch] && new_log->exp[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x0B, new_log->exp[ch], 0 );

		if( new_log->sus[ch] != old_log->sus[ch] && new_log->sus[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x40, new_log->sus[ch], 0 );

		if( new_log->reverb[ch] != old_log->reverb[ch] && new_log->reverb[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x5B, new_log->reverb[ch], 0 );

		if( new_log->chorus[ch] != old_log->chorus[ch] && new_log->chorus[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x5D, new_log->chorus[ch], 0 );

		if( new_log->bend_range[ch] != old_log->bend_range[ch] && new_log->bend_range[ch] != -1 )
			XMI_send_channel_voice_message( S, ch | 0xB0, 0x6A, new_log->bend_range[ch], 0 );

		// Give slow devices time to keep up.
		if( !( ch & 3 ) && !AIL_background() )
			AIL_delay( 1 );
	}
}
