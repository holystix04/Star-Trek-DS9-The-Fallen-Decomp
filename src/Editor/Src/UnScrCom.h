/*=============================================================================
	UnScrCom.h: the UnrealScript compiler's tokens, nesting state and
	compiler class.
=============================================================================*/

/*-----------------------------------------------------------------------------
	Constants and types.
-----------------------------------------------------------------------------*/

// Deepest nesting of blocks.
enum {MAX_NEST_LEVELS = 16};

// Kinds of token.
enum ETokenType
{
	TOKEN_None				= 0x00,		// Nothing.
	TOKEN_Identifier		= 0x01,		// A name.
	TOKEN_Symbol			= 0x02,		// Punctuation.
	TOKEN_Const				= 0x03,		// A literal.
	TOKEN_Max				= 0x0D
};

// What opened a block.
enum ENestType
{
	NEST_None				=0x0000,
	NEST_Class				=0x0001,
	NEST_State				=0x0002,
	NEST_Function			=0x0003,
	NEST_If					=0x0005,
	NEST_Loop				=0x0006,
	NEST_Switch				=0x0007,
	NEST_For				=0x0008,
	NEST_ForEach            =0x000A,
	NEST_Max				=0x000A
};

// What a block may contain.
enum ENestAllowFlags
{
	ALLOW_StateCmd			= 0x00001,	// State code.
	ALLOW_Cmd				= 0x00002,	// Statements.
	ALLOW_Function			= 0x00004,	// Function declarations.
	ALLOW_State				= 0x00008,	// State declarations.
	ALLOW_ElseIf			= 0x00010,	// Else after an if.
	ALLOW_VarDecl			= 0x00040,	// Variable declarations.
	ALLOW_Class				= 0x00080,	// The class heading.
	ALLOW_Case				= 0x00100,	// Case labels.
	ALLOW_Default			= 0x00200,	// The default label.
	ALLOW_Return			= 0x00400,	// Return.
	ALLOW_Break				= 0x00800,	// Break.
	ALLOW_Label				= 0x02000,	// Labels.
	ALLOW_Ignores			= 0x04000,	// Ignores lists.
	ALLOW_Instance          = 0x08000,  // Instance variables and functions.
	ALLOW_InWhile           = 0x10000,  // Inside a while loop.
	ALLOW_Continue			= 0x20000,	// Continue.
	ALLOW_Iterator          = 0x40000,	// Iterator calls.
};

/*-----------------------------------------------------------------------------
	FPropertyBase.
-----------------------------------------------------------------------------*/

// The basic types. The conversion table in UnScrCom.cpp is indexed by
// these values.
enum EPropertyType
{
	CPT_None			= 0,
	CPT_Byte			= 1,
	CPT_Int				= 2,
	CPT_Bool			= 3,
	CPT_Float			= 4,
	CPT_ObjectReference	= 5,
	CPT_Name			= 6,
	CPT_Struct			= 10,
	CPT_Vector          = 11,
	CPT_Rotation        = 12,
	CPT_String          = 13,
	CPT_MAX				= 14,
};

// A type, as the compiler sees it.
class FPropertyBase
{
public:
	EPropertyType Type;
	INT ArrayDim;
	DWORD PropertyFlags;
	union
	{
		class UEnum* Enum;
		class UClass* PropertyClass;
		class UStruct* Struct;
		DWORD BitMask;
		INT StringSize;
	};
	UClass* MetaClass;

	FPropertyBase( EPropertyType InType )
	:	Type(InType), ArrayDim(1), PropertyFlags(0), BitMask(0), MetaClass(NULL)
	{}
	FPropertyBase( UEnum* InEnum )
	:	Type(CPT_Byte), ArrayDim(1), PropertyFlags(0), Enum(InEnum), MetaClass(NULL)
	{}
	FPropertyBase( UClass* InClass, UClass* InMetaClass=NULL )
	:	Type(CPT_ObjectReference), ArrayDim(1), PropertyFlags(0), PropertyClass(InClass), MetaClass(InMetaClass)
	{}
	FPropertyBase( UStruct* InStruct )
	:	Type(CPT_Struct), ArrayDim(1), PropertyFlags(0), Struct(InStruct), MetaClass(NULL)
	{}
	// The type of an existing property.
	FPropertyBase( UProperty* Property )
	{
		guard(FPropertyBase::FPropertyBase);
		UBOOL DynArray=0;
		if( Property->GetClass()==UArrayProperty::StaticClass() )
		{
			// A dynamic array: the type is its element's.
			DynArray = 1;
			Property = CastChecked<UArrayProperty>(Property)->Inner;
		}
		if( Property->GetClass()==UByteProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Byte);
			Enum = Cast<UByteProperty>(Property)->Enum;
		}
		else if( Property->GetClass()==UIntProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Int);
		}
		else if( Property->GetClass()==UBoolProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Bool);
			BitMask = Cast<UBoolProperty>(Property)->BitMask;
		}
		else if( Property->GetClass()==UFloatProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Float);
		}
		else if( Property->GetClass()==UClassProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_ObjectReference);
			PropertyClass = Cast<UClassProperty>(Property)->PropertyClass;
			MetaClass = Cast<UClassProperty>(Property)->MetaClass;
		}
		else if( Property->GetClass()==UObjectProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_ObjectReference);
			PropertyClass = Cast<UObjectProperty>(Property)->PropertyClass;
		}
		else if( Property->GetClass()==UNameProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Name);
		}
		else if( Property->GetClass()==UStrProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_String);
		}
		else if( Property->GetClass()==UStructProperty::StaticClass() )
		{
			*this = FPropertyBase(CPT_Struct);
			Struct = Cast<UStructProperty>(Property)->Struct;
		}
		else
		{
			appErrorf( TEXT("Unknown property type '%s'"), Property->GetFullName() );
		}
		ArrayDim = DynArray ? 0 : Property->ArrayDim;
		PropertyFlags = Property->PropertyFlags;
		unguard;
	}

	// Bytes taken by a value of the type.
	INT GetSize() const
	{
		static const INT ElementSizes[CPT_MAX] =
		{
			0,
			sizeof(BYTE),
			sizeof(INT),
			sizeof(DWORD),
			sizeof(FLOAT),
			sizeof(UObject*),
			sizeof(FName),
			0,
			0,
			0,
			0
		};
		INT ElementSize
		=	Type!=CPT_Struct
		?	ElementSizes[ Type ]
		:	Struct->GetPropertiesSize();
		return ElementSize * ArrayDim;
	}
	UBOOL IsVector() const
	{
		return Type==CPT_Struct && appStricmp(*Struct->GetFName(),TEXT("Vector"))==0;
	}
	UBOOL IsRotator() const
	{
		return Type==CPT_Struct && appStricmp(*Struct->GetFName(),TEXT("Rotator"))==0;
	}
	// Whether a value of type Other may be used here: exactly (Identity)
	// or as a generalisation.
	UBOOL MatchesType( const FPropertyBase& Other, UBOOL Identity ) const
	{
#line 219
		check(Type!=CPT_None || !Identity);

		// An out parameter takes only an exactly matching l-value.
		if( PropertyFlags & CPF_OutParm )
		{
			if( (Other.PropertyFlags & CPF_Const) || !(Other.PropertyFlags & CPF_OutParm) )
				return 0;
			Identity = 1;
		}

		if( Type==CPT_None && (Other.Type==CPT_None || !Identity) )
		{
			return 1;
		}
		else if( Type != Other.Type )
		{
			return 0;
		}
		else if( ArrayDim != Other.ArrayDim )
		{
			return 0;
		}
		else if( Type==CPT_Byte )
		{
			return Enum==Other.Enum || (Enum==NULL && !Identity);
		}
		else if( Type==CPT_ObjectReference )
		{
#line 252
			check(PropertyClass!=NULL);

			if( Identity )
			{
				return PropertyClass==Other.PropertyClass && MetaClass==Other.MetaClass;
			}
			else if( Other.PropertyClass==NULL )
			{
				// None goes anywhere.
				return 1;
			}
			else
			{
				if( Other.PropertyClass->IsChildOf(PropertyClass) )
					if( PropertyClass!=UClass::StaticClass() || Other.MetaClass->IsChildOf(MetaClass) )
						return 1;
				return 0;
			}
		}
		else if( Type==CPT_Struct )
		{
#line 276
			check(Struct!=NULL);
#line 277
			check(Other.Struct!=NULL);

			if( Identity ) return Struct==Other.Struct;
			else           return Other.Struct->IsChildOf(Struct);
		}
		else
		{
			return 1;
		}
	}
};

/*-----------------------------------------------------------------------------
	FToken.
-----------------------------------------------------------------------------*/

// A token just read, with its value when it is a constant.
class FToken : public FPropertyBase
{
public:
	ETokenType	TokenType;
	FName		TokenName;
	INT			StartPos;
	INT			StartLine;
	TCHAR		Identifier[NAME_SIZE];
	union
	{
		BYTE	Byte;
		INT		Int;
		UBOOL	Bool;
		FLOAT	Float;
		UObject* Object;
		TCHAR	NameBytes[sizeof(FName)];
		TCHAR	String[MAX_STRING_CONST_SIZE];
		TCHAR	VectorBytes[sizeof(FVector)];
		TCHAR	RotationBytes[sizeof(FRotator)];
		TCHAR	StructBytes[1024];
	};

	FToken()
	: FPropertyBase( CPT_None )
	{
		InitToken( CPT_None );
	}
	FToken( const FPropertyBase& InType )
	: FPropertyBase( CPT_None )
	{
		InitToken( CPT_None );
		(FPropertyBase&)*this = InType;
	}

	void InitToken( EPropertyType InType )
	{
		(FPropertyBase&)*this = FPropertyBase(InType);
		TokenType		= TOKEN_None;
		TokenName		= NAME_None;
		StartPos		= 0;
		StartLine		= 0;
	}
	UBOOL Matches( const TCHAR* Str )
	{
		return (TokenType==TOKEN_Identifier || TokenType==TOKEN_Symbol) && appStricmp(Identifier,Str)==0;
	}
	UBOOL Matches( FName Name )
	{
		return TokenType==TOKEN_Identifier && TokenName==Name;
	}
	// Turns the constant into the given type, where it can be.
	void AttemptToConvertConstant( const FPropertyBase& NewType )
	{
#line 354
		check(TokenType==TOKEN_Const);
		switch( NewType.Type )
		{
			case CPT_Int:		{INT        V(0);           if( GetConstInt     (V) ) SetConstInt     (V); break;}
			case CPT_Bool:		{UBOOL      V(0);           if( GetConstBool    (V) ) SetConstBool    (V); break;}
			case CPT_Float:		{FLOAT      V(0.f);         if( GetConstFloat   (V) ) SetConstFloat   (V); break;}
			case CPT_Name:		{FName      V(NAME_None);   if( GetConstName    (V) ) SetConstName    (V); break;}
			case CPT_Struct:
			{
				if( NewType.IsVector() )
				{
					FVector V( 0.f, 0.f, 0.f );
					if( GetConstVector( V ) )
						SetConstVector( V );
				}
				else if( NewType.IsRotator() )
				{
					FRotator V( 0, 0, 0 );
					if( GetConstRotation( V ) )
						SetConstRotation( V );
				}
				break;
			}
			case CPT_String:
			{
				break;
			}
			case CPT_Byte:
			{
				BYTE V=0;
				if( NewType.Enum==NULL && GetConstByte(V) )
					SetConstByte(NULL,V);
				break;
			}
			case CPT_ObjectReference:
			{
				UObject* Ob=NULL;
				if( GetConstObject( NewType.PropertyClass, Ob ) )
					SetConstObject( Ob );
				break;
			}
		}
	}

	void SetConstByte( UEnum* InEnum, BYTE InByte )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_Byte);
		Enum			= InEnum;
		Byte			= InByte;
		TokenType		= TOKEN_Const;
	}
	void SetConstInt( INT InInt )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_Int);
		Int				= InInt;
		TokenType		= TOKEN_Const;
	}
	void SetConstBool( UBOOL InBool )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_Bool);
		Bool 			= InBool;
		TokenType		= TOKEN_Const;
	}
	void SetConstFloat( FLOAT InFloat )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_Float);
		Float			= InFloat;
		TokenType		= TOKEN_Const;
	}
	void SetConstObject( UObject* InObject )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_ObjectReference);
		PropertyClass	= InObject ? InObject->GetClass() : NULL;
		Object			= InObject;
		TokenType		= TOKEN_Const;
		if( PropertyClass==UClass::StaticClass() )
			MetaClass = CastChecked<UClass>(InObject);
	}
	void SetConstName( FName InName )
	{
		(FPropertyBase&)*this = FPropertyBase(CPT_Name);
		*(FName *)NameBytes = InName;
		TokenType		= TOKEN_Const;
	}
	void SetConstString( TCHAR* InString, INT MaxLength=MAX_STRING_CONST_SIZE )
	{
		check(MaxLength>0);
		(FPropertyBase&)*this = FPropertyBase(CPT_String);
		if( InString != String )
			appStrncpy( String, InString, MaxLength );
		TokenType = TOKEN_Const;
	}
	void SetConstVector( FVector &InVector )
	{
		(FPropertyBase&)*this   = FPropertyBase(CPT_Struct);
		Struct                  = FindObjectChecked<UStruct>( ANY_PACKAGE, TEXT("Vector") );
		*(FVector *)VectorBytes = InVector;
		TokenType		        = TOKEN_Const;
	}
	void SetConstRotation( FRotator &InRotation )
	{
		(FPropertyBase&)*this      = FPropertyBase(CPT_Struct);
		Struct                     = FindObjectChecked<UStruct>( ANY_PACKAGE, TEXT("Rotator") );
		*(FRotator *)RotationBytes = InRotation;
		TokenType		           = TOKEN_Const;
	}

	UBOOL GetConstByte( BYTE& B )
	{
		if( TokenType==TOKEN_Const && Type==CPT_Byte )
		{
			B = Byte;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Int && Int>=0 && Int<255 )
		{
			B = Int;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Float && Float>=0 && Float<255 && Float==(INT)Float)
		{
			B = (BYTE)Float;
			return 1;
		}
		else return 0;
	}
	UBOOL GetConstInt( INT& I )
	{
		if( TokenType==TOKEN_Const && Type==CPT_Int )
		{
			I = Int;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Byte )
		{
			I = Byte;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Float && Float==(INT)Float)
		{
			I=(INT)Float;
			return 1;
		}
		else return 0;
	}
	UBOOL GetConstBool( UBOOL& B )
	{
		if( TokenType==TOKEN_Const && Type==CPT_Bool )
		{
			B = Bool;
			return 1;
		}
		else return 0;
	}
	UBOOL GetConstFloat( FLOAT& R )
	{
		if( TokenType==TOKEN_Const && Type==CPT_Float )
		{
			R = Float;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Int )
		{
			R = Int;
			return 1;
		}
		else if( TokenType==TOKEN_Const && Type==CPT_Byte )
		{
			R = Byte;
			return 1;
		}
		else return 0;
	}
	UBOOL GetConstObject( UClass* DesiredClass, UObject*& Ob )
	{
		if( TokenType==TOKEN_Const && Type==CPT_ObjectReference && (DesiredClass==NULL || PropertyClass->IsChildOf(DesiredClass)) )
		{
			Ob = Object;
			return 1;
		}
		return 0;
	}
	UBOOL GetConstName( FName& n )
	{
		if( TokenType==TOKEN_Const && Type==CPT_Name )
		{
			n = *(FName *)NameBytes;
			return 1;
		}
		return 0;
	}
	UBOOL GetConstVector( FVector& v )
	{
		if( TokenType==TOKEN_Const && IsVector() )
		{
			v = *(FVector *)VectorBytes;
			return 1;
		}
		return 0;
	}
	UBOOL GetConstRotation( FRotator& r )
	{
		if( TokenType==TOKEN_Const && IsRotator() )
		{
			r = *(FRotator *)RotationBytes;
			return 1;
		}
		return 0;
	}
};

/*-----------------------------------------------------------------------------
	Retry points.
-----------------------------------------------------------------------------*/

// A saved place in the input and the code, so that an attempt (such as
// trying an operator overload) can be undone. Retries stay within one
// statement.
struct FRetryPoint
{
	const TCHAR* Input;
	INT InputPos;
	INT InputLine;
	INT CodeTop;
};

/*-----------------------------------------------------------------------------
	FNestInfo.
-----------------------------------------------------------------------------*/

// Code addresses that are only known when a block closes.
enum EFixupType
{
	FIXUP_SwitchEnd		= 0, // End of a switch.
	FIXUP_IfEnd			= 1, // End of an if.
	FIXUP_LoopStart		= 2, // Start of a loop.
	FIXUP_LoopEnd		= 3, // End of a loop.
	FIXUP_LoopPostCond	= 4, // A loop's condition at the bottom.
	FIXUP_ForStart		= 5, // Start of a for loop.
	FIXUP_ForEnd		= 6, // End of a for loop.
	FIXUP_Label			= 7, // A label.
	FIXUP_IteratorEnd   = 8, // End of an iterator loop.
	FIXUP_ForInc        = 9, // A for loop's increment.
	FIXUP_MAX			=10,
};

// A placeholder in the code waiting for an address.
struct FNestFixupRequest
{
	EFixupType			Type;
	INT					iCode;
	FName				Name;
	FNestFixupRequest*	Next;

	FNestFixupRequest( EFixupType InType, INT iInCode, FName InName, FNestFixupRequest *InNext )
	:	Type	(InType)
	,	iCode	(iInCode)
	,	Name	(InName)
	,	Next	(InNext)
	{}
};

// A label seen in a block.
struct FLabelRecord : public FLabelEntry
{
	FLabelRecord* Next;

	FLabelRecord( FName InName, INT iInCode, FLabelRecord *InNext )
	:	FLabelEntry		( InName, iInCode )
	,	Next			( InNext )
	{}
};

// What a function declaration said.
struct FFuncInfo
{
	FToken		Function;
	INT			Precedence;
	DWORD		FunctionFlags;
	INT			iNative;
	INT			ExpectParms;

	FFuncInfo()
	:	Function		()
	,	Precedence		(0)
	,	FunctionFlags   (0)
	,	iNative			(0)
	,	ExpectParms		(0)
	{}
};

// The state of one level of nesting.
struct FNestInfo
{
	UStruct*		Node;
	ENestType		NestType;
	INT				Allow;

	INT				Fixups[FIXUP_MAX];
	FNestFixupRequest* FixupList;
	FLabelRecord*	LabelList;
	INT				iCodeChain;			// Placeholder for the next part of an if chain.

	FToken			SwitchType;
	FRetryPoint		ForRetry;

	void SetFixup( EFixupType Type, INT iCode )
	{
#line 694
		check(Fixups[Type]==MAXWORD);
		Fixups[Type] = iCode;
	}
};

/*-----------------------------------------------------------------------------
	FScriptCompiler.
-----------------------------------------------------------------------------*/

// Appends to the code of the node being compiled.
class FScriptWriter : public FArchive
{
public:
	FScriptWriter( class FScriptCompiler& InCompiler )
	: Compiler( InCompiler )
	{}
	void Serialize( void* V, INT Length );
	FArchive& operator<<( class FName& N )
		{DWORD D = *(DWORD*)&N; return *this << D;}
	FArchive& operator<<( class UObject*& Res )
		{DWORD D = (DWORD)Res; return *this << D;}
	FArchive& operator<<( TCHAR* S )
		{Serialize(S,appStrlen(S)+1); return *this;}
	FArchive& operator<<( enum EExprToken E )
		{BYTE B=E; return *this<<B;}
	FArchive& operator<<( enum EPropertyType E )
		{BYTE B=E; return *this<<B;}
	FScriptCompiler& Compiler;
};

// The UnrealScript compiler.
class FScriptCompiler : public FContextSupplier
{
public:
	FString			ContextFormat;
	FFeedbackContext* Warn;
	UClass*			Class;
	UTextBuffer*	ErrorText;
	FScriptWriter	Writer;
	FMemStack*		Mem;
	const TCHAR*	Input;
	INT				InputLen;
	INT				InputPos;
	INT				InputLine;
	INT				PrevPos;				// Before the last GetChar.
	INT				PrevLine;
	INT				StatementsCompiled;
	INT				LinesCompiled;
	UBOOL			GotAffector;			// Whether the expression did something.
	UBOOL			GotIterator;
	INT				Booting;
	INT				Pass;
	INT				NestLevel;
	FNestInfo*		TopNest;
	UStruct*		TopNode;
	FNestInfo		Nest[MAX_NEST_LEVELS];
	INT             OriginalPropertiesSize;
	UBOOL			ShowDep;

	FScriptCompiler( FFeedbackContext* InWarn )
	: Writer( *this )
	, Warn( InWarn )
	{}

	void PostParse( UStruct* Node );

	// FContextSupplier interface.
	FString GetContext();

	INT				CompileScript( UClass* Class, FMemStack* Mem, UBOOL Booting, INT Pass );
	INT				CompileDeclaration( FToken& Token, UBOOL& NeedSemicolon );
	void			CompileCommand( FToken& Token, UBOOL& NeedSemicolon );
	INT				CompileStatement();
	void			CompileStatements();
	INT				CompileExpr( const FPropertyBase RequiredType, const TCHAR* ErrorTag=NULL, FToken* ResultType=NULL, INT MaxPrecedence=MAXINT, FPropertyBase* HintType=NULL );
	UBOOL			CompileFieldExpr( UStruct* Scope, FPropertyBase& RequiredType, FToken Token, FToken& ResultType, UBOOL IsSelf, UBOOL IsConcrete );
	INT				CompileDynamicCast( FToken Token, FToken& ResultType );
	void			CompileAssignment( const TCHAR* Tag );
	void			CompileAffector();
	void			CompileDirective();
	void			CompileSecondPass( UStruct* Node );
	UEnum*			CompileEnum( UStruct* Owner );
	UStruct*		CompileStruct( UStruct* Owner );
	void			CompileConst( UStruct* Owner );

	UBOOL			GetToken( FToken& Token, const FPropertyBase* Hint=NULL, INT NoConsts=0 );
	UBOOL			GetRawToken( FToken& Token );
	void			UngetToken( FToken& Token );
	UBOOL			GetIdentifier( FToken& Token, INT NoConsts=0 );
	UClass*			GetQualifiedClass( const TCHAR* Thing );
	UBOOL			GetSymbol( FToken& Token );
	void			CheckAllow( const TCHAR* Thing, DWORD AllowFlags );
	void			CheckInScope( UObject* Obj );
	UField*			FindField( UStruct* InScope, const TCHAR* InIdentifier, UClass* FieldClass=UField::StaticClass(), const TCHAR* Thing=NULL );
	INT				ConversionCost( const FPropertyBase& Dest, const FPropertyBase& Source );
	void			SkipStatements( int SubCount, const TCHAR* ErrorTag );
	UBOOL			GetVarType( UStruct* Scope, FPropertyBase& VarProperty, DWORD& ObjectFlags, DWORD Disallow, const TCHAR* Thing );
	UProperty*      GetVarNameAndDim( UStruct* Struct, FPropertyBase& VarProperty, DWORD ObjectFlags, UBOOL NoArrays, UBOOL IsFunction, const TCHAR* HardcodedName, const TCHAR* Thing, FName Category, UBOOL Skip );

	const TCHAR*	NestTypeName( ENestType NestType );
	TCHAR			GetChar( UBOOL Literal=0 );
	TCHAR			PeekChar();
	TCHAR			GetLeadingChar();
	void			UngetChar();
	UBOOL			IsEOL( TCHAR c );
	void VARARGS	AddResultText( TCHAR* Fmt, ... );
	UBOOL			GetConstInt( int& Result, const TCHAR* Tag=NULL );
	UBOOL			GetConstFloat( FLOAT& Result, const TCHAR* Tag=NULL );
	const TCHAR*	FunctionNameCpp( UFunction* Function );

	void			PushNest( ENestType NestType, FName ThisName, UStruct* InNode );
	void			PopNest( ENestType NestType, const TCHAR* Descr );
	INT				FindNest( ENestType NestType );

	UBOOL			MatchIdentifier( FName Match );
	UBOOL			PeekIdentifier( FName Match );
	UBOOL			MatchSymbol( const TCHAR* Match );
	UBOOL			PeekSymbol( const TCHAR* Match );

	void			RequireIdentifier( FName Match, const TCHAR* Tag );
	void			RequireSymbol( const TCHAR* Match, const TCHAR* Tag );
	void			RequireSizeOfParm( FToken& TypeToken, const TCHAR* Tag );

	void			InitRetry( FRetryPoint& Retry );
	void			PerformRetry( FRetryPoint& Retry, UBOOL Binary=1, UBOOL Text=1 );
	void			CodeSwitcheroo( FRetryPoint& LowRetry, FRetryPoint& HighRetry );

	void			EmitConstant( FToken& ConstToken );
	void			EmitStackNodeLinkFunction( UFunction* Node, UBOOL ForceFinal, UBOOL Global );
	void			EmitAddressToFixupLater( FNestInfo* Nest, EFixupType Type, FName Name );
	void			EmitAddressToChainLater( FNestInfo* Nest );
	void			EmitChainUpdate( FNestInfo* Nest );
	void			EmitSize( int Size, const TCHAR* Tag );
	void			EmitLet( const FPropertyBase& Type, const TCHAR* Tag );
};
