/*=============================================================================
	UnParams.cpp: reading vectors, rotations and the like out of editor
	commands, and writing vectors back.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	Reading.

	Each returns whether it found what it was asked for.
-----------------------------------------------------------------------------*/

//
// A vector, as X= Y= Z= or as three comma-separated numbers.
//
// FUNCTION: EDITOR 0x102AA710
UBOOL EDITOR_API GetFVECTOR( const TCHAR* Stream, FVector& Value )
{
	guard(GetFVECTOR);
	int NumVects = 0;

	// Named components.
	NumVects += Parse( Stream, TEXT("X="), Value.X );
	NumVects += Parse( Stream, TEXT("Y="), Value.Y );
	NumVects += Parse( Stream, TEXT("Z="), Value.Z );

	// Otherwise "x,y,z".
	if( NumVects==0 )
	{
		Value.X = appAtof(Stream);
		Stream = appStrchr(Stream,',');
		if( !Stream )
			return 0;
		Value.Y = appAtof(++Stream);
		Stream = appStrchr(Stream,',');
		if( !Stream ) return 0;
		Value.Z = appAtof(++Stream);
		NumVects=3;
	}
	return NumVects==3;
	unguard;
}

//
// What follows Match in parentheses, up to MaxLen characters.
//
// FUNCTION: EDITOR 0x102AA8A0
UBOOL EDITOR_API GetSUBSTRING
(
	const TCHAR*	Stream,
	const TCHAR*	Match,
	TCHAR*			Value,
	INT				MaxLen
)
{
	guard(GetSUBSTRING);

	const TCHAR* Found = appStrfind(Stream,Match);
	const TCHAR* Start;

	if( Found == NULL ) return 0;

	Start = Found + appStrlen(Match);
	if( *Start != '(' )
		return 0;

	appStrncpy( Value, Start+1, MaxLen );
	TCHAR* Temp=appStrchr( Value, ')' );
	if( Temp )
		*Temp=0;

	return 1;
	unguard;
}

//
// A vector in parentheses after Match.
//
// FUNCTION: EDITOR 0x102AA9C0
UBOOL EDITOR_API GetFVECTOR
(
	const TCHAR*	Stream,
	const TCHAR*	Match,
	FVector&		Value
)
{
	guard(GetFVECTOR);

	TCHAR Temp[80];
	if (!GetSUBSTRING(Stream,Match,Temp,80)) return 0;
	return GetFVECTOR(Temp,Value);

	unguard;
}

//
// A rotation, as PITCH= YAW= ROLL= or as three comma-separated numbers,
// each multiplied by ScaleFactor.
//
// FUNCTION: EDITOR 0x102AAAA0
UBOOL EDITOR_API GetFROTATOR
(
	const TCHAR*	Stream,
	FRotator&		Rotation,
	INT				ScaleFactor
)
{
	guard(GetFROTATOR);

	FLOAT	Temp=0.0;
	int 	N = 0;

	// Named components.
	if( Parse(Stream,TEXT("PITCH="),Temp) ) {Rotation.Pitch = Temp*ScaleFactor; N++;}
	if( Parse(Stream,TEXT("YAW="),  Temp) ) {Rotation.Yaw   = Temp*ScaleFactor; N++;}
	if( Parse(Stream,TEXT("ROLL="), Temp) ) {Rotation.Roll  = Temp*ScaleFactor; N++;}

	// Otherwise "pitch,yaw,roll".
	if( N == 0 )
	{
		Rotation.Pitch = appAtof(Stream) * ScaleFactor;
		Stream = appStrchr(Stream,',');
		if( !Stream )
			return 0;

		Rotation.Yaw = appAtof(++Stream) * ScaleFactor;
		Stream = appStrchr(Stream,',');
		if( !Stream )
			return 0;

		Rotation.Roll = appAtof(++Stream) * ScaleFactor;
		return 1;
	}
	return 0;
	unguard;
}

//
// A rotation in parentheses after Match.
//
// FUNCTION: EDITOR 0x102AACA0
UBOOL EDITOR_API GetFROTATOR
(
	const TCHAR*	Stream,
	const TCHAR*	Match,
	FRotator&		Value,
	INT				ScaleFactor
)
{
	guard(GetFROTATOR);

	TCHAR Temp[80];
	if (!GetSUBSTRING(Stream,Match,Temp,80)) return 0;
	return GetFROTATOR(Temp,Value,ScaleFactor);

	unguard;
}

//
// "BEGIN Match": steps past it, or leaves Stream where it was.
//
// FUNCTION: EDITOR 0x102AAD80
UBOOL EDITOR_API GetBEGIN( const TCHAR** Stream, const TCHAR* Match )
{
	guard(GetBEGIN);

	const TCHAR* Original = *Stream;
	if( ParseCommand( Stream, TEXT("BEGIN") ) && ParseCommand( Stream, Match ) )
		return 1;
	*Stream = Original;
	return 0;

	unguard;
}

//
// "END Match": steps past it, or leaves Stream where it was.
//
// FUNCTION: EDITOR 0x102AAE60
UBOOL EDITOR_API GetEND( const TCHAR** Stream, const TCHAR* Match )
{
	guard(GetEND);

	const TCHAR* Original = *Stream;
	if (ParseCommand (Stream,TEXT("END")) && ParseCommand (Stream,Match)) return 1;
	*Stream = Original;
	return 0;

	unguard;
}

/*-----------------------------------------------------------------------------
	Writing.
-----------------------------------------------------------------------------*/

//
// A vector as "x,y,z", in Dest.
//
// FUNCTION: EDITOR 0x102AAF40
EDITOR_API TCHAR* SetFVECTOR( TCHAR* Dest, const FVector* FVector )
{
	guard(SetFVECTOR);
	appSprintf( Dest, TEXT("%+013.6f,%+013.6f,%+013.6f"), FVector->X, FVector->Y, FVector->Z );
	return Dest;
	unguard;
}

//
// A scale: its vector, then S= and AXIS=.
//
// FUNCTION: EDITOR 0x102AB010
UBOOL EDITOR_API GetFSCALE( const TCHAR* Stream, FScale& Scale )
{
	guard(GetFSCALE);

	if
	(	!GetFVECTOR( Stream, Scale.Scale )
	||	!Parse( Stream, TEXT("S="), Scale.SheerRate )
	||	!Parse( Stream, TEXT("AXIS="), Scale.SheerAxis ) )
		return 0;
	return 1;
	unguard;
}
