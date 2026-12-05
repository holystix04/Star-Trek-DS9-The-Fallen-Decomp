/*=============================================================================
	UnVcWin32.cpp: Core's Windows code (Visual C++ build).
=============================================================================*/

#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>
#include <float.h>
#include <time.h>
#include <io.h>
#include <direct.h>
#include <errno.h>
#include <sys/stat.h>
#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	Exiting and errors.
-----------------------------------------------------------------------------*/

// Asks the main loop to end, or ends the process at once if Force.
// (338 names this guard appForceExit.)
// FUNCTION: CORE 0x1016AA90
CORE_API void appRequestExit( UBOOL Force )
{
	guard(appForceExit);
	debugf( TEXT("appRequestExit(%i)"), Force );
	if( Force )
	{
		// Config is not flushed.
		ExitProcess( 1 );
	}
	else
	{
		PostQuitMessage( 0 );
		GIsRequestingExit = 1;
	}
	unguard;
}

// Windows' message for an error code (0: the last error), on one line.
// FUNCTION: CORE 0x1016AB40
CORE_API const TCHAR* appGetSystemErrorMessage( INT Error )
{
	guard(appGetSystemErrorMessage);
	static TCHAR Msg[1024];
	*Msg = 0;
	if( Error==0 )
		Error = GetLastError();
	FormatMessage( FORMAT_MESSAGE_FROM_SYSTEM, NULL, Error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), Msg, 1024, NULL );
	if( appStrchr(Msg,'\r') )
		*appStrchr(Msg,'\r')=0;
	if( appStrchr(Msg,'\n') )
		*appStrchr(Msg,'\n')=0;
	return Msg;
	unguard;
}

/*-----------------------------------------------------------------------------
	USystem.
-----------------------------------------------------------------------------*/

// For DEBUG RECURSE: overflows the stack.
#pragma warning (disable : 4717)
// FUNCTION: CORE 0x1016B290
static void Recurse()
{
	guard(Recurse);
	Recurse();
	unguard;
}

// FUNCTION: CORE 0x1016AC30
USystem::USystem()
:	SavePath		( E_NoInit )
,	MP3Path			( E_NoInit )
,	CachePath		( E_NoInit )
,	CacheExt		( E_NoInit )
,	Paths			( E_NoInit )
,	DebugFilters	( E_NoInit )
,	Suppress		( E_NoInit )
{}

// FUNCTION: CORE 0x1016AC50
void USystem::StaticConstructor()
{
	guard(USystem::StaticConstructor);
	new(GetClass(),TEXT("PurgeCacheDays"),      RF_Public)UIntProperty   (CPP_PROPERTY(PurgeCacheDays    ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("SavePath"),            RF_Public)UStrProperty   (CPP_PROPERTY(SavePath          ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("MP3Path"),             RF_Public)UStrProperty   (CPP_PROPERTY(MP3Path           ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("CachePath"),           RF_Public)UStrProperty   (CPP_PROPERTY(CachePath         ), TEXT("Options"), CPF_Config );
	new(GetClass(),TEXT("CacheExt"),            RF_Public)UStrProperty   (CPP_PROPERTY(CacheExt          ), TEXT("Options"), CPF_Config );

	UArrayProperty* A = new(GetClass(),TEXT("Paths"),RF_Public)UArrayProperty( CPP_PROPERTY(Paths), TEXT("Options"), CPF_Config );
	A->Inner = new(A,TEXT("StrProperty0"),RF_Public)UStrProperty;

	UArrayProperty* D = new(GetClass(),TEXT("DebugFilters"),RF_Public)UArrayProperty( CPP_PROPERTY(DebugFilters), TEXT("Options"), CPF_Config );
	D->Inner = new(D,TEXT("StrProperty0"),RF_Public)UStrProperty;

	UArrayProperty* B = new(GetClass(),TEXT("Suppress"),RF_Public)UArrayProperty( CPP_PROPERTY(Suppress), TEXT("Options"), CPF_Config );
	B->Inner = new(B,TEXT("NameProperty0"),RF_Public)UNameProperty;
	unguard;
}

// FUNCTION: CORE 0x1016AFB0
UBOOL USystem::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	if( ParseCommand(&Cmd,TEXT("MEMSTAT")) )
	{
		MEMORYSTATUS B; B.dwLength = sizeof(B);
		GlobalMemoryStatus(&B);
		Ar.Logf( TEXT("Memory available: Phys=%iK Pagef=%iK Virt=%iK"), B.dwAvailPhys/1024, B.dwAvailPageFile/1024, B.dwAvailVirtual/1024 );
		Ar.Logf( TEXT("Memory load = %i%%"), B.dwMemoryLoad );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("CONFIGHASH")) )
	{
		GConfig->Dump( Ar );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("EXIT")) || ParseCommand(&Cmd,TEXT("QUIT")) )
	{
		Ar.Log( TEXT("Closing by request") );
		appRequestExit( 0 );
		return 1;
	}
	else if( ParseCommand( &Cmd, TEXT("RELAUNCH") ) )
	{
		debugf( TEXT("Relaunch: %s"), Cmd );
		GConfig->Flush( 0 );
		TCHAR ThisFile[256];
		GetModuleFileName( NULL, ThisFile, ARRAY_COUNT(ThisFile) );
		ShellExecute( NULL, TEXT("open"), ThisFile, Cmd, appBaseDir(), SW_SHOWNORMAL );
		appRequestExit( 0 );
		return 1;
	}
	else if( ParseCommand( &Cmd, TEXT("DEBUG") ) )
	{
		if( ParseCommand(&Cmd,TEXT("CRASH")) )
		{
			appErrorf( TEXT("%s"), TEXT("Unreal crashed at your request") );
			return 1;
		}
		else if( ParseCommand( &Cmd, TEXT("GPF") ) )
		{
			Ar.Log( TEXT("Unreal crashing with voluntary GPF") );
			*(int *)NULL = 123;
			return 1;
		}
		else if( ParseCommand( &Cmd, TEXT("RECURSE") ) )
		{
			Ar.Logf( TEXT("Recursing") );
			Recurse();
			return 1;
		}
		else if( ParseCommand( &Cmd, TEXT("EATMEM") ) )
		{
			Ar.Log( TEXT("Eating up all available memory") );
			while( 1 )
			{
				void* Eat = appMalloc(65536,TEXT("EatMem"));
				memset( Eat, 0, 65536 );
			}
			return 1;
		}
		else return 0;
	}
	else return 0;
}

IMPLEMENT_CLASS(USystem);

/*-----------------------------------------------------------------------------
	Clipboard.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1016B3A0
CORE_API void appClipboardCopy( const TCHAR* Str )
{
	guard(appClipboardCopy);
	if( OpenClipboard(GetActiveWindow()) )
	{
#line 275
		verify(EmptyClipboard());
		TCHAR* Data = (TCHAR*)GlobalAlloc( GMEM_DDESHARE, sizeof(TCHAR)*(appStrlen(Str)+1) );
		appStrcpy( Data, Str );
#line 290
		verify(SetClipboardData( GUnicode ? CF_UNICODETEXT : CF_TEXT, Data ));
#line 292
		verify(CloseClipboard());
	}
	unguard;
}

// FUNCTION: CORE 0x1016B4C0
CORE_API FString appClipboardPaste()
{
	guard(appClipboardPaste);
	FString Result;
	if( OpenClipboard(GetActiveWindow()) )
	{
		void* V = NULL;
		if( GUnicode && GUnicodeOS )
		{
			V = GetClipboardData( CF_UNICODETEXT );
			if( V )
				Result = (TCHAR*)V;
		}
		if( !V )
		{
			V = GetClipboardData( CF_TEXT );
			if( V )
			{
				ANSICHAR* ACh = (ANSICHAR*)V;
				INT i;
				for( i=0; ACh[i]; i++ );
				TArray<TCHAR> Ch(i+1);
				for( i=0; i<Ch.Num(); i++ )
					Ch(i)=FromAnsi(ACh[i]);
				Result = &Ch(0);
			}
		}
		if( !V )
			Result = TEXT("");
#line 331
		verify(CloseClipboard());
	}
	else Result=TEXT("");
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	DLLs.
-----------------------------------------------------------------------------*/

// Loads one DLL by name (inlined at each use).
// DISCARDED: CORE
static void* GetDllHandleHelper( const TCHAR* Filename )
{
	return LoadLibrary( Filename );
}

// Loads a library, trying Filename, then with the DLL extension, then the
// same prefixed with this build's name.
// FUNCTION: CORE 0x1016B7F0
CORE_API void* appGetDllHandle( const TCHAR* Filename )
{
	guard(appGetDllHandle);
#line 353
	check(Filename);
	void* Result = GetDllHandleHelper( Filename );
	if( !Result )
		Result = GetDllHandleHelper( *(FString(Filename) + DLLEXT) );
	if( !Result )
		Result = GetDllHandleHelper( *(US + TEXT("_") + Filename + DLLEXT) );
	return Result;
	unguard;
}

// FUNCTION: CORE 0x1016BA50
CORE_API void appFreeDllHandle( void* DllHandle )
{
	guard(appFreeDllHandle);
#line 371
	check(DllHandle);
	FreeLibrary( (HMODULE)DllHandle );
	unguard;
}

// FUNCTION: CORE 0x1016BAE0
CORE_API void* appGetDllExport( void* DllHandle, const TCHAR* ProcName )
{
	guard(appGetDllExport);
#line 384
	check(DllHandle);
#line 385
	check(ProcName);
	return (void*)GetProcAddress( (HMODULE)DllHandle, TCHAR_TO_ANSI(ProcName) );
	unguard;
}

// FUNCTION: CORE 0x1016BB90
CORE_API void appDebugMessagef( const TCHAR* Fmt, ... )
{
	TCHAR TempStr[4096]=TEXT("");
	GET_VARARGS( TempStr, ARRAY_COUNT(TempStr), Fmt );
	guard(appDebugMessagef);
	MessageBox(NULL,TempStr,TEXT("appDebugMessagef"),MB_OK);
	unguard;
}

/*-----------------------------------------------------------------------------
	Time.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1016BBF0
CORE_API void appSleep( FLOAT Seconds )
{
	guard(appSleep);
	Sleep( (DWORD)(Seconds * 1000.0) );
	unguard;
}

// FUNCTION: CORE 0x1016BC10
CORE_API void appSystemTime( INT& Year, INT& Month, INT& DayOfWeek, INT& Day, INT& Hour, INT& Min, INT& Sec, INT& MSec )
{
	guard(appSystemTime);
	SYSTEMTIME st;
	GetLocalTime( &st );
	Year		= st.wYear;
	Month		= st.wMonth;
	DayOfWeek	= st.wDayOfWeek;
	Day			= st.wDay;
	Hour		= st.wHour;
	Min			= st.wMinute;
	Sec			= st.wSecond;
	MSec		= st.wMilliseconds;
	unguard;
}

// Seconds by GetTickCount, kept wrapping-safe.
// FUNCTION: CORE 0x1016BCA0
CORE_API FTime appSecondsSlow()
{
	static INT LastTickCount=0;
	static DOUBLE TickCount=0.0;
	INT ThisTickCount = GetTickCount();
	TickCount += (ThisTickCount-LastTickCount) / 1000.0;
	LastTickCount = ThisTickCount;
	return TickCount;
}

/*-----------------------------------------------------------------------------
	Launching.
-----------------------------------------------------------------------------*/

// Opens a URL with its program, returning at once.
// FUNCTION: CORE 0x1016BCE0
CORE_API void appLaunchURL( const TCHAR* URL, const TCHAR* Parms, FString* Error )
{
	guard(appLaunchURL);
	debugf( NAME_Log, TEXT("LaunchURL %s %s"), URL, Parms?Parms:TEXT("") );
	INT Code = (INT)ShellExecute(NULL,TEXT("open"),URL,Parms?Parms:TEXT(""),TEXT(""),SW_SHOWNORMAL);
	if( Error )
		*Error = Code<=32 ? LocalizeError("UrlFailed") : TEXT("");
	unguard;
}

// FUNCTION: CORE 0x1016BE10
CORE_API void appCreateProc( const TCHAR* URL, const TCHAR* Parms )
{
	guard(appCreateProc);
	debugf( NAME_Log, TEXT("CreateProc %s %s"), URL, Parms );
	TCHAR CommandLine[1024];
	appSprintf( CommandLine, TEXT("%s %s"), URL, Parms );
	PROCESS_INFORMATION ProcInfo;
	SECURITY_ATTRIBUTES Attr;
	Attr.nLength = sizeof(SECURITY_ATTRIBUTES);
	Attr.lpSecurityDescriptor = NULL;
	Attr.bInheritHandle = TRUE;
	STARTUPINFO StartupInfo = { sizeof(STARTUPINFO), NULL, NULL, NULL,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
		NULL, NULL, NULL, STARTF_USESHOWWINDOW, SW_HIDE, NULL, NULL,
		NULL, NULL, NULL };
	CreateProcess( NULL, CommandLine, &Attr, &Attr, TRUE, CREATE_NEW_PROCESS_GROUP | REALTIME_PRIORITY_CLASS, NULL, NULL, &StartupInfo, &ProcInfo );
	unguard;
}

/*-----------------------------------------------------------------------------
	The download cache.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1016C340
static INT GetFileAgeDays( const TCHAR* Filename )
{
	guard(GetFileAgeDays);
	struct _stat Buf;
	INT Result = _stat(Filename,&Buf);
	if( Result==0 )
	{
		time_t CurrentTime, FileTime;
		FileTime = Buf.st_mtime;
		time( &CurrentTime );
		return (INT)(difftime(CurrentTime,FileTime) / 60 / 60 / 24);
	}
	return 0;
	unguard;
}

// Deletes temporary files, and cached ones older than PurgeCacheDays.
// FUNCTION: CORE 0x1016BF30
CORE_API void appCleanFileCache()
{
	guard(appCleanFileCache);

	guard(DeleteTemps);
	FString Temp = FString::Printf( TEXT("%s") PATH_SEPARATOR TEXT("*.tmp"), *GSys->CachePath );
	TArray<FString> Found = GFileManager->FindFiles( *Temp, 1, 0 );
	for( INT i=0; i<Found.Num(); i++ )
	{
		Temp = FString::Printf( TEXT("%s") PATH_SEPARATOR TEXT("%s"), *GSys->CachePath, *Found(i) );
		debugf( TEXT("Deleting temporary file: %s"), *Temp );
		GFileManager->Delete( *Temp );
	}
	unguard;

	guard(DeleteExpired);
	TArray<FString> Found = GFileManager->FindFiles( *(GSys->CachePath * TEXT("*") + GSys->CacheExt), 1, 0 );
	if( GSys->PurgeCacheDays )
	{
		for( INT i=0; i<Found.Num(); i++ )
		{
			FString Temp = FString::Printf( TEXT("%s") PATH_SEPARATOR TEXT("%s"), *GSys->CachePath, *Found(i) );
			INT DiffDays = GetFileAgeDays( *Temp );
			if( DiffDays > GSys->PurgeCacheDays )
			{
				debugf( TEXT("Purging outdated file from cache: %s (%i days old)"), *Temp, DiffDays );
				GFileManager->Delete( *Temp );
			}
		}
	}
	unguard;

	unguard;
}

/*-----------------------------------------------------------------------------
	Identity.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1016C390
CORE_API FGuid appCreateGuid()
{
	guard(appCreateGuid);
	FGuid Result;
#line 630
	verify( CoCreateGuid( (GUID*)&Result )==S_OK );
	return Result;
	unguard;
}

// The directory the program was started from, with its separator.
// FUNCTION: CORE 0x1016C440
CORE_API const TCHAR* appBaseDir()
{
	guard(appBaseDir);
	static TCHAR Result[256]=TEXT("");
	if( !Result[0] )
	{
		GetModuleFileName( hInstance, Result, ARRAY_COUNT(Result) );
		for( INT i=appStrlen(Result)-1; i>0; i-- )
			if( Result[i-1]==PATH_SEPARATOR[0] || Result[i-1]=='/' )
				break;
		Result[i]=0;
	}
	return Result;
	unguard;
}

// FUNCTION: CORE 0x1016C500
CORE_API const TCHAR* appComputerName()
{
	guard(appComputerName);
	static TCHAR Result[256]=TEXT("");
	if( !Result[0] )
	{
		DWORD Size=ARRAY_COUNT(Result);
		GetComputerName( Result, &Size );
		// Letters and digits only.
		for( TCHAR *c=Result, *d=Result; *c!=0; c++ )
			if( appIsAlnum(*c) )
				*d++ = *c;
		*d++ = 0;
	}
	return Result;
	unguard;
}

// FUNCTION: CORE 0x1016C570
CORE_API const TCHAR* appUserName()
{
	guard(appUserName);
	static TCHAR Result[256]=TEXT("");
	if( !Result[0] )
	{
		DWORD Size=ARRAY_COUNT(Result);
		GetUserName( Result, &Size );
		// Letters and digits only.
		for( TCHAR *c=Result, *d=Result; *c!=0; c++ )
			if( appIsAlnum(*c) )
				*d++ = *c;
		*d++ = 0;
	}
	return Result;
	unguard;
}

// The program's base name ("Unreal" for the editors).
// FUNCTION: CORE 0x1016C5E0
CORE_API const TCHAR* appPackage()
{
	guard(appPackage);
	static TCHAR Result[256]=TEXT("");
	if( !Result[0] )
	{
		TCHAR Tmp[256], *End=Tmp;
		GetModuleFileName( NULL, Tmp, ARRAY_COUNT(Tmp) );
		while( appStrchr(End,PATH_SEPARATOR[0]) )
			End = appStrchr(End,PATH_SEPARATOR[0])+1;
		while( appStrchr(End,'/') )
			End = appStrchr(End,'/')+1;
		if( appStrchr(End,'.') )
			*appStrchr(End,'.') = 0;
		if( appStricmp(End,TEXT("UnrealEd"))==0 )
			End = TEXT("Unreal");
		if( appStricmp(End,TEXT("NewEd"))==0 )
			End = TEXT("Unreal");
		appStrcpy( Result, End );
	}
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Starting up and shutting down.
-----------------------------------------------------------------------------*/

// Runs CPUID with function i (inlined wherever it is used).
// DISCARDED: CORE
static void DoCPUID( int i, DWORD *A, DWORD *B, DWORD *C, DWORD *D )
{
 	__asm
	{
		mov eax,[i]
		_emit 0x0f
		_emit 0xa2
		mov edi,[A]
		mov [edi],eax
		mov edi,[B]
		mov [edi],ebx
		mov edi,[C]
		mov [edi],ecx
		mov edi,[D]
		mov [edi],edx
		mov eax,0
		mov ebx,0
		mov ecx,0
		mov edx,0
		mov esi,0
		mov edi,0
	}
}

// FUNCTION: CORE 0x1016C720
void appPlatformPreInit()
{
	guard(appPlatformPreInit);

	guard(GetWindowsVersion);
	OSVERSIONINFO Version;
	Version.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
	GetVersionEx(&Version);
	if( Version.dwPlatformId==VER_PLATFORM_WIN32_NT )
	{
		debugf( NAME_Init, TEXT("Detected: Microsoft Windows NT %u.%u (Build: %u)"), Version.dwMajorVersion, Version.dwMinorVersion, Version.dwBuildNumber );
		GUnicodeOS = 1;
	}
	else if( Version.dwPlatformId==VER_PLATFORM_WIN32_WINDOWS && (Version.dwMajorVersion>4 || Version.dwMinorVersion>=10) )
		debugf( NAME_Init, TEXT("Detected: Microsoft Windows 98 %u.%u (Build: %u)"), Version.dwMajorVersion, Version.dwMinorVersion, Version.dwBuildNumber );
	else if( Version.dwPlatformId==VER_PLATFORM_WIN32_WINDOWS )
		debugf( NAME_Init, TEXT("Detected: Microsoft Windows 95 %u.%u (Build: %u)"), Version.dwMajorVersion, Version.dwMinorVersion, Version.dwBuildNumber );
	else
		debugf( NAME_Init, TEXT("Detected: Windows %u.%u (Build: %u)"), Version.dwMajorVersion, Version.dwMinorVersion, Version.dwBuildNumber );
	unguard;

	unguard;
}

// Ctrl+C asks to exit; a second one ends the program.
// FUNCTION: CORE 0x1016C8A0
static BOOL WINAPI CtrlCHandler( DWORD dwCtrlType )
{
	if( !GIsRequestingExit )
	{
		PostQuitMessage( 0 );
		GIsRequestingExit = 1;
	}
	else
	{
		appErrorf( TEXT("Aborted!") );
	}
	return 1;
}

// FUNCTION: CORE 0x1016C8E0
void appPlatformInit()
{
	guard(appPlatformInit);

	GSys = new USystem;
	GSys->AddToRoot();
	for( INT i=0; i<GSys->Suppress.Num(); i++ )
		GSys->Suppress(i).SetFlags( RF_Suppress );

	SetConsoleCtrlHandler( CtrlCHandler, 1 );
	srand( (unsigned)time( NULL ) );

	debugf( NAME_Init, TEXT("Computer: %s"), appComputerName() );
	debugf( NAME_Init, TEXT("User: %s"), appUserName() );

	guard(GetMemory);
	MEMORYSTATUS M;
	GlobalMemoryStatus(&M);
	GPhysicalMemory=M.dwTotalPhys;
	debugf( NAME_Init, TEXT("Memory total: Phys=%iK Pagef=%iK Virt=%iK"), M.dwTotalPhys/1024, M.dwTotalPageFile/1024, M.dwTotalVirtual/1024 );
	unguard;

	// Build 338: machines with 65 MB or less (or -lowmem) run in low-memory mode.
	if( GPhysicalMemory<=0x4100000 || ParseParam(appCmdLine(),TEXT("lowmem")) )
		GIsLowMemory = 1;
	else
		GIsLowMemory = 0;
	debugf( TEXT("Memory System: %s"), GIsLowMemory ? TEXT("Low") : TEXT("High") );

	guard(GetWorkingSet);
	DWORD WsMin=0, WsMax=0;
	GetProcessWorkingSetSize( GetCurrentProcess(), &WsMin, &WsMax );
	debugf( NAME_Init, TEXT("Working set: %X / %X"), WsMin, WsMax );
	unguard;

	// Seconds per CPU cycle, timed three times against the performance
	// counter (the median is kept).
	guard(CheckCpuSpeed);
	FLOAT CpuSpeed;
	try
	{
		GTimestamp = 1;
		LARGE_INTEGER lFreq;
		QueryPerformanceFrequency(&lFreq);
		DOUBLE Frequency = (DOUBLE)(SQWORD)(((QWORD)lFreq.LowPart) + ((QWORD)lFreq.HighPart<<32));
#line 914
		check(Frequency!=0);
		DOUBLE S[3];
		for( INT i=0; i<ARRAY_COUNT(S); i++ )
		{
			INT Cycles=0;
			LARGE_INTEGER I1, I2;
			QueryPerformanceCounter(&I1);
			clock(Cycles);
			DWORD StartMsec = timeGetTime();
			while( timeGetTime()-StartMsec < 10 );
			QueryPerformanceCounter(&I2);
			unclock(Cycles);
			DOUBLE T1 = (DOUBLE)(SQWORD)((QWORD)I1.LowPart + (((QWORD)I1.HighPart)<<32)) / Frequency;
			DOUBLE T2 = (DOUBLE)(SQWORD)((QWORD)I2.LowPart + (((QWORD)I2.HighPart)<<32)) / Frequency;
			S[i]      = (T2-T1) / (DOUBLE)Cycles;
			for( INT j=0; j<i-1; j++ )
				if( S[j]>S[i] )
					Exchange( S[j], S[i] );
		}
		GSecondsPerCycle = S[1];
		debugf( NAME_Init, TEXT("CPU Speed=%f MHz"), 0.000001 / GSecondsPerCycle );
	}
	catch( ... )
	{
		GTimestamp = 0;
		debugf( NAME_Init, TEXT("Timestamp not supported (Possibly 486 or Cyrix processor)") );
		GSecondsPerCycle = 1;
	}
	if( Parse(appCmdLine(),TEXT("CPUSPEED="),CpuSpeed) )
	{
		GSecondsPerCycle = 0.000001/CpuSpeed;
		debugf( NAME_Init, TEXT("CPU Speed Overridden=%f MHz"), 0.000001 / GSecondsPerCycle );
	}
	unguard;

	guard(GetCpuInfo);
	SYSTEM_INFO SI;
	GetSystemInfo(&SI);
	GPageSize = SI.dwPageSize;
#line 954
	check(!(GPageSize&(GPageSize-1)));
	GProcessorCount=SI.dwNumberOfProcessors;
	debugf( NAME_Init, TEXT("CPU Page size=%i, Processors=%i"), SI.dwPageSize, SI.dwNumberOfProcessors );
	unguard;

	// The processor's maker and features, by CPUID.
	try
	{
		DWORD A=0, B=0, C=0, D=0;
		DoCPUID(0,&A,&B,&C,&D);
		TCHAR Brand[13], *Model, FeatStr[256]=TEXT("");
		Brand[ 0] = (ANSICHAR)(B);
		Brand[ 1] = (ANSICHAR)(B>>8);
		Brand[ 2] = (ANSICHAR)(B>>16);
		Brand[ 3] = (ANSICHAR)(B>>24);
		Brand[ 4] = (ANSICHAR)(D);
		Brand[ 5] = (ANSICHAR)(D>>8);
		Brand[ 6] = (ANSICHAR)(D>>16);
		Brand[ 7] = (ANSICHAR)(D>>24);
		Brand[ 8] = (ANSICHAR)(C);
		Brand[ 9] = (ANSICHAR)(C>>8);
		Brand[10] = (ANSICHAR)(C>>16);
		Brand[11] = (ANSICHAR)(C>>24);
		Brand[12] = (ANSICHAR)(0);
		DoCPUID( 1, &A, &B, &C, &D );
		switch( (A>>8) & 0x000f )
		{
			case 4:  Model=TEXT("486-class processor");        break;
			case 5:  Model=TEXT("Pentium-class processor");    break;
			case 6:  Model=TEXT("PentiumPro-class processor"); break;
			case 7:  Model=TEXT("P7-class processor");         break;
			default: Model=TEXT("Unknown processor");          break;
		}
		if( (D & 0x00008000) ) {appStrcat( FeatStr, TEXT(" CMov") ); GIsPentiumPro=1;}
		if( (D & 0x00000001) ) {appStrcat( FeatStr, TEXT(" FPU") );}
		if( (D & 0x00000010) ) {appStrcat( FeatStr, TEXT(" RDTSC") );}
		if( (D & 0x00000040) ) {appStrcat( FeatStr, TEXT(" PAE") );}
		if( (D & 0x00800000) && !ParseParam(appCmdLine(),TEXT("NOMMX")) ) {appStrcat( FeatStr, TEXT(" MMX") ); GIsMMX=1;}
		if( (D & 0x02000000) && !ParseParam(appCmdLine(),TEXT("NOKNI")) )
		{
			appStrcat( FeatStr, TEXT(" KNI") );
			GIsKatmai=1;
		}
		if( !ParseParam(appCmdLine(),TEXT("NOK6")) )
		{
			DoCPUID( 0x80000000, &A, &B, &C, &D );
			if( A >= 0x80000001 )
			{
				DoCPUID( 0x80000001, &A, &B, &C, &D );
				if( D & 0x80000000 )
				{
					appStrcat( FeatStr, TEXT(" 3DNow!") );
					GIs3DNow=1;
				}
			}
		}
		debugf( NAME_Init, TEXT("CPU Detected: %s (%s)"), Model, Brand );
		debugf( NAME_Init, TEXT("CPU Features:%s"), FeatStr );
	}
	catch( ... )
	{
		debugf( NAME_Init, TEXT("Couldn't detect CPU: Probably 486 or non-Intel processor") );
	}

	appEnableFastMath( 0 );
	unguard;
}

// FUNCTION: CORE 0x1016D220
void appPlatformPreExit()
{
	guard(appPlatformPreExit);
	unguard;
}

// FUNCTION: CORE 0x1016D230
void appPlatformExit()
{
}

// Single-precision floating point, or back to double.
// FUNCTION: CORE 0x1016D240
void appEnableFastMath( UBOOL Enable )
{
	guard(appEnableFastMath);
	_controlfp( Enable ? (_PC_24) : (_PC_64), _MCW_PC );
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
