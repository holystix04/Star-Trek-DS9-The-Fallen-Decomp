/*=============================================================================
	UnCoreNet.cpp: what Core does for networking (package maps).
=============================================================================*/

#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	FPackageInfo.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012B310
FPackageInfo::FPackageInfo( ULinkerLoad* InLinker )
:	Linker			( InLinker )
,	Parent			( InLinker ? InLinker->LinkerRoot : NULL )
,	Guid			( InLinker ? InLinker->Summary.Guid : FGuid(0,0,0,0) )
,	FileSize		( InLinker ? InLinker->Loader->TotalSize() : 0 )
,	PackageFlags	( InLinker ? InLinker->Summary.PackageFlags : 0 )
,	ObjectBase		( INDEX_NONE )
,	ObjectCount		( INDEX_NONE )
,	NameBase		( INDEX_NONE )
,	NameCount		( INDEX_NONE )
,	LocalGeneration	( 0 )
,	RemoteGeneration( 0 )
,	URL				()
{
	guard(FPackageInfo::FPackageInfo);
	// Clients may fetch only packages that allow it.
	if( InLinker && *InLinker->Filename && (InLinker->Summary.PackageFlags & PKG_AllowDownload) )
		URL = *InLinker->Filename;
	unguard;
}

// FUNCTION: CORE 0x1012B4A0
CORE_API FArchive& operator<<( FArchive& Ar, FPackageInfo& I )
{
	guard(FPackageInfo<<);
	return Ar << I.Parent << I.Linker;
	unguard;
}

/*-----------------------------------------------------------------------------
	FFieldNetCache and FClassNetCache.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012B530
CORE_API FArchive& operator<<( FArchive& Ar, FFieldNetCache& F )
{
	return Ar << F.Field;
}

// FUNCTION: CORE 0x1012B540
FClassNetCache::FClassNetCache()
{}

// FUNCTION: CORE 0x1012B5D0
FClassNetCache::FClassNetCache( UClass* InClass )
: Class( InClass )
{}

// FUNCTION: CORE 0x1012B670
CORE_API FArchive& operator<<( FArchive& Ar, FClassNetCache& Cache )
{
	guard(FClassNetCache<<);
	return Ar << Cache.Class << Cache.Fields;
	unguard;
}

/*-----------------------------------------------------------------------------
	UPackageMap.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012B700
void UPackageMap::Copy( UPackageMap* Other )
{
	guard(UPackageMap::Copy);
	List              = Other->List;
	LinkerMap         = Other->LinkerMap;
	MaxObjectIndex    = Other->MaxObjectIndex;
	MaxNameIndex      = Other->MaxNameIndex;
	ClassFieldIndices = Other->ClassFieldIndices;
	NameIndices       = Other->NameIndices;
	unguard;
}

// FUNCTION: CORE 0x1012B8F0
void UPackageMap::CopyLinkers( UPackageMap* Other )
{
	guard(UPackageMap::CopyLinkers);
	for( INT i=0; i<Other->List.Num(); i++ )
		if( Other->List(i).Linker )
			AddLinker( Other->List(i).Linker );
	Compute();
	unguard;
}

// A name goes over the net as its index in the packages both sides share.
// FUNCTION: CORE 0x1012B990
UBOOL UPackageMap::SerializeName( FArchive& Ar, FName& Name )
{
	guard(UPackageMap::SerializeName);
	DWORD Index = Name.GetIndex()<NameIndices.Num() ? NameIndices(Name.GetIndex()) : MaxNameIndex;
	Ar.SerializeInt( Index, MaxNameIndex+1 );
	if( Ar.IsLoading() )
	{
		Name = NAME_None;
		if( Index<MaxNameIndex && !Ar.IsError() )
		{
			for( INT i=0; i<List.Num(); i++ )
			{
				FPackageInfo& Info = List(i);
				if( Index < (DWORD)Info.NameCount )
				{
					Name = Info.Linker->NameMap(Index);
					break;
				}
				Index -= Info.NameCount;
			}
		}
		return 1;
	}
	else return Index!=MaxNameIndex;
	unguard;
}

// (338 gives this the guard name of SerializeObject.)
// FUNCTION: CORE 0x1012BAA0
UBOOL UPackageMap::CanSerializeObject( UObject* Obj )
{
	guard(UPackageMap::SerializeObject);
	appErrorf(TEXT("Unexpected UPackageMap::CanSerializeObject"));
	return 1;
	unguard;
}

// FUNCTION: CORE 0x1012BB30
UBOOL UPackageMap::SerializeObject( FArchive& Ar, UClass* Class, UObject*& Obj )
{
	guard(UPackageMap::SerializeObject);
	appErrorf(TEXT("Unexpected UPackageMap::SerializeObject"));
	return 1;
	unguard;
}

// Which of a class's fields replicate, and their net indices, built on
// first use from the super class's.
// FUNCTION: CORE 0x1012BBC0
FClassNetCache* UPackageMap::GetClassNetCache( UClass* Class )
{
	guard(UPackageMap::GetClassNetCache);
	FClassNetCache* Result = ClassFieldIndices.FindRef(Class);
	if( !Result && ObjectToIndex(Class)!=INDEX_NONE )
	{
		Result                    = ClassFieldIndices.Set( Class, new FClassNetCache(Class) );
		Result->Super             = NULL;
		Result->RepConditionCount = 0;
		Result->FieldsBase        = 0;
		if( Class->GetSuperClass() )
		{
			Result->Super             = GetClassNetCache(Class->GetSuperClass());
			Result->RepProperties     = Result->Super->RepProperties;
			Result->RepConditionCount = Result->Super->RepConditionCount;
			Result->FieldsBase        = Result->Super->GetMaxIndex();
		}
		Result->Fields.Empty( Class->NetFields.Num() );
		{for( INT i=0; i<Class->NetFields.Num(); i++ )
		{
			UField* Field = Class->NetFields(i);
			if( ObjectToIndex(Field)!=INDEX_NONE )
			{
				INT ConditionIndex = INDEX_NONE;
				INT ThisIndex      = Result->GetMaxIndex();
				UProperty* ItP     = Cast<UProperty>(Field);
				if( ItP && (ItP->RepOwner==ItP || ObjectToIndex(ItP->RepOwner)==INDEX_NONE) )
					ConditionIndex = Result->RepConditionCount++;
				new(Result->Fields)FFieldNetCache( Field, ThisIndex, ConditionIndex );
			}
		}}
		Result->Fields.Shrink();
		{for( TArray<FFieldNetCache>::TIterator It(Result->Fields); It; ++It )
			Result->FieldMap.Set( It->Field, &*It );}
		{for( TArray<FFieldNetCache>::TIterator It(Result->Fields); It; ++It )
		{
			UProperty* P=Cast<UProperty>(It->Field);
			if( P )
			{
				if( It->ConditionIndex==INDEX_NONE )
					It->ConditionIndex = Result->GetFromField(P->RepOwner)->ConditionIndex;
				if( !(P->GetOwnerClass()->ClassFlags & CLASS_NativeReplication) )
					Result->RepProperties.AddItem(&*It);
			}
		}}
	}
	return Result;
	unguardf((TEXT("%s"),Class->GetFullName()));
}

// Placeholders for names build 338 declared ahead of this point and this
// file does not: VC6 orders some reloads by a hash of the numbers it gives
// names, and with 31 to 34 more of them AddLinker's two loads before its
// recursive call come in the original's order.
class FSymbolCountNet0; class FSymbolCountNet1; class FSymbolCountNet2; class FSymbolCountNet3;
class FSymbolCountNet4; class FSymbolCountNet5; class FSymbolCountNet6; class FSymbolCountNet7;
class FSymbolCountNet8; class FSymbolCountNet9; class FSymbolCountNet10; class FSymbolCountNet11;
class FSymbolCountNet12; class FSymbolCountNet13; class FSymbolCountNet14; class FSymbolCountNet15;
class FSymbolCountNet16; class FSymbolCountNet17; class FSymbolCountNet18; class FSymbolCountNet19;
class FSymbolCountNet20; class FSymbolCountNet21; class FSymbolCountNet22; class FSymbolCountNet23;
class FSymbolCountNet24; class FSymbolCountNet25; class FSymbolCountNet26; class FSymbolCountNet27;
class FSymbolCountNet28; class FSymbolCountNet29; class FSymbolCountNet30; class FSymbolCountNet31;

// Adds a linker's package and, recursively, the packages it imports.
// FUNCTION: CORE 0x1012BFE0
INT UPackageMap::AddLinker( ULinkerLoad* Linker )
{
	guard(UPackageMap::AddLinker);
	if( Linker->Summary.PackageFlags & PKG_ServerSideOnly )
		return INDEX_NONE;
	{for( INT i=0; i<List.Num(); i++ )
		if( List(i).Parent == Linker->LinkerRoot )
			return i;}
	INT Index = List.Num();
	new(List)FPackageInfo( Linker );
	{for( INT i=0; i<Linker->ImportMap.Num(); i++ )
		if( Linker->ImportMap(i).ClassName==NAME_Package && Linker->ImportMap(i).PackageIndex==0 )
			for( INT j=0; j<UObject::GObjLoaders.Num(); j++ )
				if( UObject::GetLoader(j)->LinkerRoot->GetFName()==Linker->ImportMap(i).ObjectName )
					AddLinker( UObject::GetLoader(j) );}
	return Index;
	unguard;
}

// Numbers the objects and names of every package in the list.
// FUNCTION: CORE 0x1012C160
void UPackageMap::Compute()
{
	guard(UPackageMap::Compute);
	{for( INT i=0; i<List.Num(); i++ )
#line 237
		check(List(i).Linker);}
	NameIndices.Empty( FName::GetMaxNames() );
	NameIndices.Add( FName::GetMaxNames() );
	{for( INT i=0; i<NameIndices.Num(); i++ )
		NameIndices(i) = -1;}
	LinkerMap.Empty();
	MaxObjectIndex = 0;
	MaxNameIndex   = 0;
	{for( INT i=0; i<List.Num(); i++ )
	{
		FPackageInfo& Info    = List(i);
		Info.ObjectBase       = MaxObjectIndex;
		Info.NameBase         = MaxNameIndex;
		Info.ObjectCount      = Info.Linker->ExportMap.Num();
		Info.NameCount        = Info.Linker->NameMap.Num();
		Info.LocalGeneration  = Info.Linker->Summary.Generations.Num();
		if( Info.RemoteGeneration==0 )
			Info.RemoteGeneration = Info.LocalGeneration;
		if( Info.RemoteGeneration<Info.LocalGeneration )
		{
			Info.ObjectCount = Min( Info.ObjectCount, Info.Linker->Summary.Generations(Info.RemoteGeneration-1).ExportCount );
			Info.NameCount   = Min( Info.NameCount,   Info.Linker->Summary.Generations(Info.RemoteGeneration-1).NameCount   );
		}
		MaxObjectIndex += Info.ObjectCount;
		MaxNameIndex   += Info.NameCount;
		for( INT j=0; j<Min(Info.Linker->NameMap.Num(),Info.NameCount); j++ )
			if( NameIndices(Info.Linker->NameMap(j).GetIndex()) == -1 )
				NameIndices(Info.Linker->NameMap(j).GetIndex()) = Info.NameBase + j;
		LinkerMap.Set( Info.Linker, i );
	}}
	unguard;
}

// FUNCTION: CORE 0x1012C450
INT UPackageMap::ObjectToIndex( UObject* Object )
{
	guard(UPackageMap::ObjectToIndex);
	if( Object && Object->GetLinker() && Object->_LinkerIndex!=INDEX_NONE )
	{
		INT* Found = LinkerMap.Find( Object->GetLinker() );
		if( Found )
		{
			FPackageInfo& Info = List( *Found );
			if( Object->_LinkerIndex<Info.ObjectCount )
				return Info.ObjectBase + Object->_LinkerIndex;
		}
	}
	return INDEX_NONE;
	unguard;
}

// FUNCTION: CORE 0x1012C4E0
UBOOL UPackageMap::SupportsPackage( UObject* InOuter )
{
	guard(UPackageMap::SupportsPackage);
	for( INT i=0; i<List.Num(); i++ )
		if( List(i).Parent == InOuter )
			return 1;
	return 0;
	unguard;
}

// (338 names this guard PairToObject.)
// FUNCTION: CORE 0x1012C510
UObject* UPackageMap::IndexToObject( INT Index, UBOOL Load )
{
	guard(UPackageMap::PairToObject);
	if( Index>=0 )
	{
		for( INT i=0; i<List.Num(); i++ )
		{
			FPackageInfo& Info = List(i);
			if( Index < Info.ObjectCount )
			{
				UObject* Result = Info.Linker->ExportMap(Index)._Object;
				if( !Result && Load )
				{
					UObject::BeginLoad();
					Result = Info.Linker->CreateExport(Index);
					UObject::EndLoad();
				}
				return Result;
			}
			Index -= Info.ObjectCount;
		}
	}
	return NULL;
	unguard;
}

// FUNCTION: CORE 0x1012C5F0
void UPackageMap::Serialize( FArchive& Ar )
{
	guard(UPackageMap::Serialize);
	Super::Serialize( Ar );
	Ar << List << LinkerMap << ClassFieldIndices;
	unguard;
}

// FUNCTION: CORE 0x1012C7B0
void UPackageMap::Destroy()
{
	guard(UPackageMap::Destroy);
	Super::Destroy();
	for( TMap<UObject*,FClassNetCache*>::TIterator It(ClassFieldIndices); It; ++It )
		delete It.Value();
	unguard;
}

IMPLEMENT_CLASS(UPackageMap);

/*----------------------------------------------------------------------------
	The End.
----------------------------------------------------------------------------*/
