/*=============================================================================
	WinDrv.h: Windows viewport and input driver.

	Partly adapted from UT 432's XDrv.h:
	Copyright 1999 Epic Games, Inc. All Rights Reserved.

	Every file of WinDrv.dll includes this first; WinDrv.cpp makes the
	project's precompiled header from it.
=============================================================================*/

#ifndef _INC_WINDRV
#define _INC_WINDRV

/*-----------------------------------------------------------------------------
	API.
-----------------------------------------------------------------------------*/

#ifndef WINDRV_API
	#define WINDRV_API DLL_IMPORT
#endif

/*-----------------------------------------------------------------------------
	Dependencies.
-----------------------------------------------------------------------------*/

// Windows.
#pragma warning( disable : 4201 )
#define STRICT
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <ddraw.h>
#include <dinput.h>

// Unreal.
#include "Engine.h"
#include "Window.h"
#include "UnRender.h"

// Resources. Window.h's ID_FileExit is an item of another menu.
#undef ID_FileExit
#include "..\Src\Res\WinDrvRes.h"

/*-----------------------------------------------------------------------------
	Declarations.
-----------------------------------------------------------------------------*/

class UWindowsViewport;
class UWindowsClient;

// DirectX error messages.
WINDRV_API TCHAR* ddError( HRESULT Result );
WINDRV_API TCHAR* diError( HRESULT Result );

/*-----------------------------------------------------------------------------
	UWindowsClient.
-----------------------------------------------------------------------------*/

//
// The client on Windows.
//
class DLL_EXPORT UWindowsClient : public UClient, public FNotifyHook
{
	DECLARE_CLASS(UWindowsClient,UClient,CLASS_Transient|CLASS_Config,WinDrv)

	// Entry points looked up in ddraw.dll and dinput.dll.
	typedef HRESULT (WINAPI *DD_CREATE_FUNC)( GUID FAR* lpGUID, LPDIRECTDRAW FAR* lplpDD, IUnknown FAR* pUnkOuter );
	typedef HRESULT (WINAPI *DD_ENUM_FUNC)( LPDDENUMCALLBACKA lpCallback, LPVOID lpContext );
	typedef HRESULT (WINAPI *DI_CREATE_FUNC)( HINSTANCE hinst, DWORD dwVersion, LPDIRECTINPUTA* lplpDirectInput, LPUNKNOWN punkOuter );

	// Configuration.
	BITFIELD			UseDirectDraw;
	BITFIELD			UseDirectInput;
	BITFIELD			UseJoystick;
	BITFIELD			StartupFullscreen;
	BITFIELD			SlowVideoBuffering;
	BITFIELD			DeadZoneXYZ;
	BITFIELD			DeadZoneRUV;
	BITFIELD			InvertVertical;
	FLOAT				ScaleXYZ;
	FLOAT				ScaleRUV;

	// Variables.
	HDC					hMemScreenDC;
	UBOOL				InMenuLoop;
	UBOOL				ConfigReturnFullscreen;
	INT					NormalMouseInfo[3];
	INT					CaptureMouseInfo[3];
	IDirectDraw2*		dd;
	DD_CREATE_FUNC		ddCreateFunc;
	DD_ENUM_FUNC		ddEnumFunc;
	IDirectInputA*		di;
	DI_CREATE_FUNC		diCreateFunc;
	WConfigProperties*	ConfigProperties;
	TArray<FVector>		DirectDrawModes[MAX_COLOR_BYTES];
	TArray<FGuid>		DirectDrawGUIDs;
	ATOM				hkAltEsc, hkAltTab, hkCtrlEsc, hkCtrlTab;
	JOYCAPSA			JoyCaps;

	// Constructors.
	UWindowsClient();
	void StaticConstructor();

	// FNotifyHook interface.
	void NotifyDestroy( void* Src );

	// UObject interface.
	void Destroy();
	void PostEditChange();
	void ShutdownAfterError();

	// UClient interface.
	void Init( UEngine* InEngine );
	void ShowViewportWindows( DWORD ShowFlags, INT DoShow );
	void EnableViewportWindows( DWORD ShowFlags, INT DoEnable );
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar=*GLog );
	void Tick();
	void MakeCurrent( UViewport* InViewport );
	class UViewport* NewViewport( const FName Name );

	// UWindowsClient interface.
	void ddEndMode();
	void diShutdown();

	// Static functions.
	static HRESULT WINAPI EnumModesCallback( DDSURFACEDESC* SurfaceDesc, void* Context );
	static BOOL WINAPI EnumDriversCallbackA( GUID* GUID, ANSICHAR* DriverDescription, ANSICHAR* DriverName, void* Context );
};

/*-----------------------------------------------------------------------------
	UWindowsViewport.
-----------------------------------------------------------------------------*/

//
// The state of a viewport's window.
//
enum EWinViewportStatus
{
	WIN_ViewportOpening	= 0, // CreateWindow has not returned.
	WIN_ViewportNormal	= 1, // Open.
	WIN_ViewportClosing	= 2, // Being closed.
};

//
// A viewport in a window, or full screen.
//
class DLL_EXPORT UWindowsViewport : public UViewport
{
	DECLARE_CLASS(UWindowsViewport,UViewport,CLASS_Transient,WinDrv)
	DECLARE_WITHIN(UWindowsClient)

	// Variables.
	class WWindowsViewportWindow* Window;
	EWinViewportStatus	Status;
	HBITMAP				hBitmap;
	HMENU				hMenu;
	HWND				ParentWindow;
	IDirectDrawSurface*	ddFrontBuffer;
	IDirectDrawSurface*	ddBackBuffer;
	DDSURFACEDESC		ddSurfaceDesc;
	HHOOK				hHook;
	INT					HoldCount;
	DWORD				BlitFlags;
	UBOOL				Borderless;
	UBOOL				DirectDrawMinimized;

	// DirectInput.
	LPDIRECTINPUTDEVICEA diKeyboard;
	LPDIRECTINPUTDEVICEA diMouse;
	DIDEVICEOBJECTDATA*	diMouseBuffer;
	DIMOUSESTATE		diMouseState;
	INT					diOldMouseX;
	INT					diOldMouseY;
	INT					diOldMouseZ;
	UBOOL				diLMouseDown;
	UBOOL				diRMouseDown;
	UBOOL				diMMouseDown;
	UBOOL				AcquiredDIMouse;

	// What to restore after a capture or a full screen session.
	POINT				SavedCursor;
	FRect				SavedWindowRect;
	INT					SavedColorBytes;
	INT					SavedCaps;
	INT					DesktopColorBytes;
	HCURSOR				StandardCursors[10];

	// Constructor.
	UWindowsViewport();

	// UObject interface.
	void Destroy();
	void ShutdownAfterError();

	// UViewport interface.
	UBOOL Lock( FPlane FlashScale, FPlane FlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData=NULL, INT* HitSize=0 );
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar );
	UBOOL ResizeViewport( DWORD BlitFlags, INT NewX=INDEX_NONE, INT NewY=INDEX_NONE, INT NewColorBytes=INDEX_NONE );
	UBOOL IsFullscreen();
	void Unlock( UBOOL Blit );
	void Repaint( UBOOL Blit );
	void SetModeCursor();
	void UpdateWindowFrame();
	void OpenWindow( DWORD ParentWindow, UBOOL Temporary, INT NewX, INT NewY, INT OpenX, INT OpenY );
	void CloseWindow();
	void UpdateInput( UBOOL Reset );
	void* GetWindow();
	void SetMouseCapture( UBOOL Capture, UBOOL Clip, UBOOL FocusOnly );

	// UWindowsViewport interface.
	LONG ViewportWndProc( UINT Message, UINT wParam, LONG lParam );
	void ToggleFullscreen();
	void EndFullscreen();
	void SetTopness();
	void FindAvailableModes();
	void AcquireDIMouse( UBOOL Capture );
	UBOOL CauseInputEvent( INT iKey, EInputAction Action, FLOAT Delta=0.0 );
	UBOOL JoystickInputEvent( FLOAT Delta, EInputKey Key, FLOAT Scale, UBOOL DeadZone );
	UBOOL ddSetMode( INT Width, INT Height, INT ColorBytes );
	UBOOL diSetupKeyboardMouse();
	void diShutdownKeyboardMouse();
	void TryRenderDevice( const TCHAR* ClassName, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen );
};

//
// A viewport's window.
//
class DLL_EXPORT WWindowsViewportWindow : public WWindow
{
	W_DECLARE_CLASS(WWindowsViewportWindow,WWindow,CLASS_Transient)
	DECLARE_WINDOWCLASS(WWindowsViewportWindow,WWindow,Window)
	class UWindowsViewport* Viewport;
	// FUNCTION: WINDRV 0x11106DD0
	WWindowsViewportWindow()
	{}
	// FUNCTION: WINDRV 0x11106E10
	WWindowsViewportWindow( class UWindowsViewport* InViewport )
	:	Viewport( InViewport )
	{}
	// FUNCTION: WINDRV 0x11104B30
	LONG WndProc( UINT Message, UINT wParam, LONG lParam )
	{
		return Viewport->ViewportWndProc( Message, wParam, lParam );
	}
};

#endif

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
