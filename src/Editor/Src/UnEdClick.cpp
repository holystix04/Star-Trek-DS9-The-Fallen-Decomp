/*=============================================================================
	UnEdClick.cpp: what the editor does when something in a viewport is
	clicked on.
=============================================================================*/

#include "EditorPrivate.h"
#include "UnRender.h"

// The Collective's spline tools (C3DEditor.cpp).
void C3DJoinActors( AActor* Actor );
void C3DSelectSpline( AActor* Actor );

/*-----------------------------------------------------------------------------
	Adding actors.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x1025F6A0
void UEditorEngine::AddActor( ULevel* Level, UClass* Class, FVector V )
{
	guard(AddActor);
#line 19
	check(Class);
	debugf( NAME_Log, TEXT("addactor") );

	// Refuse classes that cannot be placed by hand.
	if( Class->ClassFlags & CLASS_Abstract )
	{
		GWarn->Logf( TEXT("Class %s is abstract.  You can't add actors of this class to the world."), Class->GetName() );
		return;
	}
	if( Class->ClassFlags & CLASS_NoUserCreate )
	{
		GWarn->Logf( TEXT("You can't add actors of this class to the world."), Class->GetName() );
		return;
	}
	else if( Class->ClassFlags & CLASS_Transient )
	{
		GWarn->Logf( TEXT("Class %s is transient.  You can't add actors of this class in UnrealEd."), Class->GetName() );
		return;
	}

	// Spawn it as one undoable step, selected on its own.
	Trans->Begin( TEXT("Add Actor") );
	SelectNone( Level, 0 );
	Level->Modify();
	AActor* Actor = Level->SpawnActor( Class, NAME_None, NULL, NULL, V );
	if( Actor )
	{
		Actor->bDynamicLight = 1;
		Actor->bSelected     = 1;
		if( !Level->FarMoveActor( Actor, V ) )
		{
			GWarn->Logf( TEXT("Actor doesn't fit there") );
			Level->DestroyActor( Actor );
		}
		else debugf( NAME_Log, TEXT("Added actor successfully") );
		if( Class->GetDefaultActor()->IsBrush() )
			csgCopyBrush( (ABrush*)Actor, (ABrush*)Class->GetDefaultActor(), 0, 0, 1 );
		Actor->PostEditMove();
	}
	else GWarn->Logf( TEXT("Actor doesn't fit there") );
	Trans->End();

	NoteSelectionChange( Level );
	unguard;
}

/*-----------------------------------------------------------------------------
	HTextureView.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x1025FA60
void HTextureView::Click( const FHitCause& Cause )
{
	guard(HTextureView::Click);
#line 72
	check(Texture);
	Texture->Click( Cause.Buttons, Cause.MouseX*Texture->USize/ViewX, Cause.MouseY*Texture->VSize/ViewY );
	unguard;
}

/*-----------------------------------------------------------------------------
	HBackdrop.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x1025FB50
void HBackdrop::Click( const FHitCause& Cause )
{
	guard(HBackdrop::Click);

	GEditor->AddLocation = Location;
	GEditor->AddPlane    = FPlane(0,0,0,0);

	if( (Cause.Buttons&MOUSE_Left) && Cause.Viewport->Input->KeyDown(IK_A) )
	{
		if( GEditor->CurrentClass )
		{
			TCHAR Cmd[256];
			appSprintf( Cmd, TEXT("ACTOR ADD CLASS=%s"), GEditor->CurrentClass->GetName() );
			GEditor->Exec( Cmd, *GLog );
		}
	}
	else if( (Cause.Buttons&MOUSE_Left) && Cause.Viewport->Input->KeyDown(IK_L) )
	{
		GEditor->Exec( TEXT("ACTOR ADD CLASS=LIGHT"), *GLog );
	}
	else if( Cause.Buttons & MOUSE_Right )
	{
		// The front end's context menu: ortho views can add actors.
		if( Cause.Viewport->IsOrtho() )
			GEditor->EdCallback( 27, 0 );
		else
			GEditor->EdCallback( 26, 0 );
	}
	else if( Cause.Buttons & MOUSE_Left )
	{
		if( !(Cause.Buttons & MOUSE_Ctrl) )
		{
			GEditor->Trans->Begin( TEXT("Select None") );
			GEditor->SelectNone( Cause.Viewport->Actor->GetLevel(), 1 );
			GEditor->Trans->End();
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	FEditorHitObserver.
-----------------------------------------------------------------------------*/

// The surface whose texture was last picked up, to paste its mapping.
// GLOBAL: EDITOR 0x1039C6E0
static FBspSurf GSaveSurf;

// FUNCTION: EDITOR 0x1025FEA0
void FEditorHitObserver::Click( const FHitCause& Cause, const struct HBspSurf& Hit )
{
	guard(FEditorHitObserver::ClickHBspSurf);

	UModel*   Model = Cause.Viewport->Actor->GetLevel()->Model;
	FBspSurf& Surf  = Model->Surfs(Hit.iSurf);

	// Where the ray met the surface, for adding actors there.
#line 133
	check(Hit.Parent);
	check(Hit.Parent->IsA(TEXT("HCoords")));
	HCoords* HitCoords = (HCoords*)Hit.Parent;
	FPlane   Plane     = FPlane( Model->Points(Surf.pBase), Model->Vectors(Surf.vNormal) );
	GEditor->AddLocation = FLinePlaneIntersection( HitCoords->Coords.Origin, HitCoords->Coords.Origin + HitCoords->Direction, Plane );
	GEditor->AddPlane    = Plane;

	if( (Cause.Buttons&MOUSE_Left) && Cause.Viewport->Input->KeyDown(IK_A) )
	{
		if( GEditor->CurrentClass )
		{
			TCHAR Cmd[256];
			appSprintf( Cmd, TEXT("ACTOR ADD CLASS=%s"), GEditor->CurrentClass->GetName() );
			GEditor->Exec( Cmd, *GLog );
		}
	}
	else if( (Cause.Buttons&MOUSE_Left) && Cause.Viewport->Input->KeyDown(IK_L) )
	{
		GEditor->Exec( TEXT("ACTOR ADD CLASS=LIGHT"), *GLog );
	}
	else if( (Cause.Buttons&MOUSE_Alt) && (Cause.Buttons&MOUSE_Right) )
	{
		// Pick up the surface's texture and remember the rest of it.
		GEditor->CurrentTexture = Surf.Texture;
		GSaveSurf = Surf;
		GEditor->EdCallback( 10, 0 );
	}
	else if( (Cause.Buttons&MOUSE_Shift) && (Cause.Buttons&MOUSE_Left) )
	{
		// Put the current texture on every selected surface.
		GEditor->Trans->Begin( TEXT("apply texture to selected surfaces") );
		for( INT i=0; i<Model->Surfs.Num(); i++ )
		{
			if( Model->Surfs(i).PolyFlags & PF_Selected )
			{
				Model->ModifySurf( i, 1 );
				Model->Surfs(i).Texture = GEditor->CurrentTexture;
				GEditor->polyUpdateMaster( Model, i, 0, 0 );
			}
		}
		GEditor->Trans->End();
	}
	else if( (Cause.Buttons&MOUSE_Alt) && (Cause.Buttons&MOUSE_Left) )
	{
		// Put the current texture on this surface; with Ctrl, the
		// picked-up surface's mapping and flags too.
		GEditor->Trans->Begin( TEXT("apply texture to surface") );
		Model->ModifySurf( Hit.iSurf, 1 );
		Surf.Texture = GEditor->CurrentTexture;
		if( Cause.Buttons & MOUSE_Ctrl )
		{
			if( Surf.vNormal == GSaveSurf.vNormal )
			{
				Surf.vTextureU = GSaveSurf.vTextureU;
				Surf.vTextureV = GSaveSurf.vTextureV;
			}
			else
			{
				GLog->Logf( TEXT("WARNING: Can't map texture coordinates for non-parallel surfaces.") );
			}
			Surf.PolyFlags = GSaveSurf.PolyFlags;
			Surf.PanU      = GSaveSurf.PanU;
			Surf.PanV      = GSaveSurf.PanV;
			GEditor->polyUpdateMaster( Model, Hit.iSurf, 1, 1 );
		}
		else
		{
			GEditor->polyUpdateMaster( Model, Hit.iSurf, 0, 0 );
		}
		GEditor->Trans->End();
	}
	else if( Cause.Buttons & MOUSE_Right )
	{
		// Select it and open the front end's surface menu.
		GEditor->Trans->Begin( TEXT("select surface for editing") );
		Model->ModifySurf( Hit.iSurf, 0 );
		Surf.PolyFlags |= PF_Selected;
		GEditor->NoteSelectionChange( Cause.Viewport->Actor->GetLevel() );
		GEditor->EdCallback( 24, 0 );
		GEditor->Trans->End();
	}
	else
	{
		// Toggle its selection; without Ctrl, it is the only one.
		GEditor->Trans->Begin( TEXT("select surfaces") );
		DWORD SelectMask = Surf.PolyFlags & PF_Selected;
		if( !(Cause.Buttons & MOUSE_Ctrl) )
			GEditor->SelectNone( Cause.Viewport->Actor->GetLevel(), 0 );
		Model->ModifySurf( Hit.iSurf, 0 );
		Surf.PolyFlags = (Surf.PolyFlags & ~PF_Selected) | (SelectMask ^ PF_Selected);
		GEditor->NoteSelectionChange( Cause.Viewport->Actor->GetLevel() );
		GEditor->Trans->End();
	}
	unguard;
}

// FUNCTION: EDITOR 0x10260670
void FEditorHitObserver::Click( const FHitCause& Cause, const struct HActor& Hit )
{
	guard(FEditorHitObserver::ClickHActor);

	GEditor->Trans->Begin( TEXT("clicking on actors") );
	if( Cause.Buttons & MOUSE_Right )
	{
		// Select it and open the front end's actor menu.
		Hit.Actor->Modify();
		Hit.Actor->bSelected = 1;
		GEditor->NoteSelectionChange( Cause.Viewport->Actor->GetLevel() );
		GEditor->EdCallback( 25, 0 );
	}
	else if( Cause.Buttons & MOUSE_LeftDouble )
	{
		// Select it and show its properties.
		if( !(Cause.Buttons & MOUSE_Ctrl) )
			GEditor->SelectNone( Cause.Viewport->Actor->GetLevel(), 0 );
		Hit.Actor->Modify();
		Hit.Actor->bSelected = 1;
		GEditor->NoteSelectionChange( Cause.Viewport->Actor->GetLevel() );
		GEditor->Exec( TEXT("HOOK ACTORPROPERTIES"), *GLog );
	}
	else
	{
		Hit.Actor->Modify();
		if( Cause.Buttons & MOUSE_Ctrl )
		{
			// Toggle it; with Shift as well, join the selection to it.
			Hit.Actor->bSelected ^= 1;
			if( Cause.Buttons & MOUSE_Shift )
				C3DJoinActors( Hit.Actor );
		}
		else if( (Cause.Buttons & MOUSE_Shift) && Cast<ACTVE_Spline>(Hit.Actor) )
		{
			// Select the spline it belongs to.
			C3DSelectSpline( Hit.Actor );
		}
		else
		{
			GEditor->SelectNone( Cause.Viewport->Actor->GetLevel(), 0 );
			Hit.Actor->bSelected = 1;
		}
		GEditor->NoteSelectionChange( Cause.Viewport->Actor->GetLevel() );
	}
	GEditor->Trans->End();

	unguard;
}

// FUNCTION: EDITOR 0x10260920
void FEditorHitObserver::Click( const FHitCause& Cause, const struct HBrushVertex& Hit )
{
	guard(FEditorHitObserver::ClickHBrushVertex);

	// Move the pivot to the vertex.
	GEditor->Trans->Begin( TEXT("brush vertex selection") );
	GEditor->SetPivot( Hit.Location, (Cause.Buttons&MOUSE_Right)!=0, 1 );
	GEditor->Trans->End();

	unguard;
}

// FUNCTION: EDITOR 0x10260A30
void FEditorHitObserver::Click( const FHitCause& Cause, const struct HGlobalPivot& Hit )
{
	guard(FEditorHitObserver::ClickHGlobalPivot);

	// Move the pivot to where it already is, perhaps snapping it.
	GEditor->Trans->Begin( TEXT("brush vertex selection") );
	GEditor->SetPivot( Hit.Location, (Cause.Buttons&MOUSE_Right)!=0, 1 );
	GEditor->Trans->End();

	unguard;
}

// FUNCTION: EDITOR 0x10260B40
void FEditorHitObserver::Click( const FHitCause& Cause, const struct HBrowserTexture& Hit )
{
	guard(FEditorHitObserver::ClickHBrowserTexture);
	if( Cause.Buttons==MOUSE_Left )
	{
		// Make it the current texture and put it on the selected surfaces.
		TCHAR Temp[256];
		appSprintf( Temp, TEXT("POLY DEFAULT TEXTURE=%s"), Hit.Texture->GetName() );
		GEditor->Exec( Temp, *GLog );
		appSprintf( Temp, TEXT("POLY SET TEXTURE=%s"), Hit.Texture->GetName() );
		GEditor->Exec( Temp, *GLog );
		GEditor->EdCallback( 10, 0 );
	}
	else if( Cause.Buttons==MOUSE_Right )
	{
		// Open the front end's texture menu.
		GEditor->CurrentTexture = Hit.Texture;
		GEditor->EdCallback( 23, 0 );
	}
	unguard;
}
