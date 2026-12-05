/*=============================================================================
	mssds.h: the parts of DirectSound's COM interfaces Miles calls.

	Our own declarations, laid out as the interfaces' method tables are
	(DirectSound 3 and later); only the methods Miles uses are typed.
=============================================================================*/

#ifndef _INC_MSSDS
#define _INC_MSSDS

typedef struct IDirectSound			IDirectSound;
typedef struct IDirectSoundBuffer	IDirectSoundBuffer;

#define DS_OK					0
#define DSERR_BUFFERLOST		((HRESULT)0x88780096L)

// Cooperative levels.
#define DSSCL_NORMAL			1
#define DSSCL_PRIORITY			2
#define DSSCL_EXCLUSIVE			3
#define DSSCL_WRITEPRIMARY		4

// Buffer flags.
#define DSBCAPS_PRIMARYBUFFER	0x00000001
#define DSBCAPS_CTRL3D			0x00000010
#define DSBCAPS_CTRLFREQUENCY	0x00000020
#define DSBCAPS_CTRLPAN			0x00000040
#define DSBCAPS_CTRLVOLUME		0x00000080
#define DSBCAPS_STICKYFOCUS		0x00004000
#define DSBCAPS_GLOBALFOCUS		0x00008000
#define DSBCAPS_GETCURRENTPOSITION2	0x00010000

#define DSBPLAY_LOOPING			0x00000001

#define DSCAPS_EMULDRIVER		0x00000020

typedef struct
{
	DWORD	dwSize;
	DWORD	dwFlags;
	DWORD	other[22];
} DSCAPS;

typedef struct
{
	DWORD	dwSize;
	DWORD	dwFlags;
	DWORD	dwBufferBytes;
	DWORD	dwUnlockTransferRate;
	DWORD	dwPlayCpuOverhead;
} DSBCAPS;

typedef struct
{
	DWORD			dwSize;
	DWORD			dwFlags;
	DWORD			dwBufferBytes;
	DWORD			dwReserved;
	LPWAVEFORMATEX	lpwfxFormat;
} DSBUFFERDESC;

typedef HRESULT (WINAPI *LPDIRECTSOUNDCREATE)( LPGUID guid, IDirectSound** ds, void* outer );

typedef struct
{
	HRESULT	(STDMETHODCALLTYPE *QueryInterface)( IDirectSound* This, REFIID riid, void** obj );
	ULONG	(STDMETHODCALLTYPE *AddRef)( IDirectSound* This );
	ULONG	(STDMETHODCALLTYPE *Release)( IDirectSound* This );
	HRESULT	(STDMETHODCALLTYPE *CreateSoundBuffer)( IDirectSound* This, DSBUFFERDESC* desc, IDirectSoundBuffer** buffer, void* outer );
	HRESULT	(STDMETHODCALLTYPE *GetCaps)( IDirectSound* This, DSCAPS* caps );
	HRESULT	(STDMETHODCALLTYPE *DuplicateSoundBuffer)( IDirectSound* This, IDirectSoundBuffer* original, IDirectSoundBuffer** duplicate );
	HRESULT	(STDMETHODCALLTYPE *SetCooperativeLevel)( IDirectSound* This, HWND hwnd, DWORD level );
	HRESULT	(STDMETHODCALLTYPE *Compact)( IDirectSound* This );
	HRESULT	(STDMETHODCALLTYPE *GetSpeakerConfig)( IDirectSound* This, DWORD* config );
	HRESULT	(STDMETHODCALLTYPE *SetSpeakerConfig)( IDirectSound* This, DWORD config );
	HRESULT	(STDMETHODCALLTYPE *Initialize)( IDirectSound* This, LPGUID guid );
} IDirectSoundVtbl;

struct IDirectSound
{
	IDirectSoundVtbl*	lpVtbl;
};

typedef struct
{
	HRESULT	(STDMETHODCALLTYPE *QueryInterface)( IDirectSoundBuffer* This, REFIID riid, void** obj );
	ULONG	(STDMETHODCALLTYPE *AddRef)( IDirectSoundBuffer* This );
	ULONG	(STDMETHODCALLTYPE *Release)( IDirectSoundBuffer* This );
	HRESULT	(STDMETHODCALLTYPE *GetCaps)( IDirectSoundBuffer* This, DSBCAPS* caps );
	HRESULT	(STDMETHODCALLTYPE *GetCurrentPosition)( IDirectSoundBuffer* This, DWORD* play, DWORD* write );
	HRESULT	(STDMETHODCALLTYPE *GetFormat)( IDirectSoundBuffer* This, LPWAVEFORMATEX format, DWORD size, DWORD* written );
	HRESULT	(STDMETHODCALLTYPE *GetVolume)( IDirectSoundBuffer* This, LONG* volume );
	HRESULT	(STDMETHODCALLTYPE *GetPan)( IDirectSoundBuffer* This, LONG* pan );
	HRESULT	(STDMETHODCALLTYPE *GetFrequency)( IDirectSoundBuffer* This, DWORD* frequency );
	HRESULT	(STDMETHODCALLTYPE *GetStatus)( IDirectSoundBuffer* This, DWORD* status );
	HRESULT	(STDMETHODCALLTYPE *Initialize)( IDirectSoundBuffer* This, IDirectSound* ds, DSBUFFERDESC* desc );
	HRESULT	(STDMETHODCALLTYPE *Lock)( IDirectSoundBuffer* This, DWORD offset, DWORD bytes, void** p1, DWORD* n1, void** p2, DWORD* n2, DWORD flags );
	HRESULT	(STDMETHODCALLTYPE *Play)( IDirectSoundBuffer* This, DWORD reserved1, DWORD reserved2, DWORD flags );
	HRESULT	(STDMETHODCALLTYPE *SetCurrentPosition)( IDirectSoundBuffer* This, DWORD position );
	HRESULT	(STDMETHODCALLTYPE *SetFormat)( IDirectSoundBuffer* This, LPWAVEFORMATEX format );
	HRESULT	(STDMETHODCALLTYPE *SetVolume)( IDirectSoundBuffer* This, LONG volume );
	HRESULT	(STDMETHODCALLTYPE *SetPan)( IDirectSoundBuffer* This, LONG pan );
	HRESULT	(STDMETHODCALLTYPE *SetFrequency)( IDirectSoundBuffer* This, DWORD frequency );
	HRESULT	(STDMETHODCALLTYPE *Stop)( IDirectSoundBuffer* This );
	HRESULT	(STDMETHODCALLTYPE *Unlock)( IDirectSoundBuffer* This, void* p1, DWORD n1, void* p2, DWORD n2 );
	HRESULT	(STDMETHODCALLTYPE *Restore)( IDirectSoundBuffer* This );
} IDirectSoundBufferVtbl;

struct IDirectSoundBuffer
{
	IDirectSoundBufferVtbl*	lpVtbl;
};

#endif
