/*=============================================================================
	UnEdTran.cpp: the editor's undo and redo buffer.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	FTransaction.
-----------------------------------------------------------------------------*/

//
// One undoable step: the serialized state of every object and array it
// changed, saved before the change. Its records hold offsets into their
// objects, so a transaction can't outlive a change to class layouts.
//
class FTransaction : public FTransactionBase
{
private:
	// The saved state of an object, or of part of an array in one.
	class FObjectRecord
	{
	public:
		TArray<BYTE>	Data;
		UObject*		Object;
		FArray*			Array;
		INT				Index;
		INT				Count;
		INT				Oper;
		INT				ElementSize;
		STRUCT_AR		Serializer;
		STRUCT_DTOR		Destructor;
		UBOOL			Restored;

		FObjectRecord()
		{}
		FObjectRecord( FTransaction* Owner, UObject* InObject, FArray* InArray, INT InIndex, INT InCount, INT InOper, INT InElementSize, STRUCT_AR InSerializer, STRUCT_DTOR InDestructor )
		:	Object		( InObject )
		,	Array		( InArray )
		,	Index		( InIndex )
		,	Count		( InCount )
		,	Oper		( InOper )
		,	ElementSize	( InElementSize )
		,	Serializer	( InSerializer )
		,	Destructor	( InDestructor )
		{
			guard(FObjectRecord::FObjectRecord);
			FWriter Writer( Data );
			SerializeContents( Writer, Oper );
			unguardf(( Array ? TEXT("(%s %i)") : TEXT("(%s)"), Object->GetFullName(), Index ));
		}

		// Moves the record's state between the object and Ar.
		void SerializeContents( FArchive& Ar, INT InOper )
		{
			guard(FTransaction::SerializeContents);
			if( Array )
			{
				checkSlow((SIZE_T)Array>=(SIZE_T)Object+sizeof(UObject));
				checkSlow((SIZE_T)Array+sizeof(FArray)<=(SIZE_T)Object+Object->GetClass()->GetPropertiesSize());
				checkSlow(ElementSize!=0);
				checkSlow(Serializer!=NULL);
				checkSlow(Index>=0);
				checkSlow(Count>=0);
				if( InOper==1 )
				{
					// Items that were added: on loading, remove them again.
					if( Ar.IsLoading() )
					{
						checkSlow(Index+Count<=Array->Num());
						for( INT i=Index; i<Index+Count; i++ )
							Destructor( (BYTE*)Array->GetData() + i*ElementSize );
						Array->Remove( Index, Count, ElementSize );
					}
				}
				else
				{
					// Items that were removed come back first; then all are serialized.
					if( InOper==-1 && Ar.IsLoading() )
					{
						Array->Insert( Index, Count, ElementSize );
						appMemzero( (BYTE*)Array->GetData() + Index*ElementSize, Count*ElementSize );
					}
					checkSlow(Index+Count<=Array->Num());
					for( INT i=Index; i<Index+Count; i++ )
						Serializer( Ar, (BYTE*)Array->GetData() + i*ElementSize );
				}
			}
			else
			{
				checkSlow(Index==0);
				checkSlow(ElementSize==0);
				checkSlow(Serializer==NULL);
				Object->Serialize( Ar );
			}
			unguard;
		}

		// Puts the saved state back, keeping the current one for the other
		// direction when the transaction flips.
		void Restore( FTransaction* Owner )
		{
			guard(FObjectRecord::Restore);
			if( !Restored )
			{
				Restored = 1;
				TArray<BYTE> FlipData;
				if( Owner->Flip )
				{
					FWriter Writer( FlipData );
					SerializeContents( Writer, -Oper );
				}
				FReader Reader( Owner, Data );
				SerializeContents( Reader, Oper );
				if( Owner->Flip )
				{
					ExchangeArray( Data, FlipData );
					Oper *= -1;
				}
			}
			unguardf(( Array ? TEXT("(%s %i)") : TEXT("(%s)"), Object->GetFullName(), Index ));
		}

		// For garbage collection: the references in the saved state.
		friend FArchive& operator<<( FArchive& Ar, FObjectRecord& R )
		{
			guard(FObjectRecord<<);
			checkSlow(R.Object);
			FMemMark Mark(GMem);
			Ar << R.Object;
			FReader Reader( NULL, R.Data );
			if( !R.Array )
			{
				guard(Object);
				UClass*  Class        = R.Object->GetClass();
				UObject* PseudoObject = (UObject*)New<BYTE>(GMem,Class->GetPropertiesSize());
				PseudoObject->InitClassDefaultObject( Class );
				Class->ClassConstructor( PseudoObject );
				PseudoObject->Serialize( Reader );
				PseudoObject->Serialize( Ar );
				PseudoObject->~UObject();
				unguard;
			}
			else if( R.Data.Num() )
			{
				guard(Array);
				checkSlow(R.Serializer);
				FArray* Temp = (FArray*)NewZeroed<BYTE>(GMem,R.ElementSize);
				for( INT i=R.Index; i<R.Index+R.Count; i++ )
				{
					appMemzero( Temp, R.ElementSize );
					R.Serializer( Reader, Temp );
					R.Serializer( Ar,     Temp );
					R.Destructor( Temp );
				}
				unguard;
			}
			Mark.Pop();
			return Ar;
			unguard;
		}

		// Reads saved state back from its bytes.
		class FReader : public FArchive
		{
		public:
			FReader( FTransaction* InOwner, TArray<BYTE>& InBytes )
			:	Bytes	( InBytes )
			,	Offset	( 0 )
			,	Owner	( InOwner )
			{
				ArIsLoading = ArIsTrans = 1;
			}
		private:
			void Serialize( void* Data, INT Num )
			{
				checkSlow(Offset+Num<=Bytes.Num());
				appMemcpy( Data, &Bytes(Offset), Num );
				Offset += Num;
			}
			FArchive& operator<<( class FName& N )
			{
				checkSlow(Offset+(INT)sizeof(FName)<=Bytes.Num());
				N = *(FName*)&Bytes(Offset);
				Offset += sizeof(FName);
				return *this;
			}
			FArchive& operator<<( class UObject*& Res )
			{
				checkSlow(Offset+(INT)sizeof(UObject*)<=Bytes.Num());
				Res = *(UObject**)&Bytes(Offset);
				Offset += sizeof(UObject*);
				return *this;
			}
			// An object loaded by reference is restored before it is used.
			void Preload( UObject* Object )
			{
				guard(FReader::Preload);
				if( Owner )
					for( INT i=0; i<Owner->Records.Num(); i++ )
						if( Owner->Records(i).Object==Object )
							Owner->Records(i).Restore( Owner );
				unguard;
			}
			FTransaction* Owner;
			TArray<BYTE>& Bytes;
			INT Offset;
		};

		// Saves state into bytes.
		class FWriter : public FArchive
		{
		public:
			FWriter( TArray<BYTE>& InBytes )
			: Bytes( InBytes )
			{
				ArIsSaving = ArIsTrans = 1;
			}
		private:
			void Serialize( void* Data, INT Num )
			{
				INT Index = Bytes.Add(Num);
				appMemcpy( &Bytes(Index), Data, Num );
			}
			FArchive& operator<<( class FName& N )
			{
				INT Index = Bytes.Add( sizeof(FName) );
				*(FName*)&Bytes(Index) = N;
				return *this;
			}
			FArchive& operator<<( class UObject*& Res )
			{
				INT Index = Bytes.Add( sizeof(UObject*) );
				*(UObject**)&Bytes(Index) = Res;
				return *this;
			}
			TArray<BYTE>& Bytes;
		};
	};

	TArray<FObjectRecord>	Records;
	FString					Title;
	UBOOL					Flip;
	INT						Inc;

public:
	FTransaction( const TCHAR* InTitle=NULL, UBOOL InFlip=0 )
	: Title( InTitle ? InTitle : TEXT("") )
	, Flip( InFlip )
	, Inc( -1 )
	{}

	// FTransactionBase interface.
	void SaveObject( UObject* Object )
	{
		guard(FTransaction::SaveObject);
#line 275
		check(Object);
		new( Records )FObjectRecord( this, Object, NULL, 0, 0, 0, 0, NULL, NULL );
		unguard;
	}
	void SaveArray( UObject* Object, FArray* Array, INT Index, INT Count, INT Oper, INT ElementSize, STRUCT_AR Serializer, STRUCT_DTOR Destructor )
	{
		guard(FTransaction::SaveArray);
		checkSlow(Object);
		checkSlow(Array);
		checkSlow(ElementSize);
		checkSlow(Serializer);
		checkSlow(Object->IsValid());
		checkSlow((SIZE_T)Array>=(SIZE_T)Object);
		checkSlow((SIZE_T)Array+sizeof(FArray)<=(SIZE_T)Object+Object->GetClass()->PropertiesSize);
		checkSlow(Index>=0);
		checkSlow(Count>=0);
		checkSlow(Index+Count<=Array->Num());
		new( Records )FObjectRecord( this, Object, Array, Index, Count, Oper, ElementSize, Serializer, Destructor );
		unguard;
	}
	void Apply()
	{
		guard(FTransaction::Apply);
		checkSlow(Inc==1||Inc==-1);

		// Undo walks the records backwards, redo forwards.
		INT Start = Inc==1 ? 0             : Records.Num()-1;
		INT End   = Inc==1 ? Records.Num() :              -1;
		for( INT i=Start; i!=End; i+=Inc )
		{
			Records(i).Restored = 0;
			Records(i).Object->SetFlags( RF_NeedPostLoad );
		}
		for( i=Start; i!=End; i+=Inc )
		{
			Records(i).Restore( this );
		}
		for( i=Start; i!=End; i+=Inc )
		{
			if( Records(i).Object->GetFlags() & RF_NeedPostLoad )
			{
				Records(i).Object->ConditionalPostLoad();
				UModel* Model = Cast<UModel>(Records(i).Object);
				if( Model )
					if( Model->Nodes.Num() )
						GEditor->bspBuildBounds( Model );
			}
		}
		if( Flip )
			Inc *= -1;
		unguard;
	}

	// FTransaction interface.
	SIZE_T DataSize()
	{
		guard(DataSize);
		SIZE_T Result=0;
		for( INT i=0; i<Records.Num(); i++ )
			Result += Records(i).Data.Num();
		return Result;
		unguard;
	}
	const TCHAR* GetTitle()
	{
		guard(FTransaction::GetTitle);
		return *Title;
		unguard;
	}
	friend FArchive& operator<<( FArchive& Ar, FTransaction& T )
	{
		guard(FTransaction<<);
		return Ar << T.Records << T.Title;
		unguard;
	}

	friend class FObjectRecord;
	friend class FObjectRecord::FReader;
	friend class FObjectRecord::FWriter;
};

/*-----------------------------------------------------------------------------
	UTransBuffer.
-----------------------------------------------------------------------------*/

//
// The undo buffer: a list of transactions, the newest last, with the ones
// undone (and so redoable) at its end.
//
class EDITOR_API UTransBuffer : public UTransactor
{
	DECLARE_CLASS(UTransBuffer,UObject,CLASS_Transient,Editor)
	NO_DEFAULT_CONSTRUCTOR(UTransBuffer)

	TArray<FTransaction>	UndoBuffer;
	INT						UndoCount;
	FString					ResetReason;
	INT						ActiveCount;
	SIZE_T					MaxMemory;
	UBOOL					Overflow;

	// FUNCTION: EDITOR 0x102A0E80
	UTransBuffer( SIZE_T InMaxMemory )
	:	MaxMemory( InMaxMemory )
	{
		guard(UTransBuffer::UTransBuffer);
		Reset( TEXT("startup") );
		CheckState();
		debugf( NAME_Init, TEXT("Transaction tracking system initialized") );
		unguard;
	}

	// UObject interface.
	// FUNCTION: EDITOR 0x102A0F90
	void Serialize( FArchive& Ar )
	{
		guard(UTransBuffer::Serialize);
		CheckState();
		Super::Serialize( Ar );
		Ar << UndoBuffer << ResetReason << UndoCount << ActiveCount << Overflow;
		CheckState();
		unguard;
	}
	// FUNCTION: EDITOR 0x102A10A0
	void Destroy()
	{
		guard(UTransBuffer::Destroy);
		CheckState();
		debugf( NAME_Exit, TEXT("Transaction tracking system shut down") );
		Super::Destroy();
		unguard;
	}

	// UTransactor interface.
	// FUNCTION: EDITOR 0x102A1170
	void Reset( const TCHAR* Reason )
	{
		guard(UTransBuffer::Reset);
		CheckState();
#line 429
		check(ActiveCount==0);
		UndoBuffer.Empty();
		UndoCount    = 0;
		ResetReason  = Reason;
		ActiveCount  = 0;
		Overflow     = 0;
		CheckState();
		unguard;
	}
	// FUNCTION: EDITOR 0x102A1320
	void Begin( const TCHAR* SessionName )
	{
		guard(UTransBuffer::Begin);
		CheckState();
		if( ActiveCount++==0 )
		{
			// A new transaction drops everything that could be redone, and
			// the oldest ones while the buffer is too big.
			if( UndoCount )
				UndoBuffer.Remove( UndoBuffer.Num()-UndoCount, UndoCount );
			UndoCount = 0;
			while( UndoDataSize() > MaxMemory )
				UndoBuffer.Remove( 0 );
			GUndo = new(UndoBuffer)FTransaction( SessionName, 1 );
			Overflow = 0;
		}
		CheckState();
		unguard;
	}
	// FUNCTION: EDITOR 0x102A24B0
	void End()
	{
		guard(UTransBuffer::End);
		CheckState();
#line 468
		check(ActiveCount>=1);
		if( --ActiveCount==0 )
			GUndo = NULL;
		CheckState();
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2590
	void Continue()
	{
		guard(UTransBuffer::Continue);
		CheckState();
		if( ActiveCount==0 && UndoBuffer.Num()>0 && UndoCount==0 )
		{
			ActiveCount++;
			GUndo = &UndoBuffer.Last();
		}
		CheckState();
		unguard;
	}
	// FUNCTION: EDITOR 0x102A26A0
	UBOOL CanUndo( FString* Str=NULL )
	{
		guard(UTransBuffer::CanUndo);
		CheckState();
		if( ActiveCount )
		{
			if( Str )
				*Str = TEXT("Can't undo during a transaction");
			return 0;
		}
		if( UndoBuffer.Num()==UndoCount )
		{
			if( Str )
				*Str = US + TEXT("Can't undo after ") + ResetReason;
			return 0;
		}
		return 1;
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2990
	UBOOL CanRedo( FString* Str=NULL )
	{
		guard(UTransBuffer::CanRedo);
		CheckState();
		if( ActiveCount )
		{
			if( Str )
				*Str = TEXT("Can't redo during a transaction");
			return 0;
		}
		if( UndoCount==0 )
		{
			if( Str )
				*Str = TEXT("Nothing to redo");
			return 0;
		}
		return 1;
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2B60
	UBOOL Undo()
	{
		guard(UTransBuffer::Undo);
		CheckState();
		if( !CanUndo() )
			return 0;
		FTransaction& Transaction = UndoBuffer( UndoBuffer.Num() - ++UndoCount );
		debugf( TEXT("Undo %s"), Transaction.GetTitle() );
		Transaction.Apply();
		FinishDo();
		CheckState();
		return 1;
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2CB0
	UBOOL Redo()
	{
		guard(UTransBuffer::Redo);
		CheckState();
		if( !CanRedo() )
			return 0;
		FTransaction& Transaction = UndoBuffer( UndoBuffer.Num() - UndoCount-- );
		debugf( TEXT("Redo %s"), Transaction.GetTitle() );
		Transaction.Apply();
		FinishDo();
		CheckState();
		return 1;
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2DD0
	FTransactionBase* CreateInternalTransaction()
	{
		guard(CreateInternalTransaction);
		return new FTransaction( TEXT("Internal"), 0 );
		unguard;
	}

	// FUNCTION: EDITOR 0x102A2F50
	void FinishDo()
	{
		guard(UTransBuffer::FinishDo);
		GEditor->NoteSelectionChange( GEditor->Level );
		unguard;
	}
	// FUNCTION: EDITOR 0x102A2FF0
	SIZE_T UndoDataSize()
	{
		guard(UTransBuffer::TotalDataSize);
		SIZE_T Result=0;
		for( INT i=0; i<UndoBuffer.Num(); i++ )
			Result += UndoBuffer(i).DataSize();
		return Result;
		unguard;
	}
	// FUNCTION: EDITOR 0x102A30E0
	void CheckState()
	{
		guard(UTransBuffer::CheckState);
#line 592
		check(UndoBuffer.Num()>=UndoCount);
		check(ActiveCount>=0);
		unguard;
	}
};
IMPLEMENT_CLASS(UTransBuffer);
IMPLEMENT_CLASS(UTransactor);

/*-----------------------------------------------------------------------------
	The editor's buffer.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x102A37D0
UTransactor* UEditorEngine::CreateTrans()
{
	guard(UEditorEngine::CreateTrans);
	return new UTransBuffer( 8*1024*1024 );
	unguard;
}
