/*=============================================================================
	UnObj.cpp: UObject, the base of every object: construction, names and
	outers, the object hash, loading and saving packages, configuration,
	garbage collection and the console commands of the object system.
=============================================================================*/

#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	Object manager data.
-----------------------------------------------------------------------------*/

// The object system's state. The arrays come first, in the order the
// original constructs them at start-up.
TArray<UObject*>			UObject::GObjLoaded;
TArray<UObject*>			UObject::GObjObjects;
TArray<INT>					UObject::GObjAvailable;
TArray<UObject*>			UObject::GObjLoaders;
TArray<UObject*>			UObject::GObjRoot;
TArray<UObject*>			UObject::GObjRegistrants;
TArray<FPreferencesInfo>	UObject::GObjPreferences;
TArray<FRegistryObjectInfo>	UObject::GObjDrivers;
UBOOL						UObject::GObjInitialized		= 0;
UBOOL						UObject::GObjNoRegister			= 0;
INT							UObject::GObjBeginLoadCount		= 0;
INT							UObject::GObjRegisterCount		= 0;
UObject*					UObject::GObjHash[4096];
UObject*					UObject::GAutoRegister			= NULL;
UPackage*					UObject::GObjTransientPkg		= NULL;
TCHAR						UObject::GObjCachedLanguage[32]	= TEXT("");
TMultiMap<FName,FName>*		UObject::GObjPackageRemap;
TCHAR						UObject::GLanguage[64]			= TEXT("int");

// References followed by the last garbage collection.
static INT GGarbageRefCount=0;

/*-----------------------------------------------------------------------------
	UObject constructors.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1014ED90
UObject::UObject()
{}

// FUNCTION: CORE 0x1014EDA0
UObject::UObject( const UObject& Src )
{
	guard(UObject::UObject);
#line 45
	check(&Src);
	if( Src.GetClass()!=GetClass() )
		appErrorf( TEXT("Attempt to copy-construct %s from %s"), GetFullName(), Src.GetFullName() );
	unguard;
}

// FUNCTION: CORE 0x1014EE70
UObject::UObject( EInPlaceConstructor, UClass* InClass, UObject* InOuter, FName InName, DWORD InFlags )
{
	guard(UObject::UObject);
	StaticAllocateObject( InClass, InOuter, InName, InFlags, NULL, GError, this );
	unguard;
}

// FUNCTION: CORE 0x1014EF10
UObject::UObject( ENativeConstructor, UClass* InClass, const TCHAR* InName, const TCHAR* InPackageName, DWORD InFlags )
:	Index		( INDEX_NONE				)
,	HashNext	( NULL						)
,	StateFrame	( NULL						)
,	_Linker		( NULL						)
,	_LinkerIndex( INDEX_NONE				)
,	Outer		( NULL						)
,	ObjectFlags	( InFlags | RF_Native	    )
,	Name		( NAME_None					)
,	Class		( InClass					)
{
	guard(UObject::UObject);

	// A native class's object is made before the name table exists, so its
	// names are kept as strings until it is registered.
#line 70
	check(!GObjNoRegister);
	check(sizeof(Outer )>=sizeof(InPackageName));
	check(sizeof(Name )>=sizeof(InName ));
	check(sizeof(_LinkerIndex)>=sizeof(GAutoRegister));
	*(const TCHAR**)&Outer = InPackageName;
	*(const TCHAR**)&Name  = InName;

	// Chain it onto the list of objects waiting to be registered.
	_LinkerIndex  = (INT)GAutoRegister;
	GAutoRegister = this;

	// Past start-up, register it straight away.
	if( GObjInitialized && GetClass()==UObject::StaticClass() )
		Register();

	unguard;
}

// FUNCTION: CORE 0x1014F000
UObject& UObject::operator=( const UObject& Src )
{
	guard(UObject::operator=);
#line 90
	check(&Src);
	if( Src.GetClass()!=GetClass() )
		appErrorf( TEXT("Attempt to assign %s from %s"), GetFullName(), Src.GetFullName() );
	return *this;
	unguardobj;
}

/*-----------------------------------------------------------------------------
	UObject class initializer.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1014F0E0
void UObject::StaticConstructor()
{
}

/*-----------------------------------------------------------------------------
	UObject implementation.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1014F0F0
void UObject::Rename( const TCHAR* InName )
{
	guard(UObject::Rename);
	FName NewName = InName ? FName( InName, FNAME_Add ) : MakeUniqueObjectName( GetOuter(), GetClass() );
	UnhashObject( Outer ? Outer->GetIndex() : 0 );
	debugfSlow( TEXT("Renaming %s to %s"), *Name, *NewName );
	Name = NewName;
	HashObject();
	unguardobj;
}

// FUNCTION: CORE 0x1014F1F0
void UObject::ShutdownAfterError()
{
}

// FUNCTION: CORE 0x1014F200
UBOOL UObject::IsValid()
{
	guard(UObject::IsValid);
	if( !this )
	{
		debugf( NAME_Warning, TEXT("NULL object") );
		return 0;
	}
	else if( !GObjObjects.IsValidIndex(GetIndex()) )
	{
		debugf( NAME_Warning, TEXT("Invalid object index %i"), GetIndex() );
		debugf( NAME_Warning, TEXT("This is: %s"), GetFullName() );
		return 0;
	}
	else if( GObjObjects(GetIndex())==NULL )
	{
		debugf( NAME_Warning, TEXT("Empty slot") );
		debugf( NAME_Warning, TEXT("This is: %s"), GetFullName() );
		return 0;
	}
	else if( GObjObjects(GetIndex())!=this )
	{
		debugf( NAME_Warning, TEXT("Other object in slot") );
		debugf( NAME_Warning, TEXT("This is: %s"), GetFullName() );
		debugf( NAME_Warning, TEXT("Other is: %s"), GObjObjects(GetIndex())->GetFullName() );
		return 0;
	}
	else return 1;
	unguardobj;
}

// FUNCTION: CORE 0x1014F400
void UObject::PostLoad()
{
	// Lets ConditionalPostLoad see that every override called this one.
	SetFlags( RF_DebugPostLoad );
}

// FUNCTION: CORE 0x1014F410
void UObject::PostEditChange()
{
	guard(UObject::PostEditChange);
	Modify();
	unguardobj;
}

// FUNCTION: CORE 0x1014F4A0
void UObject::Destroy()
{
	guard(UObject::Destroy);
	SetFlags( RF_DebugDestroy );

	// Free what the properties own.
	ExitProperties( (BYTE*)this, GetClass() );

	if( GObjInitialized && !GIsCriticalError )
		debugfSlow( NAME_DevKill, TEXT("Destroying %s"), GetFullName() );

	// Leave the linker; the outer may be gone by the time the object is
	// unhashed, so keep its index where the linker index was.
	SetLinker( NULL, INDEX_NONE );
	_LinkerIndex = Outer ? Outer->GetIndex() : 0;
	unguardobj;
}

// FUNCTION: CORE 0x1014F5A0
void UObject::SetLinker( ULinkerLoad* InLinker, INT InLinkerIndex )
{
	guard(UObject::SetLinker);
	if( _Linker )
	{
#line 235
		check(_Linker->ExportMap(_LinkerIndex)._Object!=NULL);
#line 236
		check(_Linker->ExportMap(_LinkerIndex)._Object==this);
		_Linker->ExportMap(_LinkerIndex)._Object = NULL;
	}
	_Linker      = InLinker;
	_LinkerIndex = InLinkerIndex;
	unguardobj;
}

// FUNCTION: CORE 0x1014F690
const TCHAR* UObject::GetPathName( UObject* StopOuter, TCHAR* Str ) const
{
	guard(UObject::GetPathName);
	TCHAR* Result = Str ? Str : appStaticString1024();
	if( this!=StopOuter )
	{
		*Result = 0;
		if( Outer!=StopOuter )
		{
			Outer->GetPathName( StopOuter, Result );
			appStrcat( Result, TEXT(".") );
		}
		appStrcat( Result, GetName() );
	}
	else appSprintf( Result, TEXT("None") );
	return Result;
	unguard;
}

// FUNCTION: CORE 0x1014F760
const TCHAR* UObject::GetFullName( TCHAR* Str ) const
{
	guard(UObject::GetFullName);
	TCHAR* Result = Str ? Str : appStaticString1024();
	if( this )
	{
		appSprintf( Result, TEXT("%s "), GetClass()->GetName() );
		GetPathName( NULL, Result + appStrlen(Result) );
	}
	else appStrcpy( Result, TEXT("None") );
	return Result;
	unguard;
}

// FUNCTION: CORE 0x1014F830
UBOOL UObject::ConditionalDestroy()
{
	guard(UObject::ConditionalDestroy);
	if( Index!=INDEX_NONE && !(GetFlags() & RF_Destroyed) )
	{
		// Every Destroy must reach UObject::Destroy, which sets the debug flag.
		SetFlags( RF_Destroyed );
		ClearFlags( RF_DebugDestroy );
		Destroy();
		if( !(GetFlags() & RF_DebugDestroy) )
			appErrorf( TEXT("%s failed to route Destroy"), GetFullName() );
		return 1;
	}
	else return 0;
	unguardobj;
}

// FUNCTION: CORE 0x1014F920
void UObject::ConditionalRegister()
{
	guard(UObject::ConditionalRegister);
	if( GetIndex()==INDEX_NONE )
	{
		// An unregistered object must be one ProcessRegistrants is working on.
		INT i;
		for( i=0; i<GObjRegistrants.Num(); i++ )
			if( GObjRegistrants(i)==this )
				break;
#line 330
		check(i!=GObjRegistrants.Num());
		Register();
	}
	unguardobj;
}

// FUNCTION: CORE 0x1014F9F0
void UObject::ConditionalPostLoad()
{
	guard(UObject::ConditionalPostLoad);
	if( GetFlags() & RF_NeedPostLoad )
	{
		ClearFlags( RF_NeedPostLoad | RF_DebugPostLoad );
		PostLoad();
		if( !(GetFlags() & RF_DebugPostLoad) )
			appErrorf( TEXT("%s failed to route PostLoad"), GetFullName() );
	}
	unguardobj;
}

// FUNCTION: CORE 0x1014FAC0
UObject::~UObject()
{
	guard(UObject::~UObject);

	// Objects that were never added, or that outlive the object system,
	// are left alone.
	if( Index!=INDEX_NONE && GObjInitialized && !GIsCriticalError )
	{
#line 386
		check(IsValid());
		ConditionalDestroy();

		// Free its slot in the object table.
		UnhashObject( _LinkerIndex );
		GObjObjects(Index) = NULL;
		GObjAvailable.AddItem( Index );
	}

	// The script execution stack.
	if( StateFrame )
		delete StateFrame;

	unguard;
}

// FUNCTION: CORE 0x1014FBF0
void UObject::Modify()
{
	guard(UObject::Modify);
	if( GUndo && (GetFlags() & RF_Transactional) )
		GUndo->SaveObject( this );
	unguardobj;
}

// FUNCTION: CORE 0x1014FC90
void UObject::Serialize( FArchive& Ar )
{
	guard(UObject::Serialize);
	SetFlags( RF_DebugSerialize );

	// The class's own data must be there before ours is read.
	if( Class!=UClass::StaticClass() )
		Ar.Preload( Class );

	// What only memory archives and transactions see.
	if( (!Ar.IsLoading() && !Ar.IsSaving()) || Ar.IsTrans() )
		Ar << Name << Outer << Class;
	if( !Ar.IsLoading() && !Ar.IsSaving() )
		Ar << _Linker;

	// The script execution stack, with its code pointer as an offset.
	guard(SerializeStack);
	if( !Ar.IsTrans() )
	{
		if( GetFlags() & RF_HasStack )
		{
			if( !StateFrame )
				StateFrame = new(TEXT("ObjectStateFrame"))FStateFrame( this );
			Ar << StateFrame->Node << StateFrame->StateNode;
			Ar << StateFrame->ProbeMask;
			Ar << StateFrame->LatentAction;
			if( StateFrame->Node )
			{
				Ar.Preload( StateFrame->Node );
				if( Ar.IsSaving() && StateFrame->Code )
#line 536
					check(StateFrame->Code>=&StateFrame->Node->Script(0) && StateFrame->Code<&StateFrame->Node->Script(StateFrame->Node->Script.Num()));
				INT Offset = StateFrame->Code ? StateFrame->Code - &StateFrame->Node->Script(0) : INDEX_NONE;
				Ar << AR_INDEX(Offset);
				if( Offset!=INDEX_NONE )
					if( Offset<0 || Offset>=StateFrame->Node->Script.Num() )
						appErrorf( TEXT("%s: Offset mismatch: %i %i"), GetFullName(), Offset, StateFrame->Node->Script.Num() );
				StateFrame->Code = Offset!=INDEX_NONE ? &StateFrame->Node->Script(Offset) : NULL;
			}
			else StateFrame->Code = NULL;
		}
		else if( StateFrame )
		{
			delete StateFrame;
			StateFrame = NULL;
		}
	}
	unguard;

	// The properties the class defines: tagged in packages, raw otherwise.
	if( Class!=UClass::StaticClass() )
	{
		if( (Ar.IsLoading() || Ar.IsSaving()) && !Ar.IsTrans() )
			GetClass()->SerializeTaggedProperties( Ar, (BYTE*)this, Class );
		else
			GetClass()->SerializeBin( Ar, (BYTE*)this );
	}

	// Memory statistics.
	INT Size = GetClass()->GetPropertiesSize();
	Ar.CountBytes( Size, Size );
	unguardobj;
}

// FUNCTION: CORE 0x1014FFA0
void UObject::ExportProperties
(
	FOutputDevice&	Out,
	UClass*			ObjectClass,
	BYTE*			Object,
	INT				Indent,
	UClass*			DiffClass,
	BYTE*			Diff
)
{
	const TCHAR* ThisName = TEXT("(none)");
	guard(UObject::ExportProperties);
#line 585
	check(ObjectClass!=NULL);
	for( TFieldIterator<UProperty> It(ObjectClass); It; ++It )
	{
		if( It->Port() )
		{
			ThisName = It->GetName();
			for( INT j=0; j<It->ArrayDim; j++ )
			{
				TCHAR Value[4096];
				if( It->ExportText( j, Value, Object, (DiffClass && DiffClass->IsChildOf(It.GetStruct())) ? Diff : NULL, PPF_Delimited ) )
				{
					// Objects the property owns are written out in full first.
					if( It->IsA(UObjectProperty::StaticClass()) && (It->PropertyFlags & CPF_ExportObject) )
					{
						UObject* Obj = *(UObject**)(Object + It->Offset + j*It->ElementSize);
						if( Obj && !(Obj->GetFlags() & RF_TagImp) )
						{
							UExporter::ExportToOutputDevice( Obj, NULL, Out, TEXT("T3D"), Indent+1 );
							Obj->SetFlags( RF_TagImp );
						}
					}
					if( It->ArrayDim==1 )
						Out.Logf( TEXT("%s %s=%s\r\n"), appSpc(Indent), It->GetName(), Value );
					else
						Out.Logf( TEXT("%s %s(%i)=%s\r\n"), appSpc(Indent), It->GetName(), j, Value );
				}
			}
		}
	}
	unguardf(( TEXT("(%s)"), ThisName ));
}

// FUNCTION: CORE 0x101501D0
void UObject::InitExecution()
{
	guard(UObject::InitExecution);
#line 626
	check(GetClass()!=NULL);
	if( StateFrame )
		delete StateFrame;
	StateFrame = new(TEXT("ObjectStateFrame"))FStateFrame( this );
	SetFlags( RF_HasStack );
	unguardobj;
}

// FUNCTION: CORE 0x101502E0
UBOOL UObject::ScriptConsoleExec( const TCHAR* Str, FOutputDevice& Ar, UObject* Executor )
{
	guard(UObject::ScriptConsoleExec);
	if( !GIsScriptable )
		return 0;

	// The command names a script function marked exec.
	TCHAR MsgStr[NAME_SIZE];
	FName Message;
	UFunction* Function;
	if
	(	!ParseToken( Str, MsgStr, ARRAY_COUNT(MsgStr), 1 )
	||	(Message=FName(MsgStr,FNAME_Find))==NAME_None
	||	(Function=FindFunction(Message))==NULL
	||	!(Function->FunctionFlags & FUNC_Exec) )
		return 0;

	// Read its parameters from the rest of the line.
	BYTE* Parms = (BYTE*)appAlloca( Function->ParmsSize );
	appMemzero( Parms, Function->ParmsSize );
	UBOOL Failed = 0;
	INT   Count  = 0;
	for( TFieldIterator<UProperty> It(Function); It && (It->PropertyFlags & (CPF_Parm|CPF_ReturnParm))==CPF_Parm; ++It,Count++ )
	{
		// An object parameter that comes first may take the executor.
		if( Count==0 && Executor )
		{
			UObjectProperty* Op = Cast<UObjectProperty>( *It );
			if( Op && Executor->IsA(Op->PropertyClass) )
			{
				*(UObject**)(Parms + It->Offset) = Executor;
				continue;
			}
		}
		ParseNext( &Str );
		Str = It->ImportText( Str, Parms+It->Offset, 1 );
		if( !Str )
		{
			if( !(It->PropertyFlags & CPF_OptionalParm) )
			{
				Ar.Logf( LocalizeError(TEXT("BadProperty"),GPackage), *Message, It->GetName() );
				Failed = 1;
			}
			break;
		}
	}
	if( !Failed )
		ProcessEvent( Function, Parms );

	// Free what the parameters own.
	{for( TFieldIterator<UProperty> It(Function); It && (It->PropertyFlags & (CPF_Parm|CPF_ReturnParm))==CPF_Parm; ++It )
		It->DestroyValue( Parms + It->Offset );}

	return 1;
	unguardobj;
}

// FUNCTION: CORE 0x101505C0
UField* UObject::FindObjectField( FName InName, UBOOL Global )
{
	guardSlow(UObject::StaticFindField);
	INT iHash = InName.GetIndex() & (UField::HASH_COUNT-1);

	// The current state's scope first.
	if( StateFrame && StateFrame->StateNode && !Global )
		for( UField* Node=StateFrame->StateNode->VfHash[iHash]; Node; Node=Node->HashNext )
			if( Node->GetFName()==InName )
				return Node;

	// Then the class's.
	for( UField* Node=GetClass()->VfHash[iHash]; Node; Node=Node->HashNext )
		if( Node->GetFName()==InName )
			return Node;

	return NULL;
	unguardSlow;
}

// FUNCTION: CORE 0x10150620
UFunction* UObject::FindFunction( FName InName, UBOOL Global )
{
	guardSlow(UObject::FindFunction);
	return Cast<UFunction>( FindObjectField( InName, Global ) );
	unguardSlow;
}

// FUNCTION: CORE 0x10150660
UFunction* UObject::FindFunctionChecked( FName InName, UBOOL Global )
{
	guardSlow(UObject::FindFunctionChecked);
	if( !GIsScriptable )
		return NULL;
	UFunction* Result = Cast<UFunction>( FindObjectField( InName, Global ) );
	if( !Result )
		appErrorf( TEXT("Failed to find function %s in %s"), *InName, GetFullName() );
	return Result;
	unguardSlow;
}

// FUNCTION: CORE 0x101506F0
UState* UObject::FindState( FName InName )
{
	guardSlow(UObject::FindState);
	return Cast<UState>( FindObjectField( InName, 1 ) );
	unguardSlow;
}
IMPLEMENT_CLASS(UObject);

/*-----------------------------------------------------------------------------
	UObject configuration.
-----------------------------------------------------------------------------*/

// Reads the class's config properties from its ini file (or InFilename).
// Class default objects come through here too.
// FUNCTION: CORE 0x101507D0
void UObject::LoadConfig( UBOOL Propagate, UClass* Class, const TCHAR* InFilename )
{
	guard(UObject::LoadConfig);
	if( !Class )
		Class = GetClass();
	if( !(Class->ClassFlags & CLASS_Config) )
		return;
	if( Propagate && Class->GetSuperClass() )
		LoadConfig( Propagate, Class->GetSuperClass(), InFilename );

	// A per-object config lives in a section named after the object, in a
	// file named after its outer.
	UBOOL PerObject = ((GetClass()->ClassFlags & CLASS_PerObjectConfig) && GetIndex()!=INDEX_NONE);
	const TCHAR* Filename
	=	InFilename
	?	InFilename
	:	(PerObject && Outer!=GObjTransientPkg)
	?	GetOuter()->GetName()
	:	*GetClass()->ClassConfigName;

	for( TFieldIterator<UProperty> It(Class); It; ++It )
	{
		if( It->PropertyFlags & CPF_Config )
		{
			TCHAR TempKey[256], Value[1024]=TEXT("");
			UClass*         BaseClass = (It->PropertyFlags & CPF_GlobalConfig) ? It->GetOwnerClass() : Class;
			const TCHAR*    Section   = PerObject ? GetName() : BaseClass->GetPathName();
			const TCHAR*    Key       = It->ArrayDim==1 ? It->GetName() : TempKey;
			UArrayProperty* Array     = Cast<UArrayProperty>( *It );
			UMapProperty*   Map       = Cast<UMapProperty>( *It );
			if( Array )
			{
				// One line per element, all under the same key.
				TMultiMap<FString,FString>* Sec = GConfig->GetSectionPrivate( Section, 0, 1, Filename );
				if( Sec )
				{
					TArray<FString> List;
					Sec->MultiFind( FString(Key), List );
					FArray* Ptr  = (FArray*)((BYTE*)this + It->Offset);
					INT     Size = Array->Inner->ElementSize;
					Array->DestroyValue( Ptr );
					Ptr->AddZeroed( Size, List.Num() );
					for( INT i=List.Num()-1,c=0; i>=0; i--,c++ )
						Array->Inner->ImportText( *List(i), (BYTE*)Ptr->GetData() + c*Size, 0 );
				}
			}
			else if( Map )
			{
				// Maps are not read from config files yet.
				TMultiMap<FString,FString>* Sec = GConfig->GetSectionPrivate( Section, 0, 1, Filename );
				if( Sec )
				{
					TArray<FString> List;
					Sec->MultiFind( Key, List );
				}
			}
			else for( INT i=0; i<It->ArrayDim; i++ )
			{
				if( It->ArrayDim!=1 )
					appSprintf( TempKey, TEXT("%s[%i]"), It->GetName(), i );
				if( GConfig->GetString( Section, Key, Value, ARRAY_COUNT(Value), Filename ) )
					It->ImportText( Value, (BYTE*)this + It->Offset + i*It->ElementSize, 0 );
			}
		}
	}
	unguardobj;
}

// Reads the class's localized properties from the language files. Class
// default objects come through here too.
// FUNCTION: CORE 0x10150DE0
void UObject::LoadLocalized( UBOOL Propagate, UClass* Class )
{
	guard(UObject::LoadLocalized);
	if( !Class )
		Class = GetClass();
	if( !(Class->ClassFlags & CLASS_Localized) )
		return;
	if( GIsEditor )
		return;
	if( Propagate && Class->GetSuperClass() )
		LoadLocalized( Propagate, Class->GetSuperClass() );

	// A class default object reads its class's section of its package's file.
	const TCHAR* IntName  = GetIndex()==INDEX_NONE ? Class->GetOuter()->GetName() : GetOuter()->GetName();
	const TCHAR* SectName = GetIndex()==INDEX_NONE ? Class->GetName()             : GetName();
	for( TFieldIterator<UProperty> It(Class); It; ++It )
	{
		if( It->PropertyFlags & CPF_Localized )
		{
			for( INT i=0; i<It->ArrayDim; i++ )
			{
				TCHAR TempKey[256];
				const TCHAR* KeyName = It->GetName();
				if( It->ArrayDim!=1 )
				{
					appSprintf( TempKey, TEXT("%s[%i]"), It->GetName(), i );
					KeyName = TempKey;
				}
				const TCHAR* LocalizedText = Localize( SectName, KeyName, IntName, NULL, 1 );
				if( *LocalizedText )
					It->ImportText( LocalizedText, (BYTE*)this + It->Offset + i*It->ElementSize, 0 );
			}
		}
	}
	unguardobj;
}

// Writes the properties whose flags include all of Flags to the ini file,
// then has every class default object that shares the config reread it.
// FUNCTION: CORE 0x10150F90
void UObject::SaveConfig( DWORD Flags, const TCHAR* InFilename )
{
	guard(UObject::SaveConfig);
	UBOOL PerObject = ((GetClass()->ClassFlags & CLASS_PerObjectConfig) && GetIndex()!=INDEX_NONE);
	const TCHAR* Filename
	=	InFilename
	?	InFilename
	:	(PerObject && Outer!=GObjTransientPkg)
	?	GetOuter()->GetName()
	:	*GetClass()->ClassConfigName;
	for( TFieldIterator<UProperty> It(GetClass()); It; ++It )
	{
		if( (It->PropertyFlags & Flags)==Flags )
		{
			TCHAR TempKey[256], Value[1024]=TEXT("");
			const TCHAR*    Key     = It->GetName();
			const TCHAR*    Section = PerObject ? GetName() : (It->PropertyFlags & CPF_GlobalConfig) ? It->GetOwnerClass()->GetPathName() : GetClass()->GetPathName();
			UArrayProperty* Array   = Cast<UArrayProperty>( *It );
			UMapProperty*   Map     = Cast<UMapProperty>( *It );
			if( Array )
			{
				// One line per element, replacing whatever the key had.
				TMultiMap<FString,FString>* Sec = GConfig->GetSectionPrivate( Section, 1, 0, Filename );
#line 906
				check(Sec);
				Sec->Remove( Key );
				FArray* Ptr  = (FArray*)((BYTE*)this + It->Offset);
				INT     Size = Array->Inner->ElementSize;
				for( INT i=0; i<Ptr->Num(); i++ )
				{
					TCHAR Buffer[1024]=TEXT("");
					BYTE* Dest = (BYTE*)Ptr->GetData() + i*Size;
					Array->Inner->ExportTextItem( Buffer, Dest, Dest, 0 );
					Sec->Add( Key, Buffer );
				}
			}
			else if( Map )
			{
				// Maps are only cleared; their entries are not written yet.
				TMultiMap<FString,FString>* Sec = GConfig->GetSectionPrivate( Section, 1, 0, Filename );
#line 921
				check(Sec);
				Sec->Remove( Key );
			}
			else for( INT Index=0; Index<It->ArrayDim; Index++ )
			{
				if( It->ArrayDim!=1 )
				{
					appSprintf( TempKey, TEXT("%s[%i]"), It->GetName(), Index );
					Key = TempKey;
				}
				It->ExportText( Index, Value, (BYTE*)this, (BYTE*)this, 0 );
				GConfig->SetString( Section, Key, Value, Filename );
			}
		}
	}
	GConfig->Flush( 0 );

	// The topmost config class above ours, and every class below it.
	UClass* BaseClass;
	for( BaseClass=GetClass(); BaseClass->GetSuperClass() && (BaseClass->GetSuperClass()->ClassFlags & CLASS_Config); BaseClass=BaseClass->GetSuperClass() );
	if( BaseClass )
		for( TObjectIterator<UClass> It; It; ++It )
			if( It->IsChildOf(BaseClass) )
				It->GetDefaultObject()->LoadConfig( 1 );
	unguardobj;
}

// Puts a class's config back to the shipped defaults, then rereads it into
// its default objects and every live object of the class.
// FUNCTION: CORE 0x10151500
void UObject::ResetConfig( UClass* Class )
{
	guard(UObject::ResetConfig);
	const TCHAR* Filename;
	if( Class->ClassConfigName==NAME_System )
		Filename = TEXT("Default.ini");
	else if( Class->ClassConfigName==NAME_User )
		Filename = TEXT("DefUser.ini");
	else
		return;
	{
		// Copy the class's section from the defaults file over the live one.
		TCHAR Buffer[32767];
		if( GConfig->GetSection( Class->GetPathName(), Buffer, ARRAY_COUNT(Buffer), Filename ) )
		{
			TCHAR* NewKey;
			for( TCHAR* Key=Buffer; *Key; Key=NewKey )
			{
				NewKey = Key + appStrlen(Key) + 1;
				TCHAR* Value=appStrchr(Key,'=');
				if( Value )
				{
					*Value++ = 0;
					GConfig->SetString( Class->GetPathName(), Key, Value, *Class->ClassConfigName );
				}
			}
		}

		for( TObjectIterator<UClass> It; It; ++It )
			if( It->IsChildOf(Class) )
				It->GetDefaultObject()->LoadConfig( 1 );

		for( TObjectIterator<UObject> It2; It2; ++It2 )
		{
			if( It2->IsA(Class) )
			{
				It2->LoadConfig( 1 );
				It2->PostEditChange();
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	UObject COM-style interface.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101517D0
DWORD STDCALL UObject::QueryInterface( const FGuid& RefIID, void** InterfacePtr )
{
	*InterfacePtr = NULL;
	return 0;
}

// FUNCTION: CORE 0x101517E0
DWORD STDCALL UObject::AddRef()
{
	return 0;
}

// FUNCTION: CORE 0x101517F0
DWORD STDCALL UObject::Release()
{
	return 0;
}

/*-----------------------------------------------------------------------------
	Finding objects.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10151800
UObject* UObject::GetIndexedObject( INT Index )
{
	guardSlow(UObject::GetIndexedObject);
	if( Index>=0 && Index<GObjObjects.Num() )
		return GObjObjects(Index);
	else
		return NULL;
	unguardSlow;
}

// Finds an object by class, outer and name ("Package.Group.Name" resolves
// through the outers). ANY_PACKAGE searches every object.
// FUNCTION: CORE 0x10151820
UObject* UObject::StaticFindObject( UClass* ObjectClass, UObject* InObjectPackage, const TCHAR* InName, UBOOL ExactClass )
{
	guard(UObject::StaticFindObject);

	UObject* ObjectPackage = InObjectPackage!=ANY_PACKAGE ? InObjectPackage : NULL;
	if( !ResolveName( ObjectPackage, InName, 0, 0 ) )
		return NULL;

	// A name nobody has made cannot belong to an object.
	FName ObjectName( InName, FNAME_Find );
	if( ObjectName==NAME_None )
		return NULL;

	// The hash finds it when the outer is known.
	INT iHash = GetObjectHash( ObjectName, ObjectPackage ? ObjectPackage->GetIndex() : 0 );
	for( UObject* Hash=GObjHash[iHash]; Hash!=NULL; Hash=Hash->HashNext )
	{
		if
		(	(Hash->GetFName()==ObjectName)
		&&	(Hash->Outer==ObjectPackage)
		&&	(ObjectClass==NULL || (ExactClass ? Hash->GetClass()==ObjectClass : Hash->IsA(ObjectClass))) )
			return Hash;
	}

	// Otherwise every object is a candidate.
	if( InObjectPackage==ANY_PACKAGE )
	{
		for( TObjectIterator<UObject> It; It; ++It )
			if
			(	(It->GetFName()==ObjectName)
			&&	(ObjectClass==NULL || (ExactClass ? It->GetClass()==ObjectClass : It->IsA(ObjectClass))) )
				return *It;
	}

	return NULL;
	unguard;
}

// FUNCTION: CORE 0x10151A20
UObject* UObject::StaticFindObjectChecked( UClass* ObjectClass, UObject* ObjectParent, const TCHAR* InName, UBOOL ExactClass )
{
	guard(UObject::StaticFindObjectChecked);
	UObject* Result = StaticFindObject( ObjectClass, ObjectParent, InName, ExactClass );
	if( !Result )
		appErrorf
		(
			LocalizeError(TEXT("ObjectNotFound"),GPackage),
			ObjectClass->GetName(),
			ObjectParent==ANY_PACKAGE ? TEXT("Any") : ObjectParent ? ObjectParent->GetName() : TEXT("None"),
			InName
		);
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Object properties.
-----------------------------------------------------------------------------*/

// Fills an object's properties from Defaults (or its class's defaults),
// zeroes the rest, and constructs the properties that need it.
// FUNCTION: CORE 0x10151B10
void UObject::InitProperties( BYTE* Data, INT DataCount, UClass* DefaultsClass, BYTE* Defaults, INT DefaultsCount )
{
	guard(UObject::InitProperties);
#line 1117
	check(DataCount>=sizeof(UObject));
	INT Inited = sizeof(UObject);

	// Native classes have no defaults yet early in start-up.
	if( !Defaults && DefaultsClass && DefaultsClass->Defaults.Num() )
	{
		Defaults      = &DefaultsClass->Defaults(0);
		DefaultsCount =  DefaultsClass->Defaults.Num();
	}
	if( Defaults )
	{
		appMemcpy( Data+Inited, Defaults+Inited, DefaultsCount-Inited );
		Inited = DefaultsCount;
	}
	if( Inited<DataCount )
		appMemzero( Data+Inited, DataCount-Inited );

	if( DefaultsClass )
	{
		for( UProperty* P=DefaultsClass->ConstructorLink; P; P=P->ConstructorLinkNext )
		{
			if( P->Offset<DefaultsCount )
			{
				appMemzero( Data + P->Offset, P->GetSize() );
				P->CopyCompleteValue( Data + P->Offset, Defaults + P->Offset );
			}
		}
	}
	unguard;
}

// Frees what an object's properties own.
// FUNCTION: CORE 0x10151C90
void UObject::ExitProperties( BYTE* Data, UClass* Class )
{
	UProperty* P;
	guard(UObject::ExitProperties);
	for( P=Class->ConstructorLink; P; P=P->ConstructorLinkNext )
		P->DestroyValue( Data + P->Offset );
	unguardf(( TEXT("(%s)"), P->GetFullName() ));
}

// Makes this memory a class's default object.
// FUNCTION: CORE 0x10151D40
void UObject::InitClassDefaultObject( UClass* InClass )
{
	guard(UObject::InitClassDefaultObject);
	appMemset( this, 0, sizeof(UObject) );
	Class          = InClass;
	Index          = INDEX_NONE;
	*(void**)this  = *(void**)InClass;
	InitProperties( (BYTE*)this, InClass->GetPropertiesSize(), InClass->GetSuperClass(), NULL, 0 );
	unguard;
}

// Sets a property in a class's defaults, and optionally in every live
// object of the class.
// FUNCTION: CORE 0x10151DE0
void UObject::GlobalSetProperty( const TCHAR* Value, UClass* Class, UProperty* Property, INT Offset, UBOOL Immediate )
{
	guard(UObject::GlobalSetProperty);
	if( Immediate )
	{
		for( FObjectIterator It; It; ++It )
		{
			if( It->IsA(Class) )
			{
				Property->ImportText( Value, (BYTE*)*It + Offset, PPF_Localized );
				It->PostEditChange();
			}
		}
	}
	Property->ImportText( Value, &Class->Defaults(Offset), PPF_Localized );
	Class->GetDefaultObject()->SaveConfig();
	unguard;
}

/*-----------------------------------------------------------------------------
	Registration.
-----------------------------------------------------------------------------*/

// Gives an object made by a native constructor its real outer and name,
// which were kept as strings until the name table existed.
// FUNCTION: CORE 0x10151F90
void UObject::Register()
{
	guard(UObject::Register);
#line 1234
	check(GObjInitialized);

	const TCHAR* InOuter = *(const TCHAR**)&Outer;
	const TCHAR* InName  = *(const TCHAR**)&Name;
	Outer        = CreatePackage( NULL, InOuter );
	Name         = InName;
	_LinkerIndex = INDEX_NONE;

	if( Outer==NULL )
		appErrorf( TEXT("Autoregistered object %s is unpackaged"), GetFullName() );
	if( GetFName()==NAME_None )
		appErrorf( TEXT("Autoregistered object %s has invalid name"), GetFullName() );
	if( StaticFindObject( NULL, GetOuter(), GetName() ) )
		appErrorf( TEXT("Autoregistered object %s already exists"), GetFullName() );

	AddObject( INDEX_NONE );
	unguard;
}

// FUNCTION: CORE 0x101520E0
void UObject::LanguageChange()
{
	guard(UObject::LanguageChange);
	LoadLocalized();
	unguard;
}

/*-----------------------------------------------------------------------------
	Starting up and shutting down.
-----------------------------------------------------------------------------*/

// Sends a value below Max through SerializeBits a bit at a time. Nothing
// calls it; it was left in as a test of bit serialization.
// FUNCTION: CORE 0x10152160
void TestSerializeInt( FArchive& Ar, DWORD& Value, DWORD Max )
{
	DWORD NewValue=0;
	for( DWORD Mask=1; NewValue+Mask<Max && Mask; Mask*=2 )
	{
		BYTE B = ((Value&Mask)!=0);
		Ar.SerializeBits( &B, 1 );
		if( B )
			NewValue |= Mask;
	}
	Value = NewValue;
}

// Starts the object system: the hash, the native classes, the transient
// package and the package remapping table.
// FUNCTION: CORE 0x101521D0
void UObject::StaticInit()
{
	guard(UObject::StaticInit);
	GObjNoRegister = 1;

	// The type sizes the serialization code relies on.
	check(sizeof(BYTE)==1);
	check(sizeof(SBYTE)==1);
	check(sizeof(_WORD)==2);
	check(sizeof(DWORD)==4);
	check(sizeof(QWORD)==8);
	check(sizeof(ANSICHAR)==1);
	check(sizeof(UNICHAR)==2);
	check(sizeof(SWORD)==2);
	check(sizeof(INT)==4);
	check(sizeof(SQWORD)==8);
	check(sizeof(UBOOL)==4);
	check(sizeof(FLOAT)==4);
	check(sizeof(DOUBLE)==8);
	check(ENGINE_MIN_NET_VERSION<=ENGINE_VERSION);

	// Development switches.
	GCheckConflicts = ParseParam( appCmdLine(), TEXT("CONFLICTS") );
	GNoGC           = ParseParam( appCmdLine(), TEXT("NOGC") );

	for( INT i=0; i<ARRAY_COUNT(GObjHash); i++ )
		GObjHash[i] = NULL;
	GObjInitialized = 1;

	// Register the native classes made so far.
	ProcessRegistrants();

	// The package for objects that are never saved.
	GObjTransientPkg = new( NULL, TEXT("Transient") )UPackage;
	GObjTransientPkg->AddToRoot();

	// Packages that were renamed: references to the second load the first.
	GObjPackageRemap = new TMultiMap<FName,FName>;
	GObjPackageRemap->Add( TEXT("UnrealI"), TEXT("UnrealShare") );

	debugf( NAME_Init, TEXT("Object subsystem initialized") );
	unguard;
}

// Registers every object waiting on the auto-register list. Registering
// can load DLLs that add to the list, so only the outermost call works it.
// FUNCTION: CORE 0x10152480
void UObject::ProcessRegistrants()
{
	guard(UObject::ProcessRegistrants);
	if( ++GObjRegisterCount==1 )
	{
		for( ; GAutoRegister; GAutoRegister=*(UObject**)&GAutoRegister->_LinkerIndex )
			GObjRegistrants.AddItem( GAutoRegister );
		for( INT i=0; i<GObjRegistrants.Num(); i++ )
			GObjRegistrants(i)->ConditionalRegister();
		GObjRegistrants.Empty();
#line 1350
		check(!GAutoRegister);
	}
	GObjRegisterCount--;
	unguard;
}

// Shuts the object system down, destroying every object.
// FUNCTION: CORE 0x101525C0
void UObject::StaticExit()
{
	guard(UObject::StaticExit);
#line 1372
	check(GObjLoaded.Num()==0);
#line 1373
	check(GObjRegistrants.Num()==0);
#line 1374
	check(!GAutoRegister);

	GObjTransientPkg->RemoveFromRoot();

	// Nothing is reachable any more, objects or names.
	for( FObjectIterator It; It; ++It )
		It->SetFlags( RF_Unreachable | RF_TagGarbage );
	for( INT i=0; i<FName::GetMaxNames(); i++ )
		if( FName::GetEntry(i) )
			FName::GetEntry(i)->Flags |= RF_Unreachable;

	GExitPurge = 1;
	PurgeGarbage();
	GObjObjects.Empty();

	// Free the tables so the leak report is clean.
	GObjLoaded		.Empty();
	GObjObjects		.Empty();
	GObjAvailable	.Empty();
	GObjLoaders		.Empty();
	GObjRoot		.Empty();
	GObjRegistrants	.Empty();
	GObjPreferences	.Empty();
	GObjDrivers		.Empty();
	delete GObjPackageRemap;

	GObjInitialized = 0;
	debugf( NAME_Exit, TEXT("Object subsystem successfully closed.") );
	unguard;
}

// FUNCTION: CORE 0x10152830
void UObject::StaticTick()
{
	guard(UObject::StaticTick);
#line 1446
	check(GObjBeginLoadCount==0);

	// Two natives registered under one number.
	extern INT GNativeDuplicate;
	if( GNativeDuplicate )
		appErrorf( TEXT("Duplicate native registered: %i"), GNativeDuplicate );
	unguard;
}

// FUNCTION: CORE 0x101528E0
void UObject::ConditionalShutdownAfterError()
{
	if( !(GetFlags() & RF_ErrorShutdown) )
	{
		SetFlags( RF_ErrorShutdown );
		try
		{
			ShutdownAfterError();
		}
		catch( ... )
		{
			debugf( NAME_Exit, TEXT("Double fault in object ShutdownAfterError") );
		}
	}
}

// FUNCTION: CORE 0x10152950
void UObject::StaticShutdownAfterError()
{
	guard(UObject::StaticShutdownAfterError);
	if( GObjInitialized )
	{
		static UBOOL Shutdown=0;
		if( Shutdown )
			return;
		Shutdown = 1;
		debugf( NAME_Exit, TEXT("Executing UObject::StaticShutdownAfterError") );
		try
		{
			for( INT i=0; i<GObjObjects.Num(); i++ )
				if( GObjObjects(i) )
					GObjObjects(i)->ConditionalShutdownAfterError();
		}
		catch( ... )
		{
			debugf( NAME_Exit, TEXT("Double fault in object manager ShutdownAfterError") );
		}
	}
	unguard;
}

// Loads the DLL that holds a top-level package's native code, if there is
// one, and registers its classes.
// FUNCTION: CORE 0x10152A30
void UObject::BindPackage( UPackage* Package )
{
	guard(UPackage::BindPackage);
	if( !Package->DllHandle && !Package->GetOuter() && !Package->AttemptedBind )
	{
		TCHAR Temp[256];
		appSprintf( Temp, TEXT("%s%s"), appBaseDir(), Package->GetName() );
		Package->AttemptedBind = 1;
		GObjNoRegister = 0;
		Package->DllHandle = appGetDllHandle( Temp );
		GObjNoRegister = 1;
		if( Package->DllHandle )
		{
			debugf( NAME_Log, TEXT("Bound to %s%s"), Package->GetName(), DLLEXT );
			ProcessRegistrants();
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Archives the object console commands use.
-----------------------------------------------------------------------------*/

// Adds up the memory an object reports through CountBytes.
class FArchiveCountMem : public FArchive
{
public:
	FArchiveCountMem( UObject* Src )
	:	Num( 0 )
	,	Max( 0 )
	{
		Src->Serialize( *this );
	}
	SIZE_T GetNum()
	{
		return Num;
	}
	SIZE_T GetMax()
	{
		return Max;
	}
	void CountBytes( SIZE_T InNum, SIZE_T InMax )
	{
		Num += InNum;
		Max += InMax;
	}
protected:
	SIZE_T Num, Max;
};

// Lists what an object refers to outside its own package, leaving out
// the packages in Exclude.
class FArchiveShowReferences : public FArchive
{
public:
	FArchiveShowReferences( FOutputDevice& InAr, UObject* InOuter, UObject* InObj, TArray<UObject*>& InExclude )
	:	DidRef	( 0 )
	,	Ar		( InAr )
	,	Parent	( InOuter )
	,	Obj		( InObj )
	,	Exclude	( InExclude )
	{
		Obj->Serialize( *this );
	}
	UBOOL DidRef;
private:
	FArchive& operator<<( UObject*& Obj )
	{
		guard(FArchiveShowReferences<<Obj);
		if( Obj && Obj->GetOuter()!=Parent )
		{
			INT i;
			for( i=0; i<Exclude.Num(); i++ )
				if( Exclude(i)==Obj->GetOuter() )
					break;
			if( i==Exclude.Num() )
			{
				if( !DidRef )
					Ar.Logf( TEXT("   %s references:"), Obj->GetFullName() );
				Ar.Logf( TEXT("      %s"), Obj->GetFullName() );
				DidRef = 1;
			}
		}
		return *this;
		unguard;
	}
	FOutputDevice&		Ar;
	UObject*			Parent;
	UObject*			Obj;
	TArray<UObject*>&	Exclude;
};

// Counts the references one object holds to another.
class FArchiveFindCulprit : public FArchive
{
public:
	FArchiveFindCulprit( UObject* InFind, UObject* Src )
	:	Find( InFind )
	,	Count( 0 )
	{
		Src->Serialize( *this );
	}
	INT GetCount()
	{
		return Count;
	}
	FArchive& operator<<( UObject*& Obj )
	{
		if( Obj==Find )
			Count++;
		return *this;
	}
protected:
	UObject* Find;
	INT      Count;
};

// How an object was first reached from the root set: by which object,
// and how many references deep.
struct FTraceRouteRecord
{
	INT      Depth;
	UObject* Referencer;
	FTraceRouteRecord( INT InDepth, UObject* InReferencer )
	:	Depth		( InDepth )
	,	Referencer	( InReferencer )
	{}
};

// Walks the object graph from the root set, depth first, keeping the
// shallowest route to each object it meets.
class FArchiveTraceRoute : public FArchive
{
public:
	static TArray<UObject*> FindShortestRootPath( UObject* Obj )
	{
		guard(FArchiveTraceRoute::FindShortestRootPath);
		TMap<UObject*,FTraceRouteRecord> Routes;
		FArchiveTraceRoute Rt( Routes );
		TArray<UObject*> Result;
		if( Routes.Find(Obj) )
		{
			Result.AddItem( Obj );
			for( ; ; )
			{
				FTraceRouteRecord* Rec = Routes.Find(Obj);
				if( Rec->Depth==0 )
					break;
				Obj = Rec->Referencer;
				Result.Insert( 0 );
				Result(0) = Obj;
			}
		}
		return Result;
		unguard;
	}
private:
	FArchiveTraceRoute( TMap<UObject*,FTraceRouteRecord>& InRoutes )
	:	Routes	( InRoutes )
	,	Depth	( 0 )
	,	Prev	( NULL )
	{
		// Each object is followed once; the tag marks the unvisited.
		{for( FObjectIterator It; It; ++It )
			It->SetFlags( RF_TagExp );}
		UObject::SerializeRootSet( *this, RF_Native, 0 );
		{for( FObjectIterator It; It; ++It )
			It->ClearFlags( RF_TagExp );}
	}
	FArchive& operator<<( UObject*& Obj )
	{
		if( Obj )
		{
			FTraceRouteRecord* Rec = Routes.Find( Obj );
			if( !Rec || Depth<Rec->Depth )
				Routes.Set( Obj, FTraceRouteRecord(Depth,Prev) );
		}
		if( Obj && (Obj->GetFlags() & RF_TagExp) )
		{
			Obj->ClearFlags( RF_TagExp );
			UObject* SavedPrev = Prev;
			Prev = Obj;
			Depth++;
			Obj->Serialize( *this );
			Depth--;
			Prev = SavedPrev;
		}
		return *this;
	}
	TMap<UObject*,FTraceRouteRecord>& Routes;
	INT			Depth;
	UObject*	Prev;
};

// Logs the class tree below Class.
// FUNCTION: CORE 0x10153EB0
static void ShowClasses( UClass* Class, FOutputDevice& Ar, int Indent )
{
	Ar.Logf( TEXT("%s%s"), appSpc(Indent), Class->GetName() );
	for( TObjectIterator<UClass> It; It; ++It )
		if( It->GetSuperClass()==Class )
			ShowClasses( *It, Ar, Indent+2 );
}

// Memory used by the objects of one class.
struct FItem
{
	UClass*	Class;
	INT		Count;
	SIZE_T	Num, Max;
	FItem( UClass* InClass=NULL )
	:	Class( InClass ), Count( 0 ), Num( 0 ), Max( 0 )
	{}
	void Add( FArchiveCountMem& Ar )
	{
		Count++;
		Num += Ar.GetNum();
		Max += Ar.GetMax();
	}
};

// Memory used by one object.
struct FSubItem
{
	UObject* Object;
	SIZE_T   Num, Max;
	FSubItem( UObject* InObject, SIZE_T InNum, SIZE_T InMax )
	:	Object( InObject ), Num( InNum ), Max( InMax )
	{}
};

// Largest first.
// FUNCTION: CORE 0x10153FB0
static INT CDECL CompareSubItems( const FSubItem* A, const FSubItem* B )
{
	return B->Max - A->Max;
}

// Largest first.
// FUNCTION: CORE 0x10153FD0
static INT CDECL CompareItems( const FItem* A, const FItem* B )
{
	return B->Max - A->Max;
}

/*-----------------------------------------------------------------------------
	Console commands.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10152B50
UBOOL UObject::StaticExec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UObject::StaticExec);
	const TCHAR *Str = Cmd;
	if( ParseCommand(&Str,TEXT("MEM")) )
	{
		GMalloc->DumpAllocs();
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("DUMPNATIVES")) )
	{
		for( INT i=0; i<EX_Max; i++ )
			if( GNatives[i]==&UObject::execUndefined )
				debugf( TEXT("Native index %i is available"), i );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("GET")) )
	{
		// GET class property: a property's default value.
		TCHAR ClassName[256], PropertyName[256];
		UClass* Class;
		UProperty* Property;
		if
		(	ParseToken( Str, ClassName, ARRAY_COUNT(ClassName), 1 )
		&&	(Class=FindObject<UClass>( ANY_PACKAGE, ClassName))!=NULL )
		{
			if
			(	ParseToken( Str, PropertyName, ARRAY_COUNT(PropertyName), 1 )
			&&	(Property=FindField<UProperty>( Class, PropertyName))!=NULL )
			{
				TCHAR Temp[256]=TEXT("");
				if( Class->Defaults.Num() )
					Property->ExportText( 0, Temp, &Class->Defaults(0), &Class->Defaults(0), PPF_Localized );
				Ar.Log( Temp );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Unrecognized property %s"), PropertyName );
		}
		else Ar.Logf( NAME_ExecWarning, TEXT("Unrecognized class %s"), ClassName );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("SET")) )
	{
		// SET class property value: sets it everywhere.
		TCHAR ClassName[256], PropertyName[256];
		UClass* Class;
		UProperty* Property;
		if
		(	ParseToken( Str, ClassName, ARRAY_COUNT(ClassName), 1 )
		&&	(Class=FindObject<UClass>( ANY_PACKAGE, ClassName))!=NULL )
		{
			if
			(	ParseToken( Str, PropertyName, ARRAY_COUNT(PropertyName), 1 )
			&&	(Property=FindField<UProperty>( Class, PropertyName))!=NULL )
			{
				while( *Str==' ' )
					Str++;
				GlobalSetProperty( Str, Class, Property, Property->Offset, 1 );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Unrecognized property %s"), PropertyName );
		}
		else Ar.Logf( NAME_ExecWarning, TEXT("Unrecognized class %s"), ClassName );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("OBJ")) )
	{
		if( ParseCommand(&Str,TEXT("GARBAGE")) )
		{
			// Collect even when -nogc is on.
			UBOOL GSavedNoGC = GNoGC;
			GNoGC = 0;
			CollectGarbage( RF_Native | (GIsEditor ? RF_Standalone : 0) );
			GNoGC = GSavedNoGC;
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("MARK")) )
		{
			debugf( TEXT("Marking objects") );
			for( FObjectIterator It; It; ++It )
				It->SetFlags( RF_Marked );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("MARKCHECK")) )
		{
			debugf( TEXT("Unmarked objects:") );
			for( FObjectIterator It; It; ++It )
				if( !(It->GetFlags() & RF_Marked) )
					debugf( TEXT("%s"), It->GetFullName() );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("REFS")) )
		{
			// Who refers to an object, and how the root set reaches it.
			UClass* Class;
			UObject* Object;
			if
			(	ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE )
			&&	ParseObject( Str, TEXT("NAME="), Class, Object, ANY_PACKAGE ) )
			{
				Ar.Logf( TEXT("") );
				Ar.Logf( TEXT("Referencers of %s:"), Object->GetFullName() );
				for( FObjectIterator It; It; ++It )
				{
					FArchiveFindCulprit ArFind( Object, *It );
					if( ArFind.GetCount() )
						Ar.Logf( TEXT("   %s"), It->GetFullName() );
				}
				Ar.Logf( TEXT("") );
				Ar.Logf( TEXT("Shortest reachability from root to %s:"), Object->GetFullName() );
				TArray<UObject*> Rt = FArchiveTraceRoute::FindShortestRootPath( Object );
				for( INT i=0; i<Rt.Num(); i++ )
					Ar.Logf( TEXT("   %s%s"), Rt(i)->GetFullName(), i!=0 ? TEXT("") : (Rt(i)->GetFlags()&RF_Native) ? TEXT(" (native)") : TEXT(" (root)") );
				if( !Rt.Num() )
					Ar.Logf( TEXT("   (Object is not currently rooted)") );
				Ar.Logf( TEXT("") );
			}
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("HASH")) )
		{
			// The counts are worked out but not printed.
			FName::DisplayHash( Ar );
			INT ObjCount=0, HashCount=0;
			for( FObjectIterator It; It; ++It )
				ObjCount++;
			for( INT i=0; i<ARRAY_COUNT(GObjHash); i++ )
			{
				INT c=0;
				for( UObject* Hash=GObjHash[i]; Hash; Hash=Hash->HashNext )
					c++;
				if( c )
					HashCount++;
			}
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("CLASSES")) )
		{
			ShowClasses( StaticClass(), Ar, 0 );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("DEPENDENCIES")) )
		{
			// What a package's objects refer to in other packages.
			UPackage* Pkg;
			if( ParseObject<UPackage>( Str, TEXT("PACKAGE="), Pkg, NULL ) )
			{
				TArray<UObject*> Exclude;
				for( INT i=0; i<16; i++ )
				{
					TCHAR Temp[32];
					appSprintf( Temp, TEXT("EXCLUDE%i="), i );
					FName F;
					if( Parse(Str,Temp,F) )
						Exclude.AddItem( CreatePackage(NULL,*F) );
				}
				Ar.Logf( TEXT("Dependencies of %s:"), Pkg->GetPathName() );
				for( FObjectIterator It; It; ++It )
					if( It->GetOuter()==Pkg )
						FArchiveShowReferences ArShowReferences( Ar, Pkg, *It, Exclude );
			}
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("LIST")) )
		{
			// Memory per object and per class, optionally filtered.
			Ar.Log( TEXT("Objects:") );
			Ar.Log( TEXT("") );
			UClass*   CheckType     = NULL;
			UPackage* CheckPackage  = NULL;
			UPackage* InsidePackage = NULL;
			ParseObject<UClass>  ( Str, TEXT("CLASS="  ), CheckType,     ANY_PACKAGE );
			ParseObject<UPackage>( Str, TEXT("PACKAGE="), CheckPackage,  NULL );
			ParseObject<UPackage>( Str, TEXT("INSIDE=" ), InsidePackage, NULL );
			TArray<FItem> List;
			TArray<FSubItem> Objects;
			FItem Total;
			for( FObjectIterator It; It; ++It )
			{
				if
				(	(CheckType     && It->IsA(CheckType))
				||	(CheckPackage  && It->GetOuter()==CheckPackage)
				||	(InsidePackage && It->IsIn(InsidePackage))
				||	(!CheckType && !CheckPackage && !InsidePackage) )
				{
					FArchiveCountMem Count( *It );
					INT i;
					for( i=0; i<List.Num(); i++ )
						if( List(i).Class==It->GetClass() )
							break;
					if( i==List.Num() )
						i = List.AddItem( FItem(It->GetClass()) );
					if( CheckType || CheckPackage || InsidePackage )
						new(Objects)FSubItem( *It, Count.GetNum(), Count.GetMax() );
					List(i).Add( Count );
					Total.Add( Count );
				}
			}

			// Each line goes to the log as well.
			if( Objects.Num() )
			{
				appQsort( &Objects(0), Objects.Num(), sizeof(Objects(0)), (QSORT_COMPARE)CompareSubItems );
				Ar.Logf( TEXT("%60s % 10s % 10s"), TEXT("Object"), TEXT("NumBytes"), TEXT("MaxBytes") );
				debugf( TEXT("%60s % 10s % 10s"), TEXT("Object"), TEXT("NumBytes"), TEXT("MaxBytes") );
				for( INT i=0; i<Objects.Num(); i++ )
				{
					Ar.Logf( TEXT("%60s % 10i % 10i"), Objects(i).Object->GetFullName(), Objects(i).Num, Objects(i).Max );
					debugf( TEXT("%60s % 10i % 10i"), Objects(i).Object->GetFullName(), Objects(i).Num, Objects(i).Max );
				}
				Ar.Log( TEXT("") );
				debugf( TEXT("") );
			}
			if( List.Num() )
			{
				appQsort( &List(0), List.Num(), sizeof(List(0)), (QSORT_COMPARE)CompareItems );
				Ar.Logf( TEXT(" %30s % 6s % 10s  % 10s "), TEXT("Class"), TEXT("Count"), TEXT("NumBytes"), TEXT("MaxBytes") );
				debugf( TEXT(" %30s % 6s % 10s  % 10s "), TEXT("Class"), TEXT("Count"), TEXT("NumBytes"), TEXT("MaxBytes") );
				for( INT i=0; i<List.Num(); i++ )
				{
					Ar.Logf( TEXT(" %30s % 6i % 10iK % 10iK"), List(i).Class->GetName(), List(i).Count, List(i).Num/1024, List(i).Max/1024 );
					debugf( TEXT(" %30s % 6i % 10iK % 10iK"), List(i).Class->GetName(), List(i).Count, List(i).Num/1024, List(i).Max/1024 );
				}
				Ar.Log( TEXT("") );
				debugf( TEXT("") );
			}
			Ar.Logf( TEXT("%i Objects (%.3fM / %.3fM)"), Total.Count, Total.Num/1024.0/1024.0, Total.Max/1024.0/1024.0 );
			debugf( TEXT("%i Objects (%.3fM / %.3fM)"), Total.Count, Total.Num/1024.0/1024.0, Total.Max/1024.0/1024.0 );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("VFHASH")) )
		{
			Ar.Logf( TEXT("Class VfHashes:") );
			for( TObjectIterator<UState> It; It; ++It )
			{
				Ar.Logf( TEXT("%s:"), It->GetName() );
				for( INT i=0; i<UField::HASH_COUNT; i++ )
				{
					INT c=0;
					for( UField* F=It->VfHash[i]; F; F=F->HashNext )
						c++;
					Ar.Logf( TEXT("   %i: %i"), i, c );
				}
			}
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("LINKERS")) )
		{
			Ar.Logf( TEXT("Linkers:") );
			for( INT i=0; i<GObjLoaders.Num(); i++ )
			{
				ULinkerLoad* Linker = CastChecked<ULinkerLoad>( GObjLoaders(i) );
				INT NameSize = 0;
				for( INT j=0; j<Linker->NameMap.Num(); j++ )
					if( Linker->NameMap(j)!=NAME_None )
						NameSize += sizeof(FNameEntry) - (NAME_SIZE - appStrlen(*Linker->NameMap(j)) - 1) * sizeof(TCHAR);
				Ar.Logf
				(
					TEXT("%s (%s): Names=%i (%iK/%iK) Imports=%i (%iK) Exports=%i (%iK) Gen=%i Lazy=%i"),
					*Linker->Filename,
					Linker->LinkerRoot->GetFullName(),
					Linker->NameMap.Num(),
					Linker->NameMap.Num() * sizeof(FName) / 1024,
					NameSize / 1024,
					Linker->ImportMap.Num(),
					Linker->ImportMap.Num() * sizeof(FObjectImport) / 1024,
					Linker->ExportMap.Num(),
					Linker->ExportMap.Num() * sizeof(FObjectExport) / 1024,
					Linker->Summary.Generations.Num(),
					Linker->LazyLoaders.Num()
				);
			}
			return 1;
		}
		else return 0;
	}
	else if( ParseCommand(&Str,TEXT("GTIME")) )
	{
		debugf( TEXT("GTime = %f"), GTempDouble );
		return 1;
	}
	return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Loading packages.
-----------------------------------------------------------------------------*/

// Reports a load failure as LoadFlags ask: logged, thrown, fatal and/or
// shown as a warning.
// FUNCTION: CORE 0x10153FF0
void UObject::SafeLoadError( DWORD LoadFlags, const TCHAR* Error, const TCHAR* Fmt, ... )
{
	TCHAR TempStr[4096];
	GET_VARARGS( TempStr, ARRAY_COUNT(TempStr), Fmt );
	guard(UObject::SafeLoadError);
	if( !(LoadFlags & LOAD_Quiet)  ) debugf( NAME_Warning, TempStr );
	if(   LoadFlags & LOAD_Throw   ) appThrowf( TEXT("%s"), Error   );
	if(   LoadFlags & LOAD_NoFail  ) appErrorf( TEXT("%s"), TempStr );
	if( !(LoadFlags & LOAD_NoWarn) ) GWarn->Logf( TEXT("%s"), TempStr );
	unguard;
}

// Finds or makes the linker for a package, given the package, its file,
// or both.
// FUNCTION: CORE 0x101540F0
ULinkerLoad* UObject::GetPackageLinker
(
	UObject*		InOuter,
	const TCHAR*	InFilename,
	DWORD			LoadFlags,
	UPackageMap*	Sandbox,
	FGuid*			CompatibleGuid
)
{
	guard(UObject::GetPackageLinker);
#line 2076
	check(GObjBeginLoadCount);

	// A linker that is already open for the package.
	ULinkerLoad* Result = NULL;
	if( InOuter )
		for( INT i=0; i<GObjLoaders.Num() && !Result; i++ )
			if( GetLoader(i)->LinkerRoot==InOuter )
				Result = GetLoader( i );

	try
	{
		TCHAR NewFilename[256]=TEXT("");
		if( Result )
		{
			appStrcpy( NewFilename, TEXT("") );
		}
		else if( !InFilename )
		{
			// The file comes from the package's name.
			if( !InOuter )
				appThrowf( LocalizeError(TEXT("PackageResolveFailed"),GPackage) );
			if( !appFindPackageFile( InOuter->GetName(), CompatibleGuid, NewFilename ) )
			{
				// A package whose code is all in its DLL needs no file.
				if( (LoadFlags & LOAD_AllowDll) && InOuter->IsA(UPackage::StaticClass()) && ((UPackage*)InOuter)->DllHandle )
					return NULL;
				appThrowf( LocalizeError(TEXT("PackageNotFound"),GPackage), InOuter->GetName() );
			}
		}
		else
		{
			if( !appFindPackageFile( InFilename, CompatibleGuid, NewFilename ) )
				appThrowf( LocalizeError(TEXT("FileNotFound"),GPackage), InFilename );

			// The package is named after the file, without path or extension.
			TCHAR Tmp[256], *T=Tmp;
			appStrcpy( Tmp, InFilename );
			for( ; ; )
			{
				if( appStrchr(T,*PATH_SEPARATOR) )
					T = appStrchr(T,*PATH_SEPARATOR)+1;
				else if( appStrchr(T,'/') )
					T = appStrchr(T,'/')+1;
				else if( appStrchr(T,':') )
					T = appStrchr(T,':')+1;
				else
					break;
			}
			if( appStrchr(T,'.') )
				*appStrchr(T,'.') = 0;
			UPackage* FilenamePkg = CreatePackage( NULL, T );

			if( InOuter==NULL )
			{
				if( !FilenamePkg )
					appThrowf( LocalizeError(TEXT("FilenameToPackage"),GPackage), InFilename );
				InOuter = FilenamePkg;
				for( INT i=0; i<GObjLoaders.Num() && !Result; i++ )
					if( GetLoader(i)->LinkerRoot==InOuter )
						Result = GetLoader( i );
			}
			else if( InOuter!=FilenamePkg )
			{
				// Another file is replacing the package's contents.
				debugf( TEXT("New File, Existing Package (%s, %s)"), InOuter->GetFullName(), FilenamePkg->GetFullName() );
				ResetLoaders( InOuter, 0, 1 );
			}
		}

		// A network client may only load what the server allows.
		if( Sandbox && !Sandbox->SupportsPackage(InOuter) )
			appThrowf( LocalizeError(TEXT("Sandbox"),GPackage), InOuter->GetName() );

		if( !Result )
			Result = new( GetTransientPackage() )ULinkerLoad( InOuter, NewFilename, LoadFlags );

		if( CompatibleGuid && Result->Summary.Guid!=*CompatibleGuid )
			appThrowf( LocalizeError(TEXT("PackageVersion"),GPackage), InOuter->GetName() );
	}
	catch( const TCHAR* Error )
	{
		SafeLoadError( LoadFlags, Error, LocalizeError(TEXT("FailedLoad"),GPackage), InFilename ? InFilename : InOuter ? InOuter->GetName() : TEXT("NULL"), Error );
	}
	return Result;
	unguard;
}

// FUNCTION: CORE 0x10154560
UPackage* UObject::CreatePackage( UObject* InOuter, const TCHAR* InName )
{
	guard(UObject::CreatePackage);
	ResolveName( InOuter, InName, 1, 0 );
	UPackage* Result = FindObject<UPackage>( InOuter, InName );
	if( !Result )
		Result = new( InOuter, InName, RF_Public )UPackage;
	return Result;
	unguard;
}

// Turns "Package.Group.Name" into the outer and the last name, finding or
// making the packages on the way. "ini:Section.Key" and "usr:Section.Key"
// take the name from the system or user ini file first.
// FUNCTION: CORE 0x10154640
UBOOL UObject::ResolveName( UObject*& InPackage, const TCHAR*& InName, UBOOL Create, UBOOL Throw )
{
	guard(UObject::ResolveName);
#line 2194
	check(InName);

	UBOOL IsIni = appStrnicmp( InName, TEXT("ini:"), 4 )==0;
	UBOOL IsUsr = appStrnicmp( InName, TEXT("usr:"), 4 )==0;
	if( (IsIni || IsUsr) && appStrlen(InName)<1024 && appStrchr(InName,'.') )
	{
		// Everything after the last dot is the key.
		TCHAR Section[256];
		appStrcpy( Section, InName+4 );
		TCHAR* Key = Section;
		while( appStrchr(Key,'.') )
			Key = appStrchr(Key,'.')+1;
#line 2207
		check(Key!=Section);
		Key[-1] = 0;

		TCHAR* Result = appStaticString1024();
		if( !GConfig->GetString( Section, Key, Result, 1024, IsIni ? TEXT("System") : TEXT("User") ) )
		{
			if( Throw )
				appThrowf( LocalizeError(TEXT("ConfigNotFound"),GPackage), InName );
			return 0;
		}
		InName = Result;
	}

	// Each dotted part names the next outer.
	while( appStrchr(InName,'.') )
	{
		TCHAR PartialName[256];
		appStrcpy( PartialName, InName );
		*appStrchr( PartialName, '.' ) = 0;
		if( Create )
		{
			InPackage = CreatePackage( InPackage, PartialName );
		}
		else
		{
			UObject* NewPackage = FindObject<UPackage>( InPackage, PartialName );
			if( !NewPackage )
			{
				NewPackage = FindObject<UObject>( InPackage, PartialName );
				if( !NewPackage )
					return 0;
			}
			InPackage = NewPackage;
		}
		InName = appStrchr(InName,'.')+1;
	}
	return 1;
	unguard;
}

// Finds or loads an object. When loading fails, packages that were
// renamed are tried under their other names.
// FUNCTION: CORE 0x101548C0
UObject* UObject::StaticLoadObject( UClass* ObjectClass, UObject* InOuter, const TCHAR* InName, const TCHAR* Filename, DWORD LoadFlags, UPackageMap* Sandbox )
{
	guard(UObject::StaticLoadObject);
#line 2254
	check(ObjectClass);
#line 2255
	check(InName);

	UObject* Result=NULL;
	BeginLoad();
	try
	{
		// Objects load through the linker of their top-level package.
		ULinkerLoad* Linker = NULL;
		ResolveName( InOuter, InName, 1, 1 );
		while( InOuter && InOuter->GetOuter() )
			InOuter = InOuter->GetOuter();
		if( !(LoadFlags & LOAD_DisallowFiles) )
			Linker = GetPackageLinker( InOuter, Filename, LoadFlags | LOAD_Throw | LOAD_AllowDll, Sandbox, NULL );
		if( Linker )
			Result = Linker->Create( ObjectClass, InName, LoadFlags, 0 );
		if( !Result )
			Result = StaticFindObject( ObjectClass, InOuter, InName );
		if( !Result )
			appThrowf( LocalizeError(TEXT("ObjectNotFound"),GPackage), ObjectClass->GetName(), InOuter ? InOuter->GetPathName() : TEXT("None"), InName );
		EndLoad();
	}
	catch( const TCHAR* Error )
	{
		EndLoad();
		if( InOuter && !(LoadFlags & LOAD_NoRemap) && !Filename )
		{
			TArray<FName> Remaps;
			GObjPackageRemap->MultiFind( InOuter->GetFName(), Remaps );
			for( INT i=0; i<Remaps.Num(); i++ )
			{
				InOuter = CreatePackage( NULL, *Remaps(i) );
				Result  = StaticLoadObject( ObjectClass, InOuter, InName, Filename, LoadFlags | LOAD_NoRemap, Sandbox );
				if( Result )
					return Result;
			}
		}
		SafeLoadError( LoadFlags, Error, LocalizeError(TEXT("FailedLoadObject"),GPackage), ObjectClass->GetName(), InOuter ? InOuter->GetName() : TEXT("None"), InName, Error );
	}
	return Result;
	unguardf(( TEXT("(%s %s.%s %s)"), ObjectClass->GetPathName(), InOuter ? InOuter->GetPathName() : TEXT("None"), InName, Filename ? Filename : TEXT("NULL") ));
}

// Loads a class, checking it derives from BaseClass.
// FUNCTION: CORE 0x10154CD0
UClass* UObject::StaticLoadClass( UClass* BaseClass, UObject* InOuter, const TCHAR* InName, const TCHAR* Filename, DWORD LoadFlags, UPackageMap* Sandbox )
{
	guard(UObject::StaticLoadClass);
#line 2316
	check(BaseClass);
	try
	{
		UClass* Class = LoadObject<UClass>( InOuter, InName, Filename, LoadFlags | LOAD_Throw, Sandbox );
		if( Class && !Class->IsChildOf(BaseClass) )
			appThrowf( LocalizeError(TEXT("LoadClassMismatch"),GPackage), Class->GetFullName(), BaseClass->GetFullName() );
		return Class;
	}
	catch( const TCHAR* Error )
	{
		SafeLoadError( LoadFlags, Error, Error );
		return NULL;
	}
	unguard;
}

// Loads a whole package and returns it.
// FUNCTION: CORE 0x10154E00
UObject* UObject::LoadPackage( UObject* InOuter, const TCHAR* Filename, DWORD LoadFlags )
{
	guard(UObject::LoadPackage);
	UObject* Result;
	BeginLoad();
	try
	{
		ULinkerLoad* Linker = GetPackageLinker( InOuter, Filename ? Filename : InOuter->GetName(), LoadFlags | LOAD_Throw, NULL, NULL );
		if( !(LoadFlags & LOAD_Verify) )
			Linker->LoadAllObjects();
		Result = Linker->LinkerRoot;
		EndLoad();
	}
	catch( const TCHAR* Error )
	{
		EndLoad();
		SafeLoadError( LoadFlags, Error, LocalizeError(TEXT("FailedLoadPackage"),GPackage), Error );
		Result = NULL;
	}
	return Result;
	unguard;
}

// FUNCTION: CORE 0x10154F10
void UObject::VerifyLinker( ULinkerLoad* Linker )
{
	guard(UObject::VerifyLinker);
	Linker->Verify();
	unguard;
}

// Starts a load; loads nest, and only the outermost one finishes up.
// FUNCTION: CORE 0x10154F80
void UObject::BeginLoad()
{
	guard(UObject::BeginLoad);
	if( ++GObjBeginLoadCount==1 )
	{
#line 2382
		check(GObjLoaded.Num()==0);
#line 2383
		check(!GAutoRegister);
		for( INT i=0; i<GObjLoaders.Num(); i++ )
#line 2385
			check(GetLoader(i)->Success);
	}
	unguard;
}

// Ends a load. The outermost one loads everything that is still only
// created, post-loads it all, and lets go of the imports.
// FUNCTION: CORE 0x10155080
void UObject::EndLoad()
{
	guard(UObject::EndLoad);
#line 2396
	check(GObjBeginLoadCount>0);
	if( --GObjBeginLoadCount==0 )
	{
		try
		{
			guard(PreLoadObjects);
			debugfSlow( NAME_DevLoad, TEXT("Loading objects...") );
			for( INT i=0; i<GObjLoaded.Num(); i++ )
			{
				UObject* Obj = GObjLoaded(i);
				if( Obj->GetFlags() & RF_NeedLoad )
				{
#line 2415
					check(Obj->GetLinker());
					Obj->GetLinker()->Preload( Obj );
				}
			}
			unguard;

			// Post-loading must not load anything more.
			guard(PostLoadObjects);
			INT OriginalNum = GObjLoaded.Num();
			for( INT i=0; i<GObjLoaded.Num(); i++ )
				GObjLoaded(i)->ConditionalPostLoad();
#line 2427
			check(GObjLoaded.Num()==OriginalNum);
			GObjLoaded.Empty();
			unguard;

			// Imported objects may be destroyed before the next load; only
			// native ones are sure to stay.
			guard(DissociateImports);
			for( INT i=0; i<GObjLoaders.Num(); i++ )
			{
				for( INT j=0; j<GetLoader(i)->ImportMap.Num(); j++ )
				{
					FObjectImport& Import = GetLoader(i)->ImportMap(j);
					if( Import.XObject && !(Import.XObject->GetFlags() & RF_Native) )
						Import.XObject = NULL;
				}
			}
			unguard;
		}
		catch( const TCHAR* Error )
		{
			// Nothing can recover from a failure here.
			appErrorf( Error );
		}
	}
	unguard;
}

// Closes the linkers of a package (or all of them). DynamicOnly just
// detaches exports whose class is not runtime-static.
// FUNCTION: CORE 0x101552A0
void UObject::ResetLoaders( UObject* Pkg, UBOOL DynamicOnly, UBOOL ForceLazyLoad )
{
	guard(UObject::ResetLoaders);
	for( INT i=GObjLoaders.Num()-1; i>=0; i-- )
	{
		ULinkerLoad* Linker = CastChecked<ULinkerLoad>( GetLoader(i) );
		if( Pkg==NULL || Linker->LinkerRoot==Pkg )
		{
			if( DynamicOnly )
			{
				for( INT j=0; j<Linker->ExportMap.Num(); j++ )
				{
					UObject*& Object = Linker->ExportMap(j)._Object;
					if( Object && !(Object->GetClass()->ClassFlags & CLASS_RuntimeStatic) )
						Linker->DetachExport( j );
				}
			}
			else
			{
				if( ForceLazyLoad )
					Linker->DetachAllLazyLoaders( 1 );
				delete Linker;
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Saving packages.
-----------------------------------------------------------------------------*/

// The linker being saved, for the sort callbacks.
static ULinkerSave* GTempSave;

// Most used first: names, imports and exports are sorted by how often the
// package refers to them.
// FUNCTION: CORE 0x101553F0
INT CDECL LinkerNameSort( const void* A, const void* B )
{
	return GTempSave->MapName((FName*)B) - GTempSave->MapName((FName*)A);
}

// FUNCTION: CORE 0x10155430
INT CDECL LinkerImportSort( const void* A, const void* B )
{
	return GTempSave->MapObject(((FObjectImport*)B)->XObject) - GTempSave->MapObject(((FObjectImport*)A)->XObject);
}

// FUNCTION: CORE 0x10155480
INT CDECL LinkerExportSort( const void* A, const void* B )
{
	return GTempSave->MapObject(((FObjectExport*)B)->_Object) - GTempSave->MapObject(((FObjectExport*)A)->_Object);
}

// Tags the objects a package saves: those passed in and everything inside
// the package they lead to.
class FArchiveSaveTagExports : public FArchive
{
public:
	FArchiveSaveTagExports( UObject* InOuter )
	:	Parent( InOuter )
	{
		ArIsSaving = ArIsPersistent = 1;
	}
	FArchive& operator<<( UObject*& Obj )
	{
		guard(FArchiveSaveTagExports<<Obj);
		if( Obj && Obj->IsIn(Parent) && !(Obj->GetFlags() & (RF_Transient|RF_TagExp)) )
		{
			Obj->SetFlags( RF_TagExp );
			if( !(Obj->GetFlags() & RF_NotForEdit  ) ) Obj->SetFlags( RF_LoadForEdit   );
			if( !(Obj->GetFlags() & RF_NotForClient) ) Obj->SetFlags( RF_LoadForClient );
			if( !(Obj->GetFlags() & RF_NotForServer) ) Obj->SetFlags( RF_LoadForServer );

			// Its class and outer, then what it refers to.
			UClass*  Class  = Obj->GetClass();
			UObject* Parent = Obj->GetOuter();
			*this << Class << Parent;
			Obj->Serialize( *this );
		}
		return *this;
		unguard;
	}
	UObject* Parent;
};

// Tags what the saved objects refer to outside the package (the imports)
// and the names they use, counting uses for the sort.
class FArchiveSaveTagImports : public FArchive
{
public:
	DWORD ContextFlags;
	FArchiveSaveTagImports( ULinkerSave* InLinker, DWORD InContextFlags )
	:	ContextFlags( InContextFlags )
	,	Linker( InLinker )
	{
		ArIsSaving = ArIsPersistent = 1;
	}
	FArchive& operator<<( UObject*& Obj )
	{
		guard(FArchiveSaveTagImports<<Obj);
		if( Obj && !Obj->IsPendingKill() )
		{
			if( !(Obj->GetFlags() & RF_Transient) || (Obj->GetFlags() & RF_Public) )
			{
				Linker->ObjectIndices(Obj->GetIndex())++;
				if( !(Obj->GetFlags() & RF_TagExp) )
				{
					Obj->SetFlags( RF_TagImp );
					if( !(Obj->GetFlags() & RF_NotForEdit  ) ) Obj->SetFlags( RF_LoadForEdit   );
					if( !(Obj->GetFlags() & RF_NotForClient) ) Obj->SetFlags( RF_LoadForClient );
					if( !(Obj->GetFlags() & RF_NotForServer) ) Obj->SetFlags( RF_LoadForServer );
					UObject* Parent = Obj->GetOuter();
					if( Parent )
						*this << Parent;
				}
			}
		}
		return *this;
		unguard;
	}
	FArchive& operator<<( FName& Name )
	{
		Name.SetFlags( RF_TagExp | ContextFlags );
		Linker->NameIndices(Name.GetIndex())++;
		return *this;
	}
	ULinkerSave* Linker;
};

// Placeholders for names build 338 declared ahead of SavePackage and this
// file does not (see CorePrivate.h). With eight, the values SavePackage
// reloads after its try block come back in the original's order.
class FSymbolCountSave0; class FSymbolCountSave1; class FSymbolCountSave2; class FSymbolCountSave3;
class FSymbolCountSave4; class FSymbolCountSave5; class FSymbolCountSave6; class FSymbolCountSave7;

// Saves the objects of InOuter that have TopLevelFlags (and everything
// they lead to inside it) to Filename. Conform keeps the names and exports
// of an earlier version of the file in their places.
// FUNCTION: CORE 0x101554D0
UBOOL UObject::SavePackage( UObject* InOuter, UObject* Base, DWORD TopLevelFlags, const TCHAR* Filename, FOutputDevice* Error, ULinkerLoad* Conform )
{
	guard(UObject::SavePackage);
#line 2603
	check(InOuter);
#line 2604
	check(Filename);
	DWORD Time=0; clock(Time);

	// Saved packages may be downloaded by clients.
	if( Cast<UPackage>(InOuter) )
		Cast<UPackage>(InOuter)->PackageFlags |= PKG_AllowDownload;

	// Write to a temporary file in the same directory first.
	TCHAR TempFilename[256];
	appStrcpy( TempFilename, Filename );
	INT c = appStrlen(TempFilename);
	while( c>0 && TempFilename[c-1]!=PATH_SEPARATOR[0] && TempFilename[c-1]!='/' && TempFilename[c-1]!=':' )
		c--;
	TempFilename[c]=0;
	appStrcat( TempFilename, TEXT("Save.tmp") );

	GWarn->StatusUpdatef( 0, 0, LocalizeProgress(TEXT("Saving"),GPackage), Filename );
	UBOOL Success = 0;

	// A loader open on the package would conflict.
	ResetLoaders( InOuter, 0, 1 );

	guard(Untag);
	for( FObjectIterator It; It; ++It )
		It->ClearFlags( RF_TagImp | RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer );
	for( INT i=0; i<FName::GetMaxNames(); i++ )
		if( FName::GetEntry(i) )
			FName::GetEntry(i)->Flags &= ~(RF_TagImp | RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer);
	unguard;

	guard(TagExports);
	FArchiveSaveTagExports Ar( InOuter );
	if( Base )
		Ar << Base;
	for( FObjectIterator It; It; ++It )
	{
		if( (It->GetFlags() & TopLevelFlags) && It->IsIn(InOuter) )
		{
			UObject* Obj = *It;
			Ar << Obj;
		}
	}
	unguard;

	ULinkerSave* Linker = NULL;
	try
	{
		Linker = new ULinkerSave( InOuter, TempFilename );

		guard(TagImports);
		for( FObjectIterator It; It; ++It )
		{
			if( It->GetFlags() & RF_TagExp )
			{
				FArchiveSaveTagImports Ar( Linker, It->GetFlags() & RF_LoadContextFlags );
				It->Serialize( Ar );
				UClass* Class = It->GetClass();
				Ar << Class;
				if( It->IsIn(GetTransientPackage()) )
					appErrorf( LocalizeError(TEXT("TransientImport"),GPackage), It->GetFullName() );
			}
		}
		unguard;

		// The names of every saved and imported object, its outer and,
		// for imports, its class and the class's package.
		guard(ExportNames);
		for( FObjectIterator It; It; ++It )
		{
			if( It->GetFlags() & (RF_TagExp|RF_TagImp) )
			{
				It->GetFName().SetFlags( RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer );
				if( It->GetOuter() )
					It->GetOuter()->GetFName().SetFlags( RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer );
				if( It->GetFlags() & RF_TagImp )
				{
					It->Class->GetFName().SetFlags( RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer );
#line 2691
					check(It->Class->GetOuter());
					It->Class->GetOuter()->GetFName().SetFlags( RF_TagExp | RF_LoadForEdit | RF_LoadForClient | RF_LoadForServer );
					if( !(It->GetFlags() & RF_Public) )
						appThrowf( LocalizeError(TEXT("FailedSavePrivate"),GPackage), Filename, It->GetFullName() );
				}
				else debugfSlow( NAME_DevSave, TEXT("Saving %s"), It->GetFullName() );
			}
		}
		unguard;

		// The summary goes first and is written again at the end.
		guard(SaveSummary);
		if( Conform )
		{
			debugf( TEXT("Conformal save, relative to: %s, Generation %i"), *Conform->Filename, Conform->Summary.Generations.Num()+1 );
			Linker->Summary.Guid        = Conform->Summary.Guid;
			Linker->Summary.Generations = Conform->Summary.Generations;
		}
		else
		{
			Linker->Summary.Guid        = appCreateGuid();
			Linker->Summary.Generations = TArray<FGenerationInfo>();
		}
		new(Linker->Summary.Generations)FGenerationInfo( 0, 0 );
		*Linker << Linker->Summary;
		unguard;

		guard(BuildNameMap);
		Linker->Summary.NameOffset = Linker->Tell();
		for( INT i=0; i<FName::GetMaxNames(); i++ )
		{
			if( FName::GetEntry(i) )
			{
				FName Name( (EName)i );
				if( Name.GetFlags() & RF_TagExp )
					Linker->NameMap.AddItem( Name );
			}
		}
		unguard;

		// A conformed save keeps the old file's names in their old places
		// and sorts only what is new.
		guard(SortNames);
		GTempSave = Linker;
		INT FirstSort = 0;
		if( Conform )
		{
			for( INT i=0; i<Conform->NameMap.Num(); i++ )
			{
				INT Index = Linker->NameMap.FindItemIndex(Conform->NameMap(i));
				if( Conform->NameMap(i)==NAME_None || Index==INDEX_NONE )
				{
					Linker->NameMap.Add();
					Linker->NameMap.Last() = Linker->NameMap(i);
				}
				else Exchange( Linker->NameMap(i), Linker->NameMap(Index) );
				Linker->NameMap(i) = Conform->NameMap(i);
			}
			FirstSort = Conform->NameMap.Num();
		}
		appQsort( &Linker->NameMap(FirstSort), Linker->NameMap.Num()-FirstSort, sizeof(Linker->NameMap(0)), LinkerNameSort );
		unguard;

		guard(SaveNames);
		Linker->Summary.NameCount = Linker->NameMap.Num();
		for( INT i=0; i<Linker->NameMap.Num(); i++ )
		{
			*Linker << *FName::GetEntry( Linker->NameMap(i).GetIndex() );
			Linker->NameIndices(Linker->NameMap(i).GetIndex()) = i;
		}
		unguard;

		guard(BuildImportMap);
		for( FObjectIterator It; It; ++It )
			if( It->GetFlags() & RF_TagImp )
				new( Linker->ImportMap )FObjectImport( *It );
		Linker->Summary.ImportCount = Linker->ImportMap.Num();
		unguard;

		guard(SortImports);
		GTempSave = Linker;
		appQsort( &Linker->ImportMap(0), Linker->ImportMap.Num(), sizeof(Linker->ImportMap(0)), LinkerImportSort );
		unguard;

		guard(BuildExports);
		for( FObjectIterator It; It; ++It )
			if( It->GetFlags() & RF_TagExp )
				new( Linker->ExportMap )FObjectExport( *It );
		unguard;

		// Likewise a conformed save keeps the old exports where they were,
		// with empty slots for those that are gone.
		guard(SortExports);
		INT FirstSort = 0;
		if( Conform )
		{
			TArray<FObjectExport> Orig = Linker->ExportMap;
			Linker->ExportMap.Empty( Linker->ExportMap.Num() );
			TArray<BYTE> Used; Used.AddZeroed( Orig.Num() );
			TMap<FString,INT> Map;
			{for( INT i=0; i<Orig.Num(); i++ )
				Map.Set( Orig(i)._Object->GetFullName(), i );}
			{for( INT i=0; i<Conform->ExportMap.Num(); i++ )
			{
				INT* Find = Map.Find( Conform->GetExportFullName(i,Linker->LinkerRoot->GetPathName()) );
				if( Find )
				{
					new(Linker->ExportMap)FObjectExport( Orig(*Find) );
#line 2813
					check(Linker->ExportMap.Last()._Object == Orig(*Find)._Object);
					Used( *Find ) = 1;
				}
				else new(Linker->ExportMap)FObjectExport( NULL );
			}}
			FirstSort = Conform->ExportMap.Num();
			{for( INT i=0; i<Used.Num(); i++ )
				if( !Used(i) )
					new(Linker->ExportMap)FObjectExport( Orig(i) );}
		}
		appQsort( &Linker->ExportMap(FirstSort), Linker->ExportMap.Num()-FirstSort, sizeof(Linker->ExportMap(0)), LinkerExportSort );
		Linker->Summary.ExportCount = Linker->ExportMap.Num();
		unguard;

		// Exports are referred to as positive indices, imports as negative.
		guard(SetLinkerMappings);
		{for( INT i=0; i<Linker->ExportMap.Num(); i++ )
			if( Linker->ExportMap(i)._Object )
				Linker->ObjectIndices(Linker->ExportMap(i)._Object->GetIndex()) = i+1;}
		{for( INT i=0; i<Linker->ImportMap.Num(); i++ )
			Linker->ObjectIndices(Linker->ImportMap(i).XObject->GetIndex()) = -i-1;}
		unguard;

		guard(SaveExports);
		for( INT i=0; i<Linker->ExportMap.Num(); i++ )
		{
			FObjectExport& Export = Linker->ExportMap(i);
			if( Export._Object )
			{
				if( !Export._Object->IsA(UClass::StaticClass()) )
				{
					Export.ClassIndex = Linker->ObjectIndices(Export._Object->GetClass()->GetIndex());
#line 2856
					check(Export.ClassIndex!=0);
				}
				if( Export._Object->IsA(UStruct::StaticClass()) )
				{
					UStruct* Struct = (UStruct*)Export._Object;
					if( Struct->SuperField )
					{
						Export.SuperIndex = Linker->ObjectIndices(Struct->SuperField->GetIndex());
#line 2864
						check(Export.SuperIndex!=0);
					}
				}
				if( Export._Object->GetOuter()!=InOuter )
				{
#line 2871
					check(Export._Object->GetOuter()->IsIn(InOuter));
					Export.PackageIndex = Linker->ObjectIndices(Export._Object->GetOuter()->GetIndex());
#line 2873
					check(Export.PackageIndex>0);
				}
				Export.SerialOffset = Linker->Tell();
				Export._Object->Serialize( *Linker );
				Export.SerialSize = Linker->Tell() - Linker->ExportMap(i).SerialOffset;
			}
		}
		unguard;

		guard(SaveImportMap);
		Linker->Summary.ImportOffset = Linker->Tell();
		for( INT i=0; i<Linker->ImportMap.Num(); i++ )
		{
			FObjectImport& Import = Linker->ImportMap( i );
			if( Import.XObject->GetOuter() )
			{
#line 2894
				check(!Import.XObject->GetOuter()->IsIn(InOuter));
				Import.PackageIndex = Linker->ObjectIndices(Import.XObject->GetOuter()->GetIndex());
#line 2896
				check(Import.PackageIndex<0);
			}
			*Linker << Import;
		}
		unguard;

		guard(SaveExportMap);
		Linker->Summary.ExportOffset = Linker->Tell();
		for( INT i=0; i<Linker->ExportMap.Num(); i++ )
			*Linker << Linker->ExportMap( i );
		unguard;

		guard(RewriteSummary);
		GWarn->StatusUpdatef( 0, 0, TEXT("%s"), LocalizeProgress(TEXT("Closing"),GPackage) );
		Linker->Summary.Generations.Last().ExportCount = Linker->Summary.ExportCount;
		Linker->Summary.Generations.Last().NameCount   = Linker->Summary.NameCount;
		Linker->Seek( 0 );
		*Linker << Linker->Summary;
		unguard;

		Success = 1;
	}
	catch( const TCHAR* Msg )
	{
		GFileManager->Delete( TempFilename );
		Error->Logf( NAME_Warning, TEXT("%s"), Msg );
	}
	if( Linker )
	{
		delete Linker;
	}
	unclock(Time);
	debugf( NAME_Log, TEXT("Save=%f"), GSecondsPerCycle*1000*Time );
	if( Success )
	{
		// Replace the real file with the temporary one.
		debugf( NAME_Log, TEXT("Moving '%s' to '%s'"), TempFilename, Filename );
		if( !GFileManager->Move( Filename, TempFilename ) )
		{
			GFileManager->Delete( TempFilename );
			GWarn->Logf( LocalizeError(TEXT("SaveWarning"),GPackage), Filename );
			Success = 0;
		}
	}
	return Success;
	unguard;
}

/*-----------------------------------------------------------------------------
	Object system state.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10156EC0
UBOOL UObject::GetInitialized()
{
	return GObjInitialized;
}

// FUNCTION: CORE 0x10156ED0
UPackage* UObject::GetTransientPackage()
{
	return GObjTransientPkg;
}

// FUNCTION: CORE 0x10156EE0
ULinkerLoad* UObject::GetLoader( INT i )
{
	return (ULinkerLoad*)GObjLoaders(i);
}

// FUNCTION: CORE 0x10156EF0
void UObject::AddToRoot()
{
	guard(UObject::AddToRoot);
	GObjRoot.AddItem( this );
	unguard;
}

// FUNCTION: CORE 0x10156FA0
void UObject::RemoveFromRoot()
{
	guard(UObject::RemoveFromRoot);
	GObjRoot.RemoveItem( this );
	unguard;
}

/*-----------------------------------------------------------------------------
	Object name and hash.
-----------------------------------------------------------------------------*/

// The class's name with its trailing digits replaced by the next number
// that makes it unique in Parent.
// FUNCTION: CORE 0x101570A0
FName UObject::MakeUniqueObjectName( UObject* Parent, UClass* Class )
{
	guard(UObject::MakeUniqueObjectName);
#line 3009
	check(Class);
	TCHAR NewBase[NAME_SIZE], Result[NAME_SIZE];
	TCHAR TempIntStr[NAME_SIZE];

	appStrcpy( NewBase, Class->GetName() );
	TCHAR* End = NewBase + appStrlen(NewBase);
	while( End>NewBase && appIsDigit(End[-1]) )
		End--;
	*End = 0;

	do
	{
		appSprintf( TempIntStr, TEXT("%i"), Class->ClassUnique++ );
		appStrncpy( Result, NewBase, NAME_SIZE-appStrlen(TempIntStr)-1 );
		appStrcat( Result, TempIntStr );
	} while( StaticFindObject( NULL, Parent, Result ) );

	return Result;
	unguard;
}

// FUNCTION: CORE 0x10157210
void UObject::HashObject()
{
	guard(UObject::HashObject);
	INT iHash       = GetObjectHash( Name, Outer ? Outer->GetIndex() : 0 );
	HashNext        = GObjHash[iHash];
	GObjHash[iHash] = this;
	unguard;
}

// Takes the object out of the hash. The outer's index is passed in, since
// the outer may already be gone.
// FUNCTION: CORE 0x10157240
void UObject::UnhashObject( INT OuterIndex )
{
	guard(UObject::UnhashObject);
	INT       iHash   = GetObjectHash( Name, OuterIndex );
	UObject** Hash    = &GObjHash[iHash];
	INT       Removed = 0;
	while( *Hash!=NULL )
	{
		if( *Hash!=this )
			Hash = &(*Hash)->HashNext;
		else
		{
			*Hash = (*Hash)->HashNext;
			Removed++;
		}
	}
#line 3077
	check(Removed!=0);
#line 3078
	check(Removed==1);
	unguard;
}

// Puts the object in the object table, reusing a free slot if there is one.
// FUNCTION: CORE 0x10157310
void UObject::AddObject( INT InIndex )
{
	guard(UObject::AddObject);
	if( InIndex==INDEX_NONE )
	{
		if( GObjAvailable.Num() )
		{
			InIndex = GObjAvailable.Pop();
#line 3099
			check(GObjObjects(InIndex)==NULL);
		}
		else InIndex = GObjObjects.Add();
	}
	GObjObjects(InIndex) = this;
	Index = InIndex;
	HashObject();
	unguard;
}

/*-----------------------------------------------------------------------------
	Creating objects.
-----------------------------------------------------------------------------*/

// Gets memory for an object (or reuses Ptr, or an existing object of the
// same name and class) and sets up its UObject part and properties. The
// class's constructor is not run here.
// FUNCTION: CORE 0x101574A0
UObject* UObject::StaticAllocateObject
(
	UClass*			InClass,
	UObject*		InOuter,
	FName			InName,
	DWORD			InFlags,
	UObject*		InTemplate,
	FOutputDevice*	Error,
	UObject*		Ptr
)
{
	guard(UObject::StaticAllocateObject);
#line 3129
	check(Error);
#line 3130
	check(!InClass || InClass->ClassWithin);
#line 3131
	check(!InClass || InClass->ClassConstructor);

	if( !InClass )
	{
		Error->Logf( TEXT("Empty class for object %s"), *InName );
		return NULL;
	}
	if( InClass->GetIndex()==INDEX_NONE && GObjRegisterCount==0 )
	{
		Error->Logf( TEXT("Unregistered class for %s"), *InName );
		return NULL;
	}
	if( InClass->ClassFlags & CLASS_Abstract )
	{
		Error->Logf( LocalizeError(TEXT("Abstract"),GPackage), *InName, InClass->GetName() );
		return NULL;
	}
	if( !InOuter && InClass!=UPackage::StaticClass() )
	{
		InOuter = GObjTransientPkg;
		debugf( TEXT("ERROR: Trying to Allocate object '%s' that has no owner. Attaching to transient package."), InClass->GetName() );
	}
	if( InOuter && !InOuter->IsA(InClass->ClassWithin) )
	{
		Error->Logf( LocalizeError(TEXT("NotWithin"),GPackage), InClass->GetName(), *InName, InOuter->GetClass()->GetName(), InClass->ClassWithin->GetName() );
		return NULL;
	}

	if( InName==NAME_None )
		InName = MakeUniqueObjectName( InOuter, InClass );

	// With -conflicts, report objects of another class under the same name.
	if( GCheckConflicts && InName!=NAME_None )
		for( UObject* Hash=GObjHash[GetObjectHash(InName,InOuter ? InOuter->GetIndex() : 0)]; Hash!=NULL; Hash=Hash->HashNext )
			if( Hash->GetFName()==InName && Hash->Outer==InOuter && Hash->GetClass()!=InClass )
				debugf( NAME_Log, TEXT("CONFLICT: %s - %s"), Hash->GetFullName(), InClass->GetName() );

	UObject* Obj = StaticFindObject( InClass, InOuter, *InName );
	UClass*  Cls = Cast<UClass>( Obj );
	INT      Index = INDEX_NONE;
	UClass*  ClassWithin=NULL;
	DWORD    ClassFlags=0;
	void     (*ClassConstructor)(void*)=NULL;
	if( !Obj )
	{
		Obj = Ptr ? Ptr : (UObject*)appMalloc( InClass->GetPropertiesSize(), *InName );
	}
	else
	{
		// Replace the existing object in place, keeping its address and
		// index (and, for a class, its native information).
#line 3191
		check(!Ptr || Ptr==Obj);
		debugfSlow( NAME_DevReplace, TEXT("Replacing %s"), Obj->GetName() );
		if( Obj->GetClass()!=InClass )
			appErrorf( LocalizeError(TEXT("NoReplace"),GPackage), Obj->GetFullName(), InClass->GetName() );
		InFlags |= (Obj->GetFlags() & RF_Keep);
		Index    = Obj->Index;
		if( Cls )
		{
			ClassWithin      = Cls->ClassWithin;
			ClassFlags       = Cls->ClassFlags & CLASS_Abstract;
			ClassConstructor = Cls->ClassConstructor;
		}
		Obj->~UObject();
#line 3210
		check(GObjAvailable.Num() && GObjAvailable.Last()==Index);
		GObjAvailable.Pop();
	}

	if( InClass->ClassFlags & CLASS_Transient )
		InFlags |= RF_Transient;

	Obj->Index			= INDEX_NONE;
	Obj->HashNext		= NULL;
	Obj->StateFrame		= NULL;
	Obj->_Linker		= NULL;
	Obj->_LinkerIndex	= INDEX_NONE;
	Obj->Outer			= InOuter;
	Obj->ObjectFlags	= InFlags;
	Obj->Name			= InName;
	Obj->Class			= InClass;

	InitProperties( (BYTE*)Obj, InClass->GetPropertiesSize(), InClass, (BYTE*)InTemplate, InClass->GetPropertiesSize() );

	Obj->AddObject( Index );
#line 3234
	check(Obj->IsValid());

	if( InClass->ClassFlags & CLASS_PerObjectConfig )
	{
		Obj->LoadConfig();
		Obj->LoadLocalized();
	}

	if( Cls )
	{
		Cls->ClassWithin       = ClassWithin;
		Cls->ClassFlags       |= ClassFlags;
		Cls->ClassConstructor  = ClassConstructor;
	}
	return Obj;
	unguardf(( TEXT("(%s %s)"), InClass ? InClass->GetName() : TEXT("NULL"), *InName ));
}

// Allocates an object and runs its class's constructor on it.
// FUNCTION: CORE 0x10157AE0
UObject* UObject::StaticConstructObject
(
	UClass*			InClass,
	UObject*		InOuter,
	FName			InName,
	DWORD			InFlags,
	UObject*		InTemplate,
	FOutputDevice*	Error
)
{
	guard(UObject::StaticConstructObject);
#line 3270
	check(Error);
	UObject* Result = StaticAllocateObject( InClass, InOuter, InName, InFlags, InTemplate, Error );
	if( Result )
		(*InClass->ClassConstructor)( Result );
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Garbage collection.
-----------------------------------------------------------------------------*/

// Hands an archive the root set: GObjRoot and every object with one of
// KeepFlags and all of RequiredFlags.
// FUNCTION: CORE 0x10157BA0
void UObject::SerializeRootSet( FArchive& Ar, DWORD KeepFlags, DWORD RequiredFlags )
{
	guard(UObject::SerializeRootSet);
	Ar << GObjRoot;
	for( FObjectIterator It; It; ++It )
	{
		if
		(	(It->GetFlags() & KeepFlags)
		&&	(It->GetFlags() & RequiredFlags)==RequiredFlags )
		{
			UObject* Obj = *It;
			Ar << Obj;
		}
	}
	unguard;
}

// Marks everything unreachable, then clears the mark on what it is handed
// and, through Serialize, on everything that leads to.
class FArchiveTagUsed : public FArchive
{
public:
	FArchiveTagUsed()
	:	Context( NULL )
	{
		guard(FArchiveTagUsed::FArchiveTagUsed);
		GGarbageRefCount=0;
		for( FObjectIterator It; It; ++It )
			It->SetFlags( RF_Unreachable | RF_TagGarbage );
		for( INT i=0; i<FName::GetMaxNames(); i++ )
			if( FName::GetEntry(i) )
				FName::GetEntry(i)->Flags |= RF_Unreachable;
		unguard;
	}
private:
	FArchive& operator<<( UObject*& Obj )
	{
		guardSlow(FArchiveTagUsed<<Obj);
		GGarbageRefCount++;
		if( Obj && (Obj->GetFlags() & RF_EliminateObject) )
		{
			// References to it are cleared.
			Obj = NULL;
		}
		else if( Obj && (Obj->GetFlags() & RF_Unreachable) )
		{
			// Reached for the first time.
			guard(TestReach);
			Obj->ClearFlags( RF_Unreachable | RF_DebugSerialize );
			if( Obj->GetFlags() & RF_TagGarbage )
			{
				UObject* OriginalContext = Context;
				Context = Obj;
				Obj->Serialize( *this );
				if( !(Obj->GetFlags() & RF_DebugSerialize) )
					appErrorf( TEXT("%s failed to route Serialize"), Obj->GetFullName() );
				Context = OriginalContext;
			}
			else
			{
				debugfSlow( NAME_Log, TEXT("%s is referenced by %s"), Obj->GetFullName(), Context ? Context->GetFullName() : NULL );
			}
			unguardf(( TEXT("(%s)"), Obj->GetFullName() ));
		}
		return *this;
		unguardSlow;
	}
	FArchive& operator<<( FName& Name )
	{
		guardSlow(FArchiveTagUsed<<Name);
		Name.ClearFlags( RF_Unreachable );
		return *this;
		unguardSlow;
	}
	UObject* Context;
};

// Destroys and frees everything still marked unreachable, and the names
// nothing uses.
// FUNCTION: CORE 0x10157CE0
void UObject::PurgeGarbage()
{
	guard(UObject::PurgeGarbage);
	INT CountBefore=0, CountPurged=0;
	if( GNoGC )
	{
		debugf( NAME_Log, TEXT("Not purging garbage") );
		return;
	}
	debugf( NAME_Log, TEXT("Purging garbage") );

	// Destroy first, so nothing is freed while others still use it.
	guard(DispatchDestroys);
	for( INT i=0; i<GObjObjects.Num(); i++ )
	{
		guard(DispatchDestroy);
		CountBefore += (GObjObjects(i)!=NULL);
		if
		(	(GObjObjects(i))
		&&	(GObjObjects(i)->GetFlags() & RF_Unreachable)
		&&	(!(GObjObjects(i)->GetFlags() & RF_Native) || GExitPurge) )
		{
			debugfSlow( NAME_DevGarbage, TEXT("Garbage collected object %i: %s"), i, GObjObjects(i)->GetName() );
			GObjObjects(i)->ConditionalDestroy();
			CountPurged++;
		}
		unguardf(( TEXT("(%i: %s)"), i, GObjObjects(i)->GetName() ));
	}
	unguard;

	FName DeletedName;
	guard(DeleteGarbage);
	for( INT i=0; i<GObjObjects.Num(); i++ )
	{
		guard(DeleteObject);
		if
		(	(GObjObjects(i))
		&&	(GObjObjects(i)->GetFlags() & RF_Unreachable)
		&&	(!(GObjObjects(i)->GetFlags() & RF_Native)) )
		{
			DeletedName = GObjObjects(i)->GetFName();
			delete GObjObjects(i);
		}
		unguardf(( TEXT("(%i)"), i ));
	}
	unguardf(( TEXT("(%s)"), *DeletedName ));

	guard(Names);
	for( INT i=0; i<FName::GetMaxNames(); i++ )
	{
		FNameEntry* Name = FName::GetEntry(i);
		if
		(	(Name)
		&&	(Name->Flags & RF_Unreachable)
		&&	(!(Name->Flags & RF_Native)) )
		{
			debugfSlow( NAME_DevGarbage, TEXT("Garbage collected name %i: %s"), i, Name->Name );
			FName::DeleteEntry( i );
		}
	}
	unguard;

	debugf( TEXT("Garbage: objects: %i->%i; refs: %i"), CountBefore, CountBefore-CountPurged, GGarbageRefCount );
	unguard;
}

// Frees everything that has none of KeepFlags and is not reached from an
// object that does.
// FUNCTION: CORE 0x10158050
void UObject::CollectGarbage( DWORD KeepFlags )
{
	guard(UObject::CollectGarbage);
	debugf( NAME_Log, TEXT("Collecting garbage") );
	FArchiveTagUsed TagUsedAr;
	SerializeRootSet( TagUsedAr, KeepFlags, RF_TagGarbage );
	PurgeGarbage();
	unguard;
}

// Whether anything but Obj itself (and, if IgnoreReference, the reference
// passed in) keeps Obj alive.
// FUNCTION: CORE 0x10158100
UBOOL UObject::IsReferenced( UObject*& Obj, DWORD KeepFlags, UBOOL IgnoreReference )
{
	guard(UObject::RefCount);
	UObject* OriginalObj = Obj;
	if( IgnoreReference )
		Obj = NULL;

	FArchiveTagUsed TagUsedAr;
	OriginalObj->ClearFlags( RF_TagGarbage );
	SerializeRootSet( TagUsedAr, KeepFlags, RF_TagGarbage );

	Obj = OriginalObj;
	return (Obj->GetFlags() & RF_Unreachable)==0;
	unguard;
}

// Deletes Obj now if nothing refers to it.
// FUNCTION: CORE 0x101581B0
UBOOL UObject::AttemptDelete( UObject*& Obj, DWORD KeepFlags, UBOOL IgnoreReference )
{
	guard(UObject::AttemptDelete);
	if( !(Obj->GetFlags() & RF_Native) && !IsReferenced( Obj, KeepFlags, IgnoreReference ) )
	{
		PurgeGarbage();
		return 1;
	}
	else return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Importing and exporting.
-----------------------------------------------------------------------------*/

// Sets properties from "Name=Value" pairs, leaving UObject's own alone.
// FUNCTION: CORE 0x10158260
void UObject::ParseParms( const TCHAR* Parms )
{
	guard(ParseObjectParms);
	if( !Parms )
		return;
	for( TFieldIterator<UProperty> It(GetClass()); It; ++It )
	{
		if( It->GetOuter()!=UObject::StaticClass() )
		{
			FString Value;
			if( Parse(Parms,*(FString(It->GetName())+TEXT("=")),Value) )
				It->ImportText( *Value, (BYTE*)this + It->Offset, PPF_Localized );
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The driver and preferences registry.
-----------------------------------------------------------------------------*/

// Reads the [Public] sections of every .int file (in the current language
// where there is one) into the driver and preferences lists, and adds an
// entry for each language Core has a file for.
// FUNCTION: CORE 0x10158460
void UObject::CacheDrivers( UBOOL ForceRefresh )
{
	guard(UObject::CacheDrivers);
	TCHAR Buffer[32767];
	if( ForceRefresh || appStricmp(GObjCachedLanguage,UObject::GetLanguage())!=0 )
	{
		appStrcpy( GObjCachedLanguage, UObject::GetLanguage() );
		GObjPreferences.Empty();
		GObjDrivers.Empty();
		{for( INT i=0; i<GSys->Paths.Num(); i++ )
		{
			TCHAR Filename[256];
			appSprintf( Filename, TEXT("%s%s"), appBaseDir(), *GSys->Paths(i) );
			TCHAR* Tmp = appStrstr( Filename, TEXT("*.") );
			if( Tmp )
			{
				appSprintf( Tmp, TEXT("*.int") );
				TArray<FString> Files = GFileManager->FindFiles( Filename, 1, 0 );
				for( INT j=0; j<Files.Num(); j++ )
				{
					appSprintf( Tmp, TEXT("%s%s"), appBaseDir(), *Files(j) );
					TCHAR* End = Tmp + appStrlen( Tmp ) - 4;
					appSprintf( End, TEXT(".%s"), UObject::GetLanguage() );
					UBOOL Success = GConfig->GetSection( TEXT("Public"), Buffer, ARRAY_COUNT(Buffer), Tmp );
					if( !Success )
					{
						appSprintf( End, TEXT(".int") );
						Success = GConfig->GetSection( TEXT("Public"), Buffer, ARRAY_COUNT(Buffer), Tmp );
					}
					if( Success )
					{
						TCHAR* Next;
						for( TCHAR* Key=Buffer; *Key; Key=Next )
						{
							Next = Key + appStrlen(Key) + 1;
							TCHAR* Value = appStrchr( Key, '=' );
							if( Value )
							{
								// Key=(Name=Value,...), the brackets optional.
								*Value++ = 0;
								if( *Value=='(' )
									*Value++=0;
								if( *Value && Value[appStrlen(Value)-1]==')' )
									Value[appStrlen(Value)-1]=0;
								if( appStricmp(Key,TEXT("Object"))==0 )
								{
									FRegistryObjectInfo& Info = *new(GObjDrivers)FRegistryObjectInfo;
									Parse( Value, TEXT("Name="),        Info.Object      );
									Parse( Value, TEXT("Class="),       Info.Class       );
									Parse( Value, TEXT("MetaClass="),   Info.MetaClass   );
									Parse( Value, TEXT("Description="), Info.Description );
									Parse( Value, TEXT("Autodetect="),  Info.Autodetect  );
								}
								else if( appStricmp(Key,TEXT("Preferences"))==0 )
								{
									FPreferencesInfo& Info = *new(GObjPreferences)FPreferencesInfo;
									Parse    ( Value, TEXT("Caption="),   Info.Caption       );
									Parse    ( Value, TEXT("Parent="),    Info.ParentCaption );
									Parse    ( Value, TEXT("Class="),     Info.Class         );
									Parse    ( Value, TEXT("Category="),  Info.Category      );
									ParseUBOOL( Value, TEXT("Immediate="), Info.Immediate    );
									Info.Category.SetFlags( RF_Native );
								}
							}
						}
					}
				}
			}
		}}

		// Each Core.<language> file is a language the game can use.
		TArray<FString> CoreLangs = GFileManager->FindFiles( TEXT("Core.*"), 1, 0 );
		{for( INT i=0; i<CoreLangs.Num(); i++ )
		{
			FString Ext;
			if( CoreLangs(i).Split(FString(TEXT(".")),NULL,&Ext,1) )
			{
				Ext = FString(TEXT(".")) + Ext;
				if( Ext!=DLLEXT && Ext!=TEXT(".u") && Ext!=TEXT(".ilk") )
				{
					FRegistryObjectInfo& Info = *new(GObjDrivers)FRegistryObjectInfo;
					Info.Object    = appStrchr(*CoreLangs(i),'.')+1;
					Info.Class     = TEXT("Class");
					Info.MetaClass = ULanguage::StaticClass()->GetPathName();
				}
			}
		}}
	}
	unguard;
}

// More placeholders for names build 338 had ahead of this point (see the
// ones before SavePackage): any count from 16 to 28 puts GetRegistryObjects'
// two spilled pointers in the original's slots; this is the middle of that.
class FSymbolCountRegistry0; class FSymbolCountRegistry1; class FSymbolCountRegistry2; class FSymbolCountRegistry3;
class FSymbolCountRegistry4; class FSymbolCountRegistry5; class FSymbolCountRegistry6; class FSymbolCountRegistry7;
class FSymbolCountRegistry8; class FSymbolCountRegistry9; class FSymbolCountRegistry10; class FSymbolCountRegistry11;
class FSymbolCountRegistry12; class FSymbolCountRegistry13; class FSymbolCountRegistry14; class FSymbolCountRegistry15;
class FSymbolCountRegistry16; class FSymbolCountRegistry17; class FSymbolCountRegistry18; class FSymbolCountRegistry19;
class FSymbolCountRegistry20; class FSymbolCountRegistry21;

// The registered objects of a class (and, for classes, a metaclass).
// FUNCTION: CORE 0x10158C80
void UObject::GetRegistryObjects
(
	TArray<FRegistryObjectInfo>&	Results,
	UClass*							Class,
	UClass*							MetaClass,
	UBOOL							ForceRefresh
)
{
	guard(UObject::GetDriverClasses);
#line 3670
	check(Class);
#line 3671
	check(Class!=UClass::StaticClass() || MetaClass);
	CacheDrivers( ForceRefresh );
	const TCHAR* ClassName     = Class->GetName();
	const TCHAR* MetaClassName = MetaClass ? MetaClass->GetPathName() : TEXT("");
	for( INT i=0; i<GObjDrivers.Num(); i++ )
	{
		if
		(	appStricmp(*GObjDrivers(i).Class,     ClassName    )==0
		&&	appStricmp(*GObjDrivers(i).MetaClass, MetaClassName)==0 )
			new(Results)FRegistryObjectInfo(GObjDrivers(i));
	}
	unguard;
}

// The preferences pages under ParentCaption.
// FUNCTION: CORE 0x10158F60
void UObject::GetPreferences( TArray<FPreferencesInfo>& Results, const TCHAR* ParentCaption, UBOOL ForceRefresh )
{
	guard(UObject::GetPreferences);
	CacheDrivers( ForceRefresh );
	Results.Empty();
	for( INT i=0; i<GObjPreferences.Num(); i++ )
		if( appStricmp(*GObjPreferences(i).ParentCaption,ParentCaption)==0 )
			new(Results)FPreferencesInfo(GObjPreferences(i));
	unguard;
}

/*-----------------------------------------------------------------------------
	UTextBuffer.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10159180
UTextBuffer::UTextBuffer( const TCHAR* InText )
:	Text( InText )
{}

// Appends logged text.
// FUNCTION: CORE 0x10159230
void UTextBuffer::Serialize( const TCHAR* Data, EName Event )
{
	guard(UTextBuffer::Serialize);
	Text += (TCHAR*)Data;
	unguardobj;
}

// FUNCTION: CORE 0x10159350
void UTextBuffer::Serialize( FArchive& Ar )
{
	guard(UTextBuffer::Serialize);
	Super::Serialize(Ar);
	Ar << Pos << Top << Text;
	unguardobj;
}
IMPLEMENT_CLASS(UTextBuffer);

/*-----------------------------------------------------------------------------
	UEnum.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101594A0
UEnum::UEnum( UEnum* InSuperEnum )
:	UField( InSuperEnum )
{}

// FUNCTION: CORE 0x101594D0
void UEnum::Serialize( FArchive& Ar )
{
	guard(UEnum::Serialize);
	Super::Serialize(Ar);
	Ar << Names;
	unguardobj;
}
IMPLEMENT_CLASS(UEnum);

/*-----------------------------------------------------------------------------
	Compact indices.
-----------------------------------------------------------------------------*/

// Writes an index in one to five bytes: the first holds the sign, six
// bits and a "more" flag; the others seven bits and a "more" flag each.
// Memory archives take the plain INT.
// FUNCTION: CORE 0x10159600
CORE_API FArchive& operator<<( FArchive& Ar, FCompactIndex& I )
{
	guard(FCompactIndex<<);
	if( !Ar.IsLoading() && !Ar.IsSaving() )
	{
		Ar << I.Value;
	}
	else
	{
		INT  Original = I.Value;
		DWORD V       = Abs(I.Value);
		BYTE B0       = ((I.Value>=0) ? 0 : 0x80) + ((V < 0x40) ? V : ((V & 0x3f)+0x40));
		I.Value       = 0;
		Ar << B0;
		if( B0 & 0x40 )
		{
			V >>= 6;
			BYTE B1 = (V < 0x80) ? V : ((V & 0x7f)+0x80);
			Ar << B1;
			if( B1 & 0x80 )
			{
				V >>= 7;
				BYTE B2 = (V < 0x80) ? V : ((V & 0x7f)+0x80);
				Ar << B2;
				if( B2 & 0x80 )
				{
					V >>= 7;
					BYTE B3 = (V < 0x80) ? V : ((V & 0x7f)+0x80);
					Ar << B3;
					if( B3 & 0x80 )
					{
						V >>= 7;
						BYTE B4 = V;
						Ar << B4;
						I.Value = B4;
					}
					I.Value = (I.Value << 7) + (B3 & 0x7f);
				}
				I.Value = (I.Value << 7) + (B2 & 0x7f);
			}
			I.Value = (I.Value << 7) + (B1 & 0x7f);
		}
		I.Value = (I.Value << 6) + (B0 & 0x3f);
		if( B0 & 0x80 )
			I.Value = -I.Value;
		if( Ar.IsSaving() && I.Value!=Original )
			appErrorf( TEXT("Mismatch: %08X %08X"), I.Value, Original );
	}
	return Ar;
	unguard;
}

// The linker classes and USubsystem are registered here.
IMPLEMENT_CLASS(ULinker);
IMPLEMENT_CLASS(ULinkerLoad);
IMPLEMENT_CLASS(ULinkerSave);
IMPLEMENT_CLASS(USubsystem);

/*-----------------------------------------------------------------------------
	UCommandlet.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10159A90
UCommandlet::UCommandlet()
:	HelpCmd(E_NoInit), HelpOneLiner(E_NoInit), HelpUsage(E_NoInit), HelpWebLink(E_NoInit)
{}

// FUNCTION: CORE 0x10159B10
INT UCommandlet::Main( const TCHAR* Parms )
{
	guard(UCommandlet::Main);
	return eventMain( Parms );
	unguard;
}

// FUNCTION: CORE 0x10159CB0
void UCommandlet::execMain( FFrame& Stack, RESULT_DECL )
{
	guardSlow(UCommandlet::execMain);
	P_GET_STR(InParms);
	P_FINISH;
	*(INT*)Result = Main( *InParms );
	unguardexecSlow;
}
IMPLEMENT_FUNCTION( UCommandlet, INDEX_NONE, execMain );
IMPLEMENT_CLASS(UCommandlet);

/*-----------------------------------------------------------------------------
	UPackage.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10159E90
UPackage::UPackage()
{
	guard(UPackage::UPackage);
	BindPackage( this );
	unguard;
}

// FUNCTION: CORE 0x10159F20
void UPackage::Serialize( FArchive& Ar )
{
	guard(UPackage::Serialize);
	Super::Serialize( Ar );
	unguard;
}

// FUNCTION: CORE 0x10159FA0
void UPackage::Destroy()
{
	guard(UPackage::Destroy);
	if( DllHandle )
	{
		// The DLL stays loaded.
		debugf( NAME_Log, TEXT("Unbound to %s%s"), GetName(), DLLEXT );
	}
	Super::Destroy();
	unguard;
}

// Finds a function the package's DLL exports.
// FUNCTION: CORE 0x1015A050
void* UPackage::GetDllExport( const TCHAR* ExportName, UBOOL Checked )
{
	guard(UPackage::GetDllExport);
	void* Result;
	if( !DllHandle )
	{
		if( Checked && !ParseParam(appCmdLine(),TEXT("nobind")) )
			appErrorf( LocalizeError(TEXT("NotDll"),GPackage), GetName(), ExportName );
		Result = NULL;
	}
	else
	{
		Result = appGetDllExport( DllHandle, ExportName );
		if( !Result && Checked && !ParseParam(appCmdLine(),TEXT("nobind")) )
			appErrorf( LocalizeError(TEXT("NotInDll"),GPackage), ExportName, GetName() );
		if( Result )
			debugfSlow( NAME_DevBind, TEXT("Found %s in %s%s"), ExportName, GetName(), DLLEXT );
	}
	return Result;
	unguard;
}
IMPLEMENT_CLASS(UPackage);

/*-----------------------------------------------------------------------------
	UTextBufferFactory.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1015A250
void UTextBufferFactory::StaticConstructor()
{
	guard(UTextBufferFactory::StaticConstructor);
	SupportedClass = UTextBuffer::StaticClass();
	bCreateNew     = 0;
	bText          = 1;
	new(Formats)FString( TEXT("txt;Text files") );
	unguard;
}

// FUNCTION: CORE 0x1015A360
UTextBufferFactory::UTextBufferFactory()
{}

// FUNCTION: CORE 0x1015A380
UObject* UTextBufferFactory::FactoryCreateText
(
	UClass*				Class,
	UObject*			InParent,
	FName				Name,
	DWORD				Flags,
	UObject*			Context,
	const TCHAR*		Type,
	const TCHAR*&		Buffer,
	const TCHAR*		BufferEnd,
	FFeedbackContext*	Warn
)
{
	guard(UTextBufferFactory::FactoryCreateText);
	UTextBuffer* Result = new(InParent,Name,Flags)UTextBuffer;
	Result->Text = Buffer;
	return Result;
	unguard;
}
IMPLEMENT_CLASS(UTextBufferFactory);

/*-----------------------------------------------------------------------------
	Language.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1015A590
const TCHAR* UObject::GetLanguage()
{
	guard(UObject::GetLanguage);
	return GLanguage;
	unguard;
}

// Switches the language: the localized yes/no words are reloaded and
// every object is told.
// FUNCTION: CORE 0x1015A5A0
void UObject::SetLanguage( const TCHAR* LangExt )
{
	guard(UObject::SetLanguage);
	if( appStricmp(LangExt,GLanguage)!=0 )
	{
		appStrcpy( GLanguage, LangExt );
		appStrcpy( GNone,  LocalizeGeneral( TEXT("None"),  TEXT("Core")) );
		appStrcpy( GTrue,  LocalizeGeneral( TEXT("True"),  TEXT("Core")) );
		appStrcpy( GFalse, LocalizeGeneral( TEXT("False"), TEXT("Core")) );
		appStrcpy( GYes,   LocalizeGeneral( TEXT("Yes"),   TEXT("Core")) );
		appStrcpy( GNo,    LocalizeGeneral( TEXT("No"),    TEXT("Core")) );
		for( FObjectIterator It; It; ++It )
			It->LanguageChange();
	}
	unguard;
}
IMPLEMENT_CLASS(ULanguage);
