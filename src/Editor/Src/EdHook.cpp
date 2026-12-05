/*=============================================================================
	EdHook.cpp: the editor's interface to the Visual Basic front end, and
	the engine's subsystems for the editor.
=============================================================================*/

#define STRICT
#include <windows.h>
#include <shlobj.h>
#include <oleauto.h>
#include "EditorPrivate.h"
#include "Window.h"
#include "UnRender.h"
#include <ddraw.h>
#include "..\..\Core\Inc\UnMsg.h"

// What the front end and the engine thread exchange.
HANDLE			hEngineThreadStarted;
HANDLE			hEngineThread;
HWND			hWndEngine;
DWORD			EngineThreadId;
DLL_EXPORT FStringOutputDevice* GetPropResult;
const TCHAR*	GTopic;
const TCHAR*	GItem;
const TCHAR*	GValue;
TCHAR*			GCommand;

// The front end's windows.
HWND hWndCallback, hWndMain;
UEngine* Engine;

// Memory allocator.
#include "..\..\Core\Inc\FMallocWindows.h"
FMallocWindows Malloc;

// Log file.
#include "..\..\Core\Inc\FOutputDeviceFile.h"
FOutputDeviceFile Log;

// Error handler.
#include "..\..\Core\Inc\FOutputDeviceWindowsError.h"
FOutputDeviceWindowsError Error;

// Feedback.
#include "..\..\Core\Inc\FFeedbackContextWindows.h"
FFeedbackContextWindows Warn;

// File manager.
#include "..\..\Core\Inc\FFileManagerWindows.h"
FFileManagerWindows FileManager;

// Config.
#include "..\..\Core\Inc\FConfigCacheIni.h"

/*-----------------------------------------------------------------------------
	Engine startup, shared with the launcher.
-----------------------------------------------------------------------------*/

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
// FUNCTION: EDITOR 0x1021FDC0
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
// FUNCTION: EDITOR 0x1021FE40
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
// FUNCTION: EDITOR 0x1021FF80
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
// FUNCTION: EDITOR 0x102200C0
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

#define IDDIALOG_Splash 0
#include "UnEngineWin.h"

/*-----------------------------------------------------------------------------
	Registry.
-----------------------------------------------------------------------------*/

//
// Whether the installer did a full install. Nothing calls it.
//
// FUNCTION: EDITOR 0x10220660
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
// FUNCTION: EDITOR 0x10220810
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


extern "C" HINSTANCE hInstance;

DWORD WINAPI EngineThread( void* Parameter );
LRESULT CALLBACK VbWindowProc( HWND Window, UINT Message, WPARAM WParam, LPARAM LParam );

enum
{
	WM_ED_EXEC    = WM_USER+923,
	WM_ED_SETPROP = WM_USER+924,
	WM_ED_GETPROP = WM_USER+925,
};

enum
{
	EDC_Browse = 1,
	EDC_UseCurrent = 2,
};

#define EDHOOK_API extern "C" DLL_EXPORT

/*-----------------------------------------------------------------------------
	Editor hooks.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x10220910
void UEditorEngine::NotifyDestroy( void* Source )
{
	guard(UEditorEngine::NotifyDestroy);
	if( Source==ActorProperties )
		ActorProperties = NULL;
	if( Source==LevelProperties )
		LevelProperties = NULL;
	if( Source==Preferences )
		Preferences = NULL;
	if( Source==UseDest )
		UseDest = NULL;
	unguard;
}

// FUNCTION: EDITOR 0x10220A10
void UEditorEngine::NotifyPreChange( void* Source )
{
	guard(UEditorEngine::NotifyPreChange);
	Trans->Begin( TEXT("Edit Properties") );
	unguard;
}

// FUNCTION: EDITOR 0x10220AD0
void UEditorEngine::NotifyPostChange( void* Source )
{
	guard(UEditorEngine::NotifyPostChange);
	Trans->End();
	if( Source==Preferences )
	{
		GCache.Flush();
		for( TObjectIterator<UViewport> It; It; ++It )
			It->Actor->FovAngle = FovAngleDegrees;
	}
	RedrawLevel(Level);
	unguard;
}

// GLOBAL: EDITOR 0x10391738
AUTOREGISTER_TOPIC(TEXT("Obj"),ObjTopicHandler);

// FUNCTION: EDITOR 0x10220DE0
void ObjTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ObjTopicHandler::Get);
	if( ParseCommand(&Item,TEXT("QUERY")) )
	{
		// The names of a class's objects, in a package, a group or anywhere.
		UClass* Class;
		if( ParseObject<UClass>(Item,TEXT("TYPE="),Class,ANY_PACKAGE) )
		{
			UPackage* BasePackage;
			UPackage* RealPackage;
			TArray<UObject*> Results;
			if( !ParseObject<UPackage>( Item, TEXT("PACKAGE="), BasePackage, NULL ) )
			{
				for( FObjectIterator It; It; ++It )
					if( It->IsA(Class) )
						Results.AddItem( *It );
			}
			else if( !ParseObject<UPackage>( Item, TEXT("GROUP="), RealPackage, BasePackage ) )
			{
				for( FObjectIterator It; It; ++It )
					if( It->IsA(Class) && It->IsIn(BasePackage) )
						Results.AddItem( *It );
			}
			else
			{
				for( FObjectIterator It; It; ++It )
					if( It->IsA(Class) && It->IsIn(RealPackage) )
						Results.AddItem( *It );
			}
			for( INT i=0; i<Results.Num(); i++ )
			{
				if( i )
					Ar.Log( TEXT(" ") );
				Ar.Log( Results(i)->GetName() );
			}
		}
	}
	else if( ParseCommand(&Item,TEXT("PACKAGES")) )
	{
		// The top-level packages holding objects of a class.
		UClass* Class;
		if( ParseObject<UClass>(Item,TEXT("CLASS="),Class,ANY_PACKAGE) )
		{
			TArray<UObject*> List;
			for( FObjectIterator It; It; ++It )
			{
				if( It->IsA(Class) && It->GetOuter()!=UObject::GetTransientPackage() )
				{
#line 159
					check(It->GetOuter());
#line 404
					for( UObject* TopParent=It->GetOuter(); TopParent->GetOuter()!=NULL; TopParent=TopParent->GetOuter() );
					if( Cast<UPackage>(TopParent) )
						List.AddUniqueItem( TopParent );
				}
			}
			for( INT i=0; i<List.Num(); i++ )
			{
				if( i )
					Ar.Log( TEXT(",") );
				Ar.Log( List(i)->GetName() );
			}
		}
	}
	else if( ParseCommand(&Item,TEXT("DELETE")) )
	{
		// Deletes an object nothing refers to.
		UPackage* Pkg=ANY_PACKAGE;
		UClass*   Class;
		UObject*  Object;
		ParseObject<UPackage>( Item, TEXT("PACKAGE="), Pkg, NULL );
		if
		(	!ParseObject<UClass>( Item,TEXT("CLASS="), Class, ANY_PACKAGE )
		||	!ParseObject(Item,TEXT("OBJECT="),Class,Object,Pkg) )
			Ar.Logf( TEXT("Object not found") );
		else if( UObject::IsReferenced( Object, RF_Native | RF_Public, 0 ) )
			Ar.Logf( TEXT("%s is in use"), Object->GetFullName() );
		else
			delete Object;
	}
	else if( ParseCommand(&Item,TEXT("GROUPS")) )
	{
		// The groups in a package that hold objects of a class.
		UClass* Class;
		UPackage* Pkg;
		if
		(	ParseObject<UPackage>(Item,TEXT("PACKAGE="),Pkg,NULL)
		&&	ParseObject<UClass>(Item,TEXT("CLASS="),Class,ANY_PACKAGE) )
		{
			TArray<UObject*> List;
			for( FObjectIterator It; It; ++It )
				if( It->IsA(Class) && It->GetOuter() && It->GetOuter()->GetOuter()==Pkg )
					List.AddUniqueItem( It->GetOuter() );
			for( INT i=0; i<List.Num(); i++ )
			{
				if( i )
					Ar.Log( TEXT(",") );
				Ar.Log( List(i)->GetName() );
			}
		}
	}
	else if( ParseCommand(&Item,TEXT("BROWSECLASS")) )
	{
		Ar.Log( GEditor->BrowseClass->GetName() );
	}
	unguard;
}

// FUNCTION: EDITOR 0x102224C0
void ObjTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{
	guard(ObjTopicHandler::Set);
	if( ParseCommand(&Item,TEXT("NOTECURRENT")) )
	{
		// Puts the object the browser picked into the property being edited.
		UClass* Class;
		UObject* Object;
		if
		(	GEditor->UseDest
		&&	ParseObject<UClass>( Data, TEXT("CLASS="), Class, ANY_PACKAGE )
		&&	ParseObject( Data, TEXT("OBJECT="), Class, Object, ANY_PACKAGE ) )
		{
			TCHAR Temp[256];
			appSprintf( Temp, TEXT("%s'%s'"), Object->GetClass()->GetName(), Object->GetName() );
			GEditor->UseDest->SetValue( Temp );
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x102226C0
void UEditorEngine::NotifyExec( void* Source, const TCHAR* Cmd )
{
	guard(UEditorEngine::NotifyExec);
	if( ParseCommand(&Cmd,TEXT("BROWSECLASS")) )
	{
		ParseObject( Cmd, TEXT("CLASS="), BrowseClass, ANY_PACKAGE );
		UseDest = (WProperties*)Source;
		EdCallback( EDC_Browse, 1 );
	}
	else if( ParseCommand(&Cmd,TEXT("USECURRENT")) )
	{
		ParseObject( Cmd, TEXT("CLASS="), BrowseClass, ANY_PACKAGE );
		UseDest = (WProperties*)Source;
		EdCallback( EDC_UseCurrent, 1 );
	}
	unguard;
}

// FUNCTION: EDITOR 0x10222860
void UEditorEngine::UpdatePropertiesWindows()
{
	guard(UEditorEngine::UpdatePropertiesWindow);
	if( ActorProperties )
	{
		TArray<UObject*> Selected;
		for( INT Index=0; Index<Level->Actors.Num(); Index++ )
		{
			if( Level->Actors(Index) && Level->Actors(Index)->bSelected )
				Selected.AddItem( Level->Actors(Index) );
		}
		ActorProperties->Root.SetObjects( &Selected(0), Selected.Num() );
	}
	for( INT Index=0; Index<WProperties::PropertiesWindows.Num(); Index++ )
	{
		WProperties* Properties = WProperties::PropertiesWindows(Index);
		if( Properties!=ActorProperties && Properties!=Preferences )
			Properties->ForceRefresh();
	}
	unguard;
}

// FUNCTION: EDITOR 0x10222BB0
UBOOL UEditorEngine::HookExec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UEditorEngine::HookExec);
	if( ParseCommand(&Cmd,TEXT("PLAYMAP")) )
	{
		// Saves the map and plays it in the game.
		TCHAR Parms[256];
		Exec( TEXT("MAP SAVE FILE=..\\Maps\\Autoplay.dsm"), Ar );
		appSprintf( Parms, TEXT("Autoplay.dsm HWND=%i %s"), (INT)hWndMain, GameCommandLine );
		appLaunchURL( GFileManager->FileSize(TEXT("DS9.exe"))>0 ? TEXT("DS9.exe") : TEXT("DS9.exe"), Parms );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("APP")) )
	{
		// The front end's progress controls.
		if( ParseCommand(&Cmd,TEXT("SET")) )
		{
			Parse( Cmd, TEXT("PROGRESSBAR="),  Warn.hWndProgressBar );
			Parse( Cmd, TEXT("PROGRESSTEXT="), Warn.hWndProgressText );
			return 1;
		}
		else return 0;
	}
	else if( ParseCommand(&Cmd,TEXT("ACTORPROPERTIES")) )
	{
		if( !ActorProperties )
		{
			ActorProperties = new WObjectProperties( TEXT("ActorProperties"), CPF_Edit, TEXT(""), NULL, 1 );
			ActorProperties->OpenWindow( (HWND)hWndMain );
			ActorProperties->SetNotifyHook( GEditor );
		}
		UpdatePropertiesWindows();
		ActorProperties->Show(1);
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("PREFERENCES")) )
	{
		if( !Preferences )
		{
			Preferences = new WConfigProperties( TEXT("Preferences"), LocalizeGeneral("AdvancedOptionsTitle",TEXT("Window")) );
			Preferences->OpenWindow( (HWND)hWndMain );
			Preferences->SetNotifyHook( GEditor );
			Preferences->ForceRefresh();
		}
		Preferences->Show(1);
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("LEVELPROPERTIES")) )
	{
		if( !LevelProperties )
		{
			LevelProperties = new WObjectProperties( TEXT("LevelProperties"), CPF_Edit, TEXT("Level Properties"), NULL, 1 );
			LevelProperties->OpenWindow( (HWND)hWndMain );
			LevelProperties->SetNotifyHook( GEditor );
		}
		LevelProperties->Root.SetObjects( (UObject**)&Level->Actors(0), 1 );
		LevelProperties->Show(1);
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("TEXTUREPROPERTIES")) )
	{
		UTexture* Texture;
		if( ParseObject<UTexture>( Cmd, TEXT("TEXTURE="), Texture, ANY_PACKAGE ) )
		{
			TCHAR Title[256];
			appSprintf( Title, TEXT("Texture %s"), Texture->GetPathName() );
			WObjectProperties* TextureProperties = new WObjectProperties( TEXT("TextureProperties"), CPF_Edit, Title, NULL, 1 );
			TextureProperties->OpenWindow( (HWND)hWndMain );
			TextureProperties->Root.SetObjects( (UObject**)&Texture, 1 );
			TextureProperties->SetNotifyHook( GEditor );
			TextureProperties->Show(1);
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("CLASSPROPERTIES")) )
	{
		UClass* Class;
		if( ParseObject<UClass>( Cmd, TEXT("Class="), Class, ANY_PACKAGE ) )
		{
			TCHAR Title[256];
			appSprintf( Title, TEXT("Default %s Properties"), Class->GetPathName() );
			WClassProperties* ClassProperties = new WClassProperties( TEXT("ClassProperties"), CPF_Edit, Title, Class );
			ClassProperties->OpenWindow( (HWND)hWndMain );
			ClassProperties->SetNotifyHook( GEditor );
			ClassProperties->ForceRefresh();
			ClassProperties->Show(1);
		}
		return 1;
	}
	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x10223940
LRESULT CALLBACK VbWindowProc( HWND Window, UINT Message, WPARAM WParam, LPARAM LParam )
{
	guard(VbWindowProc);
	if( GEditor && Message==WM_ED_EXEC )
	{
		guard(WM_USER_EXEC);
		GEditor->Exec( GCommand, *GLog );
		free(GCommand);
		return 0;
		unguard;
	}
	if( GEditor && Message==WM_ED_GETPROP )
	{
		guard(WM_USER_GETPROP);
		*GetPropResult = FStringOutputDevice(TEXT(""));
		GEditor->Get( GTopic, GItem, *GetPropResult );
		return 0;
		unguard;
	}
	if( GEditor && Message==WM_ED_SETPROP )
	{
		guard(WM_USER_SETPROP);
		GEditor->Set( GTopic, GItem, GValue );
		return 0;
		unguard;
	}
	guard(DefaultWindowProc);
	return DefWindowProc( Window, Message, WParam, LParam );
	unguard;
	unguard;
}

// The editor engine's thread: starts the engine, runs it until the front
// end quits, then shuts it down.
// FUNCTION: EDITOR 0x10224270
DWORD WINAPI EngineThread( void* Parameter )
{
	try
	{
		GIsStarted = 1;

		// The window the front end's requests arrive at.
		hWndEngine = CreateWindowEx( 0, TEXT("VbWindowProc"), TEXT("VbWindowProc"), 0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL );
#line 405
		check(hWndEngine);

		// Start up.
		GLazyLoad     = 1;
		GIsEditor     = 1;
		GIsServer     = 1;
		GIsClient     = 1;
		GIsScriptable = 0;
		GIsGuarded    = 1;
		appStrcpy( Log.Filename, TEXT("Editor.log") );
		appInit( TEXT("Unreal"), GetCommandLine(), &Malloc, &Log, &Error, &Warn, &FileManager, FConfigCacheIni::Factory, 1 );
		GetPropResult = new FStringOutputDevice;
		InitWindowing();
		GLogWindow = new WLog( Log.Filename, Log.LogAr, TEXT("Log") );
		GLogWindow->OpenWindow( 1, 0 );
		Engine = InitEngine();
		UInput::StaticInitInput();
		SetEvent( hEngineThreadStarted );

		// Run.
		MainLoop( Engine );

		// Shut down.
		GFileManager->Delete( TEXT("Running.ini"), 0, 0 );
		GExec = NULL;
		appPreExit();
		if( GLogWindow )
			delete GLogWindow;
		GLogWindow = NULL;
		GLogHook = NULL;
		*GetPropResult = FStringOutputDevice();
		GIsGuarded = 0;
	}
	catch( ... )
	{
		Error.HandleError();
	}
	appExit();
	GIsStarted = 0;
	return 0;
}

// FUNCTION: EDITOR 0x10232920
void UEditorEngine::EdCallback( DWORD Code, UBOOL Send )
{
	guard(UEditorEngine::EdCallback);
	if( hWndCallback )
	{
		if( Send )
			SendMessage( hWndCallback, WM_CHAR, Code+' ', 0 );
		else
			PostMessage( hWndCallback, WM_CHAR, Code+' ', 0 );
	}
	unguard;
}

// FUNCTION: EDITOR 0x10232A10
EDHOOK_API void STDCALL EdInitServer( HWND Main, HWND Callback )
{
	try
	{
		hWndCallback = Callback;
		hWndMain = Main;

		WNDCLASS Cls;
		memset( &Cls, 0, sizeof(Cls) );
		Cls.lpfnWndProc = VbWindowProc;
		Cls.hInstance = hInstance;
		Cls.lpszClassName = TEXT("VbWindowProc");
#line 499
		verify(RegisterClass( &Cls ));
		hEngineThreadStarted = CreateEvent( NULL, 0, 0, NULL );
		hEngineThread = CreateThread( NULL, 0, EngineThread, NULL, 0, &EngineThreadId );
#line 503
		check(EngineThreadId!=-1);
		WaitForSingleObject( hEngineThreadStarted, INFINITE );
	}
	catch( ... )
	{
		Error.HandleError();
		appRequestExit( 1 );
	}
}

// FUNCTION: EDITOR 0x10232B80
EDHOOK_API void STDCALL EdExitServer()
{
	try
	{
#line 511
		verify(TCHAR_CALL_OS(PostThreadMessage(EngineThreadId,WM_QUIT,0,0),PostThreadMessageA(EngineThreadId,WM_QUIT,0,0)));
		WaitForSingleObject( hEngineThread, INFINITE );
	}
	catch( ... )
	{
		Error.HandleError();
		appRequestExit( 1 );
	}
}

// FUNCTION: EDITOR 0x10232C40
EDHOOK_API void STDCALL EdExec( const ANSICHAR* Command )
{
	try
	{
		INT Length = strlen(Command);
		GCommand = (TCHAR*)malloc( Length+1 );
		for( INT Index=0; Index<Length; Index++ )
		{
			TCHAR Character = Command[Index];
			GCommand[Index] = Character;
		}
		GCommand[Length] = 0;
		SendMessage( hWndEngine, WM_ED_EXEC, 0, 0 );
	}
	catch( ... )
	{
		Error.HandleError();
		appRequestExit( 1 );
	}
}

// FUNCTION: EDITOR 0x10232D60
EDHOOK_API void STDCALL EdSetProp( const ANSICHAR* Topic, const ANSICHAR* Item, const TCHAR* Value )
{
	try
	{
		GTopic = appFromAnsi( Topic );
		GItem = appFromAnsi( Item );
		GValue = Value;
		SendMessage( hWndEngine, WM_ED_SETPROP, 0, 0 );
	}
	catch( ... )
	{
		Error.HandleError();
		appRequestExit( 1 );
	}
}

// FUNCTION: EDITOR 0x10232E40
EDHOOK_API BSTR STDCALL EdGetProp( const ANSICHAR* Topic, const ANSICHAR* Item )
{
	try
	{
		GTopic = appFromAnsi( Topic );
		GItem = appFromAnsi( Item );
		SendMessage( hWndEngine, WM_ED_GETPROP, 0, 0 );
		return SysAllocStringByteLen( **GetPropResult, GetPropResult->Len() );
	}
	catch( ... )
	{
		Error.HandleError();
		appRequestExit( 1 );
	}
	return SysAllocStringByteLen( "", 0 );
}

#undef EDHOOK_API
