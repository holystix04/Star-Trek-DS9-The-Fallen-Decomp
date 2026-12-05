#define EDITOR_API DLL_EXPORT
#include "Editor.h"
#include "UnTopics.h"

// GLOBAL: EDITOR 0x10398418
EDITOR_API FGlobalTopicTable GTopics;

#define NAMES_ONLY
#define AUTOGENERATE_NAME(name) EDITOR_API FName EDITOR_##name;
#define AUTOGENERATE_FUNCTION(cls,idx,name) IMPLEMENT_FUNCTION(cls,idx,name)
#include "EditorClasses.h"
#undef AUTOGENERATE_FUNCTION
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY

// FUNCTION: EDITOR 0x10239BD0
IMPLEMENT_PACKAGE(Editor);
