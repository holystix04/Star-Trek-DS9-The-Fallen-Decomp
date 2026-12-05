/*=============================================================================
	AInternetLink.h: Class functions residing in the AInternetLink class.
=============================================================================*/

	// Constructors.
	AInternetLink();

	// UObject interface.
	void Destroy();

	// AActor interface.
	UBOOL Tick( FLOAT DeltaTime, enum ELevelTick TickType );

	// AInternetLink interface. Script stores both as plain integers.
	// FUNCTION: IPDRV 0x10705A60
	SOCKET& GetSocket()
	{
		return *(SOCKET*)&Socket;
	}
	// FUNCTION: IPDRV 0x10705A80
	FResolveInfo*& GetResolveInfo()
	{
		return *(FResolveInfo**)&PrivateResolveInfo;
	}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
