/*=============================================================================
	UBatchExportCommandlet.cpp: exports every object of a class in a
	package to files.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	UBatchExportCommandlet.
-----------------------------------------------------------------------------*/

class UBatchExportCommandlet : public UCommandlet
{
	DECLARE_CLASS(UBatchExportCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x1023C3E0
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// FUNCTION: EDITOR 0x1023C440
	INT Main( const TCHAR* Parms )
	{
		guard(UBatchExportCommandlet::Main);

		// Package, exporter class, extension and destination.
		FString Pkg, Cls, Ext, Path;
		if( !ParseToken(Parms,Pkg,0) )
			appErrorf( TEXT("Package file not specified") );
		if( !ParseToken(Parms,Cls,0) )
			appErrorf( TEXT("Exporter not specified") );
		if( !ParseToken(Parms,Ext,0) )
			appErrorf( TEXT("File extension not specified") );
		if( !ParseToken(Parms,Path,0) )
			Path = TEXT(".");
		if( Ext.Left(1)==TEXT(".") )
			Ext = Ext.Mid(1);

		UClass* Class = FindObjectChecked<UClass>( ANY_PACKAGE, *Cls );
		GWarn->Logf( TEXT("Loading package %s..."), *Pkg );
		UObject* Package = LoadPackage( NULL, *Pkg, LOAD_NoFail );
		if( !GFileManager->MakeDirectory( *Path, 1 ) )
			appErrorf( TEXT("Failed to make directory %s"), *Path );

		// Write out each object of the class.
		for( TObjectIterator<UObject> It; It; ++It )
		{
			if( It->IsA(Class) && It->IsIn(Package) )
			{
				FString Filename = Path * It->GetName() + TEXT(".") + Ext;
				if( UExporter::ExportToFile( *It, NULL, *Filename, 1, 0 ) )
					GWarn->Logf( TEXT("Exported %s to %s"), It->GetFullName(), *Filename );
				else
					appErrorf( TEXT("Can't export %s to file %s"), It->GetFullName(), *Filename );
			}
		}
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UBatchExportCommandlet);
