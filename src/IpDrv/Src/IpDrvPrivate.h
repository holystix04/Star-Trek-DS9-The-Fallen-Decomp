/*=============================================================================
	IpDrvPrivate.h: what IpDrv's own source files share.

	Every file of IpDrv.dll includes this first; IpDrv.cpp makes the
	project's precompiled header from it.
=============================================================================*/

/*-----------------------------------------------------------------------------
	Dependencies.
-----------------------------------------------------------------------------*/

// Windows.
#pragma warning( disable : 4201 )
#include <windows.h>
#include <winsock.h>
#include <conio.h>

// Calibration only: IpDrv's code needs neither of these. VC6's back end
// compiles the out-of-line copies of inline functions in the order of their
// bodies' offsets in the front end's IL, and with a precompiled header the
// header's functions keep the offsets they had when the header was made, while
// a file's own functions count from zero again. So how much inline code the
// headers hold ahead of a function such as appStrihash decides which of a
// file's functions are compiled before its copy, and the copy, once compiled,
// changes the code of every later call to it (the `and` of TMap's hash in
// UUpdateServerCommandlet::ReadKeyResponses). Where the original compiled those
// copies (operator delete in InternetLink.cpp, appStrihash in
// UpdateServerCommandlet.cpp) shows that its header held about 3 to 5 KB more of
// that code ahead of Core's than ours; <math.h>'s C++ overloads come to about
// that much. The two empty types (16 names; see EnginePrivate.h) then bring the
// count of declared names back to where UMasterServerCommandlet::Main matches:
// 8 or fewer, 25, or 38 and more each break a function.
#include <math.h>
struct FIpDrvSymbolCount0 {};
struct FIpDrvSymbolCount1 {};

// Unreal.
#include "Engine.h"
#include "UnNet.h"

/*-----------------------------------------------------------------------------
	Socket functions (UnSocket.cpp).
-----------------------------------------------------------------------------*/

// An Internet address as script sees it.
struct FIpAddr
{
	INT Addr;
	INT Port;
};

// Whether WinSock is running.
extern UBOOL GWinSockRunning;

UBOOL InitSockets( FString& Error );
TCHAR* WinSockErrorName( INT Code=-1 );
UBOOL SameSocketAddress( sockaddr_in& A, sockaddr_in& B );
void AddressToBytes( in_addr Addr, BYTE& Ip1, BYTE& Ip2, BYTE& Ip3, BYTE& Ip4 );
void BytesToAddress( in_addr& Addr, BYTE Ip1, BYTE Ip2, BYTE Ip3, BYTE Ip4 );
void AddressToInt( in_addr Addr, DWORD& Ip );
void IntToAddress( in_addr& Addr, DWORD Ip );
FString IpString( in_addr Addr, INT Port=0 );
DWORD STDCALL LookUpHostThread( void* Arg );

/*-----------------------------------------------------------------------------
	FResolveInfo.
-----------------------------------------------------------------------------*/

//
// A host name being looked up on a thread of its own.
//
class FResolveInfo
{
public:
	// Variables.
	in_addr	Addr;
	DWORD	ThreadId;
	TCHAR	HostName[256];
	TCHAR	Error[256];

	// Functions.
	FResolveInfo( const TCHAR* InHostName )
	{
		debugf( TEXT("Resolving %s..."), InHostName );
		appStrcpy( HostName, InHostName );
		*Error = 0;
		HANDLE hThread = CreateThread( NULL, 0, LookUpHostThread, this, 0, &ThreadId );
#line 115
		check(hThread);
		CloseHandle( hThread );
	}
	UBOOL Resolved()
	{
		return ThreadId==0;
	}
	const TCHAR* GetError()
	{
		return *Error ? Error : NULL;
	}
	const in_addr GetAddr()
	{
		return Addr;
	}
	const TCHAR* GetHostName()
	{
		return HostName;
	}
};

/*-----------------------------------------------------------------------------
	Script classes.
-----------------------------------------------------------------------------*/

#include "IpDrvClasses.h"

/*-----------------------------------------------------------------------------
	Host addresses.
-----------------------------------------------------------------------------*/

//
// Find this machine's address. Returns whether a socket may be bound to every
// address of the machine, rather than to this one only.
//
// FUNCTION: IPDRV 0x10704630
inline UBOOL getlocalhostaddr( FOutputDevice& Out, in_addr& HostAddr )
{
	guard(getlocalhostaddr);
	UBOOL AnyAddress = 0;
	IntToAddress( HostAddr, INADDR_ANY );
	TCHAR Home[256]=TEXT(""), HostName[256]=TEXT("");
	ANSICHAR RawName[256]="";
	if( gethostname( RawName, ARRAY_COUNT(RawName) ) )
		Out.Logf( TEXT("%s: gethostname failed (%s)"), TEXT("WinSock"), WinSockErrorName() );
	appStrcpy( HostName, appFromAnsi(RawName) );
	if( Parse( appCmdLine(), TEXT("MULTIHOME="), Home, ARRAY_COUNT(Home) ) )
	{
		TCHAR *A, *B, *C, *D;
		A = Home;
		if
		(	A
		&&	((B=appStrchr(A,'.'))!=NULL)
		&&	((C=appStrchr(B+1,'.'))!=NULL)
		&&	((D=appStrchr(C+1,'.'))!=NULL) )
		{
			BytesToAddress( HostAddr, appAtoi(A), appAtoi(B+1), appAtoi(C+1), appAtoi(D+1) );
		}
		else Out.Logf( TEXT("Invalid multihome IP address %s"), Home );
	}
	else
	{
		hostent* HostInfo = gethostbyname( appToAnsi(HostName) );
		if( HostInfo==NULL )
		{
			Out.Logf( TEXT("gethostbyname failed (%s)"), WinSockErrorName() );
		}
		else if( HostInfo->h_addrtype!=PF_INET )
		{
			Out.Logf( TEXT("gethostbyname: non-Internet address (%s)"), WinSockErrorName() );
		}
		else
		{
			HostAddr = *(in_addr*)( *HostInfo->h_addr_list );
			if( !ParseParam(appCmdLine(),TEXT("PRIMARYNET")) )
				AnyAddress = 1;
			// GLOBAL: IPDRV 0x10724408
			static UBOOL First=0;
			if( !First )
			{
				First = 1;
				debugf( NAME_Init, TEXT("%s: I am %s (%s)"), TEXT("WinSock"), HostName, *IpString( HostAddr ) );
			}
		}
	}
	return AnyAddress;
	unguard;
}

//
// Bind a socket to a port, or failing that to the first free one of PortCount
// ports PortInc apart. Returns the port, or 0 if none could be had.
//
// FUNCTION: IPDRV 0x10709440
inline INT BindFirstFreePort( SOCKET s, sockaddr_in* Addr, INT PortCount, INT PortInc )
{
	guard(BindFirstFreePort);
	for( INT i=0; i<PortCount; i++ )
	{
		if( !bind( s, (sockaddr*)Addr, sizeof(sockaddr_in) ) )
		{
			if( ntohs(Addr->sin_port)!=0 )
			{
				return ntohs(Addr->sin_port);
			}
			else
			{
				// The system chose the port.
				sockaddr_in NewAddr;
				INT AddrSize = sizeof(NewAddr);
				getsockname( s, (sockaddr*)&NewAddr, &AddrSize );
				return ntohs(NewAddr.sin_port);
			}
		}
		if( Addr->sin_port==0 )
			break;
		Addr->sin_port = htons( ntohs(Addr->sin_port) + PortInc );
	}
	return 0;
	unguard;
}

//
// The address to bind sockets to.
//
// FUNCTION: IPDRV 0x10709520
inline in_addr getlocalbindaddr( FOutputDevice& Out )
{
	guard(getlocalbindaddr);
	in_addr BindAddr;
	if( getlocalhostaddr( Out, BindAddr ) )
		IntToAddress( BindAddr, INADDR_ANY );
	return BindAddr;
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
