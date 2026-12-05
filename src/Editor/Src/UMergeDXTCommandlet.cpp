/*=============================================================================
	UMergeDXTCommandlet.cpp: adds S3TC (DXT1) compressed mipmaps to texture
	packages.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	UMergeDXTCommandlet.
-----------------------------------------------------------------------------*/

class UMergeDXTCommandlet : public UCommandlet
{
	DECLARE_CLASS(UMergeDXTCommandlet,UCommandlet,CLASS_Transient,Editor);

	// FUNCTION: EDITOR 0x10248F60
	void StaticConstructor()
	{
		LogToStdout    = 0;
		IsClient       = 1;
		IsEditor       = 1;
		IsServer       = 1;
		LazyLoad       = 0;
		ShowErrorCount = 1;
	}

	// FUNCTION: EDITOR 0x10249330
	void Merge( FString Src, FString Old, FString Dest )
	{
		guard(UMergeDXTCommandlet::Merge);

		// Packages already merged are left alone.
		if( GFileManager->FileSize(*Dest)<0 )
		{
			GWarn->Logf( TEXT("Merging %s..."), *Src );
			UObject* NewPackage = LoadPackage( NULL, *Src, LOAD_NoFail );
			if( !NewPackage )
				appErrorf( TEXT("Standard utx file '%s' load failed"), *Src );
			UObject* OldPackage = LoadPackage( NULL, *Old, LOAD_NoWarn );

			for( TObjectIterator<UTexture> i; i; ++i )
			{
				if( i->IsIn(NewPackage) )
				{
					// Use the old package's compressed copy if it has one.
					UTexture* j=NULL;
					if( OldPackage )
					{
						for( TObjectIterator<UTexture> q; q; ++q )
						{
							if( q->IsIn(OldPackage) && q->IsA(UTexture::StaticClass()) && !appStricmp(q->GetName(),i->GetName()) )
							{
								j = *q;
								break;
							}
						}
					}
					if( j && j->Format==TEXF_DXT1 )
					{
						GWarn->Logf( TEXT("   Copying existing compressed %s %ix%i"), j->GetName(), j->USize, j->VSize );
						i->bHasComp   = 1;
						i->CompMips   = j->Mips;
						i->CompFormat = j->Format;
					}
					else if( !i->bParametric && !(i->PolyFlags&PF_Masked) && !(i->Palette && i->Palette->Colors(128).A!=255) && i->CompFormat!=TEXF_DXT1 )
					{
						// Otherwise compress it here.
						GWarn->Logf( TEXT("   Compressing %s"), i->GetName() );
						i->Compress( TEXF_DXT1, i->Mips.Num()>1 );
						i->bHasComp = 1;
#line 62
						check(i->CompFormat==TEXF_DXT1);
					}
				}
			}
			SavePackage( NewPackage, NULL, RF_Standalone, *Dest, GError, NULL );
		}

		unguard;
	}

	// FUNCTION: EDITOR 0x10248FC0
	INT Main( const TCHAR* Parms )
	{
		guard(UMergeDXTCommandlet::Main);

		FString Src, Old, Dest;
		if( !ParseToken(Parms,Src,0) )
			appErrorf( TEXT("Standard utx path not specified") );
		if( !ParseToken(Parms,Old,0) )
			appErrorf( TEXT("DXT utx path not specified") );
		if( !ParseToken(Parms,Dest,0) )
			appErrorf( TEXT("Dest utx path not specified") );
		TArray<FString> A = GFileManager->FindFiles( *(Src*TEXT("*.utx")), 1, 0 );
		for( TArray<FString>::TIterator i(A); i; ++i )
			Merge( Src*(*i), Old*TEXT("_")+(*i), Dest*(*i) );
		GIsRequestingExit = 1;
		return 0;

		unguard;
	}
};
IMPLEMENT_CLASS(UMergeDXTCommandlet);
