/*=============================================================================
	UnPlayer.cpp: Players.
=============================================================================*/

#include "EnginePrivate.h"

/*-----------------------------------------------------------------------------
	UPlayer.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10436D80
UPlayer::UPlayer()
{}

// FUNCTION: ENGINE 0x10436DD0
void UPlayer::Serialize( FArchive& Ar )
{
	guard(UPlayer::Serialize);
	Super::Serialize( Ar );
	unguard;
}

// FUNCTION: ENGINE 0x10436E70
void UPlayer::Destroy()
{
	guard(UPlayer::Destroy);
	if( GIsRunning && Actor )
	{
		ULevel* Level = Actor->GetLevel();
		Actor->Player = NULL;
		Level->DestroyActor( Actor, 1 );
		Actor = NULL;
	}
	Super::Destroy();
	unguard;
}

// Offers a console command to the level, then to the game, the HUD, the
// player's own actor and inventory, and last to the engine.
// FUNCTION: ENGINE 0x10436F40
UBOOL UPlayer::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UPlayer::Exec);
	if( Actor && Actor->GetLevel()->Exec(Cmd,Ar) )
		return 1;
	if( Actor && Actor->Level && Actor->Level->Game && Actor->Level->Game->ScriptConsoleExec(Cmd,Ar,Actor) )
		return 1;
	if( Actor && Actor->myHUD && Actor->myHUD->ScriptConsoleExec(Cmd,Ar,Actor) )
		return 1;
	if( Actor && Actor->ScriptConsoleExec(Cmd,Ar,Actor) )
		return 1;
	if( Actor )
	{
		for( AInventory* Inv=Actor->Inventory; Inv; Inv=Inv->Inventory )
			if( Inv->ScriptConsoleExec(Cmd,Ar,Actor) )
				return 1;
	}
	if( Actor && Actor->GetLevel()->Engine->Exec(Cmd,Ar) )
		return 1;
	else
		return 0;
	unguard;
}
IMPLEMENT_CLASS(UPlayer);

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
