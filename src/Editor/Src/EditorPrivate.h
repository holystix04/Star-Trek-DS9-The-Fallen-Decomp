/*=============================================================================
	EditorPrivate.h: what the editor's source files share.
=============================================================================*/

#ifndef _INC_EDITORPRIVATE
#define _INC_EDITORPRIVATE

#ifndef EDITOR_API
	#define EDITOR_API DLL_EXPORT
#endif

#include "Editor.h"

// Calibration only, for UnBsp.cpp. VC6 numbers every name it meets, and some
// choices of its register allocator follow those numbers, repeating every 64.
// In UEditorEngine::bspMergeCoplanars they decide whether the block that
// calls MergeCoplanars gets its own reload of the mark's stack and its own
// loop step (the original) or falls into the ones the single-polygon path
// uses. The names that count are declared in the engine's headers, so the
// extra ones go ahead of those. Measured: 7 to 45 more give the original's
// code; of these, 17 and 19 to 25 change bspRefresh, and 12 sits in the
// clear run from 7 to 16. Build 338's headers presumably declared a few
// names by here that ours lack (compare the placeholders in UnFile.h); which
// ones is not known.
#ifdef UNBSP_SYMBOL_COUNTS
class FBspSymbolCount0; class FBspSymbolCount1; class FBspSymbolCount2; class FBspSymbolCount3;
class FBspSymbolCount4; class FBspSymbolCount5; class FBspSymbolCount6; class FBspSymbolCount7;
class FBspSymbolCount8; class FBspSymbolCount9; class FBspSymbolCount10; class FBspSymbolCount11;
#endif

#include "EditorEngine.h"
#include "UnTopics.h"

/*-----------------------------------------------------------------------------
	Factories.
-----------------------------------------------------------------------------*/

// Calibration only, for C3DEditor.cpp, the file that keeps the implicit copy
// constructors of these classes and of UEditorEngine: VC6 picks the order of
// the register reloads after their inline memcpy by how many symbols were
// declared before each class, repeating every 64. A forward declaration
// counts one, an empty struct eight. These 15 make up the 64 with the 49
// before UEditorEngine (EditorEngine.h).
#ifdef C3DEDITOR_SYMBOL_COUNTS
struct FC3DEditorFactoryCount0 {};
class FC3DEditorFactoryCount1;
class FC3DEditorFactoryCount2;
class FC3DEditorFactoryCount3;
class FC3DEditorFactoryCount4;
class FC3DEditorFactoryCount5;
class FC3DEditorFactoryCount6;
class FC3DEditorFactoryCount7;
#endif

// Makes a new, empty level.
class EDITOR_API ULevelFactoryNew : public UFactory
{
	DECLARE_CLASS(ULevelFactoryNew,UFactory,0,Editor)
	FStringNoInit LevelTitle;
	FStringNoInit Author;
	BITFIELD CloseExistingWindows;
	ULevelFactoryNew();
	void StaticConstructor();
	void Serialize( FArchive& Ar );
	UObject* FactoryCreateNew( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, FFeedbackContext* Warn );
};

// Makes a new script class.
class EDITOR_API UClassFactoryNew : public UFactory
{
	DECLARE_CLASS(UClassFactoryNew,UFactory,0,Editor)
	FName ClassName;
	UPackage* ClassPackage;
	UClass* Superclass;
	UClassFactoryNew();
	void StaticConstructor();
	void Serialize( FArchive& Ar );
	UObject* FactoryCreateNew( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, FFeedbackContext* Warn );
};

// Makes a new, blank texture.
class EDITOR_API UTextureFactoryNew : public UFactory
{
	DECLARE_CLASS(UTextureFactoryNew,UFactory,0,Editor)
	FName TextureName;
	UPackage* TexturePackage;
	UClass* TextureClass;
	INT USize;
	INT VSize;
	UTextureFactoryNew();
	void StaticConstructor();
	void Serialize( FArchive& Ar );
	UObject* FactoryCreateNew( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, FFeedbackContext* Warn );
};

// Imports UnrealScript classes from .uc text.
class EDITOR_API UClassFactoryUC : public UFactory
{
	DECLARE_CLASS(UClassFactoryUC,UFactory,0,Editor)
	UClassFactoryUC();
	void StaticConstructor();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn );
};

// Calibration only (see the top of this section).
#ifdef C3DEDITOR_SYMBOL_COUNTS
class FC3DEditorSymbolCount0;
#endif

// Imports levels from .t3d text.
class EDITOR_API ULevelFactory : public UFactory
{
	DECLARE_CLASS(ULevelFactory,UFactory,0,Editor)
	ULevelFactory();
	void StaticConstructor();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn );
};

// Calibration only (see the top of this section).
#ifdef C3DEDITOR_SYMBOL_COUNTS
struct FC3DEditorSymbolCount1 {};
struct FC3DEditorSymbolCount2 {};
struct FC3DEditorSymbolCount3 {};
struct FC3DEditorSymbolCount4 {};
struct FC3DEditorSymbolCount5 {};
class FC3DEditorSymbolCount6;
class FC3DEditorSymbolCount7;
class FC3DEditorSymbolCount8;
#endif

// Imports polygon lists from .t3d text.
class EDITOR_API UPolysFactory : public UFactory
{
	DECLARE_CLASS(UPolysFactory,UFactory,0,Editor)
	UPolysFactory();
	void StaticConstructor();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn );
};

// Imports brush models from .t3d text.
class EDITOR_API UModelFactory : public UFactory
{
	DECLARE_CLASS(UModelFactory,UFactory,0,Editor)
	UModelFactory();
	void StaticConstructor();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn );
};

// Imports sounds from .wav files.
class EDITOR_API USoundFactory : public UFactory
{
	DECLARE_CLASS(USoundFactory,UFactory,0,Editor)
	USoundFactory();
	void StaticConstructor();
	UObject* FactoryCreateBinary( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn );
};

// Imports tracker music.
class EDITOR_API UMusicFactory : public UFactory
{
	DECLARE_CLASS(UMusicFactory,UFactory,0,Editor)
	UMusicFactory();
	void StaticConstructor();
	UObject* FactoryCreateBinary( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn );
};

// Imports textures from .pcx and .bmp files.
class EDITOR_API UTextureFactory : public UFactory
{
	DECLARE_CLASS(UTextureFactory,UFactory,0,Editor)
	UTextureFactory();
	void StaticConstructor();
	UObject* FactoryCreateBinary( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn );
};

// Imports fonts drawn into a texture.
class EDITOR_API UFontFactory : public UTextureFactory
{
	DECLARE_CLASS(UFontFactory,UTextureFactory,0,Editor)
	UFontFactory();
	void StaticConstructor();
	UObject* FactoryCreateBinary( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn );
};

// Renders a Windows TrueType font into a font's textures.
class EDITOR_API UTrueTypeFontFactory : public UFontFactory
{
	DECLARE_CLASS(UTrueTypeFontFactory,UFontFactory,0,Editor)
	FStringNoInit	FontName;
	INT				Height;
	INT				USize;
	INT				VSize;
	INT				XPad;
	INT				YPad;
	INT				CharactersPerPage;
	INT				Count;
	FLOAT			Gamma;
	FStringNoInit	Chars;
	UBOOL			AntiAlias;
	UTrueTypeFontFactory();
	void StaticConstructor();
	UObject* FactoryCreateNew( UClass* Class, UObject* InParent, FName Name, DWORD Flags, UObject* Context, FFeedbackContext* Warn );
};

/*-----------------------------------------------------------------------------
	Exporters.
-----------------------------------------------------------------------------*/

// Text buffers as plain text.
class EDITOR_API UTextBufferExporterTXT : public UExporter
{
	DECLARE_CLASS(UTextBufferExporterTXT,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Out, FFeedbackContext* Warn );
};

// Sounds as .wav files.
class EDITOR_API USoundExporterWAV : public UExporter
{
	DECLARE_CLASS(USoundExporterWAV,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn );
};

// Music in its tracker format.
class EDITOR_API UMusicExporterTracker : public UExporter
{
	DECLARE_CLASS(UMusicExporterTracker,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn );
};

// Native classes as a C++ header.
class EDITOR_API UClassExporterH : public UExporter
{
	DECLARE_CLASS(UClassExporterH,UExporter,0,Editor)
	UBOOL DidTop;
	INT RecursionDepth;
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Out, FFeedbackContext* Warn );
};

// Script classes as .uc text.
class EDITOR_API UClassExporterUC : public UExporter
{
	DECLARE_CLASS(UClassExporterUC,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Ar, FFeedbackContext* Warn );
};

// Polygon lists as .t3d text.
class EDITOR_API UPolysExporterT3D : public UExporter
{
	DECLARE_CLASS(UPolysExporterT3D,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Ar, FFeedbackContext* Warn );
};

// Brush models as .t3d text.
class EDITOR_API UModelExporterT3D : public UExporter
{
	DECLARE_CLASS(UModelExporterT3D,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Ar, FFeedbackContext* Warn );
};

// Levels as .t3d text.
class EDITOR_API ULevelExporterT3D : public UExporter
{
	DECLARE_CLASS(ULevelExporterT3D,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportText( UObject* Object, const TCHAR* Type, FOutputDevice& Ar, FFeedbackContext* Warn );
};

// Textures as .pcx files.
class EDITOR_API UTextureExporterPCX : public UExporter
{
	DECLARE_CLASS(UTextureExporterPCX,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn );
};

// Textures as .bmp files.
class EDITOR_API UTextureExporterBMP : public UExporter
{
	DECLARE_CLASS(UTextureExporterBMP,UExporter,0,Editor)
	void StaticConstructor();
	UBOOL ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn );
};

#endif
