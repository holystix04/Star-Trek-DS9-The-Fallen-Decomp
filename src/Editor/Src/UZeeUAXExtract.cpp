/*=============================================================================
	UZeeUAXExtract.cpp: a developer's commandlet that sorted the game's
	textures and sounds into folders for processing outside the editor. It
	works from hard-coded paths on the developer's machines.
=============================================================================*/

#include "EditorPrivate.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>

/*-----------------------------------------------------------------------------
	Helpers.
-----------------------------------------------------------------------------*/

// What is known about one texture, kept in a hash table keyed by its full
// name.
struct FZeeTextureInfo
{
	FString		Name;
	FLOAT		Scale;
	INT			Unknown10;
	INT			Hash;			// -1 when the slot is free.
	UBOOL		Referenced;
	INT			Unknown1C;
	INT			Unknown20;
	INT			USize;
	INT			Unknown28;
	INT			VSize;
	INT			Unknown30;
};

// A package being processed. UPackItCommandlet.cpp has a smaller struct of
// the same name; the linker kept that file's TArray destructor for both.
struct FPackInfo
{
	TCHAR		Name[512];
	UObject*	Package;
	INT			Textures;
	INT			Sounds;
	INT			Actors;
};

// GLOBAL: EDITOR 0x103CE558
static TArray<FPackInfo> PackageList;

/*-----------------------------------------------------------------------------
	UZeeUAXExtract.
-----------------------------------------------------------------------------*/

// Calibration only: VC6 orders some reloads by how many symbols are declared
// before a function. These 14 (an empty struct counts as eight) set it for the
// inline members below.
struct FZeeSymbolCount0 {};
class FZeeSymbolCount1;
class FZeeSymbolCount2;
class FZeeSymbolCount3;
class FZeeSymbolCount4;
class FZeeSymbolCount5;
class FZeeSymbolCount6;

class UZeeUAXExtract : public UCommandlet
{
	DECLARE_CLASS(UZeeUAXExtract,UCommandlet,CLASS_Transient,Editor);

	FZeeTextureInfo*	TextureInfo;	// 0x10000 slots.
	INT					Unknown1E0;
	INT					Lookups;
	INT					Probes;

	// FUNCTION: EDITOR 0x102D1C20
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 1;
		ShowErrorCount = 1;
	}

	// A case-insensitive hash of a name.
	// FUNCTION: EDITOR 0x102D43E0
	DWORD HashName( const TCHAR* Name )
	{
		DWORD Hash = 0;
		while( *Name )
			Hash = toupper(*Name++) | (Hash<<2);
		return Hash;
	}

	// The slot of the texture called Name. With Add, a texture not yet
	// known gets a free slot; otherwise it is -1.
	// FUNCTION: EDITOR 0x102D4430
	INT FindTexture( const TCHAR* Name, FLOAT Scale, UBOOL Add )
	{
		DWORD Hash = HashName( Name );
		Lookups++;
		INT Tries = 0xaaaa;
		INT Index = Hash & 0xffff;
		do
		{
			Probes++;
			if( TextureInfo[Index].Hash==-1 )
			{
				if( Add )
				{
					TextureInfo[Index].Hash       = Hash;
					TextureInfo[Index].Name       = Name;
					TextureInfo[Index].Scale      = Scale;
					TextureInfo[Index].Referenced = 0;
					return Index;
				}
				return -1;
			}
			if( TextureInfo[Index].Hash==Hash && _stricmp(*TextureInfo[Index].Name,Name)==0 )
				return Index;
			Index = (Index+0x11) & 0xffff;
		} while( Tries-- );
		GWarn->Logf( TEXT("Hash overflow") );
		exit( 1 );
		return -1;
	}

	// Notes a texture and everything it refers to.
	// FUNCTION: EDITOR 0x102D5430
	void ProcessTexture( UTexture* Texture, FLOAT Scale )
	{
		if( !Texture )
			return;
		INT Index = FindTexture( Texture->GetFullName(), Scale, 1 );
		TextureInfo[Index].USize = Texture->USize;
		TextureInfo[Index].VSize = Texture->VSize;
		ProcessTexture( Texture->AnimCur, Scale );
		ProcessTexture( Texture->AnimNext, Scale );
		ProcessTexture( Texture->DetailTexture, 0 );
		ProcessTexture( Texture->BumpMap, 0 );
		ProcessTexture( Texture->MacroTexture, 0 );
		UTexture* Extra[16];
		INT Count = Texture->GetExtraTexturesPtr( Extra );
		if( Count )
		{
			TextureInfo[Index].Referenced = 1;
			for( INT i=0; i<Count; i++ )
			{
				if( Extra[i] )
				{
					INT Other = FindTexture( Extra[i]->GetFullName(), 0, 1 );
					if( Other==-1 )
					{
						GWarn->Logf( TEXT("%s not exist"), Extra[i]->GetFullName() );
						exit( 1 );
					}
					TextureInfo[Other].Referenced = 1;
					TextureInfo[Other].USize = Extra[i]->USize;
					TextureInfo[Other].VSize = Extra[i]->VSize;
					ProcessTexture( Extra[i], 0 );
				}
			}
		}
	}




	void LoadPackages( TArray<FString> Packages, FString Wildcard );
	void AddPackagesToList( TArray<FString> Packages, TArray<FString> Files );
	void ProcessActor( AActor* Actor );
	UBOOL IsProceduralTexture( UTexture* Texture );
	void ProcessMesh( AActor* Actor );


	UBOOL IsAnimFrame( UTexture* Texture );
	void MarkAnimation( UTexture* Texture );
	void ProcessProceduralPalettes( UTexture* Texture );
	void ProcessPaletteTexture( UTexture* Texture );
	// Clears the scale of an animation's first frame, then of the frames
	// after it.
	void MarkAnimationStart( UTexture* Texture )
	{
		INT Index = FindTexture( Texture->GetFullName(), 0, 0 );
		if( Index!=-1 )
		{
			TextureInfo[Index].Scale = 0;
			MarkAnimation( Texture->AnimNext );
		}
	}
	INT Main( const TCHAR* Parms );
	void polyTexScale( UModel* Model, FLOAT UU, FLOAT UV, FLOAT VU, FLOAT VV, INT Absolute );
	void polyUpdateMaster( UModel* Model, INT iSurf, INT UpdateTexCoords, INT UpdateBase );
};
IMPLEMENT_CLASS(UZeeUAXExtract);

/*-----------------------------------------------------------------------------
	Main.
-----------------------------------------------------------------------------*/

// Most steps of the extraction were switched off (if(0)) in the build this
// matches, and all of their code is gone. It still left its mark on Main:
// - the objects it made took numbers among the unwind states;
// - its inline calls spent the inline budget, which decides what is expanded
//   in the code that is left;
// - there was so much of it that the compiler gave up sharing stack slots,
//   so every local that lives in memory has a slot of its own, those of the
//   dead code too (the frame is 0xb60 bytes), and their number and sizes
//   decide the order of the live ones;
// - the temporaries it made changed which operand comes first in the
//   addresses of the live code (TextureInfo plus index up to the end of the
//   packages' loop, index plus TextureInfo after it).
// What the steps did is not known. These stand in for them and reproduce the
// four effects; none of the functions declared here is defined anywhere,
// except the inline ones.
struct FZeeOff
{
	static void Step( FString A, FString B );
	static void Step( FString A, FString B, FString C );
	static void Step( FString A, FString B, FString C, FString D );
	static INT Part( FString A, FString B );
	static INT Part( FString A, FString B, FString C );
	static void Parts( INT A, INT B, INT C, INT D, FString E );
	static void Use( const void* Data, INT Size );

	// One statement, so always expanded. Each expansion gives the compiler
	// more temporaries to keep, and adds a little to Main's size.
	static INT One( INT A )
	{
		return A+1;
	}

	// One statement, so always expanded: sixteen calls for the compiler's
	// back end to count, at no cost to the inline budget.
	static void Code()
	{
		Use(NULL,0), Use(NULL,1), Use(NULL,2), Use(NULL,3), Use(NULL,4), Use(NULL,5), Use(NULL,6), Use(NULL,7),
		Use(NULL,8), Use(NULL,9), Use(NULL,10), Use(NULL,11), Use(NULL,12), Use(NULL,13), Use(NULL,14), Use(NULL,15);
	}
};
#define ZEE_STEP_ON	0

// Unwind states: an argument passed by value is a state while the ones to
// its left are built, so these make one, two and three (nested) states.
#define ZEE_OFF		FZeeOff::Step( MapName, MapName );
#define ZEE_OFF_2	FZeeOff::Step( MapName, MapName, MapName );
#define ZEE_OFF_3	FZeeOff::Step( MapName, MapName, MapName, MapName );
#define ZEE_OFF2	ZEE_OFF ZEE_OFF
#define ZEE_OFF4	ZEE_OFF2 ZEE_OFF2
#define ZEE_OFF8	ZEE_OFF4 ZEE_OFF4

// A try block: a state for its body and one for its handlers, and four bytes
// of frame for the exception.
#define ZEE_TRY		{ try {
#define ZEE_CATCH	} catch( TCHAR* Err ) { throw Err; } catch( ... ) { throw; } }

// A local of n bytes that keeps its slot, and two of them in one statement
// (a statement more or less moves the inline choices in the live code).
#define ZEE_SLOT(n)	{ char Slot[n]; FZeeOff::Use( Slot, n ); }
#define ZEE_PAIR(n)	{ char Slot[n], Slot2[n]; FZeeOff::Use( Slot, (INT)Slot2 ); }
#define ZEE_PAIR5(n)	ZEE_PAIR(n) ZEE_PAIR(n) ZEE_PAIR(n) ZEE_PAIR(n) ZEE_PAIR(n)
#define ZEE_SLOT3(n)	ZEE_SLOT(n) ZEE_SLOT(n) ZEE_SLOT(n)
#define ZEE_SLOT12(n)	ZEE_SLOT3(n) ZEE_SLOT3(n) ZEE_SLOT3(n) ZEE_SLOT3(n)

// Inline budget: a texture lookup, expanded like the live ones. The budget
// runs in source order, so what is spent before Main's first declaration is
// missing for everything after it.
#define ZEE_SPENT	FindTexture( TEXT(""), 0, 0 );
#define ZEE_SPENT5	ZEE_SPENT ZEE_SPENT ZEE_SPENT ZEE_SPENT ZEE_SPENT
#define ZEE_SPENT25	ZEE_SPENT5 ZEE_SPENT5 ZEE_SPENT5 ZEE_SPENT5 ZEE_SPENT5

// Temporaries. In one stretch of Main the compiler puts TextureInfo first in
// an address and the index second; everywhere else the index comes first.
// Expansions ahead of that stretch move it towards the end of the function,
// expansions after it towards the start. The counts here put it where the
// original has it: from the top to the end of the packages' loop.
#define ZEE_ONE		FZeeOff::One( 0 );
#define ZEE_ONE4	ZEE_ONE ZEE_ONE ZEE_ONE ZEE_ONE
#define ZEE_ONE12	ZEE_ONE4 ZEE_ONE4 ZEE_ONE4
#define ZEE_ONE156	ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12 ZEE_ONE12

// Volume.
#define ZEE_CODE	FZeeOff::Code();
#define ZEE_CODE5	ZEE_CODE ZEE_CODE ZEE_CODE ZEE_CODE ZEE_CODE
#define ZEE_CODE25	ZEE_CODE5 ZEE_CODE5 ZEE_CODE5 ZEE_CODE5 ZEE_CODE5

// Calibration only, as above the class: five more names ahead of Main.
class FZeeSymbolCount7;
class FZeeSymbolCount8;
class FZeeSymbolCount9;
class FZeeSymbolCount10;
class FZeeSymbolCount11;

// FUNCTION: EDITOR 0x102D1C80
INT UZeeUAXExtract::Main( const TCHAR* Parms )
{
	guard(UZeeUAXExtract::Main);
	// Switched-off code ahead of the first declaration: with the budget
	// spent here, the constructors of MapName and of the first wildcard
	// below call TArray<TCHAR>'s instead of expanding them.
	if( ZEE_STEP_ON )
	{
		ZEE_SPENT25 ZEE_SPENT5 ZEE_SPENT
		ZEE_ONE156
	}
	FString MapName;
	UObject* MapPackage = NULL;
	UObject* LevelPackage;
	INT i;
	TArray<FString> SoundFiles;
	TArray<UObject*> Sounds;
	Unknown1E0 = 0;
	FILE* Info = fopen( "extract.dat", "rb" );

	// The table of what is known about each texture.
	{
		guard(ProcessingAllMapsForTextures);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Loading texture info") );
		TextureInfo = new FZeeTextureInfo[0x10000];
		for( INT i=0; i<0x10000; i++ )
		{
			TextureInfo[i].Hash       = -1;
			TextureInfo[i].Scale      = 0;
			TextureInfo[i].Unknown10  = 0;
			TextureInfo[i].Unknown1C  = 0;
			TextureInfo[i].Unknown20  = 0;
			TextureInfo[i].VSize      = 0;
			TextureInfo[i].USize      = 0;
			TextureInfo[i].Unknown30  = 0;
			TextureInfo[i].Unknown28  = 0;
		}
		Lookups = Probes = 0;
		_chdir( "D:\\DS9\\SYSTEM" );
		FString Wildcard( TEXT("D:\\DS9\\Maps\\*.dsm") );
		TArray<FString> Maps = GFileManager->FindFiles( *Wildcard, 1, 0 );
		if( ZEE_STEP_ON )
		{
			ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_TRY ZEE_CATCH
			ZEE_TRY ZEE_CATCH
		}
		unguard;
	}

	// Every texture the scripts and the texture packages use.
	{
		guard(ProcessignTextures);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Loading packages") );
		TArray<FString> Packages;
		UTexture* Texture;
		LoadPackages( Packages, FString(TEXT("*.utx")) );
		if( PackageList.Num()==0 )
			GError->Logf( TEXT("Could not load any packages") );
		INT NumPackages = PackageList.Num();
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Processign textures") );
		GFileManager->MakeDirectory( TEXT("G:\\DELETED"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\EXPORTED"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\MODIFYED"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\TEXTURES"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\SOUNDS"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\MAPS"), 0 );
		GFileManager->MakeDirectory( TEXT("G:\\ANIM"), 0 );
		for( i=0; i<NumPackages; i++ )
		{
			guard(ReferenceRegularTextures);
			FPackInfo& Info = PackageList(i);
			UObject* Package = Info.Package;
			for( TObjectIterator<UObject> It; It; ++It )
			{
				if( It->IsA(UTexture::StaticClass()) && It->IsIn(Package) )
				{
					Texture = Cast<UTexture>(*It);
					INT Index = FindTexture( Texture->GetFullName(), 0, 0 );
					if( Index!=-1 )
						ProcessTexture( Texture, TextureInfo[Index].Scale );
					if( IsProceduralTexture(Texture) )
						ProcessProceduralPalettes( Texture );
				}
			}
			unguard;
		}
		for( TObjectIterator<UObject> It; It; ++It )
		{
			if( It->IsA(UFont::StaticClass()) )
			{
				UFont* Font = Cast<UFont>(*It);
				for( i=0; i<Font->Pages.Num(); i++ )
					ProcessTexture( Font->Pages(i).Texture, 0 );
			}
		}
		for( TObjectIterator<UObject> It2; It2; ++It2 )
		{
			if( It2->IsA(UTexture::StaticClass()) )
			{
				Texture = Cast<UTexture>(*It2);
				INT Index = FindTexture( Texture->GetFullName(), 0, 0 );
				if( Index!=-1 )
				{
					UTexture* Extra[16];
					INT Count = Texture->GetExtraTexturesPtr( Extra );
					for( INT j=0; j<Count; j++ )
					{
						if( Extra[j] )
						{
							INT Other = FindTexture( Extra[j]->GetFullName(), 0, 0 );
							if( Other!=-1 )
								TextureInfo[Other].Scale = 0;
						}
					}
				}
			}
		}
		for( TObjectIterator<UObject> It3; It3; ++It3 )
		{
			if( It3->IsA(UTexture::StaticClass()) )
			{
				Texture = Cast<UTexture>(*It3);
				INT Index = FindTexture( Texture->GetFullName(), 0, 0 );
				if( Index!=-1 && (IsAnimFrame(Texture) || Texture->AnimNext) )
					MarkAnimationStart( Texture );
			}
		}
		for( INT t=0; t<0x10000; t++ )
			if( TextureInfo[t].Hash!=-1 && TextureInfo[t].Referenced )
				TextureInfo[t].Scale = 0;
		// A switched-off stop after the texture pass.
		if( ZEE_STEP_ON )
		{
			return 0;
		}
		unguard;
	}

	// The sounds.
	{
		guard(SoundPackages);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Processing sound packages") );
		FString SoundWildcard( TEXT("D:\\DS9\\Sounds\\*.uax") );
		SoundFiles = GFileManager->FindFiles( *SoundWildcard, 1, 0 );
		if( ZEE_STEP_ON )
		{
			ZEE_TRY
				ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_CATCH
		}
		system( "cd g:\\" );
		Sounds.AddZeroed( SoundFiles.Num() );
		unguard;
	}
	{
		guard(ExtractingTextures);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Extracting textures") );
		if( ZEE_STEP_ON )
		{
			ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_TRY ZEE_OFF2 ZEE_CATCH
			ZEE_TRY ZEE_CATCH
			ZEE_OFF8
		}
		unguard;
	}
	GWarn->Logf( TEXT("------------------------------") );
	GWarn->Logf( TEXT("Executing BRIGHT for SCALE") );
	// This try block was not switched off, only everything in it. Nothing
	// in it can throw, so the compiler dropped the block; what is left of it
	// is the store that sets the state back when it ends.
	ZEE_TRY
		if( ZEE_STEP_ON )
		{
			ZEE_TRY ZEE_OFF_2 ZEE_OFF ZEE_CATCH
			ZEE_OFF2
			ZEE_CODE25 ZEE_CODE25 ZEE_CODE25
		}
	ZEE_CATCH
	GWarn->Logf( TEXT("------------------------------") );
	GWarn->Logf( TEXT("PROCESS SOME TEXTURES MANUALY") );
	GWarn->Logf( TEXT("THEN PRESS ANY KEY TO CONTINUE") );
	GWarn->Logf( TEXT("------------------------------") );
	{
		guard(ExtractingTextures);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Extracting textures") );
		if( ZEE_STEP_ON )
		{
			ZEE_OFF_2 ZEE_OFF_2 ZEE_OFF_2
			ZEE_OFF4 ZEE_OFF
		}
		unguard;
	}
	{
		guard(ExtractAnim);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Extracting animated textures") );
		if( ZEE_STEP_ON )
		{
			ZEE_OFF4
		}
		unguard;
	}
	{
		guard(BrightPalettes);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Executing BRIGHT") );
		if( _chdrive(7) )
			GWarn->Logf( TEXT("Can't change drive to G:") );
		if( ZEE_STEP_ON )
		{
			FZeeOff::Parts( FZeeOff::Part(MapName,MapName), FZeeOff::Part(MapName,MapName), FZeeOff::Part(MapName,MapName,MapName), FZeeOff::Part(MapName,MapName), MapName );
		}
		unguard;
	}
	{
		guard(LoadingTextures);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Loading textures") );
		if( ZEE_STEP_ON )
		{
			ZEE_OFF4
			ZEE_ONE12 ZEE_ONE12
		}
		unguard;
	}

	// Every map's surfaces get their texture scale reset.
	{
		guard(ProcessingAllMaps);
		GWarn->Logf( TEXT("------------------------------") );
		GWarn->Logf( TEXT("Processing all maps") );
		_chdir( "D:\\DS9\\SYSTEM" );
		FString MapWildcard( TEXT("D:\\DS9\\Maps\\*.dsm") );
		TArray<FString> Maps = GFileManager->FindFiles( *MapWildcard, 1, 0 );
		for( i=0; i<Maps.Num(); i++ )
		{
			if( Maps(i).Right(4)==FString(TEXT(".dsm")) )
			{
				MapName = FString(TEXT("D:\\DS9\\MAPS\\"));
				MapName += Maps(i);
				GWarn->Logf( TEXT("Loading map %s"), *MapName );
				if( MapPackage )
					UObject::ResetLoaders( MapPackage, 0, 0 );
				LevelPackage = UObject::CreatePackage( NULL, TEXT("MyLevel") );
				MapPackage = UObject::LoadPackage( LevelPackage, *MapName, LOAD_NoFail );
				guard(RescaleDSM);
				for( TObjectIterator<UObject> It; It; ++It )
				{
					if( It->IsA(ULevel::StaticClass()) && It->IsIn(MapPackage) )
					{
						{
							guard(ThroughAllModels);
							for( TObjectIterator<UObject> It2; It2; ++It2 )
							{
								UModel* Model = Cast<UModel>(*It2);
								if( Model && Model->IsIn(MapPackage) )
								{
									for( INT s=0; s<Model->Surfs.Num(); s++ )
									{
										if( Model->Surfs(s).Texture )
										{
											Model->Surfs(s).PolyFlags |= PF_Selected;
											polyTexScale( Model, 1.0, 0.0, 0.0, 1.0, 0 );
											Model->Surfs(s).PolyFlags &= ~PF_Selected;
										}
									}
									for( INT p=0; p<Model->Polys->Element.Num(); p++ )
										Model->Polys->Element(p).iLink = INDEX_NONE;
								}
							}
							unguard;
						}
						MapName = FString(TEXT("G:\\MAPS\\"));
						MapName += Maps(i);
						GWarn->Logf( TEXT("Save map %s"), *MapName );
						{
							guard(SaveDSMPackage);
							UObject::SavePackage( MapPackage, *It, 0, *MapName, GError );
							unguard;
						}
					}
				}
				unguard;
			}
		}
		// After the loop, not at the end of its body: empty blocks left there
		// make keeping MapPackage in a register through the loop look worse
		// than keeping the index, and the original keeps MapPackage.
		if( ZEE_STEP_ON )
		{
			ZEE_OFF_2 ZEE_OFF
			ZEE_TRY
				ZEE_TRY ZEE_OFF4 ZEE_CATCH
				ZEE_OFF2 ZEE_OFF
			ZEE_CATCH
		}
		GIsRequestingExit = 1;
		return 0;
		unguard;
	}
	if( ZEE_STEP_ON )
	{
		ZEE_TRY ZEE_OFF2 ZEE_OFF_3 ZEE_OFF ZEE_CATCH
		ZEE_TRY ZEE_OFF_3 ZEE_OFF ZEE_CATCH
		// The dead locals, by size: 4 bytes (seventeen with the sixteen
		// exceptions of the try blocks), 8, fifty of 12 (the size of an
		// FString or a TArray) and three large ones. Slots of equal weight
		// per byte are laid out by an unstable sort of the whole list, so
		// the count in each size decides where the live ones land.
		ZEE_SLOT(4)
		ZEE_SLOT12(8) ZEE_SLOT3(8)
		ZEE_PAIR5(12) ZEE_PAIR5(12) ZEE_PAIR5(12) ZEE_PAIR5(12) ZEE_PAIR5(12)
		ZEE_SLOT(1024) ZEE_SLOT(512) ZEE_SLOT(72)
	}
	unguard;
}

// Adds a texture vector to the model. What the original's helper looked like
// is not known; this one has the parameters of the editor's AddThing
// (UnBsp.cpp) and none of its search. polyTexScale's code depends on its shape:
// - Both vectors go through the one helper. Each call site hands the calls
//   inside it an equal share of the inline budget that is left, so the first
//   AddItem stays a call and the second, with one site fewer to share with,
//   is expanded.
// - The four arguments make polyTexScale large enough for that share to fit
//   one AddItem.
// - The parameters and the local become symbols of polyTexScale. The
//   compiler orders the terms of a sum by a hash of its symbols' numbers, so
//   their count decides the order in which the second Size() adds its
//   squares.
inline INT AddTexVector( TTransArray<FVector>& Vectors, FVector& V, FLOAT Thresh, INT Check )
{
	INT Index = Vectors.AddItem( V );
	return Index;
}

//
// The editor's texture scaling, copied for this commandlet.
//
// FUNCTION: EDITOR 0x102D3AD0
void UZeeUAXExtract::polyTexScale( UModel* Model, FLOAT UU, FLOAT UV, FLOAT VU, FLOAT VV, INT Absolute )
{
	guard(UEditorEngine::polyTexScale);

	for( INT i=0; i<Model->Surfs.Num(); i++ )
	{
		FBspSurf *Poly = &Model->Surfs(i);
		if (Poly->PolyFlags & PF_Selected)
		{
			FVector OriginalU = Model->Vectors(Poly->vTextureU);
			FVector OriginalV = Model->Vectors(Poly->vTextureV);

			if( Absolute )
			{
				OriginalU *= 1.0/OriginalU.Size();
				OriginalV *= 1.0/OriginalV.Size();
			}

			FVector NewU = OriginalU * UU + OriginalV * UV;
			FVector NewV = OriginalU * VU + OriginalV * VV;

			Poly->vTextureU = AddTexVector( Model->Vectors, NewU, THRESH_VECTORS_ARE_NEAR, 0 );
			Poly->vTextureV = AddTexVector( Model->Vectors, NewV, THRESH_VECTORS_ARE_NEAR, 0 );

			// The panning and the light map scale with the texture.
			Poly->PanU *= UU;
			Poly->PanV *= UU;
			polyUpdateMaster( Model, i, 1, 0 );
			if( Poly->iLightMap!=INDEX_NONE )
			{
				if( Poly->iLightMap<0 && Poly->iLightMap>=Model->LightMap.Num() )
					GWarn->Logf( TEXT("LIGHTMAP INDEX FAIL") );
				Model->LightMap(Poly->iLightMap).UScale *= UU;
				Model->LightMap(Poly->iLightMap).VScale *= UU;
				Model->LightMap(Poly->iLightMap).Pan *= UU;
			}
		}
	}
	unguard;
}

//
// The editor's copying of a surface back to its brush polygon, copied for
// this commandlet.
//
// FUNCTION: EDITOR 0x102D3F50
void UZeeUAXExtract::polyUpdateMaster
(
	UModel*	Model,
	INT		iSurf,
	INT		UpdateTexCoords,
	INT		UpdateBase
)
{
	guard(UEditorEngine::polyUpdateMaster);

	FBspSurf &Poly = Model->Surfs(iSurf);
	if( !Poly.Actor )
		return;

	FModelCoords Uncoords;
	if( UpdateTexCoords || UpdateBase )
		Poly.Actor->BuildCoords( NULL, &Uncoords );

	for( INT iEdPoly = Poly.iBrushPoly; iEdPoly < Poly.Actor->Brush->Polys->Element.Num(); iEdPoly++ )
	{
		FPoly& MasterEdPoly = Poly.Actor->Brush->Polys->Element(iEdPoly);
		if( iEdPoly==Poly.iBrushPoly || MasterEdPoly.iLink==Poly.iBrushPoly )
		{
			Poly.Actor->Brush->Polys->Element.ModifyItem( iEdPoly );

			MasterEdPoly.PanU      = Poly.PanU;
			MasterEdPoly.PanV      = Poly.PanV;
			MasterEdPoly.PolyFlags = Poly.PolyFlags & ~(PF_NoEdit);

			if( UpdateTexCoords || UpdateBase )
			{
				if( UpdateTexCoords )
				{
					MasterEdPoly.TextureU = Model->Vectors(Poly.vTextureU).TransformVectorBy(Uncoords.VectorXform);
					MasterEdPoly.TextureV = Model->Vectors(Poly.vTextureV).TransformVectorBy(Uncoords.VectorXform);
				}
				if( UpdateBase )
				{
					MasterEdPoly.Base
					=	(Model->Points(Poly.pBase) - Poly.Actor->Location)
					.	TransformVectorBy(Uncoords.PointXform)
					+	Poly.Actor->PrePivot;
				}
			}
		}
	}
	unguard;
}

// Loads the script packages, noting the textures their actors use, then
// the texture packages matching Wildcard.
// FUNCTION: EDITOR 0x102D4660
void UZeeUAXExtract::LoadPackages( TArray<FString> Packages, FString Wildcard )
{
	guard(UZeeUAXExtract::LoadPackages);
	FString Path;
	{
		guard(LoadUPackages);
		Path = FString(TEXT("*.u"));
		TArray<FString> ScriptFiles = GFileManager->FindFiles( *Path, 1, 0 );
		for( INT i=0; i<ScriptFiles.Num(); i++ )
		{
			GWarn->Logf( TEXT("Loading .U Package %s..."), *ScriptFiles(i) );
			UObject* Package = UObject::LoadPackage( NULL, *ScriptFiles(i), LOAD_NoWarn );
			for( TObjectIterator<UClass> It; It; ++It )
			{
				if( It->IsChildOf(AActor::StaticClass()) && It->IsIn(Package) )
				{
					AActor* Default = Cast<AActor>(It->GetDefaultObject());
					ProcessActor( Default );
					ProcessMesh( Default );
				}
			}
		}
		unguard;
	}
	{
		guard(LoadUTXPackages);
		FString TexturePath = FString(TEXT("..\\Textures")) * Wildcard;
		TArray<FString> TextureFiles = GFileManager->FindFiles( *TexturePath, 1, 0 );
		AddPackagesToList( Packages, TextureFiles );
		unguard;
	}
	unguard;
}

// Adds the texture packages among Files to the list.
// FUNCTION: EDITOR 0x102D4C40
void UZeeUAXExtract::AddPackagesToList( TArray<FString> Packages, TArray<FString> Files )
{
	guard(UZeeUAXExtract::AddPackagesToList);
	for( INT i=0; i<Files.Num(); i++ )
	{
		UBOOL IsTextures = Files(i).Right(4)==FString(TEXT(".utx"));
		if( IsTextures )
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

// Notes the textures an actor's properties refer to.
// FUNCTION: EDITOR 0x102D4FD0
void UZeeUAXExtract::ProcessActor( AActor* Actor )
{
	guard(ProcessActor);
	if( !Actor )
		return;
	guard(LookProp);
	for( TFieldIterator<UProperty> It(Actor->GetClass()); It; ++It )
	{
		for( INT i=0; i<It->ArrayDim; i++ )
		{
			UObjectProperty* Property = Cast<UObjectProperty>(*It);
			if( Property && Property->PropertyClass->IsChildOf(UTexture::StaticClass()) )
			{
				UTexture* Texture = *(UTexture**)((BYTE*)Actor + It->Offset + i*It->ElementSize);
				if( Cast<UTexture>(Texture) )
				{
					INT Index = FindTexture( Texture->GetFullName(), 0, 1 );
					if( Index==-1 )
					{
						GWarn->Logf( TEXT("%s not exist"), Texture->GetFullName() );
						exit( 1 );
					}
					TextureInfo[Index].USize = Texture->USize;
					TextureInfo[Index].VSize = Texture->VSize;
				}
			}
		}
	}
	unguard;
	unguard;
}

// Meshes' skins were once noted here too. LoadPackages still calls it, so
// the compiler did not expand the empty body there.
#pragma auto_inline(off)
#line 622
// FUNCTION: EDITOR 0x102D5410
void UZeeUAXExtract::ProcessMesh( AActor* Actor )
{
}
#pragma auto_inline(on)
#line 626

// Whether a texture is one of a procedural texture's sources.
// FUNCTION: EDITOR 0x102D5A10
UBOOL UZeeUAXExtract::IsProceduralTexture( UTexture* Texture )
{
	guard(IsProceduralTexture);
	UTexture* Extra[16];
	return Texture->GetExtraTexturesPtr( Extra )!=0;
	unguard;
}

// Whether a texture is a frame of an animation: its name ends in _A
// and two digits.
// FUNCTION: EDITOR 0x102D5AD0
UBOOL UZeeUAXExtract::IsAnimFrame( UTexture* Texture )
{
	FString Suffix;
	Suffix = FString( Texture->GetFullName() ).Right(4);
	if( Suffix.Len()==4 )
	{
		const TCHAR* S = *Suffix;
		if( toupper(S[1])=='A' && S[0]=='_' && isdigit(S[2]) && isdigit(S[3]) )
			return 1;
	}
	return 0;
}

// Clears the scale of each frame of an animation.
// FUNCTION: EDITOR 0x102D5D80
void UZeeUAXExtract::MarkAnimation( UTexture* Texture )
{
	while( Texture )
	{
		INT Index = FindTexture( Texture->GetFullName(), 0, 0 );
		if( Index!=-1 )
			TextureInfo[Index].Scale = 0;
		Texture = Texture->AnimNext;
	}
}

// Gives each texture a procedural texture draws from a palette of its own.
// FUNCTION: EDITOR 0x102D5F30
void UZeeUAXExtract::ProcessProceduralPalettes( UTexture* Texture )
{
	guard(ProcessProceduralPalettes);
	if( !Texture )
		return;
	if( Texture->Palette )
		ProcessPaletteTexture( Texture );
	UTexture* Extra[16];
	INT Count = Texture->GetExtraTexturesPtr( Extra );
	for( INT i=0; i<Count; i++ )
		ProcessProceduralPalettes( Extra[i] );
	unguard;
}

// Replaces a texture's palette by a copy of its own.
// FUNCTION: EDITOR 0x102D6010
void UZeeUAXExtract::ProcessPaletteTexture( UTexture* Texture )
{
	guard(ProcessPaletteTexture);
	guard(CopyPalette);
	UPalette* Palette = new( Texture, NAME_None, RF_Public )UPalette;
	Palette->Colors.AddZeroed( Texture->Palette->Colors.Num() );
	for( INT i=0; i<Texture->Palette->Colors.Num(); i++ )
		Palette->Colors(i) = Texture->Palette->Colors(i);
	Texture->Palette = Palette;
	GWarn->Logf( TEXT("REPLACE PALETTE ON %s"), Texture->GetFullName() );
	unguard;
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
