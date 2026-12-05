/*=============================================================================
	EnginePrivate.h: what Engine's own source files share.

	Every file of Engine.dll includes this first; Engine.cpp makes the
	project's precompiled header from it.
=============================================================================*/

#include "Core.h"

// Calibration only (the original has no such types): VC6 breaks register
// ties by a hash of its numbered local names, so how many symbols the
// headers declare shows, modulo 64, in the code after them. An empty
// struct counts as eight. With these 59 the copy constructors of the
// classes up to UnLevel.h match; APlayerPawn's and ULevel's need the local
// blocks in APlayerPawn.h and UnLevel.h as well. Recount after any change to
// what the headers declare (tools/score shows reloads swapped in the copy
// constructors).
struct FSymbolCount0 {};
struct FSymbolCount1 {};
struct FSymbolCount2 {};
struct FSymbolCount3 {};
struct FSymbolCount4 {};
struct FSymbolCount5 {};
struct FSymbolCount6 {};
class FSymbolCount7;
class FSymbolCount8;
class FSymbolCount9;

#include "Engine.h"
#include "UnPath.h"		// Path building.
#include "UnCon.h"		// Viewport console.

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
