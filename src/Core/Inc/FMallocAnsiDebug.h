/*=============================================================================
	FMallocAnsiDebug.h: ANSI allocator with allocation size accounting.
=============================================================================*/

// VTABLE: UCC 0x00411454
class FMallocAnsiDebug : public FMalloc
{
	INT CurrentUsed;

public:
	// FUNCTION: UCC 0x004047F0
	void* Malloc( DWORD Size, const TCHAR* Tag )
	{
		guard(FMallocAnsiDebug::Malloc);
		if( !Size )
			return NULL;
		Size += sizeof(DWORD);
		DWORD* Ptr = (DWORD*)malloc( Size );
#line 33
		check(Ptr);
		CurrentUsed += Size;
		*Ptr = Size;
		return Ptr+1;
		unguard;
	}

	// FUNCTION: UCC 0x004048E0
	void* Realloc( void* Ptr, DWORD NewSize, const TCHAR* Tag )
	{
		guard(FMallocAnsiDebug::Realloc);
		DWORD* Result;
		if( Ptr )
		{
			Ptr = (DWORD*)Ptr-1;
			if( NewSize )
			{
				NewSize += sizeof(DWORD);
				CurrentUsed += NewSize-*(DWORD*)Ptr;
				Result = (DWORD*)realloc( Ptr, NewSize );
			}
			else
			{
				CurrentUsed -= *(DWORD*)Ptr;
				free( Ptr );
				return NULL;
			}
		}
		else if( NewSize )
		{
			NewSize += sizeof(DWORD);
			CurrentUsed += NewSize;
			Result = (DWORD*)malloc( NewSize );
		}
		else
			return NULL;
#line 76
		check(Result);
		*Result = NewSize;
		return Result+1;
		unguardf(( TEXT("%08X %i %s"), (INT)Ptr, NewSize, Tag ));
	}

	// FUNCTION: UCC 0x00404A50
	void Free( void* Ptr )
	{
		if( !Ptr )
			return;
		Ptr = (DWORD*)Ptr-1;
		CurrentUsed -= *(DWORD*)Ptr;
		free( Ptr );
	}

	// FUNCTION: UCC 0x00404A90
	void DumpAllocs()
	{
		guard(FMallocAnsiDebug::DumpAllocs);
		debugf( NAME_Exit, TEXT("Allocation checking disabled") );
		unguard;
	}

	// FUNCTION: UCC 0x00404B50
	void HeapCheck()
	{
		guard(FMallocAnsiDebug::HeapCheck);
		INT Result = _heapchk();
#line 125
		check(Result!=_HEAPBADBEGIN);
		check(Result!=_HEAPBADNODE);
		check(Result!=_HEAPBADPTR);
		check(Result!=_HEAPEMPTY);
		check(Result==_HEAPOK);
		unguard;
	}

	// FUNCTION: UCC 0x00404C90
	void Init()
	{
		CurrentUsed = 0;
	}

	// FUNCTION: UCC 0x00404CB0
	void Exit()
	{}

	// FUNCTION: UCC 0x00404CD0
	INT GetCurrentUsed()
	{
		return CurrentUsed;
	}
};
