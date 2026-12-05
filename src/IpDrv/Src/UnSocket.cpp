/*=============================================================================
	UnSocket.cpp: WinSock's startup, error names and the Internet address
	helpers all of the driver's files share.
=============================================================================*/

#include "IpDrvPrivate.h"

/*-----------------------------------------------------------------------------
	Host name lookup.
-----------------------------------------------------------------------------*/

//
// The thread that looks up an FResolveInfo's host name. Clearing ThreadId is
// how it says it's done.
//
// FUNCTION: IPDRV 0x10712C40
DWORD STDCALL LookUpHostThread( void* Arg )
{
	FResolveInfo* Info = (FResolveInfo*)Arg;
	Info->Addr.s_addr = 0;
	hostent* HostInfo = gethostbyname( appToAnsi(Info->HostName) );
	if( HostInfo==NULL || HostInfo->h_addrtype!=PF_INET )
	{
		appSprintf( Info->Error, TEXT("Can't find host %s"), Info->HostName );
		Info->ThreadId = 0;
		return 0;
	}
	Info->Addr = *(in_addr*)( *HostInfo->h_addr_list );
	Info->ThreadId = 0;
	return 0;
}

/*-----------------------------------------------------------------------------
	Startup.
-----------------------------------------------------------------------------*/

//
// Register the driver's names and, the first time, start WinSock. Returns
// whether WinSock is running; Error receives what went wrong.
//
// FUNCTION: IPDRV 0x10712CD0
UBOOL InitSockets( FString& Error )
{
	guard(InitSockets);

	// Names.
	#define NAMES_ONLY
	#define AUTOGENERATE_NAME(name) IPDRV_##name = FName(TEXT(#name),FNAME_Intrinsic);
	#define AUTOGENERATE_FUNCTION(cls,idx,name)
	#include "IpDrvClasses.h"
	#undef AUTOGENERATE_FUNCTION
	#undef AUTOGENERATE_NAME
	#undef NAMES_ONLY

	// WinSock.
	// GLOBAL: IPDRV 0x10726264
	static UBOOL Tried = 0;
	if( !Tried )
	{
		Tried = 1;
		WSADATA WSAData;
		INT Code = WSAStartup( 0x0101, &WSAData );
		if( Code==0 )
		{
			GWinSockRunning = 1;
			debugf
			(
				NAME_Init,
				TEXT("WinSock: version %i.%i (%i.%i), MaxSocks=%i, MaxUdp=%i"),
				WSAData.wVersion>>8, WSAData.wVersion&255,
				WSAData.wHighVersion>>8, WSAData.wHighVersion&255,
				WSAData.iMaxSockets, WSAData.iMaxUdpDg
			);
		}
		else
		{
			TCHAR Tmp[256];
			appSprintf( Tmp, TEXT("WSAStartup failed (%s)"), WinSockErrorName(Code) );
			Error = FString::Printf( TEXT("%s"), Tmp );
		}
	}
	return GWinSockRunning;
	unguard;
}

/*-----------------------------------------------------------------------------
	Errors.
-----------------------------------------------------------------------------*/

//
// The name of a WinSock error; -1 means the last one.
//
// FUNCTION: IPDRV 0x10713040
TCHAR* WinSockErrorName( INT Code )
{
	if( Code==-1 )
		Code = WSAGetLastError();
	#define CASE(n) case n: return TEXT(#n);
	switch( Code )
	{
		CASE(WSAEINTR)
		CASE(WSAEBADF)
		CASE(WSAEACCES)
		CASE(WSAEFAULT)
		CASE(WSAEINVAL)
		CASE(WSAEMFILE)
		CASE(WSAEWOULDBLOCK)
		CASE(WSAEINPROGRESS)
		CASE(WSAEALREADY)
		CASE(WSAENOTSOCK)
		CASE(WSAEDESTADDRREQ)
		CASE(WSAEMSGSIZE)
		CASE(WSAEPROTOTYPE)
		CASE(WSAENOPROTOOPT)
		CASE(WSAEPROTONOSUPPORT)
		CASE(WSAESOCKTNOSUPPORT)
		CASE(WSAEOPNOTSUPP)
		CASE(WSAEPFNOSUPPORT)
		CASE(WSAEAFNOSUPPORT)
		CASE(WSAEADDRINUSE)
		CASE(WSAEADDRNOTAVAIL)
		CASE(WSAENETDOWN)
		CASE(WSAENETUNREACH)
		CASE(WSAENETRESET)
		CASE(WSAECONNABORTED)
		CASE(WSAECONNRESET)
		CASE(WSAENOBUFS)
		CASE(WSAEISCONN)
		CASE(WSAENOTCONN)
		CASE(WSAESHUTDOWN)
		CASE(WSAETOOMANYREFS)
		CASE(WSAETIMEDOUT)
		CASE(WSAECONNREFUSED)
		CASE(WSAELOOP)
		CASE(WSAENAMETOOLONG)
		CASE(WSAEHOSTDOWN)
		CASE(WSAEHOSTUNREACH)
		CASE(WSAENOTEMPTY)
		CASE(WSAEPROCLIM)
		CASE(WSAEUSERS)
		CASE(WSAEDQUOT)
		CASE(WSAESTALE)
		CASE(WSAEREMOTE)
		CASE(WSAEDISCON)
		CASE(WSASYSNOTREADY)
		CASE(WSAVERNOTSUPPORTED)
		CASE(WSANOTINITIALISED)
		CASE(WSAHOST_NOT_FOUND)
		CASE(WSATRY_AGAIN)
		CASE(WSANO_RECOVERY)
		CASE(WSANO_DATA)
		case 0: return TEXT("WSANO_ERROR");
		default: return TEXT("WSA_Unknown");
	}
	#undef CASE
}

/*-----------------------------------------------------------------------------
	Addresses.
-----------------------------------------------------------------------------*/

//
// Whether two socket addresses are the same.
//
// FUNCTION: IPDRV 0x107133F0
UBOOL SameSocketAddress( sockaddr_in& A, sockaddr_in& B )
{
	return A.sin_addr.s_addr==B.sin_addr.s_addr
	&&	A.sin_port==B.sin_port
	&&	A.sin_family==B.sin_family;
}

//
// Split an address into its four bytes.
//
// FUNCTION: IPDRV 0x10713430
void AddressToBytes( in_addr Addr, BYTE& Ip1, BYTE& Ip2, BYTE& Ip3, BYTE& Ip4 )
{
	Ip1 = Addr.S_un.S_un_b.s_b1;
	Ip2 = Addr.S_un.S_un_b.s_b2;
	Ip3 = Addr.S_un.S_un_b.s_b3;
	Ip4 = Addr.S_un.S_un_b.s_b4;
}

//
// Make an address from its four bytes.
//
// FUNCTION: IPDRV 0x10713470
void BytesToAddress( in_addr& Addr, BYTE Ip1, BYTE Ip2, BYTE Ip3, BYTE Ip4 )
{
	Addr.S_un.S_un_b.s_b1 = Ip1;
	Addr.S_un.S_un_b.s_b2 = Ip2;
	Addr.S_un.S_un_b.s_b3 = Ip3;
	Addr.S_un.S_un_b.s_b4 = Ip4;
}

//
// An address as one number, in network byte order.
//
// FUNCTION: IPDRV 0x107134A0
void AddressToInt( in_addr Addr, DWORD& Ip )
{
	Ip = Addr.S_un.S_addr;
}

//
// Make an address from one number, in network byte order.
//
// FUNCTION: IPDRV 0x107134C0
void IntToAddress( in_addr& Addr, DWORD Ip )
{
	Addr.S_un.S_addr = Ip;
}

//
// An address in dotted form, with the port unless it's zero.
//
// FUNCTION: IPDRV 0x107134E0
FString IpString( in_addr Addr, INT Port )
{
	guard(IpString);
	FString Result = FString::Printf
	(
		TEXT("%i.%i.%i.%i"),
		Addr.S_un.S_un_b.s_b1, Addr.S_un.S_un_b.s_b2,
		Addr.S_un.S_un_b.s_b3, Addr.S_un.S_un_b.s_b4
	);
	if( Port )
		Result += FString::Printf( TEXT(":%i"), Port );
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
