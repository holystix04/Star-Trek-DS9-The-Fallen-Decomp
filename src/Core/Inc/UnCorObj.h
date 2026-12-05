/*=============================================================================
	UnCorObj.h: Standard core object definitions.
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

/*-----------------------------------------------------------------------------
	UPackage.
-----------------------------------------------------------------------------*/

//
// A package.
//
class CORE_API UPackage : public UObject
{
	DECLARE_CLASS(UPackage,UObject,0,Core)

	// Variables.
	void* DllHandle;
	UBOOL AttemptedBind;
	DWORD PackageFlags;

	// Constructors.
	UPackage();

	// UObject interface.
	void Destroy();
	void Serialize( FArchive& Ar );

	// UPackage interface.
	void* GetDllExport( const TCHAR* ExportName, UBOOL Checked );
};

/*-----------------------------------------------------------------------------
	USubsystem.
-----------------------------------------------------------------------------*/

//
// A subsystem.
//
class CORE_API USubsystem : public UObject, public FExec
{
	DECLARE_ABSTRACT_CLASS(USubsystem,UObject,CLASS_Transient,Core)
	NO_DEFAULT_CONSTRUCTOR(USubsystem)

	// USubsystem interface.
	virtual void Tick( FLOAT DeltaTime )
	{}
};

/*-----------------------------------------------------------------------------
	UCommandlet.
-----------------------------------------------------------------------------*/

//
// A command-line applet.
//
struct UCommandlet_eventMain_Parms
{
	FString InParms;
	INT ReturnValue;
};
// Calibration: VC6 orders some register reloads by a hash of the numbers it
// gives names, and the hash repeats every 64 names. Ten placeholders here
// make the implicit copy constructor below reload its pointers in the
// original's order (9 to 12 do); the 54 after the class bring the count back
// to a multiple of 64, so nothing that follows moves.
class FSymbolCountCommandlet0; class FSymbolCountCommandlet1; class FSymbolCountCommandlet2; class FSymbolCountCommandlet3;
class FSymbolCountCommandlet4; class FSymbolCountCommandlet5; class FSymbolCountCommandlet6; class FSymbolCountCommandlet7;
class FSymbolCountCommandlet8; class FSymbolCountCommandlet9;
class CORE_API UCommandlet : public UObject
{
	DECLARE_CLASS(UCommandlet,UObject,CLASS_Transient|CLASS_Abstract|CLASS_Localized,Core)
	FString HelpCmd, HelpOneLiner, HelpUsage, HelpWebLink;
	FStringNoInit HelpParm[16], HelpDesc[16];
	UCommandlet();
	BITFIELD LogToStdout   :1;
	BITFIELD IsServer      :1;
	BITFIELD IsClient      :1;
	BITFIELD IsEditor      :1;
	BITFIELD LazyLoad      :1;
	BITFIELD ShowErrorCount:1;
	BITFIELD ShowBanner    :1;
	virtual INT Main( const TCHAR* Parms );
	DECLARE_FUNCTION(execMain)
    INT eventMain(const FString& InParms)
    {
		UCommandlet_eventMain_Parms Parms;
        Parms.InParms=InParms;
        ProcessEvent(FindFunctionChecked(NAME_Main),&Parms);
		return Parms.ReturnValue;
    }
};
class FSymbolCountCommandlet10; class FSymbolCountCommandlet11; class FSymbolCountCommandlet12; class FSymbolCountCommandlet13;
class FSymbolCountCommandlet14; class FSymbolCountCommandlet15; class FSymbolCountCommandlet16; class FSymbolCountCommandlet17;
class FSymbolCountCommandlet18; class FSymbolCountCommandlet19; class FSymbolCountCommandlet20; class FSymbolCountCommandlet21;
class FSymbolCountCommandlet22; class FSymbolCountCommandlet23; class FSymbolCountCommandlet24; class FSymbolCountCommandlet25;
class FSymbolCountCommandlet26; class FSymbolCountCommandlet27; class FSymbolCountCommandlet28; class FSymbolCountCommandlet29;
class FSymbolCountCommandlet30; class FSymbolCountCommandlet31; class FSymbolCountCommandlet32; class FSymbolCountCommandlet33;
class FSymbolCountCommandlet34; class FSymbolCountCommandlet35; class FSymbolCountCommandlet36; class FSymbolCountCommandlet37;
class FSymbolCountCommandlet38; class FSymbolCountCommandlet39; class FSymbolCountCommandlet40; class FSymbolCountCommandlet41;
class FSymbolCountCommandlet42; class FSymbolCountCommandlet43; class FSymbolCountCommandlet44; class FSymbolCountCommandlet45;
class FSymbolCountCommandlet46; class FSymbolCountCommandlet47; class FSymbolCountCommandlet48; class FSymbolCountCommandlet49;
class FSymbolCountCommandlet50; class FSymbolCountCommandlet51; class FSymbolCountCommandlet52; class FSymbolCountCommandlet53;
class FSymbolCountCommandlet54; class FSymbolCountCommandlet55; class FSymbolCountCommandlet56; class FSymbolCountCommandlet57;
class FSymbolCountCommandlet58; class FSymbolCountCommandlet59; class FSymbolCountCommandlet60; class FSymbolCountCommandlet61;
class FSymbolCountCommandlet62; class FSymbolCountCommandlet63;

/*-----------------------------------------------------------------------------
	ULanguage.
-----------------------------------------------------------------------------*/

//
// A language (special case placeholder class).
//
class CORE_API ULanguage : public UObject
{
	DECLARE_ABSTRACT_CLASS(ULanguage,UObject,CLASS_Transient,Core)
	NO_DEFAULT_CONSTRUCTOR(ULanguage)
	ULanguage* SuperLanguage;
};

/*-----------------------------------------------------------------------------
	UTextBuffer.
-----------------------------------------------------------------------------*/

//
// An object that holds a bunch of text.  The text is contiguous and, if
// of nonzero length, is terminated by a NULL at the very last position.
//
class CORE_API UTextBuffer : public UObject, public FOutputDevice
{
	DECLARE_CLASS(UTextBuffer,UObject,0,Core)

	// Variables.
	INT Pos, Top;
	FString Text;

	// Constructors.
	UTextBuffer( const TCHAR* Str=TEXT("") );

	// UObject interface.
	void Serialize( FArchive& Ar );

	// FOutputDevice interface.
	void Serialize( const TCHAR* Data, EName Event );
};

/*----------------------------------------------------------------------------
	USystem.
----------------------------------------------------------------------------*/

class CORE_API USystem : public USubsystem
{
	DECLARE_CLASS(USystem,USubsystem,CLASS_Config,Core)

	// Variables.
#if 0 //LMode added by Legend on 4/12/2000 (not in build 338)
	//
	// a licensee configurable INI setting that can be used to augment
	// the behavior of LicenseeVer -- especially useful in supporting
	// the transition from "before LiceseeVer" to the new build; for
	// salvaging maps that have licensee-specific data.
	//
	INT LicenseeMode; 
#endif
	INT PurgeCacheDays;
	FString SavePath;
	FString MP3Path;			// Build 338: where music is looked for.
	FString CachePath;
	FString CacheExt;
	TArray<FString> Paths;
	TArray<FString> DebugFilters;	// Build 338.
	TArray<FName> Suppress;

	// Constructors.
	void StaticConstructor();
	USystem();

	// FExec interface.
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar=*GLog );
};

/*----------------------------------------------------------------------------
	The End.
----------------------------------------------------------------------------*/
