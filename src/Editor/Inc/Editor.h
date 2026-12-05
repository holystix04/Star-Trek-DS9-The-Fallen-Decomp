#ifndef _INC_EDITOR
#define _INC_EDITOR

#include "Core.h"

#ifndef EDITOR_API
	#define EDITOR_API DLL_IMPORT
#endif

struct EDITOR_API FBuilderPoly
{
	TArray<INT> VertexIndices;
	INT Direction;
	FName Item;
	INT PolyFlags;

	FBuilderPoly()
	: Direction(0), Item(NAME_None)
	{}
};

#include "EditorClasses.h"

#endif
