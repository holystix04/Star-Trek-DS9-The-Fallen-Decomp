/*=============================================================================
	msslmidi.c: a text listing of a standard MIDI file.

	Every chunk of the file is described, and every event of its tracks
	is decoded with its delta time: channel messages with the names of
	the controllers (including the ones XMIDI gives a meaning), system
	messages and meta-events. Roland MT-32 system exclusive messages can
	be taken apart parameter by parameter, and the MT-32's address map
	can be printed ahead of the listing.
=============================================================================*/

#include <string.h>

#include "mssint.h"

// The memory files of mssutil.c.
typedef struct MEMDUMP_ MEMDUMP;

MEMDUMP* MEM_open( void );
S32 MEM_close( MEMDUMP* m, void** data, U32* size );
U32 MEM_putc( MEMDUMP* m, char c );
U32 MEM_puts( MEMDUMP* m, const char* text );
U32 __cdecl MEM_printf( MEMDUMP* m, const char* fmt, ... );

// An MT-32 address: three 7-bit bytes, most significant first.
typedef struct
{
	U16		h;
	U16		m;
	U16		l;
} MT32ADDR;

#define ADDR_VALUE( a )		( ( ( ( ( (U32) (a).h ) << 7 ) | (a).m ) << 7 ) | (a).l )

// How a parameter's data byte is shown.
#define SHOW_CHAR			0		// as a character
#define SHOW_VALUE			1		// as a number
#define SHOW_VALUE_PLUS_1	2		// as a number counted from one
#define SHOW_NOTHING		3

#pragma pack( push, 2 )

typedef struct
{
	const char*	name;
	U16			show;
} PARAM;

#pragma pack( pop )

// A block of the address map: "count" copies of "size" parameters each,
// the first one at "addr". Repeated blocks are numbered from "first".
typedef struct
{
	const char*		name;
	MT32ADDR		addr;
	U16				size;
	U16				first;
	U16				count;
	const PARAM*	params;
} AREA;

// What an address names.
typedef struct
{
	char	area[128];
	char	param[128];
	U16		show;
} MT32INFO;

static const PARAM patch_params[] =
{
	{ "TIMBRE GROUP", SHOW_VALUE },
	{ "TIMBRE NUMBER", SHOW_VALUE },
	{ "KEY SHIFT", SHOW_VALUE },
	{ "FINE TUNE", SHOW_VALUE },
	{ "BENDER RANGE", SHOW_VALUE },
	{ "ASSIGN MODE", SHOW_VALUE },
	{ "REVERB SWITCH", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $07)", SHOW_VALUE },
	{ "OUTPUT LEVEL", SHOW_VALUE },
	{ "PANPOT", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0A)", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0B)", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0C)", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0D)", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0E)", SHOW_VALUE },
	{ "dummy (ignored if received) (offset $00 $0F)", SHOW_VALUE },
};

static const PARAM patch_memory_params[] =
{
	{ "TIMBRE GROUP", SHOW_VALUE },
	{ "TIMBRE NUMBER", SHOW_VALUE },
	{ "KEY SHIFT", SHOW_VALUE },
	{ "FINE TUNE", SHOW_VALUE },
	{ "BENDER RANGE", SHOW_VALUE },
	{ "ASSIGN MODE", SHOW_VALUE },
	{ "REVERB SWITCH", SHOW_VALUE },
	{ "dummy (offset $00 $07)", SHOW_VALUE },
};

static const PARAM rhythm_params[] =
{
	{ "TIMBRE", SHOW_VALUE },
	{ "OUTPUT LEVEL", SHOW_VALUE },
	{ "PANPOT", SHOW_VALUE },
	{ "REVERB SWITCH", SHOW_VALUE },
};

static const PARAM system_params[] =
{
	{ "MASTER TUNE", SHOW_VALUE },
	{ "REVERB MODE", SHOW_VALUE },
	{ "REVERB TIME", SHOW_VALUE },
	{ "REVERB LEVEL", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 1)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 2)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 3)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 4)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 5)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 6)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 7)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part 8)", SHOW_VALUE },
	{ "PARTIAL RESERVE (Part R)", SHOW_VALUE },
	{ "MIDI CHANNEL (Part 1)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 2)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 3)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 4)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 5)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 6)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 7)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part 8)", SHOW_VALUE_PLUS_1 },
	{ "MIDI CHANNEL (Part R)", SHOW_VALUE_PLUS_1 },
	{ "MASTER VOLUME", SHOW_VALUE },
};

static const PARAM display_params[] =
{
	{ "MT-32 LCD Display (character 1)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 2)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 3)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 4)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 5)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 6)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 7)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 8)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 9)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 10)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 11)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 12)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 13)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 14)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 15)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 16)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 17)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 18)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 19)", SHOW_CHAR },
	{ "MT-32 LCD Display (character 20)", SHOW_CHAR },
};

static const PARAM write_params[] =
{
	{ "Timbre Write (part 1)", SHOW_VALUE },
	{ "(Internal) (Offset $01)", SHOW_VALUE },
	{ "Timbre Write (part 2)", SHOW_VALUE },
	{ "(Internal) (Offset $03)", SHOW_VALUE },
	{ "Timbre Write (part 3)", SHOW_VALUE },
	{ "(Internal) (Offset $05)", SHOW_VALUE },
	{ "Timbre Write (part 4)", SHOW_VALUE },
	{ "(Internal) (Offset $07)", SHOW_VALUE },
	{ "Timbre Write (part 5)", SHOW_VALUE },
	{ "(Internal) (Offset $09)", SHOW_VALUE },
	{ "Timbre Write (part 6)", SHOW_VALUE },
	{ "(Internal) (Offset $0B)", SHOW_VALUE },
	{ "Timbre Write (part 7)", SHOW_VALUE },
	{ "(Internal) (Offset $0D)", SHOW_VALUE },
	{ "Timbre Write (part 8)", SHOW_VALUE },
	{ "(Internal) (Offset $0F)", SHOW_VALUE },
	{ "Patch Write (part 1)", SHOW_VALUE },
	{ "(Internal) (Offset $01)", SHOW_VALUE },
	{ "Patch Write (part 2)", SHOW_VALUE },
	{ "(Internal) (Offset $03)", SHOW_VALUE },
	{ "Patch Write (part 3)", SHOW_VALUE },
	{ "(Internal) (Offset $05)", SHOW_VALUE },
	{ "Patch Write (part 4)", SHOW_VALUE },
	{ "(Internal) (Offset $07)", SHOW_VALUE },
	{ "Patch Write (part 5)", SHOW_VALUE },
	{ "(Internal) (Offset $09)", SHOW_VALUE },
	{ "Patch Write (part 6)", SHOW_VALUE },
	{ "(Internal) (Offset $0B)", SHOW_VALUE },
	{ "Patch Write (part 7)", SHOW_VALUE },
	{ "(Internal) (Offset $0D)", SHOW_VALUE },
	{ "Patch Write (part 8)", SHOW_VALUE },
	{ "(Internal) (Offset $0F)", SHOW_VALUE },
};

static const PARAM timbre_params[] =
{
	{ "TIMBRE NAME 1", SHOW_CHAR },
	{ "TIMBRE NAME 2", SHOW_CHAR },
	{ "TIMBRE NAME 3", SHOW_CHAR },
	{ "TIMBRE NAME 4", SHOW_CHAR },
	{ "TIMBRE NAME 5", SHOW_CHAR },
	{ "TIMBRE NAME 6", SHOW_CHAR },
	{ "TIMBRE NAME 7", SHOW_CHAR },
	{ "TIMBRE NAME 8", SHOW_CHAR },
	{ "TIMBRE NAME 9", SHOW_CHAR },
	{ "TIMBRE NAME 10", SHOW_CHAR },
	{ "Structure of Partial # 1 & 2", SHOW_VALUE },
	{ "Structure of Partial # 3 & 4", SHOW_VALUE },
	{ "PARTIAL MUTE", SHOW_VALUE },
	{ "ENV MODE", SHOW_VALUE },
	{ "(Partial #1) WG PITCH COARSE", SHOW_VALUE },
	{ "(Partial #1) WG PITCH FINE", SHOW_VALUE },
	{ "(Partial #1) WG PITCH KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #1) WG PITCH BENDER SW", SHOW_VALUE },
	{ "(Partial #1) WG WAVEFORM/PCM BANK", SHOW_VALUE },
	{ "(Partial #1) WG PCM WAVE #", SHOW_VALUE },
	{ "(Partial #1) WG PULSE WIDTH", SHOW_VALUE },
	{ "(Partial #1) WG PW VELO SENS", SHOW_VALUE },
	{ "(Partial #1) P-ENV DEPTH", SHOW_VALUE },
	{ "(Partial #1) P-ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #1) P-ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #1) P-ENV TIME 1", SHOW_VALUE },
	{ "(Partial #1) P-ENV TIME 2", SHOW_VALUE },
	{ "(Partial #1) P-ENV TIME 3", SHOW_VALUE },
	{ "(Partial #1) P-ENV TIME 4", SHOW_VALUE },
	{ "(Partial #1) P-ENV LEVEL 0", SHOW_VALUE },
	{ "(Partial #1) P-ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #1) P-ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #1) P-ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #1) END LEVEL", SHOW_VALUE },
	{ "(Partial #1) P-LFO RATE", SHOW_VALUE },
	{ "(Partial #1) P-LFO DEPTH", SHOW_VALUE },
	{ "(Partial #1) P-LFO MOD SENS", SHOW_VALUE },
	{ "(Partial #1) TVF CUTOFF FREQ", SHOW_VALUE },
	{ "(Partial #1) TVF RESONANCE", SHOW_VALUE },
	{ "(Partial #1) TVF KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #1) TVF BIAS POINT/DIR", SHOW_VALUE },
	{ "(Partial #1) TVF BIAS LEVEL", SHOW_VALUE },
	{ "(Partial #1) TVF ENV DEPTH", SHOW_VALUE },
	{ "(Partial #1) TVF ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #1) TVF ENV DEPTH KEYF", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME 1", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME 2", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME 3", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME 4", SHOW_VALUE },
	{ "(Partial #1) TVF ENV TIME 5", SHOW_VALUE },
	{ "(Partial #1) TVF ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #1) TVF ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #1) TVF ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #1) TVF ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #1) TVA LEVEL", SHOW_VALUE },
	{ "(Partial #1) TVA VELO SENS", SHOW_VALUE },
	{ "(Partial #1) TVA BIAS POINT 1", SHOW_VALUE },
	{ "(Partial #1) TVA BIAS LEVEL 1", SHOW_VALUE },
	{ "(Partial #1) TVA BIAS POINT 2", SHOW_VALUE },
	{ "(Partial #1) TVA BIAS LEVEL 2", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME V_FOLLOW", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME 1", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME 2", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME 3", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME 4", SHOW_VALUE },
	{ "(Partial #1) TVA ENV TIME 5", SHOW_VALUE },
	{ "(Partial #1) TVA ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #1) TVA ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #1) TVA ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #1) TVA ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #2) WG PITCH COARSE", SHOW_VALUE },
	{ "(Partial #2) WG PITCH FINE", SHOW_VALUE },
	{ "(Partial #2) WG PITCH KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #2) WG PITCH BENDER SW", SHOW_VALUE },
	{ "(Partial #2) WG WAVEFORM/PCM BANK", SHOW_VALUE },
	{ "(Partial #2) WG PCM WAVE #", SHOW_VALUE },
	{ "(Partial #2) WG PULSE WIDTH", SHOW_VALUE },
	{ "(Partial #2) WG PW VELO SENS", SHOW_VALUE },
	{ "(Partial #2) P-ENV DEPTH", SHOW_VALUE },
	{ "(Partial #2) P-ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #2) P-ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #2) P-ENV TIME 1", SHOW_VALUE },
	{ "(Partial #2) P-ENV TIME 2", SHOW_VALUE },
	{ "(Partial #2) P-ENV TIME 3", SHOW_VALUE },
	{ "(Partial #2) P-ENV TIME 4", SHOW_VALUE },
	{ "(Partial #2) P-ENV LEVEL 0", SHOW_VALUE },
	{ "(Partial #2) P-ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #2) P-ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #2) P-ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #2) END LEVEL", SHOW_VALUE },
	{ "(Partial #2) P-LFO RATE", SHOW_VALUE },
	{ "(Partial #2) P-LFO DEPTH", SHOW_VALUE },
	{ "(Partial #2) P-LFO MOD SENS", SHOW_VALUE },
	{ "(Partial #2) TVF CUTOFF FREQ", SHOW_VALUE },
	{ "(Partial #2) TVF RESONANCE", SHOW_VALUE },
	{ "(Partial #2) TVF KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #2) TVF BIAS POINT/DIR", SHOW_VALUE },
	{ "(Partial #2) TVF BIAS LEVEL", SHOW_VALUE },
	{ "(Partial #2) TVF ENV DEPTH", SHOW_VALUE },
	{ "(Partial #2) TVF ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #2) TVF ENV DEPTH KEYF", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME 1", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME 2", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME 3", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME 4", SHOW_VALUE },
	{ "(Partial #2) TVF ENV TIME 5", SHOW_VALUE },
	{ "(Partial #2) TVF ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #2) TVF ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #2) TVF ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #2) TVF ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #2) TVA LEVEL", SHOW_VALUE },
	{ "(Partial #2) TVA VELO SENS", SHOW_VALUE },
	{ "(Partial #2) TVA BIAS POINT 1", SHOW_VALUE },
	{ "(Partial #2) TVA BIAS LEVEL 1", SHOW_VALUE },
	{ "(Partial #2) TVA BIAS POINT 2", SHOW_VALUE },
	{ "(Partial #2) TVA BIAS LEVEL 2", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME V_FOLLOW", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME 1", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME 2", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME 3", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME 4", SHOW_VALUE },
	{ "(Partial #2) TVA ENV TIME 5", SHOW_VALUE },
	{ "(Partial #2) TVA ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #2) TVA ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #2) TVA ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #2) TVA ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #3) WG PITCH COARSE", SHOW_VALUE },
	{ "(Partial #3) WG PITCH FINE", SHOW_VALUE },
	{ "(Partial #3) WG PITCH KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #3) WG PITCH BENDER SW", SHOW_VALUE },
	{ "(Partial #3) WG WAVEFORM/PCM BANK", SHOW_VALUE },
	{ "(Partial #3) WG PCM WAVE #", SHOW_VALUE },
	{ "(Partial #3) WG PULSE WIDTH", SHOW_VALUE },
	{ "(Partial #3) WG PW VELO SENS", SHOW_VALUE },
	{ "(Partial #3) P-ENV DEPTH", SHOW_VALUE },
	{ "(Partial #3) P-ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #3) P-ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #3) P-ENV TIME 1", SHOW_VALUE },
	{ "(Partial #3) P-ENV TIME 2", SHOW_VALUE },
	{ "(Partial #3) P-ENV TIME 3", SHOW_VALUE },
	{ "(Partial #3) P-ENV TIME 4", SHOW_VALUE },
	{ "(Partial #3) P-ENV LEVEL 0", SHOW_VALUE },
	{ "(Partial #3) P-ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #3) P-ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #3) P-ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #3) END LEVEL", SHOW_VALUE },
	{ "(Partial #3) P-LFO RATE", SHOW_VALUE },
	{ "(Partial #3) P-LFO DEPTH", SHOW_VALUE },
	{ "(Partial #3) P-LFO MOD SENS", SHOW_VALUE },
	{ "(Partial #3) TVF CUTOFF FREQ", SHOW_VALUE },
	{ "(Partial #3) TVF RESONANCE", SHOW_VALUE },
	{ "(Partial #3) TVF KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #3) TVF BIAS POINT/DIR", SHOW_VALUE },
	{ "(Partial #3) TVF BIAS LEVEL", SHOW_VALUE },
	{ "(Partial #3) TVF ENV DEPTH", SHOW_VALUE },
	{ "(Partial #3) TVF ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #3) TVF ENV DEPTH KEYF", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME 1", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME 2", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME 3", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME 4", SHOW_VALUE },
	{ "(Partial #3) TVF ENV TIME 5", SHOW_VALUE },
	{ "(Partial #3) TVF ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #3) TVF ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #3) TVF ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #3) TVF ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #3) TVA LEVEL", SHOW_VALUE },
	{ "(Partial #3) TVA VELO SENS", SHOW_VALUE },
	{ "(Partial #3) TVA BIAS POINT 1", SHOW_VALUE },
	{ "(Partial #3) TVA BIAS LEVEL 1", SHOW_VALUE },
	{ "(Partial #3) TVA BIAS POINT 2", SHOW_VALUE },
	{ "(Partial #3) TVA BIAS LEVEL 2", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME V_FOLLOW", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME 1", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME 2", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME 3", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME 4", SHOW_VALUE },
	{ "(Partial #3) TVA ENV TIME 5", SHOW_VALUE },
	{ "(Partial #3) TVA ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #3) TVA ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #3) TVA ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #3) TVA ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #4) WG PITCH COARSE", SHOW_VALUE },
	{ "(Partial #4) WG PITCH FINE", SHOW_VALUE },
	{ "(Partial #4) WG PITCH KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #4) WG PITCH BENDER SW", SHOW_VALUE },
	{ "(Partial #4) WG WAVEFORM/PCM BANK", SHOW_VALUE },
	{ "(Partial #4) WG PCM WAVE #", SHOW_VALUE },
	{ "(Partial #4) WG PULSE WIDTH", SHOW_VALUE },
	{ "(Partial #4) WG PW VELO SENS", SHOW_VALUE },
	{ "(Partial #4) P-ENV DEPTH", SHOW_VALUE },
	{ "(Partial #4) P-ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #4) P-ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #4) P-ENV TIME 1", SHOW_VALUE },
	{ "(Partial #4) P-ENV TIME 2", SHOW_VALUE },
	{ "(Partial #4) P-ENV TIME 3", SHOW_VALUE },
	{ "(Partial #4) P-ENV TIME 4", SHOW_VALUE },
	{ "(Partial #4) P-ENV LEVEL 0", SHOW_VALUE },
	{ "(Partial #4) P-ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #4) P-ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #4) P-ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #4) END LEVEL", SHOW_VALUE },
	{ "(Partial #4) P-LFO RATE", SHOW_VALUE },
	{ "(Partial #4) P-LFO DEPTH", SHOW_VALUE },
	{ "(Partial #4) P-LFO MOD SENS", SHOW_VALUE },
	{ "(Partial #4) TVF CUTOFF FREQ", SHOW_VALUE },
	{ "(Partial #4) TVF RESONANCE", SHOW_VALUE },
	{ "(Partial #4) TVF KEYFOLLOW", SHOW_VALUE },
	{ "(Partial #4) TVF BIAS POINT/DIR", SHOW_VALUE },
	{ "(Partial #4) TVF BIAS LEVEL", SHOW_VALUE },
	{ "(Partial #4) TVF ENV DEPTH", SHOW_VALUE },
	{ "(Partial #4) TVF ENV VELO SENS", SHOW_VALUE },
	{ "(Partial #4) TVF ENV DEPTH KEYF", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME 1", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME 2", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME 3", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME 4", SHOW_VALUE },
	{ "(Partial #4) TVF ENV TIME 5", SHOW_VALUE },
	{ "(Partial #4) TVF ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #4) TVF ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #4) TVF ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #4) TVF ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Partial #4) TVA LEVEL", SHOW_VALUE },
	{ "(Partial #4) TVA VELO SENS", SHOW_VALUE },
	{ "(Partial #4) TVA BIAS POINT 1", SHOW_VALUE },
	{ "(Partial #4) TVA BIAS LEVEL 1", SHOW_VALUE },
	{ "(Partial #4) TVA BIAS POINT 2", SHOW_VALUE },
	{ "(Partial #4) TVA BIAS LEVEL 2", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME KEYF", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME V_FOLLOW", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME 1", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME 2", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME 3", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME 4", SHOW_VALUE },
	{ "(Partial #4) TVA ENV TIME 5", SHOW_VALUE },
	{ "(Partial #4) TVA ENV LEVEL 1", SHOW_VALUE },
	{ "(Partial #4) TVA ENV LEVEL 2", SHOW_VALUE },
	{ "(Partial #4) TVA ENV LEVEL 3", SHOW_VALUE },
	{ "(Partial #4) TVA ENV SUSTAIN LEVEL", SHOW_VALUE },
	{ "(Unused -- timbre offset $F6)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $F7)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $F8)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $F9)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FA)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FB)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FC)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FD)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FE)", SHOW_NOTHING },
	{ "(Unused -- timbre offset $FF)", SHOW_NOTHING },
};

// The MT-32's address map, as Roland documents it.
static const AREA areas[] =
{
	{ "Timbre Temporary Area (part 1-8)",			{ 0x02, 0x00, 0x00 }, 246, 1,  1,   timbre_params },
	{ "Patch Temporary Area (part %u)",				{ 0x03, 0x00, 0x00 }, 16,  1,  8,   patch_params },
	{ "Rhythm Setup Temporary Area (for Key # %u)",	{ 0x03, 0x01, 0x10 }, 4,   24, 85,  rhythm_params },
	{ "Timbre Temporary Area (part %u)",			{ 0x04, 0x00, 0x00 }, 246, 1,  8,   timbre_params },
	{ "Patch Memory #%u",							{ 0x05, 0x00, 0x00 }, 8,   1,  128, patch_memory_params },
	{ "Timbre Memory #%u",							{ 0x08, 0x00, 0x00 }, 256, 1,  64,  timbre_params },
	{ "System area",								{ 0x10, 0x00, 0x00 }, 23,  1,  1,   system_params },
	{ "Display",									{ 0x20, 0x00, 0x00 }, 20,  1,  1,   display_params },
	{ "Write Request",								{ 0x40, 0x00, 0x00 }, 32,  1,  1,   write_params },
	{ "All parameters reset",						{ 0x7F, 0x00, 0x00 }, 1,   1,  1,   NULL },
};

#define N_AREAS		( sizeof( areas ) / sizeof( areas[0] ) )

static const char byte_names[2][4] = { "MSB", "LSB" };
static const char switch_names[2][4] = { "off", "on" };

// The time signature's denominator, from its power of two.
static const U32 denominators[] = { 0, 2, 4, 8, 16, 32, 64, 128, 256 };

// Lines of a parsed system exclusive message start with this.
static char indent[] = "           ";

static const U8*	ptr;			// the next byte to read
static U32			tracks;			// tracks left to list
static U8			sysex[256];		// a system exclusive message to parse
static const U8*	start;			// the file
static const U8*	end;
static U32			offset;			// of the last byte read
static MEMDUMP*		out;			// the listing
static U32			parse_sysex;	// take MT-32 messages apart
static S32			done;			// the last track has been listed

static void list_MT32_map( U16 brief );
static S32 list_chunk( void );

//############################################################################
//##                                                                        ##
//## Lists a standard MIDI file as text                                     ##
//##                                                                        ##
//############################################################################

// FUNCTION: MSS32 0x2112e5b0
S32 AILCALL AIL_list_MIDI( void const* MIDI, U32 size, char** lst, U32* lst_size, S32 flags )
{
	U32 left;

	if( MIDI == NULL )
		return 0;

	left = size;
	ptr = (const U8*) MIDI;
	start = (const U8*) MIDI;
	end = (const U8*) MIDI + size;

	// The header may follow other data.
	while( AIL_strnicmp( (const char*) ptr, "MTHD", 4 ) )
	{
		ptr++;
		if( !--left )
			break;
	}

	if( !left )
	{
		AIL_set_error( "Not a standard MIDI file!" );
		return 0;
	}

	out = MEM_open();
	if( out == NULL )
		return 0;

	if( flags & 2 )
		list_MT32_map( 0 );
	else if( flags & 4 )
		list_MT32_map( 1 );

	parse_sysex = flags & 1;

	MEM_puts( out, "MIDI Listing - Version 6.0d        Copyright (C) 1991-2000, RAD Game Tools, Inc.\r\n" );
	MEM_puts( out, "____________________________________________________________________________\r\n\r\n" );

	done = 0;
	while( list_chunk() )
		;

	MEM_putc( out, 0 );
	MEM_close( out, (void**) lst, lst_size );

	return 1;
}

static MT32ADDR add_offset( MT32ADDR addr, U32 count );
static void show_address( U16 column, U16 width, MT32ADDR addr );

// FUNCTION: MSS32 0x2112e6c0
static void list_MT32_map( U16 brief )
{
	U16 i;
	U16 j;
	U16 count;
	U16 k;
	U16 column;
	const char* name;
	MT32ADDR addr, cur;
	const PARAM* p;

	MEM_puts( out, "              Roland MT-32 / LAPC-1 Programmer's Reference Guide\r\n\r\n" );
	MEM_puts( out, "Parameter                                               Hex      Decimal\r\n" );
	MEM_puts( out, "_______________________________________________________ ________ _____________\r\n\r\n" );

	for( i = 0; i < N_AREAS; i++ )
	{
		addr = areas[i].addr;
		count = areas[i].count;

		for( j = 0; j < count; j++ )
		{
			name = areas[i].name;

			if( count > 1 )
				column = (U16) MEM_printf( out, name, areas[i].first + j );
			else
				column = (U16) MEM_puts( out, name );

			if( brief )
				show_address( column, 54, addr );
			else
				MEM_puts( out, "\r\n" );

			// The parameters are listed from a copy; addr moves on to the next block.
			cur = addr;
			addr = add_offset( addr, areas[i].size );

			if( !brief )
			{
				for( k = 0; k < areas[i].size; k++ )
				{
					p = areas[i].params;
					if( p == NULL )
						column = (U16) MEM_printf( out, "   %s", name );
					else
						column = (U16) MEM_printf( out, "   %s", p[k].name );

					show_address( column, 54, cur );
					cur = add_offset( cur, 1 );
				}
			}
		}

		if( !brief )
			MEM_puts( out, "\r\n" );
	}

	MEM_puts( out, "\r\n\r\n" );
}

// FUNCTION: MSS32 0x2112e8e0
static MT32ADDR add_offset( MT32ADDR addr, U32 count )
{
	U32 value = ADDR_VALUE( addr ) + count;

	addr.l = (U16) ( value & 0x7F );
	addr.m = (U16) ( ( value >> 7 ) & 0x7F );
	addr.h = (U16) ( ( value >> 14 ) & 0x7F );

	return addr;
}

// FUNCTION: MSS32 0x2112e940
static void show_address( U16 column, U16 width, MT32ADDR addr )
{
	MEM_putc( out, ' ' );

	while( column < width )
	{
		MEM_putc( out, '.' );
		column++;
	}

	MEM_printf( out, " %.2X %.2X %.2X (%.3u %.3u %.3u)\r\n", addr.h, addr.m, addr.l, addr.h, addr.m, addr.l );
}

static U8 next_byte( void );
static U8 peek_byte( void );
static U32 read_VLN( void );
static U32 read_U32( void );
static U32 read_U24( void );
static U16 read_U16( void );
static U16 list_sysex( U8* msg, U16 len );

// FUNCTION: MSS32 0x2112e9c0
static S32 list_chunk( void )
{
	char name[5];
	U32 i;
	U32 len;
	U32 next;
	U32 division;
	U32 status;
	U32 cmd;
	U32 channel;
	U32 end_of_track;
	U32 a, b, c, d, e;
	U32 type;
	U32 column;

	for( i = 0; i < 4; i++ )
		name[i] = next_byte();
	name[i] = 0;

	len = read_U32();
	next = offset + len + 1;

	MEM_printf( out, "Offset $%.4X: Chunk %s, length $%.4X\r\n", offset - 7, name, len );

	if( !AIL_strnicmp( name, "MThd", 4 ) )
	{
		MEM_printf( out, "    MIDI file format: %u\r\n", read_U16() );

		tracks = read_U16();
		MEM_printf( out, "    # of tracks: %u\r\n", tracks );

		division = read_U16();
		if( division & 0x8000 )
			MEM_printf( out, "    SMPTE division: %u frames per second, %u ticks per frame\r\n", 256 - ( ( division >> 8 ) & 0xFF ), division & 0xFF );
		else
			MEM_printf( out, "    MIDI division: %u delta-time ticks per quarter-note\r\n", division );
	}

	// Only track chunks are taken apart.
	if( AIL_strnicmp( name, "MTrk", 4 ) )
	{
		ptr = start + next;
		return !done;
	}

	status = 0;
	end_of_track = 0;

	do
	{
		MEM_printf( out, "    DTime %.4lu: ", read_VLN() );

		// A data byte here means the last status runs on.
		if( peek_byte() >= 0x80 )
			status = next_byte();

		cmd = status;

		if( cmd >= 0x80 && cmd < 0xF0 )
		{
			channel = cmd & 0x0F;
			cmd &= 0xF0;
			MEM_printf( out, "Ch %.2u ", channel + 1 );
		}

		switch( cmd )
		{
			case 0x80:
				a = next_byte();
				b = next_byte();
				MEM_printf( out, "note %.3u off, release velocity %.3u", a, b );
				break;

			case 0x90:
				a = next_byte();
				b = next_byte();
				if( !b )
					MEM_printf( out, "note %.3u off", a );
				else
					MEM_printf( out, "note %.3u on, attack velocity %.3u", a, b );
				break;

			case 0xA0:
				a = next_byte();
				b = next_byte();
				MEM_printf( out, "polyphonic key pressure %.3u applied to note %.3u", b, a );
				break;

			case 0xB0:
				a = next_byte();
				b = next_byte();

				switch( a )
				{
					case 0x01: MEM_printf( out, "modulation controller %s = %.3u", byte_names[0], b ); break;
					case 0x02: MEM_printf( out, "breath controller %s = %.3u", byte_names[0], b ); break;
					case 0x04: MEM_printf( out, "foot controller %s = %.3u", byte_names[0], b ); break;
					case 0x05: MEM_printf( out, "portamento time %s = %.3u", byte_names[0], b ); break;
					case 0x06: MEM_printf( out, "data entry %s = %.3u", byte_names[0], b ); break;
					case 0x07: MEM_printf( out, "main volume %s = %.3u", byte_names[0], b ); break;
					case 0x08: MEM_printf( out, "balance controller %s = %.3u", byte_names[0], b ); break;
					case 0x0A: MEM_printf( out, "pan controller %s = %.3u", byte_names[0], b ); break;
					case 0x0B: MEM_printf( out, "expression controller %s = %.3u", byte_names[0], b ); break;
					case 0x10: MEM_printf( out, "general purpose controller #1 %s = %.3u", byte_names[0], b ); break;
					case 0x11: MEM_printf( out, "general purpose controller #2 %s = %.3u", byte_names[0], b ); break;
					case 0x12: MEM_printf( out, "general purpose controller #3 %s = %.3u", byte_names[0], b ); break;
					case 0x13: MEM_printf( out, "general purpose controller #4 %s = %.3u", byte_names[0], b ); break;

					case 0x20: MEM_printf( out, "MSS sysex start address MSB (queue 0) %.3u", b ); break;
					case 0x21: MEM_printf( out, "MSS sysex start address KSB (queue 0) %.3u", b ); break;
					case 0x22: MEM_printf( out, "MSS sysex start address LSB (queue 0) %.3u", b ); break;
					case 0x23: MEM_printf( out, "MSS sysex data byte (queue 0) %.3u", b ); break;
					case 0x24: MEM_printf( out, "MSS final sysex data byte (queue 0) %.3u", b ); break;
					case 0x25: MEM_printf( out, "MSS sysex start address MSB (queue 1) %.3u", b ); break;
					case 0x26: MEM_printf( out, "MSS sysex start address KSB (queue 1) %.3u", b ); break;
					case 0x27: MEM_printf( out, "MSS sysex start address LSB (queue 1) %.3u", b ); break;
					case 0x28: MEM_printf( out, "MSS sysex data byte (queue 1) %.3u", b ); break;
					case 0x29: MEM_printf( out, "MSS final sysex data byte (queue 1) %.3u", b ); break;
					case 0x2A: MEM_printf( out, "MSS sysex start address MSB (queue 2) %.3u", b ); break;
					case 0x2B: MEM_printf( out, "MSS sysex start address KSB (queue 2) %.3u", b ); break;
					case 0x2C: MEM_printf( out, "MSS sysex start address LSB (queue 2) %.3u", b ); break;
					case 0x2D: MEM_printf( out, "MSS sysex data byte (queue 2) %.3u", b ); break;
					case 0x2E: MEM_printf( out, "MSS final sysex data byte (queue 2) %.3u", b ); break;

					case 0x3A: MEM_printf( out, "MSS rhythm setup timbre %.3u", b ); break;
					case 0x3B: MEM_printf( out, "MSS MT-32 patch reverb switch %.3u", b ); break;
					case 0x3C: MEM_printf( out, "MSS MT-32 patch bender range %.3u", b ); break;
					case 0x3D: MEM_printf( out, "MSS MT-32 reverb mode %.3u", b ); break;
					case 0x3E: MEM_printf( out, "MSS MT-32 reverb time %.3u", b ); break;
					case 0x3F: MEM_printf( out, "MSS MT-32 reverb level %.3u", b ); break;

					case 0x40: MEM_printf( out, "damper pedal (sustain) = %s", switch_names[b > 63] ); break;
					case 0x41: MEM_printf( out, "portamento = %s", switch_names[b > 63] ); break;
					case 0x42: MEM_printf( out, "sostenuto %s", switch_names[b > 63] ); break;
					case 0x43: MEM_printf( out, "soft pedal = %s", switch_names[b > 63] ); break;
					case 0x45: MEM_printf( out, "hold 2 = %s", switch_names[b > 63] ); break;

					case 0x50: MEM_printf( out, "general purpose controller #5 = %.3u", b ); break;
					case 0x51: MEM_printf( out, "general purpose controller #6 = %.3u", b ); break;
					case 0x52: MEM_printf( out, "general purpose controller #7 = %.3u", b ); break;
					case 0x53: MEM_printf( out, "general purpose controller #8 = %.3u", b ); break;

					case 0x5B: MEM_printf( out, "external effects depth = %.3u", b ); break;
					case 0x5C: MEM_printf( out, "tremolo depth = %.3u", b ); break;
					case 0x5D: MEM_printf( out, "chorus depth = %.3u", b ); break;
					case 0x5E: MEM_printf( out, "celeste (detune) depth = %.3u", b ); break;
					case 0x5F: MEM_printf( out, "phaser depth = %.3u", b ); break;

					case 0x60: MEM_puts( out, "data increment" ); break;
					case 0x61: MEM_puts( out, "data decrement" ); break;
					case 0x62: MEM_printf( out, "non-registered parameter LSB %.3u selected", b ); break;
					case 0x63: MEM_printf( out, "non-registered parameter MSB %.3u selected", b ); break;
					case 0x64: MEM_printf( out, "registered parameter LSB %.3u selected", b ); break;
					case 0x65: MEM_printf( out, "registered parameter MSB %.3u selected", b ); break;

					case 0x6E: MEM_printf( out, "MSS channel lock/release %.3u", b ); break;
					case 0x6F: MEM_printf( out, "MSS channel lock protection %.3u", b ); break;
					case 0x70: MEM_printf( out, "MSS voice protection %.3u", b ); break;
					case 0x71: MEM_printf( out, "MSS timbre protection %.3u", b ); break;
					case 0x72: MEM_printf( out, "MSS patch bank select, bank %.3u", b ); break;
					case 0x73: MEM_printf( out, "MSS indirect controller prefix, array[%.3u]", b ); break;
					case 0x74: MEM_printf( out, "MSS loop controller: FOR loop = 1 to %.3u", b ); break;
					case 0x75: MEM_printf( out, "MSS loop controller: NEXT/BREAK value %.3u", b ); break;
					case 0x76: MEM_puts( out, "MSS clear beat / measure count controller" ); break;
					case 0x77: MEM_printf( out, "MSS callback trigger controller %.3u", b ); break;
					case 0x78: MEM_printf( out, "MSS sequence index controller %.3u", b ); break;

					case 0x79: MEM_puts( out, "reset all controllers" ); break;
					case 0x7A: MEM_printf( out, "local control %s", switch_names[b > 63] ); break;
					case 0x7B: MEM_puts( out, "all notes off" ); break;
					case 0x7C: MEM_puts( out, "omni mode off" ); break;
					case 0x7D: MEM_puts( out, "omni mode on" ); break;
					case 0x7E: MEM_printf( out, "mono mode on, %.3u channels", b ); break;
					case 0x7F: MEM_puts( out, "poly mode on" ); break;

					default:
						if( a > 0x7F )
							MEM_printf( out, "MIDI file syntax error: data value %.3u", a );
						else
							MEM_printf( out, "undefined controller #%.3u, value = %.3u", a, b );
						break;
				}
				break;

			case 0xC0:
				MEM_printf( out, "program change to %.3u", next_byte() );
				break;

			case 0xD0:
				MEM_printf( out, "channel pressure %.3u applied", next_byte() );
				break;

			case 0xE0:
				a = next_byte();
				b = next_byte();
				MEM_printf( out, "pitch wheel set to %.5u", ( b << 7 ) + a );
				break;

			case 0xF0:
				MEM_printf( out, "system exclusive message, type $F0\r\n" );
				len = read_VLN();

				if( parse_sysex )
				{
					for( i = 0; i < len; i++ )
						sysex[i] = next_byte();

					if( !list_sysex( sysex, (U16) len ) )
						MEM_puts( out, "\r\n           (Hex dump not displayed.)" );
				}
				else
				{
					MEM_puts( out, "        " );

					column = 0;
					while( len )
					{
						len--;
						MEM_printf( out, "%.2X ", next_byte() );

						if( ++column == 8 )
						{
							if( !len )
								break;

							MEM_puts( out, "\r\n        " );
							column = 0;
						}
					}
				}
				break;

			case 0xF7:
				MEM_puts( out, "system exclusive message, type $F7\r\n" );
				len = read_VLN();
				MEM_puts( out, "        " );

				column = 0;
				while( len )
				{
					len--;
					MEM_printf( out, "%.2X ", next_byte() );

					if( ++column == 8 )
					{
						if( !len )
							break;

						MEM_puts( out, "\r\n        " );
						column = 0;
					}
				}
				break;

			case 0xF1:
				MEM_printf( out, "MTC quarter-frame message type $%.2X", next_byte() );
				break;

			case 0xF2:
				a = next_byte();
				b = next_byte();
				MEM_printf( out, "song position pointer = %.5u", ( b << 7 ) + a );
				break;

			case 0xF3:
				MEM_printf( out, "song select = %.3u", next_byte() );
				break;

			case 0xF6:
				MEM_puts( out, "tune request" );
				break;

			case 0xFF:
				MEM_puts( out, "meta-event: " );

				type = next_byte();
				len = read_VLN();

				switch( type )
				{
					case 0x00:
						MEM_printf( out, "sequence number %lu", read_U16() );
						len -= 2;
						while( len-- )
							next_byte();
						break;

					case 0x01:
						MEM_puts( out, "text \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x02:
						MEM_puts( out, "copyright notice \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x03:
						MEM_puts( out, "sequence/track name \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x04:
						MEM_puts( out, "instrument name \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x05:
						MEM_puts( out, "lyric \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x06:
						MEM_puts( out, "marker \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x07:
						MEM_puts( out, "cue point \"" );
						while( len-- )
							MEM_putc( out, next_byte() );
						MEM_puts( out, "\"" );
						break;

					case 0x20:
						MEM_printf( out, "MIDI channel prefix %.3u", next_byte() );
						len--;
						while( len-- )
							next_byte();
						break;

					case 0x2F:
						MEM_puts( out, "end of track" );
						while( len-- )
							next_byte();
						end_of_track = 1;
						break;

					case 0x51:
						MEM_printf( out, "tempo in uS/MIDI quarter-note = %lu", read_U24() );
						len -= 3;
						while( len-- )
							next_byte();
						break;

					case 0x54:
						a = next_byte();
						b = next_byte();
						c = next_byte();
						d = next_byte();
						e = next_byte();
						MEM_printf( out, "SMPTE offset %.3u:%.3u:%.3u %.3u:%.3u", a, b, c, d, e );
						len -= 5;
						while( len-- )
							next_byte();
						break;

					case 0x58:
						a = next_byte();
						b = next_byte();
						c = next_byte();
						d = next_byte();
						MEM_printf( out, "time signature %u/%u, c = %.3u, b = %.3u", a, denominators[b], c, d );
						len -= 4;
						while( len-- )
							next_byte();
						break;

					case 0x59:
						a = next_byte();
						b = next_byte();
						MEM_printf( out, "key signature %u %u", a, b );
						len -= 2;
						while( len-- )
							next_byte();
						break;

					case 0x7C:
						MEM_puts( out, "MSS reset beat / measure counter (obsolete) " );
						while( len-- )
							MEM_printf( out, "%u ", next_byte() );
						break;

					case 0x7D:
						MEM_printf( out, "MSS callback trigger %u (obsolete) ", next_byte() );
						len--;
						while( len-- )
							MEM_printf( out, "%u ", next_byte() );
						break;

					case 0x7E:
						MEM_printf( out, "MSS track index %u (obsolete) ", next_byte() );
						len--;
						while( len-- )
							MEM_printf( out, "%u ", next_byte() );
						break;

					case 0x7F:
						MEM_printf( out, "%lu bytes of sequencer-specific meta-event data", len );
						while( len-- )
							next_byte();
						break;

					default:
						MEM_printf( out, "undefined event code $%.2X", type );
						while( len-- )
							next_byte();
						break;
				}
				break;

			default:
				MEM_printf( out, "Undefined or illegal status byte $%.2X", cmd );
				break;
		}

		MEM_puts( out, "\r\n" );
	}
	while( !end_of_track );

	if( !--tracks )
		done = 1;

	ptr = start + next;

	return !done;
}

// FUNCTION: MSS32 0x2112fcc0
static U8 next_byte( void )
{
	U8 c = *ptr;

	offset = ptr - start;
	ptr++;

	return c;
}

// FUNCTION: MSS32 0x2112fcf0
static U8 peek_byte( void )
{
	return *ptr;
}

// FUNCTION: MSS32 0x2112fd00
static U32 read_VLN( void )
{
	U32 value = 0;
	U16 i;
	U16 c;

	for( i = 4; i; i-- )
	{
		c = next_byte();
		value = ( value << 7 ) | ( c & 0x7F );

		if( !( c & 0x80 ) )
			break;
	}

	return value;
}

// FUNCTION: MSS32 0x2112fd30
static U32 read_U32( void )
{
	U32 value = next_byte();

	value = ( value << 8 ) | next_byte();
	value = ( value << 8 ) | next_byte();
	value = ( value << 8 ) | next_byte();

	return value;
}

// FUNCTION: MSS32 0x2112fd70
static U32 read_U24( void )
{
	U32 value = next_byte();

	value = ( value << 8 ) | next_byte();
	value = ( value << 8 ) | next_byte();

	return value;
}

// FUNCTION: MSS32 0x2112fda0
static U16 read_U16( void )
{
	U16 value = next_byte();

	value = ( value << 8 ) | next_byte();

	return value;
}

static U16 find_address( MT32ADDR addr, MT32INFO* info );

// FUNCTION: MSS32 0x2112fdc0
static U16 list_sysex( U8* msg, U16 len )
{
	MT32ADDR addr;
	U16 i;
	MT32INFO info;
	char last[256];

	if( len < 7 )
	{
		MEM_printf( out, "%sUnrecognized message format", indent );
		return 0;
	}

	if( msg[0] != 0x41 || msg[1] != 0x10 || msg[2] != 0x16 )
	{
		MEM_printf( out, "%sUnrecognized manufacturer/device code", indent );
		return 0;
	}

	MEM_printf( out, "%sManufacturer ID = $41\r\n", indent );
	MEM_printf( out, "%sDevice ID = $10\r\n", indent );
	MEM_printf( out, "%sModel ID = $16\r\n", indent );
	MEM_printf( out, "%sCommand = $%.2X ", indent, msg[3] );

	switch( msg[3] )
	{
		case 0x11:
			MEM_puts( out, "(Request data 1: RQ1)" );
			return 0;

		case 0x12:
			MEM_puts( out, "(Data set 1: DT1)" );
			break;

		case 0x40:
			MEM_puts( out, "(Want to send data: WSD)" );
			return 0;

		case 0x41:
			MEM_puts( out, "(Request data: RQD)" );
			return 0;

		case 0x42:
			MEM_puts( out, "(Data set: DAT)" );
			break;

		case 0x43:
			MEM_puts( out, "(Acknowledge: ACK)" );
			return 0;

		case 0x45:
			MEM_puts( out, "(End of data: EOD)" );
			return 0;

		case 0x4E:
			MEM_puts( out, "(Communications error: ERR)" );
			return 0;

		case 0x4F:
			MEM_puts( out, "(Rejection: RJC)" );
			return 0;

		default:
			MEM_puts( out, "(Unknown or invalid command ID)" );
			return 0;
	}

	addr.h = msg[4];
	addr.m = msg[5];
	addr.l = msg[6];

	strcpy( last, "xxx" );

	for( i = 7; i < len - 2; i++ )
	{
		if( addr.h == 0x7F )
		{
			MEM_printf( out, "\r\n%s   All parameters reset", indent );
			addr = add_offset( addr, 1 );
			continue;
		}

		if( !find_address( addr, &info ) )
		{
			MEM_printf( out, "\r\n%s(Undocumented address -- cannot parse message)", indent );
			return 0;
		}

		if( strcmp( last, info.area ) )
		{
			MEM_printf( out, "\r\n%sAddress $%.2X $%.2X $%.2X: %s", indent, addr.h, addr.m, addr.l, info.area );
			strcpy( last, info.area );
		}

		switch( info.show )
		{
			case SHOW_CHAR:
				MEM_printf( out, "\r\n%s   %s", indent, info.param );
				MEM_printf( out, " '%c'", msg[i] );
				break;

			case SHOW_VALUE:
				MEM_printf( out, "\r\n%s   %s", indent, info.param );
				MEM_printf( out, " = %u", msg[i] );
				break;

			case SHOW_VALUE_PLUS_1:
				MEM_printf( out, "\r\n%s   %s", indent, info.param );
				MEM_printf( out, " = %u", msg[i] + 1 );
				break;
		}

		addr = add_offset( addr, 1 );
	}

	MEM_printf( out, "\r\n%sChecksum = $%.2X", indent, msg[len - 2] );

	if( msg[len - 1] != 0xF7 )
		MEM_puts( out, "\r\nWARNING: Missing $F7 EOX terminator" );

	return 1;
}

static S32 address_offset( MT32ADDR first, MT32ADDR last, MT32ADDR addr );

// FUNCTION: MSS32 0x211302f0
static U16 find_address( MT32ADDR addr, MT32INFO* info )
{
	U32 i, j;
	U32 count;
	S32 index;
	MT32ADDR a;
	const PARAM* p;

	for( i = 0; i < N_AREAS; i++ )
	{
		a = areas[i].addr;
		count = areas[i].count;

		for( j = 0; j < count; j++ )
		{
			index = address_offset( a, add_offset( a, areas[i].size ), addr );

			if( index != -1 )
			{
				if( count > 1 )
					AIL_sprintf( info->area, areas[i].name, areas[i].first + j );
				else
					AIL_sprintf( info->area, areas[i].name );

				p = areas[i].params;
				if( p )
				{
					strcpy( info->param, p[index].name );
					info->show = p[index].show;
				}
				else
				{
					strcpy( info->param, "" );
					info->show = SHOW_NOTHING;
				}

				return 1;
			}

			a = add_offset( a, areas[i].size );
		}
	}

	return 0;
}

// FUNCTION: MSS32 0x211304a0
static S32 address_offset( MT32ADDR first, MT32ADDR last, MT32ADDR addr )
{
	U32 lo = ADDR_VALUE( first );
	U32 value = ADDR_VALUE( addr );

	if( value < lo || value >= ADDR_VALUE( last ) )
		return -1;

	return value - lo;
}
