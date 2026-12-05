/*=============================================================================
	UnEdAct.cpp: the editor's operations on actors: copying, pasting,
	deleting, duplicating, replacing, hiding and selecting them.
=============================================================================*/

#include "EditorPrivate.h"

// None of this needs to be fast.
#pragma DISABLE_OPTIMIZATION

// The Collective's spline tools (C3DEditor.cpp).
void C3DDestroyActor( AActor* Actor );

// Brush helpers (UnEdCam.cpp).
void RecomputePoly( FPoly* Poly, INT i );

/*-----------------------------------------------------------------------------
	Adding and deleting.
-----------------------------------------------------------------------------*/

//
// Put the selected actors on the clipboard, as text.
//
// FUNCTION: EDITOR 0x10251A70
void UEditorEngine::edactCopySelected( ULevel* Level )
{
	guard(UEditorEngine::edactCopySelected);
	FStringOutputDevice Ar;
	UExporter::ExportToOutputDevice( Level, NULL, Ar, TEXT("copy"), 0 );
	appClipboardCopy( *Ar );
	unguard;
}

//
// Make actors from the clipboard's text, a little way off from where
// they were copied.
//
// FUNCTION: EDITOR 0x10251DB0
void UEditorEngine::edactPasteSelected( ULevel* Level )
{
	guard(UEditorEngine::edactPasteSelected);

	FString PasteString = appClipboardPaste();
	const TCHAR* Paste = *PasteString;

	Level->RememberActors();
	ULevelFactory* Factory = new ULevelFactory;
	Factory->FactoryCreateText( ULevel::StaticClass(), Level->GetOuter(), Level->GetName(), 0, NULL, TEXT("paste"), Paste, Paste+appStrlen(Paste), GWarn );
	delete Factory;
	GCache.Flush();
	Level->ReconcileActors();
	ResetSound();

	for( INT i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) && Level->Actors(i)->bSelected )
			Level->Actors(i)->Location += FVector(32,32,32);

	EdCallback( 42, 0 );
	NoteSelectionChange( Level );

	unguard;
}

//
// Delete the selected actors, except the level's first two (its info
// and the builder brush) and anything not undoable.
//
// FUNCTION: EDITOR 0x102522F0
void UEditorEngine::edactDeleteSelected( ULevel* Level )
{
	guard(UEditorEngine::edactDeleteSelected);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	(Actor)
		&&	(Actor->bSelected)
		&&	(Level->Actors.Num()<1 || Actor!=Level->Actors(0))
		&&	(Level->Actors.Num()<2 || Actor!=Level->Actors(1))
		&&  (Actor->GetFlags() & RF_Transactional) )
		{
			// Splines and commanders unhook themselves first.
			C3DDestroyActor( Actor );
			Level->DestroyActor( Actor );
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

//
// Copy each selected actor a grid step away, and select just the copies.
//
// FUNCTION: EDITOR 0x102524B0
void UEditorEngine::edactDuplicateSelected( ULevel* Level )
{
	guard(UEditorEngine::edactDuplicateSelected);
	FVector Delta(32.0, 32.0, 0.0);

	for( int i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Level->Actors(i)->bTempEditor = 0;

	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	Actor
		&&	Actor->bSelected
		&&  !Actor->bTempEditor
		&&  Actor!=Level->Brush()
		&&  (Actor->GetFlags() & RF_Transactional) )
		{
			FVector NewLocation = Actor->Location + Delta;
			AActor* NewActor = Level->SpawnActor
			(
				Actor->GetClass(),
				NAME_None,
				NULL,
				NULL,
				NewLocation,
				Actor->Rotation,
				Actor,
				0,
				0
			);
			if( NewActor )
			{
				NewActor->Modify();
				if( Actor->IsBrush() )
				{
					csgCopyBrush( (ABrush*)NewActor, ((ABrush*)Actor), ((ABrush*)Actor)->PolyFlags, Actor->GetFlags(), Actor->IsMovingBrush() );
					if( !Actor->IsMovingBrush() )
						NewActor->SetFlags( RF_NotForClient | RF_NotForServer );
				}
				NewActor->PostEditMove();
				NewActor->bTempEditor = 1;
				NewActor->Location = Actor->Location + FVector(Constraints.GridSize.X,Constraints.GridSize.Y,0);
			}
			Actor->Modify();
			Actor->bSelected = 0;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

//
// Put a copy of the builder brush in place of each selected brush.
//
// FUNCTION: EDITOR 0x10252CD0
void UEditorEngine::edactReplaceSelectedBrush( ULevel* Level )
{
	guard(UEditorEngine::edactReplaceSelectedBrush);

	for( int i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Level->Actors(i)->bTempEditor = 0;

	ABrush* DefaultBrush = Level->Brush();
	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	Actor
		&&	Actor->bSelected
		&&  !Actor->bTempEditor
		&&  Actor->IsBrush()
		&&  Actor!=DefaultBrush
		&&  (Actor->GetFlags() & RF_Transactional) )
		{
			ABrush* Brush = (ABrush*)Actor;
			ABrush* NewBrush = csgAddOperation( DefaultBrush, Level, Brush->PolyFlags, (ECsgOper)Brush->CsgOper );
			if( NewBrush )
			{
				NewBrush->Modify();
				NewBrush->Group = Brush->Group;
				NewBrush->CopyPosRotScaleFrom( Brush );
				NewBrush->PostEditMove();
				NewBrush->bTempEditor = 1;
				NewBrush->bSelected = 1;
				Level->DestroyActor( Actor );
			}
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

// What a replacement keeps of the actor it replaces.
// FUNCTION: EDITOR 0x10253430
static void CopyActorProperties( AActor* Dest, const AActor *Src )
{
	Dest->Event	= Src->Event;
	Dest->Tag	= Src->Tag;
	Dest->Group	= Src->Group;
}

//
// Put an actor of Class in place of each selected non-brush actor.
//
// FUNCTION: EDITOR 0x102530D0
void UEditorEngine::edactReplaceSelectedWithClass( ULevel* Level,UClass* Class )
{
	guard(UEditorEngine::edactReplaceSelectedWithClass);

	for( int i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Level->Actors(i)->bTempEditor = 0;

	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	Actor
		&&	Actor->bSelected
		&&  !Actor->bTempEditor
		&&  !Actor->IsBrush()
		&&  (Actor->GetFlags() & RF_Transactional) )
		{
			AActor* NewActor = Level->SpawnActor
			(
				Class,
				NAME_None,
				NULL,
				NULL,
				Actor->Location,
				Actor->Rotation,
				NULL,
				0,
				1
			);
			if( NewActor )
			{
				NewActor->Modify();
				CopyActorProperties( NewActor, Actor );
				NewActor->bTempEditor = 1;
				NewActor->bSelected = 1;
				Level->DestroyActor( Actor );
			}
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

//
// Put an actor of WithClass in place of every actor of Class.
//
// FUNCTION: EDITOR 0x10253470
void UEditorEngine::edactReplaceClassWithClass( ULevel* Level,UClass* Class,UClass* WithClass )
{
	guard(UEditorEngine::edactReplaceClassWithClass);

	for( int i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Level->Actors(i)->bTempEditor = 0;

	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	Actor
		&&	Actor->IsA( Class )
		&&  !Actor->bTempEditor
		&&  (Actor->GetFlags() & RF_Transactional) )
		{
			AActor* NewActor = Level->SpawnActor
			(
				WithClass,
				NAME_None,
				NULL,
				NULL,
				Actor->Location,
				Actor->Rotation,
				NULL,
				0,
				1
			);
			if( NewActor )
			{
				NewActor->Modify();
				NewActor->bTempEditor = 1;
				NewActor->bSelected = 1;
				CopyActorProperties( NewActor, Actor );
				Level->DestroyActor( Actor );
			}
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

/*-----------------------------------------------------------------------------
	Hiding.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x10253780
void UEditorEngine::edactHideSelected( ULevel* Level )
{
	guard(UEditorEngine::edactHideSelected);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor!=Level->Brush() && Actor->bSelected )
		{
			Actor->Modify();
			Actor->bHiddenEd = 1;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

// FUNCTION: EDITOR 0x10253990
void UEditorEngine::edactHideUnselected( ULevel* Level )
{
	guard(UEditorEngine::edactHideUnselected);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && !Cast<ACamera>(Actor) && Actor!=Level->Brush() && !Actor->bSelected )
		{
			Actor->Modify();
			Actor->bHiddenEd = 1;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

//
// Show everything that is not hidden by default.
//
// FUNCTION: EDITOR 0x10253C20
void UEditorEngine::edactUnHideAll( ULevel* Level )
{
	guard(UEditorEngine::edactUnHideAll);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if
		(	Actor
		&&	!Cast<ACamera>(Actor)
		&&	Actor!=Level->Brush()
		&&	Actor->GetClass()->GetDefaultActor()->bHiddenEd==0 )
		{
			Actor->Modify();
			Actor->bHiddenEd = 0;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

/*-----------------------------------------------------------------------------
	Selecting.
-----------------------------------------------------------------------------*/

//
// Select everything visible. If some selected actors are in groups,
// select the rest of those groups instead; if only the builder brush is
// selected, select what is inside it.
//
// FUNCTION: EDITOR 0x10253EF0
void UEditorEngine::edactSelectAll( ULevel* Level )
{
	guard(UEditorEngine::edactSelectAll);

	TArray<FName> GroupArray;
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && !Cast<ACamera>(Actor) && !Actor->bHiddenEd )
		{
			if( Actor->bSelected && Actor->Group!=NAME_None )
			{
				GroupArray.AddUniqueItem( Actor->Group );
			}
		}
	}

	if( GroupArray.Num() == 0 && Level->Brush()->bSelected ) {
		edactSelectInside( Level );
		return;
	} else if( GroupArray.Num() == 0 ) {
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && !Cast<ACamera>(Actor) && !Actor->bSelected && !Actor->bHiddenEd )
			{
				Actor->Modify();
				Actor->bSelected=1;
			}
		}
	} else {
		// A group name may be a path, so any group containing one matches.
		for( i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && !Cast<ACamera>(Actor) && !Actor->bSelected && !Actor->bHiddenEd )
			{
				for( INT j=0; j<GroupArray.Num(); j++ ) {
					if( appStrfind( *Actor->Group, *GroupArray(j) ) != NULL ) {
						Actor->Modify();
						Actor->bSelected=1;
						break;
					}
				}
			}
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

//
// Select exactly the actors inside the builder brush: in front of none
// of its planes (for a brush, with none of its vertices in front).
//
// FUNCTION: EDITOR 0x102546A0
void UEditorEngine::edactSelectInside( ULevel* Level )
{
	guard(UEditorEngine::edactSelectInside);

	for( INT i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) )
			Level->Actors(i)->bTempEditor = 0;

	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && !Cast<ACamera>(Actor) && Actor!=Level->Brush() && !Actor->bHiddenEd )
		{
			Actor->bTempEditor = 1;
		}
	}

	UModel* DefaultBrush = Level->Brush()->Brush;
	FCoords DefaultBrushC(Level->Brush()->ToWorld());
	for( i=0; i<DefaultBrush->Polys->Element.Num(); i++ )
	{
		FPoly* Poly = &DefaultBrush->Polys->Element( i );
		FPlane Plane( Poly->Base.TransformPointBy(DefaultBrushC), Poly->Normal.TransformVectorBy(DefaultBrushC) );
		for( INT j=0; j<Level->Actors.Num(); j++ )
		{
			AActor* Actor = Level->Actors(j);
			if( Actor && Actor->bTempEditor ) {
				if( !Cast<ABrush>(Actor) ) {
					FLOAT Dist = Plane.PlaneDot( Actor->Location );
					if( Dist >= 0.0 ) {
						Actor->bTempEditor = 0;
					}
				} else {
					// A brush with no model is left alone.
					if( Actor->Brush == 0 )
						continue;
					UPolys* Polys = Actor->Brush->Polys;
					for( INT k=0; k<Polys->Element.Num(); k++ )
					{
						FCoords BrushC(Actor->ToWorld());
						for( INT m=0; m<Polys->Element(k).NumVertices; m++ )
						{
							FLOAT Dist = Plane.PlaneDot( Polys->Element(k).Vertex[m].TransformPointBy(BrushC) );
							if( Dist >= 0.0 )
							{
								Actor->bTempEditor = 0;
							}
						}
					}
				}
			}
		}
	}

	for( i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor->bSelected != Actor->bTempEditor )
		{
			Actor->Modify();
			Actor->bSelected = Actor->bTempEditor;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

// FUNCTION: EDITOR 0x102553A0
void UEditorEngine::edactSelectInvert( ULevel* Level )
{
	guard(UEditorEngine::edactSelectInvert);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && !Cast<ACamera>(Actor) && Actor!=Level->Brush() && !Actor->bHiddenEd )
		{
			Actor->Modify();
			Actor->bSelected ^= 1;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

// FUNCTION: EDITOR 0x10255650
void UEditorEngine::edactSelectOfClass( ULevel* Level, UClass* Class )
{
	guard(UEditorEngine::edactSelectOfClass);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor->GetClass()==Class && !Actor->bSelected && !Actor->bHiddenEd )
		{
			Actor->Modify();
			Actor->bSelected=1;
		}
	}
	NoteSelectionChange( Level );
	unguard;
}

/*-----------------------------------------------------------------------------
	Brush transforms.
-----------------------------------------------------------------------------*/

//
// Bake each selected brush's scaling and rotation into its vertices, and
// reset them.
//
// FUNCTION: EDITOR 0x102557C0
void UEditorEngine::edactApplyTransform( ULevel* Level )
{
	guard(UEditorEngine::edactApplyTransform);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor->bSelected && Actor->IsBrush() )
		{
			UModel* Brush = Actor->Brush;
			FModelCoords Coords;
			FLOAT Orientation = ((ABrush*)Actor)->BuildCoords( &Coords, NULL );
			Brush->Modify();

			UPolys* Polys = Brush->Polys;
			Polys->Element.ModifyAllItems();
			for( INT j=0; j<Polys->Element.Num(); j++ )
			{
				Polys->Element(j).Transform( Coords, FVector(0,0,0), FVector(0,0,0), Orientation );
				RecomputePoly( &Polys->Element(j), j );
			}

			((ABrush*)Actor)->PrePivot = ((ABrush*)Actor)->PrePivot.TransformVectorBy( Coords.PointXform );
			((ABrush*)Actor)->MainScale = GMath.UnitScale;
			((ABrush*)Actor)->PostScale = GMath.UnitScale;
			Actor->Rotation  = FRotator(0,0,0);
			Actor->Brush->BuildBound();
			Actor->PostEditChange();
		}
	}
	unguard;
}

//
// Snap the vertices of each selected brush to the grid, keeping its
// location. Polygons of four or more vertices may come out bent.
//
// FUNCTION: EDITOR 0x10255D40
void UEditorEngine::edactAlignVertices( ULevel* Level )
{
	guard(UEditorEngine::edactAlignVertices);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor->bSelected && Actor->IsBrush() )
		{
			UPolys* Polys = ((ABrush*)Actor)->Brush->Polys;
			Polys->Element.ModifyAllItems();
			for( INT j=0; j<Polys->Element.Num(); j++ )
			{
				FPoly* Poly = &Polys->Element(j);
				for( INT k=0; k<Poly->NumVertices; k++ )
				{
					Poly->Vertex[k].X = appRound( ( Poly->Vertex[k].X + Actor->Location.X )  / Constraints.GridSize.X ) * Constraints.GridSize.X - Actor->Location.X;
					Poly->Vertex[k].Y = appRound( ( Poly->Vertex[k].Y + Actor->Location.Y )  / Constraints.GridSize.Y ) * Constraints.GridSize.Y - Actor->Location.Y;
					Poly->Vertex[k].Z = appRound( ( Poly->Vertex[k].Z + Actor->Location.Z )  / Constraints.GridSize.Z ) * Constraints.GridSize.Z - Actor->Location.Z;
				}
				RecomputePoly( &Polys->Element(j), j );
			}
			((ABrush*)Actor)->Brush->BuildBound();
			((ABrush*)Actor)->PostEditChange();
		}
	}
	unguard;
}
