/*=============================================================================
	UnBunch.cpp: Bunches, the parts packets are made of.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"

/*-----------------------------------------------------------------------------
	FInBunch.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10467E60
FArchive& FInBunch::operator<<( UObject*& Object )
{
	guard(FInBunch<<UObject);
	Connection->PackageMap->SerializeObject( *this, UObject::StaticClass(), Object );
	return *this;
	unguard;
}

// FUNCTION: ENGINE 0x10467F20
FArchive& FInBunch::operator<<( class FName& N )
{
	guard(FInBunch<<FName);
	Connection->PackageMap->SerializeName( *this, N );
	return *this;
	unguard;
}

/*-----------------------------------------------------------------------------
	FOutBunch.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10467FE0
FOutBunch::FOutBunch()
:	FBitWriter( 0 )
{}

// A bunch for a channel; it overflows at once if the channel has too many
// reliable bunches outstanding.
// FUNCTION: ENGINE 0x10468010
FOutBunch::FOutBunch( UChannel* InChannel, UBOOL bInClose )
:	FBitWriter	( InChannel->Connection->MaxPacket*8-MAX_BUNCH_HEADER_BITS-MAX_PACKET_TRAILER_BITS-MAX_PACKET_HEADER_BITS )
,	Channel		( InChannel )
,	ChIndex		( InChannel->ChIndex )
,	ChType		( InChannel->ChType )
,	bOpen		( 0 )
,	bClose		( bInClose )
,	bReliable	( 0 )
{
	guard(FOutBunch::FOutBunch);
#line 59
	check(!Channel->Closing);
	check(Channel->Connection->Channels[Channel->ChIndex]==Channel);
	if( Channel->NumOutRec >= RELIABLE_BUFFER-1+bClose )
	{
		SetOverflowed();
		return;
	}
	unguard;
}

// FUNCTION: ENGINE 0x10468170
FArchive& FOutBunch::operator<<( class FName& N )
{
	guard(FOutBunch<<FName);
	Channel->Connection->PackageMap->SerializeName( *this, N );
	return *this;
	unguard;
}

// FUNCTION: ENGINE 0x10468230
FArchive& FOutBunch::operator<<( UObject*& Object )
{
	guard(FOutBunch<<UObject);
	Channel->Connection->PackageMap->SerializeObject( *this, UObject::StaticClass(), Object );
	return *this;
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
