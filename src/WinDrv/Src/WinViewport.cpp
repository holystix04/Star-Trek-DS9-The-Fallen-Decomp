/*=============================================================================
	WinViewport.cpp: UWindowsViewport, a viewport in a window or full screen.

	Partly adapted from UT 432's XViewport.cpp:
	Copyright 1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "WinDrv.h"

// Windows 98's mouse wheel message.
#define WM_MOUSEWHEEL 0x020A

/*-----------------------------------------------------------------------------
	Class implementation.
-----------------------------------------------------------------------------*/

IMPLEMENT_CLASS(UWindowsViewport);

/*-----------------------------------------------------------------------------
	Init and exit.
-----------------------------------------------------------------------------*/

//
// Make the viewport's window object, and take the desktop's color depth.
//
// FUNCTION: WINDRV 0x111071B0
UWindowsViewport::UWindowsViewport()
:	UViewport()
,	Status( WIN_ViewportOpening )
,	diKeyboard( NULL )
,	diMouse( NULL )
{
	guard(UWindowsViewport::UWindowsViewport);
	Window = new WWindowsViewportWindow( this );

	// The desktop's color depth is the default one.
	HWND hwndDesktop = GetDesktopWindow();
	HDC  hdcDesktop  = GetDC( hwndDesktop );
	switch( GetDeviceCaps( hdcDesktop, BITSPIXEL ) )
	{
		case 8:
			ColorBytes  = 2;
			break;
		case 16:
			ColorBytes  = 2;
			Caps       |= CC_RGB565;
			break;
		case 24:
			ColorBytes  = 4;
			break;
		case 32:
			ColorBytes  = 4;
			break;
		default:
			ColorBytes  = 2;
			Caps       |= CC_RGB565;
			break;
	}
	DesktopColorBytes = ColorBytes;

	// Everything else.
	ReleaseDC( hwndDesktop, hdcDesktop );
	SavedCursor.x = -1;

	StandardCursors[0] = LoadCursorIdX(NULL,IDC_ARROW);
	StandardCursors[1] = LoadCursorIdX(NULL,IDC_SIZEALL);
	StandardCursors[2] = LoadCursorIdX(NULL,IDC_SIZENESW);
	StandardCursors[3] = LoadCursorIdX(NULL,IDC_SIZENS);
	StandardCursors[4] = LoadCursorIdX(NULL,IDC_SIZENWSE);
	StandardCursors[5] = LoadCursorIdX(NULL,IDC_SIZEWE);
	StandardCursors[6] = LoadCursorIdX(NULL,IDC_WAIT);
	unguard;
}

//
// Let go of the input devices and the window.
//
// FUNCTION: WINDRV 0x11107420
void UWindowsViewport::Destroy()
{
	guard(UWindowsViewport::Destroy);
	Super::Destroy();
	diShutdownKeyboardMouse();
	if( BlitFlags & BLIT_Temporary )
		appFree( ScreenPointer );
	Window->MaybeDestroy();
	delete Window;
	Window = NULL;
	unguard;
}

//
// Give the screen back after a critical error.
//
// FUNCTION: WINDRV 0x11107510
void UWindowsViewport::ShutdownAfterError()
{
	if( ddBackBuffer )
	{
		ddBackBuffer->Release();
		ddBackBuffer = NULL;
	}
	if( ddFrontBuffer )
	{
		ddFrontBuffer->Release();
		ddFrontBuffer = NULL;
	}
	if( Window->hWnd )
	{
		DestroyWindow( Window->hWnd );
	}
	Super::ShutdownAfterError();
}

/*-----------------------------------------------------------------------------
	Command line.
-----------------------------------------------------------------------------*/

//
// Run a console command.
//
// FUNCTION: WINDRV 0x11107590
UBOOL UWindowsViewport::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UWindowsViewport::Exec);
	if( UViewport::Exec( Cmd, Ar ) )
	{
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("EndFullscreen")) )
	{
		EndFullscreen();
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("ToggleFullscreen")) )
	{
		ToggleFullscreen();
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetCurrentRes")) )
	{
		Ar.Logf( TEXT("%ix%i"), SizeX, SizeY, (ColorBytes?ColorBytes:2)*8 );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetCurrentColorDepth")) )
	{
		Ar.Logf( TEXT("%i"), (ColorBytes?ColorBytes:2)*8 );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetColorDepths")) )
	{
		Ar.Log( TEXT("16 32") );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetCurrentRenderDevice")) )
	{
		Ar.Log( RenDev->GetClass()->GetPathName() );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SetRenderDevice")) )
	{
		FString Saved = RenDev->GetClass()->GetPathName();
		INT SavedSizeX=SizeX, SavedSizeY=SizeY, SavedColorBytes=ColorBytes, SavedFullscreen=((BlitFlags & BLIT_Fullscreen)!=0);
		TryRenderDevice( Cmd, SizeX, SizeY, ColorBytes, SavedFullscreen );
		if( !RenDev )
		{
			TryRenderDevice( *Saved, SavedSizeX, SavedSizeY, SavedColorBytes, SavedFullscreen );
#line 166
			check(RenDev);
			Ar.Log(TEXT("0"));
		}
		else Ar.Log(TEXT("1"));
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GetRes")) )
	{
		if( BlitFlags & BLIT_DirectDraw )
		{
			// Full screen: DirectDraw's modes.
			FString Result;
			for( INT i=0; i<GetOuterUWindowsClient()->DirectDrawModes[ColorBytes].Num(); i++ )
				Result += FString::Printf( TEXT("%ix%i "), (INT)GetOuterUWindowsClient()->DirectDrawModes[ColorBytes](i).X, (INT)GetOuterUWindowsClient()->DirectDrawModes[ColorBytes](i).Y );
			if( Result.Right(1)==TEXT(" ") )
				Result = Result.LeftChop(1);
			Ar.Log( *Result );
		}
		else if( BlitFlags & BLIT_DibSection )
		{
			// In a window: a fixed list.
			Ar.Log( TEXT("320x240 400x300 512x384 640x480 800x600") );
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SetRes")) )
	{
		INT X=appAtoi(Cmd);
		TCHAR* CmdTemp = (TCHAR*)(appStrchr(Cmd,'x') ? appStrchr(Cmd,'x')+1 : appStrchr(Cmd,'X') ? appStrchr(Cmd,'X')+1 : TEXT(""));
		INT Y=appAtoi(CmdTemp);
		Cmd = CmdTemp;
		CmdTemp = (TCHAR*)(appStrchr(Cmd,'x') ? appStrchr(Cmd,'x')+1 : appStrchr(Cmd,'X') ? appStrchr(Cmd,'X')+1 : TEXT(""));
		INT C=appAtoi(CmdTemp);
		INT NewColorBytes = C ? C/8 : ColorBytes;
		if( X && Y )
		{
			HoldCount++;
			UBOOL Result = RenDev->SetRes( X, Y, NewColorBytes, IsFullscreen() );
			HoldCount--;
			if( !Result )
				EndFullscreen();
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("Preferences")) )
	{
		UWindowsClient* Client = GetOuterUWindowsClient();
		Client->ConfigReturnFullscreen = 0;
		if( BlitFlags & BLIT_Fullscreen )
		{
			EndFullscreen();
			Client->ConfigReturnFullscreen = 1;
		}
		if( !Client->ConfigProperties )
		{
			Client->ConfigProperties = new WConfigProperties( TEXT("Preferences"), LocalizeGeneral("AdvancedOptionsTitle",TEXT("Window")) );
			Client->ConfigProperties->SetNotifyHook( Client );
			Client->ConfigProperties->OpenWindow( Window->hWnd );
			Client->ConfigProperties->ForceRefresh();
		}
		GetOuterUWindowsClient()->ConfigProperties->Show(1);
		SetFocus( *GetOuterUWindowsClient()->ConfigProperties );
		return 1;
	}
	else return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Opening and closing the window.
-----------------------------------------------------------------------------*/

//
// Open the viewport's window and start a rendering device in it.
//
// FUNCTION: WINDRV 0x11107F40
void UWindowsViewport::OpenWindow( DWORD InParentWindow, UBOOL IsTemporary, INT NewX, INT NewY, INT OpenX, INT OpenY )
{
	guard(UWindowsViewport::OpenWindow);
#line 244
	check(Actor);
#line 245
	check(!HoldCount);
	UBOOL DoRepaint=0, DoSetActive=0;
	UWindowsClient* C = GetOuterUWindowsClient();
	if( NewX!=INDEX_NONE )
		NewX = Align( NewX, 2 );

	// Without a parent window, use the launcher's.
	if( !InParentWindow )
		Parse( appCmdLine(), TEXT("HWND="), InParentWindow );

	// Make the frame buffer.
	if( IsTemporary )
	{
		// In memory only.
		BlitFlags     = BLIT_Temporary;
		ColorBytes    = 2;
		SizeX         = NewX;
		SizeY         = NewY;
		ScreenPointer = (BYTE*)appMalloc( 2 * NewX * NewY, TEXT("TemporaryViewportData") );
		Window->hWnd  = NULL;
		debugf( NAME_Log, TEXT("Opened temporary viewport") );
	}
	else
	{
		// The window whose client area has the size asked for.
		FRect rTemp( 100, 100, (NewX!=INDEX_NONE?NewX:C->WindowedViewportX) + 100, (NewY!=INDEX_NONE?NewY:C->WindowedViewportY) + 100 );

		// The window's style.
		DWORD Style;
		if( InParentWindow && (Actor->ShowFlags & SHOW_ChildWindow) )
		{
			Style = WS_VISIBLE | WS_CHILD | WS_CLIPSIBLINGS;
			AdjustWindowRect( rTemp, Style, 0 );
		}
		else
		{
			Style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
			AdjustWindowRect( rTemp, Style, (Actor->ShowFlags & SHOW_Menu) ? TRUE : FALSE );
		}

		// Where it goes and how big it is.
		if( OpenX==-1 )
			OpenX = CW_USEDEFAULT;
		if( OpenY==-1 )
			OpenY = CW_USEDEFAULT;
		INT OpenXL = rTemp.Width();
		INT OpenYL = rTemp.Height();

		// Make the window, or change it.
		if( !Window->hWnd )
		{
			// A new viewport.
			ParentWindow = (HWND)InParentWindow;
			hMenu = (Actor->ShowFlags & SHOW_Menu) ? LoadLocalizedMenu( hInstance, IDMENU_EditorCam, TEXT("IDMENU_EditorCam") ) : NULL;
			if( ParentWindow && (Actor->ShowFlags & SHOW_ChildWindow) )
				DeleteMenu( hMenu, ID_ViewTop, MF_BYCOMMAND );

			// The window itself.
			Window->PerformCreateWindowEx
			(
				WS_EX_APPWINDOW,
				TEXT(""),
				Style,
				OpenX, OpenY,
				OpenXL, OpenYL,
				ParentWindow,
				hMenu,
				hInstance
			);

			// Made as a child, the window becomes a popup with a menu of its own.
			if( ParentWindow && (Actor->ShowFlags & SHOW_ChildWindow) )
			{
				SetWindowLongX( Window->hWnd, GWL_STYLE, WS_VISIBLE | WS_POPUP );
				if( Actor->ShowFlags & SHOW_Menu )
					SetMenu( Window->hWnd, hMenu );
			}
			debugf( NAME_Log, TEXT("Opened viewport") );
			DoSetActive = DoRepaint = 1;

			// Start DirectInput for it.
			if( GetOuterUWindowsClient()->di )
			{
				if( !diSetupKeyboardMouse() )
				{
					diShutdownKeyboardMouse();
					GetOuterUWindowsClient()->diShutdown();
				}
			}
		}
		else
		{
			// An existing viewport takes the new size.
			SetWindowPos( Window->hWnd, NULL, OpenX, OpenY, OpenXL, OpenYL, SWP_NOACTIVATE );
		}

		// Show it.
		ShowWindow( Window->hWnd, SW_SHOWNOACTIVATE );
		FindAvailableModes();
		if( DoRepaint )
			UpdateWindow( Window->hWnd );
	}

	// Make the rendering device.
	if( !RenDev && (BlitFlags & BLIT_Temporary) )
		TryRenderDevice( TEXT("SoftDrv.SoftwareRenderDevice"), NewX, NewY, ColorBytes, 0 );
	if( !RenDev && !GIsEditor && !ParseParam(appCmdLine(),TEXT("nohard")) )
		TryRenderDevice( TEXT("ini:Engine.Engine.GameRenderDevice"), NewX, NewY, INDEX_NONE, C->StartupFullscreen );
	if( !RenDev && !GIsEditor && GetOuterUWindowsClient()->StartupFullscreen )
		TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), NewX, NewY, INDEX_NONE, 1 );
	if( !RenDev )
		TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), NewX, NewY, INDEX_NONE, 0 );
#line 357
	check(RenDev);
	UpdateWindowFrame();
	if( DoRepaint )
		Repaint( 1 );
	if( DoSetActive )
		SetActiveWindow( Window->hWnd );
	unguard;
}

//
// Close the viewport's window, but keep the viewport.
//
// FUNCTION: WINDRV 0x11108520
void UWindowsViewport::CloseWindow()
{
	guard(UWindowsViewport::CloseWindow);
	if( Window->hWnd && Status==WIN_ViewportNormal )
	{
		Status = WIN_ViewportClosing;
		DestroyWindow( Window->hWnd );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Window operations.
-----------------------------------------------------------------------------*/

//
// List the color depths and the modes in the Window menu: the fourth of the
// editor's menu, the third of the player's. (The menu loaded is always the
// editor's, so outside of it this fills the one before.)
//
// FUNCTION: WINDRV 0x11108560
void UWindowsViewport::FindAvailableModes()
{
	guard(UWindowsViewport::FindAvailableModes);

	// Nothing to fill without a window and a menu.
	if( !Window->hWnd )
		return;
	HMENU hMenu = GetMenu(Window->hWnd);
	if( !hMenu )
		return;

	// Empty the menu.
	INT nMenu = GIsEditor ? 3 : 2;
	HMENU hSizes = GetSubMenu( hMenu, nMenu );
#line 404
	check(hSizes);
	while( GetMenuItemCount( hSizes ) )
		if( !DeleteMenu( hSizes, 0, MF_BYPOSITION ) )
			appErrorf( TEXT("DeleteMenu failed: %s"), appGetSystemErrorMessage() );

	// The color depths.
	AppendMenuX( hSizes, MF_STRING, ID_Color16Bit, LocalizeGeneral("Color16") );
	AppendMenuX( hSizes, MF_STRING, ID_Color32Bit, LocalizeGeneral("Color32") );

	// The sizes.
	if( !(Actor->ShowFlags & SHOW_ChildWindow) )
	{
		// In a window.
		AppendMenuX( hSizes, MF_SEPARATOR, 0, NULL );
		AppendMenuX( hSizes, MF_STRING, ID_Win320, TEXT("320x240") );
		AppendMenuX( hSizes, MF_STRING, ID_Win400, TEXT("400x300") );
		AppendMenuX( hSizes, MF_STRING, ID_Win512, TEXT("512x384") );
		AppendMenuX( hSizes, MF_STRING, ID_Win640, TEXT("640x480") );
		AppendMenuX( hSizes, MF_STRING, ID_Win800, TEXT("800x600") );

		// Full screen.
		if( GetOuterUWindowsClient()->DirectDrawModes[ColorBytes].Num() )
		{
			AppendMenuX( hSizes, MF_SEPARATOR, 0, NULL );
			for( INT i=0; i<GetOuterUWindowsClient()->DirectDrawModes[ColorBytes].Num(); i++ )
			{
				TCHAR Text[256];
				appSprintf( Text, TEXT("Fullscreen %ix%i"), (INT)GetOuterUWindowsClient()->DirectDrawModes[ColorBytes](i).X, (INT)GetOuterUWindowsClient()->DirectDrawModes[ColorBytes](i).Y );
				if( !AppendMenuX( hSizes, MF_STRING, ID_DDMode0+i, Text ) )
					appErrorf( TEXT("AppendMenu failed: %s"), appGetSystemErrorMessage() );
			}
		}
		DrawMenuBar( Window->hWnd );
	}
	unguard;
}

//
// Keep the window on top, if the menu says so.
//
// FUNCTION: WINDRV 0x111088B0
void UWindowsViewport::SetTopness()
{
	guard(UWindowsViewport::SetTopness);
	HWND Topness = HWND_NOTOPMOST;
	if( GetMenu(Window->hWnd) && GetMenuState(GetMenu(Window->hWnd),ID_ViewTop,MF_BYCOMMAND)&MF_CHECKED )
		Topness = HWND_TOPMOST;
	SetWindowPos( Window->hWnd, Topness, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW|SWP_NOACTIVATE );
	unguard;
}

//
// Redraw the viewport.
//
// FUNCTION: WINDRV 0x11108930
void UWindowsViewport::Repaint( UBOOL Blit )
{
	guard(UWindowsViewport::Repaint);
	GetOuterUWindowsClient()->Engine->Draw( this, Blit );
	unguard;
}

//
// Whether the viewport is full screen.
//
// FUNCTION: WINDRV 0x111089F0
UBOOL UWindowsViewport::IsFullscreen()
{
	guard(UWindowsViewport::IsFullscreen);
	return (BlitFlags & BLIT_Fullscreen)!=0;
	unguard;
}

//
// Set the cursor: an hourglass during a slow task, else the one of the editor's
// mode.
//
// FUNCTION: WINDRV 0x11108A10
void UWindowsViewport::SetModeCursor()
{
	guard(UWindowsViewport::SetModeCursor);

	// UnrealEd's modes.
	enum EEditorMode
	{
		// The viewport's.
		EM_None				= 0,
		EM_ViewportMove		= 1,
		EM_ViewportZoom		= 2,

		// The brush's.
		EM_BrushRotate		= 5,
		EM_BrushSheer		= 6,
		EM_BrushScale		= 7,
		EM_BrushStretch		= 8,

		// The textures'.
		EM_TexturePan		= 11,
		EM_TextureRotate	= 13,
		EM_TextureScale		= 14,

		// More, as they were added.
		EM_BrushSnap		= 18,
		EM_TexView			= 19,
		EM_TexBrowser		= 20,
		EM_MeshView			= 21,
	};
	if( GIsSlowTask )
	{
		SetCursor( LoadCursorIdX(NULL,IDC_WAIT) );
		return;
	}
	HCURSOR hCursor;
	switch( GetOuterUWindowsClient()->Engine->edcamMode(this) )
	{
		case EM_ViewportZoom:	hCursor = LoadCursorIdX(hInstance,IDCURSOR_CameraZoom); break;
		case EM_BrushRotate:	hCursor = LoadCursorIdX(hInstance,IDCURSOR_BrushRot); break;
		case EM_BrushSheer:		hCursor = LoadCursorIdX(hInstance,IDCURSOR_BrushSheer); break;
		case EM_BrushScale:		hCursor = LoadCursorIdX(hInstance,IDCURSOR_BrushScale); break;
		case EM_BrushStretch:	hCursor = LoadCursorIdX(hInstance,IDCURSOR_BrushStretch); break;
		case EM_BrushSnap:		hCursor = LoadCursorIdX(hInstance,IDCURSOR_BrushSnap); break;
		case EM_TexturePan:		hCursor = LoadCursorIdX(hInstance,IDCURSOR_TexPan); break;
		case EM_TextureRotate:	hCursor = LoadCursorIdX(hInstance,IDCURSOR_TexRot); break;
		case EM_TextureScale:	hCursor = LoadCursorIdX(hInstance,IDCURSOR_TexScale); break;
		case EM_None: 			hCursor = LoadCursorIdX(NULL,IDC_CROSS); break;
		case EM_ViewportMove: 	hCursor = LoadCursorIdX(NULL,IDC_CROSS); break;
		case EM_TexView:		hCursor = LoadCursorIdX(NULL,IDC_ARROW); break;
		case EM_TexBrowser:		hCursor = LoadCursorIdX(NULL,IDC_ARROW); break;
		case EM_MeshView:		hCursor = LoadCursorIdX(NULL,IDC_CROSS); break;
		default: 				hCursor = LoadCursorIdX(NULL,IDC_ARROW); break;
	}
#line 524
	check(hCursor);
	SetCursor( hCursor );
	unguard;
}

//
// Bring the window's caption and menu up to date.
//
// FUNCTION: WINDRV 0x11108C20
void UWindowsViewport::UpdateWindowFrame()
{
	guard(UWindowsViewport::UpdateWindowFrame);

	// Only for a window.
	if( HoldCount || !Window->hWnd || (BlitFlags&BLIT_Fullscreen) || (BlitFlags&BLIT_Temporary) )
		return;

	// The caption.
	TCHAR WindowName[80];
	if( !GIsEditor || (Actor->ShowFlags&SHOW_PlayerCtrl) )
	{
		appSprintf( WindowName, LocalizeGeneral("Product",appPackage()) );
	}
	else switch( Actor->RendMap )
	{
		case REN_Wire:		appStrcpy(WindowName,LocalizeGeneral("ViewPersp")); break;
		case REN_OrthXY:	appStrcpy(WindowName,LocalizeGeneral("ViewXY"   )); break;
		case REN_OrthXZ:	appStrcpy(WindowName,LocalizeGeneral("ViewXZ"   )); break;
		case REN_OrthYZ:	appStrcpy(WindowName,LocalizeGeneral("ViewYZ"   )); break;
		default:			appStrcpy(WindowName,LocalizeGeneral("ViewOther")); break;
	}
	Window->SetText( WindowName );

	// The menu.
	if( (Actor->ShowFlags & SHOW_Menu) && !(BlitFlags & BLIT_Fullscreen) )
	{
		if( !hMenu )
			hMenu = LoadLocalizedMenu( hInstance, IDMENU_EditorCam, TEXT("IDMENU_EditorCam") );
		UBOOL MustUpdate = !GetMenu(Window->hWnd);
		SetMenu( Window->hWnd, hMenu );
		if( MustUpdate )
			FindAvailableModes();
	}
	else SetMenu( Window->hWnd, NULL );

	// What is on.
	CheckMenuItem( hMenu, ID_MapPlainTex, (Actor->RendMap==REN_PlainTex ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapDynLight, (Actor->RendMap==REN_DynLight ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapWire,     (Actor->RendMap==REN_Wire     ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapOverhead, (Actor->RendMap==REN_OrthXY   ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapXZ,       (Actor->RendMap==REN_OrthXZ   ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapYZ,       (Actor->RendMap==REN_OrthYZ   ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapPolys,    (Actor->RendMap==REN_Polys    ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapPolyCuts, (Actor->RendMap==REN_PolyCuts ? MF_CHECKED : MF_UNCHECKED) );
	CheckMenuItem( hMenu, ID_MapZones,    (Actor->RendMap==REN_Zones    ? MF_CHECKED : MF_UNCHECKED) );

	// What is shown.
	CheckMenuItem( hMenu, ID_ShowBrush,         (Actor->ShowFlags&SHOW_Brush        ) ? MF_CHECKED : MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ShowBackdrop,      (Actor->ShowFlags&SHOW_Backdrop     ) ? MF_CHECKED : MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ShowCoords,        (Actor->ShowFlags&SHOW_Coords       ) ? MF_CHECKED : MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ShowMovingBrushes, (Actor->ShowFlags&SHOW_MovingBrushes) ? MF_CHECKED : MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ShowPaths,         (Actor->ShowFlags&SHOW_Paths        ) ? MF_CHECKED : MF_UNCHECKED );

	// How actors are shown.
	CheckMenuItem( hMenu, ID_ActorsIcons, MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ActorsRadii, MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ActorsShow,  MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_ActorsHide,  MF_UNCHECKED );
	DWORD ShowFilter = Actor->ShowFlags & (SHOW_Actors | SHOW_ActorIcons | SHOW_ActorRadii);
	if     ( ShowFilter==(SHOW_Actors | SHOW_ActorIcons) ) CheckMenuItem( hMenu, ID_ActorsIcons, MF_CHECKED );
	else if( ShowFilter==(SHOW_Actors | SHOW_ActorRadii) ) CheckMenuItem( hMenu, ID_ActorsRadii, MF_CHECKED );
	else if( ShowFilter==(SHOW_Actors                  ) ) CheckMenuItem( hMenu, ID_ActorsShow,  MF_CHECKED );
	else                                                   CheckMenuItem( hMenu, ID_ActorsHide,  MF_CHECKED );

	// The color depth.
	CheckMenuItem( hMenu, ID_Color16Bit, ColorBytes==2 ? MF_CHECKED : MF_UNCHECKED );
	CheckMenuItem( hMenu, ID_Color32Bit, ColorBytes==4 ? MF_CHECKED : MF_UNCHECKED );

	// The parent may show it too.
	if( ParentWindow )
		SendMessageX( ParentWindow, WM_CHAR, 0, 0 );
	unguard;
}

//
// The viewport's window handle.
//
// FUNCTION: WINDRV 0x11109290
void* UWindowsViewport::GetWindow()
{
	guard(UWindowsViewport::GetWindow);
	return Window->hWnd;
	unguard;
}

/*-----------------------------------------------------------------------------
	Input.
-----------------------------------------------------------------------------*/

//
// Send an input event to the engine.
//
// FUNCTION: WINDRV 0x111092B0
UBOOL UWindowsViewport::CauseInputEvent( INT iKey, EInputAction Action, FLOAT Delta )
{
	guard(UWindowsViewport::CauseInputEvent);

	// Some keyboards have keys beyond IK_MAX.
	if( iKey>=0 && iKey<IK_MAX )
		return GetOuterUWindowsClient()->Engine->InputEvent( this, (EInputKey)iKey, Action, Delta );
	else
		return 0;
	unguard;
}

//
// Capture the mouse, which hides the cursor, or give it back at the place
// it was captured at.
//
// FUNCTION: WINDRV 0x11109390
void UWindowsViewport::SetMouseCapture( UBOOL Capture, UBOOL Clip, UBOOL OnlyFocus )
{
	guard(UWindowsViewport::SetMouseCapture);
	bWindowsMouseAvailable = !Capture;

	// The window may have to have the focus.
	if( OnlyFocus )
		if( Window->hWnd != GetFocus() )
			return;

	// A captured mouse must stay in the window, or the focus goes.
	Clip |= Capture;

	// The window's client area on the screen.
	RECT TempRect;
	::GetClientRect( Window->hWnd, &TempRect );
	MapWindowPoints( Window->hWnd, NULL, (POINT*)&TempRect, 2 );

	if( Capture )
	{
		if( diMouse )
		{
			// Through DirectInput.
			SetForegroundWindow( Window->hWnd );
			ShowCursor( FALSE );
			AcquireDIMouse( 1 );
		}
		else
		{
			if( SavedCursor.x == -1 )
			{
				// Keep the cursor in the middle of the window.
				SetForegroundWindow( Window->hWnd );
				::GetCursorPos( &SavedCursor );
				SetCursorPos( (TempRect.left+TempRect.right)/2, (TempRect.top+TempRect.bottom)/2 );

				// Capture it.
				SetCapture( Window->hWnd );
				SystemParametersInfoX( SPI_SETMOUSE, 0, GetOuterUWindowsClient()->CaptureMouseInfo, 0 );
				ShowCursor( FALSE );
			}
		}
	}
	else
	{
		if( diMouse )
		{
			// Through DirectInput.
			AcquireDIMouse( 0 );
			while( ShowCursor(TRUE)<0 );
		}
		else
		{
			// Let go of it.
			if( !(BlitFlags & BLIT_Fullscreen) )
			{
				SetCapture( NULL );
				SystemParametersInfoX( SPI_SETMOUSE, 0, GetOuterUWindowsClient()->NormalMouseInfo, 0 );
			}

			// Put it back.
			if( SavedCursor.x != -1 )
			{
				SetCursorPos( SavedCursor.x, SavedCursor.y );
				SavedCursor.x = -1;
				while( ShowCursor(TRUE)<0 );
			}
		}
	}

	// Clip the cursor, or not.
	ClipCursor( Clip ? &TempRect : NULL );
	unguard;
}

//
// Send a joystick axis to the engine.
//
// FUNCTION: WINDRV 0x11109650
UBOOL UWindowsViewport::JoystickInputEvent( FLOAT Delta, EInputKey Key, FLOAT Scale, UBOOL DeadZone )
{
	guard(UWindowsViewport::JoystickInputEvent);
	Delta = (Delta-32768.0)/32768.0;
	if( DeadZone )
	{
		if( Delta > 0.2 )
			Delta = (Delta - 0.2) / 0.8;
		else if( Delta < -0.2 )
			Delta = (Delta + 0.2) / 0.8;
		else
			Delta = 0.0;
	}
	return CauseInputEvent( Key, IST_Axis, Scale * Delta );
	unguard;
}

//
// Read the joystick, the mouse and the keys.
//
// FUNCTION: WINDRV 0x11109770
void UWindowsViewport::UpdateInput( UBOOL Reset )
{
	guard(UWindowsViewport::UpdateInput);
	BYTE Processed[256];
	appMemset( Processed, 0, 256 );

	// Joystick.
	UWindowsClient* Client = GetOuterUWindowsClient();
	if( Client->JoyCaps.wNumButtons )
	{
		JOYINFOEX JoyInfo;
		appMemzero( &JoyInfo, sizeof(JoyInfo) );
		JoyInfo.dwSize  = sizeof(JoyInfo);
		JoyInfo.dwFlags = JOY_RETURNBUTTONS | JOY_RETURNCENTERED | JOY_RETURNPOV | JOY_RETURNR | JOY_RETURNU | JOY_RETURNV | JOY_RETURNX | JOY_RETURNY | JOY_RETURNZ;
		MMRESULT Result = joyGetPosEx( JOYSTICKID1, &JoyInfo );
		if( Result==JOYERR_NOERROR )
		{
			// Buttons.
			INT Index=0;
			for( Index=0; Index<16; Index++, JoyInfo.dwButtons/=2 )
			{
				if( !Input->KeyDown(IK_Joy1+Index) && (JoyInfo.dwButtons & 1) )
					CauseInputEvent( IK_Joy1+Index, IST_Press );
				else if( Input->KeyDown(IK_Joy1+Index) && !(JoyInfo.dwButtons & 1) )
					CauseInputEvent( IK_Joy1+Index, IST_Release );
			}

			// Axes.
			JoystickInputEvent( JoyInfo.dwXpos, IK_JoyX, Client->ScaleXYZ, Client->DeadZoneXYZ );
			JoystickInputEvent( JoyInfo.dwYpos, IK_JoyY, Client->ScaleXYZ * (Client->InvertVertical ? 1.0 : -1.0), Client->DeadZoneXYZ );
			if( Client->JoyCaps.wCaps & JOYCAPS_HASZ )
				JoystickInputEvent( JoyInfo.dwZpos, IK_JoyZ, Client->ScaleXYZ, Client->DeadZoneXYZ );
			if( Client->JoyCaps.wCaps & JOYCAPS_HASR )
				JoystickInputEvent( JoyInfo.dwRpos, IK_JoyR, Client->ScaleRUV, Client->DeadZoneRUV );
			if( Client->JoyCaps.wCaps & JOYCAPS_HASU )
				JoystickInputEvent( JoyInfo.dwUpos, IK_JoyU, Client->ScaleRUV, Client->DeadZoneRUV );
			if( Client->JoyCaps.wCaps & JOYCAPS_HASV )
				JoystickInputEvent( JoyInfo.dwVpos, IK_JoyV, Client->ScaleRUV * (Client->InvertVertical ? 1.0 : -1.0), Client->DeadZoneRUV );

			// Hat.
			if( Client->JoyCaps.wCaps & (JOYCAPS_POV4DIR|JOYCAPS_POVCTS) )
			{
				if( JoyInfo.dwPOV==JOY_POVFORWARD )
				{
					if( !Input->KeyDown(IK_JoyPovUp) )
						CauseInputEvent( IK_JoyPovUp, IST_Press );
					Processed[IK_JoyPovUp] = 1;
				}
				else if( JoyInfo.dwPOV==JOY_POVBACKWARD )
				{
					if( !Input->KeyDown(IK_JoyPovDown) )
						CauseInputEvent( IK_JoyPovDown, IST_Press );
					Processed[IK_JoyPovDown] = 1;
				}
				else if( JoyInfo.dwPOV==JOY_POVLEFT )
				{
					if( !Input->KeyDown(IK_JoyPovLeft) )
						CauseInputEvent( IK_JoyPovLeft, IST_Press );
					Processed[IK_JoyPovLeft] = 1;
				}
				else if( JoyInfo.dwPOV==JOY_POVRIGHT )
				{
					if( !Input->KeyDown(IK_JoyPovRight) )
						CauseInputEvent( IK_JoyPovRight, IST_Press );
					Processed[IK_JoyPovRight] = 1;
				}
			}
		}
	}

	// DirectInput's mouse.
	if( diMouse && AcquiredDIMouse )
	{
		HRESULT Result;
		INT DX, DY, DZ, LDown, RDown, MDown;
		Result = diMouse->GetDeviceState( sizeof(diMouseState), &diMouseState );
		if( Result==DIERR_INPUTLOST )
		{
			AcquireDIMouse( 1 );
			Result = diMouse->GetDeviceState( sizeof(diMouseState), &diMouseState );
		}
		if( Result!=DI_OK )
			debugf( NAME_Init, TEXT("GetDeviceState Failed: %s"), diError(Result) );

		// How far it moved.
		DX = diMouseState.lX - diOldMouseX;
		DY = diMouseState.lY - diOldMouseY;
		DZ = diMouseState.lZ - diOldMouseZ;
		diOldMouseX = diMouseState.lX;
		diOldMouseY = diMouseState.lY;
		diOldMouseZ = diMouseState.lZ;
		if( DX ) CauseInputEvent( IK_MouseX, IST_Axis, +DX );
		if( DY ) CauseInputEvent( IK_MouseY, IST_Axis, -DY );

		// The wheel.
		if( DZ<0 )
		{
			CauseInputEvent( IK_MouseWheelDown, IST_Press );
			CauseInputEvent( IK_MouseWheelDown, IST_Release );
		}
		else if( DZ>0 )
		{
			CauseInputEvent( IK_MouseWheelUp, IST_Press );
			CauseInputEvent( IK_MouseWheelUp, IST_Release );
		}

		// The buttons, from the buffer.
		DWORD dwItems = 100;
		Result = diMouse->GetDeviceData( sizeof(DIDEVICEOBJECTDATA), diMouseBuffer, &dwItems, 0 );
		LDown = diLMouseDown;
		RDown = diRMouseDown;
		MDown = diMMouseDown;
		for( INT i=0; i<(INT)dwItems; i++ )
		{
			if( diMouseBuffer[i].dwOfs==DIMOFS_BUTTON0 )
				LDown = diMouseBuffer[i].dwData & 0x80;
			if( diMouseBuffer[i].dwOfs==DIMOFS_BUTTON1 )
				RDown = diMouseBuffer[i].dwData & 0x80;
			if( diMouseBuffer[i].dwOfs==DIMOFS_BUTTON2 )
				MDown = diMouseBuffer[i].dwData & 0x80;
			if( LDown && !diLMouseDown )
			{
				CauseInputEvent( IK_LeftMouse, IST_Press );
				diLMouseDown = LDown;
			}
			else if( !LDown && diLMouseDown )
			{
				CauseInputEvent( IK_LeftMouse, IST_Release );
				diLMouseDown = LDown;
			}
			if( RDown && !diRMouseDown )
			{
				CauseInputEvent( IK_RightMouse, IST_Press );
				diRMouseDown = RDown;
			}
			else if( !RDown && diRMouseDown )
			{
				CauseInputEvent( IK_RightMouse, IST_Release );
				diRMouseDown = RDown;
			}
			if( MDown && !diMMouseDown )
			{
				CauseInputEvent( IK_MiddleMouse, IST_Press );
				diMMouseDown = MDown;
			}
			else if( !MDown && diMMouseDown )
			{
				CauseInputEvent( IK_MiddleMouse, IST_Release );
				diMMouseDown = MDown;
			}
		}
		Processed[IK_LeftMouse] = 1;
		Processed[IK_RightMouse] = 1;
		Processed[IK_MiddleMouse] = 1;
	}

	// Keys.
	Reset = Reset && GetFocus()==Window->hWnd;
	for( INT i=0; i<256; i++ )
	{
		if( !Processed[i] )
		{
			if( !Input->KeyDown(i) )
			{
				if( Reset && (GetKeyState(i) & 0x8000) )
					CauseInputEvent( i, IST_Press );
			}
			else
			{
				if( !(GetKeyState(i) & 0x8000) )
					CauseInputEvent( i, IST_Release );
			}
		}
	}
	unguard;
}

//
// Take or give up DirectInput's mouse.
//
// FUNCTION: WINDRV 0x11109FC0
void UWindowsViewport::AcquireDIMouse( UBOOL Capture )
{
	AcquiredDIMouse = Capture;
	if( Capture )
		diMouse->Acquire();
	else
		diMouse->Unacquire();
}

/*-----------------------------------------------------------------------------
	The window's messages.
-----------------------------------------------------------------------------*/

//
// Handle a message of the viewport's window.
//
// FUNCTION: WINDRV 0x1110A000
LONG UWindowsViewport::ViewportWndProc( UINT iMessage, UINT wParam, LONG lParam )
{
	guard(UWindowsViewport::ViewportWndProc);
	UWindowsClient* Client = GetOuterUWindowsClient();
	if( HoldCount || Client->Viewports.FindItemIndex(this)==INDEX_NONE || !Actor )
		return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );

	// Clicks in progress.
	// GLOBAL: WINDRV 0x1111C28C
	static UBOOL MovedSinceLeftClick=0;
	// GLOBAL: WINDRV 0x1111C290
	static UBOOL MovedSinceRightClick=0;
	// GLOBAL: WINDRV 0x1111C294
	static UBOOL MovedSinceMiddleClick=0;
	// GLOBAL: WINDRV 0x1111C298
	static DWORD StartTimeLeftClick=0;
	// GLOBAL: WINDRV 0x1111C29C
	static DWORD StartTimeRightClick=0;
	// GLOBAL: WINDRV 0x1111C2A0
	static DWORD StartTimeMiddleClick=0;

	// The wheel of an IntelliMouse without system support.
	if( iMessage==WindowMessageMouseWheel )
	{
		iMessage = WM_MOUSEWHEEL;
		wParam   = MAKEWPARAM(0,wParam);
	}
	switch( iMessage )
	{
		case WM_CREATE:
		{
			guard(WM_CREATE);

			// Open, and current.
			Status = WIN_ViewportNormal;
			GetOuterUClient()->MakeCurrent( this );
			return 0;
			unguard;
		}
		case WM_HOTKEY:
		{
			return 0;
		}
		case WM_DESTROY:
		{
			guard(WM_DESTROY);

			// Give the screen back.
			if( BlitFlags & BLIT_Fullscreen )
				EndFullscreen();

			// The frame buffer goes.
			if( hBitmap )
				DeleteObject( hBitmap );

			// The launcher gets the focus.
			DWORD ParentWindow=0;
			Parse( appCmdLine(), TEXT("HWND="), ParentWindow );
			if( ParentWindow )
			{
				::SetParent( Window->hWnd, NULL );
				SetFocus( (HWND)ParentWindow );
			}

			// Let go of the mouse.
			SetDrag( 0 );
			if( Status==WIN_ViewportNormal )
			{
				// The user closed the window, so the viewport goes too, once.
				Status = WIN_ViewportClosing;
				delete this;
			}
			debugf( NAME_Log, TEXT("Closed viewport") );
			return 0;
			unguard;
		}
		case WM_PAINT:
		{
			guard(WM_PAINT);
			if( BlitFlags & (BLIT_Fullscreen|BLIT_Direct3D|BLIT_HardwarePaint) )
			{
				if( BlitFlags & BLIT_HardwarePaint )
					Repaint( 1 );
				ValidateRect( Window->hWnd, NULL );
				return 0;
			}
			else if( IsWindowVisible(Window->hWnd) && SizeX && SizeY && hBitmap )
			{
				PAINTSTRUCT ps;
				BeginPaint( Window->hWnd, &ps );
				HDC hDC = GetDC( Window->hWnd );
				if( hDC == NULL )
					appErrorf( TEXT("GetDC failed: %s"), appGetSystemErrorMessage() );
				if( SelectObject( Client->hMemScreenDC, hBitmap ) == NULL )
					appErrorf( TEXT("SelectObject failed: %s"), appGetSystemErrorMessage() );
				if( BitBlt( hDC, 0, 0, SizeX, SizeY, Client->hMemScreenDC, 0, 0, SRCCOPY ) == NULL )
					appErrorf( TEXT("BitBlt failed: %s"), appGetSystemErrorMessage() );
				if( ReleaseDC( Window->hWnd, hDC ) == NULL )
					appErrorf( TEXT("ReleaseDC failed: %s"), appGetSystemErrorMessage() );
				EndPaint( Window->hWnd, &ps );
				return 0;
			}
			else return 1;
			unguard;
		}
		case WM_COMMAND:
		{
			guard(WM_COMMAND);
			switch( wParam )
			{
				case ID_MapDynLight:
				{
					Actor->RendMap=REN_DynLight;
					break;
				}
				case ID_MapPlainTex:
				{
					Actor->RendMap=REN_PlainTex;
					break;
				}
				case ID_MapWire:
				{
					Actor->RendMap=REN_Wire;
					break;
				}
				case ID_MapOverhead:
				{
					Actor->RendMap=REN_OrthXY;
					break;
				}
				case ID_MapXZ:
				{
					Actor->RendMap=REN_OrthXZ;
					break;
				}
				case ID_MapYZ:
				{
					Actor->RendMap=REN_OrthYZ;
					break;
				}
				case ID_MapPolys:
				{
					Actor->RendMap=REN_Polys;
					break;
				}
				case ID_MapPolyCuts:
				{
					Actor->RendMap=REN_PolyCuts;
					break;
				}
				case ID_MapZones:
				{
					Actor->RendMap=REN_Zones;
					break;
				}
				case ID_Win320:
				{
					RenDev->SetRes( 320, 240, ColorBytes, 0 );
					break;
				}
				case ID_Win400:
				{
					RenDev->SetRes( 400, 300, ColorBytes, 0 );
					break;
				}
				case ID_Win512:
				{
					RenDev->SetRes( 512, 384, ColorBytes, 0 );
					break;
				}
				case ID_Win640:
				{
					RenDev->SetRes( 640, 480, ColorBytes, 0 );
					break;
				}
				case ID_Win800:
				{
					RenDev->SetRes( 800, 600, ColorBytes, 0 );
					break;
				}
				case ID_Color16Bit:
				{
					RenDev->SetRes( SizeX, SizeY, 2, 0 );
					Repaint( 1 );
					FindAvailableModes();
					break;
				}
				case ID_Color32Bit:
				{
					RenDev->SetRes( SizeX, SizeY, 4, 0 );
					Repaint( 1 );
					FindAvailableModes();
					break;
				}
				case ID_ShowBackdrop:
				{
					Actor->ShowFlags ^= SHOW_Backdrop;
					break;
				}
				case ID_ActorsShow:
				{
					Actor->ShowFlags &= ~(SHOW_Actors | SHOW_ActorIcons | SHOW_ActorRadii);
					Actor->ShowFlags |= SHOW_Actors;
					break;
				}
				case ID_ActorsIcons:
				{
					Actor->ShowFlags &= ~(SHOW_Actors | SHOW_ActorIcons | SHOW_ActorRadii);
					Actor->ShowFlags |= SHOW_Actors | SHOW_ActorIcons;
					break;
				}
				case ID_ActorsRadii:
				{
					Actor->ShowFlags &= ~(SHOW_Actors | SHOW_ActorIcons | SHOW_ActorRadii);
					Actor->ShowFlags |= SHOW_Actors | SHOW_ActorRadii;
					break;
				}
				case ID_ActorsHide:
				{
					Actor->ShowFlags &= ~(SHOW_Actors | SHOW_ActorIcons | SHOW_ActorRadii);
					break;
				}
				case ID_ShowPaths:
				{
					Actor->ShowFlags ^= SHOW_Paths;
					break;
				}
				case ID_ShowCoords:
				{
					Actor->ShowFlags ^= SHOW_Coords;
					break;
				}
				case ID_ShowBrush:
				{
					Actor->ShowFlags ^= SHOW_Brush;
					break;
				}
				case ID_ShowMovingBrushes:
				{
					Actor->ShowFlags ^= SHOW_MovingBrushes;
					break;
				}
				case ID_ViewLog:
				{
					Exec( TEXT("SHOWLOG"), *this );
					break;
				}
				case ID_FileExit:
				{
					DestroyWindow( Window->hWnd );
					return 0;
				}
				case ID_ViewTop:
				{
					ToggleMenuItem(GetMenu(Window->hWnd),ID_ViewTop);
					SetTopness();
					break;
				}
				case ID_ViewAdvanced:
				{
					Exec( TEXT("Preferences"), *GLog );
					break;
				}
				default:
				{
					if( wParam>=ID_DDMode0 && wParam<=ID_DDMode9 )
						ResizeViewport( BLIT_Fullscreen|BLIT_DirectDraw, Client->DirectDrawModes[ColorBytes](wParam-ID_DDMode0).X, Client->DirectDrawModes[ColorBytes](wParam-ID_DDMode0).Y );
					break;
				}
			}
			Repaint( 1 );
			UpdateWindowFrame();
			return 0;
			unguard;
		}
		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
		{
			guard(WM_KEYDOWN);
			EInputKey Key = (EInputKey)wParam;

			// Alt-Enter, or a key for the engine.
			if( Key==IK_Enter && (GetKeyState(VK_MENU)&0x8000) )
			{
				ToggleFullscreen();
			}
			else if( CauseInputEvent( Key, IST_Press ) )
			{
				// Nothing else would redraw the viewport.
				if( !IsRealtime() )
					Repaint( 1 );
			}

			// UnrealEd gets the key too.
			if( ParentWindow && GIsEditor )
			{
				if( Key==IK_F1 )
					PostMessageX( ParentWindow, iMessage, IK_F2, lParam );
				else if( Key!=IK_Tab && Key!=IK_Enter && Key!=IK_Alt )
					PostMessageX( ParentWindow, iMessage, wParam, lParam );
			}
			if( GIsEditor )
				SetModeCursor();
			return 0;
			unguard;
		}
		case WM_KEYUP:
		case WM_SYSKEYUP:
		{
			guard(WM_KEYUP);
			EInputKey Key = (EInputKey)wParam;

			// For the engine.
			if( CauseInputEvent( Key, IST_Release ) )
			{
				// Nothing else would redraw the viewport.
				if( !IsRealtime() )
					Repaint( 1 );
			}

			// UnrealEd gets the key too.
			if( ParentWindow && GIsEditor )
			{
				if( Key==IK_F1 )
					PostMessageX( ParentWindow, iMessage, IK_F2, lParam );
				else if( Key!=IK_Tab && Key!=IK_Enter && Key!=IK_Alt )
					PostMessageX( ParentWindow, iMessage, wParam, lParam );
			}
			if( GIsEditor )
				SetModeCursor();
			return 0;
			unguard;
		}
		case WM_SYSCHAR:
		case WM_CHAR:
		{
			guard(WM_CHAR);
			EInputKey Key = (EInputKey)wParam;
			if( Key!=IK_Enter && Client->Engine->Key( this, Key ) )
			{
				// Nothing else would redraw the viewport.
				if( !IsRealtime() )
					Repaint( 1 );
				if( GIsEditor )
					SetModeCursor();
			}
			else if( iMessage==WM_SYSCHAR )
			{
				// Windows may want it.
				return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			}
			return 0;
			unguard;
		}
		case WM_ERASEBKGND:
		{
			// The viewport draws everything itself.
			return 0;
		}
		case WM_SETCURSOR:
		{
			guard(WM_SETCURSOR);
			if( (LOWORD(lParam)==1) || GIsSlowTask )
			{
				// 1 is HTCLIENT. The editor chooses the cursor here.
				if( GIsEditor )
					SetModeCursor();
				return 0;
			}
			else
			{
				// On the window's frame.
				return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			}
			unguard;
		}
		case WM_LBUTTONDBLCLK:
		{
			if( SizeX && SizeY && !(BlitFlags&BLIT_Fullscreen) )
			{
				Client->Engine->Click( this, MOUSE_LeftDouble, LOWORD(lParam), HIWORD(lParam) );
				if( !IsRealtime() )
					Repaint( 1 );
			}
			return 0;
		}
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
		case WM_MBUTTONDOWN:
		{
			guard(WM_BUTTONDOWN);
			if( Client->InMenuLoop )
				return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			if( iMessage==WM_LBUTTONDOWN )
			{
				MovedSinceLeftClick = 0;
				StartTimeLeftClick = GetMessageTime();
				CauseInputEvent( IK_LeftMouse, IST_Press );
			}
			else if( iMessage==WM_RBUTTONDOWN )
			{
				MovedSinceRightClick = 0;
				StartTimeRightClick = GetMessageTime();
				CauseInputEvent( IK_RightMouse, IST_Press );
			}
			else if( iMessage==WM_MBUTTONDOWN )
			{
				MovedSinceMiddleClick = 0;
				StartTimeMiddleClick = GetMessageTime();
				CauseInputEvent( IK_MiddleMouse, IST_Press );
			}
			SetDrag( 1 );
			return 0;
			unguard;
		}
		case WM_MOUSEACTIVATE:
		{
			// The click that activates the window counts as a click too.
			return MA_ACTIVATE;
		}
		case WM_ACTIVATE:
		{
			guard(WM_ACTIVATE);

			// A window that isn't active has no mouse.
			if( wParam==0 )
				SetDrag( 0 );
			return 0;
			unguard;
		}
		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
		case WM_MBUTTONUP:
		{
			guard(WM_BUTTONUP);
			if( Client->InMenuLoop )
				return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );

			// Where it was clicked.
			POINT TempPoint={0,0};
			::ClientToScreen( Window->hWnd, &TempPoint );
			INT MouseX = SavedCursor.x!=-1 ? SavedCursor.x-TempPoint.x : LOWORD(lParam);
			INT MouseY = SavedCursor.x!=-1 ? SavedCursor.y-TempPoint.y : HIWORD(lParam);

			// For how long (nothing uses it), and which button.
			INT DeltaTime, Button;
			EInputKey iKey;
			if( iMessage==WM_LBUTTONUP )
			{
				DeltaTime = GetMessageTime() - StartTimeLeftClick;
				iKey      = IK_LeftMouse;
				Button    = MOUSE_Left;
			}
			else if( iMessage==WM_MBUTTONUP )
			{
				DeltaTime = GetMessageTime() - StartTimeMiddleClick;
				iKey      = IK_MiddleMouse;
				Button    = MOUSE_Middle;
			}
			else
			{
				DeltaTime = GetMessageTime() - StartTimeRightClick;
				iKey      = IK_RightMouse;
				Button    = MOUSE_Right;
			}

			// For the engine.
			CauseInputEvent( iKey, IST_Release );

			// The last button lets go of the mouse.
			if
			(	!Input->KeyDown(IK_LeftMouse)
			&&	!Input->KeyDown(IK_MiddleMouse)
			&&	!Input->KeyDown(IK_RightMouse)
			&&	!(BlitFlags & BLIT_Fullscreen) )
				SetDrag( 0 );

			// A click, unless the mouse moved meanwhile.
			if
			(	!(BlitFlags & BLIT_Fullscreen)
			&&	SizeX && SizeY
			&&	!(MovedSinceLeftClick || MovedSinceRightClick || MovedSinceMiddleClick) )
			{
				Client->Engine->Click( this, Button, MouseX, MouseY );
				if( !IsRealtime() )
					Repaint( 1 );
			}
			if		( iMessage==WM_LBUTTONUP ) MovedSinceLeftClick   = 0;
			else if	( iMessage==WM_RBUTTONUP ) MovedSinceRightClick  = 0;
			else if	( iMessage==WM_MBUTTONUP ) MovedSinceMiddleClick = 0;
			return 0;
			unguard;
		}
		case WM_ENTERMENULOOP:
		{
			guard(WM_ENTERMENULOOP);
			Client->InMenuLoop = 1;
			SetDrag( 0 );
			UpdateWindowFrame();
			return 0;
			unguard;
		}
		case WM_EXITMENULOOP:
		{
			guard(WM_EXITMENULOOP);
			Client->InMenuLoop = 0;
			return 0;
			unguard;
		}
		case WM_CANCELMODE:
		{
			guard(WM_CANCELMODE);
			SetDrag( 0 );
			return 0;
			unguard;
		}
		case WM_MOUSEWHEEL:
		{
			guard(WM_MOUSEWHEEL);
			SWORD zDelta = HIWORD(wParam);
			if( zDelta )
			{
				CauseInputEvent( IK_MouseW, IST_Axis, zDelta );
				if( zDelta < 0 )
				{
					CauseInputEvent( IK_MouseWheelDown, IST_Press );
					CauseInputEvent( IK_MouseWheelDown, IST_Release );
				}
				else if( zDelta > 0 )
				{
					CauseInputEvent( IK_MouseWheelUp, IST_Press );
					CauseInputEvent( IK_MouseWheelUp, IST_Release );
				}
			}
			return 0;
			unguard;
		}
		case WM_MOUSEMOVE:
		{
			guard(WM_MOUSEMOVE);

			// DirectInput reads the mouse itself.
			if( diMouse && AcquiredDIMouse )
				return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			if( Client->InMenuLoop )
				break;

			// The client area, and the buttons.
			RECT TempRect;
			::GetClientRect( Window->hWnd, &TempRect );
			WORD Buttons = wParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON);

			// Not captured: only where the cursor is.
			if( !(BlitFlags & BLIT_Fullscreen) && SavedCursor.x==-1 )
			{
				POINTS Point = MAKEPOINTS(lParam);
				DWORD ViewportButtonFlags = 0;
				if( Buttons & MK_LBUTTON     ) ViewportButtonFlags |= MOUSE_Left;
				if( Buttons & MK_RBUTTON     ) ViewportButtonFlags |= MOUSE_Right;
				if( Buttons & MK_MBUTTON     ) ViewportButtonFlags |= MOUSE_Middle;
				if( Input->KeyDown(IK_Shift) ) ViewportButtonFlags |= MOUSE_Shift;
				if( Input->KeyDown(IK_Ctrl ) ) ViewportButtonFlags |= MOUSE_Ctrl;
				if( Input->KeyDown(IK_Alt  ) ) ViewportButtonFlags |= MOUSE_Alt;
				Client->Engine->MousePosition( this, Buttons, Point.x-TempRect.left, Point.y-TempRect.top );
				if( bShowWindowsMouse && SelectedCursor >= 0 && SelectedCursor <= 6 )
					SetCursor( StandardCursors[SelectedCursor] );
				break;
			}

			// The middle of the window.
			POINT TempPoint, Base;
			TempPoint.x = (TempRect.left + TempRect.right )/2;
			TempPoint.y = (TempRect.top  + TempRect.bottom)/2;
			Base = TempPoint;

			// What moved.
			UBOOL Moved=0;
			INT Cumulative=0;

			// All the mouse movements waiting.
			INT DX=0, DY=0;
			Loop:
			Buttons       = wParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON);
			POINTS Points = MAKEPOINTS(lParam);
			INT X         = Points.x - Base.x;
			INT Y         = Points.y - Base.y;
			Cumulative += Abs(X) + Abs(Y);
			DX += X;
			DY += Y;

			// The buttons and keys held.
			DWORD ViewportButtonFlags = 0;
			if( Buttons & MK_LBUTTON     ) ViewportButtonFlags |= MOUSE_Left;
			if( Buttons & MK_RBUTTON     ) ViewportButtonFlags |= MOUSE_Right;
			if( Buttons & MK_MBUTTON     ) ViewportButtonFlags |= MOUSE_Middle;
			if( Input->KeyDown(IK_Shift) ) ViewportButtonFlags |= MOUSE_Shift;
			if( Input->KeyDown(IK_Ctrl ) ) ViewportButtonFlags |= MOUSE_Ctrl;
			if( Input->KeyDown(IK_Alt  ) ) ViewportButtonFlags |= MOUSE_Alt;

			// Move the viewport.
			if( X || Y )
			{
				Moved = 1;
				Client->Engine->MouseDelta( this, ViewportButtonFlags, X, Y );
			}

			// The next movement.
			MSG Msg;
			if( PeekMessageX( &Msg, Window->hWnd, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE ) )
			{
				lParam = Msg.lParam;
				wParam = Msg.wParam;
				Base.x = Points.x;
				Base.y = Points.y;
				goto Loop;
			}

			// Moved too far for a click.
			if( Cumulative>4 )
			{
				if( wParam & MK_LBUTTON ) MovedSinceLeftClick   = 1;
				if( wParam & MK_RBUTTON ) MovedSinceRightClick  = 1;
				if( wParam & MK_MBUTTON ) MovedSinceMiddleClick = 1;
			}

			// For the engine.
			if( DX ) CauseInputEvent( IK_MouseX, IST_Axis, +DX );
			if( DY ) CauseInputEvent( IK_MouseY, IST_Axis, -DY );

			// The next move is measured from the center again.
			if( DX || DY )
			{
				::ClientToScreen( Window->hWnd, &TempPoint );
				SetCursorPos( TempPoint.x, TempPoint.y );
			}

			// Nothing else would redraw the viewport.
			if( Moved && !IsRealtime() )
			{
				if( Input->KeyDown(IK_Space) )
					for( INT i=0; i<Client->Viewports.Num(); i++ )
						Client->Viewports(i)->Repaint( 1 );
				else
					Repaint( 1 );
			}

			// Let the keys through.
			while( PeekMessageX( &Msg, NULL, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE ) )
			{
				TranslateMessage( &Msg );
				DispatchMessageX( &Msg );
			}
			return 0;
			unguard;
		}
		case WM_SIZE:
		{
			guard(WM_SIZE);
			INT NewX = LOWORD(lParam);
			INT NewY = HIWORD(lParam);
			if( BlitFlags & BLIT_Fullscreen )
			{
				// Something took it out of full screen.
				if( wParam==SIZE_RESTORED )
				{
					HoldCount++;
					Window->MoveWindow( SavedWindowRect, 1 );
					HoldCount--;
				}
				return 0;
			}
			else if( wParam==SIZE_RESTORED && DirectDrawMinimized )
			{
				// Back to full screen.
				DirectDrawMinimized = 0;
				ToggleFullscreen();
				return 0;
			}
			else
			{
				// The window's new size.
				if( RenDev && (BlitFlags & (BLIT_OpenGL|BLIT_Direct3D)) )
					RenDev->SetRes( NewX, NewY, ColorBytes, 0 );
				else
					ResizeViewport( BlitFlags|BLIT_NoWindowChange, NewX, NewY, ColorBytes );
				if( GIsEditor )
					Repaint( 0 );
				return 0;
			}
			unguard;
		}
		case WM_KILLFOCUS:
		{
			guard(WM_KILLFOCUS);
			SetMouseCapture( 0, 0, 0 );
			if( GIsRunning )
				Exec( TEXT("SETPAUSE 1"), *this );
			SetDrag( 0 );
			Input->ResetInput();
			if( BlitFlags & BLIT_Fullscreen )
			{
				debugf( TEXT("WM_KILLFOCUS") );
				EndFullscreen();
				HoldCount++;
				ShowWindow( Window->hWnd, SW_SHOWMINNOACTIVE );
				HoldCount--;
				DirectDrawMinimized = 1;
			}
			if( diKeyboard )
				diKeyboard->Unacquire();
			GetOuterUClient()->MakeCurrent( NULL );
			return 0;
			unguard;
		}
		case WM_SETFOCUS:
		{
			guard(WM_SETFOCUS);
			Exec( TEXT("SETPAUSE 0"), *this );
			Input->ResetInput();
			if( diKeyboard )
				diKeyboard->Acquire();

			// The current one now.
			GetOuterUClient()->MakeCurrent( this );
			SetModeCursor();
			return 0;
			unguard;
		}
		case WM_SYSCOMMAND:
		{
			guard(WM_SYSCOMMAND);
			DWORD nID = wParam & 0xFFF0;
			if( nID==SC_SCREENSAVE || nID==SC_MONITORPOWER )
			{
				// No screen saver.
				if( nID==SC_SCREENSAVE )
					debugf( NAME_Log, TEXT("Received SC_SCREENSAVE") );
				else
					debugf( NAME_Log, TEXT("Received SC_MONITORPOWER") );
				return 0;
			}
			else if( nID==SC_MAXIMIZE )
			{
				// The biggest window is the full screen.
				ToggleFullscreen();
				return 0;
			}
			else if
			(	(BlitFlags & BLIT_Fullscreen)
			&&	(nID==SC_NEXTWINDOW || nID==SC_PREVWINDOW || nID==SC_TASKLIST || nID==SC_HOTKEY) )
			{
				// Not from full screen.
				return 0;
			}
			else return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			unguard;
		}
		case WM_POWER:
		{
			guard(WM_POWER);
			if( wParam )
			{
				if( wParam==PWR_SUSPENDREQUEST )
				{
					// Always refused.
					debugf( NAME_Log, TEXT("Received WM_POWER suspend") );
					if( 1 )
						return PWR_FAIL;
					else
						return PWR_OK;
				}
				else
				{
					debugf( NAME_Log, TEXT("Received WM_POWER") );
					return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
				}
			}
			return 0;
			unguard;
		}
		case WM_DISPLAYCHANGE:
		{
			guard(WM_DISPLAYCHANGE);
			debugf( NAME_Log, TEXT("Viewport %s: WM_DisplayChange"), GetName() );
			unguard;
			return 0;
		}
		case WM_WININICHANGE:
		{
			guard(WM_WININICHANGE);
			if( !DeleteDC(Client->hMemScreenDC) )
				appErrorf( TEXT("DeleteDC failed: %s"), appGetSystemErrorMessage() );
			Client->hMemScreenDC = CreateCompatibleDC( NULL );
			return 0;
			unguard;
		}
		default:
		{
			guard(WM_UNKNOWN);
			return DefWindowProcX( Window->hWnd, iMessage, wParam, lParam );
			unguard;
		}
	}
	unguard;
	return 0;
}

/*-----------------------------------------------------------------------------
	DirectDraw.
-----------------------------------------------------------------------------*/

//
// Set a DirectDraw mode and make its surfaces. Returns 1 if it worked.
//
// FUNCTION: WINDRV 0x1110C3D0
UBOOL UWindowsViewport::ddSetMode( INT NewX, INT NewY, INT ColorBytes )
{
	guard(UWindowsViewport::ddSetMode);
	UWindowsClient* Client = GetOuterUWindowsClient();
#line 1827
	check(Client->dd);
	HRESULT	Result;

	// The mode.
	debugf( NAME_Log, TEXT("Setting %ix%ix%i"), NewX, NewY, ColorBytes*8 );
	Result = Client->dd->SetDisplayMode( NewX, NewY, ColorBytes*8, 0, 0 );
	if( Result!=DD_OK )
	{
		debugf( NAME_Log, TEXT("DirectDraw Failed %ix%ix%i: %s"), NewX, NewY, ColorBytes*8, ddError(Result) );
		Result = Client->dd->SetCooperativeLevel( NULL, DDSCL_NORMAL );
		return 0;
	}

	// The surfaces wanted.
	DDSURFACEDESC SurfaceDesc;
	appMemzero( &SurfaceDesc, sizeof(DDSURFACEDESC) );
	SurfaceDesc.dwSize = sizeof(DDSURFACEDESC);
	SurfaceDesc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
	SurfaceDesc.ddsCaps.dwCaps
	=	DDSCAPS_PRIMARYSURFACE
	|	DDSCAPS_FLIP
	|	DDSCAPS_COMPLEX
	|	(Client->SlowVideoBuffering ? DDSCAPS_SYSTEMMEMORY : DDSCAPS_VIDEOMEMORY);

	// The best ones there are.
	TCHAR* Descr=NULL;
	if( 1 )
	{
		// Two back buffers in video memory.
		SurfaceDesc.dwBackBufferCount = 2;
		Result = Client->dd->CreateSurface( &SurfaceDesc, &ddFrontBuffer, NULL );
		Descr  = TEXT("Triple buffer");
	}
	if( Result!=DD_OK )
	{
		// One back buffer.
		SurfaceDesc.dwBackBufferCount = 1;
		Result = Client->dd->CreateSurface( &SurfaceDesc, &ddFrontBuffer, NULL );
		Descr  = TEXT("Double buffer");
	}
	if( Result!=DD_OK )
	{
		// Anywhere in memory.
		SurfaceDesc.ddsCaps.dwCaps &= ~DDSCAPS_VIDEOMEMORY;
		Result = Client->dd->CreateSurface( &SurfaceDesc, &ddFrontBuffer, NULL );
		Descr  = TEXT("System memory");
	}
	if( Result!=DD_OK )
	{
		debugf( NAME_Log, TEXT("DirectDraw, no available modes %s"), ddError(Result) );
		Client->dd->RestoreDisplayMode();
		Client->dd->FlipToGDISurface();
		return 0;
	}
	debugf( NAME_Log, TEXT("DirectDraw: %s, %ix%i, Stride=%i"), Descr, NewX, NewY, SurfaceDesc.lPitch );
	debugf( NAME_Log, TEXT("DirectDraw: Rate=%i"), SurfaceDesc.dwRefreshRate );

	// A black screen.
	DDBLTFX ddbltfx;
	ddbltfx.dwSize = sizeof( ddbltfx );
	ddbltfx.dwFillColor = 0;
	ddFrontBuffer->Blt( NULL, NULL, NULL, DDBLT_COLORFILL, &ddbltfx );

	// The back buffer.
	DDSCAPS caps;
	caps.dwCaps = DDSCAPS_BACKBUFFER;
	if( ddFrontBuffer->GetAttachedSurface( &caps, &ddBackBuffer )!=DD_OK )
	{
		debugf( NAME_Log, TEXT("DirectDraw GetAttachedSurface failed %s"), ddError(Result) );
		ddFrontBuffer->Release();
		ddFrontBuffer = NULL;
		Client->dd->RestoreDisplayMode();
		Client->dd->FlipToGDISurface();
		return 0;
	}

	// The pixel format.
	DDPIXELFORMAT PixelFormat;
	PixelFormat.dwSize = sizeof(DDPIXELFORMAT);
	Result = ddFrontBuffer->GetPixelFormat( &PixelFormat );
	if( Result!=DD_OK )
	{
		debugf( TEXT("DirectDraw GetPixelFormat failed: %s"), ddError(Result) );
		ddBackBuffer->Release();
		ddBackBuffer = NULL;
		ddFrontBuffer->Release();
		ddFrontBuffer = NULL;
		Client->dd->RestoreDisplayMode();
		Client->dd->FlipToGDISurface();
		return 0;
	}

	// 16 bits of color come in two kinds.
	Caps &= ~CC_RGB565;
	if( ColorBytes==2 && PixelFormat.dwRBitMask==0xf800 )
		Caps |= CC_RGB565;

	// Nothing cached fits the new mode.
	GCache.Flush();
	return 1;
	unguard;
}

/*-----------------------------------------------------------------------------
	DirectInput.
-----------------------------------------------------------------------------*/

//
// Start reading the mouse through DirectInput. Returns 1 if it worked.
//
// FUNCTION: WINDRV 0x1110C8A0
UBOOL UWindowsViewport::diSetupKeyboardMouse()
{
	guard(UWindowsViewport::diSetupKeyboardMouse());
	UWindowsClient* Client = GetOuterUWindowsClient();
	HRESULT Result;
	Result = Client->di->CreateDevice( GUID_SysMouse, &diMouse, NULL );
	if( Result==DI_OK )
	{
		diMouseBuffer = (DIDEVICEOBJECTDATA*)appMalloc( 100 * sizeof(DIDEVICEOBJECTDATA), TEXT("DirectInputMouseBuffer") );
		Result = diMouse->SetDataFormat( &c_dfDIMouse );
	}
	if( Result==DI_OK )
		Result = diMouse->SetCooperativeLevel( Window->hWnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND );
	if( Result==DI_OK )
	{
		// Where the mouse is, not how far it moved.
		DIPROPDWORD dipdw;
		dipdw.diph.dwSize       = sizeof(DIPROPDWORD);
		dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
		dipdw.diph.dwObj        = 0;
		dipdw.diph.dwHow        = DIPH_DEVICE;
		dipdw.dwData            = DIPROPAXISMODE_ABS;
		Result = diMouse->SetProperty( DIPROP_AXISMODE, &dipdw.diph );
		if( Result==DI_OK )
		{
			// Room for 100 events.
			dipdw.diph.dwSize       = sizeof(DIPROPDWORD);
			dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			dipdw.diph.dwObj        = 0;
			dipdw.diph.dwHow        = DIPH_DEVICE;
			dipdw.dwData            = 100;
			Result = diMouse->SetProperty( DIPROP_BUFFERSIZE, &dipdw.diph );

			// Where it is now.
			AcquireDIMouse( 1 );
			diMouse->GetDeviceState( sizeof(diMouseState), &diMouseState );
			diOldMouseX  = diMouseState.lX;
			diOldMouseY  = diMouseState.lY;
			diOldMouseZ  = diMouseState.lZ;
			diLMouseDown = 0;
			diRMouseDown = 0;
			diMMouseDown = 0;
			AcquireDIMouse( 0 );
		}
	}
	if( Result!=DI_OK )
	{
		debugf( NAME_Init, TEXT("DirectInput - failed to gain access to mouse: %s"), diError(Result) );
		return 0;
	}
	return 1;
	unguard;
}

//
// Let go of DirectInput's devices.
//
// FUNCTION: WINDRV 0x1110CB10
void UWindowsViewport::diShutdownKeyboardMouse()
{
	guard(UWindowsViewport::diShutdownKeyboardMouse);
	if( diKeyboard )
	{
		diKeyboard->Unacquire();
		diKeyboard->Release();
		diKeyboard = NULL;
	}
	if( diMouse )
	{
		diMouse->Unacquire();
		diMouse->Release();
		diMouse = NULL;
		if( diMouseBuffer )
			appFree( diMouseBuffer );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Lock and Unlock.
-----------------------------------------------------------------------------*/

//
// Get the viewport's frame buffer ready for drawing. Returns 0 when there is
// nothing to draw to (the window is gone, or a DirectDraw mode has ended).
//
// FUNCTION: WINDRV 0x1110CC20
UBOOL UWindowsViewport::Lock( FPlane FlashScale, FPlane FlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData, INT* HitSize )
{
	guard(UWindowsViewport::LockWindow);
	UWindowsClient* Client = GetOuterUWindowsClient();
	clock(Client->DrawCycles);

	// Nothing to draw to.
	if( (Window->hWnd && !IsWindow(Window->hWnd)) || HoldCount || !SizeX || !SizeY || !RenDev )
		return 0;

	Stride = SizeX;
	if( BlitFlags & BLIT_DirectDraw )
	{
		// The back buffer.
#line 2048
		check(!(BlitFlags&BLIT_DibSection));
		HRESULT Result;
		if( ddFrontBuffer->IsLost()==DDERR_SURFACELOST )
		{
			Result = ddFrontBuffer->Restore();
			if( Result!=DD_OK )
			{
				debugf( NAME_Log, TEXT("DirectDraw Lock Restore failed %s"), ddError(Result) );
				ResizeViewport( BLIT_DibSection );
				return 0;
			}
		}
		appMemzero( &ddSurfaceDesc, sizeof(ddSurfaceDesc) );
		ddSurfaceDesc.dwSize = sizeof(ddSurfaceDesc);
		Result = ddBackBuffer->Lock( NULL, &ddSurfaceDesc, DDLOCK_WAIT, NULL );
		if( Result!=DD_OK )
		{
			debugf( NAME_Log, TEXT("DirectDraw Lock failed: %s"), ddError(Result) );
			return 0;
		}
		if( ddSurfaceDesc.lPitch )
			Stride = ddSurfaceDesc.lPitch/ColorBytes;
		ScreenPointer = (BYTE*)ddSurfaceDesc.lpSurface;
#line 2071
		check(ScreenPointer);
	}
	else if( BlitFlags & BLIT_DibSection )
	{
#line 2075
		check(!(BlitFlags&BLIT_DirectDraw));
		check(ScreenPointer);
	}

	// The rest is the same on every system.
	unclock(Client->DrawCycles);
	return UViewport::Lock(FlashScale,FlashFog,ScreenClear,RenderLockFlags,HitData,HitSize);
	unguard;
}

//
// Finish drawing, and show the result if Blit.
//
// FUNCTION: WINDRV 0x1110CF90
void UWindowsViewport::Unlock( UBOOL Blit )
{
	guard(UWindowsViewport::Unlock);
	UWindowsClient* Client = GetOuterUWindowsClient();
#line 2093
	check(!HoldCount);
	Client->DrawCycles=0;
	clock(Client->DrawCycles);
	UViewport::Unlock( Blit );
	if( BlitFlags & BLIT_DirectDraw )
	{
		guard(UnlockDirectDraw);
		HRESULT Result;
		Result = ddBackBuffer->Unlock( ddSurfaceDesc.lpSurface );
		if( Result )
			appErrorf( TEXT("DirectDraw Unlock: %s"), ddError(Result) );
		if( Blit )
		{
			HRESULT Result = ddFrontBuffer->Flip( NULL, DDFLIP_WAIT );
			if( Result!=DD_OK )
				appErrorf( TEXT("DirectDraw Flip failed: %s"), ddError(Result) );
		}
		unguard;
	}
	else if( BlitFlags & BLIT_DibSection )
	{
		if( Blit )
		{
			HDC hDC = GetDC( Window->hWnd );
			if( hDC == NULL )
				appErrorf( TEXT("GetDC failed: %s"), appGetSystemErrorMessage() );
			if( SelectObject( Client->hMemScreenDC, hBitmap ) == NULL )
				appErrorf( TEXT("SelectObject failed: %s"), appGetSystemErrorMessage() );
			if( BitBlt( hDC, 0, 0, SizeX, SizeY, Client->hMemScreenDC, 0, 0, SRCCOPY ) == NULL )
				appErrorf( TEXT("BitBlt failed: %s"), appGetSystemErrorMessage() );
			if( ReleaseDC( Window->hWnd, hDC ) == NULL )
				appErrorf( TEXT("ReleaseDC failed: %s"), appGetSystemErrorMessage() );
		}
	}
	unclock(Client->DrawCycles);
	unguard;
}

/*-----------------------------------------------------------------------------
	Viewport modes.
-----------------------------------------------------------------------------*/

//
// Replace the rendering device, or end up without one.
//
// FUNCTION: WINDRV 0x1110D2F0
void UWindowsViewport::TryRenderDevice( const TCHAR* ClassName, INT NewX, INT NewY, INT NewColorBytes, UBOOL Fullscreen )
{
	guard(UWindowsViewport::TryRenderDevice);

	// The old one goes first.
	if( RenDev )
	{
		RenDev->Exit();
		delete RenDev;
		RenDev = NULL;
	}

	// What wasn't asked for comes from the configuration.
	UWindowsClient* C = GetOuterUWindowsClient();
	if( NewX==INDEX_NONE )
		NewX = Fullscreen ? C->FullscreenViewportX : C->WindowedViewportX;
	if( NewY==INDEX_NONE )
		NewY = Fullscreen ? C->FullscreenViewportY : C->WindowedViewportY;
	if( NewColorBytes==INDEX_NONE )
		NewColorBytes = Fullscreen ? C->FullscreenColorBits/8 : ColorBytes;

	// Load the new one and start it.
	UClass* RenderClass = UObject::StaticLoadClass( URenderDevice::StaticClass(), NULL, ClassName, NULL, 0, NULL );
	if( RenderClass )
	{
		HoldCount++;
		RenDev = ConstructObject<URenderDevice>( RenderClass, this );
		if( !RenDev->Init( this, NewX, NewY, NewColorBytes, Fullscreen ) )
		{
			debugf( NAME_Log, LocalizeError("Failed3D") );
			delete RenDev;
			RenDev = NULL;
		}
		HoldCount--;
	}
	GRenderDevice = RenDev;
	unguard;
}

//
// Go from full screen back to a window.
//
// FUNCTION: WINDRV 0x1110D4F0
void UWindowsViewport::EndFullscreen()
{
	guard(UWindowsViewport::EndFullscreen);
	UWindowsClient* Client = GetOuterUWindowsClient();
	debugf( TEXT("EndFullscreen: Depth: %d Desktop: %d"), ColorBytes, DesktopColorBytes );
	if( RenDev && (RenDev->FullscreenOnly || DesktopColorBytes!=ColorBytes) )
	{
		// The device can't draw in a window, or not at the desktop's depth.
		TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), INDEX_NONE, INDEX_NONE, INDEX_NONE, 0 );
#line 2200
		check(RenDev);
	}
	else if( RenDev && (BlitFlags & BLIT_Direct3D) )
	{
		RenDev->SetRes( Client->WindowedViewportX, Client->WindowedViewportY, ColorBytes, 0 );
	}
	else if( RenDev && (BlitFlags & BLIT_OpenGL) )
	{
		RenDev->SetRes( INDEX_NONE, INDEX_NONE, ColorBytes, 0 );
	}
	else
	{
		ResizeViewport( BLIT_DibSection );
	}
	UpdateWindowFrame();
	unguard;
}

//
// Switch between a window and full screen.
//
// FUNCTION: WINDRV 0x1110D660
void UWindowsViewport::ToggleFullscreen()
{
	guard(UWindowsViewport::ToggleFullscreen);
	if( BlitFlags & BLIT_Fullscreen )
	{
		EndFullscreen();
	}
	else if( !(Actor->ShowFlags & SHOW_ChildWindow) )
	{
		debugf( TEXT("AttemptFullscreen") );
		TryRenderDevice( TEXT("ini:Engine.Engine.GameRenderDevice"), INDEX_NONE, INDEX_NONE, INDEX_NONE, 1 );
		if( !RenDev )
			TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), INDEX_NONE, INDEX_NONE, INDEX_NONE, 1 );
		if( !RenDev )
			TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), INDEX_NONE, INDEX_NONE, INDEX_NONE, 0 );
	}
	unguard;
}

//
// Change how the viewport is drawn (NewBlitFlags) and its size. INDEX_NONE
// keeps the configured size, or the color depth. Returns 0 if that can't be
// done, or if another rendering device has done it.
//
// FUNCTION: WINDRV 0x1110D7A0
UBOOL UWindowsViewport::ResizeViewport( DWORD NewBlitFlags, INT InNewX, INT InNewY, INT InNewColorBytes )
{
	guard(UWindowsViewport::ResizeViewport);
	UWindowsClient* Client = GetOuterUWindowsClient();

	// A temporary viewport stays in memory.
	if( BlitFlags & BLIT_Temporary )
		NewBlitFlags &= ~(BLIT_DirectDraw | BLIT_DibSection);

	// Without DirectDraw, use a window.
	if( (NewBlitFlags & BLIT_DirectDraw) && !Client->dd )
		NewBlitFlags = (NewBlitFlags | BLIT_DibSection) & ~(BLIT_Fullscreen | BLIT_DirectDraw);

	// A window needs a device that can draw in one.
	if( RenDev && RenDev->FullscreenOnly && !(NewBlitFlags & BLIT_Fullscreen) )
	{
		guard(SoftwareBail);
		if( !(GetFlags() & RF_Destroyed) )
		{
			TryRenderDevice( TEXT("ini:Engine.Engine.WindowedRenderDevice"), INDEX_NONE, INDEX_NONE, InNewColorBytes, 0 );
#line 2262
			check(RenDev);
		}
		return 0;
		unguard;
	}

	// The viewport the sounds are for.
	UViewport* SavedViewport = NULL;
	if( Client->Engine->Audio && !GIsEditor && !(GetFlags() & RF_Destroyed) )
		SavedViewport = Client->Engine->Audio->GetViewport();

	// What wasn't asked for stays.
	INT NewX          = InNewX         ==INDEX_NONE ? SizeX      : InNewX;
	INT NewY          = InNewY         ==INDEX_NONE ? SizeY      : InNewY;
	INT NewColorBytes = InNewColorBytes==INDEX_NONE ? ColorBytes : InNewColorBytes;

	// Let go of the old frame buffer.
	if( BlitFlags & BLIT_DirectDraw )
	{
		debugf( NAME_Log, TEXT("DirectDraw session ending") );
		if( SavedViewport )
			Client->Engine->Audio->SetViewport( NULL );
#line 2284
		check(ddBackBuffer);
		ddBackBuffer->Release();
#line 2286
		check(ddFrontBuffer);
		ddFrontBuffer->Release();
		if( !(NewBlitFlags & BLIT_DirectDraw) )
		{
			HoldCount++;
			Client->ddEndMode();
			HoldCount--;
		}
	}
	else if( BlitFlags & BLIT_DibSection )
	{
		if( hBitmap )
			DeleteObject( hBitmap );
		hBitmap = NULL;
	}

	// Where the window is.
	FRect WindowRect = SavedWindowRect;
	if( Window->hWnd && !(BlitFlags & BLIT_Fullscreen) && !(NewBlitFlags&BLIT_NoWindowChange) )
		WindowRect = Window->GetWindowRect();

	// The configured size, if none was asked for.
	NewX = InNewX!=INDEX_NONE ? InNewX : (NewBlitFlags&BLIT_Fullscreen) ? Client->FullscreenViewportX : Client->WindowedViewportX;
	NewY = InNewX!=INDEX_NONE ? InNewY : (NewBlitFlags&BLIT_Fullscreen) ? Client->FullscreenViewportY : Client->WindowedViewportY;
#line 2312
	check(NewX>=0);
#line 2313
	check(NewY>=0);
	NewX = Align(NewX,2);

	// Leave full screen, if only for another mode.
	if( BlitFlags & BLIT_Fullscreen )
	{
		// What the window was like.
		SetFocus( Window->hWnd );
		if( InNewColorBytes==INDEX_NONE )
			NewColorBytes = SavedColorBytes;
		WindowRect          = SavedWindowRect;
		Caps                = SavedCaps;
		SetTopness();
		SetDrag( 0 );

		// The task switching keys work again.
		UnregisterHotKey( Window->hWnd, Client->hkAltEsc  );
		UnregisterHotKey( Window->hWnd, Client->hkAltTab  );
		UnregisterHotKey( Window->hWnd, Client->hkCtrlEsc );
		UnregisterHotKey( Window->hWnd, Client->hkCtrlTab );
	}

	// From a window to full screen.
	if( (NewBlitFlags & BLIT_Fullscreen) && !(BlitFlags & BLIT_Fullscreen) )
	{
		// For the way back.
		SavedWindowRect = WindowRect;
		SavedColorBytes	= ColorBytes;
		SavedCaps       = Caps;

		// The preferences window goes, and doesn't bring back full screen.
		if( Client->ConfigProperties )
		{
			Client->ConfigReturnFullscreen = 0;
			DestroyWindow( *Client->ConfigProperties );
		}

		// No menu and no frame.
		HoldCount++;
		SendMessageX( Window->hWnd, WM_SETREDRAW, 0, 0 );
		SetMenu( Window->hWnd, NULL );
		if( !GIsEditor )
		{
			SetWindowLongX( Window->hWnd, GWL_STYLE, GetWindowLongX(Window->hWnd,GWL_STYLE) & ~(WS_CAPTION|WS_THICKFRAME) );
			Borderless = 1;
		}
		SendMessageX( Window->hWnd, WM_SETREDRAW, 1, 0 );
		HoldCount--;
	}

	// Make the new frame buffer.
	if( NewBlitFlags & BLIT_DirectDraw )
	{
		// The mode nearest to the size.
		INT BestMode=-1, BestDelta=MAXINT;
		for( INT i=0; i<Client->DirectDrawModes[ColorBytes].Num(); i++ )
		{
			INT Delta = Abs(Client->DirectDrawModes[ColorBytes](i).X-NewX) + Abs(Client->DirectDrawModes[ColorBytes](i).Y-NewY);
			if( Delta < BestDelta )
			{
				BestMode  = i;
				BestDelta = Delta;
			}
		}
		if( BestMode>=0 )
		{
			// Set it.
			NewX = Client->DirectDrawModes[ColorBytes](BestMode).X;
			NewY = Client->DirectDrawModes[ColorBytes](BestMode).Y;
			HoldCount++;
			if( !(BlitFlags & BLIT_DirectDraw) )
			{
				if( SavedViewport )
					Client->Engine->Audio->SetViewport( NULL );
				HRESULT Result = Client->dd->SetCooperativeLevel( Window->hWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT );
				if( Result!=DD_OK )
				{
					debugf( TEXT("DirectDraw SetCooperativeLevel failed: %s"), ddError(Result) );
					return 0;
				}
			}
			SetCursor( NULL );
			UBOOL Result = ddSetMode( NewX, NewY, NewColorBytes );
			SetForegroundWindow( Window->hWnd );
			HoldCount--;
			if( !Result )
			{
				// It didn't work; back to the window.
				HoldCount++;
				Client->dd->SetCooperativeLevel( NULL, DDSCL_NORMAL );
				Window->MoveWindow( SavedWindowRect, 1 );
				SetTopness();
				HoldCount--;
				debugf( LocalizeError("DDrawMode") );
				return 0;
			}
		}
		else
		{
			debugf( TEXT("No DirectDraw modes") );
			return 0;
		}
	}
	else if( (NewBlitFlags&BLIT_DibSection) && NewX && NewY )
	{
		// A DIB section, top row first.
		struct { BITMAPINFOHEADER Header; RGBQUAD Colors[256]; } Bitmap;
		appMemzero( &Bitmap, sizeof(Bitmap) );
		Bitmap.Header.biSize			= sizeof(BITMAPINFOHEADER);
		Bitmap.Header.biWidth			= NewX;
		Bitmap.Header.biHeight			= -NewY;
		Bitmap.Header.biPlanes			= 1;
		Bitmap.Header.biBitCount		= NewColorBytes * 8;
		Bitmap.Header.biSizeImage		= NewX * NewY * NewColorBytes;

		// Its colors.
		if( NewColorBytes==2 )
		{
			// 16 bits, as the screen has them.
			Bitmap.Header.biCompression = BI_BITFIELDS;
			*(DWORD *)&Bitmap.Colors[0] = (Caps & CC_RGB565) ? 0xF800 : 0x7C00;
			*(DWORD *)&Bitmap.Colors[1] = (Caps & CC_RGB565) ? 0x07E0 : 0x03E0;
			*(DWORD *)&Bitmap.Colors[2] = (Caps & CC_RGB565) ? 0x001F : 0x001F;
		}
		else if( NewColorBytes==3 || NewColorBytes==4 )
		{
			// 24 or 32 bits.
			Bitmap.Header.biCompression = BI_RGB;
			*(DWORD *)&Bitmap.Colors[0] = 0;
		}
		else appErrorf( TEXT("Invalid DibSection color depth %i"), NewColorBytes );

		// Make it.
		HDC TempDC = GetDC(0);
#line 2455
		check(TempDC);
		hBitmap = CreateDIBSection( TempDC, (BITMAPINFO*)&Bitmap.Header, DIB_RGB_COLORS, (void**)&ScreenPointer, NULL, 0 );
		ReleaseDC( 0, TempDC );
		if( !hBitmap )
			appErrorf( LocalizeError("OutOfMemory",TEXT("Core")) );
#line 2460
		check(ScreenPointer);
	}
	else if( !(NewBlitFlags & BLIT_Temporary) )
	{
		ScreenPointer = NULL;
	}

	// OpenGL draws in a window of the screen's size.
	if( (NewBlitFlags & BLIT_Fullscreen) && !GIsEditor && RenDev && appStricmp(RenDev->GetClass()->GetName(),TEXT("OpenGLRenderDevice"))==0 )
	{
		HoldCount++;
		SendMessageX( Window->hWnd, WM_SETREDRAW, 0, 0 );
		Window->MoveWindow( FRect(0,0,NewX,NewY), 0 );
		SendMessageX( Window->hWnd, WM_SETREDRAW, 1, 0 );
		HoldCount--;
	}

	// What it is now.
	DWORD OldBlitFlags = BlitFlags;
	BlitFlags          = NewBlitFlags & ~BLIT_ParameterFlags;
	SizeX              = NewX;
	SizeY              = NewY;
	ColorBytes         = NewColorBytes ? NewColorBytes : ColorBytes;

	// From full screen to a window.
	if( !(NewBlitFlags & BLIT_Fullscreen) && (OldBlitFlags & BLIT_Fullscreen) )
	{
		SetMouseCapture( 0, 0, 0 );
	}

	// The mouse, the keys and the window.
	if( NewBlitFlags & BLIT_Fullscreen )
	{
		// All for the game.
		SetDrag( 1 );
		SetMouseCapture( 1, 1, 0 );
		RegisterHotKey( Window->hWnd, Client->hkAltEsc,  MOD_ALT,     VK_ESCAPE );
		RegisterHotKey( Window->hWnd, Client->hkAltTab,  MOD_ALT,     VK_TAB    );
		RegisterHotKey( Window->hWnd, Client->hkCtrlEsc, MOD_CONTROL, VK_ESCAPE );
		RegisterHotKey( Window->hWnd, Client->hkCtrlTab, MOD_CONTROL, VK_TAB    );
	}
	else if( !(NewBlitFlags & BLIT_Temporary) && !(NewBlitFlags & BLIT_NoWindowChange) )
	{
		// The frame comes back.
		if( Borderless )
		{
			HoldCount++;
			SetWindowLongX( Window->hWnd, GWL_STYLE, GetWindowLongX(Window->hWnd,GWL_STYLE) | (WS_CAPTION|WS_THICKFRAME) );
			HoldCount--;
		}

		// The window's size for the client area.
		FRect ClientRect(0,0,NewX,NewY);
		AdjustWindowRect( ClientRect, GetWindowLongX(Window->hWnd,GWL_STYLE), (Actor->ShowFlags & SHOW_Menu)!=0 );
		if( !(Actor->ShowFlags & SHOW_ChildWindow) )
		{
			HoldCount++;
			Window->MoveWindow( FRect(WindowRect.Min,WindowRect.Min+ClientRect.Size()), 1 );
			HoldCount--;
		}
		SetDrag( 0 );
	}

	// The sounds again.
	if( SavedViewport && SavedViewport!=Client->Engine->Audio->GetViewport() )
		Client->Engine->Audio->SetViewport( SavedViewport );
	UpdateWindowFrame();

	// Keep the size for the next time.
	if( RenDev && !GIsEditor )
	{
		if( NewBlitFlags & BLIT_Fullscreen )
		{
			if( NewX && NewY )
			{
				Client->FullscreenViewportX  = NewX;
				Client->FullscreenViewportY  = NewY;
				Client->FullscreenColorBits  = NewColorBytes*8;
			}
		}
		else
		{
			if( NewX && NewY )
			{
				Client->WindowedViewportX  = NewX;
				Client->WindowedViewportY  = NewY;
				Client->WindowedColorBits  = NewColorBytes*8;
			}
		}
		Client->SaveConfig();
	}
	return 1;
	unguard;
}

/*-----------------------------------------------------------------------------
	DirectInput's data formats.
-----------------------------------------------------------------------------*/

//
// These are dinput.lib's. Defined here, WinDrv doesn't need that library.
//
#define OPTIONAL_OBJECT		0x80000000
#define AXIS_TYPE			(DIDFT_AXIS  |DIDFT_ANYINSTANCE)
#define BUTTON_TYPE			(DIDFT_BUTTON|DIDFT_ANYINSTANCE)
#define POV_TYPE			(DIDFT_POV   |DIDFT_ANYINSTANCE)

// Entries of the tables.
#define KEY(n)				{ &GUID_Key, (n), OPTIONAL_OBJECT|DIDFT_BUTTON|((n)<<8), 0 }
#define KEYS4(n)			KEY(n), KEY((n)+1), KEY((n)+2), KEY((n)+3)
#define KEYS16(n)			KEYS4(n), KEYS4((n)+4), KEYS4((n)+8), KEYS4((n)+12)
#define KEYS64(n)			KEYS16(n), KEYS16((n)+16), KEYS16((n)+32), KEYS16((n)+48)
#define AXIS(guid,ofs,asp)	{ guid, ofs, OPTIONAL_OBJECT|AXIS_TYPE, asp }
#define POV(n)				{ &GUID_POV, DIJOFS_POV(n), OPTIONAL_OBJECT|POV_TYPE, 0 }
#define BUTTON(guid,n)		{ guid, DIJOFS_BUTTON(n), OPTIONAL_OBJECT|BUTTON_TYPE, 0 }
#define BUTTONS4(n)			BUTTON(NULL,n), BUTTON(NULL,(n)+1), BUTTON(NULL,(n)+2), BUTTON(NULL,(n)+3)
#define BUTTONS16(n)		BUTTONS4(n), BUTTONS4((n)+4), BUTTONS4((n)+8), BUTTONS4((n)+12)
#define AXIS_BUTTONS(n) \
	BUTTON(&GUID_XAxis,n), BUTTON(&GUID_YAxis,(n)+1), BUTTON(&GUID_ZAxis,(n)+2), \
	BUTTON(&GUID_RxAxis,(n)+3), BUTTON(&GUID_RyAxis,(n)+4), BUTTON(&GUID_RzAxis,(n)+5), \
	BUTTON(&GUID_Slider,(n)+6), BUTTON(&GUID_Slider,(n)+7)
#define JOY2(m)				FIELD_OFFSET(DIJOYSTATE2,m)
#define POSITION_AXES \
	AXIS( &GUID_XAxis,  DIJOFS_X,         DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_YAxis,  DIJOFS_Y,         DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_ZAxis,  DIJOFS_Z,         DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_RxAxis, DIJOFS_RX,        DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_RyAxis, DIJOFS_RY,        DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_RzAxis, DIJOFS_RZ,        DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_Slider, DIJOFS_SLIDER(0), DIDOI_ASPECTPOSITION ), \
	AXIS( &GUID_Slider, DIJOFS_SLIDER(1), DIDOI_ASPECTPOSITION )

// A mouse: three axes, the third optional, and up to four buttons.
// GLOBAL: WINDRV 0x11118970
DIOBJECTDATAFORMAT c_rgodfDIMouse[7] =
{
	{ &GUID_XAxis, DIMOFS_X,       AXIS_TYPE,                   0 },
	{ &GUID_YAxis, DIMOFS_Y,       AXIS_TYPE,                   0 },
	{ &GUID_ZAxis, DIMOFS_Z,       OPTIONAL_OBJECT|AXIS_TYPE,   0 },
	{ NULL,        DIMOFS_BUTTON0, BUTTON_TYPE,                 0 },
	{ NULL,        DIMOFS_BUTTON1, BUTTON_TYPE,                 0 },
	{ NULL,        DIMOFS_BUTTON2, OPTIONAL_OBJECT|BUTTON_TYPE, 0 },
	{ NULL,        DIMOFS_BUTTON3, OPTIONAL_OBJECT|BUTTON_TYPE, 0 }
};
// GLOBAL: WINDRV 0x11112B68
const DIDATAFORMAT c_dfDIMouse = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_RELAXIS, sizeof(DIMOUSESTATE), 7, c_rgodfDIMouse };

// A keyboard: a byte for each of 256 keys.
// GLOBAL: WINDRV 0x111189E0
DIOBJECTDATAFORMAT c_rgodfDIKeyboard[256] =
{
	KEYS64(0), KEYS64(64), KEYS64(128), KEYS64(192)
};
// GLOBAL: WINDRV 0x11112B80
const DIDATAFORMAT c_dfDIKeyboard = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_RELAXIS, 256, 256, c_rgodfDIKeyboard };

// A joystick.
// GLOBAL: WINDRV 0x111199E0
DIOBJECTDATAFORMAT c_rgodfDIJoystick[44] =
{
	POSITION_AXES,
	POV(0), POV(1), POV(2), POV(3),
	BUTTONS16(0), BUTTONS16(16)
};
// GLOBAL: WINDRV 0x11112B98
const DIDATAFORMAT c_dfDIJoystick = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, sizeof(DIJOYSTATE), 44, c_rgodfDIJoystick };

// A joystick with everything: 128 buttons, and how fast, with what
// acceleration and with what force each axis moves. The sliders of these
// have the position's offsets.
// GLOBAL: WINDRV 0x11119CA0
DIOBJECTDATAFORMAT c_rgodfDIJoystick2[164] =
{
	POSITION_AXES,
	POV(0), POV(1), POV(2), POV(3),
	AXIS_BUTTONS(0), AXIS_BUTTONS(8), AXIS_BUTTONS(16),
	BUTTONS4(24), BUTTONS4(28), BUTTONS16(32), BUTTONS16(48), BUTTONS16(64), BUTTONS16(80), BUTTONS16(96), BUTTONS16(112),
	AXIS( NULL, JOY2(lVX),        DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lVY),        DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lVZ),        DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lVRx),       DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lVRy),       DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lVRz),       DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, DIJOFS_SLIDER(0), DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, DIJOFS_SLIDER(1), DIDOI_ASPECTVELOCITY ),
	AXIS( NULL, JOY2(lAX),        DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lAY),        DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lAZ),        DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lARx),       DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lARy),       DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lARz),       DIDOI_ASPECTACCEL ),
	AXIS( NULL, DIJOFS_SLIDER(0), DIDOI_ASPECTACCEL ),
	AXIS( NULL, DIJOFS_SLIDER(1), DIDOI_ASPECTACCEL ),
	AXIS( NULL, JOY2(lFX),        DIDOI_ASPECTFORCE ),
	AXIS( NULL, JOY2(lFY),        DIDOI_ASPECTFORCE ),
	AXIS( NULL, JOY2(lFZ),        DIDOI_ASPECTFORCE ),
	AXIS( NULL, JOY2(lFRx),       DIDOI_ASPECTFORCE ),
	AXIS( NULL, JOY2(lFRy),       DIDOI_ASPECTFORCE ),
	AXIS( NULL, JOY2(lFRz),       DIDOI_ASPECTFORCE ),
	AXIS( NULL, DIJOFS_SLIDER(0), DIDOI_ASPECTFORCE ),
	AXIS( NULL, DIJOFS_SLIDER(1), DIDOI_ASPECTFORCE )
};
// GLOBAL: WINDRV 0x11112BB0
const DIDATAFORMAT c_dfDIJoystick2 = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, sizeof(DIJOYSTATE2), 164, c_rgodfDIJoystick2 };

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
