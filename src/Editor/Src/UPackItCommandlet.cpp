/*=============================================================================
	UPackItCommandlet.cpp: strips the sound and texture packages of a pack.
	Each package keeps only what a pack file names or what something else
	refers to; the rest is deleted and the package saved to a new place.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	Helpers.
-----------------------------------------------------------------------------*/

// A package being stripped, and how much was deleted from it.
struct FPackInfo
{
	TCHAR		Name[256];
	UObject*	Package;
	INT			Textures;
	INT			Sounds;
	INT			Actors;
};

// GLOBAL: EDITOR 0x103CDF48
static TArray<FPackInfo> PackageList;

// Counts the references from one object to another.
class FArchiveCountRefs : public FArchive
{
public:
	FArchiveCountRefs( UObject* InFind, UObject* Src );
	INT GetCount()
	{
		return Count;
	}
	FArchive& operator<<( class UObject*& Obj )
	{
		if( Obj==Find )
			Count++;
		return *this;
	}
protected:
	UObject* Find;
	INT Count;
};

// FUNCTION: EDITOR 0x102D0B90
FArchiveCountRefs::FArchiveCountRefs( UObject* InFind, UObject* Src )
: Find(InFind), Count(0)
{
	Src->Serialize( *this );
}

// Whether any object refers to Obj.
inline UBOOL IsRef( UObject* Obj )
{
	for( FObjectIterator Other; Other; ++Other )
	{
		FArchiveCountRefs Ar( Obj, *Other );
		if( Ar.GetCount() )
			return 1;
	}
	return 0;
}

/*-----------------------------------------------------------------------------
	UPackItCommandlet.
-----------------------------------------------------------------------------*/

class UPackItCommandlet : public UCommandlet
{
	DECLARE_CLASS(UPackItCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x102CFC30
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// Adds the sound and texture packages among Files to the list.
	// FUNCTION: EDITOR 0x102D1230
	void AddPackagesToList( TArray<FString> Packages, TArray<FString> Files )
	{
		guard(UPackItCommandlet::AddPackagesToList);
		for( INT i=0; i<Files.Num(); i++ )
		{
			if( Files(i).Right(4)==FString(TEXT(".uax")) || Files(i).Right(4)==FString(TEXT(".utx")) )
			{
				GWarn->Logf( TEXT("Loading Package %s..."), *Files(i) );
				FPackInfo Info;
				Info.Textures = Info.Sounds = Info.Actors = 0;
				appStrcpy( Info.Name, *Files(i) );
				Info.Package = UObject::LoadPackage( NULL, *Files(i), LOAD_NoFail );
				PackageList.AddItem( Info );
			}
		}
		unguard;
	}

	// Loads the script packages, then the sound and texture packages
	// matching Wildcard.
	// FUNCTION: EDITOR 0x102D0C50
	void LoadPackages( TArray<FString> Packages, FString Wildcard )
	{
		guard(UPackItCommandlet::LoadPackages);
		FString Path;
		TArray<FString> Unused;

		Path = FString(TEXT("*.u"));
		TArray<FString> ScriptFiles = GFileManager->FindFiles( *Path, 1, 0 );
		Path = FString(TEXT("..\\Sounds")) * Wildcard;
		TArray<FString> SoundFiles = GFileManager->FindFiles( *Path, 1, 0 );
		Path = FString(TEXT("..\\Textures")) * Wildcard;
		TArray<FString> TextureFiles = GFileManager->FindFiles( *Path, 1, 0 );

		for( INT i=0; i<ScriptFiles.Num(); i++ )
		{
			GWarn->Logf( TEXT("Loading Package %s..."), *ScriptFiles(i) );
			UObject::LoadPackage( NULL, *ScriptFiles(i), LOAD_NoWarn );
		}
		AddPackagesToList( Packages, SoundFiles );
		AddPackagesToList( Packages, TextureFiles );
		unguard;
	}

	// PackIt Wildcard PackFile Path: the pack file has lines of the form
	// "texture Name", "sound Name" or "actor Name" (or a_texture and so
	// on) for what must be kept.
	// FUNCTION: EDITOR 0x102CFC90
	INT Main( const TCHAR* Parms )
	{
		guard(UPackItCommandlet::Main);

		FString PackageWildcard, PackFile, PathName;
		if( !ParseToken(Parms,PackageWildcard,0) )
			appErrorf( TEXT("Package file not specified") );
		if( !ParseToken(Parms,PackFile,0) )
			appErrorf( TEXT("Ascii pack file not specified") );
		if( !ParseToken(Parms,PathName,0) )
			appErrorf( TEXT("Path name not specified") );
		if( !GFileManager->MakeDirectory( *PathName, 1 ) )
			appErrorf( TEXT("Failed to make directory %s"), *PathName );

		TArray<FString> Packages;
		LoadPackages( Packages, PackageWildcard );
		if( PackageList.Num()==0 )
			appErrorf( TEXT("Could not load any packages") );

		// What the pack file says to keep.
		GWarn->Logf( TEXT("Loading pack file %s..."), *PackFile );
		UTextBuffer* Text = ImportObject<UTextBuffer>( UObject::GetTransientPackage(), NAME_None, 0, *PackFile, NULL, NULL, NULL, GWarn );
		if( Text==NULL )
			appErrorf( TEXT("Could not load pack file") );
		TArray<FString> KeepTextures, KeepSounds, KeepActors;
		const TCHAR* Data = *Text->Text;
		TCHAR Line[256];
		while( ParseLine( &Data, Line, ARRAY_COUNT(Line) ) )
		{
			UBOOL IsActor=0, IsSound=0, IsTexture=0;
			const TCHAR* Str = Line;
			TCHAR Token[128];
			while( ParseToken( Str, Token, ARRAY_COUNT(Token), 0 ) )
			{
				if( IsTexture==1 )
				{
					new(KeepTextures)FString(Token);
					break;
				}
				else if( IsSound==1 )
				{
					new(KeepSounds)FString(Token);
					break;
				}
				else if( IsActor==1 )
				{
					new(KeepActors)FString(Token);
					break;
				}
				else if( !appStrcmp(Token,TEXT("texture")) || !appStrcmp(Token,TEXT("a_texture")) )
					IsTexture = 1;
				else if( !appStrcmp(Token,TEXT("sound")) || !appStrcmp(Token,TEXT("a_sound")) )
					IsSound = 1;
				else if( !appStrcmp(Token,TEXT("actor")) || !appStrcmp(Token,TEXT("a_actor")) )
					IsActor = 1;
			}
		}
		delete Text;

		// Delete what is neither kept nor referred to, then save.
		INT TotalTextures=0, TotalSounds=0, TotalActors=0;
		for( INT i=0; i<PackageList.Num(); i++ )
		{
			FPackInfo& Info = PackageList(i);
			UObject* Package = Info.Package;
			GWarn->Logf( TEXT("------------------------------") );
			GWarn->Logf( TEXT("Analyzing %s...."), Info.Name );
			for( TObjectIterator<UObject> It; It; ++It )
			{
				if( !It->IsIn(Package) )
					continue;
				if( It->IsA(UTexture::StaticClass()) )
				{
					for( INT j=0; j<KeepTextures.Num(); j++ )
						if( !appStrcmp( *KeepTextures(j), It->GetName() ) )
							break;
					if( j!=KeepTextures.Num() )
						continue;
					if( IsRef( *It ) )
						continue;
					Info.Textures++;
					delete *It;
				}
				else if( It->IsA(USound::StaticClass()) )
				{
					for( INT j=0; j<KeepSounds.Num(); j++ )
						if( !appStrcmp( *KeepSounds(j), It->GetName() ) )
							break;
					if( j!=KeepSounds.Num() )
						continue;
					if( IsRef( *It ) )
						continue;
					Info.Sounds++;
					delete *It;
				}
				else if( It->IsA(AActor::StaticClass()) )
				{
					for( INT j=0; j<KeepActors.Num(); j++ )
						if( !appStrcmp( *KeepActors(j), It->GetName() ) )
							break;
					if( j!=KeepActors.Num() )
						continue;
					if( IsRef( *It ) )
						continue;
					Info.Actors++;
					delete *It;
				}
			}
			GWarn->Logf( TEXT("[Deleted] Textures:%d Sounds:%d Actors:%d"), Info.Textures, Info.Sounds, Info.Actors );
			TotalTextures += Info.Textures;
			TotalSounds   += Info.Sounds;
			TotalActors   += Info.Actors;
			GWarn->Logf( TEXT("Saving: %s"), Info.Name );
			UObject::SavePackage( Package, NULL, RF_Standalone, *(PathName * Info.Name), GWarn );
		}
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("[Total Deleted] Textures:%d Sounds:%d Actors:%d"), TotalTextures, TotalSounds, TotalActors );
		GWarn->Logf( TEXT("------------------------------") );

		GIsRequestingExit = 1;
		return 0;
		unguard;
	}
};
IMPLEMENT_CLASS(UPackItCommandlet);
