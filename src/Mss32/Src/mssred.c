/*=============================================================================
	mssred.c: Red Book (CD audio) playback through MCI.

	A handle names an open MCI CD audio device. The CD's volume is set with
	the first mixer that has a CD line with a volume control, or else with
	the first auxiliary device that is a CD player with a volume.
=============================================================================*/

#include "mssint.h"

#define REDBOOK_ERROR		0
#define REDBOOK_PLAYING		1
#define REDBOOK_PAUSED		2
#define REDBOOK_STOPPED		3

typedef struct
{
	U32		DeviceID;
	U32		paused;
	U32		pause_pos;			// where a pause stopped the play
	U32		end;				// where the last play was to end
} REDBOOK;

// The device that sets the CD volume: a mixer, or an auxiliary device.
static HMIXER mixer = (HMIXER)-1;

// Mixed into a CD's ID.
static U32 keys[4] = { 0xB16EADE1, 0x471F295A, 0x38BCA4D5, 0xE41926FC };

static MIXERCONTROLDETAILS				details;
static MIXERLINE						line;
static MIXERCONTROL						control;
static MIXERLINECONTROLS				lc;
static MIXERCONTROLDETAILS_UNSIGNED		vol[2];
static S32								opened;			// handles open
static S32								using_mixer;	// else an auxiliary device

// Opens a CD device and finds the volume control, for the first handle.
// FUNCTION: MSS32 0x21120a30
static U32 open_device( U16 id, U32 flags, MCI_OPEN_PARMS* mop )
{
	MCI_SET_PARMS set;
	AUXCAPS caps;
	REDBOOK* R;
	U32 n;

	AIL_serve();

	if( mciSendCommand( id, MCI_OPEN, flags, (DWORD)mop ) )
	{
		AIL_serve();

		if( mciSendCommand( id, MCI_OPEN, flags | MCI_OPEN_SHAREABLE, (DWORD)mop ) )
			return 0;
	}

	AIL_serve();

	set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
	mciSendCommand( mop->wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set );

	AIL_serve();

	R = (REDBOOK*)AIL_mem_alloc_lock( sizeof(REDBOOK) );
	R->paused = 0;
	R->DeviceID = mop->wDeviceID;

	if( ++opened == 1 )
	{
		n = mixerGetNumDevs();

		while( n )
		{
			if( !mixerOpen( &mixer, --n, 0, 0, 0 ) )
			{
				memset( &line, 0, sizeof(line) );
				line.cbStruct = sizeof(line);
				line.dwComponentType = MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC;

				if( !mixerGetLineInfo( (HMIXEROBJ)mixer, &line, MIXER_GETLINEINFOF_COMPONENTTYPE ) )
				{
					memset( &lc, 0, sizeof(lc) );
					memset( &control, 0, sizeof(control) );

					lc.cbStruct = sizeof(lc);
					lc.dwLineID = line.dwLineID;
					lc.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
					lc.cControls = 1;
					lc.cbmxctrl = sizeof(control);
					lc.pamxctrl = &control;

					if( !mixerGetLineControls( (HMIXEROBJ)mixer, &lc, MIXER_GETLINECONTROLSF_ONEBYTYPE ) )
					{
						memset( &details, 0, sizeof(details) );

						memset( vol, 0, sizeof(vol) );

						details.cbStruct = sizeof(details);
						details.dwControlID = control.dwControlID;
						details.cChannels = line.cChannels;
						details.cbDetails = sizeof(MIXERCONTROLDETAILS_UNSIGNED);
						details.paDetails = vol;

						if( !mixerGetControlDetails( (HMIXEROBJ)mixer, &details, MIXER_GETCONTROLDETAILSF_VALUE ) )
						{
							using_mixer = 1;
							break;
						}
					}
				}

				mixerClose( mixer );
				mixer = (HMIXER)-1;
			}
		}

		if( mixer == (HMIXER)-1 )
		{
			n = auxGetNumDevs();

			while( n )
			{
				auxGetDevCaps( --n, &caps, sizeof(caps) );

				if( caps.wTechnology == AUXCAPS_CDAUDIO && ( caps.dwSupport & AUXCAPS_VOLUME ) )
				{
					mixer = (HMIXER)n;
					using_mixer = 0;
					break;
				}
			}
		}
	}

	return (U32)R;
}

// FUNCTION: MSS32 0x211209e0
U32 AILCALL AIL_API_redbook_open_drive( S32 drive )
{
	MCI_OPEN_PARMS mop;
	char name[4];

	mop.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;

	AIL_sprintf( name, "%c:", drive );
	mop.lpstrElementName = name;

	return open_device( 0, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_OPEN_ELEMENT, &mop );
}

// FUNCTION: MSS32 0x21120ca0
U32 AILCALL AIL_API_redbook_open( S32 which )
{
	MCI_OPEN_PARMS mop;

	mop.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;

	return open_device( (U16)which, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID, &mop );
}

// FUNCTION: MSS32 0x21120cd0
void AILCALL AIL_API_redbook_close( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;

	if( R )
	{
		AIL_serve();
		mciSendCommand( R->DeviceID, MCI_CLOSE, 0, 0 );
		AIL_serve();

		if( !--opened )
		{
			if( using_mixer )
				mixerClose( mixer );

			mixer = (HMIXER)-1;
		}

		AIL_mem_free_lock( R );
	}
}

// FUNCTION: MSS32 0x21120d30
void AILCALL AIL_API_redbook_eject( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;

	if( R )
	{
		AIL_serve();
		mciSendCommand( R->DeviceID, MCI_SET, MCI_SET_DOOR_OPEN, 0 );
		AIL_serve();

		R->paused = 0;
	}
}

// FUNCTION: MSS32 0x21120d70
void AILCALL AIL_API_redbook_retract( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;

	if( R )
	{
		AIL_serve();
		mciSendCommand( R->DeviceID, MCI_SET, MCI_SET_DOOR_CLOSED, 0 );
		AIL_serve();

		R->paused = 0;
	}
}

// FUNCTION: MSS32 0x21120db0
S32 AILCALL AIL_API_redbook_status( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	MCI_STATUS_PARMS sp;

	if( R )
	{
		sp.dwItem = MCI_STATUS_MODE;

		AIL_serve();
		mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&sp );
		AIL_serve();

		switch( sp.dwReturn )
		{
			case MCI_MODE_STOP:
				return R->paused ? REDBOOK_PAUSED : REDBOOK_STOPPED;

			case MCI_MODE_PLAY:
				return REDBOOK_PLAYING;
		}

		R->paused = 0;
	}

	return REDBOOK_ERROR;
}

// FUNCTION: MSS32 0x21120e30
U32 AILCALL AIL_API_redbook_tracks( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	MCI_STATUS_PARMS sp;

	if( !AIL_redbook_status( hand ) )
		return 0;

	sp.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&sp );
	AIL_serve();

	return sp.dwReturn;
}

// FUNCTION: MSS32 0x21120e80
void AILCALL AIL_API_redbook_track_info( U32 hand, S32 tracknum, U32 startmsec, U32 endmsec )
{
	REDBOOK* R = (REDBOOK*)hand;
	U32* start = (U32*)startmsec;
	U32* end = (U32*)endmsec;
	MCI_STATUS_PARMS sp;
	U32 pos;

	if( !AIL_redbook_status( hand ) )
	{
		if( start )
			*start = 0;

		if( end )
			*end = 0;
	}
	else
	{
		sp.dwItem = MCI_STATUS_POSITION;
		sp.dwTrack = tracknum;
		mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&sp );
		AIL_serve();

		pos = sp.dwReturn;

		if( start )
			*start = pos;

		sp.dwItem = MCI_STATUS_LENGTH;
		mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&sp );
		AIL_serve();

		if( end )
		{
			// The last track's length runs a few frames past the end.
			if( tracknum == (S32)AIL_redbook_tracks( hand ) )
				sp.dwReturn -= 15;

			*end = sp.dwReturn + pos;
		}
	}
}

#define ROL8( x )	( ( ( x ) >> 24 ) | ( ( x ) << 8 ) )

// A number that tells CDs apart, from their track layout.
// FUNCTION: MSS32 0x21120f50
S32 AILCALL AIL_API_redbook_id( U32 hand )
{
	U32 tracks;
	U32 id;
	U32 i;
	U32 k;
	U32 start;
	U32 end;

	if( !AIL_redbook_status( hand ) )
		return 0;

	tracks = AIL_redbook_tracks( hand );

	id = keys[1] ^ tracks;
	id = ROL8( id );

	k = 1;

	for( i = 0; i < tracks; i++ )
	{
		AIL_redbook_track_info( hand, i + 1, (U32)&start, (U32)&end );

		id ^= keys[++k & 3] ^ start;
		id = ROL8( id ) ^ keys[++k & 3] ^ end;
		id = ROL8( id );
	}

	return id;
}

// FUNCTION: MSS32 0x21121000
S32 AILCALL AIL_API_redbook_position( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	MCI_STATUS_PARMS sp;

	if( AIL_redbook_status( hand ) == REDBOOK_PLAYING )
	{
		sp.dwItem = MCI_STATUS_POSITION;
		mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&sp );
		AIL_serve();

		return sp.dwReturn;
	}

	return 0;
}

// FUNCTION: MSS32 0x21121050
S32 AILCALL AIL_API_redbook_track( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	MCI_STATUS_PARMS sp;

	if( AIL_redbook_status( hand ) == REDBOOK_PLAYING )
	{
		sp.dwItem = MCI_STATUS_CURRENT_TRACK;
		mciSendCommand( R->DeviceID, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&sp );
		AIL_serve();

		return sp.dwReturn;
	}

	return 0;
}

// FUNCTION: MSS32 0x211210a0
S32 AILCALL AIL_API_redbook_play( U32 hand, S32 startmsec, S32 endmsec )
{
	REDBOOK* R = (REDBOOK*)hand;
	MCI_PLAY_PARMS pp;

	if( AIL_redbook_status( hand ) )
	{
		pp.dwFrom = startmsec;
		pp.dwTo = endmsec;
		R->end = endmsec;

		mciSendCommand( R->DeviceID, MCI_PLAY, MCI_FROM | MCI_TO, (DWORD)&pp );

		return AIL_redbook_status( hand );
	}

	return 0;
}

// FUNCTION: MSS32 0x211210f0
S32 AILCALL AIL_API_redbook_stop( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;

	if( AIL_redbook_status( hand ) )
	{
		R->paused = 0;
		mciSendCommand( R->DeviceID, MCI_STOP, 0, 0 );

		return AIL_redbook_status( hand );
	}

	return 0;
}

// FUNCTION: MSS32 0x21121130
S32 AILCALL AIL_API_redbook_pause( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	S32 status;

	status = AIL_redbook_status( hand );
	if( !status )
		return 0;

	if( status == REDBOOK_PLAYING )
	{
		R->pause_pos = AIL_redbook_position( hand );
		R->paused = 1;
		mciSendCommand( R->DeviceID, MCI_STOP, 0, 0 );
	}

	return AIL_redbook_status( hand );
}

// FUNCTION: MSS32 0x21121180
S32 AILCALL AIL_API_redbook_resume( U32 hand )
{
	REDBOOK* R = (REDBOOK*)hand;
	S32 status;

	status = AIL_redbook_status( hand );
	if( !status )
		return 0;

	if( status == REDBOOK_PAUSED )
	{
		R->paused = 0;
		AIL_redbook_play( hand, R->pause_pos, R->end );
	}

	return AIL_redbook_status( hand );
}

// FUNCTION: MSS32 0x211211c0
S32 AILCALL AIL_API_redbook_volume( U32 hand )
{
	DWORD volume;

	if( hand && mixer != (HMIXER)-1 )
	{
		if( using_mixer )
		{
			mixerGetControlDetails( (HMIXEROBJ)mixer, &details, MIXER_GETCONTROLDETAILSF_VALUE );
			return ( vol[0].dwValue >> 9 ) & 0x7F;
		}

		if( !auxGetVolume( (UINT)mixer, &volume ) )
			return ( volume >> 9 ) & 0x7F;
	}

	return -1;
}

// FUNCTION: MSS32 0x21121220
S32 AILCALL AIL_API_redbook_set_volume( U32 hand, S32 volume )
{
	DWORD level;

	if( hand && volume >= 0 && volume <= 127 && mixer != (HMIXER)-1 )
	{
		if( using_mixer )
		{
			vol[1].dwValue = vol[0].dwValue = volume * 0x204;
			mixerSetControlDetails( (HMIXEROBJ)mixer, &details, MIXER_SETCONTROLDETAILSF_VALUE );
			return AIL_redbook_volume( hand );
		}

		// Both channels, 0..127 to 0..0xFFFF.
		level = volume * 0x204;
		auxSetVolume( (UINT)mixer, ( level << 16 ) | level );
	}

	return AIL_redbook_volume( hand );
}
