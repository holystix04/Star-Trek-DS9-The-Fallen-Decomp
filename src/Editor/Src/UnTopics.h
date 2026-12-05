#ifndef _INC_UNTOPICS
#define _INC_UNTOPICS

#ifndef EDITOR_API
	#define EDITOR_API DLL_IMPORT
#endif

class ULevel;

class FTopicHandler
{
public:
	TCHAR TopicName[NAME_SIZE];
	FTopicHandler* Next;

	virtual void Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value ) = 0;
	virtual void Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Output ) = 0;
};

class EDITOR_API FGlobalTopicTable
{
public:
	FTopicHandler* FirstHandler;

	void Init();
	void Exit();
	void Register( const TCHAR* TopicName, FTopicHandler* Handler );
	void Get( ULevel* Level, const TCHAR* Topic, const TCHAR* Item, FOutputDevice& Output );
	void Set( ULevel* Level, const TCHAR* Topic, const TCHAR* Item, const TCHAR* Value );

private:
	FTopicHandler* Find( const TCHAR* TopicName );
};

extern EDITOR_API FGlobalTopicTable GTopics;

// Declares a topic handler and registers it when the editor loads.
#define AUTOREGISTER_TOPIC( Name, Handler ) \
class Handler : public FTopicHandler \
{ \
public: \
	Handler() { GTopics.Register(Name,this); } \
	void Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar ); \
	void Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value ); \
}; \
static Handler G##Handler

#endif
