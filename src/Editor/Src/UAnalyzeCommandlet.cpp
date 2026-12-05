/*=============================================================================
	UAnalyzeCommandlet.cpp: rebuilds one script package from its .uc files,
	logging to <Package>.txt.
=============================================================================*/

#include "EditorPrivate.h"
#include "FOutputDeviceFile.h"

// GLOBAL: EDITOR 0x10398F28
FOutputDeviceFile AnalyzeLog;

/*-----------------------------------------------------------------------------
	UAnalyzeCommandlet.
-----------------------------------------------------------------------------*/

class UAnalyzeCommandlet : public UCommandlet
{
	DECLARE_CLASS(UAnalyzeCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x1023B230
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// FUNCTION: EDITOR 0x1023B290
	INT Main( const TCHAR* Parms )
	{
		guard(UAnalyzeCommandlet::Main);

		// The package to analyze, and its log.
		FString PackageName;
		if( !ParseToken(Parms,PackageName,0) )
			appErrorf( TEXT("Package file not specified") );
		FString LogFilename = PackageName + FString(TEXT(".txt"));
		appStrcpy( AnalyzeLog.Filename, *LogFilename );
		GNull = &AnalyzeLog;
		GNull->Logf( NAME_None, TEXT("Name Global Mesh Texture Mips Flic Sound") );

		// Start the editor.
		UClass* EditorEngineClass = UObject::StaticLoadClass( UEditorEngine::StaticClass(), NULL, TEXT("ini:Engine.Engine.EditorEngine"), NULL, LOAD_NoFail | LOAD_DisallowFiles, NULL );
		GEditor = ConstructObject<UEditorEngine>( EditorEngineClass );
		GEditor->UseSound = 0;
		GEditor->InitEditor();
		GIsRequestingExit = 1;

		// Load the packages before ours; rebuild ours from its sources.
		UClassFactoryUC* ClassFactory = new UClassFactoryUC;
		for( INT i=0; i<GEditor->EditPackages.Num(); i++ )
		{
			const TCHAR* Pkg = *GEditor->EditPackages(i);
			if( FString(Pkg)==PackageName )
			{
				GWarn->Logf( TEXT("*** Analyzing %s.u ***"), PackageName );
				UPackage* PkgObject = CreatePackage( NULL, Pkg );
				PkgObject->PackageFlags &= ~(PKG_AllowDownload|PKG_ClientOptional|PKG_ServerSideOnly);
				FString IniName = FString(TEXT("..")) * Pkg * TEXT("Classes") * Pkg * TEXT("%s.upkg");
				UBOOL B=0;
				if( GConfig->GetBool(TEXT("Flags"), TEXT("AllowDownload"), B, *IniName) && B )
					PkgObject->PackageFlags |= PKG_AllowDownload;
				if( GConfig->GetBool(TEXT("Flags"), TEXT("ClientOptional"), B, *IniName) && B )
					PkgObject->PackageFlags |= PKG_ClientOptional;
				if( GConfig->GetBool(TEXT("Flags"), TEXT("ServerSideOnly"), B, *IniName) && B )
					PkgObject->PackageFlags |= PKG_ServerSideOnly;

				// Import every class file.
				FString Spec = FString(TEXT("..")) * Pkg * TEXT("Classes") * TEXT("*.uc");
				TArray<FString> Files = GFileManager->FindFiles( *Spec, 1, 0 );
				if( Files.Num()==0 )
					appErrorf( TEXT("Can't find files matching %s"), *Spec );
				for( INT j=0; j<Files.Num(); j++ )
				{
					FString Filename = FString(TEXT("..")) * Pkg * TEXT("Classes") * Files(j);
					FString ClassName = Files(j).LeftChop(3);
					ImportObject<UClass>( PkgObject, *ClassName, RF_Public|RF_Standalone, *Filename, NULL, ClassFactory );
				}

				// Every script superclass must exist.
				for( TObjectIterator<UClass> It; It; ++It )
					if( It->ScriptText && It->GetSuperClass() && !It->GetSuperClass()->ScriptText )
						appErrorf( TEXT("Superclass %s of class %s not found"), It->GetSuperClass()->GetName(), It->GetName() );

				// Compile.
				GEditor->GodMode = 1;
				GEditor->bBootstrapping = 1;
				GEditor->MakeScripts( GWarn, 0, 1 );
				GEditor->bBootstrapping = 0;
				GEditor->GodMode = 0;
				break;
			}
			else
			{
				FString Filename = FString(Pkg) + TEXT(".u");
				GWarn->Logf( TEXT("Loading %s..."), Pkg );
				if( !LoadPackage( NULL, *Filename, LOAD_NoWarn ) )
					appErrorf( TEXT("Could not load package %s"), Pkg );
			}
		}
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UAnalyzeCommandlet);
