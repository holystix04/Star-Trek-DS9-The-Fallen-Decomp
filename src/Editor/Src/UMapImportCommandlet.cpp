/*=============================================================================
	UMapImportCommandlet.cpp: imports a .T3D map and rebuilds it.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	UMapImportCommandlet.
-----------------------------------------------------------------------------*/

class UMapImportCommandlet : public UCommandlet
{
	DECLARE_CLASS(UMapImportCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x102414B0
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// Main's steps below are its own inline functions: what they call is
	// left for last when the compiler expands calls in Main, as it was.

	// Loads the editor's script packages.
	void LoadEditPackages()
	{
		for( INT i=0; i<GEditor->EditPackages.Num(); i++ )
		{
			GWarn->Logf( TEXT("Loading Package %s..."), *GEditor->EditPackages(i) );
			if( !LoadPackage( NULL, *GEditor->EditPackages(i), LOAD_NoWarn ) )
				appErrorf( TEXT("Can't find edit package '%s'"), *GEditor->EditPackages(i) );
		}
	}

	// Starts the editor without a client.
	void StartEditor()
	{
		UClass* EditorEngineClass = UObject::StaticLoadClass( UEditorEngine::StaticClass(), NULL, TEXT("ini:Engine.Engine.EditorEngine"), NULL, LOAD_NoFail | LOAD_DisallowFiles, NULL );
		GEditor = ConstructObject<UEditorEngine>( EditorEngineClass );
		GEditor->UseSound = 0;
		GEditor->Client = NULL;
		GEditor->InitEditor();
		GEditor->Trans = GEditor->CreateTrans();
	}

	// Gives the editor an empty level.
	void CreateLevel()
	{
		UPackage* LevelPackage = CreatePackage( NULL, TEXT("MyLevel") );
		GEditor->Level = new( LevelPackage, TEXT("MyLevel") )ULevel( GEditor, 0 );
	}

	// FUNCTION: EDITOR 0x10241510
	INT Main( const TCHAR* Parms )
	{
		guard(UMapImportCommandlet::Main);

		// Which text maps, by default all of them.
		FString Spec;
		if( !ParseToken(Parms,Spec,0) )
			Spec = TEXT("*.t3d");
		if( Spec.Right(3)!=FString(TEXT("t3d")) )
			appErrorf( TEXT("Filespec must be ?.t3d") );
		FString Wildcard = FString(TEXT("..")) * TEXT("Maps") * Spec;
		TArray<FString> Files = GFileManager->FindFiles( *Wildcard, 1, 0 );
		if( Files.Num()==0 )
			appErrorf( TEXT("Can't find files matching %s"), *Wildcard );

		// Start the editor without a client.
		StartEditor();

		// Load the script packages.
		BeginLoad();
		LoadEditPackages();
		EndLoad();
		CreateLevel();

		// Load every texture and sound package.
		Wildcard = FString(TEXT("..\\Textures\\*.utx"));
		TArray<FString> TextureFiles = GFileManager->FindFiles( *Wildcard, 1, 0 );
		INT i;
		for( i=0; i<TextureFiles.Num(); i++ )
		{
			GWarn->Logf( TEXT("Loading Texture Package '%s'..."), TextureFiles(i) );
			if( !LoadPackage( NULL, *TextureFiles(i), LOAD_NoWarn ) )
				appErrorf( TEXT("ERROR: Can't load package '%s'"), TextureFiles(i) );
		}
		Wildcard = FString(TEXT("..\\Sounds\\*.uax"));
		TArray<FString> SoundFiles = GFileManager->FindFiles( *Wildcard, 1, 0 );
		for( i=0; i<SoundFiles.Num(); i++ )
		{
			GWarn->Logf( TEXT("Loading Sound Package '%s'..."), SoundFiles(i) );
			if( !LoadPackage( NULL, *SoundFiles(i), LOAD_NoWarn ) )
				appErrorf( TEXT("ERROR: Can't load package '%s'"), SoundFiles(i) );
		}

		// Import, rebuild, light and save.
		if( Files.Num()>0 )
		{
			GEditor->Exec( TEXT("MAP IMPORT FILE=..\\Maps\\simple.t3d"), *GLog );
			GEditor->Exec( TEXT("MAP REBUILD"), *GLog );
			GEditor->Exec( TEXT("BSP REBUILD GOOD BALANCE=15 ZONES OPTGEOM"), *GLog );
			GEditor->Exec( TEXT("LIGHT APPLY SELECTED=off"), *GLog );
			GEditor->Exec( TEXT("MAP SAVE FILE=..\\Maps\\Simple.dsm"), *GLog );
			GEditor->Exec( TEXT("MAP NEW"), *GLog );
		}
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UMapImportCommandlet);
