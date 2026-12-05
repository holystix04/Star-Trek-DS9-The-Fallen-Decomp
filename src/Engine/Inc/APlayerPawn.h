/*=============================================================================
	APlayerPawn.h: A player pawn.
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

	// AActor interface.
	INT* GetOptimizedRepList( BYTE* InDefault, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map );

	// APlayerPawn interface.
	void SetPlayer( UPlayer* Player );

	// PlayerPawn Render Control Interface (RCI).
	// Override the operations in the game-specific PlayerPawn class to control rendering
	virtual bool ClearScreen();
	virtual bool RecomputeLighting();
	virtual bool CanSee( const AActor* Actor );
	virtual INT GetViewZone( INT iViewZone, const UModel* Model );
	virtual bool IsZoneVisible( INT iZone );
	virtual bool IsSurfVisible( const FBspNode* Node, INT iZone, const FBspSurf* Poly );
	virtual bool IsActorVisible( const AActor* Actor );

	// Calibration only (the original has no such types): VC6 breaks register
	// ties by a hash of its numbered local names (EnginePrivate.h). With these
	// 50 symbols here and the 14 at the start of ACamera.h, the copy
	// constructor of this class matches and the code after it is unchanged.
	struct FPlayerPawnSymbolCount0 {};
	struct FPlayerPawnSymbolCount1 {};
	struct FPlayerPawnSymbolCount2 {};
	struct FPlayerPawnSymbolCount3 {};
	struct FPlayerPawnSymbolCount4 {};
	struct FPlayerPawnSymbolCount5 {};
	class FPlayerPawnSymbolCount6;
	class FPlayerPawnSymbolCount7;

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
