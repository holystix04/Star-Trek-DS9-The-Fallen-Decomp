#define EDITOR_API DLL_EXPORT
#include "Editor.h"
#include "EditorEngine.h"
#include "UnTopics.h"
#include "UnRender.h"

enum EEditorMode
{
	EM_None = 0,
	EM_ViewportMove = 1,
};

IMPLEMENT_CLASS(UEditorEngine);

// FUNCTION: EDITOR 0x10274500
UEditorEngine::UEditorEngine()
: EditPackages(E_NoInit)
{}

// FUNCTION: EDITOR 0x102745C0
void UEditorEngine::InitEditor()
{
	guard(UEditorEngine::InitEditor);
	EDITOR_Build = FName(TEXT("Build"),FNAME_Intrinsic);
	Super::Init();
	InitAudio();
	GTopics.Init();

	VERIFY_CLASS_OFFSET(A,Actor,Owner);
	VERIFY_CLASS_OFFSET(A,PlayerPawn,Player);

	TempModel = new(GetTransientPackage()) UModel(NULL,1);
	Mode = EM_None;
	bFastRebuild = 0;
	bBootstrapping = 0;
	MovementSpeed = 4.0f;
	unguard;
}

// FUNCTION: EDITOR 0x102748B0
void UEditorEngine::Init()
{
	guard(UEditorEngine::Init);
	GEditor = this;
	InitEditor();
	Trans = CreateTrans();

	BeginLoad();
	for( INT Index=0; Index<EditPackages.Num(); Index++ )
	{
		if( !LoadPackage(NULL,*EditPackages(Index),LOAD_NoWarn) )
			appErrorf(TEXT("Can't find edit package '%s'"),*EditPackages(Index));
	}
	EndLoad();

	UClass* ClientClass = LoadClass<UClient>(NULL,TEXT("ini:Engine.Engine.ViewportManager"),NULL,LOAD_NoFail,NULL);
	Client = (UClient*)StaticConstructObject(ClientClass,GetTransientPackage());
	Client->Init(this);
#line 111
	check(Client);

	VERIFY_CLASS_OFFSET(U,EditorEngine,ParentContext);

	UClass* RenderClass = LoadClass<URenderBase>(NULL,TEXT("ini:Engine.Engine.Render"),NULL,LOAD_NoFail,NULL);
	Render = (URenderBase*)StaticConstructObject(RenderClass,GetTransientPackage());
	Render->Init(this);
	edcamSetMode(EM_ViewportMove);

	UPackage* LevelPackage = CreatePackage(NULL,TEXT("MyLevel"));
	Level = new(LevelPackage,TEXT("MyLevel")) ULevel(this,0);
	Cylinder = new(GetTransientPackage()) UPrimitive;
	Results = new(GetTransientPackage(),TEXT("Results")) UTextBuffer(TEXT(""));
	Cleanse(0,TEXT("startup"));
	debugf(NAME_Init,TEXT("Editor engine initialized"));
	unguard;
}

// FUNCTION: EDITOR 0x10274DD0
void UEditorEngine::Destroy()
{
	guard(UEditorEngine::Destroy);
	if( Trans )
	{
		if( GUndo )
			debugf( NAME_Warning, TEXT("Warning: A transaction is active") );
		Trans->Reset(TEXT("shutdown"));
	}
	GTopics.Exit();
	Level = NULL;
	debugf( NAME_Exit, TEXT("Editor shut down") );
	Super::Destroy();
	unguard;
}

// FUNCTION: EDITOR 0x10274EF0
void UEditorEngine::Serialize( FArchive& Ar )
{
	guard(UEditorEngine::Serialize);
	Super::Serialize(Ar);
	Ar << Tools;
	unguard;
}

// FUNCTION: EDITOR 0x10274FB0
void UEditorEngine::RedrawLevel( ULevel* InLevel )
{
	guard(UEditorEngine::RedrawLevel);
	if( Client && !ParentContext )
	{
		for( INT Index=0; Index<Client->Viewports.Num(); Index++ )
		{
			UViewport* Viewport = Client->Viewports(Index);
			if( Viewport->Actor->GetLevel()==InLevel || !InLevel )
				Viewport->Repaint(1);
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10275090
void UEditorEngine::ResetSound()
{
	guard(UEditorEngine::ResetSound);
	if( Audio )
	{
		for( INT Index=0; Index<Client->Viewports.Num(); Index++ )
		{
			if( appStricmp(Client->Viewports(Index)->GetName(),TEXT("Standard3V"))==0 )
				Audio->SetViewport(Client->Viewports(Index));
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10275180
void UEditorEngine::Tick( FLOAT DeltaSeconds )
{
	guard(UEditorEngine::Tick);
	UObject::StaticTick();
	GCache.Tick();

	UViewport* CurrentViewport = NULL;
	for( INT Index=0; Index<Client->Viewports.Num(); Index++ )
	{
		UViewport* Viewport = Client->Viewports(Index);
		if( Viewport->Current && Viewport->IsRealtime() )
			CurrentViewport = Viewport;
	}
	if( Level )
		Level->Tick( CurrentViewport ? LEVELTICK_ViewportsOnly : LEVELTICK_TimeOnly, DeltaSeconds );

	if( Audio )
	{
		clock(Level->AudioTickCycles);
		UViewport* Viewport = FindObject<UViewport>(ANY_PACKAGE,TEXT("Standard3V"));
		FCoords Listener = GMath.ViewCoords;
		FPointRegion Region(NULL);
		if( Viewport )
		{
			Listener = (GMath.ViewCoords / Viewport->Actor->Rotation) / Viewport->Actor->Location;
			Region = Viewport->Actor->Region;
		}
		Audio->Update(Region,Listener);
		unclock(Level->AudioTickCycles);
	}
	if( Client )
		Client->Tick();
	unguard;
}

// FUNCTION: EDITOR 0x10275420
void UEditorEngine::Cleanse( UBOOL Redraw, const TCHAR* TransReset )
{
	guard(UEditorEngine::Cleanse);
#line 274
	check(TransReset);
	if( GIsRunning && !bBootstrapping )
	{
		UObject::CollectGarbage(RF_Native | RF_Standalone);
		Trans->Reset(TransReset);
		GCache.Flush();
		if( Redraw )
			RedrawLevel(Level);
	}
	unguard;
}

// FUNCTION: EDITOR 0x10275550
void UEditorEngine::Get( const TCHAR* Topic, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(UEditorEngine::Get);
	GTopics.Get(Level,Topic,Item,Ar);
	unguard;
}

// FUNCTION: EDITOR 0x10275610
void UEditorEngine::Set( const TCHAR* Topic, const TCHAR* Item, const TCHAR* Value )
{
	guard(UEditorEngine::Set);
	GTopics.Set(Level,Topic,Item,Value);
	unguard;
}

// GLOBAL: EDITOR 0x103CAF68
AUTOREGISTER_TOPIC(TEXT("Enum"),EnumTopicHandler);

// FUNCTION: EDITOR 0x10275700
void EnumTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(EnumTopicHandler::Get);
	UEnum* Enum = FindObject<UEnum>(ANY_PACKAGE,Item);
	if( Enum )
	{
		for( INT Index=0; Index<Enum->Names.Num(); Index++ )
		{
			if( Index>0 )
				Ar.Logf(TEXT(","));
			Ar.Logf(TEXT("%i - %s"),Index,*Enum->Names(Index));
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10275810
void EnumTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

// GLOBAL: EDITOR 0x103CAF20
AUTOREGISTER_TOPIC(TEXT("Music"),MusicTopicHandler);

// FUNCTION: EDITOR 0x10275860
void MusicTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(MusicTopicHandler::Get);
	if( ParseCommand(&Item,TEXT("FILETYPE")) )
	{
		UPackage* Package = (UPackage*)ANY_PACKAGE;
		ParseObject(Item,TEXT("PACKAGE="),Package,NULL);
		TCHAR Name[NAME_SIZE];
		if( Parse(Item,TEXT("NAME="),Name,ARRAY_COUNT(Name)) )
		{
			UMusic* Music = FindObject<UMusic>(Package,Name);
			if( Music )
				Ar.Log(*Music->FileType);
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x102759A0
void MusicTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

// GLOBAL: EDITOR 0x103CAED8
AUTOREGISTER_TOPIC(TEXT("Sound"),SoundTopicHandler);

// FUNCTION: EDITOR 0x102759F0
void SoundTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(SoundTopicHandler::Get);
	if( ParseCommand(&Item,TEXT("FILETYPE")) )
	{
		UPackage* Package = (UPackage*)ANY_PACKAGE;
		ParseObject(Item,TEXT("PACKAGE="),Package,NULL);
		TCHAR Name[NAME_SIZE];
		if( Parse(Item,TEXT("NAME="),Name,ARRAY_COUNT(Name)) )
		{
			USound* Sound = FindObject<USound>(Package,Name);
			if( Sound )
				Ar.Log(*Sound->FileType);
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x10275B30
void SoundTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

// GLOBAL: EDITOR 0x103CAE90
AUTOREGISTER_TOPIC(TEXT("Text"),TextTopicHandler);

// FUNCTION: EDITOR 0x10275B80
void TextTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(TextTopicHandler::Get);
	UTextBuffer* Buffer = FindObject<UTextBuffer>(ANY_PACKAGE,Item);
	if( Buffer && Buffer->Text.Len() )
		Ar.Log(*Buffer->Text);
	unguard;
}

// FUNCTION: EDITOR 0x10275C60
void TextTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(TextTopicHandler::Set);
	UTextBuffer* Buffer = FindObject<UTextBuffer>(ANY_PACKAGE,Item);
	if( Buffer )
	{
		Buffer->SetFlags(RF_SourceModified);
		Buffer->Text.Empty();
		Buffer->Log(Value);
	}
	unguard;
}

// GLOBAL: EDITOR 0x103CAE48
AUTOREGISTER_TOPIC(TEXT("Script"),ScriptTopicHandler);

// FUNCTION: EDITOR 0x10275D70
void ScriptTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ScriptTopicHandler::Get);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText && Class->ScriptText->Text.Len() )
		Ar.Log(*Class->ScriptText->Text);
	unguard;
}

// FUNCTION: EDITOR 0x10275E60
void ScriptTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(ScriptTopicHandler::Set);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText && appStrcmp(*Class->ScriptText->Text,Value)!=0 )
	{
		Class->ScriptText->Text = Value;
		Class->SetFlags(RF_SourceModified);
	}
	unguard;
}

// GLOBAL: EDITOR 0x103CAE00
AUTOREGISTER_TOPIC(TEXT("ScriptPos"),ScriptPosTopicHandler);

// FUNCTION: EDITOR 0x10276000
void ScriptPosTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ScriptPosTopicHandler::Get);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText )
		Ar.Logf(TEXT("%i"),Class->ScriptText->Pos);
	unguard;
}

// FUNCTION: EDITOR 0x102760E0
void ScriptPosTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(ScriptPosTopicHandler::Set);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText )
	{
		UTextBuffer* ScriptText = Class->ScriptText;
		ScriptText->Pos = appAtoi(Value);
	}
	unguard;
}

// GLOBAL: EDITOR 0x103CADB8
AUTOREGISTER_TOPIC(TEXT("ScriptTop"),ScriptTopTopicHandler);

// FUNCTION: EDITOR 0x102761E0
void ScriptTopTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ScriptTopTopicHandler::Get);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText )
		Ar.Logf(TEXT("%i"),Class->ScriptText->Top);
	unguard;
}

// FUNCTION: EDITOR 0x102762C0
void ScriptTopTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(ScriptTopTopicHandler::Set);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE,Item);
	if( Class && Class->ScriptText )
	{
		UTextBuffer* ScriptText = Class->ScriptText;
		ScriptText->Top = appAtoi(Value);
	}
	unguard;
}

// FUNCTION: EDITOR 0x10276390
INT CDECL ClassSortCompare( UClass** A, UClass** B )
{
	return appStricmp((*A)->GetName(),(*B)->GetName());
}

// GLOBAL: EDITOR 0x103CAD70
AUTOREGISTER_TOPIC(TEXT("Class"),ClassTopicHandler);

// FUNCTION: EDITOR 0x10276410
void ClassTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ClassTopicHandler::Get);
	enum { MAX_RESULTS=1024 };
	INT NumResults = 0;
	UClass* Results[MAX_RESULTS];
	if( ParseCommand(&Item,TEXT("PACKAGE")) )
	{
		UClass* Class = NULL;
		if( ParseObject(Item,TEXT("CLASS="),Class,ANY_PACKAGE) )
			Ar.Log(Class->GetOuter()->GetName());
	}
	else if( ParseCommand(&Item,TEXT("QUERY")) )
	{
		UClass* Parent = NULL;
		ParseObject(Item,TEXT("PARENT="),Parent,ANY_PACKAGE);
		for( TObjectIterator<UClass> It; It && NumResults<MAX_RESULTS; ++It )
			if( It->GetSuperClass()==Parent )
				Results[NumResults++] = (UClass*)*It;
		appQsort(Results,NumResults,sizeof(UClass*),(QSORT_COMPARE)ClassSortCompare);
		for( INT i=0; i<NumResults; i++ )
		{
			INT Children = 0;
			for( TObjectIterator<UClass> It; It; ++It )
				if( It->GetSuperClass()==Results[i] )
					Children++;
			if( i>0 )
				Ar.Log(TEXT(","));
			Ar.Logf(TEXT("%s%s|%s"),
				Results[i]->GetOuter()->GetFName()==NAME_Engine || Results[i]->GetOuter()->GetFName()==NAME_UnrealI || Results[i]->GetOuter()->GetFName()==NAME_Core ? TEXT("*") : TEXT(""),
				Results[i]->GetName(),Children ? TEXT("C") : TEXT("X"));
		}
	}

	if( ParseCommand(&Item,TEXT("GETCHILDREN")) )
	{
		UClass* Parent = NULL;
		ParseObject(Item,TEXT("CLASS="),Parent,ANY_PACKAGE);
		UBOOL Concrete = 0;
		ParseUBOOL(Item,TEXT("CONCRETE="),Concrete);
		for( TObjectIterator<UClass> It; It && NumResults<MAX_RESULTS; ++It )
		{
			if( It->IsChildOf(Parent) && (!Concrete || !(It->ClassFlags & CLASS_Abstract)) )
				Results[NumResults++] = *It;
		}
		appQsort(Results,NumResults,sizeof(UClass*),(QSORT_COMPARE)ClassSortCompare);
		for( INT i=0; i<NumResults; i++ )
		{
			if( i>0 )
				Ar.Log(TEXT(" "));
			Ar.Log(Results[i]->GetName());
		}
	}
	else if( ParseCommand(&Item,TEXT("EXISTS")) )
	{
		UClass* Class;
		if( ParseObject(Item,TEXT("NAME="),Class,ANY_PACKAGE) )
			Ar.Log(TEXT("1"));
		else
			Ar.Log(TEXT("0"));
	}
	else if( ParseCommand(&Item,TEXT("PACKAGE")) )
	{
		UClass* Class;
		if( ParseObject(Item,TEXT("CLASS="),Class,ANY_PACKAGE) )
			Ar.Log(Class->GetOuter()->GetName());
	}
	unguard;
}

// FUNCTION: EDITOR 0x102769B0
void ClassTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

// FUNCTION: EDITOR 0x102743C0
void UEditorEngine::StaticConstructor()
{
	guard(UEditorEngine::StaticConstructor);
	UArrayProperty* Packages = new(GetClass(),TEXT("EditPackages"),RF_Public)
		UArrayProperty(CPP_PROPERTY(EditPackages),TEXT("Advanced"),CPF_Config);
	Packages->Inner = new(Packages,TEXT("StrProperty0"),RF_Public) UStrProperty;
	unguard;
}


// GLOBAL: EDITOR 0x103CAD28
AUTOREGISTER_TOPIC(TEXT("Actor"),ActorTopicHandler);

// FUNCTION: EDITOR 0x10276A00
void ActorTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(ActorTopicHandler::Get);
	INT Selected = 0;
	UClass* SelectedClass = NULL;
	UBOOL HasSelection = 0;
	for( INT Index=0; Index<Level->Actors.Num(); Index++ )
	{
		AActor* Actor = Level->Actors(Index);
		if( Actor && Actor->bSelected )
		{
			if( HasSelection && Actor->GetClass()!=SelectedClass )
				SelectedClass = NULL;
			else
				SelectedClass = Actor->GetClass();
			HasSelection = 1;
			Selected++;
		}
	}
	if( appStricmp(Item,TEXT("NumSelected"))==0 )
		Ar.Logf(TEXT("%i"),Selected);
	else if( appStricmp(Item,TEXT("ClassSelected"))==0 )
	{
		if( HasSelection && SelectedClass )
			Ar.Logf(TEXT("%s"),SelectedClass->GetName());
	}
	else if( appStrnicmp(Item,TEXT("IsKindOf"),8)==0 )
	{
		UClass* BaseClass;
		Ar.Logf(TEXT("%i"),ParseObject(Item,TEXT("CLASS="),BaseClass,ANY_PACKAGE)
			&& SelectedClass && SelectedClass->IsChildOf(BaseClass));
	}
	unguard;
}

// FUNCTION: EDITOR 0x10276C00
void ActorTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

// GLOBAL: EDITOR 0x103CACE0
AUTOREGISTER_TOPIC(TEXT("Lev"),LevTopicHandler);

// FUNCTION: EDITOR 0x10276C50
void LevTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(LevTopicHandler::Get);
	INT Index = appAtoi(Item);
	if( Index>=0 && Index<ULevel::NUM_LEVEL_TEXT_BLOCKS && Level->TextBlocks[Index] )
		Ar.Log(*Level->TextBlocks[Index]->Text);
	unguard;
}

// FUNCTION: EDITOR 0x10276D30
void LevTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(LevTopicHandler::Set);
	if( *Item>='0' && *Item<='9' )
	{
		INT Index = appAtoi(Item);
		if( Index>=0 && Index<ULevel::NUM_LEVEL_TEXT_BLOCKS )
		{
			if( !Level->TextBlocks[Index] )
				Level->TextBlocks[Index] = new(Level->GetOuter(),NAME_None,RF_NotForClient | RF_NotForServer) UTextBuffer(TEXT(""));
			Level->TextBlocks[Index]->Text = Value;
		}
	}
	unguard;
}

// GLOBAL: EDITOR 0x103CAC98
AUTOREGISTER_TOPIC(TEXT("Mesh"),MeshTopicHandler);

// FUNCTION: EDITOR 0x10276F20
void MeshTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(MeshTopicHandler::Get);
	if( appStrnicmp(Item,TEXT("NUMANIMSEQS"),11)==0 )
	{
		UMesh* Mesh;
		if( ParseObject(Item,TEXT("NAME="),Mesh,ANY_PACKAGE) )
			Ar.Logf(TEXT("%i"),Mesh->AnimSeqs.Num());
	}
	else if( appStrnicmp(Item,TEXT("ANIMSEQ"),7)==0 )
	{
		UMesh* Mesh;
		INT Index;
		if( ParseObject(Item,TEXT("NAME="),Mesh,ANY_PACKAGE) && Parse(Item,TEXT("NUM="),Index) )
		{
			FMeshAnimSeq& Seq = Mesh->AnimSeqs(Index);
			if( Seq.Name!=NAME_None )
				Ar.Logf(TEXT("%s                                        %03i %03i"),*Seq.Name,Index,Seq.NumFrames);
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x102770E0
void MeshTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{
	guard(MeshTopicHandler::Set);
	unguard;
}

// GLOBAL: EDITOR 0x103CAC50
AUTOREGISTER_TOPIC(TEXT("Texture"),TextureTopicHandler);

// FUNCTION: EDITOR 0x10277130
void TextureTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(TextureTopicHandler::Get);
	if( ParseCommand(&Item,TEXT("CURRENTTEXTURE")) )
	{
		if( GEditor->CurrentTexture )
			Ar.Log(GEditor->CurrentTexture->GetPathName());
	}
	else
	{
		UTexture* Texture;
		if( ParseObject(Item,TEXT("TEXTURE="),Texture,ANY_PACKAGE) )
		{
			if( ParseCommand(&Item,TEXT("PALETTE")) )
				Ar.Logf(TEXT("%s"),Texture->Palette->GetPathName());
			else if( ParseCommand(&Item,TEXT("SIZE")) )
				Ar.Logf(TEXT("%i,%i"),Texture->USize,Texture->VSize);
		}
	}
	unguard;
}

// FUNCTION: EDITOR 0x102772F0
void TextureTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Value )
{}

#undef AUTOREGISTER_TOPIC

EDITOR_API UBOOL GetBEGIN( const TCHAR** Stream, const TCHAR* Match );
EDITOR_API UBOOL GetEND( const TCHAR** Stream, const TCHAR* Match );

class UModelFactory : public UFactory
{
public:
	UModelFactory();
	static void* operator new( size_t Size, UObject* Outer, FName Name=NAME_None, DWORD Flags=0 );
};

// FUNCTION: EDITOR 0x10277310
const TCHAR* ImportProperties( UClass* ObjectClass, BYTE* Object, ULevel* Level,
	const TCHAR* Data, UObject* InParent, FFeedbackContext* Warn )
{
	guard(ImportProperties);
#line 717
	check(ObjectClass!=NULL);
	check(Object!=NULL);

	TCHAR Line[4096];
	UBOOL ImportedBrush = 0;
	while( ParseLine(&Data,Line,ARRAY_COUNT(Line)) )
	{
		const TCHAR* Cursor = Line;
		if( GetBEGIN(&Cursor,TEXT("Brush")) && ObjectClass->IsChildOf(ABrush::StaticClass()) )
		{
			guard(Brush);
			TCHAR Name[NAME_SIZE];
			if( Parse(Cursor,TEXT("Name="),Name,ARRAY_COUNT(Name)) )
			{
				UModel* Existing = FindObject<UModel>(InParent,Name);
				if( Existing )
					Existing->Rename(NULL);
				UModelFactory* Factory = new(UObject::GetTransientPackage()) UModelFactory;
				Factory->FactoryCreateText(UModel::StaticClass(),InParent,Name,
					0,NULL,TEXT("t3d"),Data,Data+appStrlen(Data),GWarn);
				ImportedBrush = 1;
			}
			unguard;
			continue;
		}
		if( GetEND(&Cursor,TEXT("Actor")) || GetEND(&Cursor,TEXT("DefaultProperties")) )
			break;

		while( *Cursor==' ' || *Cursor=='\t' )
			Cursor++;
		const TCHAR* Start = Cursor;
		while( *Cursor && *Cursor!='=' && *Cursor!='(' )
			Cursor++;
		if( *Cursor )
		{
			TCHAR PropertyName[4096];
			appStrncpy(PropertyName,Start,Cursor-Start+1);
			INT Index = 0;
			if( *Cursor=='(' )
			{
				Index = appAtoi(++Cursor);
				while( *Cursor && *Cursor!=')' )
					Cursor++;
				if( !*Cursor++ )
				{
					Warn->Logf(NAME_ExecWarning,TEXT("%s: Missing ')' in default properties subscript: %s"),ObjectClass->GetPathName(),Line);
					continue;
				}
			}
			if( *Cursor++!='=' )
			{
				Warn->Logf(NAME_ExecWarning,TEXT("%s: Missing '=' in default properties assignment: %s"),ObjectClass->GetPathName(),Line);
				continue;
			}
			UProperty* Property = FindField<UProperty>(ObjectClass,PropertyName);
			if( !Property )
				Warn->Logf(NAME_ExecWarning,TEXT("%s: Unknown property in defaults: %s"),ObjectClass->GetPathName(),Line);
			else if( Index>=Property->ArrayDim )
				Warn->Logf(NAME_ExecWarning,TEXT("%s: Out of bound array default property (%i/%i)"),ObjectClass->GetPathName(),Index,Property->ArrayDim);
			else if( appStricmp(Property->GetName(),TEXT("Name"))!=0 )
				Property->ImportText(Cursor,Object+Property->Offset+Index*Property->ElementSize,PPF_Delimited);
		}
	}

	if( ImportedBrush && ObjectClass->IsChildOf(ABrush::StaticClass()) )
	{
		guard(PrepBrush);
#line 806
		check(GIsEditor);
		ABrush* Brush = (ABrush*)Object;
		if( Brush->bStatic )
		{
			Brush->SetFlags(RF_NotForClient | RF_NotForServer);
			Brush->Brush->SetFlags(RF_NotForClient | RF_NotForServer);
		}
		else
			GEditor->csgPrepMovingBrush(Brush);
		unguard;
	}
	return Data;
	unguard;
}
