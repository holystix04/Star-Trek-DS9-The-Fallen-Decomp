/*=============================================================================
	C3DFile.cpp: the C3D library's binary file, a thin layer over stdio.
=============================================================================*/

#include "C3DPrivate.h"
#include <stdio.h>
#include <string.h>
#include <typeinfo.h>
#include "C3DString.h"
#include "C3DGlobals.h"
#include "C3DFile.h"

// FUNCTION: MILES 0x10620600
C3DFILE::C3DFILE()
{
	Reset();
}

// FUNCTION: MILES 0x10620650
C3DFILE::C3DFILE( char* FileName, int InMode )
{
	Reset();
	Open( FileName, InMode, 1 );
}

// FUNCTION: MILES 0x106206b0
C3DFILE::~C3DFILE()
{
	if( Handle )
		Close();
}

// FUNCTION: MILES 0x10620710
void C3DFILE::Reset()
{
	Handle = NULL;
	Status = 0;
}

// Opens FileName for reading or (InMode C3DFILE_Write) writing. Returns the
// status: 0, or 1 if the file couldn't be opened, which is reported as an
// error only if Fatal.
// FUNCTION: MILES 0x10620720
int C3DFILE::Open( char* FileName, int InMode, int Fatal )
{
	Mode = InMode;
	Name = FileName;
	Status = 0;
	Handle = fopen( FileName, Mode == C3DFILE_Write ? "wb" : "rb" );
	if( !Handle )
	{
		if( Fatal )
#line 63
			C3DError( __FILE__, __LINE__, *C3DSTRING("Unable to open file %s", FileName) );
		Status = 1;
	}
	return Status;
}

// FUNCTION: MILES 0x106207f0
void C3DFILE::Close()
{
	if( fclose(Handle) == 0 )
		Handle = NULL;
}

// A short read is an error, unless it ran into the end of the file, which
// only sets Status to C3DFILE_EOF.
// FUNCTION: MILES 0x10620810
void C3DFILE::Read( void* Dest, int Size )
{
	FILE* F = Handle;
	if( fread(Dest, Size, 1, F) != 1 )
	{
		if( ferror(Handle) )
#line 89
			C3DError( __FILE__, __LINE__, *C3DSTRING("Read failed on file %s", Name) );
		else if( feof(Handle) )
			Status = C3DFILE_EOF;
	}
}

// FUNCTION: MILES 0x106208d0
void C3DFILE::Write( void* Src, int Size )
{
	if( Size > 0 )
	{
		FILE* F = Handle;
		if( fwrite(Src, Size, 1, F) != 1 )
#line 107
			C3DError( __FILE__, __LINE__, *C3DSTRING("Write failed on file %s", Name) );
	}
}

// FUNCTION: MILES 0x10620970
void C3DFILE::Seek( int Offset, int Origin )
{
	if( fseek(Handle, Offset, Origin) )
#line 118
		C3DError( __FILE__, __LINE__, *C3DSTRING("Seek failed on file %s", Name) );
}

// Reads up to the end of the line (at most 1023 characters) and skips the
// line break, however many \r and \n it has.
// FUNCTION: MILES 0x10620a00
void C3DFILE::ReadLine( C3DSTRING& Line )
{
	char Buffer[1024];
	int i;
	for( i=0; i<1023; i++ )
	{
		Read( &Buffer[i], 1 );
		if( Status == C3DFILE_EOF )
			break;
		if( Buffer[i] == '\r' || Buffer[i] == '\n' )
		{
			char C;
			do
				Read( &C, 1 );
			while( C == '\r' || C == '\n' );
			Seek( -1, SEEK_CUR );
			break;
		}
	}
	Buffer[i] = 0;
	Line = Buffer;
}

// A string as WriteString stores it: its size (terminator and padding to a
// multiple of four included), then the characters. NULL for size 0; the
// caller frees the result.
// FUNCTION: MILES 0x10620a80
char* C3DFILE::ReadString()
{
	char* S = NULL;
	int Length = 0;
	Read( &Length, 4 );
	if( Length )
	{
		int Bytes = Length;
		S = (char*)appMalloc( Bytes, "C3DCAlloc" );
		__asm
		{
			mov ecx, Bytes
			mov edi, S
			xor eax, eax
			mov ebx, ecx
			shr ecx, 2
			and ebx, 3
			rep stosd
			mov ecx, ebx
			rep stosb
		}
		Read( S, Length );
		Read( &Length, -Length & 3 );
	}
	return S;
}

// FUNCTION: MILES 0x10620b10
void C3DFILE::WriteString( char* S )
{
	int Length = S ? strlen(S)+1 : 0;
	int Pad = -Length & 3;
	int Total = Length + Pad;
	Write( &Total, 4 );
	if( Length + Pad )
	{
		Write( S, Length );
		int Zero = 0;
		Write( &Zero, Pad );
	}
}

// Reads four bytes and drops them.
// FUNCTION: MILES 0x10620b80
void C3DFILE::SkipInt( int )
{
	int Dummy;
	Read( &Dummy, 4 );
}

// FUNCTION: MILES 0x10620ba0
int C3DFILE::Tell()
{
	FILE* F = Handle;
	return ftell( F );
}

// FUNCTION: MILES 0x10620bb0
int C3DFILE::Size()
{
	FILE* F = Handle;
	int Pos = ftell( F );
	fseek( F, 0, SEEK_END );
	int Result = ftell( F );
	fseek( F, Pos, SEEK_SET );
	return Result;
}

// FUNCTION: MILES 0x10620bf0
C3DMEMORY& operator<<( C3DMEMORY& Mem, C3DFILE& File )
{
	Mem.AddType( C3DSTRING(typeid(C3DFILE).name()), sizeof(C3DFILE) );
	Mem.AddType( C3DSTRING(typeid(void*).name()), sizeof(void*) );
	Mem.Total += sizeof(void*);
	Mem << File.Name;
	Mem.AddType( C3DSTRING(typeid(int).name()), sizeof(int) );
	Mem.Total += sizeof(int);
	Mem.AddType( C3DSTRING(typeid(int).name()), sizeof(int) );
	Mem.Total += sizeof(int);
	return Mem;
}
