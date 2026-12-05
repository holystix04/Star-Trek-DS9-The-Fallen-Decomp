/*=============================================================================
	UMapExportCommandlet.cpp: exports maps to .T3D text.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	UMapExportCommandlet.
-----------------------------------------------------------------------------*/

class UMapExportCommandlet : public UCommandlet
{
	DECLARE_CLASS(UMapExportCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x10240940
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// FUNCTION: EDITOR 0x102409A0
	INT Main( const TCHAR* Parms )
	{
		guard(UMapExportCommandlet::Main);

		UObject* Package = NULL;
		GIsRequestingExit = 1;

		// Which maps, by default all of them.
		FString Spec;
		if( !ParseToken(Parms,Spec,0) )
			Spec = TEXT("*.dsm");
		if( Spec.Right(3)!=FString(TEXT("dsm")) )
			appErrorf( TEXT("Filespec must be ?.dsm") );
		FString Wildcard = FString(TEXT("..")) * TEXT("Maps") * Spec;
		TArray<FString> Files = GFileManager->FindFiles( *Wildcard, 1, 0 );
		if( Files.Num()==0 )
			appErrorf( TEXT("Can't find files matching %s"), *Wildcard );

		// Export each map's level beside it.
		for( INT i=0; i<Files.Num(); i++ )
		{
			if( Package )
				UObject::ResetLoaders( Package, 0, 0 );
			GWarn->Logf( TEXT("Loading Map %s..."), Files(i) );
			UPackage* LevelPackage = CreatePackage( NULL, TEXT("MyLevel") );
			UObject* Map = LoadPackage( LevelPackage, *Files(i), LOAD_NoFail );
			for( TObjectIterator<UObject> It; It; ++It )
			{
				if( It->IsA(ULevel::StaticClass()) && It->IsIn(Map) )
				{
					FString Filename = FString(TEXT("..")) * TEXT("Maps") * Files(i).LeftChop(4) + FString(TEXT(".T3D"));
					if( UExporter::ExportToFile( *It, NULL, *Filename, 1, 0 ) )
						GWarn->Logf( TEXT("...Exported %s"), *Filename );
					else
						appErrorf( TEXT("ERROR: Can't export %s"), *Filename );
				}
			}
			UObject::CollectGarbage( RF_Native );
		}
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UMapExportCommandlet);
