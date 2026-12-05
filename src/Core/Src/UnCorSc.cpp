/*=============================================================================
	UnCorSc.cpp: the UnrealScript virtual machine. State and label
	changes, the native table, and every native that Core implements
	(variables, flow control, constants, conversions and the operators of
	the built-in types).
=============================================================================*/

#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// The table the interpreter dispatches each code token through.
CORE_API Native GNatives[EX_Max];

// Set by GRegisterNative when two natives ask for the same slot.
CORE_API INT GNativeDuplicate=0;

#define RUNAWAY_LIMIT 10000000
#define RECURSE_LIMIT 250

// Jumps taken and script calls nested since the last reset, to catch
// scripts that loop or recurse forever.
static INT Runaway=0;
static INT Recurse=0;

// Counts a backward jump; logs a critical error past the limit unless the
// command line says -norunaway.
#define CHECK_RUNAWAY \
	if( ++Runaway > RUNAWAY_LIMIT ) \
	{ \
		if( !ParseParam(appCmdLine(),TEXT("norunaway")) ) \
			Stack.Logf( NAME_Critical, TEXT("Runaway loop detected (over %i iterations)"), RUNAWAY_LIMIT ); \
		Runaway = 0; \
	}

// FUNCTION: CORE 0x1012E200
CORE_API void GInitRunaway()
{
	Recurse = Runaway = 0;
}

/*-----------------------------------------------------------------------------
	States and labels.
-----------------------------------------------------------------------------*/

// The name of the state the object is in, or NAME_None outside any state.
// FUNCTION: CORE 0x1012E210
FName UObject::GetStateName()
{
	guard(UObject::GetStateName);
	if( StateFrame && StateFrame->StateNode && StateFrame->StateNode!=GetClass() )
		return StateFrame->StateNode->GetFName();
	return NAME_None;
	unguard;
}

// A script warning or error, reported with the object, the function and
// the code offset where it happened.
// FUNCTION: CORE 0x1012E240
void FFrame::Serialize( const TCHAR* V, EName Event )
{
	guard(FFrame::Serialize);
	if( Event==NAME_Critical || GIsStrict )
	{
		appErrorf( TEXT("%s (%s:%04X) %s"), Object->GetFullName(), Node->GetFullName(), Code - &Node->Script(0), V );
	}
	else
	{
		Object->IncrementWarnings();
		GLog->Logf( NAME_ScriptWarning, TEXT("%s (%s:%04X) %s"), Object->GetFullName(), Node->GetFullName(), Code - &Node->Script(0), V );
	}
	unguard;
}

// Sends the object to a state (NAME_Auto picks its auto state) with no
// label, running EndState in the old state and BeginState in the new one.
// Unknown states and NAME_None leave it in no state.
// FUNCTION: CORE 0x1012E360
EGotoState UObject::GotoState( FName NewState )
{
	guard(UObject::GotoState);
	if( !StateFrame )
		return GOTOSTATE_NotFound;
	if( GetFlags() & RF_DebugScript )
		debugs( 0, TEXT("** [-.--][%d] STATE: %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), *NewState );

	StateFrame->LatentAction = 0;
	UState* StateNode = NULL;
	FName OldStateName = StateFrame->StateNode!=Class ? StateFrame->StateNode->GetFName() : FName(NAME_None);
	if( NewState != NAME_Auto )
	{
		StateNode = FindState( NewState );
	}
	else
	{
		for( TFieldIterator<UState> It(GetClass()); It && !StateNode; ++It )
			if( It->StateFlags & STATE_Auto )
				StateNode = *It;
	}
	if( !StateNode )
	{
		NewState  = NAME_None;
		StateNode = GetClass();
	}
	else if( NewState == NAME_Auto )
	{
		NewState = StateNode->GetFName();
	}

	// Leaving the old state.
	if
	(	OldStateName!=NAME_None
	&&	NewState!=OldStateName
	&&	IsProbing(NAME_EndState)
	&&	!(GetFlags() & RF_InEndState) )
	{
		ClearFlags( RF_StateChanged );
		SetFlags( RF_InEndState );
		eventEndState();
		ClearFlags( RF_InEndState );
		if( GetFlags() & RF_StateChanged )
			return GOTOSTATE_Preempted;
	}

	StateFrame->Node	  = StateNode;
	StateFrame->StateNode = StateNode;
	StateFrame->Code	  = NULL;
	StateFrame->ProbeMask = (StateNode->ProbeMask | GetClass()->ProbeMask) & StateNode->IgnoreMask;

	// Entering the new one.
	if( NewState!=NAME_None && NewState!=OldStateName && IsProbing(NAME_BeginState) )
	{
		ClearFlags( RF_StateChanged );
		eventBeginState();
		if( GetFlags() & RF_StateChanged )
			return GOTOSTATE_Preempted;
	}
	if( NewState != NAME_None )
	{
		SetFlags( RF_StateChanged );
		return GOTOSTATE_Success;
	}
	else return GOTOSTATE_NotFound;
	unguard;
}

// Moves the state code to a label of the current state or of a state it
// extends. Returns whether the label was found; if not, state code stops.
// FUNCTION: CORE 0x1012E5D0
UBOOL UObject::GotoLabel( FName FindLabel )
{
	guard(UObject::GotoLabel);
	if( GetFlags() & RF_DebugScript )
		debugs( 0, TEXT("** [-.--][%d] LABEL: %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), *FindLabel );
	if( StateFrame )
	{
		StateFrame->LatentAction = 0;
		if( FindLabel != NAME_None )
		{
			for( UState* SourceState=StateFrame->StateNode; SourceState; SourceState=SourceState->GetSuperState() )
			{
				if( SourceState->LabelTableOffset != MAXWORD )
				{
					for( FLabelEntry* Label=(FLabelEntry*)&SourceState->Script(SourceState->LabelTableOffset); Label->Name!=NAME_None; Label++ )
					{
						if( Label->Name==FindLabel )
						{
							StateFrame->Node = SourceState;
							StateFrame->Code = &SourceState->Script(Label->iCode);
							return 1;
						}
					}
				}
			}
		}
		StateFrame->Code = NULL;
	}
	return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Object flags.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012E700
void UObject::execSetFlags( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(NewFlags);
	P_FINISH;
	SetFlags( NewFlags );
}
IMPLEMENT_FUNCTION( UObject, 550, execSetFlags );

// FUNCTION: CORE 0x1012E7B0
void UObject::execClearFlags( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(OldFlags);
	P_FINISH;
	ClearFlags( OldFlags );
}
IMPLEMENT_FUNCTION( UObject, 551, execClearFlags );

/*-----------------------------------------------------------------------------
	Variables.
-----------------------------------------------------------------------------*/

// What every slot of GNatives runs until a native claims it.
// FUNCTION: CORE 0x1012E860
void UObject::execUndefined( FFrame& Stack, RESULT_DECL )
{
	Stack.Logf( NAME_Critical, TEXT("Unknown code token %02X"), Stack.Code[-1] );
}

// FUNCTION: CORE 0x1012E890
void UObject::execLocalVariable( FFrame& Stack, RESULT_DECL )
{
	GProperty = (UProperty*)Stack.ReadObject();
	GPropAddr = Stack.Locals + GProperty->Offset;
	if( Result )
		GProperty->CopyCompleteValue( Result, GPropAddr );
}
IMPLEMENT_FUNCTION( UObject, EX_LocalVariable, execLocalVariable );

// FUNCTION: CORE 0x1012E930
void UObject::execInstanceVariable( FFrame& Stack, RESULT_DECL )
{
	GProperty = (UProperty*)Stack.ReadObject();
	GPropAddr = (BYTE*)this + GProperty->Offset;
	if( Result )
		GProperty->CopyCompleteValue( Result, GPropAddr );
}
IMPLEMENT_FUNCTION( UObject, EX_InstanceVariable, execInstanceVariable );

// FUNCTION: CORE 0x1012E9D0
void UObject::execDefaultVariable( FFrame& Stack, RESULT_DECL )
{
	GProperty = (UProperty*)Stack.ReadObject();
	GPropAddr = &GetClass()->Defaults(GProperty->Offset);
	if( Result )
		GProperty->CopyCompleteValue( Result, GPropAddr );
}
IMPLEMENT_FUNCTION( UObject, EX_DefaultVariable, execDefaultVariable );

// Runs the next expression on a class's default object. A None class
// skips the expression, which is preceded by its size and length.
// FUNCTION: CORE 0x1012EA80
void UObject::execClassContext( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execClassContext);
	UClass* ClassContext=NULL;
	Stack.Step( Stack.Object, &ClassContext );
	if( ClassContext )
	{
		Stack.Code += 3;
		Stack.Step( ClassContext->GetDefaultObject(), Result );
	}
	else
	{
		Stack.Logf( TEXT("Accessed null class context") );
		INT wSkip = Stack.ReadWord();
		BYTE bSize = *Stack.Code++;
		Stack.Code += wSkip;
		GPropAddr = NULL;
		GProperty = NULL;
		if( Result )
			appMemzero( Result, bSize );
	}
	unguardexec;
}
IMPLEMENT_FUNCTION( UObject, EX_ClassContext, execClassContext );

// An element of a static array; out-of-range indices are clamped.
// FUNCTION: CORE 0x1012EC60
void UObject::execArrayElement( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execArrayElement);
	INT Index=0;
	Stack.Step( Stack.Object, &Index );
	GProperty = NULL;
	Stack.Step( this, NULL );
	if( GProperty && GPropAddr )
	{
		if( Index>=GProperty->ArrayDim || Index<0 )
		{
			Stack.Logf( TEXT("Accessed array out of bounds (%i/%i)"), Index, GProperty->ArrayDim );
			Index = Clamp( Index, 0, GProperty->ArrayDim - 1 );
		}
		GPropAddr += Index * GProperty->ElementSize;
		guard(ArrayElementCopySingleValue);
		if( Result )
			GProperty->CopySingleValue( Result, GPropAddr );
		unguard;
	}
	unguardexec;
}
IMPLEMENT_FUNCTION( UObject, EX_ArrayElement, execArrayElement );

// Dynamic array elements are not supported by this build: the array is
// never found, so the checks below always fail.
// FUNCTION: CORE 0x1012EE60
void UObject::execDynArrayElement( FFrame& Stack, RESULT_DECL )
{
	INT Index=0;
	Stack.Step( Stack.Object, &Index );
	Stack.Step( this, NULL );
	FArray* Array=NULL;
#line 377
	check(GProperty);
#line 378
	check(GProperty->IsA(UArrayProperty::StaticClass()));
#line 379
	check(Array);
#line 380
	check(Array->Num()!=0);
	if( Index>=Array->Num() || Index<0 )
		Stack.Logf( TEXT("Accessed array out of bounds (%i/%i)"), Index, GProperty->ArrayDim );
}
IMPLEMENT_FUNCTION( UObject, EX_DynArrayElement, execDynArrayElement );

// A bool variable: the token before the property reads its address.
// FUNCTION: CORE 0x1012EFD0
void UObject::execBoolVariable( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	UBoolProperty* Property = *(UBoolProperty**)Stack.Code;
	(this->*GNatives[B])( Stack, NULL );
	GProperty = Property;
	if( Result )
		*(BITFIELD*)Result = (GPropAddr && (*(BITFIELD*)GPropAddr & ((UBoolProperty*)GProperty)->BitMask)) ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_BoolVariable, execBoolVariable );

// A member of a struct value: the struct is evaluated into a scratch
// buffer and the member copied out of it.
// FUNCTION: CORE 0x1012F0A0
void UObject::execStructMember( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execStructMember);
	UProperty* Property = (UProperty*)Stack.ReadObject();
	UStruct* Struct = CastChecked<UStruct>(Property->GetOuter());
	BYTE* Buffer = (BYTE*)appAlloca(Struct->PropertiesSize);
	appMemzero( Buffer, Struct->PropertiesSize );
	GPropAddr = NULL;
	Stack.Step( this, Buffer );
	GProperty = Property;
	if( GPropAddr )
		GPropAddr += Property->Offset;
	guard(StructMemberCopyComplete);
	if( Result )
		Property->CopyCompleteValue( Result, Buffer+Property->Offset );
	unguard;
	guard(StructMemberDestroyValue);
	for( UProperty* P=Struct->ConstructorLink; P; P=P->ConstructorLinkNext )
		P->DestroyValue( Buffer + P->Offset );
	unguard;
	unguardexec;
}
IMPLEMENT_FUNCTION( UObject, EX_StructMember, execStructMember );

/*-----------------------------------------------------------------------------
	Flow control.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012F330
void UObject::execNothing( FFrame& Stack, RESULT_DECL )
{
}
IMPLEMENT_FUNCTION( UObject, EX_Nothing, execNothing );

// FUNCTION: CORE 0x1012F3A0
void UObject::execNativeParm( FFrame& Stack, RESULT_DECL )
{
	UProperty* Property = (UProperty*)Stack.ReadObject();
	if( Result )
	{
		GPropAddr = Stack.Locals + Property->Offset;
		Property->CopyCompleteValue( Result, Stack.Locals + Property->Offset );
	}
}
IMPLEMENT_FUNCTION( UObject, EX_NativeParm, execNativeParm );

// Marks an optional parameter that was left out: the caller reads the
// token again.
// FUNCTION: CORE 0x1012F440
void UObject::execEndFunctionParms( FFrame& Stack, RESULT_DECL )
{
	Stack.Code--;
}
IMPLEMENT_FUNCTION( UObject, EX_EndFunctionParms, execEndFunctionParms );

// FUNCTION: CORE 0x1012F4B0
void UObject::execStop( FFrame& Stack, RESULT_DECL )
{
	Stack.Code = NULL;
}
IMPLEMENT_FUNCTION( UObject, EX_Stop, execStop );

// A switch: compares the value with each case in turn (bytes for most
// types, a case-insensitive compare for strings) and stops at the first
// match or the default.
// FUNCTION: CORE 0x1012F520
void UObject::execSwitch( FFrame& Stack, RESULT_DECL )
{
	BYTE bSize = *Stack.Code++;
	BYTE SwitchBuffer[1024], Buffer[1024];
	appMemzero( Buffer,       sizeof(FString) );
	appMemzero( SwitchBuffer, sizeof(FString) );
	Stack.Step( Stack.Object, SwitchBuffer );
	for( ; ; )
	{
		Stack.Code++;
		INT wNext = Stack.ReadWord();
		if( wNext == MAXWORD )
			break;
		Stack.Step( Stack.Object, Buffer );
		if( bSize ? (appMemcmp(SwitchBuffer,Buffer,bSize)==0) : (*(FString*)SwitchBuffer==*(FString*)Buffer) )
			break;
		Stack.Code = &Stack.Node->Script(wNext);
	}
	if( !bSize )
	{
		(*(FString*)SwitchBuffer).~FString();
		(*(FString*)Buffer      ).~FString();
	}
}
IMPLEMENT_FUNCTION( UObject, EX_Switch, execSwitch );

// Reached by falling through: skips the case value.
// FUNCTION: CORE 0x1012F6F0
void UObject::execCase( FFrame& Stack, RESULT_DECL )
{
	INT wNext = Stack.ReadWord();
	if( wNext != MAXWORD )
	{
		BYTE Buffer[1024];
		appMemzero( Buffer, sizeof(FString) );
		Stack.Step( Stack.Object, Buffer );
	}
}
IMPLEMENT_FUNCTION( UObject, EX_Case, execCase );

// FUNCTION: CORE 0x1012F7C0
void UObject::execJump( FFrame& Stack, RESULT_DECL )
{
	CHECK_RUNAWAY;
	INT Offset = Stack.ReadWord();
	Stack.Code = &Stack.Node->Script(Offset);
}
IMPLEMENT_FUNCTION( UObject, EX_Jump, execJump );

// FUNCTION: CORE 0x1012F890
void UObject::execJumpIfNot( FFrame& Stack, RESULT_DECL )
{
	CHECK_RUNAWAY;
	INT wOffset = Stack.ReadWord();
	UBOOL Value=0;
	Stack.Step( Stack.Object, &Value );
	if( !Value )
		Stack.Code = &Stack.Node->Script( wOffset );
}
IMPLEMENT_FUNCTION( UObject, EX_JumpIfNot, execJumpIfNot );

// FUNCTION: CORE 0x1012F990
void UObject::execAssert( FFrame& Stack, RESULT_DECL )
{
	INT wLine = Stack.ReadWord();
	DWORD Value=0;
	Stack.Step( Stack.Object, &Value );
	if( !Value )
		Stack.Logf( NAME_Critical, TEXT("Assertion failed, line %i"), wLine );
}
IMPLEMENT_FUNCTION( UObject, EX_Assert, execAssert );

// FUNCTION: CORE 0x1012FA50
void UObject::execGotoLabel( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(N);
	if( !GotoLabel( N ) )
		Stack.Logf( TEXT("GotoLabel (%s): Label not found"), N );
}
IMPLEMENT_FUNCTION( UObject, EX_GotoLabel, execGotoLabel );

/*-----------------------------------------------------------------------------
	Assignment.
-----------------------------------------------------------------------------*/

// Assigns the value of an expression to a variable. Assigning through None
// writes into a scratch buffer instead.
// FUNCTION: CORE 0x1012FB10
void UObject::execLet( FFrame& Stack, RESULT_DECL )
{
	GPropAddr = NULL;
	Stack.Step( Stack.Object, NULL );
	if( !GPropAddr )
	{
		Stack.Logf( NAME_ScriptWarning, TEXT("Attempt to assigned variable through None") );
		static BYTE Crud[1024];
		GPropAddr = Crud;
		appMemzero( GPropAddr, sizeof(FString) );
	}
	Stack.Step( Stack.Object, GPropAddr );
}
IMPLEMENT_FUNCTION( UObject, EX_Let, execLet );

// Assigns to a bool variable, which is a bit in a DWORD.
// FUNCTION: CORE 0x1012FC00
void UObject::execLetBool( FFrame& Stack, RESULT_DECL )
{
	GPropAddr = NULL;
	GProperty = NULL;
	Stack.Step( Stack.Object, NULL );
	BITFIELD*      BoolAddr     = (BITFIELD*)GPropAddr;
	UBoolProperty* BoolProperty = (UBoolProperty*)GProperty;
	BITFIELD Value=0;
	Stack.Step( Stack.Object, &Value );
	if( BoolAddr )
	{
#line 656
		check(BoolProperty->IsA(UBoolProperty::StaticClass()));
		if( Value ) *BoolAddr |=  BoolProperty->BitMask;
		else        *BoolAddr &= ~BoolProperty->BitMask;
	}
}
IMPLEMENT_FUNCTION( UObject, EX_LetBool, execLetBool );

/*-----------------------------------------------------------------------------
	Context.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012FD30
void UObject::execSelf( FFrame& Stack, RESULT_DECL )
{
	*(UObject**)Result = this;
}
IMPLEMENT_FUNCTION( UObject, EX_Self, execSelf );

// Runs the next expression on another object. A None object skips it.
// FUNCTION: CORE 0x1012FDA0
void UObject::execContext( FFrame& Stack, RESULT_DECL )
{
	UObject* NewContext=NULL;
	Stack.Step( this, &NewContext );
	if( NewContext )
	{
		Stack.Code += 3;
		Stack.Step( NewContext, Result );
	}
	else
	{
		Stack.Logf( TEXT("Accessed None") );
		INT wSkip = Stack.ReadWord();
		BYTE bSize = *Stack.Code++;
		Stack.Code += wSkip;
		GPropAddr = NULL;
		GProperty = NULL;
		if( Result )
			appMemzero( Result, bSize );
	}
}
IMPLEMENT_FUNCTION( UObject, EX_Context, execContext );

/*-----------------------------------------------------------------------------
	Function calls.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1012FEB0
void UObject::execVirtualFunction( FFrame& Stack, RESULT_DECL )
{
	CallFunction( Stack, Result, FindFunctionChecked(Stack.ReadName()) );
}
IMPLEMENT_FUNCTION( UObject, EX_VirtualFunction, execVirtualFunction );

// FUNCTION: CORE 0x1012FF50
void UObject::execFinalFunction( FFrame& Stack, RESULT_DECL )
{
	CallFunction( Stack, Result, (UFunction*)Stack.ReadObject() );
}
IMPLEMENT_FUNCTION( UObject, EX_FinalFunction, execFinalFunction );

// Calls the version of a function outside any state.
// FUNCTION: CORE 0x1012FFD0
void UObject::execGlobalFunction( FFrame& Stack, RESULT_DECL )
{
	CallFunction( Stack, Result, FindFunctionChecked(Stack.ReadName(),1) );
}
IMPLEMENT_FUNCTION( UObject, EX_GlobalFunction, execGlobalFunction );

/*-----------------------------------------------------------------------------
	Struct comparison.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10130070
void UObject::execStructCmpEq( FFrame& Stack, RESULT_DECL )
{
	UStruct* Struct  = (UStruct*)Stack.ReadObject();
	BYTE*    Buffer1 = (BYTE*)appAlloca(Struct->PropertiesSize);
	BYTE*    Buffer2 = (BYTE*)appAlloca(Struct->PropertiesSize);
	appMemzero( Buffer1, Struct->PropertiesSize );
	appMemzero( Buffer2, Struct->PropertiesSize );
	Stack.Step( this, Buffer1 );
	Stack.Step( this, Buffer2 );
	*(DWORD*)Result = Struct->StructCompare( Buffer1, Buffer2 );
}
IMPLEMENT_FUNCTION( UObject, EX_StructCmpEq, execStructCmpEq );

// FUNCTION: CORE 0x10130270
void UObject::execStructCmpNe( FFrame& Stack, RESULT_DECL )
{
	UStruct* Struct  = (UStruct*)Stack.ReadObject();
	BYTE*    Buffer1 = (BYTE*)appAlloca(Struct->PropertiesSize);
	BYTE*    Buffer2 = (BYTE*)appAlloca(Struct->PropertiesSize);
	appMemzero( Buffer1, Struct->PropertiesSize );
	appMemzero( Buffer2, Struct->PropertiesSize );
	Stack.Step( this, Buffer1 );
	Stack.Step( this, Buffer2 );
	*(DWORD*)Result = !Struct->StructCompare( Buffer1, Buffer2 );
}
IMPLEMENT_FUNCTION( UObject, EX_StructCmpNe, execStructCmpNe );

/*-----------------------------------------------------------------------------
	Constants.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10130460
void UObject::execIntConst( FFrame& Stack, RESULT_DECL )
{
	*(INT*)Result = Stack.ReadInt();
}
IMPLEMENT_FUNCTION( UObject, EX_IntConst, execIntConst );

// FUNCTION: CORE 0x101304E0
void UObject::execFloatConst( FFrame& Stack, RESULT_DECL )
{
	*(FLOAT*)Result = Stack.ReadFloat();
}
IMPLEMENT_FUNCTION( UObject, EX_FloatConst, execFloatConst );

// An ANSI string stored in the code, ended by a zero.
// FUNCTION: CORE 0x10130560
void UObject::execStringConst( FFrame& Stack, RESULT_DECL )
{
	*(FString*)Result = appFromAnsi((ANSICHAR*)Stack.Code);
	while( *Stack.Code )
		Stack.Code++;
	Stack.Code++;
}
IMPLEMENT_FUNCTION( UObject, EX_StringConst, execStringConst );

// A UNICODE string stored in the code, ended by a zero word.
// FUNCTION: CORE 0x10130660
void UObject::execUnicodeStringConst( FFrame& Stack, RESULT_DECL )
{
	*(FString*)Result = appFromUnicode((UNICHAR*)Stack.Code);
	while( *(_WORD*)Stack.Code )
		Stack.Code += sizeof(_WORD);
	Stack.Code += sizeof(_WORD);
}
IMPLEMENT_FUNCTION( UObject, EX_UnicodeStringConst, execUnicodeStringConst );

// FUNCTION: CORE 0x10130770
void UObject::execObjectConst( FFrame& Stack, RESULT_DECL )
{
	*(UObject**)Result = (UObject*)Stack.ReadObject();
}
IMPLEMENT_FUNCTION( UObject, EX_ObjectConst, execObjectConst );

// FUNCTION: CORE 0x101307F0
void UObject::execNameConst( FFrame& Stack, RESULT_DECL )
{
	*(FName*)Result = Stack.ReadName();
}
IMPLEMENT_FUNCTION( UObject, EX_NameConst, execNameConst );

// FUNCTION: CORE 0x10130870
void UObject::execByteConst( FFrame& Stack, RESULT_DECL )
{
	*(BYTE*)Result = *Stack.Code++;
}
IMPLEMENT_FUNCTION( UObject, EX_ByteConst, execByteConst );

// FUNCTION: CORE 0x101308F0
void UObject::execIntZero( FFrame& Stack, RESULT_DECL )
{
	*(INT*)Result = 0;
}
IMPLEMENT_FUNCTION( UObject, EX_IntZero, execIntZero );

// FUNCTION: CORE 0x10130960
void UObject::execIntOne( FFrame& Stack, RESULT_DECL )
{
	*(INT*)Result = 1;
}
IMPLEMENT_FUNCTION( UObject, EX_IntOne, execIntOne );

// FUNCTION: CORE 0x101309D0
void UObject::execTrue( FFrame& Stack, RESULT_DECL )
{
	*(INT*)Result = 1;
}
IMPLEMENT_FUNCTION( UObject, EX_True, execTrue );

// FUNCTION: CORE 0x10130A40
void UObject::execFalse( FFrame& Stack, RESULT_DECL )
{
	*(DWORD*)Result = 0;
}
IMPLEMENT_FUNCTION( UObject, EX_False, execFalse );

// FUNCTION: CORE 0x10130AB0
void UObject::execNoObject( FFrame& Stack, RESULT_DECL )
{
	*(UObject**)Result = NULL;
}
IMPLEMENT_FUNCTION( UObject, EX_NoObject, execNoObject );

// FUNCTION: CORE 0x10130B20
void UObject::execIntConstByte( FFrame& Stack, RESULT_DECL )
{
	*(INT*)Result = *Stack.Code++;
}
IMPLEMENT_FUNCTION( UObject, EX_IntConstByte, execIntConstByte );

/*-----------------------------------------------------------------------------
	Casts.
-----------------------------------------------------------------------------*/

// An object cast: None unless the object is of the class.
// FUNCTION: CORE 0x10130BA0
void UObject::execDynamicCast( FFrame& Stack, RESULT_DECL )
{
	UClass* Class = (UClass*)Stack.ReadObject();
	UObject* Castee = NULL;
	Stack.Step( Stack.Object, &Castee );
	*(UObject**)Result = (Castee && Castee->IsA(Class)) ? Castee : NULL;
}
IMPLEMENT_FUNCTION( UObject, EX_DynamicCast, execDynamicCast );

// A class cast: None unless the class is a child of the meta class.
// FUNCTION: CORE 0x10130C70
void UObject::execMetaCast( FFrame& Stack, RESULT_DECL )
{
	UClass* MetaClass = (UClass*)Stack.ReadObject();
	UObject* Castee = NULL;
	Stack.Step( Stack.Object, &Castee );
	*(UObject**)Result = (Castee && Castee->IsA(UClass::StaticClass()) && ((UClass*)Castee)->IsChildOf(MetaClass)) ? Castee : NULL;
}
IMPLEMENT_FUNCTION( UObject, EX_MetaCast, execMetaCast );

/*-----------------------------------------------------------------------------
	Conversions.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10130D50
void UObject::execByteToInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE(B);
	*(INT*)Result = B;
}
IMPLEMENT_FUNCTION( UObject, EX_ByteToInt, execByteToInt );

// FUNCTION: CORE 0x10130DF0
void UObject::execByteToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE(B);
	*(DWORD*)Result = B ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_ByteToBool, execByteToBool );

// FUNCTION: CORE 0x10130E90
void UObject::execByteToFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE(B);
	*(FLOAT*)Result = B;
}
IMPLEMENT_FUNCTION( UObject, EX_ByteToFloat, execByteToFloat );

// FUNCTION: CORE 0x10130F40
void UObject::execByteToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE(B);
	*(FString*)Result = FString::Printf(TEXT("%i"),B);
}
IMPLEMENT_FUNCTION( UObject, EX_ByteToString, execByteToString );

// FUNCTION: CORE 0x101310F0
void UObject::execIntToByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(I);
	*(BYTE*)Result = I;
}
IMPLEMENT_FUNCTION( UObject, EX_IntToByte, execIntToByte );

// FUNCTION: CORE 0x10131190
void UObject::execIntToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(I);
	*(INT*)Result = I ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_IntToBool, execIntToBool );

// FUNCTION: CORE 0x10131230
void UObject::execIntToFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(I);
	*(FLOAT*)Result = I;
}
IMPLEMENT_FUNCTION( UObject, EX_IntToFloat, execIntToFloat );

// FUNCTION: CORE 0x101312D0
void UObject::execIntToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(I);
	*(FString*)Result = FString::Printf(TEXT("%i"),I);
}
IMPLEMENT_FUNCTION( UObject, EX_IntToString, execIntToString );

// FUNCTION: CORE 0x10131480
void UObject::execBoolToByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(B);
	*(BYTE*)Result = B & 1;
}
IMPLEMENT_FUNCTION( UObject, EX_BoolToByte, execBoolToByte );

// FUNCTION: CORE 0x10131520
void UObject::execBoolToInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(B);
	*(INT*)Result = B & 1;
}
IMPLEMENT_FUNCTION( UObject, EX_BoolToInt, execBoolToInt );

// FUNCTION: CORE 0x101315C0
void UObject::execBoolToFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(B);
	*(FLOAT*)Result = (INT)(B & 1);
}
IMPLEMENT_FUNCTION( UObject, EX_BoolToFloat, execBoolToFloat );

// FUNCTION: CORE 0x10131670
void UObject::execBoolToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(B);
	*(FString*)Result = B ? GTrue : GFalse;
}
IMPLEMENT_FUNCTION( UObject, EX_BoolToString, execBoolToString );

// FUNCTION: CORE 0x10131770
void UObject::execFloatToByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(F);
	*(BYTE*)Result = (BYTE)F;
}
IMPLEMENT_FUNCTION( UObject, EX_FloatToByte, execFloatToByte );

// FUNCTION: CORE 0x10131810
void UObject::execFloatToInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(F);
	*(INT*)Result = (INT)F;
}
IMPLEMENT_FUNCTION( UObject, EX_FloatToInt, execFloatToInt );

// FUNCTION: CORE 0x101318B0
void UObject::execFloatToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(F);
	*(DWORD*)Result = F!=0.0 ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_FloatToBool, execFloatToBool );

// FUNCTION: CORE 0x10131970
void UObject::execFloatToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(F);
	*(FString*)Result = FString::Printf(TEXT("%0.2f"),F);
}
IMPLEMENT_FUNCTION( UObject, EX_FloatToString, execFloatToString );

// FUNCTION: CORE 0x10131B20
void UObject::execObjectToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UObject,Obj);
	*(DWORD*)Result = Obj!=NULL;
}
IMPLEMENT_FUNCTION( UObject, EX_ObjectToBool, execObjectToBool );

// FUNCTION: CORE 0x10131BC0
void UObject::execObjectToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UObject,Obj);
	*(FString*)Result = Obj ? Obj->GetPathName() : TEXT("None");
}
IMPLEMENT_FUNCTION( UObject, EX_ObjectToString, execObjectToString );

// FUNCTION: CORE 0x10131CC0
void UObject::execNameToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(N);
	*(DWORD*)Result = N!=NAME_None ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_NameToBool, execNameToBool );

// FUNCTION: CORE 0x10131D60
void UObject::execNameToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(N);
	*(FString*)Result = *N;
}
IMPLEMENT_FUNCTION( UObject, EX_NameToString, execNameToString );

// FUNCTION: CORE 0x10131E60
void UObject::execStringToByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	*(BYTE*)Result = appAtoi( *Str );
}
IMPLEMENT_FUNCTION( UObject, EX_StringToByte, execStringToByte );

// FUNCTION: CORE 0x10131FD0
void UObject::execStringToInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	*(INT*)Result = appAtoi( *Str );
}
IMPLEMENT_FUNCTION( UObject, EX_StringToInt, execStringToInt );

// "True" and "False" in English or in the language in use, else a number.
// FUNCTION: CORE 0x10132140
void UObject::execStringToBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	if( appStricmp(*Str,TEXT("True"))==0 || appStricmp(*Str,GTrue)==0 )
		*(INT*)Result = 1;
	else if( appStricmp(*Str,TEXT("False"))==0 || appStricmp(*Str,GFalse)==0 )
		*(INT*)Result = 0;
	else
		*(INT*)Result = appAtoi(*Str) ? 1 : 0;
}
IMPLEMENT_FUNCTION( UObject, EX_StringToBool, execStringToBool );

// FUNCTION: CORE 0x10132360
void UObject::execStringToFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	*(FLOAT*)Result = appAtof( *Str );
}
IMPLEMENT_FUNCTION( UObject, EX_StringToFloat, execStringToFloat );

/*-----------------------------------------------------------------------------
	Bool operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101324D0
void UObject::execNot_PreBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_FINISH;
	*(DWORD*)Result = !A;
}
IMPLEMENT_FUNCTION( UObject, 129, execNot_PreBool );

// FUNCTION: CORE 0x10132580
void UObject::execEqualEqual_BoolBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_GET_UBOOL(B);
	P_FINISH;
	*(DWORD*)Result = ((!A) == (!B));
}
IMPLEMENT_FUNCTION( UObject, 242, execEqualEqual_BoolBool );

// FUNCTION: CORE 0x10132660
void UObject::execNotEqual_BoolBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_GET_UBOOL(B);
	P_FINISH;
	*(DWORD*)Result = ((!A) != (!B));
}
IMPLEMENT_FUNCTION( UObject, 243, execNotEqual_BoolBool );

// The right side is only evaluated when needed; otherwise it is skipped.
// FUNCTION: CORE 0x10132740
void UObject::execAndAnd_BoolBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_GET_SKIP_OFFSET(W);
	if( A )
	{
		P_GET_UBOOL(B);
		*(DWORD*)Result = A && B;
		P_FINISH;
	}
	else
	{
		*(DWORD*)Result = 0;
		Stack.Code += W;
	}
}
IMPLEMENT_FUNCTION( UObject, 130, execAndAnd_BoolBool );

// FUNCTION: CORE 0x10132840
void UObject::execXorXor_BoolBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_GET_UBOOL(B);
	P_FINISH;
	*(DWORD*)Result = !A ^ !B;
}
IMPLEMENT_FUNCTION( UObject, 131, execXorXor_BoolBool );

// FUNCTION: CORE 0x10132920
void UObject::execOrOr_BoolBool( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL(A);
	P_GET_SKIP_OFFSET(W);
	if( !A )
	{
		P_GET_UBOOL(B);
		*(DWORD*)Result = A || B;
		P_FINISH;
	}
	else
	{
		*(DWORD*)Result = 1;
		Stack.Code += W;
	}
}
IMPLEMENT_FUNCTION( UObject, 132, execOrOr_BoolBool );

/*-----------------------------------------------------------------------------
	Byte operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10132A20
void UObject::execMultiplyEqual_ByteByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_GET_BYTE(B);
	P_FINISH;
	*(BYTE*)Result = (*A *= B);
}
IMPLEMENT_FUNCTION( UObject, 133, execMultiplyEqual_ByteByte );

// FUNCTION: CORE 0x10132B00
void UObject::execDivideEqual_ByteByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_GET_BYTE(B);
	P_FINISH;
	*(BYTE*)Result = B ? (*A /= B) : 0;
}
IMPLEMENT_FUNCTION( UObject, 134, execDivideEqual_ByteByte );

// FUNCTION: CORE 0x10132C00
void UObject::execAddEqual_ByteByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_GET_BYTE(B);
	P_FINISH;
	*(BYTE*)Result = (*A += B);
}
IMPLEMENT_FUNCTION( UObject, 135, execAddEqual_ByteByte );

// FUNCTION: CORE 0x10132CE0
void UObject::execSubtractEqual_ByteByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_GET_BYTE(B);
	P_FINISH;
	*(BYTE*)Result = (*A -= B);
}
IMPLEMENT_FUNCTION( UObject, 136, execSubtractEqual_ByteByte );

// FUNCTION: CORE 0x10132DC0
void UObject::execAddAdd_PreByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_FINISH;
	*(BYTE*)Result = ++(*A);
}
IMPLEMENT_FUNCTION( UObject, 137, execAddAdd_PreByte );

// FUNCTION: CORE 0x10132E80
void UObject::execSubtractSubtract_PreByte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_FINISH;
	*(BYTE*)Result = --(*A);
}
IMPLEMENT_FUNCTION( UObject, 138, execSubtractSubtract_PreByte );

// FUNCTION: CORE 0x10132F40
void UObject::execAddAdd_Byte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_FINISH;
	*(BYTE*)Result = (*A)++;
}
IMPLEMENT_FUNCTION( UObject, 139, execAddAdd_Byte );

// FUNCTION: CORE 0x10133000
void UObject::execSubtractSubtract_Byte( FFrame& Stack, RESULT_DECL )
{
	P_GET_BYTE_REF(A);
	P_FINISH;
	*(BYTE*)Result = (*A)--;
}
IMPLEMENT_FUNCTION( UObject, 140, execSubtractSubtract_Byte );

/*-----------------------------------------------------------------------------
	Int operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101330C0
void UObject::execComplement_PreInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_FINISH;
	*(INT*)Result = ~A;
}
IMPLEMENT_FUNCTION( UObject, 141, execComplement_PreInt );

// An unsigned shift right.
// FUNCTION: CORE 0x10133170
void UObject::execGreaterGreaterGreater_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = ((DWORD)A) >> B;
}
IMPLEMENT_FUNCTION( UObject, 196, execGreaterGreaterGreater_IntInt );

// FUNCTION: CORE 0x10133240
void UObject::execSubtract_PreInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_FINISH;
	*(INT*)Result = -A;
}
IMPLEMENT_FUNCTION( UObject, 143, execSubtract_PreInt );

// FUNCTION: CORE 0x101332F0
void UObject::execMultiply_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A * B;
}
IMPLEMENT_FUNCTION( UObject, 144, execMultiply_IntInt );

// Dividing by zero is a script warning and gives zero.
// FUNCTION: CORE 0x101333C0
void UObject::execDivide_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = B ? A / B : 0;
}
IMPLEMENT_FUNCTION( UObject, 145, execDivide_IntInt );

// FUNCTION: CORE 0x101334A0
void UObject::execAdd_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A + B;
}
IMPLEMENT_FUNCTION( UObject, 146, execAdd_IntInt );

// FUNCTION: CORE 0x10133570
void UObject::execSubtract_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A - B;
}
IMPLEMENT_FUNCTION( UObject, 147, execSubtract_IntInt );

// FUNCTION: CORE 0x10133640
void UObject::execLessLess_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A << B;
}
IMPLEMENT_FUNCTION( UObject, 148, execLessLess_IntInt );

// FUNCTION: CORE 0x10133710
void UObject::execGreaterGreater_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A >> B;
}
IMPLEMENT_FUNCTION( UObject, 149, execGreaterGreater_IntInt );

// FUNCTION: CORE 0x101337E0
void UObject::execLess_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A < B;
}
IMPLEMENT_FUNCTION( UObject, 150, execLess_IntInt );

// FUNCTION: CORE 0x101338B0
void UObject::execGreater_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A > B;
}
IMPLEMENT_FUNCTION( UObject, 151, execGreater_IntInt );

// FUNCTION: CORE 0x10133980
void UObject::execLessEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A <= B;
}
IMPLEMENT_FUNCTION( UObject, 152, execLessEqual_IntInt );

// FUNCTION: CORE 0x10133A50
void UObject::execGreaterEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A >= B;
}
IMPLEMENT_FUNCTION( UObject, 153, execGreaterEqual_IntInt );

// FUNCTION: CORE 0x10133B20
void UObject::execEqualEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A == B;
}
IMPLEMENT_FUNCTION( UObject, 154, execEqualEqual_IntInt );

// FUNCTION: CORE 0x10133BF0
void UObject::execNotEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(DWORD*)Result = A != B;
}
IMPLEMENT_FUNCTION( UObject, 155, execNotEqual_IntInt );

// FUNCTION: CORE 0x10133CC0
void UObject::execAnd_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A & B;
}
IMPLEMENT_FUNCTION( UObject, 156, execAnd_IntInt );

// FUNCTION: CORE 0x10133D90
void UObject::execXor_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A ^ B;
}
IMPLEMENT_FUNCTION( UObject, 157, execXor_IntInt );

// FUNCTION: CORE 0x10133E60
void UObject::execOr_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = A | B;
}
IMPLEMENT_FUNCTION( UObject, 158, execOr_IntInt );

// FUNCTION: CORE 0x10133F30
void UObject::execMultiplyEqual_IntFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(INT*)Result = *A = (INT)(*A * B);
}
IMPLEMENT_FUNCTION( UObject, 159, execMultiplyEqual_IntFloat );

// FUNCTION: CORE 0x10134020
void UObject::execDivideEqual_IntFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(INT*)Result = *A = (INT)(B ? *A / B : 0);
}
IMPLEMENT_FUNCTION( UObject, 160, execDivideEqual_IntFloat );

// FUNCTION: CORE 0x10134130
void UObject::execAddEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = (*A += B);
}
IMPLEMENT_FUNCTION( UObject, 161, execAddEqual_IntInt );

// FUNCTION: CORE 0x10134220
void UObject::execSubtractEqual_IntInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = (*A -= B);
}
IMPLEMENT_FUNCTION( UObject, 162, execSubtractEqual_IntInt );

// FUNCTION: CORE 0x10134310
void UObject::execAddAdd_PreInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_FINISH;
	*(INT*)Result = ++(*A);
}
IMPLEMENT_FUNCTION( UObject, 163, execAddAdd_PreInt );

// FUNCTION: CORE 0x101343D0
void UObject::execSubtractSubtract_PreInt( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_FINISH;
	*(INT*)Result = --(*A);
}
IMPLEMENT_FUNCTION( UObject, 164, execSubtractSubtract_PreInt );

// FUNCTION: CORE 0x10134490
void UObject::execAddAdd_Int( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_FINISH;
	*(INT*)Result = (*A)++;
}
IMPLEMENT_FUNCTION( UObject, 165, execAddAdd_Int );

// FUNCTION: CORE 0x10134550
void UObject::execSubtractSubtract_Int( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT_REF(A);
	P_FINISH;
	*(INT*)Result = (*A)--;
}
IMPLEMENT_FUNCTION( UObject, 166, execSubtractSubtract_Int );

// A random number from 0 to A-1.
// FUNCTION: CORE 0x10134610
void UObject::execRand( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_FINISH;
	*(INT*)Result = A>0 ? (appRand() % A) : 0;
}
IMPLEMENT_FUNCTION( UObject, 167, execRand );

// FUNCTION: CORE 0x101346D0
void UObject::execMin( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = Min(A,B);
}
IMPLEMENT_FUNCTION( UObject, 249, execMin );

// FUNCTION: CORE 0x101347B0
void UObject::execMax( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = Max(A,B);
}
IMPLEMENT_FUNCTION( UObject, 250, execMax );

// FUNCTION: CORE 0x10134890
void UObject::execClamp( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(V);
	P_GET_INT(A);
	P_GET_INT(B);
	P_FINISH;
	*(INT*)Result = Clamp(V,A,B);
}
IMPLEMENT_FUNCTION( UObject, 251, execClamp );

/*-----------------------------------------------------------------------------
	Float operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101349A0
void UObject::execSubtract_PreFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = -A;
}
IMPLEMENT_FUNCTION( UObject, 169, execSubtract_PreFloat );

// FUNCTION: CORE 0x10134A50
void UObject::execMultiplyMultiply_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = appPow(A,B);
}
IMPLEMENT_FUNCTION( UObject, 170, execMultiplyMultiply_FloatFloat );

// FUNCTION: CORE 0x10134B30
void UObject::execMultiply_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A * B;
}
IMPLEMENT_FUNCTION( UObject, 171, execMultiply_FloatFloat );

// FUNCTION: CORE 0x10134C00
void UObject::execDivide_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A / B;
}
IMPLEMENT_FUNCTION( UObject, 172, execDivide_FloatFloat );

// FUNCTION: CORE 0x10134CD0
void UObject::execPercent_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = appFmod(A,B);
}
IMPLEMENT_FUNCTION( UObject, 173, execPercent_FloatFloat );

// FUNCTION: CORE 0x10134DB0
void UObject::execAdd_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A + B;
}
IMPLEMENT_FUNCTION( UObject, 174, execAdd_FloatFloat );

// FUNCTION: CORE 0x10134E80
void UObject::execSubtract_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A - B;
}
IMPLEMENT_FUNCTION( UObject, 175, execSubtract_FloatFloat );

// FUNCTION: CORE 0x10134F50
void UObject::execLess_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A < B;
}
IMPLEMENT_FUNCTION( UObject, 176, execLess_FloatFloat );

// FUNCTION: CORE 0x10135030
void UObject::execGreater_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A > B;
}
IMPLEMENT_FUNCTION( UObject, 177, execGreater_FloatFloat );

// FUNCTION: CORE 0x10135110
void UObject::execLessEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A <= B;
}
IMPLEMENT_FUNCTION( UObject, 178, execLessEqual_FloatFloat );

// FUNCTION: CORE 0x101351F0
void UObject::execGreaterEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A >= B;
}
IMPLEMENT_FUNCTION( UObject, 179, execGreaterEqual_FloatFloat );

// FUNCTION: CORE 0x101352D0
void UObject::execEqualEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A == B;
}
IMPLEMENT_FUNCTION( UObject, 180, execEqualEqual_FloatFloat );

// FUNCTION: CORE 0x101353B0
void UObject::execNotEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = A != B;
}
IMPLEMENT_FUNCTION( UObject, 181, execNotEqual_FloatFloat );

// Approximately equal.
// FUNCTION: CORE 0x10135490
void UObject::execComplementEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(DWORD*)Result = Abs(A - B) < (1.e-4);
}
IMPLEMENT_FUNCTION( UObject, 210, execComplementEqual_FloatFloat );

// FUNCTION: CORE 0x10135590
void UObject::execMultiplyEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = (*A *= B);
}
IMPLEMENT_FUNCTION( UObject, 182, execMultiplyEqual_FloatFloat );

// FUNCTION: CORE 0x10135670
void UObject::execDivideEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = (*A /= B);
}
IMPLEMENT_FUNCTION( UObject, 183, execDivideEqual_FloatFloat );

// FUNCTION: CORE 0x10135750
void UObject::execAddEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = (*A += B);
}
IMPLEMENT_FUNCTION( UObject, 184, execAddEqual_FloatFloat );

// FUNCTION: CORE 0x10135830
void UObject::execSubtractEqual_FloatFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = (*A -= B);
}
IMPLEMENT_FUNCTION( UObject, 185, execSubtractEqual_FloatFloat );

// FUNCTION: CORE 0x10135910
void UObject::execAbs( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = Abs(A);
}
IMPLEMENT_FUNCTION( UObject, 186, execAbs );

// FUNCTION: CORE 0x101359D0
void UObject::execSin( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appSin(A);
}
IMPLEMENT_FUNCTION( UObject, 187, execSin );

// FUNCTION: CORE 0x10135A80
void UObject::execCos( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appCos(A);
}
IMPLEMENT_FUNCTION( UObject, 188, execCos );

// FUNCTION: CORE 0x10135B30
void UObject::execTan( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appTan(A);
}
IMPLEMENT_FUNCTION( UObject, 189, execTan );

// FUNCTION: CORE 0x10135BE0
void UObject::execAtan( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appAtan(A);
}
IMPLEMENT_FUNCTION( UObject, 190, execAtan );

// FUNCTION: CORE 0x10135C90
void UObject::execExp( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appExp(A);
}
IMPLEMENT_FUNCTION( UObject, 191, execExp );

// FUNCTION: CORE 0x10135D40
void UObject::execLoge( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appLoge(A);
}
IMPLEMENT_FUNCTION( UObject, 192, execLoge );

// FUNCTION: CORE 0x10135DF0
void UObject::execSqrt( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = appSqrt(A);
}
IMPLEMENT_FUNCTION( UObject, 193, execSqrt );

// FUNCTION: CORE 0x10135EA0
void UObject::execSquare( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_FINISH;
	*(FLOAT*)Result = Square(A);
}
IMPLEMENT_FUNCTION( UObject, 194, execSquare );

// FUNCTION: CORE 0x10135F50
void UObject::execFRand( FFrame& Stack, RESULT_DECL )
{
	P_FINISH;
	*(FLOAT*)Result = appFrand();
}
IMPLEMENT_FUNCTION( UObject, 195, execFRand );

// FUNCTION: CORE 0x10135FD0
void UObject::execFMin( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = Min(A,B);
}
IMPLEMENT_FUNCTION( UObject, 244, execFMin );

// FUNCTION: CORE 0x101360B0
void UObject::execFMax( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = Max(A,B);
}
IMPLEMENT_FUNCTION( UObject, 245, execFMax );

// FUNCTION: CORE 0x10136190
void UObject::execFClamp( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(V);
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = Clamp(V,A,B);
}
IMPLEMENT_FUNCTION( UObject, 246, execFClamp );

// FUNCTION: CORE 0x101362C0
void UObject::execLerp( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(V);
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A + V*(B-A);
}
IMPLEMENT_FUNCTION( UObject, 247, execLerp );

// An interpolation that eases in and out.
// FUNCTION: CORE 0x101363C0
void UObject::execSmerp( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(V);
	P_GET_FLOAT(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FLOAT*)Result = A + (3.0*V*V - 2.0*V*V*V)*(B-A);
}
IMPLEMENT_FUNCTION( UObject, 248, execSmerp );

/*-----------------------------------------------------------------------------
	Vector and rotator constants and conversions.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101364D0
void UObject::execRotationConst( FFrame& Stack, RESULT_DECL )
{
	((FRotator*)Result)->Pitch = Stack.ReadInt();
	((FRotator*)Result)->Yaw   = Stack.ReadInt();
	((FRotator*)Result)->Roll  = Stack.ReadInt();
}
IMPLEMENT_FUNCTION( UObject, EX_RotationConst, execRotationConst );

// FUNCTION: CORE 0x10136560
void UObject::execVectorConst( FFrame& Stack, RESULT_DECL )
{
	*(FVector*)Result = *(FVector*)Stack.Code;
	Stack.Code += sizeof(FVector);
}
IMPLEMENT_FUNCTION( UObject, EX_VectorConst, execVectorConst );

// "X,Y,Z".
// FUNCTION: CORE 0x101365F0
void UObject::execStringToVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	const TCHAR* Stream = *Str;
	FVector Value(0,0,0);
	Value.X = appAtof(Stream);
	Stream = appStrchr(Stream,',');
	if( Stream )
	{
		Value.Y = appAtof(++Stream);
		Stream = appStrchr(Stream,',');
		if( Stream )
			Value.Z = appAtof(++Stream);
	}
	*(FVector*)Result = Value;
}
IMPLEMENT_FUNCTION( UObject, EX_StringToVector, execStringToVector );

// "Pitch,Yaw,Roll".
// FUNCTION: CORE 0x101367C0
void UObject::execStringToRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Str);
	const TCHAR* Stream = *Str;
	FRotator Rotation(0,0,0);
	Rotation.Pitch = appAtoi(Stream);
	Stream = appStrchr(Stream,',');
	if( Stream )
	{
		Rotation.Yaw = appAtoi(++Stream);
		Stream = appStrchr(Stream,',');
		if( Stream )
			Rotation.Roll = appAtoi(++Stream);
	}
	*(FRotator*)Result = Rotation;
}
IMPLEMENT_FUNCTION( UObject, EX_StringToRotator, execStringToRotator );

// FUNCTION: CORE 0x10136980
void UObject::execVectorToBool( FFrame& Stack, RESULT_DECL )
{
	FVector V(0,0,0);
	Stack.Step( Stack.Object, &V );
	*(DWORD*)Result = V.IsZero() ? 0 : 1;
}
IMPLEMENT_FUNCTION( UObject, EX_VectorToBool, execVectorToBool );

// FUNCTION: CORE 0x10136A80
void UObject::execVectorToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(V);
	*(FString*)Result = FString::Printf( TEXT("%f,%f,%f"), V.X, V.Y, V.Z );
}
IMPLEMENT_FUNCTION( UObject, EX_VectorToString, execVectorToString );

// FUNCTION: CORE 0x10136C40
void UObject::execVectorToRotator( FFrame& Stack, RESULT_DECL )
{
	FVector V(0,0,0);
	Stack.Step( Stack.Object, &V );
	*(FRotator*)Result = V.Rotation();
}
IMPLEMENT_FUNCTION( UObject, EX_VectorToRotator, execVectorToRotator );

// FUNCTION: CORE 0x10136D10
void UObject::execRotatorToBool( FFrame& Stack, RESULT_DECL )
{
	FRotator R(0,0,0);
	Stack.Step( Stack.Object, &R );
	*(DWORD*)Result = R.IsZero() ? 0 : 1;
}
IMPLEMENT_FUNCTION( UObject, EX_RotatorToBool, execRotatorToBool );

// FUNCTION: CORE 0x10136DF0
void UObject::execRotatorToVector( FFrame& Stack, RESULT_DECL )
{
	FRotator R(0,0,0);
	Stack.Step( Stack.Object, &R );
	*(FVector*)Result = R.Vector();
}
IMPLEMENT_FUNCTION( UObject, EX_RotatorToVector, execRotatorToVector );

// FUNCTION: CORE 0x10137200
void UObject::execRotatorToString( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(R);
	*(FString*)Result = FString::Printf( TEXT("%i,%i,%i"), R.Pitch&65535, R.Yaw&65535, R.Roll&65535 );
}
IMPLEMENT_FUNCTION( UObject, EX_RotatorToString, execRotatorToString );

/*-----------------------------------------------------------------------------
	Vector operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x101373C0
void UObject::execSubtract_PreVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_FINISH;
	*(FVector*)Result = -A;
}
IMPLEMENT_FUNCTION( UObject, 211, execSubtract_PreVector );

// FUNCTION: CORE 0x10137490
void UObject::execMultiply_VectorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_FLOAT (B);
	P_FINISH;
	*(FVector*)Result = A*B;
}
IMPLEMENT_FUNCTION( UObject, 212, execMultiply_VectorFloat );

// FUNCTION: CORE 0x10137580
void UObject::execMultiply_FloatVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT (A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = A*B;
}
IMPLEMENT_FUNCTION( UObject, 213, execMultiply_FloatVector );

// Component by component.
// FUNCTION: CORE 0x10137670
void UObject::execMultiply_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = A*B;
}
IMPLEMENT_FUNCTION( UObject, 296, execMultiply_VectorVector );

// FUNCTION: CORE 0x10137760
void UObject::execDivide_VectorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_FLOAT (B);
	P_FINISH;
	*(FVector*)Result = A/B;
}
IMPLEMENT_FUNCTION( UObject, 214, execDivide_VectorFloat );

// FUNCTION: CORE 0x10137860
void UObject::execAdd_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = A+B;
}
IMPLEMENT_FUNCTION( UObject, 215, execAdd_VectorVector );

// FUNCTION: CORE 0x10137950
void UObject::execSubtract_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = A-B;
}
IMPLEMENT_FUNCTION( UObject, 216, execSubtract_VectorVector );

// Rotates a vector backwards through a rotator.
// FUNCTION: CORE 0x10137A40
void UObject::execLessLess_VectorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FVector*)Result = A.TransformVectorBy(GMath.UnitCoords / B);
}
IMPLEMENT_FUNCTION( UObject, 275, execLessLess_VectorRotator );

// Rotates a vector forwards through a rotator.
// FUNCTION: CORE 0x10137D90
void UObject::execGreaterGreater_VectorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FVector*)Result = A.TransformVectorBy(GMath.UnitCoords * B);
}
IMPLEMENT_FUNCTION( UObject, 276, execGreaterGreater_VectorRotator );

// FUNCTION: CORE 0x101380E0
void UObject::execEqualEqual_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(DWORD*)Result = A.X==B.X && A.Y==B.Y && A.Z==B.Z;
}
IMPLEMENT_FUNCTION( UObject, 217, execEqualEqual_VectorVector );

// FUNCTION: CORE 0x101381E0
void UObject::execNotEqual_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(DWORD*)Result = A.X!=B.X || A.Y!=B.Y || A.Z!=B.Z;
}
IMPLEMENT_FUNCTION( UObject, 218, execNotEqual_VectorVector );

// FUNCTION: CORE 0x101382E0
void UObject::execDot_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FLOAT*)Result = A|B;
}
IMPLEMENT_FUNCTION( UObject, 219, execDot_VectorVector );

// FUNCTION: CORE 0x101383B0
void UObject::execCross_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = A^B;
}
IMPLEMENT_FUNCTION( UObject, 220, execCross_VectorVector );

// FUNCTION: CORE 0x101384C0
void UObject::execMultiplyEqual_VectorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FVector*)Result = (*A *= B);
}
IMPLEMENT_FUNCTION( UObject, 221, execMultiplyEqual_VectorFloat );

// FUNCTION: CORE 0x101385C0
void UObject::execMultiplyEqual_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = (*A *= B);
}
IMPLEMENT_FUNCTION( UObject, 297, execMultiplyEqual_VectorVector );

// FUNCTION: CORE 0x101386C0
void UObject::execDivideEqual_VectorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FVector*)Result = (*A /= B);
}
IMPLEMENT_FUNCTION( UObject, 222, execDivideEqual_VectorFloat );

// FUNCTION: CORE 0x101387C0
void UObject::execAddEqual_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = (*A += B);
}
IMPLEMENT_FUNCTION( UObject, 223, execAddEqual_VectorVector );

// FUNCTION: CORE 0x101388C0
void UObject::execSubtractEqual_VectorVector( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(A);
	P_GET_VECTOR(B);
	P_FINISH;
	*(FVector*)Result = (*A -= B);
}
IMPLEMENT_FUNCTION( UObject, 224, execSubtractEqual_VectorVector );

// FUNCTION: CORE 0x101389C0
void UObject::execVSize( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_FINISH;
	*(FLOAT*)Result = A.Size();
}
IMPLEMENT_FUNCTION( UObject, 225, execVSize );

// The length ignoring Z.
// FUNCTION: CORE 0x10138A90
void UObject::execVSize2D( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_FINISH;
	*(FLOAT*)Result = A.Size2D();
}
IMPLEMENT_FUNCTION( UObject, 228, execVSize2D );

// FUNCTION: CORE 0x10138B50
void UObject::execVSizeSquared( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_FINISH;
	*(FLOAT*)Result = A|A;
}
IMPLEMENT_FUNCTION( UObject, 446, execVSizeSquared );

// FUNCTION: CORE 0x10138C10
void UObject::execNormal( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_FINISH;
	*(FVector*)Result = A.SafeNormal();
}
IMPLEMENT_FUNCTION( UObject, 226, execNormal );

// Replaces three axes with those of the inverse coordinate system.
// FUNCTION: CORE 0x10138CD0
void UObject::execInvert( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR_REF(X);
	P_GET_VECTOR_REF(Y);
	P_GET_VECTOR_REF(Z);
	P_FINISH;
	FCoords Temp = FCoords( FVector(0,0,0), *X, *Y, *Z ).Inverse();
	*X = Temp.XAxis;
	*Y = Temp.YAxis;
	*Z = Temp.ZAxis;
}
IMPLEMENT_FUNCTION( UObject, 227, execInvert );

// FUNCTION: CORE 0x10138EC0
void UObject::execVRand( FFrame& Stack, RESULT_DECL )
{
	P_FINISH;
	*((FVector*)Result) = VRand();
}
IMPLEMENT_FUNCTION( UObject, 252, execVRand );

// A random yaw and pitch, and a random roll if asked for.
// FUNCTION: CORE 0x10138FF0
void UObject::execRotRand( FFrame& Stack, RESULT_DECL )
{
	P_GET_UBOOL_OPTX(bRoll,0);
	P_FINISH;
	FRotator RRot;
	RRot.Yaw   = ((2 * appRand()) % 65535);
	RRot.Pitch = ((2 * appRand()) % 65535);
	if( bRoll )
		RRot.Roll = ((2 * appRand()) % 65535);
	else
		RRot.Roll = 0;
	*((FRotator*)Result) = RRot;
}
IMPLEMENT_FUNCTION( UObject, 320, execRotRand );

// Reflects A off a surface with normal B.
// FUNCTION: CORE 0x101390E0
void UObject::execMirrorVectorByNormal( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(A);
	P_GET_VECTOR(B);
	P_FINISH;
	B = B.SafeNormal();
	*(FVector*)Result = A - 2.f * B * (B | A);
}
IMPLEMENT_FUNCTION( UObject, 300, execMirrorVectorByNormal );

/*-----------------------------------------------------------------------------
	Rotator operators.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x10139240
void UObject::execEqualEqual_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(DWORD*)Result = A.Pitch==B.Pitch && A.Yaw==B.Yaw && A.Roll==B.Roll;
}
IMPLEMENT_FUNCTION( UObject, 142, execEqualEqual_RotatorRotator );

// FUNCTION: CORE 0x10139330
void UObject::execNotEqual_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(DWORD*)Result = A.Pitch!=B.Pitch || A.Yaw!=B.Yaw || A.Roll!=B.Roll;
}
IMPLEMENT_FUNCTION( UObject, 203, execNotEqual_RotatorRotator );

// FUNCTION: CORE 0x10139420
void UObject::execMultiply_RotatorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FRotator*)Result = A * B;
}
IMPLEMENT_FUNCTION( UObject, 287, execMultiply_RotatorFloat );

// FUNCTION: CORE 0x10139510
void UObject::execMultiply_FloatRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_FLOAT(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FRotator*)Result = B * A;
}
IMPLEMENT_FUNCTION( UObject, 288, execMultiply_FloatRotator );

// The rotation of A followed by B, as one rotator.
// FUNCTION: CORE 0x10139600
void UObject::execMultiply_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	// Unused, but its inlined constructor uses up some of VC6's inlining
	// budget: with it the first operator/= is called and the second
	// expanded, as in the original.
	FVector Unused(0,0,0);
	FCoords C = GMath.UnitCoords / B;
	FCoords D = C / A;
	*(FRotator*)Result = D.OrthoRotation();
}
IMPLEMENT_FUNCTION( UObject, 292, execMultiply_RotatorRotator );

// FUNCTION: CORE 0x101399B0
void UObject::execDivide_RotatorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FRotator*)Result = A * (1.0/B);
}
IMPLEMENT_FUNCTION( UObject, 289, execDivide_RotatorFloat );

// FUNCTION: CORE 0x10139AA0
void UObject::execMultiplyEqual_RotatorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FRotator*)Result = (*A *= B);
}
IMPLEMENT_FUNCTION( UObject, 290, execMultiplyEqual_RotatorFloat );

// FUNCTION: CORE 0x10139BB0
void UObject::execDivideEqual_RotatorFloat( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR_REF(A);
	P_GET_FLOAT(B);
	P_FINISH;
	*(FRotator*)Result = (*A *= (1.0/B));
}
IMPLEMENT_FUNCTION( UObject, 291, execDivideEqual_RotatorFloat );

// FUNCTION: CORE 0x10139CC0
void UObject::execAdd_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FRotator*)Result = A + B;
}
IMPLEMENT_FUNCTION( UObject, 316, execAdd_RotatorRotator );

// FUNCTION: CORE 0x10139DA0
void UObject::execSubtract_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FRotator*)Result = A - B;
}
IMPLEMENT_FUNCTION( UObject, 317, execSubtract_RotatorRotator );

// FUNCTION: CORE 0x10139E80
void UObject::execAddEqual_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR_REF(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FRotator*)Result = (*A += B);
}
IMPLEMENT_FUNCTION( UObject, 318, execAddEqual_RotatorRotator );

// FUNCTION: CORE 0x10139F80
void UObject::execSubtractEqual_RotatorRotator( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR_REF(A);
	P_GET_ROTATOR(B);
	P_FINISH;
	*(FRotator*)Result = (*A -= B);
}
IMPLEMENT_FUNCTION( UObject, 319, execSubtractEqual_RotatorRotator );

// The axes of a rotation.
// FUNCTION: CORE 0x1013A080
void UObject::execGetAxes( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_VECTOR_REF(X);
	P_GET_VECTOR_REF(Y);
	P_GET_VECTOR_REF(Z);
	P_FINISH;
	FCoords Coords = GMath.UnitCoords / A;
	*X = Coords.XAxis;
	*Y = Coords.YAxis;
	*Z = Coords.ZAxis;
}
IMPLEMENT_FUNCTION( UObject, 229, execGetAxes );

// The axes of the inverse rotation.
// FUNCTION: CORE 0x1013A4C0
void UObject::execGetUnAxes( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(A);
	P_GET_VECTOR_REF(X);
	P_GET_VECTOR_REF(Y);
	P_GET_VECTOR_REF(Z);
	P_FINISH;
	FCoords Coords = GMath.UnitCoords * A;
	*X = Coords.XAxis;
	*Y = Coords.YAxis;
	*Z = Coords.ZAxis;
}
IMPLEMENT_FUNCTION( UObject, 230, execGetUnAxes );

// The rotation whose axes are X, Y and Z.
// FUNCTION: CORE 0x1013A8F0
void UObject::execOrthoRotation( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(X);
	P_GET_VECTOR(Y);
	P_GET_VECTOR(Z);
	P_FINISH;
	FCoords Coords( FVector(0,0,0), X, Y, Z );
	*(FRotator*)Result = Coords.OrthoRotation();
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execOrthoRotation );

// Brings each component into -32768..32767.
// FUNCTION: CORE 0x1013AA40
void UObject::execNormalize( FFrame& Stack, RESULT_DECL )
{
	P_GET_ROTATOR(Rot);
	P_FINISH;
	Rot.Pitch = Rot.Pitch & 0xFFFF; if( Rot.Pitch > 32767 ) Rot.Pitch -= 0x10000;
	Rot.Roll  = Rot.Roll  & 0xFFFF; if( Rot.Roll  > 32767 ) Rot.Roll  -= 0x10000;
	Rot.Yaw   = Rot.Yaw   & 0xFFFF; if( Rot.Yaw   > 32767 ) Rot.Yaw   -= 0x10000;
	*(FRotator*)Result = Rot;
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execNormalize );

/*-----------------------------------------------------------------------------
	String operators and functions.
-----------------------------------------------------------------------------*/

// Evaluates a string expression and throws the result away.
// FUNCTION: CORE 0x1013AB10
void UObject::execEatString( FFrame& Stack, RESULT_DECL )
{
	FString Str;
	Stack.Step( this, &Str );
}
IMPLEMENT_FUNCTION( UObject, EX_EatString, execEatString );

// FUNCTION: CORE 0x1013AC60
void UObject::execConcat_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(FString*)Result = A + B;
}
IMPLEMENT_FUNCTION( UObject, 112, execConcat_StringString );

// Concatenates with a space between.
// FUNCTION: CORE 0x1013AE10
void UObject::execAt_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(FString*)Result = A + TEXT(" ") + B;
}
IMPLEMENT_FUNCTION( UObject, 168, execAt_StringString );

// FUNCTION: CORE 0x1013B000
void UObject::execLess_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)<0;
}
IMPLEMENT_FUNCTION( UObject, 115, execLess_StringString );

// FUNCTION: CORE 0x1013B1C0
void UObject::execGreater_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)>0;
}
IMPLEMENT_FUNCTION( UObject, 116, execGreater_StringString );

// FUNCTION: CORE 0x1013B380
void UObject::execLessEqual_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)<=0;
}
IMPLEMENT_FUNCTION( UObject, 120, execLessEqual_StringString );

// FUNCTION: CORE 0x1013B540
void UObject::execGreaterEqual_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)>=0;
}
IMPLEMENT_FUNCTION( UObject, 121, execGreaterEqual_StringString );

// FUNCTION: CORE 0x1013B700
void UObject::execEqualEqual_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)==0;
}
IMPLEMENT_FUNCTION( UObject, 122, execEqualEqual_StringString );

// FUNCTION: CORE 0x1013B8C0
void UObject::execNotEqual_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStrcmp(*A,*B)!=0;
}
IMPLEMENT_FUNCTION( UObject, 123, execNotEqual_StringString );

// Equal ignoring case.
// FUNCTION: CORE 0x1013BA80
void UObject::execComplementEqual_StringString( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_STR(B);
	P_FINISH;
	*(DWORD*)Result = appStricmp(*A,*B)==0;
}
IMPLEMENT_FUNCTION( UObject, 124, execComplementEqual_StringString );

// FUNCTION: CORE 0x1013BC40
void UObject::execLen( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(S);
	P_FINISH;
	*(INT*)Result = S.Len();
}
IMPLEMENT_FUNCTION( UObject, 125, execLen );

// FUNCTION: CORE 0x1013BDB0
void UObject::execInStr( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(S);
	P_GET_STR(A);
	P_FINISH;
	*(INT*)Result = S.InStr(A);
}
IMPLEMENT_FUNCTION( UObject, 126, execInStr );

// FUNCTION: CORE 0x1013BF60
void UObject::execMid( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_INT(I);
	P_GET_INT_OPTX(C,65535);
	P_FINISH;
	*(FString*)Result = A.Mid(I,C);
}
IMPLEMENT_FUNCTION( UObject, 127, execMid );

// FUNCTION: CORE 0x1013C140
void UObject::execLeft( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_INT(N);
	P_FINISH;
	*(FString*)Result = A.Left(N);
}
IMPLEMENT_FUNCTION( UObject, 128, execLeft );

// FUNCTION: CORE 0x1013C310
void UObject::execRight( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_GET_INT(N);
	P_FINISH;
	*(FString*)Result = A.Right(N);
}
IMPLEMENT_FUNCTION( UObject, 234, execRight );

// FUNCTION: CORE 0x1013C4D0
void UObject::execCaps( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(A);
	P_FINISH;
	*(FString*)Result = A.Caps();
}
IMPLEMENT_FUNCTION( UObject, 235, execCaps );

// A one-character string.
// FUNCTION: CORE 0x1013C670
void UObject::execChr( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(i);
	P_FINISH;
	TCHAR Temp[2];
	Temp[0] = i;
	Temp[1] = 0;
	*(FString*)Result = Temp;
}
IMPLEMENT_FUNCTION( UObject, 236, execChr );

// The code of a string's first character.
// FUNCTION: CORE 0x1013C770
void UObject::execAsc( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(S);
	P_FINISH;
	*(INT*)Result = **S;
}
IMPLEMENT_FUNCTION( UObject, 237, execAsc );

/*-----------------------------------------------------------------------------
	Name and object comparison.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1013C8E0
void UObject::execEqualEqual_NameName( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(A);
	P_GET_NAME(B);
	P_FINISH;
	*(DWORD*)Result = A == B;
}
IMPLEMENT_FUNCTION( UObject, 254, execEqualEqual_NameName );

// FUNCTION: CORE 0x1013C9B0
void UObject::execNotEqual_NameName( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(A);
	P_GET_NAME(B);
	P_FINISH;
	*(DWORD*)Result = A != B;
}
IMPLEMENT_FUNCTION( UObject, 255, execNotEqual_NameName );

// FUNCTION: CORE 0x1013CA80
void UObject::execEqualEqual_ObjectObject( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UObject,A);
	P_GET_OBJECT(UObject,B);
	P_FINISH;
	*(DWORD*)Result = A == B;
}
IMPLEMENT_FUNCTION( UObject, 114, execEqualEqual_ObjectObject );

// FUNCTION: CORE 0x1013CB50
void UObject::execNotEqual_ObjectObject( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UObject,A);
	P_GET_OBJECT(UObject,B);
	P_FINISH;
	*(DWORD*)Result = A != B;
}
IMPLEMENT_FUNCTION( UObject, 119, execNotEqual_ObjectObject );

/*-----------------------------------------------------------------------------
	Logging and localization.
-----------------------------------------------------------------------------*/

// Logs a string with a tag, unless it starts with one of the system's
// debug filters.
// FUNCTION: CORE 0x1013CC20
void UObject::execLog( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(S);
	P_GET_NAME_OPTX(N,NAME_ScriptLog);
	P_FINISH;
	const TCHAR* Str = *S;
	INT i;
	for( i=0; i<GSys->DebugFilters.Num(); i++ )
	{
		const TCHAR* Filter = *GSys->DebugFilters(i);
		INT j;
		for( j=0; Filter[j]==Str[j]; j++ );
		if( !Filter[j] )
			break;
	}
	IncrementLogs();
	if( i==GSys->DebugFilters.Num() )
		GLog->Logf( (EName)N.GetIndex(), TEXT("%s"), *S );
}
IMPLEMENT_FUNCTION( UObject, 231, execLog );

// FUNCTION: CORE 0x1013CE50
void UObject::execWarn( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(S);
	P_FINISH;
	Stack.Logf( TEXT("%s"), *S );
}
IMPLEMENT_FUNCTION( UObject, 232, execWarn );

// FUNCTION: CORE 0x1013CFD0
void UObject::execLocalize( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(SectionName);
	P_GET_STR(KeyName);
	P_GET_STR(PackageName);
	P_FINISH;
	*(FString*)Result = Localize( *SectionName, *KeyName, *PackageName );
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execLocalize );

/*-----------------------------------------------------------------------------
	Natives numbered 256 and up, reached through a second byte.
-----------------------------------------------------------------------------*/

// FUNCTION: CORE 0x1013D1C0
void UObject::execHighNative0( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 0*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 96, execHighNative0 );

// FUNCTION: CORE 0x1013D260
void UObject::execHighNative1( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 1*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 97, execHighNative1 );

// FUNCTION: CORE 0x1013D300
void UObject::execHighNative2( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 2*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 98, execHighNative2 );

// FUNCTION: CORE 0x1013D3A0
void UObject::execHighNative3( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 3*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 99, execHighNative3 );

// FUNCTION: CORE 0x1013D440
void UObject::execHighNative4( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 4*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 100, execHighNative4 );

// FUNCTION: CORE 0x1013D4E0
void UObject::execHighNative5( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 5*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 101, execHighNative5 );

// FUNCTION: CORE 0x1013D580
void UObject::execHighNative6( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 6*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 102, execHighNative6 );

// FUNCTION: CORE 0x1013D620
void UObject::execHighNative7( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 7*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 103, execHighNative7 );

// FUNCTION: CORE 0x1013D6C0
void UObject::execHighNative8( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 8*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 104, execHighNative8 );

// FUNCTION: CORE 0x1013D760
void UObject::execHighNative9( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 9*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 105, execHighNative9 );

// FUNCTION: CORE 0x1013D800
void UObject::execHighNative10( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 10*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 106, execHighNative10 );

// FUNCTION: CORE 0x1013D8A0
void UObject::execHighNative11( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 11*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 107, execHighNative11 );

// FUNCTION: CORE 0x1013D940
void UObject::execHighNative12( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 12*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 108, execHighNative12 );

// FUNCTION: CORE 0x1013D9E0
void UObject::execHighNative13( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 13*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 109, execHighNative13 );

// FUNCTION: CORE 0x1013DA80
void UObject::execHighNative14( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 14*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 110, execHighNative14 );

// FUNCTION: CORE 0x1013DB20
void UObject::execHighNative15( FFrame& Stack, RESULT_DECL )
{
	BYTE B = *Stack.Code++;
	(this->*GNatives[ 15*0x100 + B ])( Stack, Result );
}
IMPLEMENT_FUNCTION( UObject, 111, execHighNative15 );

/*-----------------------------------------------------------------------------
	Objects, classes and states.
-----------------------------------------------------------------------------*/

// Creates an object of a class. Without an outer, a registered object
// creates it inside itself, and anything else in the transient package.
// FUNCTION: CORE 0x1013DBC0
void UObject::execNew( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT_OPTX(UObject,Outer,GetIndex()!=INDEX_NONE ? this : NULL);
	P_GET_NAME_OPTX(Name,NAME_None);
	P_GET_INT_OPTX(Flags,0);
	P_GET_OBJECT_OPTX(UClass,Cls,NULL);
	if( Flags & ~RF_ScriptMask )
		Stack.Logf( TEXT("new: Flags %08X not allowed"), Flags & ~RF_ScriptMask );
	if( !Outer )
		Outer = GetTransientPackage();
	*(UObject**)Result = StaticConstructObject( Cls, Outer, Name, Flags&RF_ScriptMask, NULL, &Stack );
}
IMPLEMENT_FUNCTION( UObject, EX_New, execNew );

// FUNCTION: CORE 0x1013DD20
void UObject::execClassIsChildOf( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UClass,K);
	P_GET_OBJECT(UClass,C);
	P_FINISH;
	*(DWORD*)Result = (C && K) ? K->IsChildOf(C) : 0;
}
IMPLEMENT_FUNCTION( UObject, 258, execClassIsChildOf );

// Goes to a state (by default the current one) and a label in it (by
// default Begin).
// FUNCTION: CORE 0x1013DE20
void UObject::execGotoState( FFrame& Stack, RESULT_DECL )
{
	FName CurrentStateName = (StateFrame && StateFrame->StateNode!=Class) ? StateFrame->StateNode->GetFName() : FName(NAME_None);
	P_GET_NAME_OPTX( S, CurrentStateName );
	P_GET_NAME_OPTX( L, NAME_None );
	P_FINISH;

	EGotoState GotoResult = GOTOSTATE_Success;
	if( S!=CurrentStateName )
		GotoResult = GotoState( S );
	if( GotoResult==GOTOSTATE_Success )
	{
		if( !GotoLabel( L==NAME_None ? NAME_Begin : L ) && L!=NAME_None )
			Stack.Logf( TEXT("GotoState (%s %s): Label not found"), *S, *L );
	}
	else if( GotoResult==GOTOSTATE_NotFound )
	{
		if( S!=NAME_None && S!=NAME_Auto )
			Stack.Logf( TEXT("GotoState (%s %s): State not found"), *S, *L );
	}
}
IMPLEMENT_FUNCTION( UObject, 113, execGotoState );

// Turns a probe function back on in the current state, if the state lets it.
// FUNCTION: CORE 0x1013DFA0
void UObject::execEnable( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(N);
	if( N.GetIndex()>=NAME_PROBEMIN && N.GetIndex()<NAME_PROBEMAX && StateFrame )
	{
		QWORD BaseProbeMask = (GetStateFrame()->StateNode->ProbeMask | GetClass()->ProbeMask) & GetStateFrame()->StateNode->IgnoreMask;
		GetStateFrame()->ProbeMask |= (BaseProbeMask & ((QWORD)1<<(N.GetIndex()-NAME_PROBEMIN)));
	}
	else Stack.Logf( TEXT("Enable: '%s' is not a probe function"), *N );
	P_FINISH;
}
IMPLEMENT_FUNCTION( UObject, 117, execEnable );

// Turns a probe function off. The warning says Enable, as it always has.
// FUNCTION: CORE 0x1013E0D0
void UObject::execDisable( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(N);
	P_FINISH;
	if( N.GetIndex()>=NAME_PROBEMIN && N.GetIndex()<NAME_PROBEMAX && StateFrame )
		GetStateFrame()->ProbeMask &= ~((QWORD)1<<(N.GetIndex()-NAME_PROBEMIN));
	else
		Stack.Logf( TEXT("Enable: '%s' is not a probe function"), *N );
}
IMPLEMENT_FUNCTION( UObject, 118, execDisable );

// The text of one of this object's public properties, or an empty string.
// Only the class's own properties are searched, not those it inherits.
// FUNCTION: CORE 0x1013E1D0
void UObject::execGetPropertyText( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(PropName);
	P_FINISH;
	UField* Field;
	for( Field=GetClass()->Children; Field; Field=Field->Next )
		if( appStricmp( Field->GetName(), *PropName )==0 )
			break;
	UProperty* Property = Cast<UProperty>( Field );
	if( Property && (Property->GetFlags() & RF_Public) )
	{
		TCHAR Temp[1024]=TEXT("");
		Property->ExportText( 0, Temp, (BYTE*)this, (BYTE*)this, PPF_Localized );
		*(FString*)Result = Temp;
	}
	else *(FString*)Result = TEXT("");
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execGetPropertyText );

// Sets one of this object's public, non-const properties from text.
// FUNCTION: CORE 0x1013E470
void UObject::execSetPropertyText( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(PropName);
	P_GET_STR(PropValue);
	P_FINISH;
	UField* Field;
	for( Field=GetClass()->Children; Field; Field=Field->Next )
		if( appStricmp( Field->GetName(), *PropName )==0 )
			break;
	UProperty* Property = Cast<UProperty>( Field );
	if
	(	(Property)
	&&	(Property->GetFlags() & RF_Public)
	&&	!(Property->PropertyFlags & CPF_Const) )
		Property->ImportText( *PropValue, (BYTE*)this + Property->Offset, PPF_Localized );
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execSetPropertyText );

// FUNCTION: CORE 0x1013E670
void UObject::execSaveConfig( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execSaveConfig);
	P_FINISH;
	SaveConfig();
	unguard;
}
IMPLEMENT_FUNCTION( UObject, 536, execSaveConfig );

// Saves the class defaults' config.
// FUNCTION: CORE 0x1013E750
void UObject::execStaticSaveConfig( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execStaticSaveConfig);
	P_FINISH;
	GetClass()->GetDefaultObject()->SaveConfig();
	unguard;
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execStaticSaveConfig );

// FUNCTION: CORE 0x1013E850
void UObject::execResetConfig( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execResetConfig);
	P_FINISH;
	ResetConfig( GetClass() );
	unguard;
}
IMPLEMENT_FUNCTION( UObject, 543, execResetConfig );

// The name of value i of an enum, or NAME_None.
// FUNCTION: CORE 0x1013E930
void UObject::execGetEnum( FFrame& Stack, RESULT_DECL )
{
	guard(UObject::execGetEnum);
	P_GET_OBJECT(UObject,E);
	P_GET_INT(i);
	P_FINISH;
	*(FName*)Result = NAME_None;
	if( Cast<UEnum>(E) && i>=0 && i<Cast<UEnum>(E)->Names.Num() )
		*(FName*)Result = Cast<UEnum>(E)->Names(i);
	unguard;
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execGetEnum );

// Loads an object by its full name, quietly if it may fail.
// FUNCTION: CORE 0x1013EAC0
void UObject::execDynamicLoadObject( FFrame& Stack, RESULT_DECL )
{
	P_GET_STR(Name);
	P_GET_OBJECT(UClass,Class);
	P_GET_UBOOL_OPTX(bMayFail,0);
	P_FINISH;
	*(UObject**)Result = StaticLoadObject( Class, NULL, *Name, NULL, LOAD_NoWarn | (bMayFail?LOAD_Quiet:0), NULL );
}
IMPLEMENT_FUNCTION( UObject, INDEX_NONE, execDynamicLoadObject );

// Whether the object is in a state or in a state that extends it.
// FUNCTION: CORE 0x1013EC70
void UObject::execIsInState( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(StateName);
	P_FINISH;
	if( StateFrame )
		for( UState* Test=StateFrame->StateNode; Test; Test=Test->GetSuperState() )
			if( Test->GetFName()==StateName )
				{*(DWORD*)Result=1; return;}
	*(DWORD*)Result = 0;
}
IMPLEMENT_FUNCTION( UObject, 281, execIsInState );

// FUNCTION: CORE 0x1013ED40
void UObject::execGetStateName( FFrame& Stack, RESULT_DECL )
{
	P_FINISH;
	*(FName*)Result = (StateFrame && StateFrame->StateNode) ? StateFrame->StateNode->GetFName() : FName(NAME_None);
}
IMPLEMENT_FUNCTION( UObject, 284, execGetStateName );

// Whether the object's class, or a class it extends, has this name.
// FUNCTION: CORE 0x1013EDF0
void UObject::execIsA( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(ClassName);
	P_FINISH;
	UClass* TempClass;
	for( TempClass=GetClass(); TempClass; TempClass=(UClass*)TempClass->SuperField )
		if( TempClass->GetFName() == ClassName )
			break;
	*(DWORD*)Result = (TempClass!=NULL);
}
IMPLEMENT_FUNCTION( UObject, 303, execIsA );

// Iterators are natives of their own; this token is never run.
// FUNCTION: CORE 0x1013EEB0
void UObject::execIterator( FFrame& Stack, RESULT_DECL )
{
}
IMPLEMENT_FUNCTION( UObject, EX_Iterator, execIterator );

/*-----------------------------------------------------------------------------
	Native registry.
-----------------------------------------------------------------------------*/

// Puts a native into its slot of GNatives, filling the table with
// execUndefined the first time. A slot taken twice sets GNativeDuplicate.
// FUNCTION: CORE 0x1013EF20
BYTE GRegisterNative( INT iNative, const Native& Func )
{
	static int Initialized = 0;
	if( !Initialized )
	{
		Initialized = 1;
		for( DWORD i=0; i<ARRAY_COUNT(GNatives); i++ )
			GNatives[i] = &UObject::execUndefined;
	}
	if( iNative != INDEX_NONE )
	{
		if( iNative<0 || iNative>ARRAY_COUNT(GNatives) || GNatives[iNative]!=&UObject::execUndefined )
			GNativeDuplicate = iNative;
		GNatives[iNative] = Func;
	}
	return 0;
}

/*-----------------------------------------------------------------------------
	Calling functions.
-----------------------------------------------------------------------------*/

// An out parameter to copy back once a script function returns.
struct FOutParmRec
{
	UProperty* Property;
	BYTE*      PropAddr;
};

// Calls a function from script code: a native directly, a script function
// in a new frame built from the parameters that follow in the code.
// FUNCTION: CORE 0x1013EF80
void UObject::CallFunction( FFrame& Stack, RESULT_DECL, UFunction* Function )
{
	UBOOL SkipIt = 0;
	if( Function->iNative )
	{
		if( GetFlags() & RF_DebugScript )
			debugs( 0, TEXT("** [-.--][%d] EXEC : %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), Function->GetName() );
		(this->*Function->Func)( Stack, Result );
	}
	else if( Function->FunctionFlags & FUNC_Native )
	{
		BYTE Buffer[1024];
		if( !ProcessRemoteFunction( Function, Buffer, &Stack ) )
		{
			if( GetFlags() & RF_DebugScript )
				debugs( 0, TEXT("** [-.--][%d] EXEC : %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), Function->GetName() );
			(this->*Function->Func)( Stack, Result );
		}
		else
		{
			// Sent across the network: the parameters are still read, but
			// the function is not run here.
			SkipIt = 1;
			goto Temp;
		}
	}
	else
	{
		Temp:
		BYTE* Frame = (BYTE*)appAlloca(Function->PropertiesSize);
		appMemzero( Frame, Function->PropertiesSize );
		FFrame NewStack( this, Function, 0, Frame );
		FOutParmRec Outs[MAX_FUNC_PARMS], *Out = Outs;
		for( UProperty* Property=(UProperty*)Function->Children; *Stack.Code!=EX_EndFunctionParms; Property=(UProperty*)Property->Next )
		{
			GPropAddr = NULL;
			Stack.Step( Stack.Object, NewStack.Locals + Property->Offset );
			if( (Property->PropertyFlags & CPF_OutParm) && GPropAddr )
			{
				Out->PropAddr = GPropAddr;
				Out->Property = Property;
				Out++;
			}
		}
		Stack.Code++;

		if( !SkipIt )
		{
			if( GetFlags() & RF_DebugScript )
			{
				debugs( 2, TEXT("++ [-.--][%d] FUNC : %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), Function->GetName() );
				DOUBLE StartTime = appSeconds();
				ProcessInternal( NewStack, Result );
				debugs( -2, TEXT("-- [%.2f][%d] FUNC : %s - %s - %s (%d)"), (appSeconds()-StartTime)*1000.0, (INT)GTicks, GetName(), *GetStateName(), Function->GetName(), Result ? *(DWORD*)Result!=0 : 0 );
			}
			else ProcessInternal( NewStack, Result );
		}

		while( --Out >= Outs )
			Out->Property->CopyCompleteValue( Out->PropAddr, NewStack.Locals + Out->Property->Offset );
		for( UProperty* Destruct=Function->ConstructorLink; Destruct; Destruct=Destruct->ConstructorLinkNext )
			Destruct->DestroyValue( NewStack.Locals + Destruct->Offset );
	}
}

// Runs a script function's code to its return. A singular function that
// is already running, or a probe the state ignores, does nothing.
// FUNCTION: CORE 0x1013F320
void UObject::ProcessInternal( FFrame& Stack, RESULT_DECL )
{
	DWORD SingularFlag = ((UFunction*)Stack.Node)->FunctionFlags & FUNC_Singular;
	if
	(	!ProcessRemoteFunction( (UFunction*)Stack.Node, Stack.Locals, NULL )
	&&	IsProbing( Stack.Node->GetFName() )
	&&	!(ObjectFlags & SingularFlag) )
	{
		ObjectFlags |= SingularFlag;
		BYTE Buffer[1024];
		appMemzero( Buffer, sizeof(FString) );
		if( ++Recurse > RECURSE_LIMIT )
			Stack.Logf( NAME_Critical, TEXT("Infinite script recursion (%i calls) detected"), RECURSE_LIMIT );
		while( *Stack.Code != EX_Return )
			Stack.Step( Stack.Object, Buffer );
		Stack.Code++;
		Stack.Step( Stack.Object, Result );
		ObjectFlags &= ~SingularFlag;
		--Recurse;
	}
}

// Calls a function from C++ with its parameters packed in Parms, and
// copies them back afterwards.
// FUNCTION: CORE 0x1013F460
void UObject::ProcessEvent( UFunction* Function, void* Parms, void* Result )
{
	guard(UObject::ProcessEvent);
	if
	(	!GIsScriptable
	||	!IsProbing( Function->GetFName() )
	||	IsPendingKill()
	||	Function->iNative
	||	((Function->FunctionFlags & FUNC_Native) && ProcessRemoteFunction( Function, Parms, NULL )) )
		return;

	if( ++GScriptEntryTag == 1 )
		clock(GScriptCycles);

	if( GetFlags() & RF_DebugScript )
		debugs( 2, TEXT("++ [-.--][%d] EVENT: %s - %s - %s"), (INT)GTicks, GetName(), *GetStateName(), Function->GetName() );
	DOUBLE StartTime = appSeconds();

	FFrame NewStack( this, Function, 0, appAlloca(Function->PropertiesSize) );
	appMemcpy( NewStack.Locals, Parms, Function->ParmsSize );
	appMemzero( NewStack.Locals+Function->ParmsSize, Function->PropertiesSize-Function->ParmsSize );

	(this->*Function->Func)( NewStack, NewStack.Locals+Function->ReturnValueOffset );

	appMemcpy( Parms, NewStack.Locals, Function->ParmsSize );
	for( UProperty* P=Function->ConstructorLink; P; P=P->ConstructorLinkNext )
		if( P->Offset >= Function->ParmsSize )
			P->DestroyValue( NewStack.Locals + P->Offset );

	if( GetFlags() & RF_DebugScript )
		debugs( -2, TEXT("-- [%.2f][%d] EVENT: %s - %s - %s"), (appSeconds()-StartTime)*1000.0, (INT)GTicks, GetName(), *GetStateName(), Function->GetName() );

	if( --GScriptEntryTag == 0 )
		unclock(GScriptCycles);
	unguardf(( TEXT("(%s, %s)"), GetFullName(), Function->GetFullName() ));
}

// Latent state code is run by actors; plain objects have none.
// FUNCTION: CORE 0x1013F800
void UObject::ProcessState( FLOAT DeltaSeconds )
{
}

// Plain objects never send functions across the network.
// FUNCTION: CORE 0x1013F810
UBOOL UObject::ProcessRemoteFunction( UFunction* Function, void* Parms, FFrame* Stack )
{
	return 0;
}

// Logs a script trace line, indenting nested function and event calls.
// An entry line ("++") is held back until the next line shows whether
// anything happened inside; an immediate exit ("--") is then logged as one
// "**" line in its place.
// FUNCTION: CORE 0x1013F820
void VARARGS UObject::debugs( INT Level, const TCHAR* Fmt, ... )
{
	static FString LastLine;
	static INT Indent;
	static INT LastTicks;
	static UObject* LastObject;
	static TCHAR Buffer[1024];
	static UBOOL bExit;
	static UBOOL bPending;

	if( Level<0 )
		Indent += Level;
	if( (INT)GTicks!=LastTicks || LastObject!=this )
		Indent = 0;
	LastTicks  = GTicks;
	LastObject = this;
	GET_VARARGS( Buffer, ARRAY_COUNT(Buffer), Fmt );

	bExit = appStrncmp( Buffer, TEXT("--"), 2 )==0;
	if( bPending )
	{
		if( !bExit )
			GLog->Logf( *LastLine );
		else
			Buffer[0] = Buffer[1] = '*';
	}
	bPending = appStrncmp( Buffer, TEXT("++"), 2 )==0;

	FString Line;
	INT Count = Indent;
	while( Count-- > 0 )
		Line += TEXT("  ");
	Line += Buffer;
	LastLine = Line;
	if( !bPending )
		GLog->Logf( *Line );
	if( Level>0 )
		Indent += Level;
}
