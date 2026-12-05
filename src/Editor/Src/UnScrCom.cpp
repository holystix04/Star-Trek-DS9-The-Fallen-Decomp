/*=============================================================================
	UnScrCom.cpp: the UnrealScript compiler. Classes are compiled in two
	passes: the first parses the declarations and records where each
	function's and state's code is, the second compiles that code.
=============================================================================*/

#include "EditorPrivate.h"
#include "UnScrCom.h"

// CALIBRATION
const TCHAR* ImportProperties( UClass* ObjectClass, BYTE* Object, ULevel* Level, const TCHAR* Data, UObject* InParent, FFeedbackContext* Warn );

/*-----------------------------------------------------------------------------
	Edit information.
-----------------------------------------------------------------------------*/

// What an edited object depends on (not used yet).
class EDITOR_API UEditInfo : public UObject
{
	DECLARE_CLASS(UEditInfo,UObject,0,Editor);

	DWORD	DataCRC;			// Of the data.
	FString	Filename;			// The source file.
	DWORD	FileTime;			// Of the source file.
	TArray<FDependency> Dep;	// The objects it depends on.
};
IMPLEMENT_CLASS(UEditInfo);

/*-----------------------------------------------------------------------------
	Constants.
-----------------------------------------------------------------------------*/

enum {MAX_ARRAY_SIZE=255};
static UBOOL GCheckNatives=1;

/*-----------------------------------------------------------------------------
	Type conversions.
-----------------------------------------------------------------------------*/

// The token that converts Src to Dest, flagged when the compiler may do it
// by itself or when it loses precision. EX_Max means there is none.
// FUNCTION: EDITOR 0x102AB860
DWORD GetConversion( const FPropertyBase& Dest, const FPropertyBase& Src )
{
#define AUTOCONVERT 0x100 /* Done without being asked */
#define TRUNCATE    0x200 /* Loses precision */
#define CONVERT_MASK ~(AUTOCONVERT | TRUNCATE)
#define AC  AUTOCONVERT
#define TAC TRUNCATE|AUTOCONVERT
static DWORD GConversions[CPT_MAX][CPT_MAX] =
{
			/*   None      Byte                Int                 Bool              Float                Object             Name             -        -        -        Struct   Vector               Rotator              String              */
/* None     */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/* Byte     */ { EX_Max,   EX_Max,             EX_IntToByte|TAC,   EX_BoolToByte,    EX_FloatToByte|TAC,  EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_StringToByte,    },
/* Int      */ { EX_Max,   EX_ByteToInt|AC,    EX_Max,             EX_BoolToInt,     EX_FloatToInt|TAC,   EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_StringToInt,     },
/* Bool     */ { EX_Max,   EX_ByteToBool,      EX_IntToBool,       EX_Max,           EX_FloatToBool,      EX_ObjectToBool,   EX_NameToBool,   EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_VectorToBool,     EX_RotatorToBool,    EX_StringToBool,    },
/* Float    */ { EX_Max,   EX_ByteToFloat|AC,  EX_IntToFloat|AC,   EX_BoolToFloat,   EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_StringToFloat,   },
/* Object   */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/* Name     */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/*          */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/*          */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/*          */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/* Struct   */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_Max,              EX_Max,             },
/* Vector   */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_Max,              EX_RotatorToVector,  EX_StringToVector,  },
/* Rotator  */ { EX_Max,   EX_Max,             EX_Max,             EX_Max,           EX_Max,              EX_Max,            EX_Max,          EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_VectorToRotator,  EX_Max,              EX_StringToRotator, },
/* String   */ { EX_Max,   EX_ByteToString,    EX_IntToString,     EX_BoolToString,  EX_FloatToString,    EX_ObjectToString, EX_NameToString, EX_Max,  EX_Max,  EX_Max,  EX_Max,  EX_VectorToString,   EX_RotatorToString,  EX_Max,             },
};
#undef AC
#undef TAC
	INT DestType = Dest.IsVector() ? CPT_Vector : Dest.IsRotator() ? CPT_Rotation : Dest.Type;
	INT SrcType  = Src .IsVector() ? CPT_Vector : Src .IsRotator() ? CPT_Rotation : Src.Type;
	return GConversions[DestType][SrcType];
}

/*-----------------------------------------------------------------------------
	FScriptWriter.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x102AB990
void FScriptWriter::Serialize( void* V, INT Length )
{
	INT iStart = Compiler.TopNode->Script.Add( Length );
	appMemcpy( &Compiler.TopNode->Script(iStart), V, Length );
}

/*-----------------------------------------------------------------------------
	FContextSupplier.
-----------------------------------------------------------------------------*/

// The script file and line being compiled, for error messages.
// FUNCTION: EDITOR 0x102ABA30
FString FScriptCompiler::GetContext()
{
	FString Path = appBaseDir(), Result;

	if( Path.Right(1)==PATH_SEPARATOR )
		Path = Path.LeftChop( 1 );

	while( Path.Len() && Path.Right(1)!=PATH_SEPARATOR )
		Path = Path.LeftChop( 1 );

	return FString::Printf
	(
		TEXT("%s%s\\Classes\\%s.uc(%i)"),
		*Path,
		Class->GetOuter()->GetName(),
		Class->GetName(),
		InputLine
	);
}

/*-----------------------------------------------------------------------------
	Characters.
-----------------------------------------------------------------------------*/

// The next character, or 0 at the end. Unless Literal, /* */ comments
// are skipped.
// FUNCTION: EDITOR 0x102ABDA0
TCHAR FScriptCompiler::GetChar( UBOOL Literal )
{
	guardSlow(FScriptCompiler::GetChar);
	int CommentCount=0;

	PrevPos  = InputPos;
	PrevLine = InputLine;

	Loop:
	TCHAR c = Input[InputPos++];
	if( c==0x0a )
	{
		InputLine++;
	}
	else if( !Literal && c=='/' && Input[InputPos]=='*' )
	{
		CommentCount++;
		InputPos++;
		goto Loop;
	}
	else if( !Literal && c=='*' && Input[InputPos]=='/' )
	{
		if( --CommentCount < 0 )
			appThrowf( TEXT("Unexpected '*/' outside of comment") );
		InputPos++;
		goto Loop;
	}
	if( CommentCount > 0 )
	{
		if( c==0 )
			appThrowf( TEXT("End of script encountered inside comment") );
		goto Loop;
	}
	return c;
	unguardSlow;
}

// Goes back over the last GetChar.
// FUNCTION: EDITOR 0x102ABE40
void FScriptCompiler::UngetChar()
{
	guardSlow(FScriptCompiler::UngetChar);

	InputPos  = PrevPos;
	InputLine = PrevLine;

	unguardSlow;
}

// The next character, without taking it.
// FUNCTION: EDITOR 0x102ABE60
TCHAR FScriptCompiler::PeekChar()
{
	guardSlow(FScriptCompiler::PeekChar);
	return InputPos<InputLen ? Input[InputPos] : 0;
	unguardSlow;
}

// The next character that is not white space or in a // comment.
// FUNCTION: EDITOR 0x102ABE90
TCHAR FScriptCompiler::GetLeadingChar()
{
	guardSlow(FScriptCompiler::GetLeadingChar);

	TCHAR c;
	Skip1: do c=GetChar(); while( c==0x20 || c==0x09 || c==0x0d || c==0x0a );
	if( c=='/' && Input[InputPos]=='/' )
	{
		do c=GetChar(1); while( c!=0x0d && c!=0x0a && c!=0x00 );
		goto Skip1;
	}
	return c;
	unguardSlow;
}

// Whether c ends a line.
// FUNCTION: EDITOR 0x102ABF00
INT FScriptCompiler::IsEOL( TCHAR c )
{
	guardSlow(FScriptCompiler::IsEOL);
	return c==0x0d || c==0x0a || c==0;
	unguardSlow;
}

/*-----------------------------------------------------------------------------
	Emitting code.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x102ABF30
void FScriptCompiler::EmitConstant( FToken& Token )
{
	guard(FScriptCompiler::EmitConstant);
#line 263
	check(Token.TokenType==TOKEN_Const);

	switch( Token.Type )
	{
		case CPT_Int:
		{
			if( Token.Int == 0 )
			{
				Writer << EX_IntZero;
			}
			else if( Token.Int == 1 )
			{
				Writer << EX_IntOne;
			}
			else if( Token.Int>=0 && Token.Int<=255 )
			{
				BYTE B = Token.Int;
				Writer << EX_IntConstByte;
				Writer << B;
			}
			else
			{
				Writer << EX_IntConst;
				Writer << Token.Int;
			}
			break;
		}
		case CPT_Byte:
		{
			Writer << EX_ByteConst;
			Writer << Token.Byte;
			break;
		}
		case CPT_Bool:
		{
			if( Token.Bool ) Writer << EX_True;
			else Writer << EX_False;
			break;
		}
		case CPT_Float:
		{
			Writer << EX_FloatConst;
			Writer << Token.Float;
			break;
		}
		case CPT_String:
		{
			if( appIsPureAnsi(Token.String) )
			{
				Writer << EX_StringConst;
				BYTE OutCh;
				for( TCHAR* Ch=Token.String; *Ch; Ch++ )
				{
					OutCh = ToAnsi(*Ch);
					Writer << OutCh;
				}
				OutCh = 0;
				Writer << OutCh;
			}
			else
			{
				Writer << EX_UnicodeStringConst;
				_WORD OutCh;
				for( TCHAR* Ch=Token.String; *Ch; Ch++ )
				{
					OutCh = ToUnicode(*Ch);
					Writer << OutCh;
				}
				OutCh = 0;
				Writer << OutCh;
			}
			break;
		}
		case CPT_ObjectReference:
		{
			if( Token.Object==NULL )
			{
				Writer << EX_NoObject;
			}
			else
			{
				if( Token.PropertyClass->IsChildOf( AActor::StaticClass() ) )
					appThrowf( TEXT("Illegal actor constant") );
				Writer << EX_ObjectConst;
				Writer << Token.Object;
			}
			break;
		}
		case CPT_Name:
		{
			FName N;
			Token.GetConstName(N);
			Writer << EX_NameConst;
			Writer << N;
			break;
		}
		case CPT_Struct:
		{
			if( Token.IsVector() )
			{
				FVector V;
				Token.GetConstVector(V);
				Writer << EX_VectorConst;
				Writer << V;
			}
			else if( Token.IsRotator() )
			{
				FRotator R;
				Token.GetConstRotation(R);
				Writer << EX_RotationConst;
				Writer << R;
			}
			else
			{
				// Only vectors and rotators have constants.
				appThrowf( TEXT("Not yet implemented") );
			}
			break;
		}
		default:
		{
			appThrowf( TEXT("Internal EmitConstant token type error %i"), Token.Type );
		}
	}
	unguard;
}

// Emits a call: a native number, a bound function, or a call by name
// (through the state, or not if Global).
// FUNCTION: EDITOR 0x102AC5A0
void FScriptCompiler::EmitStackNodeLinkFunction( UFunction* Node, UBOOL ForceFinal, UBOOL Global )
{
	guard(FScriptCompiler::EmitStackNodeFunction);
	UBOOL IsFinal = (Node->FunctionFlags & FUNC_Final) || ForceFinal;

	if( IsFinal && Node->iNative && Node->iNative<256 )
	{
#line 402
		check( Node->iNative >= EX_FirstNative );
		BYTE B = Node->iNative;
		Writer << B;
	}
	else if( IsFinal && Node->iNative )
	{
		BYTE B = EX_ExtendedNative + (Node->iNative/256);
#line 410
		check( B < EX_FirstNative );
		BYTE C = (Node->iNative) % 256;
		Writer << B;
		Writer << C;
	}
	else if( IsFinal )
	{
		Writer << EX_FinalFunction;
		Writer << Node;
	}
	else if( Global )
	{
		Writer << EX_GlobalFunction;
		FName N(Node->GetFName());
		Writer << N;
	}
	else
	{
		Writer << EX_VirtualFunction;
		FName N(Node->GetFName());
		Writer << N;
	}
	unguard;
}

// Emits a placeholder address which PopNest fills in.
// FUNCTION: EDITOR 0x102AC810
void FScriptCompiler::EmitAddressToFixupLater( FNestInfo* Nest, EFixupType Type, FName Name )
{
	guard(FScriptCompiler::EmitAddressToFixupLater);

	Nest->FixupList = new(GMem)FNestFixupRequest( Type, TopNode->Script.Num(), Name, Nest->FixupList );

	_WORD Temp=0;
	Writer << Temp;

	unguard;
}

// Emits a placeholder address for the next link of an if or case chain.
// FUNCTION: EDITOR 0x102AC930
void FScriptCompiler::EmitAddressToChainLater( FNestInfo* Nest )
{
	guard(FScriptCompiler::EmitAddressToChainLater);

	Nest->iCodeChain = TopNode->Script.Num();

	_WORD Temp=0;
	Writer << Temp;

	unguard;
}

// Points the pending chain placeholder, if any, here.
// FUNCTION: EDITOR 0x102AC9F0
void FScriptCompiler::EmitChainUpdate( FNestInfo* Nest )
{
	guard(FScriptCompiler::EmitChainUpdate);

	if( Nest->iCodeChain != INDEX_NONE )
	{
#line 483
		check((INT)Nest->iCodeChain+(INT)sizeof(_WORD)<=TopNode->Script.Num())
		*(_WORD*)&TopNode->Script( Nest->iCodeChain ) = TopNode->Script.Num();
		Nest->iCodeChain = INDEX_NONE;
	}
	unguard;
}

// Emits a size, which must fit in a byte.
// FUNCTION: EDITOR 0x102ACAE0
void FScriptCompiler::EmitSize( INT Size, const TCHAR* Tag )
{
	guard(FScriptCompiler::EmitSize);

	BYTE B = Size;
	if( B != Size )
		appThrowf( TEXT("%s: Variable is too large (%i bytes, 255 max)"), Tag, Size );
	Writer << B;

	unguard;
}

// Emits an assignment to a value of the given type.
// FUNCTION: EDITOR 0x102ACBC0
void FScriptCompiler::EmitLet( const FPropertyBase& Type, const TCHAR *Tag )
{
	guard(FScriptCompiler::EmitLet);

	if( Type.PropertyFlags & CPF_Const )
		appThrowf( TEXT("Can't assign Const variables") );
	if( Type.ArrayDim != 1 )
		appThrowf( TEXT("Can only assign individual booleans, not boolean arrays") );

	if( Type.Type==CPT_Bool )
		Writer << EX_LetBool;
	else
		Writer << EX_Let;

	unguard;
}

/*-----------------------------------------------------------------------------
	Operator names.
-----------------------------------------------------------------------------*/

// Names for the characters from space to '~', used to build operator
// signatures.
static const TCHAR* CppTags[96] =
{TEXT("Spc")		,TEXT("Not")			,TEXT("DoubleQuote")	,TEXT("Pound")
,TEXT("Concat")		,TEXT("Percent")		,TEXT("And")			,TEXT("SingleQuote")
,TEXT("OpenParen")	,TEXT("CloseParen")		,TEXT("Multiply")		,TEXT("Add")
,TEXT("Comma")		,TEXT("Subtract")		,TEXT("Dot")			,TEXT("Divide")
,TEXT("0")			,TEXT("1")				,TEXT("2")				,TEXT("3")
,TEXT("4")			,TEXT("5")				,TEXT("6")				,TEXT("7")
,TEXT("8")			,TEXT("9")				,TEXT("Colon")			,TEXT("Semicolon")
,TEXT("Less")		,TEXT("Equal")			,TEXT("Greater")		,TEXT("Question")
,TEXT("At")			,TEXT("A")				,TEXT("B")				,TEXT("C")
,TEXT("D")			,TEXT("E")				,TEXT("F")				,TEXT("G")
,TEXT("H")			,TEXT("I")				,TEXT("J")				,TEXT("K")
,TEXT("L")			,TEXT("M")				,TEXT("N")				,TEXT("O")
,TEXT("P")			,TEXT("Q")				,TEXT("R")				,TEXT("S")
,TEXT("T")			,TEXT("U")				,TEXT("V")				,TEXT("W")
,TEXT("X")			,TEXT("Y")				,TEXT("Z")				,TEXT("OpenBracket")
,TEXT("Backslash")	,TEXT("CloseBracket")	,TEXT("Xor")			,TEXT("_")
,TEXT("Not")		,TEXT("a")				,TEXT("b")				,TEXT("c")
,TEXT("d")			,TEXT("e")				,TEXT("f")				,TEXT("g")
,TEXT("h")			,TEXT("i")				,TEXT("j")				,TEXT("k")
,TEXT("l")			,TEXT("m")				,TEXT("n")				,TEXT("o")
,TEXT("p")			,TEXT("q")				,TEXT("r")				,TEXT("s")
,TEXT("t")			,TEXT("u")				,TEXT("v")				,TEXT("w")
,TEXT("x")			,TEXT("y")				,TEXT("z")				,TEXT("OpenBrace")
,TEXT("Or")			,TEXT("CloseBrace")		,TEXT("Complement")		,TEXT("Or") };

/*-----------------------------------------------------------------------------
	Tokens.
-----------------------------------------------------------------------------*/

// Reads the next token. Returns 0 at the end of the input. A hint of an
// enum type lets the enum's tags be read as constants; NoConsts reads
// constants as plain identifiers.
// FUNCTION: EDITOR 0x102ACCB0
INT FScriptCompiler::GetToken( FToken& Token, const FPropertyBase* Hint, INT NoConsts )
{
	guard(FScriptCompiler::GetToken);
	Token.TokenName	= NAME_None;
	TCHAR c = GetLeadingChar();
	TCHAR p = PeekChar();
	if( c == 0 )
	{
		UngetChar();
		return 0;
	}
	Token.StartPos		= PrevPos;
	Token.StartLine		= PrevLine;
	if( (c>='A' && c<='Z') || (c>='a' && c<='z') || (c=='_') )
	{
		INT Length=0;
		do
		{
			Token.Identifier[Length++] = c;
			if( Length > NAME_SIZE )
				appThrowf( TEXT("Identifer length exceeds maximum of %i"), NAME_SIZE );
			c = GetChar();
		} while( ((c>='A')&&(c<='Z')) || ((c>='a')&&(c<='z')) || ((c>='0')&&(c<='9')) || (c=='_') );
		UngetChar();
		Token.Identifier[Length]=0;

		Token.TokenType = TOKEN_Identifier;
		Token.TokenName = FName( Token.Identifier, FNAME_Find );

		// vect(x,y,z) and rot(p,y,r) constants.
		if( Token.TokenName==NAME_Vect && !NoConsts && MatchSymbol(TEXT("(")) )
		{
			FVector V = FVector(0,0,0);
			if(!GetConstFloat(V.X))		appThrowf( TEXT("Missing X component of vector" ));
			if(!MatchSymbol(TEXT(","))) appThrowf( TEXT("Missing ',' in vector"         ));
			if(!GetConstFloat(V.Y))		appThrowf( TEXT("Missing Y component of vector" ));
			if(!MatchSymbol(TEXT(","))) appThrowf( TEXT("Missing ',' in vector"         ));
			if(!GetConstFloat(V.Z))		appThrowf( TEXT("Missing Z component of vector" ));
			if(!MatchSymbol(TEXT(")"))) appThrowf( TEXT("Missing ')' in vector"         ));

			Token.SetConstVector(V);
			return 1;
		}
		if( Token.TokenName==NAME_Rot && !NoConsts && MatchSymbol(TEXT("(")) )
		{
			FRotator R = FRotator(0,0,0);
			if(!GetConstInt(R.Pitch))   appThrowf( TEXT("Missing Pitch component of rotation" ));
			if(!MatchSymbol(TEXT(","))) appThrowf( TEXT("Missing ',' in rotation"             ));
			if(!GetConstInt(R.Yaw))     appThrowf( TEXT("Missing Yaw component of rotation"   ));
			if(!MatchSymbol(TEXT(","))) appThrowf( TEXT("Missing ',' in vector"               ));
			if(!GetConstInt(R.Roll))    appThrowf( TEXT("Missing Roll component of rotation"  ));
			if(!MatchSymbol(TEXT(")")))	appThrowf( TEXT("Missing ')' in vector"               ));

			Token.SetConstRotation(R);
			return 1;
		}
		if( Token.TokenName==NAME_True && !NoConsts )
		{
			Token.SetConstBool(1);
			return 1;
		}
		if( Token.TokenName==NAME_False && !NoConsts )
		{
			Token.SetConstBool(0);
			return 1;
		}
		if( Token.TokenName==NAME_ArrayCount && !NoConsts )
		{
			FToken TypeToken;
			RequireSizeOfParm( TypeToken, TEXT("'ArrayCount'") );
			if( TypeToken.ArrayDim<=1 )
				appThrowf( TEXT("ArrayCount argument is not an array") );
			Token.SetConstInt( TypeToken.ArrayDim );
			return 1;
		}
		if( Token.Matches(TEXT("None")) && !NoConsts )
		{
			Token.SetConstObject( NULL );
			return 1;
		}

		// A tag of the hinted enum.
		if( Hint && Hint->Type==CPT_Byte && Hint->Enum && Token.TokenName!=NAME_None && !NoConsts )
		{
			INT EnumIndex=INDEX_NONE;
			if( Hint->Enum->Names.FindItem( Token.TokenName, EnumIndex ) )
			{
				Token.SetConstByte(Hint->Enum,EnumIndex);
				return 1;
			}
		}

		// Class'Package.Name' object constants.
		if( !NoConsts && PeekSymbol(TEXT("'")) )
		{
			UClass* Type = FindObject<UClass>( ANY_PACKAGE, Token.Identifier );
			if
			(	Type
			&&	!Type->IsChildOf( AActor::StaticClass() )
			&&	!NoConsts
			&&	MatchSymbol(TEXT("'")) )
			{
				FString Str=TEXT("");
				CheckInScope( Type );
				do
				{
					FToken NameToken;
					if( !GetIdentifier(NameToken,1) )
						appThrowf( TEXT("Missing %s name"), Type->GetName() );
					if( Str!=TEXT("") )
						Str += TEXT(".");
					Str += NameToken.Identifier;
				} while( MatchSymbol(TEXT(".")) );

				UObject* Ob = UObject::StaticFindObject( Type, ANY_PACKAGE, *Str );
				if( Ob == NULL )
					appThrowf( TEXT("Can't find %s '%s'"), Type->GetName(), *Str );
				if( !MatchSymbol(TEXT("'")) )
					appThrowf( TEXT("Missing single quote after %s name"), Type->GetName() );
				CheckInScope( Ob );

				Token.SetConstObject( Ob );
				return 1;
			}
		}
		return 1;
	}
	else if( (c>='0' && c<='9') || ((c=='+' || c=='-') && (p>='0' && p<='9')) && !NoConsts )
	{
		// A number, decimal, hex or floating point.
		int  IsFloat = 0;
		int  Length  = 0;
		int  IsHex   = 0;
		do
		{
			if( c=='.' ) IsFloat = 1;
			if( c=='X' ) IsHex   = 1;

			Token.Identifier[Length++] = c;
			if( Length >= NAME_SIZE )
				appThrowf( TEXT("Number length exceeds maximum of %i "), NAME_SIZE );
			c = appToUpper(GetChar());
		} while( (c>='0' && c<='9') || c=='.' || c=='X' || (c>='A' && c<='F') );

		Token.Identifier[Length]=0;
		UngetChar();

		if( IsFloat )
		{
			Token.SetConstFloat( appAtof(Token.Identifier) );
		}
		else if( IsHex )
		{
			TCHAR* End = Token.Identifier + appStrlen(Token.Identifier);
			Token.SetConstInt( appStrtoi(Token.Identifier,&End,0) );
		}
		else
		{
			Token.SetConstInt( appAtoi(Token.Identifier) );
		}
		return 1;
	}
	else if( c=='\'' && !NoConsts)
	{
		// A name constant.
		int Length=0;
		c = GetChar();
		while( (c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') || (c=='_') || (c=='-') )
		{
			Token.Identifier[Length++] = c;
			if( Length > NAME_SIZE )
				appThrowf( TEXT("Name length exceeds maximum of %i"), NAME_SIZE );
			c = GetChar();
		}
		if( c != '\'' )
			appThrowf( TEXT("Illegal character in name") );
		Token.Identifier[Length]=0;

		Token.SetConstName( FName(Token.Identifier) );
		return 1;
	}
	else if( c=='"' )
	{
		// A string constant; a backslash takes the next character as it is.
		TCHAR Temp[MAX_STRING_CONST_SIZE];
		INT Length=0;
		c = GetChar(1);
		while( (c!='"') && !IsEOL(c) )
		{
			if( c==PATH_SEPARATOR[0] )
			{
				c = GetChar(1);
				if( IsEOL(c) )
					break;
			}
			Temp[Length++] = c;
			if( Length >= MAX_STRING_CONST_SIZE )
				appThrowf( TEXT("String constant exceeds maximum of %i characters"), MAX_STRING_CONST_SIZE );
			c = GetChar(1);
		}
		if( c!='"' )
			appThrowf( TEXT("Unterminated string constant") );

		Temp[Length]=0;

		Token.SetConstString(Temp);
		return 1;
	}
	else
	{
		// A symbol of one character, or one of the two-character ones
		// (and >>>).
		INT Length=0;
		Token.Identifier[Length++] = c;

		#define PAIR(cc,dd) ((c==cc)&&(d==dd))
		TCHAR d = GetChar();
		if
		(	PAIR('<','<')
		||	PAIR('>','>')
		||	PAIR('!','=')
		||	PAIR('<','=')
		||	PAIR('>','=')
		||	PAIR('+','+')
		||	PAIR('-','-')
		||	PAIR('+','=')
		||	PAIR('-','=')
		||	PAIR('*','=')
		||	PAIR('/','=')
		||	PAIR('&','&')
		||	PAIR('|','|')
		||	PAIR('^','^')
		||	PAIR('=','=')
		||	PAIR('*','*')
		||	PAIR('~','=')
		)
		{
			Token.Identifier[Length++] = d;
			if( c=='>' && d=='>' )
			{
				if( GetChar()=='>' )
					Token.Identifier[Length++] = '>';
				else
					UngetChar();
			}
		}
		else UngetChar();
		#undef PAIR

		Token.Identifier[Length] = 0;
		Token.TokenType = TOKEN_Symbol;
		Token.TokenName = FName( Token.Identifier, FNAME_Find );

		return 1;
	}
	return 0;
	unguard;
}

// The rest of the line (before any comment), as a string constant.
// FUNCTION: EDITOR 0x102ADFA0
INT FScriptCompiler::GetRawToken( FToken& Token )
{
	guard(FScriptCompiler::GetRawToken);

	TCHAR Temp[MAX_STRING_CONST_SIZE];
	INT Length=0;
	TCHAR c = GetLeadingChar();
	while( !IsEOL(c) )
	{
		if( (c=='/' && PeekChar()=='/') || (c=='/' && PeekChar()=='*') )
			break;
		Temp[Length++] = c;
		if( Length >= MAX_STRING_CONST_SIZE )
			appThrowf( TEXT("Identifier exceeds maximum of %i characters"), NAME_SIZE );
		c = GetChar(1);
	}
	UngetChar();

	while( Length>0 && (Temp[Length-1]==' ' || Temp[Length-1]==9 ) )
		Length--;
	Temp[Length]=0;

	Token.SetConstString(Temp);

	return Length>0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE1C0
INT FScriptCompiler::GetIdentifier( FToken& Token, INT NoConsts )
{
	guard(FScriptCompiler::GetIdentifier);

	if( !GetToken( Token, NULL, NoConsts ) )
		return 0;

	if( Token.TokenType == TOKEN_Identifier )
		return 1;

	UngetToken(Token);
	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE290
INT FScriptCompiler::GetSymbol( FToken& Token )
{
	guard(FScriptCompiler::GetSymbol);

	if( !GetToken(Token) )
		return 0;

	if( Token.TokenType == TOKEN_Symbol )
		return 1;

	UngetToken(Token);
	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE370
INT FScriptCompiler::GetConstInt( INT& Result, const TCHAR* Tag )
{
	guard(FScriptCompiler::GetConstInt);

	FToken Token;
	if( GetToken(Token) )
	{
		if( Token.GetConstInt(Result) ) return 1;
		else                            UngetToken(Token);
	}

	if( Tag ) appThrowf( TEXT("%s: Missing constant integer") );
	return 0;

	unguard;
}

// FUNCTION: EDITOR 0x102AE540
INT FScriptCompiler::GetConstFloat( FLOAT& Result, const TCHAR* Tag )
{
	guard(FScriptCompiler::GetConstFloat);

	FToken Token;
	if( GetToken(Token) )
	{
		if( Token.GetConstFloat(Result) )
			return 1;
		else
			UngetToken(Token);
	}

	if( Tag )
		appThrowf( TEXT("%s: Missing constant integer") );

	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE6F0
INT	FScriptCompiler::MatchIdentifier( FName Match )
{
	guard(FScriptCompiler::MatchIdentifier);
	FToken Token;

	if( !GetToken(Token) )
		return 0;

	if( (Token.TokenType==TOKEN_Identifier) && Token.TokenName==Match )
		return 1;

	UngetToken(Token);
	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE830
INT	FScriptCompiler::MatchSymbol( const TCHAR* Match )
{
	guard(FScriptCompiler::MatchSymbol);
	FToken Token;

	if( !GetToken(Token,NULL,1) )
		return 0;

	if( Token.TokenType==TOKEN_Symbol && !appStricmp(Token.Identifier,Match) )
		return 1;

	UngetToken(Token);
	return 0;
	unguard;
}

// FUNCTION: EDITOR 0x102AE9A0
INT FScriptCompiler::PeekSymbol( const TCHAR* Match )
{
	guard(FScriptCompiler::PeekSymbol);

	FToken Token;
	if( !GetToken(Token,NULL,1) )
		return 0;
	UngetToken(Token);

	return Token.TokenType==TOKEN_Symbol && appStricmp(Token.Identifier,Match)==0;
	unguard;
}

// FUNCTION: EDITOR 0x102AEB10
INT FScriptCompiler::PeekIdentifier( FName Match )
{
	guard(FScriptCompiler::PeekSymbol);

	FToken Token;
	if( !GetToken(Token,NULL,1) )
		return 0;
	UngetToken(Token);

	return Token.TokenType==TOKEN_Identifier && Token.TokenName==Match;
	unguard;
}

// Goes back to the start of the token.
// FUNCTION: EDITOR 0x102AEC50
void FScriptCompiler::UngetToken( FToken& Token )
{
	guardSlow(FScriptCompiler::UngetToken);
	InputPos	= Token.StartPos;
	InputLine   = Token.StartLine;
	unguardSlow;
}

// FUNCTION: EDITOR 0x102AEC80
void FScriptCompiler::RequireSymbol( const TCHAR* Match, const TCHAR* Tag )
{
	guardSlow(FScriptCompiler::RequireSymbol);
	if( !MatchSymbol(Match) )
		appThrowf( TEXT("Missing '%s' in %s"), Match, Tag );
	unguardSlow;
}

// FUNCTION: EDITOR 0x102AECC0
void FScriptCompiler::RequireIdentifier( FName Match, const TCHAR* Tag )
{
	guardSlow(FScriptCompiler::RequireSymbol);
	if( !MatchIdentifier(Match) )
		appThrowf( TEXT("Missing '%s' in %s"), Match, Tag );
	unguardSlow;
}

// Reads a parenthesised expression for its type only; the code it made
// is taken back out.
// FUNCTION: EDITOR 0x102AED00
void FScriptCompiler::RequireSizeOfParm( FToken& TypeToken, const TCHAR* Tag )
{
	guard(FScriptCompiler::RequireSizeOfParm);

	FRetryPoint Retry;
	InitRetry( Retry );

	RequireSymbol( TEXT("("), Tag );

	if( !CompileExpr( FPropertyBase(CPT_None), Tag, &TypeToken ) )
		appThrowf( TEXT("Bad or missing expression in %s"), Tag );

	RequireSymbol( TEXT(")"), Tag );

	PerformRetry( Retry, 1, 0 );

	unguard;
}

// Reads a class name, which may be qualified with its package.
// FUNCTION: EDITOR 0x102AEE90
UClass* FScriptCompiler::GetQualifiedClass( const TCHAR* Thing )
{
	guard(FScriptCompiler::GetQualifiedClass);
	UClass* Result = NULL;
	TCHAR ClassName[256]=TEXT("");
	while( 1 )
	{
		FToken Token;
		if( !GetIdentifier(Token) )
			break;
		appStrncat( ClassName, Token.Identifier, ARRAY_COUNT(ClassName) );
		if( !MatchSymbol(TEXT(".")) )
			break;
		appStrncat( ClassName, TEXT("."), ARRAY_COUNT(ClassName) );
	}
	if( ClassName[0] )
	{
		Result = FindObject<UClass>( ANY_PACKAGE, ClassName );
		if( !Result )
			appThrowf( TEXT("Class '%s' not found"), ClassName );
	}
	else if( Thing )
	{
		appThrowf( TEXT("%s: Missing class name"), Thing );
	}
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Fields.
-----------------------------------------------------------------------------*/

// The field of that name in the scope or a scope around it. If it is not
// of FieldClass, that is an error when Thing names what was wanted, and
// otherwise no match.
// FUNCTION: EDITOR 0x102AF090
UField* FScriptCompiler::FindField( UStruct* Scope, const TCHAR* InIdentifier, UClass* FieldClass, const TCHAR* Thing )
{
	guard(FScriptCompiler::FindField);
#line 1128
	check(InIdentifier);
	FName InName( InIdentifier, FNAME_Find );
	if( InName!=NAME_None )
	{
		for( Scope; Scope; Scope=Cast<UStruct>( Scope->GetOuter()) )
		{
			for( TFieldIterator<UField> It(Scope); It; ++It )
			{
				if( It->GetFName()==InName )
				{
					if( !It->IsA(FieldClass) )
					{
						if( Thing )
							appThrowf( TEXT("%s: expecting %s, got %s"), Thing, FieldClass->GetName(), It->GetClass()->GetName() );
						return NULL;
					}
					return *It;
				}
			}
		}
	}
	return NULL;
	unguard;
}

/*-----------------------------------------------------------------------------
	Enums, structs and constants.
-----------------------------------------------------------------------------*/

// enum Name { Tag, Tag, ... }
// FUNCTION: EDITOR 0x102AF240
UEnum* FScriptCompiler::CompileEnum( UStruct* Scope )
{
	guard(FScriptCompiler::CompileEnum);
#line 1163
	check(Scope);

	if( TopNest->NestType!=NEST_Class )
		appThrowf( TEXT("Enums can only be declared in class or struct scope") );

	FToken EnumToken;
	if( !GetIdentifier(EnumToken) )
		appThrowf( TEXT("Missing enumeration name") );

	// Only one definition per scope.
	UField* Existing = FindField( Scope, EnumToken.Identifier );
	if( Existing && Existing->GetOuter()==Scope )
		appThrowf( TEXT("enum: '%s' already defined here"), *EnumToken.TokenName );

	RequireSymbol( TEXT("{"), TEXT("'Enum'") );

	UEnum* Enum = new( Scope, EnumToken.Identifier, RF_Public )UEnum( NULL );
	Enum->Next = Scope->Children;
	Scope->Children = Enum;

	// The tags, separated by commas.
	FToken TagToken;
	while( GetIdentifier(TagToken) )
	{
		INT iFound;
		FName NewTag(TagToken.Identifier);
		if( Enum->Names.FindItem(NewTag,iFound) )
			appThrowf( TEXT("Duplicate enumeration tag %s"), TagToken.Identifier );
		Enum->Names.AddItem( NewTag );
		if( Enum->Names.Num() > 255 )
			appThrowf( TEXT("Exceeded maximum of 255 enumerators") );
		if( !MatchSymbol(TEXT(",")) )
			break;
	}
	if( !Enum->Names.Num() )
		appThrowf( TEXT("Enumeration must contain at least one enumerator") );

	RequireSymbol( TEXT("}"), TEXT("'Enum'") );

	return Enum;
	unguard;
}

// struct Name [extends Base] { members }
// FUNCTION: EDITOR 0x102AF5E0
UStruct* FScriptCompiler::CompileStruct( UStruct* Scope )
{
	guard(FScriptCompiler::CompileStruct);
#line 1217
	check(Scope);

	if( TopNest->NestType!=NEST_Class )
		appThrowf( TEXT("Enums can only be declared in class or struct scope") );

	FToken StructToken;
	if( !GetIdentifier(StructToken) )
		appThrowf( TEXT("Missing struct name") );

	UField* Existing = FindField( Scope, StructToken.Identifier );
	if( Existing && Existing->GetOuter()==Scope )
		appThrowf( TEXT("struct: '%s' already defined here"), *StructToken.TokenName );

	// The struct it extends, if any.
	UStruct* BaseStruct = NULL;
	if( MatchIdentifier(NAME_Expands) || MatchIdentifier(NAME_Extends) )
	{
		FToken ParentName;
		if( !GetIdentifier( ParentName ) )
			appThrowf( TEXT("'struct': Missing parent struct after 'Expands'") );
		BaseStruct = Cast<UStruct>( FindField( Scope, ParentName.Identifier, UStruct::StaticClass(), TEXT("'expands'") ) );
		if( !BaseStruct )
			appThrowf( TEXT("'expands': Can't find base struct '%s'"), ParentName.Identifier );
	}

	UStruct* Struct = new( Scope, StructToken.Identifier, RF_Public )UStruct(BaseStruct);
	Struct->Next = Scope->Children;
	Scope->Children = Struct;

	RequireSymbol( TEXT("{"), TEXT("'struct'") );

	// Members, up to the closing brace.
	INT NumElements=0;
	FToken Token;
	do
	{
		GetToken( Token );
		if( Token.Matches(NAME_Struct) )
		{
			guard(Struct);
			CompileStruct( Struct );
			RequireSymbol( TEXT(";"), TEXT("'struct'") );
			unguard;
		}
		else if
		(	Token.Matches(NAME_Const) )
		{
			guard(Const);
			CompileConst( Struct );
			RequireSymbol( TEXT(";"), TEXT("'const'") );
			unguard;
		}
		else if
		(	Token.Matches( NAME_Var ) )
		{
			guard(Var);

			// var() makes the members editable.
			DWORD EdFlags = 0;
			if( MatchSymbol(TEXT("(")) )
			{
				EdFlags |= CPF_Edit;
				RequireSymbol( TEXT(")"), TEXT("Editable 'struct' member variable") );
			}

			DWORD ObjectFlags=0;
			FPropertyBase OriginalProperty(CPT_None);
			GetVarType( Struct, OriginalProperty, ObjectFlags, CPF_ParmFlags, TEXT("'struct' member variable") );
			OriginalProperty.PropertyFlags |= EdFlags;
			FName Category = (EdFlags & CPF_Edit) ? FName( StructToken.Identifier, FNAME_Find ) : NAME_None;

			if( OriginalProperty.PropertyFlags & CPF_ParmFlags )
				appThrowf( TEXT("Illegal type modifiers in variable") );

			// Each name declared with this type.
			do
			{
				FPropertyBase Property = OriginalProperty;
				GetVarNameAndDim( Struct, Property, ObjectFlags, 0, 0, NULL, TEXT("Variable declaration"), Category, 0 );
			} while( MatchSymbol(TEXT(",")) );

			RequireSymbol( TEXT(";"), TEXT("'struct'") );
			NumElements++;
			unguard;
		}
		else if( !Token.Matches( TEXT("}") ) )
		{
			appThrowf( TEXT("'struct': Expecting 'Var', got '%s'"), Token.Identifier );
		}
	} while( !Token.Matches( TEXT("}") ) );
	FArchive DummyAr;
	Struct->Link( DummyAr, 1 );
	return Struct;
	unguard;
}

// const Name = Value
// FUNCTION: EDITOR 0x102AFE50
void FScriptCompiler::CompileConst( UStruct* Scope )
{
	guard(FScriptCompiler::CompileConst);
#line 1327
	check(Scope);

	FToken ConstToken;
	if( !GetIdentifier(ConstToken) )
		appThrowf( TEXT("Missing constant name") );

	FName ConstName = FName( ConstToken.Identifier, FNAME_Add );
	UField* Existing = FindField( Scope, ConstToken.Identifier );
	if( Existing && Existing->GetOuter()==Scope )
		appThrowf( TEXT("const: '%s' already defined"), *ConstToken.Identifier );

	RequireSymbol( TEXT("="), TEXT("'const'") );
	const TCHAR* Start = Input+InputPos;
	FToken ValueToken;
	if( !GetToken(ValueToken) )
		appThrowf( TEXT("const %s: Missing value"), *ConstName );
	if( ValueToken.TokenType != TOKEN_Const )
		appThrowf( TEXT("const %s: Value is not constant"), *ConstName );

	// The constant keeps its source text.
	TCHAR Value[1024];
	appStrncpy( Value, Start, Min(1024,Input+InputPos-Start+1) );

	UConst* NewConst = new(Scope,ConstName)UConst(NULL,Value);
	NewConst->Next = Scope->Children;
	Scope->Children = NewConst;

	unguard;
}

/*-----------------------------------------------------------------------------
	Retry points.
-----------------------------------------------------------------------------*/

// Notes where we are in the source and in the code, so that a guess
// which turns out wrong can be taken back.
// FUNCTION: EDITOR 0x102B0190
void FScriptCompiler::InitRetry( FRetryPoint& Retry )
{
	guardSlow(FScriptCompiler::InitRetry);

	Retry.Input     = Input;
	Retry.InputPos	= InputPos;
	Retry.InputLine	= InputLine;
	Retry.CodeTop	= TopNode->Script.Num();

	unguardSlow;
}

// Goes back to a retry point: in the code (Binary), the source (Text),
// or both.
// FUNCTION: EDITOR 0x102B0210
void FScriptCompiler::PerformRetry( FRetryPoint& Retry, UBOOL Binary, UBOOL Text )
{
	guardSlow(FScriptCompiler::PerformRetry);
	if( Text )
	{
		Input     = Retry.Input;
		InputPos  = Retry.InputPos;
		InputLine = Retry.InputLine;
	}
	if( Binary )
	{
#line 1396
		check(Retry.CodeTop <= TopNode->Script.Num());
		TopNode->Script.Remove( Retry.CodeTop, TopNode->Script.Num() - Retry.CodeTop );
#line 1398
		check(TopNode->Script.Num()==Retry.CodeTop);
	}
	unguardSlow;
}

// Moves the code emitted since HighRetry in front of the code emitted
// between LowRetry and HighRetry.
// FUNCTION: EDITOR 0x102B0370
void FScriptCompiler::CodeSwitcheroo( FRetryPoint& LowRetry, FRetryPoint& HighRetry )
{
	guardSlow(FScriptCompiler::CodeSwitcheroo);
	FMemMark Mark(GMem);
	INT HighSize = TopNode->Script.Num() - HighRetry.CodeTop;
	INT LowSize  = HighRetry.CodeTop   - LowRetry.CodeTop;

	BYTE* Temp = new(GMem,HighSize)BYTE;
	appMemcpy ( Temp,                                          &TopNode->Script(HighRetry.CodeTop),HighSize);
	appMemmove( &TopNode->Script(LowRetry.CodeTop + HighSize), &TopNode->Script(LowRetry.CodeTop), LowSize );
	appMemcpy ( &TopNode->Script(LowRetry.CodeTop           ), Temp,                             HighSize);

	Mark.Pop();
	unguardSlow;
}

/*-----------------------------------------------------------------------------
	Field expressions.
-----------------------------------------------------------------------------*/

// Compiles a variable, function call, enum tag or named constant called
// Token, looked up in Scope, together with the default., static.,
// global. and super. prefixes. Returns 0, having read nothing, when
// there is no such field; ResultType gets the expression's type.
// FUNCTION: EDITOR 0x102B04B0
UBOOL FScriptCompiler::CompileFieldExpr( UStruct* Scope, FPropertyBase& RequiredType, FToken Token, FToken& ResultType, UBOOL IsSelf, UBOOL IsConcrete )
{
	guard(FScriptCompiler::CompileFieldExpr);
	FRetryPoint Retry; InitRetry(Retry);
	UBOOL    ForceFinal = 0;
	UBOOL    Global     = 0;
	UBOOL    Super      = 0;
	UBOOL    Default    = 0;
	UBOOL    Static     = 0;
	UClass*  FieldClass = NULL;

	if( Token.Matches(NAME_Default) )
	{
		// default.Var: the class default of a variable.
		Default    = 1;
		FieldClass = UProperty::StaticClass();
		RequireSymbol( TEXT("."), TEXT("'default'") );
		GetToken(Token);
	}
	else if( Token.Matches(NAME_Static) )
	{
		// static.Func: a static function.
		Static     = 1;
		FieldClass = UFunction::StaticClass();
		RequireSymbol( TEXT("."), TEXT("'static'") );
		GetToken(Token);
	}
	else if( Token.Matches(NAME_Global) )
	{
		// global.Func: the class's own version, not the state's.
		if( !IsSelf )
			appThrowf( TEXT("Can only use 'global' with self") );
		if( !IsConcrete )
			appThrowf( TEXT("Can only use 'global' with concrete objects") );
		Scope      = Scope->GetOwnerClass();
		FieldClass = UFunction::StaticClass();
		Global     = 1;
		IsSelf     = 0;
		RequireSymbol( TEXT("."), TEXT("'global'") );
		GetToken(Token);
	}
	else if( Token.Matches(NAME_Super) && !PeekSymbol(TEXT("(")) )
	{
		// super.Func: the version the parent defines.
		if( !IsSelf )
			appThrowf( TEXT("Can only use 'super' with self") );

		while( Scope && !Scope->GetInheritanceSuper() )
			Scope = CastChecked<UStruct>( Scope->GetOuter() );
		if( !Scope )
			appThrowf( TEXT("Can't use 'super': no superclass") );
		Scope = Scope->GetSuperStruct();

		FieldClass = UFunction::StaticClass();
		ForceFinal = 1;
		IsSelf     = 0;
		Super      = 1;
		RequireSymbol( TEXT("."), TEXT("'super'") );
		GetToken(Token);
	}
	else if( Token.Matches(NAME_Super) )
	{
		// super(Class).Func: the version a given ancestor has.
		if( !IsSelf )
			appThrowf( TEXT("Can only use 'super(classname)' with self") );
		RequireSymbol( TEXT("("), TEXT("'super'") );
		FToken ClassToken;
		if( !GetIdentifier(ClassToken) )
			appThrowf( TEXT("Missing class name") );
		Scope = FindObject<UClass>( ANY_PACKAGE, ClassToken.Identifier );
		if( !Scope )
			appThrowf( TEXT("Bad class name '%s'"), ClassToken.Identifier );
		if( !Scope->IsChildOf( Scope->GetOwnerClass() ) )
			appThrowf( TEXT("'Super(classname)': class '%s' does not expand '%s'"), ClassToken.Identifier, Scope->GetName(), Scope->GetName() );
		RequireSymbol( TEXT(")"), TEXT("'super(classname)'") );
		RequireSymbol( TEXT("."), TEXT("'super(classname)'") );
		FieldClass = UFunction::StaticClass();
		ForceFinal = 1;
		IsSelf     = 0;
		GetToken(Token);
	}

	UField* Field = FindField( Scope, Token.Identifier, FieldClass );
	if( Field && Field->GetClass()==UEnum::StaticClass() && MatchSymbol(TEXT(".")) )
	{
		// Enum.Tag, or Enum.EnumCount.
		UEnum* Enum = CastChecked<UEnum>( Field );
		INT EnumIndex = INDEX_NONE;
		if( !GetToken(Token) )
			appThrowf( TEXT("Missing enum tag after '%s'"), Enum->GetName() );
		else if( Token.TokenName==NAME_EnumCount )
			EnumIndex = Enum->Names.Num();
		else if( Token.TokenName==NAME_None || !Enum->Names.FindItem( Token.TokenName, EnumIndex ) )
			appThrowf( TEXT("Missing enum tag after '%s'"), Enum->GetName() );
		ResultType.SetConstByte( Enum, EnumIndex );
		ResultType.PropertyFlags &= ~CPF_OutParm;
		EmitConstant( ResultType );
		return 1;
	}
	else if( Field && Cast<UProperty>(Field) )
	{
		// A variable.
		UProperty* Property = CastChecked<UProperty>( Field );
		if( !(Property->GetFlags() & RF_Public) && (Property->GetOwnerClass()!=Class) )
			appThrowf( TEXT("Can't access private variable '%s' in '%s'"), Property->GetName(), Property->GetOwnerClass()->GetName() );
		if( Default && Property->GetOuter()->GetClass()!=UClass::StaticClass() )
			appThrowf( TEXT("You can't access the default value of static and local variables") );
		if( !IsConcrete && !Default && Property->GetOuter()->GetClass()!=UFunction::StaticClass() )
			appThrowf( TEXT("You can only access default values of variables here") );

		if( Cast<UBoolProperty>(Property) )
			Writer << EX_BoolVariable;
		EExprToken ExprToken = Default ? EX_DefaultVariable : Property->GetOuter()->GetClass()==UFunction::StaticClass() ? EX_LocalVariable : EX_InstanceVariable;
		Writer << ExprToken;
		Writer << Property;

		// Variables can be assigned to.
		ResultType = FPropertyBase( Property );
		ResultType.PropertyFlags |= CPF_OutParm;

		// Object.Class is a class of this class, and Object.Outer is an
		// object of the class's within-class.
		if( Property->GetFName()==NAME_Class && Property->GetOuter()==UObject::StaticClass() )
			ResultType.MetaClass = Scope->GetOwnerClass();
		if( Property->GetFName()==NAME_Outer && Property->GetOuter()==UObject::StaticClass() )
			ResultType.PropertyClass = Scope->GetOwnerClass()->ClassWithin;
		return 1;
	}
	else if( Field && Field->GetClass()==UFunction::StaticClass() && MatchSymbol(TEXT("(")) )
	{
		// A function call.
		UFunction* Function = CastChecked<UFunction>( Field );
		GotAffector = 1;

		if( Function->FunctionFlags & FUNC_Latent )
			CheckAllow( Function->GetName(), ALLOW_StateCmd );
		if( !(Function->FunctionFlags & FUNC_Static) && !IsConcrete )
			appThrowf( TEXT("Can't call instance functions from within static functions") );
		if( Static && !(Function->FunctionFlags & FUNC_Static) )
			appThrowf( TEXT("Function '%s' is not static"), Function->GetName() );
		if( (Function->FunctionFlags & FUNC_Iterator) )
		{
			CheckAllow( Function->GetName(), ALLOW_Iterator );
			TopNest->Allow &= ~ALLOW_Iterator;
		}

		EmitStackNodeLinkFunction( Function, ForceFinal, Global );

		// An iterator taking (class C, out Object O) gives O the class
		// passed as C.
		UBOOL IsIteratorCast = 0;
		if
		(	(Function->FunctionFlags & FUNC_Iterator)
		&&	(Function->NumParms>=2) )
		{
			TFieldIterator<UProperty> It(Function);
			UObjectProperty* A=Cast<UObjectProperty>(*It); ++It;
			UObjectProperty* B=Cast<UObjectProperty>(*It);
			if( A && B && A->PropertyClass==UClass::StaticClass() )
				IsIteratorCast=1;
		}
		UClass* IteratorClass = NULL;

		// The arguments.
		FToken ParmToken[MAX_FUNC_PARMS];
		INT Count=0;
		for( TFieldIterator<UProperty> It(Function); It && (It->PropertyFlags&(CPF_Parm|CPF_ReturnParm))==CPF_Parm; ++It,++Count )
		{
			FPropertyBase Parm = FPropertyBase( *It );
			if( Parm.PropertyFlags & CPF_ReturnParm )
				break;

			if( Count==1 && IteratorClass )
				Parm.PropertyClass = IteratorClass;

			if( Count!=0 && !MatchSymbol(TEXT(",")) )
			{
				// The remaining parameters must all be optional.
				if( !(Parm.PropertyFlags & CPF_OptionalParm) )
					appThrowf( TEXT("Call to '%s': missing or bad parameter %i"), Function->GetName(), Count+1 );
				break;
			}

			INT Result = CompileExpr( Parm, NULL, &ParmToken[Count] );
			if( Result == -1 )
			{
				appThrowf( TEXT("Call to '%s': type mismatch in parameter %i"), Token.Identifier, Count+1 );
			}
			else if( Result == 0 )
			{
				// Left out: only optional parameters can be.
				if( !(Parm.PropertyFlags & CPF_OptionalParm) )
					appThrowf( TEXT("Call to '%s': bad or missing parameter %i"), Token.Identifier, Count+1 );
				if( PeekSymbol(TEXT(")")) )
					break;
				else
					Writer << EX_Nothing;
			}
			else if( IsIteratorCast && Count==0 )
				ParmToken[Count].GetConstObject( UClass::StaticClass(), *(UObject**)&IteratorClass );
		}
		for( It; It && (It->PropertyFlags&(CPF_Parm|CPF_ReturnParm))==CPF_Parm; ++It )
#line 1661
			check(It->PropertyFlags & CPF_OptionalParm);

		FToken Temp;
		if( !GetToken(Temp) || Temp.TokenType!=TOKEN_Symbol )
			appThrowf( TEXT("Call to '%s': Bad expression or missing ')'"), Token.Identifier );
		if( !Temp.Matches(TEXT(")")) )
			appThrowf( TEXT("Call to '%s': Bad '%s' or missing ')'"), Token.Identifier, Temp.Identifier );

		Writer << EX_EndFunctionParms;

		if( It && (It->PropertyFlags & CPF_ReturnParm) )
		{
			ResultType = FPropertyBase( *It );
			ResultType.PropertyFlags &= ~CPF_OutParm;

			// Spawn returns an actor of the class it was given.
			if( Token.Matches(NAME_Spawn) )
				ResultType.PropertyClass = ParmToken[0].MetaClass;
		}
		else
		{
			ResultType = FToken(FPropertyBase(CPT_None));
		}

		// A call's result cannot be assigned to.
		ResultType.PropertyFlags &= ~CPF_OutParm;

		return 1;
	}
	else if( Field && Field->GetClass()==UConst::StaticClass() )
	{
		// A named constant: read its text as a token.
		UConst* Const = CastChecked<UConst>( Field );
		FRetryPoint Retry; InitRetry(Retry);
		Input = *Const->Value;
		InputPos = 0;
		if( !GetToken( ResultType, &RequiredType ) || ResultType.TokenType!=TOKEN_Const )
			appThrowf( TEXT("Error in constant") );
		PerformRetry(Retry,0,1);
		ResultType.AttemptToConvertConstant( RequiredType );
		ResultType.PropertyFlags &= ~CPF_OutParm;
		EmitConstant( ResultType );
		return 1;
	}
	else
	{
		if( FieldClass )
			appThrowf( TEXT("Unknown %s '%s' in '%s'"), FieldClass->GetName(), Token.Identifier, Scope->GetFullName() );
		PerformRetry( Retry );
		return 0;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Conversion costs.
-----------------------------------------------------------------------------*/

// How good a match Source is for a parameter of type Dest, lower being
// better: 0 for the same type, 1 and up for a subclass (one per step),
// 101 to 104 for conversions, MAXINT when it cannot be passed at all.
// FUNCTION: EDITOR 0x102B2740
int FScriptCompiler::ConversionCost( const FPropertyBase& Dest, const FPropertyBase& Source )
{
	guard(FScriptCompiler::ConversionCost);
	DWORD Conversion = GetConversion( Dest, Source );

	if( Dest.MatchesType(Source,1) )
	{
		return 0;
	}
	else if( Dest.PropertyFlags & CPF_OutParm )
	{
		// Out parameters take only their own type.
		return MAXINT;
	}
	else if( Dest.MatchesType(Source,0) )
	{
		int Result = 1;
		if( Source.Type==CPT_ObjectReference && Source.PropertyClass!=NULL )
		{
#line 1762
			check(Dest.Type==CPT_ObjectReference);
#line 1763
			check(Dest.PropertyClass!=NULL);
			for( UClass* Test=Source.PropertyClass; Test && Test!=Dest.PropertyClass; Test=Test->GetSuperClass() )
				Result++;
#line 1766
			check(Test!=NULL);
		}
		return Result;
	}
	else if( Dest.ArrayDim!=1 || Source.ArrayDim!=1 )
	{
		return MAXINT;
	}
	else if( Dest.Type==CPT_Byte && Dest.Enum!=NULL )
	{
		return MAXINT;
	}
	else if( Dest.Type==CPT_ObjectReference && Dest.PropertyClass!=NULL )
	{
		return MAXINT;
	}
	else if( (Dest.PropertyFlags & CPF_CoerceParm) ? (Conversion==EX_Max) : !(Conversion & AUTOCONVERT) )
	{
		return MAXINT;
	}
	else if( GetConversion( Dest, Source ) & TRUNCATE )
	{
		return 104;
	}
	else if( (Source.Type==CPT_Int || Source.Type==CPT_Byte) && Dest.Type==CPT_Float )
	{
		return 103;
	}
	else
	{
		return 101;
	}
	unguard;
}

// Calibration only: VC6 orders some reloads by how many symbols are declared
// before a function, and an empty struct counts as eight. This one sets it
// for FPropertyBase's constructor, compiled after CompileFieldExpr.
struct FScriptCompilerSymbolCount {};
#line 1627
// Class(Expr), or Class<Meta>(Expr): a cast checked when the script
// runs. Returns 0, having read nothing, when this is not one.
// FUNCTION: EDITOR 0x102B2EF0
UBOOL FScriptCompiler::CompileDynamicCast( FToken Token, FToken& ResultType )
{
	guard(FScriptCompiler::CompileDynamicCast);
	FRetryPoint LowRetry; InitRetry(LowRetry);
	if( !MatchSymbol(TEXT("(")) && !PeekSymbol(TEXT("<")) )
		return 0;
	UClass* DestClass = FindObject<UClass>( ANY_PACKAGE, Token.Identifier );
	if( !DestClass )
	{
		PerformRetry( LowRetry );
		return 0;
	}
	UClass* MetaClass = UObject::StaticClass();
	if( DestClass==UClass::StaticClass() )
	{
		if( MatchSymbol(TEXT("<")) )
		{
			FToken Token;
			if( !GetIdentifier(Token) )
				return 0;
			MetaClass = FindObject<UClass>( ANY_PACKAGE, Token.Identifier );
			if( !MetaClass || !MatchSymbol(TEXT(">")) || !MatchSymbol(TEXT("(")) )
			{
				PerformRetry( LowRetry );
				return 0;
			}
		}
	}

	// The expression and the closing parenthesis; without them this is
	// a function call.
	FToken TempType;
	FPropertyBase RequiredType( UObject::StaticClass() );
	if
	(	CompileExpr(RequiredType, NULL, &TempType)!=1
	||	!MatchSymbol(TEXT(")")) )
	{
		PerformRetry( LowRetry );
		return 0;
	}
	CheckInScope( DestClass );

	if
	(	(!TempType.PropertyClass || TempType.PropertyClass->IsChildOf(DestClass))
	&&	(TempType.PropertyClass!=UClass::StaticClass() || DestClass!=UClass::StaticClass() || TempType.MetaClass->IsChildOf(MetaClass) ) )
	{
		// Already of that class.
		appThrowf
		(
			TEXT("Cast from '%s' to '%s' is unnecessary"),
			TempType.PropertyClass ? TempType.PropertyClass->GetName() : TEXT("None"),
			DestClass->GetName()
		);
	}
	else if
	(	(DestClass->IsChildOf(TempType.PropertyClass))
	&&	(DestClass!=UClass::StaticClass() || TempType.MetaClass==NULL || MetaClass->IsChildOf(TempType.MetaClass) ) )
	{
		// A downcast: the cast token goes in front of the expression.
		FRetryPoint HighRetry; InitRetry(HighRetry);
		if( DestClass==UClass::StaticClass() )
		{
			Writer << EX_MetaCast;
			Writer << MetaClass;
		}
		else
		{
			Writer << EX_DynamicCast;
			Writer << DestClass;
		}
		CodeSwitcheroo(LowRetry,HighRetry);
	}
	else
	{
		appThrowf( TEXT("Cast from '%s' to '%s' will always fail"), TempType.PropertyClass->GetName(), DestClass->GetName() );
	}

	// The result is a value, not a variable.
	ResultType = FToken( FPropertyBase( DestClass ) );
	if( ResultType.PropertyClass == UClass::StaticClass() )
		ResultType.MetaClass = MetaClass;
	return 1;
	unguard;
}

/*-----------------------------------------------------------------------------
	Expressions.
-----------------------------------------------------------------------------*/

// Compiles an expression whose operators bind tighter than
// MaxPrecedence. Returns 1 when one of RequiredType (any type for
// CPT_None) was compiled, 0 when there was none, and -1 when its type
// does not fit; with an ErrorTag, the last two are errors.
// FUNCTION: EDITOR 0x102B33F0
UBOOL FScriptCompiler::CompileExpr( FPropertyBase RequiredType, const TCHAR* ErrorTag, FToken* ResultToken, INT MaxPrecedence, FPropertyBase* HintType )
{
	guard(FScriptCompiler::CompileExpr);
	FRetryPoint LowRetry; InitRetry(LowRetry);

	FPropertyBase P(CPT_None);
	FToken Token(P);
	if( !GetToken( Token, HintType ? HintType : &RequiredType ) )
	{
		(FPropertyBase&)Token = FPropertyBase( CPT_None );
	}
	else if( Token.TokenType == TOKEN_Const )
	{
		Token.AttemptToConvertConstant( RequiredType );
		Token.PropertyFlags &= ~CPF_OutParm;
		EmitConstant( Token );
	}
	else if( Token.Matches(TEXT("(")) )
	{
		if( !CompileExpr( RequiredType, NULL, &Token ) )
			appThrowf( TEXT("Bad or missing expression in parenthesis") );
		RequireSymbol( TEXT(")"), TEXT("expression") );
		if( Token.Type == CPT_None )
			appThrowf( TEXT("Bad or missing expression in parenthesis") );
	}
	else if
	((	Token.TokenName==NAME_Byte
	||	Token.TokenName==NAME_Int
	||	Token.TokenName==NAME_Bool
	||	Token.TokenName==NAME_Float
	||	Token.TokenName==NAME_Name
	||	Token.TokenName==NAME_String
	||	Token.TokenName==NAME_Struct
	||	Token.TokenName==NAME_Vector
	||	Token.TokenName==NAME_Rotator )
	&&	MatchSymbol(TEXT("(")) )
	{
		// Type(Expr): an explicit conversion.
		FPropertyBase ToType(CPT_None);
		if( Token.TokenName==NAME_Vector )
		{
			ToType = FPropertyBase( FindObjectChecked<UStruct>( ANY_PACKAGE, TEXT("Vector") ));
		}
		else if( Token.TokenName==NAME_Rotator )
		{
			ToType = FPropertyBase( FindObjectChecked<UStruct>( ANY_PACKAGE, TEXT("Rotator") ));
		}
		else
		{
			EPropertyType T
			=	Token.TokenName==NAME_Byte				? CPT_Byte
			:	Token.TokenName==NAME_Int				? CPT_Int
			:	Token.TokenName==NAME_Bool				? CPT_Bool
			:	Token.TokenName==NAME_Float				? CPT_Float
			:	Token.TokenName==NAME_Name				? CPT_Name
			:	Token.TokenName==NAME_String			? CPT_String
			:	Token.TokenName==NAME_Struct			? CPT_Struct
			:   CPT_None;
#line 1985
			check(T!=CPT_None);
			ToType = FPropertyBase( T );
		}

		FToken FromType;
		CompileExpr( FPropertyBase(CPT_None), *Token.TokenName, &FromType );
		if( FromType.Type == CPT_None )
			appThrowf( TEXT("'%s' conversion: Bad or missing expression"), *Token.TokenName );

		DWORD Conversion = GetConversion( ToType, FromType );
		if( Conversion != EX_Max )
		{
			// The conversion token goes in front of the expression.
			FRetryPoint HighRetry; InitRetry(HighRetry);
			Writer << (EExprToken)(Conversion & CONVERT_MASK);
			CodeSwitcheroo(LowRetry,HighRetry);
			Token = FToken(ToType);
		}
		else if( ToType.Type == FromType.Type )
			appThrowf( TEXT("No need to cast '%s' to itself"), *FName((EName)ToType.Type) );
		else
			appThrowf( TEXT("Can't convert '%s' to '%s'"), *FName((EName)FromType.Type), *FName((EName)ToType.Type) );

		Token.PropertyFlags &= ~CPF_OutParm;
		if( !MatchSymbol(TEXT(")")) )
			appThrowf( TEXT("Missing ')' in type conversion") );
	}
	else if( Token.TokenName==NAME_Self )
	{
		CheckAllow( TEXT("'self'"), ALLOW_Instance );
		Writer << EX_Self;
		Token = FToken(FPropertyBase( Class ));
	}
	else if( Token.TokenName==NAME_New )
	{
		// new [(Outer [, Name [, Flags]])] Class
		Writer << EX_New;
		UBOOL Paren = MatchSymbol(TEXT("(")) && !MatchSymbol(TEXT(")")), Going = Paren;
		UClass* ParentClass = Class;

		if( Going )
		{
			FToken NewParent;
			CompileExpr( FPropertyBase(UObject::StaticClass()), TEXT("'new' parent object"), &NewParent );
			if( !NewParent.PropertyClass )
				NewParent.PropertyClass = UObject::StaticClass();
			ParentClass = NewParent.PropertyClass;
			Going = MatchSymbol(TEXT(","));
		}
		else Writer << EX_Nothing;

		if( Going )
		{
			CompileExpr( FPropertyBase(CPT_Name), TEXT("'new' name") );
			Going = MatchSymbol(TEXT(","));
		}
		else Writer << EX_Nothing;

		if( Going )
		{
			CompileExpr( FPropertyBase(CPT_Int), TEXT("'new' flags") );
		}
		else Writer << EX_Nothing;
		if( Paren )
			RequireSymbol( TEXT(")"), TEXT("'new'") );

		FToken NewClass;
		CompileExpr( FPropertyBase(UClass::StaticClass(),UObject::StaticClass()), TEXT("'new'"), &NewClass );
		if( !NewClass.MetaClass )
			appThrowf( TEXT("'new': Invalid class") );
#line 2066
		check(NewClass.MetaClass->ClassWithin);
		Token = FToken(NewClass.MetaClass);

		// The new object must live in an object of its within-class.
		if( !ParentClass || !ParentClass->IsChildOf(NewClass.MetaClass->ClassWithin) )
			appThrowf( TEXT("'new': %s objects must reside in %s objects, not %s objects"), NewClass.MetaClass->GetName(), NewClass.MetaClass->ClassWithin->GetName(), ParentClass->GetName() );

		if( MatchSymbol( TEXT("(")) )
			RequireSymbol( TEXT(")"), TEXT("'new' constructor parameters") );
	}
	else if( CompileDynamicCast( FToken(Token), Token) )
	{
	}
	else if( CompileFieldExpr( TopNode, RequiredType, Token, Token, 1, (TopNest->Allow&ALLOW_Instance)!=0 ) )
	{
	}
	else
	{
		// Not the start of an expression.
		UngetToken( Token );
		(FPropertyBase&)Token = FPropertyBase( CPT_None );
	}

	// Array elements, struct members and object contexts.
	for( ; ; )
	{
		if( Token.ArrayDim!=1 )
		{
			if( !MatchSymbol(TEXT("[")) )
				break;

			FRetryPoint HighRetry; InitRetry(HighRetry);
			if( Token.ArrayDim>1 )
				Writer << EX_ArrayElement;
			else
				Writer << EX_DynArrayElement;

			Token.ArrayDim = 1;
			CompileExpr( FPropertyBase(CPT_Int), TEXT("array index") );
			if( !MatchSymbol(TEXT("]")) )
				appThrowf( TEXT("%s is an array; expecting ']'"), Token.Identifier );

			CodeSwitcheroo( LowRetry, HighRetry );
		}
		else if( Token.Type==CPT_Struct && MatchSymbol(TEXT(".")) )
		{
#line 2120
			check(Token.Struct!=NULL);
			FToken Tag; GetToken(Tag);
			UProperty* Member=NULL;
			for( TFieldIterator<UProperty> It(Token.Struct); It && !Member; ++It )
				if( It->GetFName() == Tag.TokenName )
					Member = *It;
			if( !Member )
				appThrowf( TEXT("Unknown member '%s' in struct '%s'"), Tag.Identifier, Token.Struct->GetName() );
			DWORD OriginalFlags      = Token.PropertyFlags;
			(FPropertyBase&)Token    = FPropertyBase( Member );
			Token.PropertyFlags      = OriginalFlags | (Token.PropertyFlags & CPF_PropagateFromStruct);

			FRetryPoint HighRetry; InitRetry(HighRetry);
			if( Member->IsA(UBoolProperty::StaticClass()) )
				Writer << EX_BoolVariable;
			Writer << EX_StructMember;
			Writer << Member;
			CodeSwitcheroo( LowRetry, HighRetry );
		}
		else if( Token.Type==CPT_ObjectReference && MatchSymbol(TEXT(".")) )
		{
			// Object.Member
#line 2143
			check(Token.PropertyClass!=NULL);
			FToken OriginalToken = Token;

			Class->AddDependency( OriginalToken.PropertyClass, 0 );

			// Class.default.Var and Class.static.Func
			if( Token.PropertyClass==UClass::StaticClass() )
			{
#line 2152
				check(Token.MetaClass);
				Class->AddDependency( Token.MetaClass, 0 );
				if( PeekIdentifier(NAME_Default) || PeekIdentifier(NAME_Static) )
				{
					FRetryPoint HighRetry; InitRetry(HighRetry);
					Writer << EX_ClassContext;
					CodeSwitcheroo( LowRetry, HighRetry );

					GetToken(Token);
					FRetryPoint ContextStart; InitRetry(ContextStart);
					if( !CompileFieldExpr( Token.MetaClass, RequiredType, FToken(Token), Token, 0, 0 ) )
						appThrowf( TEXT("'%s': Bad context expression"), Token.MetaClass->GetName() );

					// How far to skip, and the result's size, for when the
					// context is None.
					FRetryPoint ContextEnd; InitRetry(ContextEnd);
					_WORD wSkip = TopNode->Script.Num() - ContextStart.CodeTop; Writer << wSkip;
					EmitSize( Token.GetSize(), TEXT("Context expression") );
					CodeSwitcheroo( ContextStart, ContextEnd );
					continue;
				}
			}

			FRetryPoint HighRetry; InitRetry(HighRetry);
			Writer << EX_Context;
			CodeSwitcheroo( LowRetry, HighRetry );

			FToken TempToken;
			GetToken(TempToken);

			FRetryPoint ContextStart; InitRetry(ContextStart);
			if(	!CompileFieldExpr( OriginalToken.PropertyClass, RequiredType, FToken(TempToken), Token, 0, 1 ) )
				appThrowf( TEXT("Unrecognized member '%s' in class '%s'"), TempToken.Identifier, OriginalToken.PropertyClass->GetName() );

			FRetryPoint ContextEnd; InitRetry(ContextEnd);
			_WORD wSkip = TopNode->Script.Num() - ContextStart.CodeTop; Writer << wSkip;
			EmitSize( Token.GetSize(), TEXT("Context expression") );
			CodeSwitcheroo( ContextStart, ContextEnd );
		}
		else break;
	}

	// An operator may follow.
	Test:
	FToken OperToken;
	INT Precedence=0, BestMatch=0, Matches=0, NumParms=3;
	TArray<UFunction*>OperLinks;
	UFunction* BestOperLink;
	UBOOL IsPreOperator = Token.Type==CPT_None;
	DWORD RequiredFunctionFlags = (IsPreOperator ? FUNC_PreOperator : 0) | FUNC_Operator;
	if( GetToken(OperToken,NULL,1) )
	{
		if( OperToken.TokenName != NAME_None )
		{
			// Every operator of that name and kind in scope.
			for( INT i=NestLevel-1; i>=1; i-- )
			{
				for( TFieldIterator<UFunction> It(Nest[i].Node); It; ++It )
				{
					if
					(	It->FriendlyName==OperToken.TokenName
					&&	RequiredFunctionFlags==(It->FunctionFlags & (FUNC_PreOperator|FUNC_Operator)) )
					{
						OperLinks.AddItem( *It );
						Precedence = It->OperPrecedence;
						NumParms   = Min(NumParms,(INT)It->NumParms);
					}
				}
			}

			// Only an operator that binds tighter than the caller's is
			// taken here.
			if( OperLinks.Num()>0 && Precedence<MaxPrecedence )
			{
				FRetryPoint MidRetry; InitRetry(MidRetry);
				FPropertyBase NewRequiredType(CPT_None);
				FToken NewResultType;
				if( NumParms==3 || IsPreOperator )
				{
					TCHAR NewErrorTag[80];
					appSprintf( NewErrorTag, TEXT("Following '%s'"), *OperToken.TokenName );
					CompileExpr( NewRequiredType, NewErrorTag, &NewResultType, Precedence, &Token );
					if( NewResultType.Type == CPT_None )
						appThrowf( TEXT("Bad or missing expression after '%s'"), *OperToken.TokenName );
				}

				// The overload whose parameters need the cheapest
				// conversions.
				BestOperLink = NULL;
				UBOOL AnyLeftValid=0, AnyRightValid=0;
				for( INT i=0; i<OperLinks.Num(); i++ )
				{
					UFunction*  Node      = OperLinks(i);
					INT			ThisMatch = 0;
					TFieldIterator<UProperty> It(Node);

					if( Node->NumParms==3 || !IsPreOperator )
					{
						UProperty* Parm1 = *It; ++It;
						INT Cost         = ConversionCost(FPropertyBase(Parm1),Token);
						ThisMatch        = Cost;
						AnyLeftValid     = AnyLeftValid || Cost!=MAXINT;
					}

					if( Node->NumParms == 3 || IsPreOperator )
					{
						UProperty* Parm2 = *It; ++It;
						INT Cost         = ConversionCost(FPropertyBase(Parm2),NewResultType);
						ThisMatch        = Max(ThisMatch,Cost);
						AnyRightValid    = AnyRightValid || Cost!=MAXINT;
					}

					if( (!BestOperLink || ThisMatch<BestMatch) && (Node->NumParms==NumParms) )
					{
						BestOperLink = OperLinks(i);
						BestMatch    = ThisMatch;
						Matches      = 1;
					}
					else if( ThisMatch == BestMatch ) Matches++;
				}
				if( BestMatch == MAXINT )
				{
					if
					(	(appStrcmp(*OperToken.TokenName,TEXT("=="))==0 || appStrcmp(*OperToken.TokenName,TEXT("!="))==0)
					&&	Token.Type==CPT_Struct
					&&	NewResultType.Type==CPT_Struct
					&&	Token.Struct==NewResultType.Struct )
					{
						// Structs of one type compare member by member.
						FRetryPoint HighRetry; InitRetry(HighRetry);
						if( appStrcmp(*OperToken.TokenName,TEXT("=="))==0 )
							Writer << EX_StructCmpEq;
						else
							Writer << EX_StructCmpNe;
						Writer << Token.Struct;
						CodeSwitcheroo( LowRetry, HighRetry );
						Token = FToken(FPropertyBase(CPT_Bool));
						goto Test;
					}
					else if( AnyLeftValid && !AnyRightValid )
						appThrowf( TEXT("Right type is incompatible with '%s'"), *OperToken.TokenName );
					else if( AnyRightValid && !AnyLeftValid )
						appThrowf( TEXT("Left type is incompatible with '%s'"), *OperToken.TokenName );
					else
						appThrowf( TEXT("Types are incompatible with '%s'"), *OperToken.TokenName );
				}
				else if( Matches > 1 )
				{
					appThrowf( TEXT("Operator '%s': Can't resolve overload (%i matches of quality %i)"), *OperToken.TokenName, Matches, BestMatch );
				}
				else
				{
					// The code is now [Expr1][Expr2], split at MidRetry.
					// Put in the conversions each side needs and move the
					// call in front, to get
					// [Call][Conv1][Expr1][Skip][Conv2][Expr2][EndParms].
#line 2327
					check(BestOperLink);
					TFieldIterator<UProperty> It(BestOperLink);
					UProperty* OperParm1 = *It;
					if( !IsPreOperator )
						++It;
					UProperty* OperParm2 = *It;
					UProperty* OperReturn = BestOperLink->GetReturnProperty();
#line 2334
					check(OperReturn);

					if( BestOperLink->NumParms==3 || IsPreOperator )
					{
						if( OperParm2->PropertyFlags & CPF_OutParm )
							GotAffector = 1;
						if( NewResultType.Type != FPropertyBase(OperParm2).Type )
						{
							FRetryPoint HighRetry; InitRetry(HighRetry);
							Writer << (EExprToken)(GetConversion(FPropertyBase(OperParm2),NewResultType) & CONVERT_MASK);
							CodeSwitcheroo(MidRetry,HighRetry);
						}
						if( OperParm2->PropertyFlags & CPF_SkipParm )
						{
							// Short-circuit operators can jump over the
							// right-hand side.
							FRetryPoint HighRetry; InitRetry(HighRetry);
							_WORD wOffset = 1 + HighRetry.CodeTop - MidRetry.CodeTop;
							Writer << EX_Skip;
							Writer << wOffset;
							CodeSwitcheroo(MidRetry,HighRetry);
						}
					}

					if( !IsPreOperator )
					{
						if( OperParm1->PropertyFlags & CPF_OutParm )
							GotAffector = 1;
						if( Token.Type != FPropertyBase(OperParm1).Type  )
						{
							FRetryPoint HighRetry; InitRetry(HighRetry);
							Writer << (EExprToken)(GetConversion(FPropertyBase(OperParm1),Token) & CONVERT_MASK);
							CodeSwitcheroo(LowRetry,HighRetry);
						}
					}

					FRetryPoint HighRetry; InitRetry(HighRetry);
					EmitStackNodeLinkFunction( BestOperLink, 1, 0 );
					CodeSwitcheroo(LowRetry,HighRetry);

					Writer << EX_EndFunctionParms;

					Token = FPropertyBase(OperReturn);
					Token.PropertyFlags &= ~CPF_OutParm;
					goto Test;
				}
			}
		}
	}
	UngetToken(OperToken);

	if( Token.Type==CPT_None && RequiredType.Type!=CPT_None )
	{
		if( ErrorTag )
			appThrowf( TEXT("Bad or missing expression in %s"), ErrorTag );
		if( ResultToken )
			*ResultToken = Token;
		return 0;
	}

	if( !RequiredType.MatchesType(Token,0) )
	{
		DWORD Conversion = GetConversion( RequiredType, Token );
		if( RequiredType.PropertyFlags & CPF_OutParm )
		{
			// A variable is wanted, which cannot be converted.
			if( ErrorTag )
			{
				if( Token.TokenType == TOKEN_Const )
					appThrowf( TEXT("Expecting a variable, not a constant") );
				else if( Token.PropertyFlags & CPF_Const )
					appThrowf( TEXT("Const mismatch in Out variable %s"), ErrorTag );
				else
					appThrowf( TEXT("Type mismatch in Out variable %s"), ErrorTag );
			}
			if( ResultToken )
				*ResultToken = Token;
			return -1;
		}
		else if( RequiredType.ArrayDim!=1 || Token.ArrayDim!=1 )
		{
			if( ErrorTag )
				appThrowf( TEXT("Array mismatch in %s"), ErrorTag );
			if( ResultToken )
				*ResultToken = Token;
			return -1;
		}
		else if
		(	( (RequiredType.PropertyFlags & CPF_CoerceParm) ? (Conversion!=EX_Max) : (Conversion & AUTOCONVERT) )
		&&	(RequiredType.Type!=CPT_Byte || RequiredType.Enum==NULL) )
		{
			FRetryPoint HighRetry; InitRetry(HighRetry);
			Writer << (EExprToken)(GetConversion( RequiredType, Token ) & CONVERT_MASK);
			CodeSwitcheroo(LowRetry,HighRetry);
			Token.PropertyFlags &= ~CPF_OutParm;
			Token = FToken(FPropertyBase((EPropertyType)RequiredType.Type));
		}
		else
		{
			if( ErrorTag )
				appThrowf( TEXT("Type mismatch in %s"), ErrorTag );
			if( ResultToken )
				*ResultToken = Token;
			return -1;
		}
	}

	if( ResultToken )
		*ResultToken = Token;
	return Token.Type != CPT_None;
	unguard;
}

/*-----------------------------------------------------------------------------
	Nesting.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x102B6780
const TCHAR *FScriptCompiler::NestTypeName( ENestType NestType )
{
	guard(FScriptCompiler::NestTypeName);
	switch( NestType )
	{
		case NEST_None:		return TEXT("Global Scope");
		case NEST_Class:	return TEXT("Class");
		case NEST_State:	return TEXT("State");
		case NEST_Function:	return TEXT("Function");
		case NEST_If:		return TEXT("If");
		case NEST_Loop:		return TEXT("Loop");
		case NEST_Switch:	return TEXT("Switch");
		case NEST_For:		return TEXT("For");
		case NEST_ForEach:	return TEXT("ForEach");
		default:			return TEXT("Unknown");
	}
	unguard;
}

// Throws unless everything in AllowFlags is allowed in the current
// block. Once a command has been seen, no more declarations are.
// FUNCTION: EDITOR 0x102B6840
void FScriptCompiler::CheckAllow( const TCHAR* Thing, DWORD AllowFlags )
{
	guard(FScriptCompiler::CheckAllow);
	if( (TopNest->Allow & AllowFlags) != AllowFlags )
	{
		if( TopNest->NestType==NEST_None )
		{
			appThrowf( TEXT("%s is not allowed before the Class definition"), Thing );
		}
		else
		{
			appThrowf( TEXT("%s is not allowed here"), Thing );
		}
	}
	if( AllowFlags & ALLOW_Cmd )
		TopNest->Allow &= ~(ALLOW_VarDecl | ALLOW_Function | ALLOW_Ignores);
	unguard;
}

// Whether the script may refer to Obj; anything may, for now.
// FUNCTION: EDITOR 0x102B6930
void FScriptCompiler::CheckInScope( UObject* Obj )
{
	guard(FScriptCompiler::CheckInScope);
#line 2526
	check(Obj);
	unguard;
}

// Calibration only (see FScriptCompilerSymbolCount above): with 18 more
// symbols declared before it, PushNest reloads its block type, name,
// previous node and previous flags in the original's order.
struct FPushNestSymbolCountA {};
struct FPushNestSymbolCountB {};
struct FPushNestSymbolCountC;
struct FPushNestSymbolCountD;

// Opens a block. The first pass makes the class's, state's or
// function's node; the second finds the one the first pass made.
// FUNCTION: EDITOR 0x102B69F0
void FScriptCompiler::PushNest( ENestType NestType, FName ThisName, UStruct* InNode )
{
	guard(FScriptCompiler::PushNest);

	UStruct* PrevTopNode = TopNode;
	UStruct* PrevNode = NULL;
	DWORD PrevAllow = 0;

	// A state or function may not reuse a name in the same scope.
	if( Pass==0 && (NestType==NEST_State || NestType==NEST_Function) )
		for( TFieldIterator<UField> It(TopNode); It && It->GetOuter()==TopNode; ++It )
			if( It->GetFName()==ThisName )
				appThrowf( TEXT("'%s' conflicts with '%s'"), *ThisName, It->GetFullName() );

	TopNest					= &Nest[NestLevel++];
	TopNode					= NULL;
	TopNest->Node			= InNode;
	TopNest->NestType		= NestType;
	TopNest->iCodeChain		= INDEX_NONE;
	TopNest->SwitchType		= FPropertyBase(CPT_None);
	TopNest->FixupList		= NULL;
	TopNest->LabelList		= NULL;

	for( INT i=0; i<FIXUP_MAX; i++ )
		TopNest->Fixups[i] = MAXWORD;

	if( NestLevel >= MAX_NEST_LEVELS )
		appThrowf( TEXT("Maximum nesting limit exceeded") );

	INT IsNewNode = NestType==NEST_Class || NestType==NEST_State || NestType==NEST_Function;
	if( NestLevel > 1 )
	{
		if( Pass == 1 )
		{
			if( !IsNewNode )
				TopNest->Node = TopNest[-1].Node;
			TopNode = TopNest[0].Node;
		}
		else
		{
			if( IsNewNode )
			{
				if( NestType==NEST_Class )
				{
					TopNest->Node = TopNode = Class;
					Class->ProbeMask		= 0;
					Class->IgnoreMask		= ~(QWORD)0;
					Class->LabelTableOffset = MAXWORD;
				}
				else if( NestType==NEST_State )
				{
					UState* State;
					TopNest->Node = TopNode = State = new(PrevTopNode ? (UObject*)PrevTopNode : (UObject*)Class, ThisName, RF_Public)UState( NULL );
					State->ProbeMask		= 0;
					State->IgnoreMask		= ~(QWORD)0;
					State->LabelTableOffset = MAXWORD;
				}
				else if( NestType==NEST_Function )
				{
					UFunction* Function;
					TopNest->Node = TopNode = Function = new(PrevTopNode ? (UObject*)PrevTopNode : (UObject*)Class, ThisName, RF_Public)UFunction( NULL );
					Function->RepOffset         = MAXWORD;
					Function->ReturnValueOffset = MAXWORD;
				}

				TopNode->FriendlyName = ThisName;
				TopNode->TextPos = INDEX_NONE;
				TopNode->Line	= INDEX_NONE;
			}
			else
			{
				// Code blocks share the node they are in.
				TopNest->Node = TopNest[-1].Node;
				TopNode = TopNest->Node;
			}
		}
#line 2623
		check(TopNode!=NULL);
		PrevNode  = TopNest[-1].Node;
		PrevAllow = TopNest[-1].Allow;
	}

	// What each kind of block allows.
	switch( NestType )
	{
		case NEST_None:
#line 2632
			check(PrevNode==NULL);
			TopNest->Allow = ALLOW_Class;
			break;

		case NEST_Class:
#line 2637
			check(ThisName!=NAME_None);
#line 2638
			check(PrevNode==NULL);
			TopNest->Allow = ALLOW_VarDecl | ALLOW_Function | ALLOW_State | ALLOW_Ignores | ALLOW_Instance;
			break;

		case NEST_State:
#line 2643
			check(ThisName!=NAME_None);
#line 2644
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_Function | ALLOW_Label | ALLOW_StateCmd | ALLOW_Ignores | ALLOW_Instance;
			if( Pass==0 )
			{
				TopNode->Next = PrevNode->Children;
				PrevNode->Children = TopNode;
			}
			break;

		case NEST_Function:
#line 2654
			check(ThisName!=NAME_None);
#line 2655
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_VarDecl | ALLOW_Return | ALLOW_Cmd | ALLOW_Label;
			if( !(Cast<UFunction>(TopNode)->FunctionFlags & FUNC_Static) )
				TopNest->Allow |= ALLOW_Instance;
			if( Pass==0 )
			{
				TopNode->Next = PrevNode->Children;
				PrevNode->Children = TopNode;
			}
			break;

		case NEST_If:
#line 2667
			check(ThisName==NAME_None);
#line 2668
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_ElseIf | (PrevAllow & (ALLOW_Cmd|ALLOW_Label|ALLOW_Break|ALLOW_Continue|ALLOW_StateCmd|ALLOW_Return|ALLOW_Instance));
			break;

		case NEST_Loop:
#line 2673
			check(ThisName==NAME_None);
#line 2674
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_Break | ALLOW_Continue | (PrevAllow & (ALLOW_Cmd|ALLOW_Label|ALLOW_StateCmd|ALLOW_Return|ALLOW_Instance));
			break;

		case NEST_Switch:
#line 2679
			check(ThisName==NAME_None);
#line 2680
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_Case | ALLOW_Default | (PrevAllow & (ALLOW_StateCmd|ALLOW_Return|ALLOW_Instance));
			break;

		case NEST_For:
#line 2685
			check(ThisName==NAME_None);
#line 2686
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_Break | ALLOW_Continue | (PrevAllow & (ALLOW_Cmd|ALLOW_Label|ALLOW_StateCmd|ALLOW_Return|ALLOW_Instance));
			break;

		case NEST_ForEach:
#line 2691
			check(ThisName==NAME_None);
#line 2692
			check(PrevNode!=NULL);
			TopNest->Allow = ALLOW_Iterator | ALLOW_Break | ALLOW_Continue | (PrevAllow & (ALLOW_Cmd|ALLOW_Label|ALLOW_Return|ALLOW_Instance));
			break;

		default:
			appThrowf( TEXT("Internal error in PushNest, type %i"), NestType );
			break;
	}
	unguard;
}

// Closes a block: the first pass notes where its code starts; the
// second ends its code and fills in its jump addresses.
// FUNCTION: EDITOR 0x102B73F0
void FScriptCompiler::PopNest( ENestType NestType, const TCHAR* Descr )
{
	guard(FScriptCompiler::PopNest);

	if( TopNode )
		if( TopNode->Script.Num() > 65534 )
			appThrowf( TEXT("Code space for %s overflowed by %i bytes"), TopNode->GetName(), TopNode->Script.Num() - 65534 );

	if( NestLevel <= 0 )
		appThrowf( TEXT("Unexpected '%s' at global scope"), Descr, NestTypeName(NestType) );
	else if( NestType==NEST_None )
		NestType = TopNest->NestType;
	else if( TopNest->NestType!=NestType )
		appThrowf( TEXT("Unexpected end of %s in '%s' block"), Descr, NestTypeName(TopNest->NestType) );

	if( Pass == 0 )
	{
		guard(CleanupParse);
		if( NestType==NEST_State || NestType==NEST_Function )
		{
			TopNode->TextPos    = InputPos;
			TopNode->Line       = InputLine;
		}
		else if( NestType!=NEST_Class )
		{
			appErrorf( TEXT("Bad first pass NestType %i"), NestType );
		}
		FArchive DummyAr;
		TopNode->Link( DummyAr, 1 );
		unguard;
	}
	else
	{
		guard(CleanupCompile);
		if( NestType==NEST_State )
		{
			Writer << EX_Stop;

			// The state's labels, in a table on a four-byte boundary.
			if( TopNest->LabelList )
			{
				while( (TopNode->Script.Num() & 3) != 3 )
					Writer << EX_Nothing;
				Writer << EX_LabelTable;

				UState* State = CastChecked<UState>( TopNode );
				State->LabelTableOffset = TopNode->Script.Num();

				for( FLabelRecord* LabelRecord = TopNest->LabelList; LabelRecord; LabelRecord=LabelRecord->Next )
					Writer << *LabelRecord;

				FLabelEntry Entry(NAME_None,MAXWORD);
				Writer << Entry;
			}
		}
		else if( NestType==NEST_Function )
		{
			// Falling off the end returns nothing.
			UFunction* TopFunction = CastChecked<UFunction>( TopNode );
			if( !(TopFunction->FunctionFlags & FUNC_Native) )
			{
				Writer << EX_Return;
				Writer << EX_Nothing;
			}
		}
		else if( NestType==NEST_Switch )
		{
			if( TopNest->Allow & ALLOW_Case )
			{
				// No default: end the case chain.
				EmitChainUpdate(TopNest);
				Writer << EX_Case;
				_WORD W=MAXWORD; Writer << W;
			}

			TopNest->SetFixup(FIXUP_SwitchEnd,TopNode->Script.Num());
		}
		else if( NestType==NEST_If )
		{
			if( MatchIdentifier(NAME_Else) )
			{
				// The if part jumps past the else part.
				Writer << EX_Jump;
				EmitAddressToFixupLater( TopNest, FIXUP_IfEnd, NAME_None );

				EmitChainUpdate( TopNest );
				if( MatchIdentifier(NAME_If) )
				{
					CheckAllow( TEXT("'Else If'"), ALLOW_ElseIf );

					Writer << EX_JumpIfNot;
					EmitAddressToChainLater( TopNest );

					RequireSymbol( TEXT("("), TEXT("'Else If'") );
					CompileExpr( FPropertyBase(CPT_Bool), TEXT("'Else If'") );
					RequireSymbol( TEXT(")"), TEXT("'Else If'") );

					// Without braces, one statement.
					if( !MatchSymbol(TEXT("{")) )
					{
						CompileStatement();
						PopNest( NEST_If, TEXT("'ElseIf'") );
					}
				}
				else
				{
					CheckAllow( TEXT("'Else'"), ALLOW_ElseIf );

					// Nothing may follow an else.
					TopNest->Allow &= ~(ALLOW_ElseIf);

					if( !MatchSymbol(TEXT("{")) )
					{
						CompileStatement();
						PopNest( NEST_If, TEXT("'Else'") );
					}
				}
				return;
			}
			else
			{
				EmitChainUpdate( TopNest );
				TopNest->SetFixup( FIXUP_IfEnd, TopNode->Script.Num() );
			}
		}
		else if( NestType==NEST_For )
		{
			// The increment, read again from where the for statement
			// kept it.
			TopNest->SetFixup(FIXUP_ForInc,TopNode->Script.Num());
			FRetryPoint Retry; InitRetry(Retry);
			PerformRetry(TopNest->ForRetry,0,1);
				CompileAffector();
			PerformRetry(Retry,0,1);

			Writer << EX_Jump;
			EmitAddressToFixupLater(TopNest,FIXUP_ForStart,NAME_None);

			TopNest->SetFixup(FIXUP_ForEnd,TopNode->Script.Num());
		}
		else if( NestType==NEST_ForEach )
		{
			Writer << EX_IteratorNext;

			TopNest->SetFixup( FIXUP_IteratorEnd, TopNode->Script.Num() );
			Writer << EX_IteratorPop;
		}
		else if( NestType==NEST_Loop )
		{
			TopNest->SetFixup( FIXUP_LoopPostCond, TopNode->Script.Num() );
			if( MatchIdentifier(NAME_Until) )
			{
				Writer << EX_JumpIfNot;
				EmitAddressToFixupLater( TopNest, FIXUP_LoopStart, NAME_None );

				RequireSymbol( TEXT("("), TEXT("'Until'") );
				CompileExpr( FPropertyBase(CPT_Bool), TEXT("'Until'") );
				RequireSymbol( TEXT(")"), TEXT("'Until'") );

				TopNest->SetFixup( FIXUP_LoopEnd, TopNode->Script.Num() );
			}
			else if( PeekIdentifier(NAME_While) && !(TopNest->Allow & ALLOW_InWhile) )
			{
				appThrowf( TEXT("The loop syntax is do...until, not do...while") );
			}
			else
			{
				Writer << EX_Jump;
				EmitAddressToFixupLater( TopNest, FIXUP_LoopStart, NAME_None );

				TopNest->SetFixup( FIXUP_LoopEnd, TopNode->Script.Num() );
			}
		}
		unguard;

		// Fill in the jump addresses left for later.
		guard(Fixup);
		for( FNestFixupRequest* Fixup = TopNest->FixupList; Fixup!=NULL; Fixup=Fixup->Next )
		{
			if( Fixup->Type == FIXUP_Label )
			{
				for( FLabelRecord* LabelRecord = TopNest->LabelList; LabelRecord; LabelRecord=LabelRecord->Next )
				{
					if( LabelRecord->Name == Fixup->Name )
					{
						*(_WORD*)&TopNode->Script(Fixup->iCode) = LabelRecord->iCode;
						break;
					}
				}
				if( LabelRecord == NULL )
					appThrowf( TEXT("Label '%s' not found in this block of code"), *Fixup->Name );
			}
			else
			{
				if( TopNest->Fixups[Fixup->Type] == MAXWORD )
					appThrowf( TEXT("Internal fixup error %i"), Fixup->Type );
				*(_WORD*)&TopNode->Script(Fixup->iCode) = TopNest->Fixups[Fixup->Type];
			}
		}
		unguard;
	}

#line 2939
	check(TopNest->iCodeChain==INDEX_NONE);

	NestType = TopNest->NestType;
	NestLevel--;
	TopNest--;
	TopNode	= TopNest->Node;

	// No variables after a function or state.
	if( NestType==NEST_Function )
	{
		TopNest->Allow &= ~(ALLOW_VarDecl);
	}
	else if( NestType == NEST_State )
	{
		TopNest->Allow &= ~(ALLOW_VarDecl);
	}
	unguard;
}

// The innermost open block of a type (for break and continue), or -1.
// FUNCTION: EDITOR 0x102B81B0
INT FScriptCompiler::FindNest( ENestType NestType )
{
	guard(FScriptCompiler::FindNest);
	for( int i=NestLevel-1; i>0; i-- )
		if( Nest[i].NestType == NestType )
			return i;
	return -1;
	unguard;
}

/*-----------------------------------------------------------------------------
	Directives.
-----------------------------------------------------------------------------*/

// #error, #call and #exec. Calls and execs run only while the scripts
// are built from scratch, unless forced.
// FUNCTION: EDITOR 0x102B8200
void FScriptCompiler::CompileDirective()
{
	guard(FScriptCompiler::ProcessCompilerDirective);
	FToken Directive;

	if( !GetIdentifier(Directive) )
	{
		appThrowf( TEXT("Missing compiler directive after '#'") );
	}
	else if( Directive.Matches(TEXT("Error")) )
	{
		appThrowf( TEXT("#Error directive encountered") );
	}
	else if( Directive.Matches(TEXT("Call")) || Directive.Matches(TEXT("AlwaysCall")) )
	{
		FToken Identifier;
		if( !GetRawToken(Identifier) )
			appThrowf( TEXT("'Call': missing command line") );
		if( Booting || Directive.Matches(TEXT("AlwaysCall")) )
		{
			// Run each line of a macro file.
			UTextBuffer* Text = ImportObject<UTextBuffer>( UObject::GetTransientPackage(), NAME_None, 0, Identifier.String, NULL, NULL, NULL, Warn );
			if( Text )
			{
				debugf( NAME_Log, TEXT("Calling %s"), Identifier.String );
				TCHAR Temp[256]; const TCHAR* Data = *Text->Text;
				while( ParseLine( &Data, Temp, ARRAY_COUNT(Temp) ) )
				{
					GEditor->bBootstrapping++;
					GEditor->ParentContext = Class->GetOuter();
					GEditor->SafeExec( Temp, *Warn );
					GEditor->ParentContext = NULL;
					GEditor->bBootstrapping--;
				}
				delete Text;
			}
			Warn->Logf( NAME_ExecWarning, TEXT("Macro file %s not found"), Identifier.String );
		}
	}
	else if
	(	Directive.Matches(TEXT("Exec"))
	||	Directive.Matches(TEXT("AlwaysExec"))
	||  Directive.Matches(TEXT("ForceExec")) )
	{
		FToken Identifier;
		if( !GetRawToken(Identifier) )
			appThrowf( TEXT("'#Exec': missing command line") );

		if( Booting || Directive.Matches( TEXT("ForceExec")) )
		{
			GEditor->bBootstrapping++;
			GEditor->ParentContext = Class->GetOuter();
			GEditor->SafeExec( Identifier.String, *Warn );
			GEditor->ParentContext = NULL;
			GEditor->bBootstrapping--;
		}
	}
	else
	{
		appThrowf( TEXT("Unrecognized compiler directive %s"), Directive.Identifier );
	}

	// The rest of the line is ignored.
	TCHAR c;
	while( !IsEOL( c=GetChar() ) );
	if( c==0 ) UngetChar();
	unguard;
}

/*-----------------------------------------------------------------------------
	Variable declarations.
-----------------------------------------------------------------------------*/

// Reads the modifiers and the type of a declaration into VarProperty.
// Returns 0 when there is no type here, which is an error when Thing
// names what was being declared.
// FUNCTION: EDITOR 0x102B8840
UBOOL FScriptCompiler::GetVarType( UStruct* Scope, FPropertyBase& VarProperty, DWORD& ObjectFlags, DWORD Disallow, const TCHAR* Thing )
{
	guard(FScriptCompiler::GetVarType);
#line 3074
	check(Scope);
	FPropertyBase TypeDefType(CPT_None);
	UClass* TempClass;
	UBOOL IsVariable = 0;

	// The modifiers, in any order.
	ObjectFlags=RF_Public;
	DWORD Flags=0;
	for( ; ; )
	{
		FToken Specifier;
		GetToken(Specifier);
		if( Specifier.Matches(NAME_Const) )
		{
			Flags      |= CPF_Const;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Config) )
		{
			Flags      |= CPF_Config;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_GlobalConfig) )
		{
			Flags      |= CPF_GlobalConfig | CPF_Config;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Localized) )
		{
			Flags      |= CPF_Localized;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Travel) )
		{
			Flags      |= CPF_Travel;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Private) )
		{
			ObjectFlags &= ~RF_Public;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_EditConst) )
		{
			Flags      |= CPF_EditConst;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Input) )
		{
			Flags      |= CPF_Input;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Transient) )
		{
			Flags      |= CPF_Transient;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Intrinsic) || Specifier.Matches(NAME_Native) )
		{
			Flags      |= CPF_Native;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Out) )
		{
			Flags      |= CPF_OutParm;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Export) )
		{
			Flags      |= CPF_ExportObject;
			IsVariable  = 1;
		}
		else if( Specifier.Matches(NAME_Skip) )
		{
			Flags     |= CPF_SkipParm;
			IsVariable = 1;
		}
		else if( Specifier.Matches(NAME_Coerce) )
		{
			Flags     |= CPF_CoerceParm;
			IsVariable = 1;
		}
		else if( Specifier.Matches(NAME_Optional) )
		{
			Flags     |= CPF_OptionalParm;
			IsVariable = 1;
		}
		else
		{
			UngetToken(Specifier);
			break;
		}
	}

	// The type.
	FToken VarType;
	UField* Field;
	if( !GetIdentifier(VarType,1) )
	{
		if( !Thing )
			return 0;
		appThrowf( TEXT("%s: Missing variable type"), Thing );
	}
	else if( VarType.Matches(NAME_Enum) )
	{
		// A new enum, declared in place.
		VarProperty = FPropertyBase( CompileEnum(Scope) );
	}
	else if( VarType.Matches(NAME_Struct) )
	{
		// A new struct, declared in place.
		VarProperty = FPropertyBase( CompileStruct(Scope) );
	}
	else if( VarType.Matches(NAME_Byte) )
	{
		VarProperty = FPropertyBase(CPT_Byte);
	}
	else if( VarType.Matches(NAME_Int) )
	{
		VarProperty = FPropertyBase(CPT_Int);
	}
	else if( VarType.Matches(NAME_Bool) )
	{
		VarProperty = FPropertyBase(CPT_Bool);
	}
	else if( VarType.Matches(NAME_Float) )
	{
		VarProperty = FPropertyBase(CPT_Float);
	}
	else if( VarType.Matches(NAME_Name) )
	{
		VarProperty = FPropertyBase(CPT_Name);
	}
	else if( VarType.Matches(NAME_Array) )
	{
		// array<Type>: ArrayDim 0 marks a dynamic array.
		RequireSymbol( TEXT("<"), TEXT("'array'") );
		GetVarType( Scope, VarProperty, ObjectFlags, Disallow, TEXT("'array'") );
		if( VarProperty.ArrayDim==0 )
			appThrowf( TEXT("Arrays within arrays not supported") );
		VarProperty.ArrayDim = 0;
		RequireSymbol( TEXT(">"), TEXT("'array'") );
	}
	else if( VarType.Matches(NAME_Map) )
	{
		appThrowf( TEXT("Map are not supported in UnrealScript yet") );
		RequireSymbol( TEXT("<"), TEXT("'map'") );
		RequireSymbol( TEXT(","), TEXT("'map'") );
		RequireSymbol( TEXT(">"), TEXT("'map'") );
	}
	else if( VarType.Matches(NAME_String) )
	{
		// string[N] still parses, but the size means nothing now.
		if( MatchSymbol(TEXT("[")) )
		{
			INT StringSize=0;
			if( !GetConstInt(StringSize) )
				appThrowf( TEXT("%s: Missing string size"),Thing?Thing:TEXT("Declaration") );
			if( !MatchSymbol(TEXT("]")) )
				appThrowf( TEXT("%s: Missing ']'"), Thing ? Thing : TEXT("Declaration") );
			Warn->Logf( NAME_Warning, TEXT("String sizes are now obsolete; all strings are dynamically sized") );
		}
		VarProperty = FPropertyBase(CPT_String);
	}
	else if( (TempClass = FindObject<UClass>( ANY_PACKAGE, VarType.Identifier ) ) != NULL )
	{
		// A reference to an object of a class; class<Limitor> for
		// classes.
		CheckInScope( TempClass );
		VarProperty = FPropertyBase( TempClass );
		if( TempClass==UClass::StaticClass() )
		{
			if( MatchSymbol(TEXT("<")) )
			{
				FToken Limitor;
				if( !GetIdentifier(Limitor) )
					appThrowf( TEXT("'class': Missing class limitor") );
				VarProperty.MetaClass = FindObject<UClass>( ANY_PACKAGE, Limitor.Identifier );
				if( !VarProperty.MetaClass )
					appThrowf( TEXT("'class': Limitor '%s' is not a class name"), Limitor.Identifier );
				RequireSymbol( TEXT(">"), TEXT("'class limitor'") );
			}
			else VarProperty.MetaClass = UObject::StaticClass();
		}
	}
	else if( (Field=FindField( Scope, VarType.Identifier ))!=NULL )
	{
		// An enum or struct in scope.
		if( Field->GetClass()==UEnum::StaticClass() )
			VarProperty = FPropertyBase( CastChecked<UEnum>(Field) );
		else if( Field->GetClass()==UStruct::StaticClass() )
			VarProperty = FPropertyBase( CastChecked<UStruct>(Field) );
		else
		{
			if( !Thing )
			{
				UngetToken( VarType );
				return 0;
			}
			else appThrowf( TEXT("Unrecognized type '%s'"), VarType.Identifier );
		}
	}
	else if( !Thing )
	{
		UngetToken( VarType );
		return 0;
	}
	else appThrowf( TEXT("Unrecognized type '%s'"), VarType.Identifier );

	VarProperty.PropertyFlags |= Flags;

	if( VarProperty.PropertyFlags & Disallow )
		appThrowf( TEXT("Specified type modifiers not allowed here") );

	return 1;
	unguard;
}

// Reads a variable's name (or takes HardcodedName) and array size, and
// adds the property to Scope after its other properties. With Skip,
// nothing is added (the second pass reads declarations again).
// FUNCTION: EDITOR 0x102B95F0
UProperty* FScriptCompiler::GetVarNameAndDim( UStruct* Scope, FPropertyBase& VarProperty, DWORD ObjectFlags, UBOOL NoArrays, UBOOL IsFunction, const TCHAR* HardcodedName, const TCHAR* Thing, FName Category, UBOOL Skip )
{
	guard(FScriptCompiler::GetVarNameAndDim);
#line 3315
	check(Scope);

	FToken VarToken;
	if( HardcodedName )
	{
		VarToken.TokenType = TOKEN_Identifier;
		appStrcpy( VarToken.Identifier, HardcodedName );
	}
	else if( !GetIdentifier(VarToken) )
		appThrowf( TEXT("Missing variable name") );

	if( !Skip )
	{
		UField* Existing = FindField( Scope, VarToken.Identifier );
		if( Existing && Existing->GetOuter()==Scope )
			appThrowf( TEXT("%s: '%s' already defined"), Thing, VarToken.Identifier );
	}


	if( MatchSymbol(TEXT("[")) )
	{
		if( NoArrays )
			appThrowf( TEXT("Arrays aren't allowed in this context") );

		if( VarProperty.Type == CPT_Bool )
			appThrowf( TEXT("Bool arrays are not allowed") );

		// Name[] is a dynamic array.
		if( !PeekSymbol(TEXT("]")) )
		{
			if( !GetConstInt(VarProperty.ArrayDim) )
				appThrowf( TEXT("%s %s: Bad or missing array size"), Thing, VarToken.Identifier );

			if( VarProperty.ArrayDim<=1 && VarProperty.ArrayDim>MAX_ARRAY_SIZE )
				appThrowf( TEXT("%s %s: Illegal array size %i"), Thing, VarToken.Identifier, VarProperty.ArrayDim );
		}

		if( !MatchSymbol(TEXT("]")) )
			appThrowf( TEXT("%s %s: Missing ']'"), Thing, VarToken.Identifier );
	}
	else if( MatchSymbol(TEXT("(")) )
	{
		appThrowf( TEXT("Use [] for arrays, not ()") );
	}

	UProperty* NewProperty=NULL;
	if( !Skip )
	{
		// New properties go after the scope's last one.
		UProperty* Prev=NULL, *Array=NULL;
		UObject* NewScope=Scope;
		for( TFieldIterator<UProperty> It(Scope); It && It.GetStruct()==Scope; ++It )
			Prev = *It;
		if( VarProperty.ArrayDim==0 )
		{
			// A dynamic array holds its element property.
			Array = new(Scope,VarToken.Identifier,ObjectFlags)UArrayProperty;
			NewScope = Array;
			VarProperty.ArrayDim = 1;
			ObjectFlags = RF_Public;
		}
		if( VarProperty.Type==CPT_Byte )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UByteProperty;
			Cast<UByteProperty>(NewProperty)->Enum = VarProperty.Enum;
		}
		else if( VarProperty.Type==CPT_Int )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UIntProperty;
		}
		else if( VarProperty.Type==CPT_Bool )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UBoolProperty;
		}
		else if( VarProperty.Type==CPT_Float )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UFloatProperty;
		}
		else if( VarProperty.Type==CPT_ObjectReference )
		{
#line 3397
			check(VarProperty.PropertyClass);
			if( VarProperty.PropertyClass==UClass::StaticClass() )
			{
				NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UClassProperty;
				Cast<UClassProperty>(NewProperty)->MetaClass = VarProperty.MetaClass;
			}
			else
			{
				NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UObjectProperty;
			}
			Cast<UObjectProperty>(NewProperty)->PropertyClass = VarProperty.PropertyClass;
		}
		else if( VarProperty.Type==CPT_Name )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UNameProperty;
		}
		else if( VarProperty.Type==CPT_String )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UStrProperty;
		}
		else if( VarProperty.Type==CPT_Struct )
		{
			NewProperty = new(NewScope,VarToken.Identifier,ObjectFlags)UStructProperty;
			Cast<UStructProperty>(NewProperty)->Struct = VarProperty.Struct;
		}
		else appErrorf( TEXT("Unknown property type %i"), VarProperty.Type );
		if( Array )
		{
			CastChecked<UArrayProperty>(Array)->Inner = NewProperty;
			NewProperty = Array;
		}
		NewProperty->ArrayDim      = VarProperty.ArrayDim;
		NewProperty->PropertyFlags = VarProperty.PropertyFlags;
		NewProperty->Category      = Category;
		if( Prev )
		{
			NewProperty->Next = Prev->Next;
			Prev->Next = NewProperty;
		}
		else
		{
			NewProperty->Next = Scope->Children;
			Scope->Children = NewProperty;
		}
	}
	return NewProperty;
	unguard;
}

// Var = Expr, with Tag naming the statement it belongs to.
// FUNCTION: EDITOR 0x102BA000
void FScriptCompiler::CompileAssignment( const TCHAR* Tag )
{
	guard(FScriptCompiler::CompileAssignment);

	FRetryPoint LowRetry; InitRetry(LowRetry);
	FToken RequiredType, VarToken;

	CompileExpr( FPropertyBase(CPT_None), TEXT("Assignment"), &RequiredType );
	if( RequiredType.Type == CPT_None )
		appThrowf( TEXT("%s assignment: Missing left value"), Tag );
	else if( !(RequiredType.PropertyFlags & CPF_OutParm) )
		appThrowf( TEXT("%s assignment: Left value is not a variable"), Tag );
	else if( !MatchSymbol(TEXT("=")) )
		appThrowf( TEXT("%s: Missing '=' after %s"), Tag );

	// The let goes in front of the variable.
	FRetryPoint HighRetry; InitRetry(HighRetry);
	EmitLet( RequiredType, Tag );
	CodeSwitcheroo(LowRetry,HighRetry);

	RequiredType.PropertyFlags &= ~CPF_OutParm;
	CompileExpr( RequiredType, Tag );

	unguard;
}

// A statement that is an expression: an assignment, or a call or
// operator that changes something.
// FUNCTION: EDITOR 0x102BA230
void FScriptCompiler::CompileAffector()
{
	guard(FScriptCompiler::CompileAffector);

	FRetryPoint LowRetry; InitRetry(LowRetry);
	GotAffector = 0;

	FPropertyBase RequiredType(CPT_None);
	FToken ResultType;
	if( CompileExpr( RequiredType, NULL, &ResultType ) < 0 )
	{
		FToken Token;
		GetToken(Token);
		appThrowf( TEXT("'%s': Bad command or expression"), Token.Identifier );
	}

	if( MatchSymbol(TEXT("=")) )
	{
		if( !(ResultType.PropertyFlags & CPF_OutParm) )
			appThrowf( TEXT("'=': Left value is not a variable") );

		RequiredType = ResultType;
		RequiredType.PropertyFlags &= ~CPF_OutParm;
		CompileExpr( RequiredType, TEXT("'='") );

		FRetryPoint HighRetry; InitRetry(HighRetry);
		EmitLet( ResultType, TEXT("'='") );
		CodeSwitcheroo(LowRetry,HighRetry);
	}
	else if( GotAffector )
	{
		// A string result nobody uses is thrown away.
		if( ResultType.Type==CPT_String )
		{
			FRetryPoint HighRetry; InitRetry(HighRetry);
			Writer << EX_EatString;
			CodeSwitcheroo(LowRetry,HighRetry);
		}
	}
	else if( ResultType.Type != CPT_None )
	{
		FToken Token;
		GetToken(Token);
		appThrowf( TEXT("'%s': Expression has no effect"), Token.Identifier );
	}
	else
	{
		FToken Token;
		GetToken(Token);
		appThrowf( TEXT("'%s': Bad command or expression"), Token.Identifier );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Declarations.
-----------------------------------------------------------------------------*/

// Compiles the declaration Token starts, if it is one: class, import,
// function, const, var, local, enum, struct, state, ignores,
// replication or a directive. Returns 0 when it is not.
// FUNCTION: EDITOR 0x102BA630
INT FScriptCompiler::CompileDeclaration( FToken& Token, UBOOL& NeedSemicolon )
{
	guard(FScriptCompiler::CompileDeclaration);
	if( Token.Matches(NAME_Class) && (TopNest->Allow & ALLOW_Class) )
	{
		// class Name [extends Parent] [within Outer] [attributes];
		guard(Class);
		CheckAllow( TEXT("'class'"), ALLOW_Class );

		if( !GetToken(Token) )
			appThrowf( TEXT("Missing class name") );
		if( !Token.Matches(Class->GetName()) )
			appThrowf( TEXT("Class must be named %s, not %s"), Class->GetName(), Token.Identifier );


		if( MatchIdentifier(NAME_Expands) || MatchIdentifier(NAME_Extends) )
		{
			UClass* TempClass = GetQualifiedClass( TEXT("'expands'") );
			if( Class->GetSuperClass() == NULL )
				Class->SuperField = TempClass;
			else if( Class->GetSuperClass() != TempClass )
				appThrowf( TEXT("%s's superclass must be %s, not %s"), Class->GetPathName(), Class->GetSuperClass()->GetPathName(), TempClass->GetPathName() );
		}
		else if( Class->GetSuperClass() )
			appThrowf( TEXT("class: missing 'Expands %s'"), Class->GetSuperClass()->GetName() );

		if( MatchIdentifier(NAME_Within) )
		{
			UClass* TempClass = GetQualifiedClass( TEXT("'within'") );
			if( Class->ClassWithin == NULL )
				Class->ClassWithin = TempClass;
			else if( Class->ClassWithin != TempClass )
				appThrowf( TEXT("%s must be within %s, not %s"), Class->GetPathName(), Class->ClassWithin->GetPathName(), TempClass->GetPathName() );
		}
		UClass* ExpectedWithin = Class->GetSuperClass() ? Class->GetSuperClass()->ClassWithin : UObject::StaticClass();
		if( !Class->ClassWithin->IsChildOf(ExpectedWithin) )
			appThrowf( TEXT("'within': within %s is not a generalization of superclass within '%s'"), Class->ClassWithin->GetName(), ExpectedWithin->GetName() );

		FToken Token;
		for( ; ; )
		{
			GetToken(Token);
			if( Token.Matches(NAME_Intrinsic) || Token.Matches(NAME_Native) )
			{
				// A native class's parent must be native too.
				if( Class->GetSuperClass() && !(Class->GetSuperClass()->GetFlags() & RF_Native) )
					appThrowf( TEXT("Native classes cannot expand non-native classes") );
				Class->SetFlags( RF_Native );
			}
			else if( Token.Matches(NAME_NoExport) )
			{
				Class->ClassFlags |= CLASS_NoExport;
			}
			else if( Token.Matches(NAME_NativeReplication) )
			{
				Class->ClassFlags |= CLASS_NativeReplication;
			}
			else if( Token.Matches(NAME_PerObjectConfig) )
			{
				Class->ClassFlags |= CLASS_PerObjectConfig;
			}
			else if( Token.Matches(NAME_NoUserCreate) )
			{
				Class->ClassFlags |= CLASS_NoUserCreate;
			}
			else if( Token.Matches(NAME_Abstract) )
			{
				Class->ClassFlags |= CLASS_Abstract;
			}
			else if( Token.Matches(NAME_Guid) )
			{
				// guid(A,B,C,D)
				RequireSymbol( TEXT("("), TEXT("'Guid'") );
					GetConstInt(*(INT*)&Class->ClassGuid.A);
				RequireSymbol( TEXT(","), TEXT("'Guid'") );
					GetConstInt(*(INT*)&Class->ClassGuid.B);
				RequireSymbol( TEXT(","), TEXT("'Guid'") );
					GetConstInt(*(INT*)&Class->ClassGuid.C);
				RequireSymbol( TEXT(","), TEXT("'Guid'") );
					GetConstInt(*(INT*)&Class->ClassGuid.D);
				RequireSymbol( TEXT(")"), TEXT("'Guid'") );
			}
			else if( Token.Matches(NAME_Transient) )
			{
				Class->ClassFlags |= CLASS_Transient;
			}
			else if( Token.Matches(NAME_Localized) )
			{
				appThrowf( TEXT("Class 'localized' keyword is no longer required") );
			}
			else if( Token.Matches(NAME_Config) )
			{
				// config(Name) picks the ini file.
				if( MatchSymbol(TEXT("(")) )
				{
					FToken Token;
					if( !GetIdentifier(Token, 0) )
						appThrowf( TEXT("config: Missing configuration name") );
					Class->ClassConfigName = Token.Identifier;
					RequireSymbol(TEXT(")"), TEXT("config") );
				}
			}
			else if( Token.Matches(NAME_SafeReplace) )
			{
				Class->ClassFlags |= CLASS_SafeReplace;
			}
			else
			{
				UngetToken(Token);
				break;
			}
		}

		if( (Class->ClassFlags&CLASS_NoExport) && !(Class->GetFlags()&RF_Native) )
			appThrowf( TEXT("'noexport': Only valid for native classes") );

		RequireSymbol( TEXT(";"), TEXT("'Class'") );
		NeedSemicolon=0;

		// Start the class over.
		Class->Script.Empty();
		Class->Children			= NULL;
		Class->Next				= NULL;
		Class->HashNext			= NULL;
		Class->ProbeMask        = 0;
		Class->IgnoreMask       = 0;
		Class->StateFlags       = 0;
		Class->LabelTableOffset = 0;
		Class->NetFields.Empty();

		Class->ClearFlags( RF_Transient );
#line 3700
		check(Class->GetFlags()&RF_Public);
#line 3701
		check(Class->GetFlags()&RF_Standalone);

		// The class sees the packages its ancestors see, and theirs.
		Class->PackageImports.Empty();
		for( UClass* C = Class; C; C=C->GetSuperClass() )
		{
			Class->PackageImports.AddUniqueItem( C->GetOuter()->GetFName() );
			for( INT i=0; i<C->PackageImports.Num(); i++ )
				Class->PackageImports.AddUniqueItem( C->PackageImports( i ) );
		}

		// It depends deeply on itself and its parent.
		Class->Dependencies.Empty();
		Class->AddDependency( Class, 1 );
		if( Class->GetSuperClass() )
			Class->AddDependency( Class->GetSuperClass(), 1 );

		// The defaults start as the parent's.
		Class->Defaults.Empty();
		if( Class->GetSuperClass() )
		{
			Class->SetPropertiesSize( Class->GetSuperClass()->GetPropertiesSize() );
			Class->Defaults = Class->GetSuperClass()->Defaults;
		}

		PushNest( NEST_Class, Class->GetName(), NULL );

		unguard;
	}
	else if( Token.Matches(NAME_Import) )
	{
		// import package Name; import enum Name from Package;
		guard(Uses);
		CheckAllow( TEXT("'Uses'"), ALLOW_VarDecl );
		if( TopNest->NestType != NEST_Class )
			appThrowf( TEXT("'Uses' is are only allowed at class scope") );

		FToken ImportThing;
		GetToken( ImportThing );
		if( !ImportThing.Matches(NAME_Enum) && !ImportThing.Matches(NAME_Package) )
			appThrowf( TEXT("'import': Missing 'enum', 'struct', or 'package'") );

		FToken ImportName;
		if( !GetIdentifier(ImportName) )
			appThrowf( TEXT("'import': Missing package, enum, or struct name to import") );

		if( ImportThing.Matches(NAME_Package) )
		{
			Class->PackageImports.AddUniqueItem( FName(ImportName.Identifier) );
		}
		else if( ImportThing.Matches(NAME_Enum) )
		{
			UPackage* Pkg = CastChecked<UPackage>(Class->GetOuter());
			if( MatchIdentifier(NAME_From) )
			{
				FToken ImportPackage;
				if(	GetIdentifier( ImportPackage ) )
				{
					Pkg = FindObject<UPackage>( NULL, ImportPackage.Identifier );
					if( !Pkg )
						appThrowf( TEXT("'Uses': Unrecognized package '%s'"), ImportPackage.Identifier );
				}
			}
			else appThrowf( TEXT("'Uses': Unrecognized '%s'"), ImportThing.Identifier );
			new( Pkg, ImportName.Identifier )UEnum( NULL );
		}

		unguard;
	}
	else if
	(	Token.Matches(NAME_Function)
	||	Token.Matches(NAME_Operator)
	||	Token.Matches(NAME_PreOperator)
	||	Token.Matches(NAME_PostOperator)
	||	Token.Matches(NAME_Intrinsic)
	||	Token.Matches(NAME_Native)
	||	Token.Matches(NAME_Final)
	||	Token.Matches(NAME_Private)
	||	Token.Matches(NAME_Latent)
	||	Token.Matches(NAME_Iterator)
	||	Token.Matches(NAME_Singular)
	||	Token.Matches(NAME_Static)
	||	Token.Matches(NAME_Exec)
	|| (Token.Matches(NAME_Event) && (TopNest->Allow & ALLOW_Function) )
	|| (Token.Matches(NAME_Simulated) && !PeekIdentifier(NAME_State)) )
	{
		// A function, event or operator.
		guard(Function/Operator);
		const TCHAR* NestName = NULL;
		FRetryPoint FuncNameRetry;
		FFuncInfo FuncInfo;

		// The specifiers, up to the name.
		for( ;; )
		{
			InitRetry(FuncNameRetry);
			if( Token.Matches(NAME_Function) )
			{
				CheckAllow( TEXT("'Function'"),ALLOW_Function);
				NestName = TEXT("function");
			}
			else if( Token.Matches(NAME_Operator) )
			{
				// operator(Precedence)
				CheckAllow( TEXT("'Operator'"), ALLOW_Function );
				NestName = TEXT("operator");
				FuncInfo.FunctionFlags |= FUNC_Operator;
				FuncInfo.ExpectParms = 3;

				if( !MatchSymbol(TEXT("(")) )
					appThrowf( TEXT("Missing '(' and precedence after 'Operator'") );
				else if( !GetConstInt(FuncInfo.Precedence) )
					appThrowf( TEXT("Missing precedence value") );
				else if( FuncInfo.Precedence<0 || FuncInfo.Precedence>255 )
					appThrowf( TEXT("Bad precedence value") );
				else if( !MatchSymbol(TEXT(")")) )
					appThrowf( TEXT("Missing ')' after operator precedence") );
			}
			else if( Token.Matches(NAME_PreOperator) )
			{
				CheckAllow( TEXT("'PreOperator'"), ALLOW_Function );
				NestName = TEXT("preoperator");
				FuncInfo.ExpectParms = 2;
				FuncInfo.FunctionFlags |= FUNC_Operator | FUNC_PreOperator;
			}
			else if( Token.Matches(NAME_PostOperator) )
			{
				CheckAllow( TEXT("'PostOperator'"), ALLOW_Function );
				NestName = TEXT("postoperator");
				FuncInfo.FunctionFlags |= FUNC_Operator;
				FuncInfo.ExpectParms = 2;
			}
			else if( Token.Matches(NAME_Intrinsic) || Token.Matches(NAME_Native) )
			{
				// native, or native(Number)
				FuncInfo.FunctionFlags |= FUNC_Native;
				if( MatchSymbol(TEXT("(")) )
				{
					if( !GetConstInt(FuncInfo.iNative) )
						appThrowf( TEXT("Missing native id") );
					else if( !MatchSymbol(TEXT(")")) )
						appThrowf( TEXT("Missing ')' after internal id") );
				}
			}
			else if( Token.Matches(NAME_Event) )
			{
				CheckAllow( TEXT("'Function'"), ALLOW_Function );
				NestName = TEXT("event");
				FuncInfo.FunctionFlags |= FUNC_Event;
			}
			else if( Token.Matches(NAME_Static) )
			{
				FuncInfo.FunctionFlags |= FUNC_Static;
				if( TopNode->GetClass()==UState::StaticClass() )
					appThrowf( TEXT("Static functions cannot exist in a state") );
			}
			else if( Token.Matches(NAME_Simulated) )
			{
				FuncInfo.FunctionFlags |= FUNC_Simulated;
			}
			else if( Token.Matches(NAME_Iterator) )
			{
				FuncInfo.FunctionFlags |= FUNC_Iterator;
			}
			else if( Token.Matches(NAME_Singular) )
			{
				FuncInfo.FunctionFlags |= FUNC_Singular;
			}
			else if( Token.Matches(NAME_Latent) )
			{
				FuncInfo.FunctionFlags |= FUNC_Latent;
			}
			else if( Token.Matches(NAME_Exec) )
			{
				FuncInfo.FunctionFlags |= FUNC_Exec;
			}
			else if( Token.Matches(NAME_Final) )
			{
				FuncInfo.FunctionFlags |= FUNC_Final;
			}
			else break;
			GetToken(Token);
		}
		UngetToken(Token);

		if( !NestName )
			appThrowf( TEXT("Missing 'function'") );

		// The return type, unless the name comes straight after.
		FRetryPoint Start; InitRetry(Start);
		DWORD ObjectFlags = 0;
		FPropertyBase ReturnType( CPT_None );
		FToken TestToken;
		UBOOL HasReturnValue = 0;
		if( GetIdentifier(TestToken,1) )
		{
			if( !PeekSymbol(TEXT("(")) )
			{
				PerformRetry( Start );
				HasReturnValue = GetVarType( TopNode, ReturnType, ObjectFlags, ~0, NULL );
			}
			else PerformRetry( Start );
		}

		// The name; operators may be named by a symbol.
		if( !GetIdentifier(FuncInfo.Function) && (!(FuncInfo.FunctionFlags&FUNC_Operator) || !GetSymbol(FuncInfo.Function)) )
			appThrowf( TEXT("Missing %s name"), NestName );
		if( !MatchSymbol(TEXT("(")) )
			appThrowf( TEXT("Bad %s definition"), NestName );


		if( FuncInfo.FunctionFlags & FUNC_Native )
		{
			if( FuncInfo.iNative && !(FuncInfo.FunctionFlags & FUNC_Final) )
				appThrowf( TEXT("Numbered native functions must be final") );
		}
		else
		{
			if( FuncInfo.FunctionFlags & FUNC_Latent )
				appThrowf( TEXT("Only native functions may use 'Latent'") );
			if( FuncInfo.FunctionFlags & FUNC_Iterator )
				appThrowf( TEXT("Only native functions may use 'Iterator'") );
		}

		// Operators are named by their symbol and parameter types, so
		// that overloads get distinct names.
		TCHAR Signature[NAME_SIZE]=TEXT("");
		if( FuncInfo.FunctionFlags & FUNC_Operator )
		{
			const TCHAR* In = FuncInfo.Function.Identifier;
			while( *In )
				appStrncat( Signature, CppTags[*In++-32], NAME_SIZE );

			// Read the parameter list once for the types, then go back.
			FRetryPoint Retry;
			InitRetry( Retry );
			if( !MatchSymbol(TEXT(")")) )
			{
				appStrncat( Signature, TEXT("_"), NAME_SIZE );
				if( FuncInfo.FunctionFlags & FUNC_PreOperator )
					appStrncat( Signature, TEXT("Pre"), NAME_SIZE );
				do
				{
					FPropertyBase Property(CPT_None);
					DWORD ObjectFlags;
					GetVarType( TopNode, Property, ObjectFlags, ~CPF_ParmFlags, TEXT("Function parameter") );
					GetVarNameAndDim( TopNode, Property, ObjectFlags, 0, 1, NULL, TEXT("Function parameter"), NAME_None, 1 );

					if
					(	Property.Type==CPT_ObjectReference
					||	Property.Type==CPT_Struct )
					{
						appStrncat( Signature, Property.PropertyClass->GetName(), NAME_SIZE );
					}
					else
					{
						TCHAR Temp[NAME_SIZE];
						appStrcpy( Temp, *FName((EName)Property.Type) );
						if( appStrstr( Temp, TEXT("Property") ) )
							*appStrstr( Temp, TEXT("Property") ) = 0;
						appStrncat( Signature, Temp, NAME_SIZE );
					}
				} while( MatchSymbol(TEXT(",")) );
				RequireSymbol( TEXT(")"), TEXT("parameter list") );
			}
			PerformRetry( Retry, 1, 1 );
		}
		else
		{
			appStrcpy( Signature, FuncInfo.Function.Identifier );
		}

		PushNest( NEST_Function, Signature, NULL );
		UFunction* TopFunction = CastChecked<UFunction>(TopNode);
		TopFunction->FunctionFlags  |= FuncInfo.FunctionFlags;
		TopFunction->OperPrecedence  = FuncInfo.Precedence;
		TopFunction->iNative         = FuncInfo.iNative;
		TopFunction->FriendlyName    = FName( FuncInfo.Function.Identifier, FNAME_Add );

		// The parameters.
		if( !MatchSymbol(TEXT(")")) )
		{
			UBOOL Optional=0;
			do
			{
				FPropertyBase Property(CPT_None);
				DWORD ObjectFlags;
				GetVarType( TopNode, Property, ObjectFlags, ~CPF_ParmFlags, TEXT("Function parameter") );
				Property.PropertyFlags |= CPF_Parm;
				UProperty* Prop = GetVarNameAndDim( TopNode, Property, ObjectFlags, 0, 1, NULL, TEXT("Function parameter"), NAME_None, 0 );
				TopFunction->NumParms++;

				if( (FuncInfo.FunctionFlags & FUNC_Operator) && (Property.PropertyFlags & ~CPF_ParmFlags) )
					appThrowf( TEXT("Operator parameters may not have modifiers") );
				else if( Property.Type==CPT_Bool && (Property.PropertyFlags & CPF_OutParm) )
					appThrowf( TEXT("Booleans may not be out parameters") );
				else if
				(	(Property.PropertyFlags & CPF_SkipParm)
				&&	(!(TopFunction->FunctionFlags&FUNC_Native) || !(TopFunction->FunctionFlags&FUNC_Operator) || TopFunction->NumParms!=2) )
					appThrowf( TEXT("Only parameter 2 of native operators may be 'Skip'") );

				// "= ..." makes a parameter optional.
				if( MatchSymbol( TEXT("=") ) )
				{
					Prop->PropertyFlags |= CPF_OptionalParm;
				}

				if( Prop->PropertyFlags & CPF_OptionalParm )
					Optional = 1;
				else if( Optional )
					appThrowf( TEXT("After an optional parameters, all other parmeters must be optional") );
			} while( MatchSymbol(TEXT(",")) );
			RequireSymbol( TEXT(")"), TEXT("parameter list") );
		}

		// The return value is the last parameter.
		if( HasReturnValue )
		{
			ReturnType.PropertyFlags |= CPF_Parm | CPF_OutParm | CPF_ReturnParm;
			GetVarNameAndDim( TopNode, ReturnType, ObjectFlags, 1, 1, TEXT("ReturnValue"), TEXT("Function return type"), NAME_None, 0 );
			TopFunction->NumParms++;
		}

		if( TopFunction->NumParms > MAX_FUNC_PARMS )
			appThrowf( TEXT("'%s': too many parameters"), TopNode->GetName() );

		// Operators: the right number of parameters, a result, and final.
		if( FuncInfo.FunctionFlags & FUNC_Operator )
		{
			INT n = TopFunction->NumParms;
			if( n != FuncInfo.ExpectParms )
				appThrowf( TEXT("%s must have %i parameters"), NestName, FuncInfo.ExpectParms-1 );

			if( !TopFunction->GetReturnProperty() )
				appThrowf( TEXT("Operator must have a return value") );

			if( !(FuncInfo.FunctionFlags & FUNC_Final) )
				appThrowf( TEXT("Operators must be declared as 'Final'") );
		}

		// A semicolon declares it; a brace starts its body.
		if( PeekSymbol(TEXT(";")) )
		{
#line 4073
			check( (TopFunction->FunctionFlags & FUNC_Defined)==0 );
		}
		else
		{
			TopFunction->FunctionFlags |= FUNC_Defined;
			if( TopFunction->FunctionFlags & FUNC_Native )
				appThrowf( TEXT("Native functions may only be declared, not defined") );

			RequireSymbol( TEXT("{"), NestName );
			NeedSemicolon=0;
		}

		// An override must match the function it overrides.
		for( INT i=NestLevel-2; i>=1; i-- )
		{
			for( TFieldIterator<UFunction> Function(Nest[i].Node); Function; ++Function )
			{
				if
				(	Function->GetFName()==TopNode->GetFName()
				&&	*Function!=TopNode
				&&	((Function->FunctionFlags ^ TopFunction->FunctionFlags) & (FUNC_Operator | FUNC_PreOperator))==0 )
				{
					if( Function->OperPrecedence!=TopFunction->OperPrecedence && Function->NumParms==TopFunction->NumParms )
						appThrowf( TEXT("Overloaded operator differs in precedence") );

					if
					(	TopFunction->NumParms!=Function->NumParms
					||	(!TopFunction->GetReturnProperty())!=(!Function->GetReturnProperty()) )
						appThrowf( TEXT("Redefinition of '%s %s' differs from original"), NestName, FuncInfo.Function.Identifier );

					// Parameter by parameter.
					INT Count=0;
					for( TFieldIterator<UProperty> It1(TopFunction),It2(*Function); Count<Function->NumParms; ++It1,++It2,++Count )
					{
						if( !FPropertyBase(*It1).MatchesType(FPropertyBase(*It2), 1) )
						{
							if( It1->PropertyFlags & CPF_ReturnParm )
								appThrowf( TEXT("Redefinition of %s %s differs only by return type"), NestName, FuncInfo.Function.Identifier );
							else if( !(FuncInfo.FunctionFlags & FUNC_Operator) )
								appThrowf( TEXT("Redefinition of '%s %s' differs from original"), NestName, FuncInfo.Function.Identifier );
							break;
						}
					}
					if( Count<TopFunction->NumParms )
						continue;

					FuncInfo.FunctionFlags |= (Function->FunctionFlags & FUNC_FuncInherit);

					if( (Function->FunctionFlags&FUNC_FuncOverrideMatch) != (FuncInfo.FunctionFlags&FUNC_FuncOverrideMatch) )
						appThrowf( TEXT("Function '%s' specifiers differ from original"), Function->GetName() );

					if( TopNode==Function->GetOuter() )
					{
						PerformRetry( FuncNameRetry );
						appThrowf( TEXT("Duplicate function '%s'"), Function->GetName() );
					}
					else
					{
						if( Function->FunctionFlags & FUNC_Final )
						{
							PerformRetry(FuncNameRetry);
							appThrowf( TEXT("%s: Can't override a 'final' function"), Function->GetName() );
						}
					}

					TopNode->SuperField = *Function;
					goto Found;
				}
			}
		}
		Found:

		TopFunction->Bind();

		// A declaration has no body to wait for.
		if( !(TopFunction->FunctionFlags & FUNC_Defined) )
			PopNest( NEST_Function, NestName );

		unguard;
	}
	else if( Token.Matches(NAME_Const) )
	{
		guard(Const);
		CompileConst( Class );
		unguard;
	}
	else if( Token.Matches(NAME_Var) || Token.Matches(NAME_Local) )
	{
		guard(Var);
		DWORD Disallow;
		if( Token.Matches(NAME_Var) )
		{
			CheckAllow( TEXT("'Var'"), ALLOW_VarDecl );
			if( TopNest->NestType != NEST_Class )
				appThrowf( TEXT("Instance variables are only allowed at class scope (use 'local'?)") );
			Disallow = CPF_ParmFlags;
		}
		else
		{
			CheckAllow( TEXT("'Local'"), ALLOW_VarDecl );
			if( TopNest->NestType == NEST_Class )
				appThrowf( TEXT("Local variables are only allowed in functions") );
			Disallow	= ~0;
		}

		// var(Category): editable, under that category.
		FName EdCategory = NAME_None;
		DWORD EdFlags    = 0;
		if( MatchSymbol(TEXT("(")) )
		{
			EdFlags |= CPF_Edit;
			FToken Category;
			if( GetIdentifier( Category, 1 ) )	EdCategory = FName( Category.Identifier );
			else								EdCategory = Class->GetFName();

			if( !MatchSymbol(TEXT(")")) )
				appThrowf( TEXT("Missing ')' after editable category") );
		}

		FPropertyBase OriginalProperty(CPT_None);
		DWORD ObjectFlags=0;
		GetVarType( TopNode, OriginalProperty, ObjectFlags, Disallow, TEXT("Variable declaration") );
		OriginalProperty.PropertyFlags |= EdFlags;

		// Editable without a category: the class's name.
		if( (OriginalProperty.PropertyFlags & CPF_Edit) && (EdCategory==NAME_None) )
			EdCategory = Class->GetFName();

		if( (OriginalProperty.PropertyFlags & (CPF_Transient|CPF_Native)) && TopNest->NestType!=NEST_Class )
			appThrowf( TEXT("Static and local variables may not be transient or native") );
		if( OriginalProperty.PropertyFlags & CPF_ParmFlags )
			appThrowf( TEXT("Illegal type modifiers in variable") );

		do
		{
			FPropertyBase Property = OriginalProperty;
			GetVarNameAndDim( TopNode, Property, ObjectFlags, 0, 0, NULL, TEXT("Variable declaration"), EdCategory, 0 );
		} while( MatchSymbol(TEXT(",")) );
		unguard;
	}
	else if( Token.Matches(NAME_Enum) )
	{
		guard(Enum);
		CheckAllow( TEXT("'Enum'"), ALLOW_VarDecl );
		CompileEnum( Class );
		unguard;
	}
	else if( Token.Matches(NAME_Struct) )
	{
		guard(Struct);
		CheckAllow( TEXT("'struct'"), ALLOW_VarDecl );
		CompileStruct( Class );
		unguard;
	}
	else if
	(	Token.Matches(NAME_State)
	||	Token.Matches(NAME_Auto)
	||	Token.Matches(NAME_Simulated) )
	{
		// [auto] [simulated] state[()] Name [extends Parent] { ... }
		guard(State);
#line 4263
		check(TopNode!=NULL);
		CheckAllow( TEXT("'State'"), ALLOW_State );
		DWORD StateFlags=0, GotState=0;

		for( ;; )
		{
			if( Token.Matches(NAME_State) )
			{
				GotState=1;
				if( MatchSymbol(TEXT("(")) )
				{
					RequireSymbol( TEXT(")"), TEXT("'State'") );
					StateFlags |= STATE_Editable;
				}
			}
			else if( Token.Matches(NAME_Simulated) )
			{
				StateFlags |= STATE_Simulated;
			}
			else if( Token.Matches(NAME_Auto) )
			{
				StateFlags |= STATE_Auto;
			}
			else
			{
				UngetToken(Token);
				break;
			}
			GetToken(Token);
		}
		if( !GotState )
			appThrowf( TEXT("Missing 'State'") );

		// By default a state extends the parent class's state of that name.
		FToken NameToken;
		if( !GetIdentifier(NameToken) )
			appThrowf( TEXT("Missing state name") );
		UState* ParentState = Cast<UState>(FindField( TopNode, NameToken.Identifier, UState::StaticClass(), TEXT("'state'") ));
		if( ParentState && ParentState->GetOwnerClass()==Class )
			appThrowf( TEXT("Duplicate state '%s'"), NameToken.Identifier );

		if( MatchIdentifier(NAME_Expands) || MatchIdentifier(NAME_Extends) )
		{
			FToken ParentToken;
			if( ParentState )
				appThrowf( TEXT("'Expands' not allowed here: state '%s' overrides version in parent class"), NameToken.Identifier );
			if( !GetIdentifier(ParentToken) )
				appThrowf( TEXT("Missing parent state name") );
			ParentState = Cast<UState>(FindField( TopNode, ParentToken.Identifier, UState::StaticClass(), TEXT("'state'") ));
			if( !ParentState )
				appThrowf( TEXT("'expands': Parent state '%s' not found"), ParentToken.Identifier );
		}

		PushNest( NEST_State, NameToken.Identifier, NULL );
		UState* State = CastChecked<UState>( TopNode );
		State->StateFlags |= StateFlags;
		State->SuperField = ParentState;
		RequireSymbol( TEXT("{"), TEXT("'State'") );
		NeedSemicolon=0;

		unguard;
	}
	else if( Token.Matches(NAME_Ignores) )
	{
		// ignores Func, Func, ...; in a state.
		guard(Ignores);
		CheckAllow( TEXT("'Ignores'"), ALLOW_Ignores );
		for( ; ; )
		{
			FToken IgnoreFunction;
			if( !GetToken(IgnoreFunction) )
				appThrowf( TEXT("'Ignores': Missing probe function name") );
			if
			(	IgnoreFunction.TokenName==NAME_None
			||	IgnoreFunction.TokenName.GetIndex() <  NAME_PROBEMIN
			||	IgnoreFunction.TokenName.GetIndex() >= NAME_PROBEMAX )
			{
				// An ordinary function: the state gets an empty one with
				// the same parameters.
				for( INT i=NestLevel-2; i>=1; i-- )
				{
					for( TFieldIterator<UFunction> Function(Nest[i].Node); Function; ++Function )
					{
						if( Function->GetFName()==IgnoreFunction.TokenName )
						{
							if( Function->FunctionFlags & FUNC_Final )
								appThrowf( TEXT("'%s': Cannot ignore final functions"), Function->GetName() );

							PushNest( NEST_Function, Function->GetName(), NULL );
							UFunction* TopFunction = CastChecked<UFunction>( TopNode );
							TopFunction->FunctionFlags    |= (Function->FunctionFlags & FUNC_FuncOverrideMatch);
							TopFunction->NumParms          = Function->NumParms;
							TopFunction->SuperField        = *Function;

							UField** PrevLink = &TopFunction->Children;
#line 4362
							check(*PrevLink==NULL);
							for( TFieldIterator<UProperty> It(*Function); It && (It->PropertyFlags & CPF_Parm); ++It )
							{
								UProperty* NewProperty=NULL;
								if( It->IsA(UByteProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UByteProperty;
									Cast<UByteProperty>(NewProperty)->Enum = Cast<UByteProperty>(*It)->Enum;
								}
								else if( It->IsA(UIntProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UIntProperty;
								}
								else if( It->IsA(UBoolProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UBoolProperty;
								}
								else if( It->IsA(UFloatProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UFloatProperty;
								}
								else if( It->IsA(UClassProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UClassProperty;
									Cast<UObjectProperty>(NewProperty)->PropertyClass = Cast<UObjectProperty>(*It)->PropertyClass;
									Cast<UClassProperty>(NewProperty)->MetaClass = Cast<UClassProperty>(*It)->MetaClass;
								}
								else if( It->IsA(UObjectProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UObjectProperty;
									Cast<UObjectProperty>(NewProperty)->PropertyClass = Cast<UObjectProperty>(*It)->PropertyClass;
								}
								else if( It->IsA(UNameProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UNameProperty;
								}
								else if( It->IsA(UStrProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UStrProperty;
								}
								else if( It->IsA(UStructProperty::StaticClass()) )
								{
									NewProperty = new(TopFunction,It->GetName(),RF_Public)UStructProperty;
									Cast<UStructProperty>(NewProperty)->Struct = Cast<UStructProperty>(*It)->Struct;
								}
								else appErrorf( TEXT("Unknown property type %s"), It->GetClass()->GetName() );
								NewProperty->ArrayDim = It->ArrayDim;
								NewProperty->PropertyFlags = It->PropertyFlags;
								*PrevLink              = NewProperty;
								PrevLink = &(*PrevLink)->Next;
							}

							PopNest( NEST_Function, TEXT("Ignores") );
							goto FoundIgnore;
						}
					}
				}
				appThrowf( TEXT("'Ignores': '%s' is not a function"), IgnoreFunction.Identifier );
				FoundIgnore:;
			}
			else
			{
				// A probe: clear its bit in the state's mask.
				UState* State = CastChecked<UState>( TopNode );
				State->IgnoreMask &= ~((QWORD)1 << (IgnoreFunction.TokenName.GetIndex() - NAME_PROBEMIN));
			}

			if( !MatchSymbol(TEXT(",")) )
				break;
		}
		unguard;
	}
	else if( Token.Matches(NAME_Replication) )
	{
		// The replication block is compiled after everything else; for
		// now, note where it is and skip it.
		guard(Replication);
		if( TopNest->NestType != NEST_Class )
			appThrowf( TEXT("'Replication' is not allowed here") );
		RequireSymbol( TEXT("{"), TEXT("'Replication'") );
		TopNode->TextPos = InputPos;
		TopNode->Line    = InputLine;
		SkipStatements( 1, TEXT("'Replication'") );

		NeedSemicolon=0;
		unguard;
	}
	else if( Token.Matches(TEXT("#")) )
	{
		guard(Directive);
		CompileDirective();
		NeedSemicolon=0;
		unguard;
	}
	else
	{
		return 0;
	}
	return 1;
	unguard;
}

/*-----------------------------------------------------------------------------
	Commands.
-----------------------------------------------------------------------------*/

// Compiles the command Token starts; only the second pass compiles code.
// FUNCTION: EDITOR 0x102BE710
void FScriptCompiler::CompileCommand( FToken& Token, UBOOL& NeedSemicolon )
{
	guard(FScriptCompiler::CompileCommand);
#line 4473
	check(Pass==1);
	if( Token.Matches(NAME_Switch) )
	{
		// switch( Expr ) { ... }: the value's size follows the token.
		guard(Switch);
		CheckAllow( TEXT("'Switch'"), ALLOW_Cmd );
		PushNest( NEST_Switch, TEXT(""), NULL );

		Writer << EX_Switch;
		FRetryPoint LowRetry; InitRetry(LowRetry);
		CompileExpr( FPropertyBase(CPT_None), TEXT("'Switch'"), &TopNest->SwitchType );
		if( TopNest->SwitchType.ArrayDim != 1 )
			appThrowf( TEXT("Can't switch on arrays") );
		FRetryPoint HighRetry; InitRetry(HighRetry);
		EmitSize( TopNest->SwitchType.GetSize(), TEXT("'Switch'") );
		CodeSwitcheroo(LowRetry,HighRetry);
		TopNest->SwitchType.PropertyFlags &= ~(CPF_OutParm);

		RequireSymbol( TEXT("{"), TEXT("'Switch'") );
		NeedSemicolon=0;

		unguard;
	}
	else if( Token.Matches(NAME_Case) )
	{
		// Each case links to the next, for when it does not match.
		guard(Case);
		CheckAllow( TEXT("'Class'"), ALLOW_Case );

		EmitChainUpdate(TopNest);

		Writer << EX_Case;
		EmitAddressToChainLater(TopNest);
		CompileExpr( TopNest->SwitchType, TEXT("'Case'") );
		RequireSymbol( TEXT(":"), TEXT("'Case'") );
		NeedSemicolon=0;

		TopNest->Allow |= ALLOW_Cmd | ALLOW_Label | ALLOW_Break;
		unguard;
	}
	else if( Token.Matches(NAME_Default) && (TopNest->Allow & ALLOW_Case) )
	{
		guard(Default);
		CheckAllow( TEXT("'Default'"), ALLOW_Case );

		EmitChainUpdate(TopNest);

		// The default case ends the chain.
		Writer << EX_Case;
		_WORD W=MAXWORD; Writer << W;
		RequireSymbol( TEXT(":"), TEXT("'Default'") );
		NeedSemicolon=0;

		TopNest->Allow &= ~ALLOW_Case;
		TopNest->Allow |=  ALLOW_Cmd | ALLOW_Label | ALLOW_Break;
		unguard;
	}
	else if( Token.Matches(NAME_Return) )
	{
		guard(Return);
		CheckAllow( TEXT("'Return'"), ALLOW_Return );

		// Leave any foreach loops first.
		for( INT i=NestLevel-1; i>0; i-- )
		{
			if( Nest[i].NestType==NEST_Function )
				break;
			else if( Nest[i].NestType==NEST_ForEach )
				Writer << EX_IteratorPop;
		}
		if( i <= 0 )
			appThrowf( TEXT("Internal consistency error on 'Return'") );
		UFunction* Function = CastChecked<UFunction>(Nest[i].Node);
		UProperty* Return = Function->GetReturnProperty();

		Writer << EX_Return;
		if( Return )
		{
			FPropertyBase Property(Return);
			Property.PropertyFlags &= ~CPF_OutParm;
			CompileExpr( Property, TEXT("'Return'") );
		}
		else
		{
			Writer << EX_Nothing;
		}

		unguard;
	}
	else if( Token.Matches(NAME_If) )
	{
		guard(If);
		CheckAllow( TEXT("'If'"), ALLOW_Cmd );
		PushNest( NEST_If, TEXT(""), NULL );

		// Jump to the next part when false.
		Writer << EX_JumpIfNot;
		EmitAddressToChainLater(TopNest);

		RequireSymbol( TEXT("("), TEXT("'If'") );
		CompileExpr( FPropertyBase(CPT_Bool), TEXT("'If'") );
		RequireSymbol( TEXT(")"), TEXT("'If'") );

		NeedSemicolon = 0;
		if( !MatchSymbol( TEXT("{") ) )
		{
			CompileStatements();
			PopNest( NEST_If, TEXT("'If'") );
		}
		unguard;
	}
	else if( Token.Matches(NAME_While) )
	{
		guard(While);
		CheckAllow( TEXT("'While'"), ALLOW_Cmd );
		PushNest( NEST_Loop, TEXT(""), NULL );
		TopNest->Allow |= ALLOW_InWhile;

		TopNest->SetFixup(FIXUP_LoopStart,TopNode->Script.Num());

		Writer << EX_JumpIfNot;
		EmitAddressToFixupLater(TopNest,FIXUP_LoopEnd,NAME_None);

		RequireSymbol( TEXT("("), TEXT("'While'") );
		CompileExpr( FPropertyBase(CPT_Bool), TEXT("'While'") );
		RequireSymbol( TEXT(")"), TEXT("'While'") );

		NeedSemicolon=0;
		if( !MatchSymbol(TEXT("{")) )
		{
			CompileStatements();
			PopNest( NEST_Loop, TEXT("'While'") );
		}

		unguard;
	}
	else if(Token.Matches(NAME_Do))
	{
		guard(Do);
		CheckAllow( TEXT("'Do'"), ALLOW_Cmd );
		PushNest( NEST_Loop, TEXT(""), NULL );

		TopNest->SetFixup(FIXUP_LoopStart,TopNode->Script.Num());

		NeedSemicolon=0;
		if( !MatchSymbol(TEXT("{")) )
		{
			CompileStatements();
			PopNest( NEST_Loop, TEXT("'Do'") );
		}

		unguard;
	}
	else if( Token.Matches(NAME_Break) )
	{
		guard(Break);
		CheckAllow( TEXT("'Break'"), ALLOW_Break );

		// The innermost loop or switch.
		INT iNest = FindNest(NEST_Loop);
		iNest     = Max(iNest,FindNest(NEST_For    ));
		iNest     = Max(iNest,FindNest(NEST_ForEach));
		iNest     = Max(iNest,FindNest(NEST_Switch ));
#line 4649
		check(iNest>0);

		Writer << EX_Jump;
		if     ( Nest[iNest].NestType == NEST_Loop    ) EmitAddressToFixupLater( &Nest[iNest], FIXUP_LoopEnd,     NAME_None );
		else if( Nest[iNest].NestType == NEST_For     ) EmitAddressToFixupLater( &Nest[iNest], FIXUP_ForEnd,      NAME_None );
		else if( Nest[iNest].NestType == NEST_ForEach ) EmitAddressToFixupLater( &Nest[iNest], FIXUP_IteratorEnd, NAME_None );
		else                                            EmitAddressToFixupLater(TopNest,FIXUP_SwitchEnd,NAME_None);

		unguard;
	}
	else if( Token.Matches(NAME_Continue) )
	{
		guard(Break);
		CheckAllow( TEXT("'Continue'"), ALLOW_Continue );

		INT iNest = FindNest(NEST_Loop);
		iNest     = Max(iNest,FindNest(NEST_For    ));
		iNest     = Max(iNest,FindNest(NEST_ForEach));
#line 4669
		check(iNest>0);

		// Back to where the loop tests its condition.
		if( Nest[iNest].NestType == NEST_Loop )
		{
			Writer << EX_Jump;
			EmitAddressToFixupLater( &Nest[iNest], FIXUP_LoopPostCond, NAME_None );
		}
		else if( Nest[iNest].NestType == NEST_For )
		{
			Writer << EX_Jump;
			EmitAddressToFixupLater( &Nest[iNest], FIXUP_ForInc, NAME_None );
		}
		else if( Nest[iNest].NestType == NEST_ForEach )
		{
			Writer << EX_IteratorNext;
			Writer << EX_Jump;
			EmitAddressToFixupLater( &Nest[iNest], FIXUP_IteratorEnd, NAME_None );
		}

		unguard;
	}
	else if(Token.Matches(NAME_For))
	{
		// for( Var=Expr; Test; Step ): the step is compiled at the end
		// of the loop, from the source text kept in ForRetry.
		guard(For);
		CheckAllow( TEXT("'For'"), ALLOW_Cmd );
		PushNest( NEST_For, TEXT(""), NULL );

		RequireSymbol( TEXT("("), TEXT("'For'") );
			CompileAssignment( TEXT("'For'") );
		RequireSymbol( TEXT(";"), TEXT("'For'") );
			TopNest->SetFixup(FIXUP_ForStart,TopNode->Script.Num());
			Writer << EX_JumpIfNot;
			EmitAddressToFixupLater(TopNest,FIXUP_ForEnd,NAME_None);
			CompileExpr( FPropertyBase(CPT_Bool), TEXT("'For'") );
		RequireSymbol( TEXT(";"), TEXT("'For'") );
			InitRetry(TopNest->ForRetry);
			CompileAffector();
			PerformRetry(TopNest->ForRetry,1,0);
		RequireSymbol( TEXT(")"), TEXT("'For'") );

		NeedSemicolon=0;
		if( !MatchSymbol(TEXT("{")) )
		{
			CompileStatements();
			PopNest( NEST_For, TEXT("'If'") );
		}
		unguard;
	}
	else if( Token.Matches(NAME_ForEach) )
	{
		guard(ForEach);
		CheckAllow( TEXT("'ForEach'"), ALLOW_Cmd );
		PushNest( NEST_ForEach, TEXT(""), NULL );

		Writer << EX_Iterator;

		// Calling the iterator clears ALLOW_Iterator.
		FToken TypeToken;
		CompileExpr( FPropertyBase(CPT_None), TEXT("'ForEach'") );
		if( TopNest->Allow & ALLOW_Iterator )
			appThrowf( TEXT("'ForEach': An iterator expression is required") );

		EmitAddressToFixupLater( TopNest, FIXUP_IteratorEnd, NAME_None );

		NeedSemicolon = 0;
		if( !MatchSymbol(TEXT("{")) )
		{
			CompileStatements();
			PopNest( NEST_ForEach, TEXT("'ForEach'") );
		}
		unguard;
	}
	else if( Token.Matches(NAME_Assert) )
	{
		// The line goes in the code, for the message when it fails.
		guard(Assert);
		CheckAllow( TEXT("'Assert'"), ALLOW_Cmd );
		_WORD wLine = InputLine;
		Writer << EX_Assert;
		Writer << wLine;
		CompileExpr( FPropertyBase(CPT_Bool), TEXT("'Assert'") );
		unguard;
	}
	else if( Token.Matches(NAME_Goto) )
	{
		guard(Goto);
		CheckAllow( TEXT("'Goto'"), ALLOW_Label );
		if( TopNest->Allow & ALLOW_StateCmd )
		{
			// In state code the label is an expression, resolved when
			// the script runs.
			Writer << EX_GotoLabel;
			CompileExpr( FPropertyBase(CPT_Name), TEXT("'Goto'") );
		}
		else
		{
			// Elsewhere a jump to a label of the enclosing function.
			for( INT iNest=NestLevel-1; iNest>=2; iNest-- )
				if( Nest[iNest].NestType==NEST_State || Nest[iNest].NestType==NEST_Function || Nest[iNest].NestType==NEST_ForEach )
					break;
			if( iNest < 2 )
				appThrowf( TEXT("Goto is not allowed here") );
			FNestInfo* LabelNest = &Nest[iNest];

			FToken Label;
			if( !GetToken(Label) )
				appThrowf( TEXT("Goto: Missing label") );
			if( Label.TokenName == NAME_None )
				Label.TokenName = FName( Label.Identifier );
			if( Label.TokenName == NAME_None )
				appThrowf( TEXT("Invalid label '%s'"), Label.Identifier );

			Writer << EX_Jump;
			EmitAddressToFixupLater( LabelNest, FIXUP_Label, Label.TokenName );
		}
		unguard;
	}
	else if( Token.Matches(NAME_Stop) )
	{
		guard(Stop);
		CheckAllow( TEXT("'Stop'"), ALLOW_StateCmd );
		Writer << EX_Stop;
		unguard;
	}
	else if( Token.Matches(TEXT("}")) )
	{
		guard(EndBracket);
		if( TopNest->NestType==NEST_Class )
			appThrowf( TEXT("Unexpected '}' at class scope") );
		else if( TopNest->NestType==NEST_None )
			appThrowf( TEXT("Unexpected '}' at global scope") );
		PopNest( NEST_None, TEXT("'}'") );
		NeedSemicolon=0;
		unguard;
	}
	else if( Token.Matches(TEXT(";")) )
	{
		guard(Semicolon);
		NeedSemicolon=0;
		unguard;
	}
	else if( MatchSymbol(TEXT(":")) )
	{
		// Name: a label.
		guard(Label);
		CheckAllow( TEXT("Label"), ALLOW_Label );

		if( Token.TokenName == NAME_None )
			Token.TokenName = FName( Token.Identifier );
		if( Token.TokenName == NAME_None )
			appThrowf( TEXT("Invalid label name '%s'"), Token.Identifier );

		// A state's code starts at its first label.
		if( !(TopNest->Allow & ALLOW_Cmd ) )
		{
#line 4835
			check(TopNest->NestType==NEST_State);
			TopNest->Allow     |= ALLOW_Cmd;
			TopNest->Allow     &= ~(ALLOW_Function | ALLOW_VarDecl);
		}

		for( INT iNest=NestLevel-1; iNest>=2; iNest-- )
			if( Nest[iNest].NestType==NEST_State || Nest[iNest].NestType==NEST_Function || Nest[iNest].NestType==NEST_ForEach )
				break;
		if( iNest < 2 )
			appThrowf( TEXT("Labels are not allowed here") );
		FNestInfo *LabelNest = &Nest[iNest];

		for( FLabelRecord *LabelRec = LabelNest->LabelList; LabelRec; LabelRec=LabelRec->Next )
			if( LabelRec->Name == Token.TokenName )
				appThrowf( TEXT("Duplicate label '%s'"), *Token.TokenName );

		LabelNest->LabelList = new(GMem)FLabelRecord( Token.TokenName, TopNode->Script.Num(), LabelNest->LabelList );
		NeedSemicolon=0;

		unguard;
	}
	else
	{
		guard(Unknown);
		CheckAllow( TEXT("Expression"), ALLOW_Cmd );
		UngetToken(Token);
		CompileAffector();
		unguard;
	}
	unguard;
}

// Compiles a declaration or command. Returns 0 at the end of the input.
// FUNCTION: EDITOR 0x102C0460
INT FScriptCompiler::CompileStatement()
{
	guard(FScriptCompiler::CompileStatement);
	UBOOL NeedSemicolon = 1;

	FToken Token;
	if( !GetToken(Token,NULL,1) )
	{
		return 0;
	}
	else if( !CompileDeclaration( Token, NeedSemicolon ) )
	{
		if( Pass == 0 )
		{
			// The first pass skips code; it closes the function or state
			// and skips to its end.
			if( NestLevel < 3 )
				appThrowf( TEXT("Unexpected '%s'"), Token.Identifier );
			UngetToken(Token);
			PopNest( TopNest->NestType, NestTypeName(TopNest->NestType) );
			SkipStatements( 1, NestTypeName(TopNest->NestType) );
			NeedSemicolon = 0;
		}
		else
		{
			CompileCommand( Token, NeedSemicolon );
		}
	}

	if( NeedSemicolon )
	{
		if( !MatchSymbol(TEXT(";")) )
		{
			if( GetToken(Token) )
				appThrowf( TEXT("Missing ';' before '%s'"), Token.Identifier );
			else
				appThrowf( TEXT("Missing ';'") );
		}
	}
	return 1;
	unguard;
}

// Compiles statements until the block open now is closed.
// FUNCTION: EDITOR 0x102C06E0
void FScriptCompiler::CompileStatements()
{
	guard(FScriptCompiler::CompileStatements);

	INT OriginalNestLevel = NestLevel;
	do CompileStatement();
	while( NestLevel > OriginalNestLevel );

	unguard;
}

/*-----------------------------------------------------------------------------
	After parsing.
-----------------------------------------------------------------------------*/

// Once a class is parsed: sizes its defaults and its functions'
// parameter blocks, and gives each state the mask of probe functions it
// defines. Child structs are done too.
// FUNCTION: EDITOR 0x102C0780
void FScriptCompiler::PostParse( UStruct* Node )
{
	guard(FScriptCompiler::PostParse);

	UClass* ThisClass = Cast<UClass>( Node );
	if( ThisClass )
		ThisClass->Defaults.AddZeroed( ThisClass->GetPropertiesSize() - ThisClass->Defaults.Num() );

	UFunction* ThisFunction = Cast<UFunction>( Node );
	if( ThisFunction )
	{
		ThisFunction->ParmsSize=0;
		for( TFieldIterator<UProperty> It(ThisFunction); It; ++It )
		{
			if( It->PropertyFlags & CPF_Parm )
				ThisFunction->ParmsSize = It->Offset + It->GetSize();
			if( It->PropertyFlags & CPF_ReturnParm )
				ThisFunction->ReturnValueOffset = It->Offset;
		}
	}

	UState* ThisState = Cast<UState>( Node );
	if( ThisState )
	{
		for( TFieldIterator<UFunction> Function(ThisState); Function; ++Function )
		{
			if
			(	(Function->GetFName().GetIndex() >= NAME_PROBEMIN)
			&&	(Function->GetFName().GetIndex() <  NAME_PROBEMAX)
			&&  (Function->FunctionFlags & FUNC_Defined) )
				ThisState->ProbeMask |= (QWORD)1 << (Function->GetFName().GetIndex() - NAME_PROBEMIN);
		}
	}

	for( TFieldIterator<UStruct> It(Node); It && It.GetStruct()==Node; ++It )
		PostParse( *It );

	unguard;
}

// Skips tokens until SubCount more blocks have closed.
// FUNCTION: EDITOR 0x102C0A00
void FScriptCompiler::SkipStatements( int SubCount, const TCHAR* ErrorTag  )
{
	guard(FScriptCompiler::SkipStatements);
	FToken Token;
	while( SubCount>0 && GetToken( Token, NULL, 1 ) )
	{
		if		( Token.Matches(TEXT("{")) ) SubCount++;
		else if	( Token.Matches(TEXT("}")) ) SubCount--;
	}
	if( SubCount > 0 )
		appThrowf( TEXT("Unexpected end of file at end of %s"), ErrorTag );
	unguard;
}

/*-----------------------------------------------------------------------------
	The second pass.
-----------------------------------------------------------------------------*/

// Compiles the code of a class, state or function and of everything in
// it, from the positions the first pass noted; for the class itself,
// that is its replication block.
// FUNCTION: EDITOR 0x102C0B90
void FScriptCompiler::CompileSecondPass( UStruct* Node )
{
	guard(FScriptCompiler::CompileSecondPass);

	INT StartNestLevel = NestLevel;

	ENestType NewNest=NEST_None;
	if( Node->IsA(UFunction::StaticClass()) )
		NewNest = NEST_Function;
	else if( Node == Class )
		NewNest = NEST_Class;
	else if( Node->IsA(UState::StaticClass()) )
		NewNest = NEST_State;
#line 5031
	check(NewNest!=NEST_None);
	PushNest( NewNest, Node->GetName(), Node );
#line 5033
	check(TopNode==Node);
	TopNode->Script.Empty();

	// A function's network flags come from the one it overrides.
	UFunction* TopFunction = Cast<UFunction>( TopNode );
	if( TopFunction && TopFunction->GetSuperFunction() )
	{
		TopFunction->FunctionFlags &= ~FUNC_NetFuncFlags;
		TopFunction->FunctionFlags |= (TopFunction->GetSuperFunction()->FunctionFlags & FUNC_NetFuncFlags);
	}

	if( Node==Class && Node->Line!=INDEX_NONE )
	{
		// The replication block: reliable|unreliable if( Cond ) Names;
		InputPos  = PrevPos  = Node->TextPos;
		InputLine = PrevLine = Node->Line;

		while( 1 )
		{
			DWORD PropertyFlags = CPF_Net;
			DWORD FunctionFlags = FUNC_Net;
			FToken Token;
			GetToken( Token );
			if( Token.Matches( TEXT("}") ) )
			{
				break;
			}
			else if( Token.Matches(NAME_Reliable) )
			{
				FunctionFlags |= FUNC_NetReliable;
			}
			else if( !Token.Matches(NAME_Unreliable) )
			{
				appThrowf( TEXT("Missing 'Reliable' or 'Unreliable'") );
			}

			// The condition is compiled into the class's code; what it
			// covers points at it.
			RequireIdentifier( NAME_If, TEXT("Replication statement") );
			RequireSymbol( TEXT("("), TEXT("Replication condition") );
			_WORD RepOffset = TopNode->Script.Num();
			CompileExpr( FPropertyBase(CPT_Bool), TEXT("Replication condition") );
			RequireSymbol( TEXT(")"), TEXT("Replication condition") );

			do
			{
				FToken VarToken;
				if( !GetIdentifier(VarToken) )
					appThrowf( TEXT("Missing variable name in replication definition") );
				FName VarName = FName( VarToken.Identifier, FNAME_Find );
				if( VarName == NAME_None )
					appThrowf( TEXT("Unrecognized variable '%s' name in replication definition"), VarToken.Identifier );

				// A variable of this class...
				UBOOL Found=0;
				for( TFieldIterator<UProperty> It(Class); It && It.GetStruct()==Class; ++It )
				{
					if( It->GetFName()==VarName )
					{
						if( It->PropertyFlags & CPF_Net )
							appThrowf( TEXT("Variable '%s' already has a replication definition"), *VarName );

						It->PropertyFlags |= PropertyFlags;
						It->RepOffset = RepOffset;
						Found = 1;
						break;
					}
				}
				if( !Found )
				{
					// ... or a function it introduces.
					for( TFieldIterator<UFunction> Function(Class); Function && Function.GetStruct()==Class; ++Function )
					{
						if( Function->GetFName()==VarName )
						{
							if( Function->GetSuperFunction() )
								appThrowf( TEXT("Function '%s' is defined in base class '%s'"), *VarName, Function->GetSuperFunction()->GetOwnerClass()->GetName() );
							if( Function->FunctionFlags & FUNC_Net )
								appThrowf( TEXT("Function '%s' already has a replication definition"), *VarName );
							if( (Function->FunctionFlags&FUNC_Native) && (Function->FunctionFlags&FUNC_Final) )
								appThrowf( TEXT("Native final functions may not be replicated") );

							Function->FunctionFlags  |= FunctionFlags;
							Function->RepOffset       = RepOffset;
							Found                     = 1;
							break;
						}
					}
				}
				if( !Found )
					appThrowf( TEXT("Bad variable or function '%s' in replication definition"), *VarName );
			} while( MatchSymbol( TEXT(",") ) );

			RequireSymbol( TEXT(";"), TEXT("Replication definition") );
		}
	}

	for( TFieldIterator<UStruct> Child(Node); Child && Child.GetStruct()==Node; ++Child )
		if( Child->GetClass() != UStruct::StaticClass() )
			CompileSecondPass( *Child );
#line 5147
	check(TopNode==Node);

	UBOOL DoCompile=0;
	if( Node->Line!=INDEX_NONE && Node!=Class )
	{
		InputPos  = PrevPos  = Node->TextPos;
		PrevLine  = Node->Line;
		InputLine = Node->Line;

		UFunction* TopFunction = Cast<UFunction>( TopNode );
		UState*    TopState    = Cast<UState   >( TopNode );
		if( TopFunction && !(TopFunction->FunctionFlags & FUNC_Native) )
		{
			DoCompile = (TopFunction->FunctionFlags & FUNC_Defined);
		}
		else if( TopFunction )
		{
			// A native function's code just names its parameters.
			for( TFieldIterator<UProperty> It(TopFunction); It && (It->PropertyFlags&(CPF_Parm|CPF_ReturnParm))==CPF_Parm; ++It )
			{
				UProperty* Property = *It;
				Writer << EX_NativeParm;
				Writer << Property;
			}
		}
		else if( TopState )
		{
			DoCompile = 1;
		}
	}

	if( DoCompile )
	{
		LinesCompiled -= InputLine;
		while( NestLevel > StartNestLevel )
			if( !CompileStatement() )
				appThrowf( TEXT("Unexpected end of code in %s"), Node->GetClass()->GetName() );
		LinesCompiled += InputLine;
	}
	else if( Node!=Class )
	{
		PopNest( NewNest, Node->GetClass()->GetName() );
	}
	unguardf(( TEXT("(%s)"), Node->GetFullName() ));
}

// Clears the replication of every function in Node, before the second
// pass sets it again.
// FUNCTION: EDITOR 0x102C15D0
void InitReplication( UClass* Class, UStruct* Node )
{
	guard(InitReplication);
	UFunction* Function = Cast<UFunction>( Node );
	if( Function )
	{
		Function->FunctionFlags &= ~(FUNC_NetFuncFlags);
		Function->RepOffset = MAXWORD;
	}
	for( TFieldIterator<UStruct> Child(Node); Child && Child.GetStruct()==Node; ++Child )
	{
		InitReplication( Class, *Child );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Compiling a class.
-----------------------------------------------------------------------------*/

// Runs one pass over a class's script: pass 0 parses the declarations,
// pass 1 compiles the code. Errors are reported, not thrown; returns
// whether the pass succeeded.
// FUNCTION: EDITOR 0x102C1760
INT FScriptCompiler::CompileScript( UClass* InClass, FMemStack* InMem, UBOOL InBooting, INT InPass )
{
	guard(FScriptCompiler::CompileScript);
	Booting       = InBooting;
	Class         = InClass;
	Pass	      = InPass;
	Mem           = InMem;
	UBOOL Success  = 0;
	FMemMark Mark(*Mem);
	Warn->SetContext( this );

	// Work from the package's directory.
	FString NewDir = FString::Printf( TEXT("..") PATH_SEPARATOR TEXT("%s"), InClass->GetOuter()->GetName() );
	FString SavedDir = GFileManager->GetDefaultDirectory();
	GFileManager->SetDefaultDirectory( *NewDir );

	guard(InitMessage);
	Warn->Logf( NAME_Log, TEXT("%s %s"), Pass ? TEXT("Compiling") : TEXT("Parsing"), Class->GetName() );
	unguard;

	// Every parent must have been parsed already.
	guard(CheckParsed);
	for( UClass* Temp = Class->GetSuperClass(); Temp; Temp=Temp->GetSuperClass() )
		if( !(Temp->ClassFlags & CLASS_Parsed) )
			appThrowf( TEXT("'%s' can't be compiled: Parent class '%s' has errors"), Class->GetName(), Temp->GetName() );
	unguard;

#line 5256
	check(!(Class->ClassFlags & CLASS_Compiled));
	if( Pass == 0 )
	{
		// Memory statistics, from here to the end of the parse.
		GAnimMem = 0;
		GAnimMem -= GMalloc->GetCurrentUsed();
		guard(InitFirstPass);
		GFlicTextureMem = 0;
		GTextureMem = 0;
		GMeshMem = 0;
		GSoundMem = 0;
		GTextureMips = 0;

		Class->Script.Empty();
		Class->Defaults.Empty();
		Class->Dependencies.Empty();
		Class->PropertiesSize = 0;

		// Flags and within-class come from the parent.
		Class->ClassFlags &= ~CLASS_RecompilerClear;
		if( Class->GetSuperClass() )
		{
			Class->ClassFlags |= (Class->GetSuperClass()->ClassFlags) & CLASS_Inherit;
			Class->ClassConfigName = Class->GetSuperClass()->ClassConfigName;
#line 5281
			check(Class->GetSuperClass()->ClassWithin);
			if( !Class->ClassWithin )
				Class->ClassWithin = Class->GetSuperClass()->ClassWithin;
		}

#line 5286
		check(Class->ClassWithin);
		unguard;
	}
	else
	{
		guard(InitSecondPass);

		Class->Script.Empty();

		// Replication is set again from the replication block.
		for( TFieldIterator<UProperty> It(Class); It && It.GetStruct()==Class; ++It )
		{
			It->PropertyFlags &= ~CPF_Net;
			It->RepOffset = MAXWORD;
		}
		InitReplication( Class, Class );
		unguard;
	}

	guard(InitCompiler);
	OriginalPropertiesSize = Class->GetPropertiesSize();
	Input		  = *Class->ScriptText->Text;
	InputLen	  = appStrlen(Input);
	InputPos	  = 0;
	PrevPos		  = 0;
	PrevLine	  = 1;
	InputLine     = 1;
	unguard;

	guard(InitNesting);
	NestLevel	= 0;
	TopNest		= &Nest[-1];
	PushNest( NEST_None, TEXT(""), NULL );
	unguard;

	guard(TryCompile);
	try
	{
		if( Pass == 0 )
		{
			guard(FirstPass);
			while( CompileStatement() )
				StatementsCompiled++;

			LinesCompiled += InputLine;

			// The first pass makes no code.
			Class->Script.Empty();
			Class->ClassFlags |= CLASS_Parsed;
			unguard;
		}
		else
		{
			guard(SecondPass);
			CompileSecondPass( Class );
			Class->ClassFlags |= CLASS_Compiled;
			unguard;
		}

		// Only the class block may be open at the end.
		if     ( NestLevel==0 )	appThrowf ( TEXT("Internal nest inconsistency") );
		else if( NestLevel==1 )	appThrowf ( TEXT("Missing 'Class' definition") );
		else if( NestLevel==2 ) PopNest( NEST_Class, TEXT("'Class'") );
		else if( NestLevel >2 ) appThrowf ( TEXT("Unexpected end of script in '%s' block"), NestTypeName(TopNest->NestType) );

		if( Pass == 0 )
		{
			PostParse( Class );
			Class->Dependencies.Shrink();
			Class->PackageImports.Shrink();
			Class->Defaults.Shrink();
#line 5370
			check(Class->GetPropertiesSize()==Class->Defaults.Num());

			guard(FirstPassCleanup);

			// A native class's script variables must fit its C++ class.
			if
			(  (Class->GetFlags() & RF_Native)
			&&	OriginalPropertiesSize
			&&	Align(Class->Defaults.Num(),4)!=OriginalPropertiesSize
			&&	GCheckNatives )
			{
				Warn->Logf( NAME_Warning, TEXT("Native class %s size mismatch (script %i, C++ %i)"), Class->GetName(), Class->Defaults.Num(), OriginalPropertiesSize );
				GCheckNatives = 0;
			}

			for( TFieldIterator<UProperty> It(Class); It && It->GetOuter()==Class; ++It )
			{
				if( It->PropertyFlags & CPF_Localized )
					Class->ClassFlags |= CLASS_Localized;
				if( It->PropertyFlags & CPF_Config )
					Class->ClassFlags |= CLASS_Config;
			}

			if( GEditor->GodMode )
			{
				GAnimMem += GMalloc->GetCurrentUsed();
				debugfSlow( NAME_None, TEXT("%s %.2f %.2f %.2f %i %.2f %.2f"), Class->GetName(), GAnimMem/1024.f, GMeshMem/1024.f, GTextureMem/1024.f, GTextureMips, GFlicTextureMem/1024.f, GSoundMem/1024.f );
			}

			Class->GetDefaultObject()->InitClassDefaultObject( Class );
			unguard;
		}
		if( Pass==0 || GEditor->bBootstrapping )
		{
			// The default properties.
			guard(RestoreProperties);
			Class->GetDefaultObject()->InitClassDefaultObject( Class );
			ImportProperties( Class, &Class->Defaults(0), (ULevel*)NULL, *Class->DefaultPropText, Class->GetOuter(), Warn );
			unguard;
		}
		Success = 1;
	}
	catch( TCHAR* ErrorMsg )
	{
		// While building the scripts from scratch every error is fatal.
		guard(CompileError);
		if( GEditor->bBootstrapping )
		{
			Warn->Log( NAME_Error, ErrorMsg );
			appErrorf( TEXT("Failed due to errors.") );
		}

		AddResultText( TEXT("Error in %s, Line %i: %s\r\n"), Class->GetName(), InputLine, ErrorMsg );

		// The class must be parsed and compiled again.
		Class->ClassFlags &= ~(CLASS_Parsed | CLASS_Compiled);
		Class->Script.Empty();
		Class->Dependencies.Empty();

		unguard;
	}
	unguard;

	guard(Cleanup);
	Class->Bind();
	Mark.Pop();
	GFileManager->SetDefaultDirectory( *SavedDir );
	Warn->SetContext( NULL );
	unguard;

	return Success;
	unguardf(( TEXT("(%s, Pass %i, Line %i)"), Class->GetFullName(), InPass, InputLine ));
}

// Logs a message, and adds it to the error text if there is one.
// FUNCTION: EDITOR 0x102C2860
void VARARGS FScriptCompiler::AddResultText( TCHAR* Fmt, ... )
{
	TCHAR TempStr[4096];
	GET_VARARGS( TempStr, ARRAY_COUNT(TempStr), Fmt );
	debugf( NAME_Log, TempStr );
	if( ErrorText )
		ErrorText->Log( TempStr );
};

/*-----------------------------------------------------------------------------
	Making the scripts.
-----------------------------------------------------------------------------*/

// Parses Class, unless it is parsed already, and then its subclasses.
// Returns 0 on the first error.
// FUNCTION: EDITOR 0x102C3690
static UBOOL ParseScripts( TArray<UClass*>& AllClasses, FScriptCompiler& Compiler, UClass* Class, UBOOL MakeAll, UBOOL Booting )
{
	guard(MakeScript);
#line 5482
	check(Class!=NULL);
	if( !Class->ScriptText )
		return 1;

	if( MakeAll )
		Class->ClassFlags &= ~CLASS_Parsed;
	if( !(Class->ClassFlags & CLASS_Parsed) )
		if( !Compiler.CompileScript( Class, &GMem, Booting, 0 ) )
			return 0;
#line 5492
	check(Class->ClassFlags & CLASS_Parsed);

	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
		if( (*It)->GetSuperClass()==Class && !ParseScripts( AllClasses, Compiler, *It, MakeAll, Booting ) )
			return 0;

	return 1;
	unguard;
}

// Compiles Class, unless it is compiled already, and then its
// subclasses. Nothing is compiled in god mode.
// FUNCTION: EDITOR 0x102C3820
static UBOOL CompileScripts( TArray<UClass*>& AllClasses, FScriptCompiler& Compiler, UClass* Class )
{
	guard(CompileScripts);
	if( GEditor->GodMode )
		return 0;

	if( Class->ScriptText )
	{
		if( !(Class->ClassFlags & CLASS_Compiled) )
			if( !Compiler.CompileScript( Class, &GMem, 0, 1 ) )
				return 0;
#line 5522
		check(Class->ClassFlags & CLASS_Compiled);
	}

	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
		if( (*It)->GetSuperClass()==Class && !CompileScripts( AllClasses, Compiler, *It ) )
			return 0;

	return 1;
	unguard;
}

// Saves a field and everything in it to the transaction, so that a
// failed make can put them back.
// FUNCTION: EDITOR 0x102C39A0
static void SaveRecursiveFields( FTransactionBase* Tr, UField* Field )
{
	guard(SaveRecursiveFields);
	Tr->SaveObject( Field );
	UStruct* ThisStruct = Cast<UStruct>( Field );
	if( ThisStruct )
		for( TFieldIterator<UField> It(ThisStruct); It && It.GetStruct()==ThisStruct; ++It )
			SaveRecursiveFields( Tr, *It );
	unguard;
}

// Parses and compiles every script that needs it: those whose text
// changed (all with MakeAll), those whose parent is not parsed and those
// that depend on a class that is not. Returns whether all succeeded.
// FUNCTION: EDITOR 0x102C28E0
UBOOL UEditorEngine::MakeScripts( FFeedbackContext* Warn, UBOOL MakeAll, UBOOL Booting )
{
	guard(UEditorEngine::MakeScripts);
	FMemMark Mark(GMem);
	FTransactionBase* Transaction = Trans ? Trans->CreateInternalTransaction() : NULL;
	FScriptCompiler	Compiler( Warn );

	TArray<UClass*> AllClasses;
	for( TObjectIterator<UClass> ObjIt; ObjIt; ++ObjIt )
		AllClasses.AddItem( *ObjIt );

	guard(DowngradeClasses);
	if( Compiler.ShowDep )
		debugf( NAME_DevCompile, TEXT("DowngradeClasses:") );
	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
	{
		if( (*It)->ScriptText )
		{
			if
			(	(*It)->Dependencies.Num()==0
			||	(*It)->GetScriptTextCRC()!=(*It)->Dependencies(0).ScriptTextCRC
			||	MakeAll )
			{
				if( Compiler.ShowDep )
				{
					if( MakeAll )
						debugf( NAME_DevCompile, TEXT("   MakeAll: %s"), (*It)->GetName() );
					else
						debugf( NAME_DevCompile, TEXT("   Uncompiled: %s"), (*It)->GetName() );
				}
				(*It)->ClassFlags &= ~(CLASS_Parsed | CLASS_Compiled);
			}
		}
	}
	unguard;

	guard(DowngradeParents);
	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
	{
		if( (*It)->ScriptText )
		{
			for( UClass* Parent=(*It)->GetSuperClass(); Parent; Parent=Parent->GetSuperClass() )
			{
				if( Parent->ScriptText && !(Parent->ClassFlags & CLASS_Parsed) )
				{
					if( Compiler.ShowDep )
						debugf( NAME_DevCompile, TEXT("   Parent unparsed: %s"), (*It)->GetName() );
					(*It)->ClassFlags &= ~(CLASS_Parsed | CLASS_Compiled);
				}
			}
		}
	}
	unguard;

	guard(DowngradeDependencies);
	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
	{
		if( (*It)->ScriptText )
		{
			for( INT j=1; j<(*It)->Dependencies.Num(); j++ )
			{
				if( !((*It)->Dependencies(j).Class->ClassFlags & CLASS_Parsed) )
				{
					if( Compiler.ShowDep )
						debugf( NAME_DevCompile, TEXT("   Uncompiled due to dependency on %s: %s"), (*It)->Dependencies(j).Class->GetName(), (*It)->GetName() );
					(*It)->ClassFlags &= ~CLASS_Compiled;
				}
			}
		}
	}
	unguard;

	// Keep the default properties of the classes to be parsed again as
	// text, to import after; and save the classes in case it fails.
	guard(ExportObjects);
	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
	{
		if
		(	(*It)->ScriptText
		&&	!((*It)->ClassFlags & CLASS_Parsed)
		&&	(*It)->Defaults.Num()
		&&	(*It)->DefaultPropText==TEXT("") )
		{
			FStringOutputDevice Ar;
			UObject::ExportProperties( Ar, *It, &(*It)->Defaults(0), 0, (*It)->GetSuperClass(), (*It)->GetSuperClass() ? (BYTE*)(*It)->GetSuperClass()->GetDefaultObject() : NULL );
			(*It)->DefaultPropText = Ar;
		}

		if
		(	Transaction
		&&	(*It)->ScriptText
		&&	(!((*It)->ClassFlags & CLASS_Parsed) || !((*It)->ClassFlags & CLASS_Compiled)) )
			SaveRecursiveFields( Transaction, *It );
	}
	unguard;

	Compiler.ShowDep            = ParseParam( appCmdLine(), TEXT("SHOWDEP") );
	Compiler.StatementsCompiled	= 0;
	Compiler.LinesCompiled		= 0;
	Compiler.ErrorText			= Results;
	if( Compiler.ErrorText )
		Compiler.ErrorText->Text.Empty();

	UBOOL Success=0;
	guard(DoScripts);
	Success
	=	ParseScripts( AllClasses, Compiler, UObject::StaticClass(), MakeAll, Booting )
	&&	CompileScripts( AllClasses, Compiler, UObject::StaticClass() );
	unguard;

	if( Success )
	{
		if( Compiler.LinesCompiled )
			Compiler.AddResultText( TEXT("Success: Compiled %i line(s), %i statement(s).\r\n"), Compiler.LinesCompiled, Compiler.StatementsCompiled );
		else
			Compiler.AddResultText( TEXT("Success: Everything is up to date") );
	}
	else
	{
		// Put the classes back as they were.
		if( Transaction )
			Transaction->Apply();
	}
	guard(CleanupPropText);
	for( TArray<UClass*>::TIterator It(AllClasses); It; ++It )
		(*It)->DefaultPropText=TEXT("");
	unguard;
	if( Transaction )
		delete Transaction;
	Mark.Pop();
	return Success;
	unguard;
}

// Whether Class and all its subclasses are parsed, compiled and up to
// date; logs the first that is not to Ar.
// FUNCTION: EDITOR 0x102C3C30
UBOOL UEditorEngine::CheckScripts( FFeedbackContext* Warn, UClass* Class, FOutputDevice& Ar )
{
	guard(UEditorEngine::CheckScripts);
#line 5703
	check(Class);

	// Classes without scripts have no dependencies.
	if( Class->Dependencies.Num()==0 )
		return 1;
#line 5708
	check(Class->Dependencies(0).Class==Class);

	if( !(Class->ClassFlags & CLASS_Parsed) )
	{
		Ar.Logf( TEXT("Class %s is unparsed"), Class->GetName() );
		return 0;
	}

	if( !(Class->ClassFlags & CLASS_Compiled) )
	{
		Ar.Logf( TEXT("Class %s is uncompiled"), Class->GetName() );
		return 0;
	}

	// The class itself, its parent, then what else it depends on.
	for( INT i=0; i<Class->Dependencies.Num(); i++ )
	{
		if( !Class->Dependencies(i).IsUpToDate() )
		{
			if( i==0 )
				Ar.Logf( TEXT("Class %s is out of date"), Class->GetName() );
			else if( i==1 && Class->GetSuperClass() )
				Ar.Logf( TEXT("Class %s's parent is out of date"), Class->GetName() );
			else
				Ar.Logf( TEXT("Class %s's dependency %s is out of date"), Class->GetName(), Class->Dependencies(i).Class->GetName() );
			return 0;
		}
	}

	for( TObjectIterator<UClass> It; It; ++It )
		if( It->GetSuperClass()==Class && !CheckScripts(Warn,*It,Ar) )
			return 0;

	return 1;
	unguardf(( TEXT("(%s)"), Class->GetName() ));
}
