/*=============================================================================
	UnFont.cpp: Fonts.
=============================================================================*/

#include "EnginePrivate.h"

// Calibration only, as in EnginePrivate.h: with 44 to 60 more symbols ahead
// of it, UFont::Serialize's register reloads come in the original's order.
struct FFontSymbolCount0 {};
struct FFontSymbolCount1 {};
struct FFontSymbolCount2 {};
struct FFontSymbolCount3 {};
struct FFontSymbolCount4 {};
struct FFontSymbolCount5 {};
class FFontSymbolCount6;
class FFontSymbolCount7;
class FFontSymbolCount8;
class FFontSymbolCount9;

/*-----------------------------------------------------------------------------
	UFont.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x103EB850
UFont::UFont()
{}

// FUNCTION: ENGINE 0x103EB880
void UFont::Serialize( FArchive& Ar )
{
	guard(UFont::Serialize);
	Super::Serialize( Ar );
	UBOOL GSavedLazyLoad = GLazyLoad;
	GLazyLoad = 1;
	Ar << Pages << CharactersPerPage;
#line 26
	check(!(CharactersPerPage&(CharactersPerPage-1)));
	if( !GLazyLoad )
		for( INT c=0,p=0; c<256; c+=CharactersPerPage,p++ )
			if( p<Pages.Num() && Pages(p).Texture )
				for( INT i=0; i<Pages(p).Texture->Mips.Num(); i++ )
					Pages(p).Texture->Mips(i).DataArray.Load();
	GLazyLoad = GSavedLazyLoad;
	unguardobj;
}
IMPLEMENT_CLASS(UFont);

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
