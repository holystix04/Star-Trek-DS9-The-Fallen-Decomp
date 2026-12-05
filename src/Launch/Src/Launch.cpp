/*=============================================================================
	Launch.cpp: The game launcher, DS9.exe.

	Build 338's launcher with The Collective's additions: video memory
	detection through DirectDraw, the install type and CD path from the
	registry, and the intro movie.
=============================================================================*/

#include "LaunchPrivate.h"
#include <ddraw.h>
#include <vfw.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>

/*-----------------------------------------------------------------------------
	Global variables.
-----------------------------------------------------------------------------*/

extern "C" {HINSTANCE hInstance;}
extern "C" {TCHAR GPackage[64]=TEXT("Launch");}

/*-----------------------------------------------------------------------------
	DirectDraw 7 declarations.

	VC6 ships the DirectX 5 headers; the detection below uses the
	DirectDraw 7 interface, declared here as far as it is used.
-----------------------------------------------------------------------------*/

struct DDSCAPS2
{
	DWORD dwCaps, dwCaps2, dwCaps3, dwCaps4;
};

// DDCAPS as DirectX 7 has it (380 bytes).
struct DDCAPS7
{
	DWORD dwSize;
	DWORD dwCaps, dwCaps2, dwCKeyCaps, dwFXCaps, dwFXAlphaCaps, dwPalCaps, dwSVCaps;
	DWORD dwAlphaBltConstBitDepths, dwAlphaBltPixelBitDepths, dwAlphaBltSurfaceBitDepths;
	DWORD dwAlphaOverlayConstBitDepths, dwAlphaOverlayPixelBitDepths, dwAlphaOverlaySurfaceBitDepths;
	DWORD dwZBufferBitDepths;
	DWORD dwVidMemTotal;
	DWORD dwVidMemFree;
	DWORD dwRest[78];
};

struct IDirectDraw7 : public IUnknown
{
	STDMETHOD(Compact)() PURE;
	STDMETHOD(CreateClipper)( DWORD, void**, IUnknown* ) PURE;
	STDMETHOD(CreatePalette)( DWORD, void*, void**, IUnknown* ) PURE;
	STDMETHOD(CreateSurface)( void*, void**, IUnknown* ) PURE;
	STDMETHOD(DuplicateSurface)( void*, void** ) PURE;
	STDMETHOD(EnumDisplayModes)( DWORD, void*, void*, void* ) PURE;
	STDMETHOD(EnumSurfaces)( DWORD, void*, void*, void* ) PURE;
	STDMETHOD(FlipToGDISurface)() PURE;
	STDMETHOD(GetCaps)( DDCAPS7*, DDCAPS7* ) PURE;
	STDMETHOD(GetDisplayMode)( void* ) PURE;
	STDMETHOD(GetFourCCCodes)( DWORD*, DWORD* ) PURE;
	STDMETHOD(GetGDISurface)( void** ) PURE;
	STDMETHOD(GetMonitorFrequency)( DWORD* ) PURE;
	STDMETHOD(GetScanLine)( DWORD* ) PURE;
	STDMETHOD(GetVerticalBlankStatus)( BOOL* ) PURE;
	STDMETHOD(Initialize)( GUID* ) PURE;
	STDMETHOD(RestoreDisplayMode)() PURE;
	STDMETHOD(SetCooperativeLevel)( HWND, DWORD ) PURE;
	STDMETHOD(SetDisplayMode)( DWORD, DWORD, DWORD, DWORD, DWORD ) PURE;
	STDMETHOD(WaitForVerticalBlank)( DWORD, HANDLE ) PURE;
	STDMETHOD(GetAvailableVidMem)( DDSCAPS2*, DWORD*, DWORD* ) PURE;
};

extern "C" const GUID IID_IDirectDraw7;

/*-----------------------------------------------------------------------------
	Video memory detection.
-----------------------------------------------------------------------------*/

// The most video memory any DirectDraw device reported, in bytes.
DWORD GDetectedVideoMemory;

//
// Raise GDetectedVideoMemory to the total of a kind of video memory.
//
// FUNCTION: DS9 0x10901a20
void CheckAvailableVideoMemory( IDirectDraw7* DirectDraw, DWORD Caps )
{
	DDSCAPS2 SurfaceCaps;
	DWORD Total, Free;
	ZeroMemory( &SurfaceCaps, sizeof(SurfaceCaps) );
	SurfaceCaps.dwCaps = Caps;
	if( DirectDraw->GetAvailableVidMem( &SurfaceCaps, &Total, &Free )==DD_OK && GDetectedVideoMemory<Total )
		GDetectedVideoMemory = Total;
}

//
// Measure one DirectDraw device.
//
// FUNCTION: DS9 0x10901aa0
BOOL WINAPI CheckDeviceVideoMemory( GUID* Guid, LPSTR Description, LPSTR Name, LPVOID Context, HANDLE Monitor )
{
	LPDIRECTDRAW DirectDraw;
	IDirectDraw7* DirectDraw7 = NULL;
	if( DirectDrawCreate( Guid, &DirectDraw, NULL )!=DD_OK )
		return 0;
	if( DirectDraw->QueryInterface( IID_IDirectDraw7, (void**)&DirectDraw7 )!=DD_OK )
		return 0;
	DDCAPS7 DeviceCaps;
	ZeroMemory( &DeviceCaps, sizeof(DeviceCaps) );
	DeviceCaps.dwSize = sizeof(DeviceCaps);
	if( DirectDraw->GetCaps( (DDCAPS*)&DeviceCaps, NULL )==DD_OK && GDetectedVideoMemory<DeviceCaps.dwVidMemTotal )
		GDetectedVideoMemory = DeviceCaps.dwVidMemTotal;
	CheckAvailableVideoMemory( DirectDraw7, 0 );
	if( DirectDraw7 )
		DirectDraw7->Release();
	return 1;
}

//
// The same, as the callback of DirectDrawEnumerate.
//
// FUNCTION: DS9 0x10901be0
BOOL WINAPI EnumDeviceVideoMemory( GUID* Guid, LPSTR Description, LPSTR Name, LPVOID Context )
{
	LPDIRECTDRAW DirectDraw;
	IDirectDraw7* DirectDraw7 = NULL;
	if( DirectDrawCreate( Guid, &DirectDraw, NULL )!=DD_OK )
		return 0;
	if( DirectDraw->QueryInterface( IID_IDirectDraw7, (void**)&DirectDraw7 )!=DD_OK )
		return 0;
	DDCAPS7 DeviceCaps;
	ZeroMemory( &DeviceCaps, sizeof(DeviceCaps) );
	DeviceCaps.dwSize = sizeof(DeviceCaps);
	if( DirectDraw->GetCaps( (DDCAPS*)&DeviceCaps, NULL )==DD_OK && GDetectedVideoMemory<DeviceCaps.dwVidMemTotal )
		GDetectedVideoMemory = DeviceCaps.dwVidMemTotal;
	CheckAvailableVideoMemory( DirectDraw7, 0 );
	if( DirectDraw7 )
		DirectDraw7->Release();
	return 1;
}

//
// The video memory of the best device, in megabytes, with what the desktop
// takes up added back; Core's own guess where DirectDraw reports nothing.
//
// FUNCTION: DS9 0x10901d20
INT DetectVideoMemory()
{
	GDetectedVideoMemory = 0;
	DirectDrawEnumerateA( EnumDeviceVideoMemory, NULL );
	LPDIRECTDRAW DirectDraw;
	IDirectDraw7* DirectDraw7 = NULL;
	if( DirectDrawCreate( NULL, &DirectDraw, NULL )==DD_OK )
	{
		if( DirectDraw->QueryInterface( IID_IDirectDraw7, (void**)&DirectDraw7 )==DD_OK )
		{
			DDCAPS7 DeviceCaps;
			ZeroMemory( &DeviceCaps, sizeof(DeviceCaps) );
			DeviceCaps.dwSize = sizeof(DeviceCaps);
			if( DirectDraw->GetCaps( (DDCAPS*)&DeviceCaps, NULL )==DD_OK && GDetectedVideoMemory<DeviceCaps.dwVidMemTotal )
				GDetectedVideoMemory = DeviceCaps.dwVidMemTotal;
			CheckAvailableVideoMemory( DirectDraw7, 0 );
			if( DirectDraw7 )
				DirectDraw7->Release();
		}
	}
	GLog->Logf( TEXT("Detected Video Memory: %d"), GDetectedVideoMemory );

	HWND hWnd   = GetDesktopWindow();
	HDC  hDC    = GetDC( hWnd );
	INT  Bits   = GetDeviceCaps( hDC, BITSPIXEL );
	INT  Width  = GetDeviceCaps( hDC, HORZRES );
	INT  Height = GetDeviceCaps( hDC, VERTRES );
	ReleaseDC( hWnd, hDC );
	GLog->Logf( TEXT("Screen Resolution: %d %d %d"), Width, Height, Bits );

	// What DirectDraw reports leaves out the primary surface: add it back,
	// and round to the nearest megabyte.
	INT Memory = !(GDetectedVideoMemory & 0x3FFFFF) ? GDetectedVideoMemory : GDetectedVideoMemory + Bits/8 * Height * Width;
	if( Memory % 0x100000 >= 0x80000 )
		Memory += 0x80000;
	if( !Memory )
		return GVideoMemory;
	return Memory/1024/1024;
}

// The installer's registry entries.
UBOOL IsFullInstall();
UBOOL GetCdPath( TCHAR* Result );

#include "UnEngineWin.h"

/*-----------------------------------------------------------------------------
	Registry.
-----------------------------------------------------------------------------*/

//
// Whether the installer did a full install. Nothing calls it.
//
// FUNCTION: DS9 0x109022f0
UBOOL IsFullInstall()
{
	HKEY  hRoot       = HKEY_LOCAL_MACHINE;
	TCHAR Path[]      = TEXT("SOFTWARE\\Collective Studios inc.\\Deep Space Nine The Fallen\\1.00.000");
	TCHAR ValueName[] = TEXT("InstallType");
	HKEY  hKey;
	TCHAR InstallType[MAX_PATH];
	DWORD dwSize;
	DWORD Type;
	if( RegOpenKeyEx( hRoot, Path, 0, KEY_READ, &hKey )==ERROR_SUCCESS )
	{
		dwSize = MAX_PATH;
		if( RegQueryValueExX( hKey, ValueName, 0, &Type, (BYTE*)InstallType, &dwSize )==ERROR_SUCCESS )
		{
			if( strcmp( InstallType, TEXT("Full") )==0 )
				return 1;
			else
				return 0;
		}
		RegCloseKey( hKey );
	}
	return 0;
}

//
// The CD drive the installer recorded.
//
// FUNCTION: DS9 0x109024a0
UBOOL GetCdPath( TCHAR* Result )
{
	HKEY  hRoot       = HKEY_LOCAL_MACHINE;
	TCHAR Path[]      = TEXT("SOFTWARE\\The Collective Studios inc.\\Deep Space Nine  The Fallen\\ds9thefallen");
	TCHAR ValueName[] = TEXT("CdPath");
	HKEY  hKey;
	TCHAR CdPath[MAX_PATH];
	DWORD dwSize;
	DWORD Type;
	if( RegOpenKeyEx( hRoot, Path, 0, KEY_READ, &hKey )==ERROR_SUCCESS )
	{
		dwSize = MAX_PATH;
		if( RegQueryValueExX( hKey, ValueName, 0, &Type, (BYTE*)CdPath, &dwSize )==ERROR_SUCCESS )
		{
			appSprintf( Result, TEXT("%s"), CdPath );
			return 1;
		}
		RegCloseKey( hKey );
	}
	return 0;
}

/*-----------------------------------------------------------------------------
	The engine's subsystems.
-----------------------------------------------------------------------------*/

// Memory allocators: the C runtime's when memory is short, else Unreal's own.
#include "FMallocAnsi.h"
FMallocAnsi AnsiMalloc;
#include "FMallocWindows.h"
FMallocWindows Malloc;

// Log file.
#include "FOutputDeviceFile.h"
FOutputDeviceFile Log;

// Error handler.
#include "FOutputDeviceWindowsError.h"
FOutputDeviceWindowsError Error;

// Feedback.
#include "FFeedbackContextWindows.h"
FFeedbackContextWindows Warn;

// File manager.
#include "FFileManagerWindows.h"
FFileManagerWindows FileManager;

// Config.
#include "FConfigCacheIni.h"

/*-----------------------------------------------------------------------------
	The intro movie.
-----------------------------------------------------------------------------*/

TCHAR GMovieDirectory[256];

//
// The directory part of a path, with its drive.
//
// FUNCTION: DS9 0x10908ed0
TCHAR* GetDirectoryOf( TCHAR* Path )
{
	TCHAR Dir[256];
	_splitpath( Path, GMovieDirectory, Dir, NULL, NULL );
	strcat( GMovieDirectory, Dir );
	return GMovieDirectory;
}

/*-----------------------------------------------------------------------------
	WinMain.
-----------------------------------------------------------------------------*/

//
// Main window entry point.
//
// FUNCTION: DS9 0x10908f60
INT WINAPI WinMain( HINSTANCE hInInstance, HINSTANCE hPrevInstance, char* InCmdLine, INT nCmdShow )
{
	// Remember instance.
	INT ErrorLevel = 0;
	GIsStarted     = 1;
	hInstance      = hInInstance;
	const TCHAR* CmdLine = GetCommandLine();
	appStrcpy( GPackage, appPackage() );

	// See if this should be passed to another instance.
	HWND hWndExisting = NULL;
	if( hPrevInstance )
		return 0;
	if( !appStrfind(CmdLine,TEXT("Server")) && !appStrfind(CmdLine,TEXT("NewWindow")) && !appStrfind(CmdLine,TEXT("TestRenDev")) )
	{
		TCHAR ClassName[256];
		MakeWindowClassName(ClassName,TEXT("WLog"));
		for( HWND hWnd=NULL; ; )
		{
			hWnd = FindWindowEx(hWnd,NULL,ClassName,NULL);
			if( !hWnd )
				break;
			if( GetPropX(hWnd,TEXT("IsBrowser")) )
			{
				hWndExisting = hWnd;
				while( *CmdLine && *CmdLine!=' ' )
					CmdLine++;
				if( *CmdLine==' ' )
					CmdLine++;
				COPYDATASTRUCT CD;
				DWORD Result;
				CD.dwData = WindowMessageOpen;
				CD.cbData = (appStrlen(CmdLine)+1)*sizeof(TCHAR*);
				CD.lpData = const_cast<TCHAR*>( CmdLine );
				SendMessageTimeout( hWnd, WM_COPYDATA, (WPARAM)NULL, (LPARAM)&CD, SMTO_ABORTIFHUNG|SMTO_BLOCK, 30000, &Result );
				GIsStarted = 0;
				return 0;
			}
		}
	}

	// Begin guarded code.
	try
	{
		// Init core: the C runtime's allocator when memory is short.
		GIsClient = GIsGuarded = 1;
		MEMORYSTATUS MemoryStatus;
		GlobalMemoryStatus( &MemoryStatus );
		if( MemoryStatus.dwTotalPhys<0x4100000 || appStrfind(CmdLine,TEXT("lowmem")) )
			appInit( GPackage, CmdLine, &AnsiMalloc, &Log, &Error, &Warn, &FileManager, FConfigCacheIni::Factory, 1 );
		else
			appInit( GPackage, CmdLine, &Malloc, &Log, &Error, &Warn, &FileManager, FConfigCacheIni::Factory, 1 );
		if( ParseParam(appCmdLine(),TEXT("MAKE")) )
			appErrorf( TEXT("'Unreal -make' is obsolete, use 'ucc make' now") );

		// Init mode.
		GIsServer     = 1;
		GIsClient     = !ParseParam(appCmdLine(),TEXT("SERVER"));
		GIsEditor     = 0;
		GIsScriptable = 1;
		GLazyLoad     = !GIsClient || ParseParam(appCmdLine(),TEXT("LAZY"));

		// Figure out whether to show log or splash screen.
		UBOOL ShowLog = ParseParam(CmdLine,TEXT("LOG"));
		FString Filename = FString(TEXT("..\\Help")) * GPackage + TEXT("Logo.bmp");
		if( GFileManager->FileSize(*Filename)<0 )
			Filename = TEXT("..\\Help\\Logo.bmp");
		appStrcpy( GPackage, appPackage() );

		// Has the game been set up yet?
		INT FirstRun=0;
		GConfig->GetInt( TEXT("FirstRun"), TEXT("FirstRun"), FirstRun );
		if( ParseParam(appCmdLine(),TEXT("FirstRun")) )
			FirstRun=0;

		// The intro movie, unless the game is already running.
		if( GFileManager->FileSize(TEXT("Running.ini"))<0 && !ShowLog && !ParseParam(CmdLine,TEXT("server")) && !appStrfind(CmdLine,TEXT("TestRenDev")) )
		{
			TCHAR MoviePath[MAX_PATH]=TEXT("");
			strcpy( MoviePath, GetDirectoryOf(_pgmptr) );
			strcat( MoviePath, "..\\movies\\intro.avi" );
			FILE* File = fopen( MoviePath, "r" );
			if( File )
			{
				fclose( File );
				HWND hWndVideo = MCIWndCreate( NULL, hInstance, WS_VISIBLE|MCIWNDF_NOPLAYBAR|MCIWNDF_NOMENU, MoviePath );
				RECT Rect;
				GetWindowRect( hWndVideo, &Rect );
				INT SizeX        = Rect.right  - Rect.left;
				INT SizeY        = Rect.bottom - Rect.top;
				INT ScreenX      = GetSystemMetrics( SM_CXFULLSCREEN );
				INT ScreenHeight = GetSystemMetrics( SM_CYFULLSCREEN );
				SetWindowPos( hWndVideo, NULL, (ScreenX-SizeX)/2, (ScreenHeight-SizeY)/2, SizeX, SizeY, 0 );
				if( !hWndVideo )
					return -1;
				MCIWndPlay( hWndVideo );
				DOUBLE Time = appSeconds();
				while( appSeconds() < Time + 12.0 );
				SendMessage( hWndVideo, WM_CLOSE, 0, 0 );
			}
		}

		// Splash screen.
		if( FirstRun && GFileManager->FileSize(TEXT("Running.ini"))<0 && !ShowLog && !ParseParam(CmdLine,TEXT("server")) && !appStrfind(CmdLine,TEXT("TestRenDev")) )
			InitSplash( *Filename );

		// Init windowing.
		InitWindowing();

		// Create log window, but only show it if ShowLog.
		GLogWindow = new WLog( Log.Filename, Log.LogAr, TEXT("GameLog") );
		GLogWindow->OpenWindow( ShowLog, 0 );
		GLogWindow->Log( NAME_Title, LocalizeGeneral("Start",GPackage) );
		if( GIsClient )
			SetPropX( *GLogWindow, TEXT("IsBrowser"), (HANDLE)1 );

		// Init engine.
		UEngine* Engine = InitEngine();
		if( Engine )
		{
			GLogWindow->Log( NAME_Title, LocalizeGeneral("Run",GPackage) );

			// Remove splash screen.
			ExitSplash();

			// Optionally Exec an exec file
			FString Temp;
			if( Parse(CmdLine, TEXT("EXEC="), Temp) )
			{
				Temp = FString(TEXT("exec ")) + Temp;
				if( Engine->Client && Engine->Client->Viewports.Num() && Engine->Client->Viewports(0) )
					Engine->Client->Viewports(0)->Exec( *Temp, *GLogWindow );
			}

			// Start main engine loop, including the Windows message pump.
			if( !GIsRequestingExit )
				MainLoop( Engine );
		}

		// Clean shutdown.
		GFileManager->Delete( TEXT("Running.ini"), 0, 0 );
		RemovePropX( *GLogWindow, TEXT("IsBrowser") );
		GLogWindow->Log( NAME_Title, LocalizeGeneral("Exit",GPackage) );
		delete GLogWindow;
		appPreExit();
		GIsGuarded = 0;
	}
	catch( ... )
	{
		// Crashed.
		ErrorLevel = 1;
		Error.HandleError();
	}

	// Final shut down.
	appExit();
	GIsStarted = 0;
	return ErrorLevel;
}
