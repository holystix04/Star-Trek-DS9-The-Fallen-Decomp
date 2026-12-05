/*=============================================================================
	UnMem.cpp: FMemStack, the linear allocator for temporary memory.
=============================================================================*/

#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	FMemStack.
-----------------------------------------------------------------------------*/

// Chunks no stack is using, kept for reuse.
// GLOBAL: CORE 0x101EFECC
FMemStack::FTaggedMemory* FMemStack::UnusedChunks;

// FUNCTION: CORE 0x10145020
void FMemStack::Init( INT InDefaultChunkSize )
{
	guard(FMemStack::Init);
	DefaultChunkSize = InDefaultChunkSize;
	TopChunk         = NULL;
	End              = NULL;
	Top              = NULL;
	unguard;
}

// Called once a frame: everything pushed must have been popped by now.
// (Build 338 names this guard InitStack.)
// FUNCTION: CORE 0x10145040
void FMemStack::Tick()
{
	guard(FMemStack::InitStack);
#line 44
	check(TopChunk==NULL);
	unguard;
}

// FUNCTION: CORE 0x101450D0
void FMemStack::Exit()
{
	guard(FMemStack::Exit);
	Tick();
	while( UnusedChunks )
	{
		void* Old = UnusedChunks;
		UnusedChunks = UnusedChunks->Next;
		appFree( Old );
	}
	unguard;
}

// The bytes in use: all of each chunk below the top one, and the top one up to Top.
// FUNCTION: CORE 0x10145160
INT FMemStack::GetByteCount()
{
	guard(FMemStack::GetByteCount);
	INT Count = 0;
	for( FTaggedMemory* Chunk=TopChunk; Chunk; Chunk=Chunk->Next )
	{
		if( Chunk!=TopChunk )
			Count += Chunk->DataSize;
		else
			Count += Top - Chunk->Data;
	}
	return Count;
	unguard;
}

// What the spare chunks hold, counting each at the default size.
// FUNCTION: CORE 0x10145190
INT FMemStack::GetAllocatedSize()
{
	guard(FMemStack::GetAllocatedSize);
	INT Count = 0;
	for( FTaggedMemory* Chunk=UnusedChunks; Chunk; Chunk=Chunk->Next )
		Count += DefaultChunkSize;
	return Count;
	unguard;
}

// Frees the spare chunks.
// FUNCTION: CORE 0x101451B0
void FMemStack::Purge()
{
	guard(FMemStack::Purge);
	while( UnusedChunks )
	{
		void* Old = UnusedChunks;
		UnusedChunks = UnusedChunks->Next;
		appFree( Old );
	}
	unguard;
}

// Makes a chunk of at least MinSize bytes the top one: a spare one if one
// is big enough, else a new one.
// FUNCTION: CORE 0x10145240
BYTE* FMemStack::AllocateNewChunk( INT MinSize )
{
	guard(FMemStack::AllocateNewChunk);
	FTaggedMemory* Chunk=NULL;
	for( FTaggedMemory** Link=&UnusedChunks; *Link; Link=&(*Link)->Next )
	{
		if( (*Link)->DataSize >= MinSize )
		{
			Chunk = *Link;
			*Link = (*Link)->Next;
			break;
		}
	}
	if( !Chunk )
	{
		INT DataSize    = Max( MinSize, DefaultChunkSize-(INT)sizeof(FTaggedMemory) );
		Chunk           = (FTaggedMemory*)appMalloc( DataSize + sizeof(FTaggedMemory), TEXT("MemChunk") );
		Chunk->DataSize = DataSize;
	}
	Chunk->Next = TopChunk;
	TopChunk    = Chunk;
	Top         = Chunk->Data;
	End         = Top + Chunk->DataSize;
	return Top;
	unguard;
}

// Pops chunks back to the spare list until NewTopChunk is on top.
// FUNCTION: CORE 0x10145310
void FMemStack::FreeChunks( FTaggedMemory* NewTopChunk )
{
	guard(FMemStack::FreeChunks);
	while( TopChunk!=NewTopChunk )
	{
		FTaggedMemory* RemoveChunk = TopChunk;
		TopChunk                   = TopChunk->Next;
		RemoveChunk->Next          = UnusedChunks;
		UnusedChunks               = RemoveChunk;
	}
	Top = NULL;
	End = NULL;
	if( TopChunk )
	{
		Top = TopChunk->Data;
		End = Top + TopChunk->DataSize;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
