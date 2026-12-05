#include "Core.h"
#define EDITOR_API DLL_EXPORT
#include "UnTopics.h"

// FUNCTION: EDITOR 0x102C7300
void FGlobalTopicTable::Init()
{
	guard(FGlobalTopicTable::Init);
	static UBOOL Started;
	if( !Started )
	{
		Started = 1;
		FirstHandler = NULL;
	}
	unguard;
}

// FUNCTION: EDITOR 0x102C7330
void FGlobalTopicTable::Exit()
{
	guard(FGlobalTopicTable::Exit);
	FirstHandler = NULL;
	unguard;
}

// FUNCTION: EDITOR 0x102C7350
void FGlobalTopicTable::Register( const TCHAR* TopicName, FTopicHandler* Handler )
{
	// Registration can run from a global constructor before editor startup.
	static UBOOL Started;
	if( !Started )
	{
		Init();
		Started = 1;
	}

	if( TopicName && *TopicName && appStrlen(TopicName)<NAME_SIZE )
	{
		appStrcpy( Handler->TopicName, TopicName );
		Handler->Next = FirstHandler;
		FirstHandler = Handler;
	}
}

// FUNCTION: EDITOR 0x102C73D0
FTopicHandler* FGlobalTopicTable::Find( const TCHAR* TopicName )
{
	guard(FGlobalTopicTable::Find);
	for( FTopicHandler* Handler=FirstHandler; Handler; Handler=Handler->Next )
	{
		if( appStricmp(TopicName,Handler->TopicName)==0 )
			return Handler;
	}
	return NULL;
	unguard;
}

// FUNCTION: EDITOR 0x102C74B0
void FGlobalTopicTable::Get( ULevel* Level, const TCHAR* Topic, const TCHAR* Item, FOutputDevice& Output )
{
	guard(FGlobalTopicTable::Get);
#line 100
	check(Level!=NULL);
	FTopicHandler* Handler = Find(Topic);
	if( Handler )
		Handler->Get( Level, Item, Output );
	unguard;
}

// FUNCTION: EDITOR 0x102C7590
void FGlobalTopicTable::Set( ULevel* Level, const TCHAR* Topic, const TCHAR* Item, const TCHAR* Value )
{
	guard(FGlobalTopicTable::Set);
#line 115
	check(Level!=NULL);
	FTopicHandler* Handler = Find(Topic);
	if( Handler )
		Handler->Set( Level, Item, Value );
	unguard;
}
