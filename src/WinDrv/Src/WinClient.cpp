/*=============================================================================
	WinClient.cpp: The client on Windows: its settings, DirectDraw and
	DirectInput, and all its viewports.

	Partly adapted from UT 432's XClient.cpp:
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "WinDrv.h"

/*-----------------------------------------------------------------------------
	Class implementation.
-----------------------------------------------------------------------------*/

IMPLEMENT_CLASS(UWindowsClient);

/*-----------------------------------------------------------------------------
	Construction.
-----------------------------------------------------------------------------*/

//
// Registers the names of the keys that switch away from a full screen game.
//
// FUNCTION: WINDRV 0x111015A0
UWindowsClient::UWindowsClient()
{
	guard(UWindowsClient::UWindowsClient);
	hkAltEsc  = GlobalAddAtom( TEXT("UnrealAltEsc") );
	hkAltTab  = GlobalAddAtom( TEXT("UnrealAltTab") );
	hkCtrlEsc = GlobalAddAtom( TEXT("UnrealCtrlEsc") );
	hkCtrlTab = GlobalAddAtom( TEXT("UnrealCtrlTab") );
	di        = NULL;
	unguard;
}

//
// Declares the configurable properties.
//
// FUNCTION: WINDRV 0x111016B0
void UWindowsClient::StaticConstructor()
{
	guard(UWindowsClient::StaticConstructor);
	new(GetClass(),TEXT("UseDirectDraw"),     RF_Public)UBoolProperty ( CPP_PROPERTY(UseDirectDraw),      TEXT("Display"),  CPF_Config );
	new(GetClass(),TEXT("UseDirectInput"),    RF_Public)UBoolProperty ( CPP_PROPERTY(UseDirectInput),     TEXT("Display"),  CPF_Config );
	new(GetClass(),TEXT("UseJoystick"),       RF_Public)UBoolProperty ( CPP_PROPERTY(UseJoystick),        TEXT("Display"),  CPF_Config );
	new(GetClass(),TEXT("StartupFullscreen"), RF_Public)UBoolProperty ( CPP_PROPERTY(StartupFullscreen),  TEXT("Display"),  CPF_Config );
	new(GetClass(),TEXT("SlowVideoBuffering"),RF_Public)UBoolProperty ( CPP_PROPERTY(SlowVideoBuffering), TEXT("Display"),  CPF_Config );
	new(GetClass(),TEXT("DeadZoneXYZ"),       RF_Public)UBoolProperty ( CPP_PROPERTY(DeadZoneXYZ),        TEXT("Joystick"), CPF_Config );
	new(GetClass(),TEXT("DeadZoneRUV"),       RF_Public)UBoolProperty ( CPP_PROPERTY(DeadZoneRUV),        TEXT("Joystick"), CPF_Config );
	new(GetClass(),TEXT("InvertVertical"),    RF_Public)UBoolProperty ( CPP_PROPERTY(InvertVertical),     TEXT("Joystick"), CPF_Config );
	new(GetClass(),TEXT("ScaleXYZ"),          RF_Public)UFloatProperty( CPP_PROPERTY(ScaleXYZ),           TEXT("Joystick"), CPF_Config );
	new(GetClass(),TEXT("ScaleRUV"),          RF_Public)UFloatProperty( CPP_PROPERTY(ScaleRUV),           TEXT("Joystick"), CPF_Config );
	unguard;
}

/*-----------------------------------------------------------------------------
	What DirectDraw offers.
-----------------------------------------------------------------------------*/

//
// Notes the GUID of a driver.
//
// FUNCTION: WINDRV 0x11101B10
BOOL WINAPI UWindowsClient::EnumDriversCallbackA( GUID* GUID, ANSICHAR* DriverDescription, ANSICHAR* DriverName, void* Context )
{
	guard(UWindowsViewport::EnumDriversCallback);
	UWindowsClient* Client = (UWindowsClient*)Context;
	debugf( TEXT("   %s (%s)"), appFromAnsi(DriverName), appFromAnsi(DriverDescription) );
	Client->DirectDrawGUIDs.AddItem( GUID ? *(FGuid*)GUID : FGuid(0,0,0,0) );
	return DDENUMRET_OK;
	unguard;
}

//
// Notes a display mode: X and Y are its size, Z its bits per pixel.
//
// FUNCTION: WINDRV 0x11101C70
HRESULT WINAPI UWindowsClient::EnumModesCallback( DDSURFACEDESC* SurfaceDesc, void* Context )
{
	guard(UWindowsViewport::EnumModesCallback);
	((TArray<FVector>*)Context)->AddUniqueItem( FVector(SurfaceDesc->dwWidth,SurfaceDesc->dwHeight,SurfaceDesc->ddpfPixelFormat.dwRGBBitCount) );
	return DDENUMRET_OK;
	unguard;
}

/*-----------------------------------------------------------------------------
	Startup and shutdown.
-----------------------------------------------------------------------------*/

//
// Starts the client up, before there are any viewports.
//
// FUNCTION: WINDRV 0x11101DE0
void UWindowsClient::Init( UEngine* InEngine )
{
	guard(UWindowsClient::UWindowsClient);
	UClient::Init( InEngine );

	// The viewport windows' class.
	IMPLEMENT_WINDOWCLASS(WWindowsViewportWindow,GIsEditor ? (CS_DBLCLKS|CS_OWNDC) : (CS_OWNDC));

	// A memory device context, to create bitmaps with.
	hMemScreenDC = CreateCompatibleDC( NULL );
	if( !hMemScreenDC )
		appErrorf( TEXT("CreateCompatibleDC failed: %s"), appGetSystemErrorMessage() );

	// The user's mouse thresholds and acceleration, and those during a capture.
	SystemParametersInfoX( SPI_GETMOUSE, 0, NormalMouseInfo, 0 );
	debugf( NAME_Init, TEXT("Mouse info: %i %i %i"), NormalMouseInfo[0], NormalMouseInfo[1], NormalMouseInfo[2] );
	CaptureMouseInfo[0] = 0;
	CaptureMouseInfo[1] = 0;
	CaptureMouseInfo[2] = 65536;

	// DirectDraw. Left out for Glide, which needs none, and Direct3D, whose
	// driver starts its own.
	for( ;; )
	{
		if
		(	!UseDirectDraw
		||	ParseParam(appCmdLine(),TEXT("noddraw"))
		||	appStricmp(GConfig->GetStr(TEXT("Engine.Engine"),TEXT("GameRenderDevice")),TEXT("GlideDrv.GlideRenderDevice"))==0
		||	appStricmp(GConfig->GetStr(TEXT("Engine.Engine"),TEXT("GameRenderDevice")),TEXT("D3DDrv.D3DRenderDevice"))==0 )
			break;
		debugf( NAME_Init, TEXT("Initializing DirectDraw") );

		// Find the DLL's functions.
		HINSTANCE Instance = LoadLibraryX( TEXT("ddraw.dll") );
		if( Instance==NULL )
		{
			debugf( NAME_Init, TEXT("DirectDraw not installed") );
			break;
		}
		ddCreateFunc = (DD_CREATE_FUNC)GetProcAddress( Instance, "DirectDrawCreate" );
		ddEnumFunc   = (DD_ENUM_FUNC  )GetProcAddress( Instance, "DirectDrawEnumerateA" );
		if( !ddCreateFunc || !ddEnumFunc )
		{
			debugf( NAME_Init, TEXT("DirectDraw GetProcAddress failed") );
			break;
		}

		// List the drivers.
		debugf( NAME_Log, TEXT("DirectDraw drivers:") );
		ddEnumFunc( EnumDriversCallbackA, this );
		if( !DirectDrawGUIDs.Num() )
		{
			debugf( NAME_Init, TEXT("No DirectDraw drivers found") );
			break;
		}

		// Get DirectDraw 2, by way of the first version.
		IDirectDraw* dd1;
		HRESULT Result = (*ddCreateFunc)( NULL, &dd1, NULL );
		if( Result!=DD_OK )
		{
			debugf( NAME_Init, TEXT("DirectDraw created failed: %s"), ddError(Result) );
			break;
		}
		Result = dd1->QueryInterface( IID_IDirectDraw2, (void**)&dd );
		dd1->Release();
		if( Result!=DD_OK )
		{
			debugf( NAME_Init, TEXT("DirectDraw2 interface not available") );
			break;
		}
		debugf( NAME_Init, TEXT("DirectDraw initialized successfully") );

		// List the modes of each color depth, sorted by size.
		for( INT c=0; c<ARRAY_COUNT(DirectDrawModes); c++ )
		{
			if( c!=1 && c!=2 && c!=3 && c!=4 && c!=7 && c!=8 )
				continue;
			DDSURFACEDESC SurfaceDesc;
			appMemzero( &SurfaceDesc, sizeof(SurfaceDesc) );
			SurfaceDesc.dwSize                        = sizeof(DDSURFACEDESC);
			SurfaceDesc.dwFlags                       = DDSD_PIXELFORMAT;
			SurfaceDesc.ddpfPixelFormat.dwSize        = sizeof(DDPIXELFORMAT);
			SurfaceDesc.ddpfPixelFormat.dwFlags       = DDPF_RGB;
			SurfaceDesc.ddpfPixelFormat.dwRGBBitCount = c*8;
			dd->EnumDisplayModes( 0, &SurfaceDesc, &DirectDrawModes[c], EnumModesCallback );
			for( INT i=0; i<DirectDrawModes[c].Num(); i++ )
				for( INT j=0; j<i; j++ )
					if( DirectDrawModes[c](j).X>DirectDrawModes[c](i).X || (DirectDrawModes[c](j).X==DirectDrawModes[c](i).X && DirectDrawModes[c](j).Y>DirectDrawModes[c](i).Y) )
						Exchange( DirectDrawModes[c](i), DirectDrawModes[c](j) );

			// Drop 320x200 where there is 320x240. (Never found: the modes' Z is
			// their color depth, not 0.)
			INT Index=0;
			if( DirectDrawModes[c].FindItem(FVector(320,240,0),Index) )
				DirectDrawModes[c].RemoveItem( FVector(320,200,0) );
		}
		break;
	}

	// DirectInput.
	if( UseDirectInput && !ParseParam(appCmdLine(),TEXT("safe")) )
	{
		for( ;; )
		{
			HINSTANCE Instance = LoadLibraryX( TEXT("dinput.dll") );
			if( Instance==NULL )
			{
				debugf( NAME_Init, TEXT("DirectInput not installed") );
				break;
			}
			diCreateFunc = (DI_CREATE_FUNC)GetProcAddress( Instance, "DirectInputCreateA" );
			if( !diCreateFunc )
			{
				debugf( NAME_Init, TEXT("DirectInput GetProcAddress failed") );
				diShutdown();
				break;
			}
			HRESULT Result = (*diCreateFunc)( hInstance, 0x0500, &di, NULL );
			if( Result!=DI_OK )
			{
				debugf( NAME_Init, TEXT("DirectInput created failed: %s"), diError(Result) );
				diShutdown();
				break;
			}
			debugf( NAME_Init, TEXT("DirectInput initialized successfully.") );
			break;
		}
	}

	// Clear what 3dfx's control panel may have set: Unreal has its own gamma.
	_putenv( "SST_RGAMMA=" );
	_putenv( "SST_GGAMMA=" );
	_putenv( "SST_BGAMMA=" );
	_putenv( "FX_GLIDE_NO_SPLASH=1" );

	// Put the configuration to use.
	PostEditChange();
	if( ParseParam(appCmdLine(),TEXT("defaultres")) )
	{
		WindowedViewportX = FullscreenViewportX = 640;
		WindowedViewportY = FullscreenViewportY = 480;
	}
	debugf( NAME_Init, TEXT("Client initialized") );
	unguard;
}

//
// Lets DirectInput go.
//
// FUNCTION: WINDRV 0x111026A0
void UWindowsClient::diShutdown()
{
	guard(UWindowsClient::diShutdown);
	if( di )
	{
		di->Release();
		di = NULL;
	}
	unguard;
}

//
// Shuts the client down.
//
// FUNCTION: WINDRV 0x11102760
void UWindowsClient::Destroy()
{
	guard(UWindowsClient::Destroy);
	diShutdown();
	if( dd )
	{
		ddEndMode();
		HRESULT Result = dd->Release();
		if( Result!=DD_OK )
			debugf( NAME_Exit, TEXT("DirectDraw Release failed: %s"), ddError(Result) );
		else
			debugf( NAME_Exit, TEXT("DirectDraw released") );
		dd = NULL;
	}

	// Give the user's mouse back.
	SetCapture( NULL );
	ClipCursor( NULL );
	SystemParametersInfoX( SPI_SETMOUSE, 0, NormalMouseInfo, 0 );

	if( !DeleteDC( hMemScreenDC ) )
		debugf( NAME_Exit, TEXT("DeleteDC failed %i"), GetLastError() );
	debugf( NAME_Exit, TEXT("Windows client shut down") );
	Super::Destroy();
	unguard;
}

//
// Gives the mouse, the sound and the screen back after a crash. Not guarded,
// so that it cannot add to the error.
//
// FUNCTION: WINDRV 0x11102930
void UWindowsClient::ShutdownAfterError()
{
	debugf( NAME_Exit, TEXT("Executing UWindowsClient::ShutdownAfterError") );
	SetCapture( NULL );
	ClipCursor( NULL );
	SystemParametersInfoX( SPI_SETMOUSE, 0, NormalMouseInfo, 0 );
	ShowCursor( TRUE );
	if( Engine && Engine->Audio )
		Engine->Audio->ConditionalShutdownAfterError();
	for( INT i=Viewports.Num()-1; i>=0; i-- )
	{
		UWindowsViewport* Viewport = (UWindowsViewport*)Viewports( i );
		Viewport->ConditionalShutdownAfterError();
	}
	ddEndMode();
	Super::ShutdownAfterError();
}

/*-----------------------------------------------------------------------------
	Events.
-----------------------------------------------------------------------------*/

//
// The preferences window was closed: go back to full screen if opening it
// left that.
//
// FUNCTION: WINDRV 0x11102A50
void UWindowsClient::NotifyDestroy( void* Src )
{
	guard(UWindowsClient::NotifyDestroy);
	if( Src==ConfigProperties )
	{
		ConfigProperties = NULL;
		if( ConfigReturnFullscreen && Viewports.Num() )
			Viewports(0)->Exec( TEXT("ToggleFullscreen") );
	}
	unguard;
}

//
// Carries out a console command.
//
// FUNCTION: WINDRV 0x11102B30
UBOOL UWindowsClient::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UWindowsClient::Exec);
	if( UClient::Exec( Cmd, Ar ) )
	{
		return 1;
	}
	return 0;
	unguard;
}

//
// Redraws the realtime viewport that has waited longest, and deletes one
// whose window is gone.
//
// FUNCTION: WINDRV 0x11102BF0
void UWindowsClient::Tick()
{
	guard(UWindowsClient::Tick);
	UWindowsViewport* BestViewport = NULL;
	for( INT i=0; i<Viewports.Num(); i++ )
	{
		UWindowsViewport* Viewport = CastChecked<UWindowsViewport>( Viewports(i) );
#line 354
		check(!Viewport->HoldCount);
		if( !IsWindow(Viewport->Window->hWnd) )
		{
			delete Viewport;
			return;
		}
		else if
		(	Viewport->IsRealtime()
		&&	Viewport->SizeX
		&&	Viewport->SizeY
		&&	(!BestViewport || Viewport->LastUpdateTime<BestViewport->LastUpdateTime) )
		{
			BestViewport = Viewport;
		}
	}
	if( BestViewport )
		BestViewport->Repaint( 1 );
	unguard;
}

/*-----------------------------------------------------------------------------
	Viewports and the screen.
-----------------------------------------------------------------------------*/

//
// Makes a viewport.
//
// FUNCTION: WINDRV 0x11102DF0
UViewport* UWindowsClient::NewViewport( const FName Name )
{
	guard(UWindowsClient::NewViewport);
	return new( this, Name )UWindowsViewport();
	unguard;
}

//
// Puts the desktop's display mode back.
//
// FUNCTION: WINDRV 0x11102ED0
void UWindowsClient::ddEndMode()
{
	guard(UWindowsClient::ddEndMode);
	if( dd )
	{
		debugf( NAME_Log, TEXT("DirectDraw End Mode") );
		HRESULT Result = dd->SetCooperativeLevel( NULL, DDSCL_NORMAL );
		if( Result!=DD_OK )
			debugf( NAME_Log, TEXT("DirectDraw SetCooperativeLevel: %s"), ddError(Result) );
		Result = dd->RestoreDisplayMode();
		if( Result!=DD_OK )
			debugf( NAME_Log, TEXT("DirectDraw RestoreDisplayMode: %s"), ddError(Result) );

		// Whether this works does not matter.
		dd->FlipToGDISurface();
	}

	// Cached data may depend on the mode. A crash may have damaged the cache.
	if( !GIsCriticalError )
	{
		debugf( NAME_Log, TEXT("Flushing cache") );
		GCache.Flush();
	}
	unguard;
}

//
// Takes over changed settings.
//
// FUNCTION: WINDRV 0x11103080
void UWindowsClient::PostEditChange()
{
	guard(UWindowsClient::PostEditChange);
	Super::PostEditChange();

	// The joystick.
	appMemzero( &JoyCaps, sizeof(JoyCaps) );
	if( UseJoystick && !ParseParam(appCmdLine(),TEXT("NoJoy")) && !GIsEditor )
	{
		INT nJoys = joyGetNumDevs();
		if( !nJoys )
			debugf( TEXT("No joystick detected") );
		if( joyGetDevCapsA(JOYSTICKID1,&JoyCaps,sizeof(JoyCaps))==JOYERR_NOERROR )
			debugf( TEXT("Detected joysticks: %i (%s)"), nJoys, JoyCaps.szOEMVxD ? appFromAnsi(JoyCaps.szOEMVxD) : TEXT("None") );
		else debugf( TEXT("joyGetDevCaps failed") );
	}
	unguard;
}

//
// Enables or disables the viewport windows that have all the given show flags.
//
// FUNCTION: WINDRV 0x11103240
void UWindowsClient::EnableViewportWindows( DWORD ShowFlags, INT DoEnable )
{
	guard(UWindowsClient::EnableViewportWindows);
	for( INT i=0; i<Viewports.Num(); i++ )
	{
		UWindowsViewport* Viewport = (UWindowsViewport*)Viewports(i);
		if( (Viewport->Actor->ShowFlags & ShowFlags)==ShowFlags )
			EnableWindow( Viewport->Window->hWnd, DoEnable );
	}
	unguard;
}

//
// Shows or hides the viewport windows that have all the given show flags.
//
// FUNCTION: WINDRV 0x111032B0
void UWindowsClient::ShowViewportWindows( DWORD ShowFlags, INT DoShow )
{
	guard(UWindowsClient::ShowViewportWindows);
	for( INT i=0; i<Viewports.Num(); i++ )
	{
		UWindowsViewport* Viewport = (UWindowsViewport*)Viewports(i);
		if( (Viewport->Actor->ShowFlags & ShowFlags)==ShowFlags )
			Viewport->Window->Show( DoShow );
	}
	unguard;
}

//
// Makes a viewport the current one, or none if NULL.
//
// FUNCTION: WINDRV 0x11103380
void UWindowsClient::MakeCurrent( UViewport* InViewport )
{
	guard(UWindowsViewport::MakeCurrent);
	for( INT i=0; i<Viewports.Num(); i++ )
	{
		UViewport* OldViewport = Viewports(i);
		if( OldViewport->Current && OldViewport!=InViewport )
		{
			OldViewport->Current = 0;
			OldViewport->UpdateWindowFrame();
		}
	}
	if( InViewport )
	{
		InViewport->Current = 1;
		InViewport->UpdateWindowFrame();
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
