/*=============================================================================
	UnRenderIterator.cpp: Draws an actor several times.
=============================================================================*/

#include "EnginePrivate.h"

/*-----------------------------------------------------------------------------
	URenderIterator.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10439150
URenderIterator::URenderIterator()
:	Index		( 0 )
,	Observer	( NULL )
{
	guard(URenderIterator::URenderIterator);
#line 15
	check( GetOuter()->IsA( AActor::StaticClass() ) );
#line 18
	check(sizeof(URenderIterator)==URenderIterator::StaticClass()->GetPropertiesSize());
	unguard;
}

// FUNCTION: ENGINE 0x10439280
void URenderIterator::Init( APlayerPawn* Camera )
{
	guard(URenderIterator::Init);
	Observer = Camera;
	unguard;
}

// FUNCTION: ENGINE 0x104392A0
void URenderIterator::First()
{
	guard(URenderIterator::First);
	Index = 0;
	unguard;
}

// FUNCTION: ENGINE 0x104392C0
void URenderIterator::Next()
{
	guard(URenderIterator::Next);
	Index++;
	unguard;
}

// FUNCTION: ENGINE 0x104392E0
bool URenderIterator::IsDone()
{
	guard(URenderIterator::IsDone);
	return Index >= MaxItems;
	unguard;
}

// FUNCTION: ENGINE 0x10439310
AActor* URenderIterator::CurrentItem()
{
	guard(URenderIterator::CurrentItem);
	return (AActor*)GetOuter();
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
