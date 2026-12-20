/*=============================================================================
	CTVE_Hud.cpp: The heads-up display's list of saved games.
=============================================================================*/

#include "EnginePrivate.h"

// Calibration only, as in EnginePrivate.h: with 9 to 51 more symbols ahead
// of it, execLoadByFileID's register reloads come in the original's order.
struct FHudSymbolCount0 {};
struct FHudSymbolCount1 {};
struct FHudSymbolCount2 {};
struct FHudSymbolCount3 {};

IMPLEMENT_CLASS(ACTVE_Hud);

// Longest file name looked at.
#define MAX_SAVE_NAME 128

/*-----------------------------------------------------------------------------
	Natives.
-----------------------------------------------------------------------------*/

// Hands every saved game to the script, with its name and playing time taken
// from a file name like "Name_of_game-3661.dsa" (in seconds).
//
// Bugs of the original's, kept here to match:
// - Both appStrcpy's copy a file name of any length into 128 characters on
//   the stack. A name typed at the console (SAVEGAME <name>, which writes
//   <name>.dsa) that is long enough overflows them when the Load Game screen
//   lists it.
// - The loop copies the time's terminator along with its digits, but with 8
//   digits or more it stops first, and appAtoi reads past Seconds. The
//   TimeText[k+1] = 0 after it was presumably meant for Seconds; it ends
//   nothing.
// A fix bounds both copies (appStrncpy, ARRAY_COUNT), walks each name to its
// terminator, and always ends Seconds; Defiant carries it. The list is loaded
// from by position, not by name, so a shortened name does no harm.
// FUNCTION: ENGINE 0x10342E60
void ACTVE_Hud::execDrawLoadGameList( FFrame& Stack, RESULT_DECL )
{
	guard(ACTVE_Hud::execDrawLoadGameList);
	P_FINISH;

	INT     Id = 0;
	FString Wildcard;
	Wildcard = TEXT("*.dsa");
	FString Path = FString(TEXT("..")) * TEXT("Save") * Wildcard;
	TArray<FString> Files = GFileManager->FindFilesSortedByDate( *Path, 1, 0 );
	for( INT i=0; i<Files.Num(); i++ )
	{
		Id++;
		FString File = Files(i);
		TCHAR FileName[MAX_SAVE_NAME];
		TCHAR Name[MAX_SAVE_NAME];
		TCHAR TimeText[64];
		TCHAR Seconds[8];

		// Drop the extension.
		appStrcpy( FileName, *File );
		INT Dot = MAX_SAVE_NAME-1;
		INT j;
		for( j=0; j<MAX_SAVE_NAME; j++ )
		{
			if( FileName[j]==0 )
			{
				Dot = j;
				break;
			}
			if( FileName[j]=='.' )
				Dot = j;
		}
		FileName[Dot] = 0;

		// The name ends at the dash.
		appStrcpy( Name, FileName );
		INT Dash = -1;
		for( j=0; j<MAX_SAVE_NAME; j++ )
		{
			if( Name[j]=='-' )
				Dash = j;
			if( Name[j]==0 )
				break;
		}
		if( Dash > 0 )
			Name[Dash] = 0;
		for( j=0; j<MAX_SAVE_NAME; j++ )
			if( Name[j]=='_' )
				Name[j] = ' ';

		if( appStrcmp( TEXT("QuickSave"), Name )==0 )
		{
			eventDrawLoadGameFile( Id, Name, TEXT("") );
		}
		else
		{
			TCHAR MinText[8];
			TCHAR SecText[8];
			if( Dash != -1 )
			{
				INT k = 0;
				for( j=Dash+1; j<MAX_SAVE_NAME; j++ )
				{
					Seconds[k] = FileName[j];
					k++;
					if( k>=8 || FileName[j]==0 )
						break;
				}
				if( k < 7 )
					TimeText[k+1] = 0;
			}
			else
			{
				appStrcpy( Seconds, TEXT("00") );
			}

			INT Time  = appAtoi( Seconds );
			INT Hours = Time / 3600;
			Time -= Hours * 3600;
			INT Mins  = Time / 60;
			Time -= Mins * 60;
			if( Mins < 10 )
				appSprintf( MinText, TEXT("0%i"), Mins );
			else
				appSprintf( MinText, TEXT("%i"), Mins );
			if( Time < 10 )
				appSprintf( SecText, TEXT("0%i"), Time );
			else
				appSprintf( SecText, TEXT("%i"), Time );
			appSprintf( TimeText, TEXT("%i:%s.%s"), Hours, MinText, SecText );
			eventDrawLoadGameFile( Id, Name, TimeText );
		}
	}
	unguard;
}

// Has the script load a game by its place in the list.
// FUNCTION: ENGINE 0x103437B0
void ACTVE_Hud::execLoadByFileID( FFrame& Stack, RESULT_DECL )
{
	guard(ACTVE_Hud::execNumLoadFiles);
	P_GET_INT(FileID);
	P_FINISH;

	INT     Id = 0;
	FString Wildcard;
	Wildcard = TEXT("*.dsa");
	FString Path = FString(TEXT("..")) * TEXT("Save") * Wildcard;
	TArray<FString> Files = GFileManager->FindFilesSortedByDate( *Path, 1, 0 );
	for( INT i=0; i<Files.Num(); i++ )
	{
		Id++;
		if( Id == FileID )
		{
			eventHudLoadFile( Files(i) );
			break;
		}
	}
	unguard;
}

// Deletes a game by its place in the list.
// FUNCTION: ENGINE 0x10343B00
void ACTVE_Hud::execDeleteByFileID( FFrame& Stack, RESULT_DECL )
{
	guard(ACTVE_Hud::execNumLoadFiles);
	P_GET_INT(FileID);
	P_FINISH;

	INT     Id = 0;
	FString Wildcard;
	Wildcard = TEXT("*.dsa");
	FString Path = FString(TEXT("..")) * TEXT("Save") * Wildcard;
	TArray<FString> Files = GFileManager->FindFilesSortedByDate( *Path, 1, 0 );
	for( INT i=0; i<Files.Num(); i++ )
	{
		Id++;
		if( Id == FileID )
		{
			FString File = FString(TEXT("..")) * TEXT("Save") * Files(i);
			// The original passes the string itself, whose first member is its text.
			debugf( TEXT("Deleting File %s"), File );
			GFileManager->Delete( *File, 0, 0 );
			break;
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
