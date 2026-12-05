/*=============================================================================
	Engine.h: Unreal engine public header file.
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef _INC_ENGINE
#define _INC_ENGINE

/*----------------------------------------------------------------------------
	API.
----------------------------------------------------------------------------*/

#ifndef ENGINE_API
	#define ENGINE_API DLL_IMPORT
#endif

/*-----------------------------------------------------------------------------
	Dependencies.
-----------------------------------------------------------------------------*/

#include "Core.h"

/*-----------------------------------------------------------------------------
	Global variables.
-----------------------------------------------------------------------------*/

ENGINE_API extern class FMemStack	GEngineMem;
ENGINE_API extern class FMemCache	GCache;

/*-----------------------------------------------------------------------------
	Engine compiler specific includes.
-----------------------------------------------------------------------------*/

#if __GNUG__
	#include "UnEngineGnuG.h"
#endif

/*-----------------------------------------------------------------------------
	Engine public includes.
-----------------------------------------------------------------------------*/

#pragma warning(disable : 4244) /* C3D's headers bring in <typeinfo.h>, after which it is on again */
#include "C3DMesh.h"			// The C3D library.
#include "C3DMeshState.h"
#include "C3DSpeech.h"
#include "C3DFlic.h"

// Calibration only, like EnginePrivate.h's: these 10 (an empty struct counts as
// eight) make up for what our C3D headers declare more or less than the original's.
struct FC3DSymbolCount0 {};
class FC3DSymbolCount1;
class FC3DSymbolCount2;

#pragma warning(disable : 4244)
#include "UnObj.h"				// Standard object definitions.
#include "UnPrim.h"				// Primitive class.
#include "UnModel.h"			// Model class.
#include "UnTex.h"				// Texture and palette.
#include "EngineClasses.h"		// All actor classes.
#include "UnReach.h"			// Reach specs.
#include "UnURL.h"				// Uniform resource locators.
#include "CTVEDialog.h"			// Dialogue engine.

// Calibration only, the same: with these 24, and four more after UnGame.h, what
// the dialogue engine's header declares more or less than the original's makes no
// difference.
struct FDialogSymbolCount0 {};
struct FDialogSymbolCount1 {};
struct FDialogSymbolCount2 {};

#include "UnLevel.h"			// Level object.
#include "UnIn.h"				// Input system.
#include "UnPlayer.h"			// Player class.
#include "UnEngine.h"			// Unreal engine.
#include "UnGame.h"				// Unreal game engine.

// The other four.
class FGameSymbolCount0;
class FGameSymbolCount1;
class FGameSymbolCount2;
class FGameSymbolCount3;

#include "UnCamera.h"			// Viewport subsystem.
#include "C3DEngine.h"			// The C3D library's state objects.
#include "UnMesh.h"				// Mesh objects.
#include "UnActor.h"			// Actor inlines.
#include "UnAudio.h"			// Audio code.
#include "UnDynBsp.h"			// Dynamic Bsp objects.
#include "UnScrTex.h"			// Scripted textures.
#include "UnRenderIterator.h"	// Enhanced Actor Render Interface
#include "UnRenderIteratorSupport.h"

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
#endif
