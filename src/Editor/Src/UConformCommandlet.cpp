/*=============================================================================
	UConformCommandlet.cpp: resaves a package so that its export order
	follows an older version of it.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	UConformCommandlet.
-----------------------------------------------------------------------------*/

class UConformCommandlet : public UCommandlet
{
	DECLARE_CLASS(UConformCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x1023EC40
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// FUNCTION: EDITOR 0x1023ECA0
	INT Main( const TCHAR* Parms )
	{
		guard(UConformCommandlet::Main);

		FString Src, Old;
		if( !ParseToken(Parms,Src,0) )
			appErrorf( TEXT("Source file not specified") );
		if( !ParseToken(Parms,Old,0) )
			appErrorf( TEXT("Old file not specified") );

		// Open the old version under another name, then load the new one.
		GWarn->Log( TEXT("Loading...") );
		BeginLoad();
		ULinkerLoad* OldLinker = UObject::GetPackageLinker( CreatePackage(NULL,*(Old+FString(TEXT("_OLD")))), *Old, LOAD_NoWarn|LOAD_NoVerify, NULL, NULL );
		EndLoad();
		UObject* NewPackage = LoadPackage( NULL, *Src, LOAD_NoFail );
		if( !OldLinker )
			appErrorf( TEXT("Old file '%s' load failed"), *Old );
		if( !NewPackage )
			appErrorf( TEXT("New file '%s' load failed"), *Src );

		// Save the new one in the old one's order.
		GWarn->Log( TEXT("Saving...") );
		SavePackage( NewPackage, NULL, RF_Standalone, *Src, GError, OldLinker );
		GWarn->Logf( TEXT("File %s successfully conformed to %s..."), *Src, *Old );
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UConformCommandlet);
