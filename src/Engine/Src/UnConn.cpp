/*=============================================================================
	UnConn.cpp: A network connection.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"

// Calibration only, as in EnginePrivate.h: with 24 more symbols ahead of it,
// ReceivedPacket's register reloads come in the original's order.
struct FConnSymbolCount0; struct FConnSymbolCount1; struct FConnSymbolCount2; struct FConnSymbolCount3;
struct FConnSymbolCount4; struct FConnSymbolCount5; struct FConnSymbolCount6; struct FConnSymbolCount7;
struct FConnSymbolCount8; struct FConnSymbolCount9; struct FConnSymbolCount10; struct FConnSymbolCount11;
struct FConnSymbolCount12; struct FConnSymbolCount13; struct FConnSymbolCount14; struct FConnSymbolCount15;
struct FConnSymbolCount16; struct FConnSymbolCount17; struct FConnSymbolCount18; struct FConnSymbolCount19;
struct FConnSymbolCount20; struct FConnSymbolCount21; struct FConnSymbolCount22; struct FConnSymbolCount23;

/*-----------------------------------------------------------------------------
	UNetConnection.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x1046EEB0
UNetConnection::UNetConnection()
:	Out( 0 )
{}

// FUNCTION: ENGINE 0x1046F010
UNetConnection::UNetConnection( UNetDriver* InDriver, const FURL& InURL )
:	Driver				( InDriver )
,	State				( USOCK_Invalid )
,	URL					( InURL )
,	ProtocolVersion		( MIN_PROTOCOL_VERSION )
,	MaxPacket			( 0 )
,	NegotiatedVer		( ENGINE_VERSION )
,	LastReceiveTime		( Driver->Time )
,	LastSendTime		( Driver->Time )
,	LastTickTime		( Driver->Time )
,	LastRepTime			( 0.f )
,	QueuedBytes			( 0 )
,	StatUpdateTime		( Driver->Time )
,	StatPeriod			( 1.f )
,	BestLag				( 9999 )
,	AvgLag				( 9999 )
,	LagAcc				( 9999 )
,	BestLagAcc			( 9999 )
,	Out					( 0 )
,	InPacketId			( -1 )
,	OutAckPacketId		( -1 )
{
	guard(UNetConnection::UNetConnection);

	// The network tests come from the command line.
	Parse( appCmdLine(), TEXT("PktLoss="),  PktLoss  );
	Parse( appCmdLine(), TEXT("PktOrder="), PktOrder );
	Parse( appCmdLine(), TEXT("PktDup="),   PktDup   );
	Parse( appCmdLine(), TEXT("PktLag="),   PktLag   );

	CurrentNetSpeed = URL.HasOption(TEXT("LAN")) ? GetDefault<UPlayer>()->ConfiguredLanSpeed : GetDefault<UPlayer>()->ConfiguredInternetSpeed;
	PackageMap      = new(this)UPackageMapLevel(this);

	unguard;
}

// FUNCTION: ENGINE 0x1046F490
void UNetConnection::Serialize( FArchive& Ar )
{
	guard(UNetConnection::Serialize);
	Super::Serialize( Ar );
	Ar << PackageMap;
	for( INT i=0; i<MAX_CHANNELS; i++ )
		Ar << Channels[i];
	unguard;
}

// FUNCTION: ENGINE 0x1046F560
void UNetConnection::Destroy()
{
	guard(UNetConnection::Destroy);
	debugf( NAME_NetComeGo, TEXT("Close %s %s"), GetName(), appTimestamp() );

	// Tell the other side.
	if( Channels[0] )
	{
		Channels[0]->Close();
		FlushNet();
	}

	// Leave the driver.
	if( Driver->ServerConnection )
	{
#line 87
		check(Driver->ServerConnection==this);
		Driver->ServerConnection=NULL;
	}
	else
	{
#line 93
		verify(Driver->ClientConnections.RemoveItem( this )==1);
	}

	// A closed connection's channels don't try to send.
	State = USOCK_Closed;
	for( INT i=OpenChannels.Num()-1; i>=0; i-- )
		delete OpenChannels(i);
	delete PackageMap;

	Super::Destroy();
	unguard;
}

// FUNCTION: ENGINE 0x1046F7D0
UBOOL UNetConnection::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UNetConnection::Exec);
	if( ParseCommand(&Cmd,TEXT("GETPING")) )
	{
		Ar.Logf( TEXT(" %i"), (INT)(BestLag*1000.0) );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GETLOSS")) )
	{
		Ar.Logf( TEXT(" %i"), (INT)InLoss );
		return 1;
	}
	else if( UPlayer::Exec(Cmd,Ar) )
	{
		return 1;
	}
	return 0;
	unguard;
}

// FUNCTION: ENGINE 0x1046F930
void UNetConnection::AssertValid()
{
	guard(UNetConnection::AssertValid);
#line 134
	check(ProtocolVersion>=MIN_PROTOCOL_VERSION);
	check(ProtocolVersion<=MAX_PROTOCOL_VERSION);
	check(State==USOCK_Closed || State==USOCK_Pending || State==USOCK_Open);
	unguard;
}

// Tells the other side which packages are needed.
// FUNCTION: ENGINE 0x1046FA50
void UNetConnection::SendPackageMap()
{
	guard(UNetConnection::SendPackageMap);
	for( TArray<FPackageInfo>::TIterator It(PackageMap->List); It; ++It )
		Logf
		(
			TEXT("USES GUID=%s PKG=%s FLAGS=%i SIZE=%i GEN=%i"),
			It->Guid.String(),
			It->Parent->GetName(),
			It->PackageFlags,
			It->FileSize,
			It->LocalGeneration
		);
	unguard;
}

// FUNCTION: ENGINE 0x1046FBB0
void UNetConnection::InitOut()
{
	guard(UDemoRecConnection::InitOut);
	Out = FBitWriter(MaxPacket*8);
	unguard;
}

// A packet's data ends before the last bit that is set.
// FUNCTION: ENGINE 0x1046FDE0
void UNetConnection::ReceivedRawPacket( void* InData, INT Count )
{
	guard(UNetConnection::ReceivedRawPacket);
	BYTE* Data = (BYTE*)InData;

	debugfSlow( NAME_DevNetTraffic, TEXT("%03i: Received %i"), (INT)(appSeconds()*1000.0)%1000, Count );
	InByteAcc += Count + PacketOverhead;
	InPktAcc++;
	if( Count>0 )
	{
		BYTE LastByte = Data[Count-1];
		if( LastByte )
		{
			INT BitSize = Count*8-1;
			while( !(LastByte & 0x80) )
			{
				LastByte *= 2;
				BitSize--;
			}
			FBitReader Reader( Data, BitSize );
			ReceivedPacket( Reader );
		}
		else appErrorfSlow( TEXT("Packet missing trailing 1") );
	}
	else appErrorfSlow( TEXT("Received zero-size packet") );

	unguard;
}

// FUNCTION: ENGINE 0x10470060
void UNetConnection::FlushNet()
{
	guard(UNetConnection::FlushNet);
#line 201
	check(!Out.IsError());
	LastEnd       = FBitWriterMark();
	TimeSensitive = 0;

	// Send what there is, or a packet to keep the connection alive.
	if( Out.GetNumBits() || Driver->Time-LastSendTime>Driver->KeepAliveTime )
	{
		if( Out.GetNumBits()==0 )
			PreSend( 0 );

		// End with a 1, then zeroes up to a whole byte.
		Out.WriteBit( 1 );
#line 214
		check(!Out.IsError());
		while( Out.GetNumBits() & 7 )
			Out.WriteBit( 0 );
		check(!Out.IsError());

		if( PktOrder )
		{
			// Send delayed packets in any order.
			DelayedPacket& B = *(new(Delayed)DelayedPacket);
			B.Data.Add( Out.GetNumBytes() );
			appMemcpy( &B.Data(0), Out.GetData(), Out.GetNumBytes() );
			for( INT i=Delayed.Num()-1; i>=0; i-- )
			{
				if( appFrand()>0.50 )
				{
					if( !PktLoss || appFrand()*100.0>PktLoss )
						LowLevelSend( &Delayed(i).Data(0), Delayed(i).Data.Num() );
					Delayed.Remove( i );
				}
			}
		}
		else if( PktLag )
		{
			// Send the packet later (Tick).
			if( !PktLoss || appFrand()*100.0>PktLoss )
			{
				DelayedPacket& B = *(new(Delayed)DelayedPacket);
				B.Data.Add( Out.GetNumBytes() );
				appMemcpy( &B.Data(0), Out.GetData(), Out.GetNumBytes() );
				B.SendTime = appSeconds() + (PktLag * 0.001);
			}
		}
		else if( !PktLoss || appFrand()*100.0>=PktLoss )
		{
			LowLevelSend( Out.GetData(), Out.GetNumBytes() );
			if( PktDup && appFrand()*100.0<PktDup )
				LowLevelSend( Out.GetData(), Out.GetNumBytes() );
		}

		// Keep count.
		INT Index = OutPacketId & 255;
		OutLagPacketId[Index] = OutPacketId;
		OutLagTime[Index]     = Driver->Time;
		OutPacketId++;
		OutPktAcc++;
		LastSendTime = Driver->Time;
		QueuedBytes += Out.GetNumBytes();
		QueuedBytes += PacketOverhead;
		OutByteAcc  += Out.GetNumBytes() + PacketOverhead;
		InitOut();
	}

	// The acks just sent will be sent once more.
	for( INT i=0; i<QueuedAcks.Num(); i++ )
		ResendAcks.AddItem( QueuedAcks(i) );
	QueuedAcks.Empty( 32 );

	unguard;
}

// Text goes through the control channel.
// FUNCTION: ENGINE 0x104707D0
void UNetConnection::Serialize( const TCHAR* Data, EName MsgType )
{
	guard(UNetConnection::Serialize);
	if( Channels[0] && !Channels[0]->Closing )
		((UControlChannel*)Channels[0])->Serialize( Data, MsgType );
	unguard;
}

// FUNCTION: ENGINE 0x10470890
INT UNetConnection::IsNetReady( UBOOL Saturate )
{
	guard(UNetConnection::IsReady);
	if( Saturate )
		QueuedBytes = -Out.GetNumBytes();
	return QueuedBytes+Out.GetNumBytes() <= 0;
	unguard;
}

// FUNCTION: ENGINE 0x10470970
void UNetConnection::ReadInput( FLOAT DeltaSeconds )
{}
IMPLEMENT_CLASS(UNetConnection);

/*-----------------------------------------------------------------------------
	Receiving.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10470A70
void UNetConnection::ReceivedNak( INT NakPacketId )
{
	guard(UNetConnection::ReceivedNak);
	for( INT i=OpenChannels.Num()-1; i>=0; i-- )
	{
		// ReceivedAcks may destroy the channel.
		UChannel* Channel = OpenChannels(i);
		Channel->ReceivedNak( NakPacketId );
		if( Channel->OpenPacketId==NakPacketId )
			Channel->ReceivedAcks();
	}
	unguard;
}

// A packet is an id, then acks and bunches.
// FUNCTION: ENGINE 0x10470B40
void UNetConnection::ReceivedPacket( FBitReader& Reader )
{
	guard(UNetConnection::ReceivedPacket);
	AssertValid();
	if( Reader.IsError() )
	{
		appErrorfSlow( TEXT("Packet too small") );
		return;
	}
	LastReceiveTime = Driver->Time;

	// Count the packets that are missing or out of order.
	INT PacketId = MakeRelative( Reader.ReadInt(MAX_PACKETID), InPacketId, MAX_PACKETID );
	if( PacketId>InPacketId )
	{
		InLossAcc += PacketId - InPacketId - 1;
		InPacketId = PacketId;
	}
	else InOrdAcc++;
	SendAck( PacketId );

	while( !Reader.AtEnd() && State!=USOCK_Closed )
	{
		INT StartPos = Reader.GetPosBits();
		UBOOL IsAck  = Reader.ReadBit();
		if( Reader.IsError() )
		{
			appErrorfSlow( TEXT("Bunch missing ack flag") );
			return;
		}
		if( IsAck )
		{
			INT AckPacketId = MakeRelative( Reader.ReadInt(MAX_PACKETID), OutAckPacketId, MAX_PACKETID );
			if( Reader.IsError() )
			{
				appErrorfSlow( TEXT("Bunch missing ack") );
				return;
			}

			// The packets in between have been lost.
			guard(ReceivedVirtualNak);
			if( AckPacketId>OutAckPacketId )
			{
				for( INT NakPacketId=OutAckPacketId+1; NakPacketId<AckPacketId; NakPacketId++,OutLossAcc++ )
				{
					debugfSlow( NAME_DevNetTraffic, TEXT("   Received virtual nak %i (%.1f)"), NakPacketId, (Reader.GetPosBits()-StartPos)/8.0 );
					ReceivedNak( NakPacketId );
				}
				OutAckPacketId = AckPacketId;
			}
			unguard;

			// Measure the lag, unless it is far above the average.
			INT Index = AckPacketId & (ARRAY_COUNT(OutLagPacketId)-1);
			if( OutLagPacketId[Index]==AckPacketId )
			{
				if( AvgLag*1.25 > Driver->Time-OutLagTime[Index] )
				{
					LagAcc += Driver->Time - OutLagTime[Index];
					LagCount++;
				}
			}

			// Tell the channels.
			guard(ReceivedAck);
			debugfSlow( NAME_DevNetTraffic, TEXT("   Received ack %i (%.1f)"), AckPacketId, (Reader.GetPosBits()-StartPos)/8.0 );
			for( INT i=OpenChannels.Num()-1; i>=0; i-- )
			{
				UChannel* Channel = OpenChannels(i);
				for( FOutBunch* Out=Channel->OutRec; Out; Out=Out->Next )
				{
					if( Out->PacketId==AckPacketId )
					{
						Out->ReceivedAck = 1;
						if( Out->bOpen )
							Channel->OpenAcked = 1;
					}
				}
				if( Channel->OpenPacketId==AckPacketId )
					Channel->OpenAcked = 1;
				Channel->ReceivedAcks();
			}
			unguard;
		}
		else
		{
			FInBunch Bunch( this );
			guard(BunchHeader);
			INT StartPos       = Reader.GetPosBits();
			BYTE bControl      = Reader.ReadBit();
			Bunch.PacketId     = PacketId;
			Bunch.bOpen        = bControl ? Reader.ReadBit() : 0;
			Bunch.bClose       = bControl ? Reader.ReadBit() : 0;
			Bunch.bReliable    = Reader.ReadBit();
			Bunch.ChIndex      = Reader.ReadInt( MAX_CHANNELS );
			Bunch.ChSequence   = Bunch.bReliable ? MakeRelative(Reader.ReadInt(MAX_CHSEQUENCE),InReliable[Bunch.ChIndex],MAX_CHSEQUENCE) : 0;
			Bunch.ChType       = (Bunch.bReliable||Bunch.bOpen) ? Reader.ReadInt(CHTYPE_MAX) : CHTYPE_None;
			INT BunchDataBits  = Reader.ReadInt( UNetConnection::MaxPacket*8 );
			INT HeaderPos      = Reader.GetPosBits();
			if( Reader.IsError() )
			{
				appErrorfSlow( TEXT("Bunch header overflowed") );
				return;
			}
			Bunch.SetData( Reader, BunchDataBits );
			verifySlow(!Reader.IsError());
			verifySlow(!Bunch.IsError());
			if( Reader.IsError() )
			{
				appErrorfSlow( TEXT("Bunch data overflowed (%i %i+%i/%i)"), StartPos, HeaderPos, BunchDataBits, Reader.GetNumBits() );
				return;
			}
			if( Bunch.bReliable )
				debugfSlow( NAME_DevNetTraffic, TEXT("   Reliable Bunch, Channel %i Sequence %i: Size %.1f+%.1f"), Bunch.ChIndex, Bunch.ChSequence, (HeaderPos-StartPos)/8.0, (Reader.GetPosBits()-HeaderPos)/8.0 );
			else
				debugfSlow( NAME_DevNetTraffic, TEXT("   Unreliable Bunch, Channel %i: Size %.1f+%.1f"), Bunch.ChIndex, (HeaderPos-StartPos)/8.0, (Reader.GetPosBits()-HeaderPos)/8.0 );
			unguard;

			// The control channel comes first.
			if( !Channels[Bunch.ChIndex] && !Channels[0] && (Bunch.ChIndex!=0 || Bunch.ChType!=CHTYPE_Control) )
			{
				debugfSlow( NAME_DevNetTraffic, TEXT("Received bunch before connected") );
				return;
			}

			guard(BunchData);
			UChannel* Channel = Channels[Bunch.ChIndex];

			// A reliable bunch that has been here before.
			if( Bunch.bReliable && Bunch.ChSequence<=InReliable[Bunch.ChIndex] )
			{
				debugfSlow( NAME_DevNetTraffic, TEXT("      Received outdated bunch (Current Sequence %i)"), InReliable[Bunch.ChIndex] );
				continue;
			}

			// An unreliable one needs an open channel, unless it opens and closes it.
			if( !Bunch.bReliable && (!Bunch.bOpen || !Bunch.bClose) && (!Channel || Channel->OpenPacketId==INDEX_NONE) )
			{
				debugfSlow( NAME_DevNetTraffic, TEXT("      Received unreliable bunch before open (Current Sequence %i)"), InReliable[Bunch.ChIndex] );
				continue;
			}

			if( !Channel )
			{
				guard(CreateNewChannel);
				if( !UChannel::IsKnownChannelType(Bunch.ChType) )
				{
					appErrorfSlow( TEXT("Connection unknown channel type (%i)"), Bunch.ChType );
					return;
				}
				debugfSlow( NAME_DevNetTraffic, TEXT("      Bunch Create %i: ChType %i"), Bunch.ChIndex, Bunch.ChType );
				Channel = CreateChannel( (EChannelType)Bunch.ChType, 0, Bunch.ChIndex );
				if( !Driver->Notify->NotifyAcceptingChannel( Channel ) )
				{
					// Refused: close it again.
					guard(NotifyAcceptingRefused);
					FOutBunch CloseBunch( Channel, 1 );
#line 509
					check(!CloseBunch.IsError());
					check(CloseBunch.bClose);
					CloseBunch.bReliable = 1;
					Channel->SendBunch( &CloseBunch, 0 );
					FlushNet();
					delete Channel;
					if( Bunch.ChIndex==0 )
					{
						debugfSlow( NAME_DevNetTraffic, TEXT("Channel 0 create failed") );
						State = USOCK_Closed;
					}
					continue;
					unguard;
				}
				unguard;
			}
			if( Bunch.bOpen )
			{
				Channel->OpenAcked    = 1;
				Channel->OpenPacketId = PacketId;
			}

			// The channel may go away in here.
			guard(DispatchDataToChannel);
			Channel->ReceivedRawBunch( Bunch );
			InBunAcc++;
			unguard;

			unguard;
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Sending.
-----------------------------------------------------------------------------*/

// Makes room in the packet.
// FUNCTION: ENGINE 0x10471C10
void UNetConnection::PreSend( INT SizeBits )
{
	guard(UNetConnection::PreSend);
	if( Out.GetNumBits() + SizeBits + MAX_PACKET_TRAILER_BITS > MaxPacket*8 )
		FlushNet();

	// A packet starts with its id.
	if( Out.GetNumBits()==0 )
	{
		Out.WriteInt( OutPacketId, MAX_PACKETID );
#line 562
		check(Out.GetNumBits()<=MAX_PACKET_HEADER_BITS);
	}

	if( Out.GetNumBits() + SizeBits + MAX_PACKET_TRAILER_BITS > MaxPacket*8 )
		appErrorf( TEXT("PreSend overflowed: %i+%i>%i"), Out.GetNumBits(), SizeBits, MaxPacket*8 );
	unguard;
}

// FUNCTION: ENGINE 0x10471D80
void UNetConnection::PostSend()
{
	guard(UNetConnection::PostSend);
#line 580
	check(Out.GetNumBits()<=MaxPacket*8);
	if( Out.GetNumBits()==MaxPacket*8 )
		FlushNet();
	unguard;
}

// Sends the pending acks once more.
// FUNCTION: ENGINE 0x10471E70
void UNetConnection::PurgeAcks()
{
	guard(UNetConnection::PurgeAcks);
	for( INT i=0; i<ResendAcks.Num(); i++ )
		SendAck( ResendAcks(i), 0 );
	ResendAcks.Empty( 32 );
	unguard;
}

// FUNCTION: ENGINE 0x10471F50
void UNetConnection::SendAck( INT AckPacketId, UBOOL FirstTime )
{
	guard(UNetConnection::SendAck);
	if( !InternalAck )
	{
		if( FirstTime )
		{
			PurgeAcks();
			QueuedAcks.AddItem( AckPacketId );
		}
		PreSend( appCeilLogTwo(MAX_PACKETID)+1 );
		Out.WriteBit( 1 );
		Out.WriteInt( AckPacketId, MAX_PACKETID );
		AllowMerge = 0;
		PostSend();
	}
	unguard;
}

// FUNCTION: ENGINE 0x104720C0
INT UNetConnection::SendRawBunch( FOutBunch& Bunch, UBOOL InAllowMerge )
{
	guard(UNetConnection::SendRawBunch);
#line 627
	check(!Bunch.ReceivedAck);
	check(!Bunch.IsError());
	OutBunAcc++;
	TimeSensitive = 1;

	FBitWriter Header( MAX_BUNCH_HEADER_BITS );
	Header.WriteBit( 0 );
	Header.WriteBit( Bunch.bOpen || Bunch.bClose );
	if( Bunch.bOpen || Bunch.bClose )
	{
		Header.WriteBit( Bunch.bOpen );
		Header.WriteBit( Bunch.bClose );
	}
	Header.WriteBit( Bunch.bReliable );
	Header.WriteInt( Bunch.ChIndex, MAX_CHANNELS );
	if( Bunch.bReliable )
		Header.WriteInt( Bunch.ChSequence, MAX_CHSEQUENCE );
	if( Bunch.bReliable || Bunch.bOpen )
		Header.WriteInt( Bunch.ChType, CHTYPE_MAX );
	Header.WriteInt( Bunch.GetNumBits(), UNetConnection::MaxPacket*8 );
#line 648
	check(!Header.IsError());

	PreSend( Header.GetNumBits() + Bunch.GetNumBits() );
	AllowMerge     = InAllowMerge;
	Bunch.PacketId = OutPacketId;
	Bunch.Time     = Driver->Time;

	// Where this bunch begins, in case the next one is merged into it.
	LastStart = FBitWriterMark( Out );
	Out.SerializeBits( Header.GetData(), Header.GetNumBits() );
	Out.SerializeBits( Bunch.GetData(), Bunch.GetNumBits() );
	PostSend();

	return Bunch.PacketId;
	unguard;
}

/*-----------------------------------------------------------------------------
	Channels.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10472420
UChannel* UNetConnection::CreateChannel( EChannelType ChType, UBOOL bOpenedLocally, INT ChIndex )
{
	guard(UNetConnection::CreateChannel);
#line 680
	check(UChannel::IsKnownChannelType(ChType));
	AssertValid();

	// Without an index, take the first one that is free.
	if( ChIndex==INDEX_NONE )
	{
		for( ChIndex=0; ChIndex<MAX_CHANNELS; ChIndex++ )
			if( !Channels[ChIndex] )
				break;
		if( ChIndex==MAX_CHANNELS )
			return NULL;
	}
#line 694
	check(ChIndex<MAX_CHANNELS);
	check(Channels[ChIndex]==NULL);

	UChannel* Channel = ConstructObject<UChannel>( UChannel::ChannelClasses[ChType] );
	Channel->Init( this, ChIndex, bOpenedLocally );
	Channels[ChIndex] = Channel;
	OpenChannels.AddItem( Channel );
	return Channel;
	unguard;
}

/*-----------------------------------------------------------------------------
	Polling.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10472630
void UNetConnection::Tick()
{
	guard(UNetConnection::Tick);
	AssertValid();

	// Send the packets that were held back.
	if( PktLag )
	{
		for( INT i=0; i<Delayed.Num(); i++ )
		{
			if( appSeconds()>Delayed(i).SendTime )
			{
				LowLevelSend( &Delayed(i).Data(0), Delayed(i).Data.Num() );
				Delayed.Remove( i );
				i--;
			}
		}
	}

	// Where nothing gets lost, everything counts as acknowledged.
	if( InternalAck )
	{
		LastReceiveTime = Driver->Time;
		for( INT i=OpenChannels.Num()-1; i>=0; i-- )
		{
			UChannel* It = OpenChannels(i);
			for( FOutBunch* Out=It->OutRec; Out; Out=Out->Next )
				Out->ReceivedAck = 1;
			It->OpenAcked = 1;
			It->ReceivedAcks();
		}
	}

	if( Driver->Time-StatUpdateTime>StatPeriod )
	{
		guard(UpdateStats);
		FLOAT RealTime	= Driver->Time - StatUpdateTime;
		InRate			= InByteAcc  / RealTime;
		OutRate			= OutByteAcc / RealTime;
		InPackets		= InPktAcc   / RealTime;
		OutPackets		= OutPktAcc  / RealTime;
		InBunches		= InBunAcc   / RealTime;
		OutBunches		= OutBunAcc  / RealTime;
		InOrder			= InOrdAcc   / RealTime;
		OutOrder		= OutOrdAcc  / RealTime;
		OutLoss			= 100.0 * OutLossAcc / Max(OutPackets,1.f);
		InLoss			= 100.0 * InLossAcc  / Max(InPackets+InLossAcc,1.f);
		if( LagCount )
			AvgLag = LagAcc/LagCount;
		BestLag = AvgLag;

		if( OutLoss>20 || InLoss>20 )
			HighLossCount++;
		else
			HighLossCount=0;

		// Warn the player.
		if( Actor )
		{
			FLOAT PktLoss = ::Max(InLoss,OutLoss) * 0.01;
			FLOAT Lag = BestLag + 1.2*PktLoss;
			Actor->bBadConnectionAlert = !InternalAck && ((Lag>0.8 || CurrentNetSpeed*(1.f-PktLoss)<2000.f) && ActorChannels.FindRef(Actor)) || InPackets<2.f;
		}

		// Start over.
		LagAcc			= 0;
		BestLagAcc		= 9999;
		InByteAcc		= 0;
		OutByteAcc		= 0;
		InPktAcc		= 0;
		OutPktAcc		= 0;
		InBunAcc		= 0;
		OutBunAcc		= 0;
		InLossAcc		= 0;
		OutLossAcc		= 0;
		InOrdAcc		= 0;
		OutOrdAcc		= 0;
		LagCount		= 0;
		StatUpdateTime	= Driver->Time;
		unguard;
	}

	FLOAT DeltaTime = Driver->Time - LastTickTime;
	LastTickTime    = Driver->Time;

	// What the line has sent since then.
	FLOAT DeltaBytes = CurrentNetSpeed * DeltaTime;
	QueuedBytes     -= (INT)DeltaBytes;
	FLOAT AllowedLag = 2.f * DeltaBytes;
	if( QueuedBytes < -AllowedLag )
		QueuedBytes = (INT)(-AllowedLag);

	FLOAT Timeout = (State==USOCK_Pending || !Actor) ? Driver->InitialConnectTimeout : Driver->ConnectionTimeout;
	if( Driver->Time - LastReceiveTime > Timeout )
	{
		if( State!=USOCK_Closed )
			debugf( NAME_DevNet, TEXT("Connection timed out after %f seconds (%f)"), Timeout, Driver->Time - LastReceiveTime );
		State = USOCK_Closed;
	}
	else
	{
		for( INT i=OpenChannels.Num()-1; i>=0; i-- )
			OpenChannels(i)->Tick();

		// A connection without its control channel is closed.
		if( Channels[0]==NULL && (OutReliable[0]!=0 || InReliable[0]!=0) )
			State = USOCK_Closed;
	}

	PurgeAcks();
	if( TimeSensitive || Driver->Time-LastSendTime>Driver->KeepAliveTime )
		FlushNet();
	unguard;
}

/*-----------------------------------------------------------------------------
	The client's player.
-----------------------------------------------------------------------------*/

// The server has sent the client's player: the viewport takes it over.
// FUNCTION: ENGINE 0x10472DA0
void UNetConnection::HandleClientPlayer( APlayerPawn *Pawn )
{
	guard(UNetConnection::HandleClientPlayer);
	UViewport* Viewport = NULL;
#line 851
	check(Pawn->GetLevel()->Engine->Client);
	check(Pawn->GetLevel()->Engine->Client->Viewports.Num());

	guard(InitialPlayerPawn);
	Viewport = Pawn->GetLevel()->Engine->Client->Viewports(0);
	Viewport->Actor->Player   = NULL;
	Viewport->CurrentNetSpeed = CurrentNetSpeed;
	Pawn->Role        = ROLE_AutonomousProxy;
	Pawn->ShowFlags   = SHOW_Backdrop | SHOW_Actors | SHOW_PlayerCtrl | SHOW_RealTime | SHOW_CTVEPlay;
	Pawn->RendMap     = REN_DynLight;
	Pawn->SetPlayer( Viewport );
	Pawn->GetLevel()->Engine->Client->Viewports(0)->Input->ResetInput();
	Pawn->Level->LevelAction = LEVACT_None;
	unguard;

#line 868
	check(State==USOCK_Pending);
	State = USOCK_Open;
	Actor = Pawn;
	unguard;
}

/*-----------------------------------------------------------------------------
	Files.
-----------------------------------------------------------------------------*/

// Starts to download a package; NotifyReceivedFile tells how that went.
// FUNCTION: ENGINE 0x10472F80
void UNetConnection::ReceiveFile( INT PackageIndex )
{
	guard(UNetConnection::ReceiveFile);
#line 885
	check(PackageMap->List.IsValidIndex(PackageIndex));
	FPackageInfo& Info = PackageMap->List( PackageIndex );
	UFileChannel* Ch = (UFileChannel*)CreateChannel( CHTYPE_File, 1 );
	if( !Ch )
	{
		Driver->Notify->NotifyReceivedFile( this, PackageIndex, LocalizeError(TEXT("ChAllocate"),GPackage) );
	}
	else
	{
		Ch->PackageIndex = PackageIndex;
		appStrcpy( Ch->PrettyFilename, PackageMap->List( PackageIndex ).Parent->GetName() );

		// Ask for it.
		FOutBunch Bunch( Ch, 0 );
		Bunch << Info.Guid;
		Bunch.bReliable = 1;
#line 904
		check(!Bunch.IsError());
		Ch->SendBunch( &Bunch, 0 );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
