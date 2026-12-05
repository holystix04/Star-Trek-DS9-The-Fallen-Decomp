/*=============================================================================
	UnPenLev.cpp: A level waiting for its server.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"

// Calibration only, as in EnginePrivate.h: with exactly two more symbols ahead
// of it, UNetPendingLevel's constructor reloads its registers in the original's
// order.
class FPenLevSymbolCount0;
class FPenLevSymbolCount1;

/*-----------------------------------------------------------------------------
	UPendingLevel.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10477B30
UPendingLevel::UPendingLevel( UEngine* InEngine, const FURL& InURL )
:	ULevelBase( InEngine, InURL )
{}
IMPLEMENT_CLASS(UPendingLevel);

/*-----------------------------------------------------------------------------
	UNetPendingLevel.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10477C60
UNetPendingLevel::UNetPendingLevel( UEngine* InEngine, const FURL& InURL )
:	UPendingLevel( InEngine, InURL )
{
	guard(UNetPendingLevel::UNetPendingLevel);
	Error     = TEXT("");
	NetDriver = NULL;

	// Connect, and greet the server.
	UClass* NetDriverClass = StaticLoadClass( UNetDriver::StaticClass(), NULL, TEXT("ini:Engine.Engine.NetworkDevice"), NULL, LOAD_NoFail, NULL );
	NetDriver = ConstructObject<UNetDriver>( NetDriverClass );
	if( NetDriver->InitConnect( this, URL, Error ) )
	{
		NetDriver->ServerConnection->Logf( TEXT("HELLO REVISION=0 MINVER=%i VER=%i"), ENGINE_MIN_NET_VERSION, ENGINE_VERSION );
		NetDriver->ServerConnection->FlushNet();
	}
	else
	{
		delete NetDriver;
		NetDriver=NULL;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	FNetworkNotify interface.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10478140
EAcceptConnection UNetPendingLevel::NotifyAcceptingConnection()
{
	guard(UNetPendingLevel::NotifyAcceptingConnection);
	return ACCEPTC_Reject;
	unguard;
}

// FUNCTION: ENGINE 0x10478160
void UNetPendingLevel::NotifyAcceptedConnection( class UNetConnection* Connection )
{
	guard(UNetPendingLevel::NotifyAcceptedConnection);
	unguard;
}

// FUNCTION: ENGINE 0x10478180
UBOOL UNetPendingLevel::NotifyAcceptingChannel( class UChannel* Channel )
{
	guard(UNetPendingLevel::NotifyAcceptingChannel);
	return 0;
	unguard;
}

// FUNCTION: ENGINE 0x104781A0
ULevel* UNetPendingLevel::NotifyGetLevel()
{
	guard(UNetPendingLevel::NotifyGetLevel);
	return NULL;
	unguard;
}

// What the server says on the way in.
// FUNCTION: ENGINE 0x104781C0
void UNetPendingLevel::NotifyReceivedText( UNetConnection* Connection, const TCHAR* Text )
{
	guard(UNetPendingLevel::NotifyReceivedText);
#line 87
	check(Connection==NetDriver->ServerConnection);
	debugf( NAME_DevNet, TEXT("PendingLevel received: %s"), Text );

	if( ParseCommand(&Text,TEXT("UPGRADE")) )
	{
		// One side is too old for the other.
		INT RemoteMinVer=0, RemoteVer=0;
		Parse( Text, TEXT("MINVER="), RemoteMinVer );
		Parse( Text, TEXT("VER="),    RemoteVer    );
		if( ENGINE_VERSION < RemoteMinVer )
		{
			Engine->SetProgress( TEXT(""), TEXT(""), -1.f );
		}
		else
		{
			Engine->SetProgress( LocalizeError("ConnectionFailed"), LocalizeError("ServerOutdated"), 6.f );
		}
	}
	else if( ParseCommand(&Text,TEXT("FAILURE")) )
	{
		Engine->SetProgress( TEXT("Rejected By Server"), Text, 10.f );
	}
	else if( ParseCommand( &Text, TEXT("USES") ) )
	{
		// A package the level needs.
		FPackageInfo& Info = *new(Connection->PackageMap->List)FPackageInfo(NULL);
		TCHAR PackageName[NAME_SIZE]=TEXT("");
		Parse( Text, TEXT("GUID=" ), Info.Guid );
		Parse( Text, TEXT("GEN=" ),  Info.RemoteGeneration );
		Parse( Text, TEXT("SIZE="),  Info.FileSize );
		Parse( Text, TEXT("FLAGS="), Info.PackageFlags );
		Parse( Text, TEXT("PKG="), PackageName, ARRAY_COUNT(PackageName) );
		Info.Parent = CreatePackage(NULL,PackageName);
	}
	else if( ParseCommand(&Text,TEXT("USERFLAG")) )
	{
		Connection->UserFlags = appAtoi(Text);
	}
	else if( ParseCommand( &Text, TEXT("CHALLENGE") ) )
	{
		// Log in, with the answer to the server's challenge.
		Parse( Text, TEXT("VER="), Connection->NegotiatedVer );
		Parse( Text, TEXT("CHALLENGE="), Connection->Challenge );
		FURL PartialURL(URL);
		PartialURL.Host = TEXT("");
		for( INT i=URL.Op.Num()-1; i>=0; i-- )
			if( URL.Op(i).Left(5)==TEXT("game=") )
				URL.Op.Remove( i );
		NetDriver->ServerConnection->Logf( TEXT("NETSPEED %i"), Connection->CurrentNetSpeed );
		NetDriver->ServerConnection->Logf( TEXT("LOGIN RESPONSE=%i URL=%s"), Engine->ChallengeResponse(Connection->Challenge), *PartialURL.String() );
		NetDriver->ServerConnection->FlushNet();
	}
	else if( ParseCommand( &Text, TEXT("WELCOME") ) )
	{
		// Let in.
		debugf( NAME_DevNet, TEXT("Welcomed by server: %s"), Text );
		Parse( Text, TEXT("LEVEL="), URL.Map );
		ParseUBOOL( Text, TEXT("LONE="), LonePlayer );
		Parse( Text, TEXT("CHALLENGE="), Connection->Challenge );

		// Find the packages that aren't on disk; the server must let us have them.
		INT i;
		for( i=0; i<Connection->PackageMap->List.Num(); i++ )
		{
			TCHAR Filename[256];
			FPackageInfo& Info = Connection->PackageMap->List(i);
			if( !appFindPackageFile( Info.Parent->GetName(), &Info.Guid, Filename ) )
			{
				appSprintf( Filename, TEXT("%s%s"), Info.Parent->GetName(), DLLEXT );
				if( GFileManager->FileSize(Filename) <= 0 )
				{
					FilesNeeded++;
					Info.PackageFlags |= PKG_Need;
					if( !NetDriver->AllowDownloads || !(Info.PackageFlags & PKG_AllowDownload) )
					{
						Error = FString::Printf( TEXT("Downloading '%s' not allowed"), Info.Parent->GetName() );
						NetDriver->ServerConnection->State = USOCK_Closed;
						return;
					}
				}
			}
		}

		// Ask for the first.
		for( i=0; i<Connection->PackageMap->List.Num(); i++ )
			if( Connection->PackageMap->List(i).PackageFlags & PKG_Need )
				{Connection->ReceiveFile( i ); break;}

		Success = 1;
	}
	unguard;
}

// A package has arrived, or failed to.
// FUNCTION: ENGINE 0x10478CA0
void UNetPendingLevel::NotifyReceivedFile( UNetConnection* Connection, INT PackageIndex, const TCHAR* InError )
{
	guard(UNetPendingLevel::NotifyReceivedFile);
#line 193
	check(Connection->PackageMap->List.IsValidIndex(PackageIndex));

	FPackageInfo& Info = Connection->PackageMap->List(PackageIndex);
	if( *InError )
	{
		if( Error==TEXT("") )
			Error = FString::Printf( LocalizeError("DownloadFailed"), Info.Parent->GetName(), InError );
	}
	else
	{
#line 206
		check(Connection==NetDriver->ServerConnection);
#line 207
		check(Info.PackageFlags&PKG_Need);
		Info.PackageFlags &= ~PKG_Need;
		FilesNeeded--;

		// Ask for the next.
		for( INT i=0; i<Connection->PackageMap->List.Num(); i++ )
			if( Connection->PackageMap->List(i).PackageFlags & PKG_Need )
				{Connection->ReceiveFile( i ); break;}
	}
	unguard;
}

// A client sends no files.
// FUNCTION: ENGINE 0x10478FA0
UBOOL UNetPendingLevel::NotifySendingFile( UNetConnection* Connection, FGuid Guid )
{
	guard(UNetPendingLevel::NotifySendingFile);
	debugf( NAME_DevNet, LocalizeError("RequestDenied") );
	return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	UPendingLevel interface.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10479070
void UNetPendingLevel::Tick( FLOAT DeltaTime )
{
	guard(UNetPendingLevel::Tick);
#line 235
	check(NetDriver);
#line 236
	check(NetDriver->ServerConnection);

	if( NetDriver->ServerConnection->State==USOCK_Closed && Error==TEXT("") )
	{
		Error = LocalizeError("ConnectionFailed");
		return;
	}

	NetDriver->TickDispatch( DeltaTime );
	NetDriver->TickFlush();
	unguard;
}

// Everything is here: join.
// FUNCTION: ENGINE 0x10479250
void UNetPendingLevel::SendJoin()
{
	guard(UNetPendingLevel::SendJoin);
	SentJoin = 1;
	NetDriver->ServerConnection->Logf( TEXT("JOIN") );
	NetDriver->ServerConnection->FlushNet();
	unguard;
}

IMPLEMENT_CLASS(UNetPendingLevel);

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
