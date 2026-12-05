/*=============================================================================
	Window.cpp: The windowing library's globals and its manager object.

	Everything else in Window.dll is an inline member of a class in Window.h,
	exported from here.
=============================================================================*/

#pragma warning( disable : 4201 )
#define STRICT
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include "Core.h"

// Calibration only (the original has no such types; see CorePrivate.h): VC6's
// reload order follows the number of symbols declared before a function. With
// 17 to 21 more ahead of Window.h every function matches, and with no other
// count up to 40.
class FSymbolCount0;
class FSymbolCount1;
class FSymbolCount2;
class FSymbolCount3;
class FSymbolCount4;
class FSymbolCount5;
class FSymbolCount6;
class FSymbolCount7;
class FSymbolCount8;
class FSymbolCount9;
class FSymbolCount10;
class FSymbolCount11;
class FSymbolCount12;
class FSymbolCount13;
class FSymbolCount14;
class FSymbolCount15;
class FSymbolCount16;
class FSymbolCount17;
class FSymbolCount18;

#include "Window.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// GLOBAL: WINDOW 0x1104B068
WNDPROC WLabel::SuperProc;
// GLOBAL: WINDOW 0x1104B61C
WNDPROC WEdit::SuperProc;
// GLOBAL: WINDOW 0x1104B060
WNDPROC WListBox::SuperProc;
// GLOBAL: WINDOW 0x1104B600
WNDPROC WTrackBar::SuperProc;
// GLOBAL: WINDOW 0x1104B5F8
WNDPROC WProgressBar::SuperProc;
// GLOBAL: WINDOW 0x1104B60C
WNDPROC WComboBox::SuperProc;
// GLOBAL: WINDOW 0x1104B59C
WNDPROC WButton::SuperProc;
// GLOBAL: WINDOW 0x1104B07C
WNDPROC WCoolButton::SuperProc;
// GLOBAL: WINDOW 0x1104B57C
WNDPROC WUrlButton::SuperProc;
// GLOBAL: WINDOW 0x1104B63C
INT WWindow::ModalCount=0;
// GLOBAL: WINDOW 0x1104B590
TArray<WWindow*> WWindow::_Windows;
// GLOBAL: WINDOW 0x1104B610
TArray<WWindow*> WWindow::_DeleteWindows;
// GLOBAL: WINDOW 0x1104B628
TArray<WProperties*> WProperties::PropertiesWindows;
// GLOBAL: WINDOW 0x1104B640
WINDOW_API WLog* GLogWindow=NULL;
// GLOBAL: WINDOW 0x1104B070
WINDOW_API HBRUSH hBrushBlack;
// GLOBAL: WINDOW 0x1104B5FC
WINDOW_API HBRUSH hBrushWhite;
// GLOBAL: WINDOW 0x1104B080
WINDOW_API HBRUSH hBrushOffWhite;
// GLOBAL: WINDOW 0x1104B608
WINDOW_API HBRUSH hBrushHeadline;
// GLOBAL: WINDOW 0x1104B074
WINDOW_API HBRUSH hBrushStipple;
// GLOBAL: WINDOW 0x1104B064
WINDOW_API HBRUSH hBrushCurrent;
// GLOBAL: WINDOW 0x1104B084
WINDOW_API HBRUSH hBrushDark;
// GLOBAL: WINDOW 0x1104B604
WINDOW_API HBRUSH hBrushGrey;
// GLOBAL: WINDOW 0x1104B584
WINDOW_API HFONT hFontUrl;
// GLOBAL: WINDOW 0x1104B638
WINDOW_API HFONT hFontText;
// GLOBAL: WINDOW 0x1104B078
WINDOW_API HFONT hFontHeadline;
// GLOBAL: WINDOW 0x1104B588
WINDOW_API HINSTANCE hInstanceWindow;
// GLOBAL: WINDOW 0x1104B644
WINDOW_API UBOOL GNotify=0;
// GLOBAL: WINDOW 0x1104B648
WCoolButton* WCoolButton::GlobalCoolButton=NULL;
// GLOBAL: WINDOW 0x1104B58C
WINDOW_API UINT WindowMessageOpen;
// GLOBAL: WINDOW 0x1104B580
WINDOW_API UINT WindowMessageMouseWheel;
// GLOBAL: WINDOW 0x1104B5A0
WINDOW_API NOTIFYICONDATA NID;

// FUNCTION: WINDOW 0x11026860
IMPLEMENT_PACKAGE(Window)

/*-----------------------------------------------------------------------------
	UWindowManager.
-----------------------------------------------------------------------------*/

// Registers the window classes, owns the shared brushes and fonts, and
// deletes the windows that asked for it.
class UWindowManager : public USubsystem
{
	DECLARE_CLASS(UWindowManager,UObject,CLASS_Transient,Window);

	// Constructor.
	// FUNCTION: WINDOW 0x11026940
	UWindowManager()
	{
		guard(UWindowManager::UWindowManager);

		InitCommonControls();

		hInstanceWindow = hInstance;

		// Register the window classes.
		IMPLEMENT_WINDOWSUBCLASS(WListBox,TEXT("LISTBOX"));
		IMPLEMENT_WINDOWSUBCLASS(WItemBox,TEXT("LISTBOX"));
		IMPLEMENT_WINDOWSUBCLASS(WLabel,TEXT("STATIC"));
		IMPLEMENT_WINDOWSUBCLASS(WEdit,TEXT("EDIT"));
		IMPLEMENT_WINDOWSUBCLASS(WComboBox,TEXT("COMBOBOX"));
		IMPLEMENT_WINDOWSUBCLASS(WEditTerminal,TEXT("EDIT"));
		IMPLEMENT_WINDOWSUBCLASS(WButton,TEXT("BUTTON"));
		IMPLEMENT_WINDOWSUBCLASS(WCoolButton,TEXT("BUTTON"));
		IMPLEMENT_WINDOWSUBCLASS(WUrlButton,TEXT("BUTTON"));
		IMPLEMENT_WINDOWSUBCLASS(WTrackBar,TRACKBAR_CLASS);
		IMPLEMENT_WINDOWSUBCLASS(WProgressBar,PROGRESS_CLASS);
		IMPLEMENT_WINDOWCLASS(WTerminal,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WLog,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WPasswordDialog,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WTextScrollerDialog,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WProperties,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WObjectProperties,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WConfigProperties,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WClassProperties,CS_DBLCLKS);
		IMPLEMENT_WINDOWCLASS(WWizardDialog,0);
		IMPLEMENT_WINDOWCLASS(WWizardPage,0);
		IMPLEMENT_WINDOWCLASS(WDragInterceptor,CS_DBLCLKS);

		// Solid brushes.
		hBrushBlack    = CreateSolidBrush( RGB(0,0,0) );
		hBrushWhite    = CreateSolidBrush( RGB(255,255,255) );
		hBrushOffWhite = CreateSolidBrush( RGB(224,224,224) );
		hBrushHeadline = CreateSolidBrush( RGB(200,200,200) );
		hBrushCurrent  = CreateSolidBrush( RGB(0,0,128) );
		hBrushDark     = CreateSolidBrush( RGB(64,64,64) );
		hBrushGrey     = CreateSolidBrush( RGB(128,128,128) );

		// The stipple brush: a checkerboard.
		WORD Pat[8];
		for( INT i=0; i<8; i++ )
			Pat[i] = (WORD)(0x5555 << (i&1));
		HBITMAP Bitmap = CreateBitmap( 8, 8, 1, 1, &Pat );
#line 162
		check(Bitmap);
		hBrushStipple = CreatePatternBrush( Bitmap );
		DeleteObject( Bitmap );

		// Fonts.
		HDC hDC       = GetDC( NULL );
		hFontText     = CreateFont( -MulDiv(9,GetDeviceCaps(hDC,LOGPIXELSY),72), 0, 0, 0, 0, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, TEXT("Arial") );
		hFontUrl      = CreateFont( -MulDiv(9,GetDeviceCaps(hDC,LOGPIXELSY),72), 0, 0, 0, 0, 0, 1, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, TEXT("Arial") );
		hFontHeadline = CreateFont( -MulDiv(15,GetDeviceCaps(hDC,LOGPIXELSY),72), 0, 0, FW_BOLD, 1, 1, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, TEXT("Arial") );
		ReleaseDC( NULL, hDC );

		// Messages of our own.
		WindowMessageOpen       = RegisterWindowMessageX( TEXT("UnrealOpen") );
		WindowMessageMouseWheel = RegisterWindowMessageX( TEXT("MSWHEEL_ROLLMSG") );

		unguard;
	}

	// FExec interface.
	// FUNCTION: WINDOW 0x11027090
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar )
	{
		return 0;
	}

	// UObject interface.
	// FUNCTION: WINDOW 0x110270B0
	void Serialize( FArchive& Ar )
	{
		guard(UWindowManager::Serialize);
		Super::Serialize( Ar );
		for( INT i=0; i<WWindow::_Windows.Num(); i++ )
			WWindow::_Windows(i)->Serialize( Ar );
		for( i=0; i<WWindow::_DeleteWindows.Num(); i++ )
			WWindow::_DeleteWindows(i)->Serialize( Ar );
		unguard;
	}
	// FUNCTION: WINDOW 0x11027190
	void Destroy()
	{
		guard(UWindowManager::Destroy);
		Super::Destroy();
#line 203
		check(GWindowManager==this);
		GWindowManager = NULL;
		if( !GIsCriticalError )
			Tick( 0.0 );
		WWindow::_Windows.Empty();
		WWindow::_DeleteWindows.Empty();
		WProperties::PropertiesWindows.Empty();
		unguard;
	}

	// USubsystem interface.
	// FUNCTION: WINDOW 0x11027300
	void Tick( FLOAT DeltaTime )
	{
		guard(UWindowManager::Tick);
		while( WWindow::_DeleteWindows.Num() )
		{
			WWindow* W = WWindow::_DeleteWindows( 0 );
			delete W;
#line 221
			check(WWindow::_DeleteWindows.FindItemIndex(W)==INDEX_NONE);
		}
		unguard;
	}
};
IMPLEMENT_CLASS(UWindowManager);

/*-----------------------------------------------------------------------------
	Functions.
-----------------------------------------------------------------------------*/

// Loads a .bmp file into a device bitmap.
// FUNCTION: WINDOW 0x11027550
WINDOW_API HBITMAP LoadFileToBitmap( const TCHAR* Filename, INT& SizeX, INT& SizeY )
{
	guard(LoadFileToBitmap);
	TArray<BYTE> Bitmap;
	if( appLoadFileToArray(Bitmap,Filename) )
	{
		HDC               hDC = GetDC( NULL );
		BITMAPFILEHEADER* FH  = (BITMAPFILEHEADER*)&Bitmap(0);
		BITMAPINFO*       BM  = (BITMAPINFO*)(FH+1);
		BITMAPINFOHEADER* IH  = (BITMAPINFOHEADER*)(FH+1);
		RGBQUAD*          RQ  = (RGBQUAD*)(IH+1);
		BYTE*             BY  = (BYTE*)(RQ+(1<<IH->biBitCount));
		SizeX                 = IH->biWidth;
		SizeY                 = IH->biHeight;
		HBITMAP           hBitmap = CreateDIBitmap( hDC, IH, CBM_INIT, BY, BM, DIB_RGB_COLORS );
		ReleaseDC( NULL, hDC );
		return hBitmap;
	}
	return NULL;
	unguard;
}

// Creates the window manager.
// FUNCTION: WINDOW 0x11027780
WINDOW_API void InitWindowing()
{
	guard(InitWindowing);
	GWindowManager = new UWindowManager;
	GWindowManager->AddToRoot();
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
