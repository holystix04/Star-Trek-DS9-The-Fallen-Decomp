/*=============================================================================
	UnEdCam.cpp: moving the editor's cameras and what is selected with the
	mouse, its keys, and drawing its viewports.
=============================================================================*/

#include "EditorPrivate.h"
#include "UnRender.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// What has been changed since the mouse button went down.
enum EViewportClick
{
	CF_MOVE_ACTOR	= 1,	// Actors have moved.
	CF_MOVE_TEXTURE = 2,	// Textures have been panned or scaled.
	CF_MOVE_ALL     = (CF_MOVE_ACTOR | CF_MOVE_TEXTURE),
};

void NoteTextureMovement( ULevel* Level );
void MoveActors( ULevel* Level, FVector Delta, FRotator DeltaRot, UBOOL Constrained, APlayerPawn* ViewActor );

INT GLastScroll=0;
INT GFixPanU=0, GFixPanV=0;
INT GFixScale=0;
INT GForceXSnap=0, GForceYSnap=0, GForceZSnap=0;

// The pivot, and where snapping has put it.
UBOOL GPivotShown=0, GSnapping=0;
FVector GPivotLocation, GSnappedLocation, GGridBase;
FRotator GPivotRotation, GSnappedRotation;

// Each surface's texture vectors while they are being dragged.
static TArray<INT> OriginalUVectors;
static TArray<INT> OriginalVVectors;
static INT OrigNumVectors=0;

/*-----------------------------------------------------------------------------
	Turning mouse movement into movement and rotation.
-----------------------------------------------------------------------------*/

//
// One axis of rotation at a time, by button.
//
// FUNCTION: EDITOR 0x10256460
void CalcAxialRot
(
	UViewport*	Viewport,
	SWORD		MouseX,
	SWORD		MouseY,
	DWORD		Buttons,
	FRotator&	Delta
)
{
	guard(CalcAxialPerspRot);
	if	   ( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left)             ) Delta.Pitch = +MouseX*4;
	else if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Right)            )	Delta.Yaw   = +MouseX*4;
	else if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left|MOUSE_Right) ) Delta.Roll  = -MouseY*4;
	unguard;
}

//
// Free movement: in an orthographic view, left drags, both zoom and
// right rotates; in perspective, left walks and turns, both strafe and
// rise, right looks around.
//
// FUNCTION: EDITOR 0x102564D0
void CalcFreeMoveRot
(
	UViewport*	Viewport,
	FLOAT		MouseX,
	FLOAT		MouseY,
	DWORD		Buttons,
	FVector&	Delta,
	FRotator&	DeltaRot
)
{
	guard(CalcFreeMoveRot);
	if( Viewport->IsOrtho() )
	{
		FLOAT *OrthoAxis1, *OrthoAxis2, Axis2Sign, Axis1Sign, *OrthoAngle, AngleSign;
		FLOAT DeltaPitch = DeltaRot.Pitch;
		FLOAT DeltaYaw   = DeltaRot.Yaw;
		FLOAT DeltaRoll  = DeltaRot.Roll;
		if( Viewport->Actor->RendMap == REN_OrthXY )
		{
			OrthoAxis1 = &Delta.X;  	Axis1Sign = +1;
			OrthoAxis2 = &Delta.Y;  	Axis2Sign = +1;
			OrthoAngle = &DeltaYaw;		AngleSign = +1;
		}
		else if( Viewport->Actor->RendMap==REN_OrthXZ )
		{
			OrthoAxis1 = &Delta.X; 		Axis1Sign = +1;
			OrthoAxis2 = &Delta.Z; 		Axis2Sign = -1;
			OrthoAngle = &DeltaPitch; 	AngleSign = +1;
		}
		else if( Viewport->Actor->RendMap==REN_OrthYZ )
		{
			OrthoAxis1 = &Delta.Y; 		Axis1Sign = +1;
			OrthoAxis2 = &Delta.Z; 		Axis2Sign = -1;
			OrthoAngle = &DeltaRoll; 	AngleSign = +1;
		}
		else
		{
			appErrorf( TEXT("Invalid rendering mode") );
			return;
		}

		if( (Buttons&(MOUSE_Left|MOUSE_Right))==MOUSE_Left )
		{
			*OrthoAxis1 = Viewport->Actor->OrthoZoom/30000.0*(FLOAT)MouseX;
			if     ( MouseX<0 && *OrthoAxis1==0 ) *OrthoAxis1 = -Axis1Sign;
			else if( MouseX>0 && *OrthoAxis1==0 ) *OrthoAxis1 = +Axis1Sign;

			*OrthoAxis2 = Axis2Sign*Viewport->Actor->OrthoZoom/30000.0*(FLOAT)MouseY;
			if     ( MouseY<0 && *OrthoAxis2==0 ) *OrthoAxis2 = -Axis2Sign;
			else if( MouseY>0 && *OrthoAxis2==0 ) *OrthoAxis2 = +Axis2Sign;
		}
		else if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left|MOUSE_Right) )
		{
			Viewport->Actor->OrthoZoom -= Viewport->Actor->OrthoZoom/200.0 * (FLOAT)MouseY;
			if( Viewport->Actor->OrthoZoom<500.0     ) Viewport->Actor->OrthoZoom = 500.0;
			if( Viewport->Actor->OrthoZoom>2000000.0 ) Viewport->Actor->OrthoZoom = 2000000.0;
		}
		else if( (Buttons&(MOUSE_Left|MOUSE_Right))==MOUSE_Right )
		{
			if( OrthoAngle!=NULL )
				*OrthoAngle = -AngleSign*8.0*(FLOAT)MouseX;
		}
		DeltaRot.Pitch	= DeltaPitch;
		DeltaRot.Yaw	= DeltaYaw;
		DeltaRot.Roll	= DeltaRoll;
	}
	else
	{
		APlayerPawn* Actor = Viewport->Actor;
		if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left) )
		{
			Delta.X      = -MouseY * GMath.CosTab(Actor->ViewRotation.Yaw);
			Delta.Y      = -MouseY * GMath.SinTab(Actor->ViewRotation.Yaw);
			DeltaRot.Yaw = +MouseX * 64.0 / 20.0;
		}
		else if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left|MOUSE_Right) )
		{
			Delta.X      = +MouseX * -GMath.SinTab(Actor->ViewRotation.Yaw);
			Delta.Y      = +MouseX *  GMath.CosTab(Actor->ViewRotation.Yaw);
			Delta.Z      = -MouseY;
		}
		else if( (Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Right) )
		{
			DeltaRot.Pitch = (64.0/12.0) * -MouseY;
			DeltaRot.Yaw   = (64.0/20.0) * +MouseX;
		}
	}
	unguard;
}

//
// Movement along one axis at a time.
//
// FUNCTION: EDITOR 0x10256970
void CalcAxialMoveRot
(
	UViewport*	Viewport,
	FLOAT		MouseX,
	FLOAT		MouseY,
	DWORD		Buttons,
	FVector&	Delta,
	FRotator&	DeltaRot
)
{
	guard(CalcFreeMoveRot);
	if( Viewport->IsOrtho() )
	{
		FLOAT *OrthoAxis1,*OrthoAxis2,Axis2Sign,Axis1Sign,*OrthoAngle,AngleSign;
		FLOAT DeltaPitch = DeltaRot.Pitch;
		FLOAT DeltaYaw   = DeltaRot.Yaw;
		FLOAT DeltaRoll  = DeltaRot.Roll;
		if( Viewport->Actor->RendMap == REN_OrthXY )
		{
			OrthoAxis1 = &Delta.X;  	Axis1Sign = +1;
			OrthoAxis2 = &Delta.Y;  	Axis2Sign = +1;
			OrthoAngle = &DeltaYaw;		AngleSign = +1;
		}
		else if( Viewport->Actor->RendMap == REN_OrthXZ )
		{
			OrthoAxis1 = &Delta.X; 		Axis1Sign = +1;
			OrthoAxis2 = &Delta.Z;		Axis2Sign = -1;
			OrthoAngle = &DeltaPitch; 	AngleSign = +1;
		}
		else if( Viewport->Actor->RendMap == REN_OrthYZ )
		{
			OrthoAxis1 = &Delta.Y; 		Axis1Sign = +1;
			OrthoAxis2 = &Delta.Z; 		Axis2Sign = -1;
			OrthoAngle = &DeltaRoll; 	AngleSign = +1;
		}
		else
		{
			appErrorf( TEXT("Invalid rendering mode") );
			return;
		}

		if( Buttons & (MOUSE_Left | MOUSE_Right) )
		{
			if( Buttons & MOUSE_Left )
			{
				*OrthoAxis1 = Viewport->Actor->OrthoZoom/30000.0*(FLOAT)MouseX;
				if     ( MouseX<0 && *OrthoAxis1==0 ) *OrthoAxis1 = -Axis1Sign;
				else if( MouseX>0 && *OrthoAxis1==0 ) *OrthoAxis1 = +Axis1Sign;
			}
			if( Buttons & MOUSE_Right )
			{
				*OrthoAxis2 = Axis2Sign*Viewport->Actor->OrthoZoom/30000.0*(FLOAT)MouseY;
				if     ( MouseY<0 && *OrthoAxis2==0 ) *OrthoAxis2 = -Axis2Sign;
				else if( MouseY>0 && *OrthoAxis2==0 ) *OrthoAxis2 = +Axis2Sign;
			}
		}
		else if( Buttons & MOUSE_Middle )
		{
			Viewport->Actor->OrthoZoom -= Viewport->Actor->OrthoZoom/200.0 * (FLOAT)MouseY;
			if	   ( Viewport->Actor->OrthoZoom<500.0     ) Viewport->Actor->OrthoZoom = 500.0;
			else if( Viewport->Actor->OrthoZoom>2000000.0 ) Viewport->Actor->OrthoZoom = 2000000.0;
		}
		DeltaRot.Pitch	= DeltaPitch;
		DeltaRot.Yaw	= DeltaYaw;
		DeltaRot.Roll	= DeltaRoll;
	}
	else
	{
		if		((Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left))			   Delta.X = +MouseX;
		else if ((Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Right))			   Delta.Y = +MouseX;
		else if ((Buttons&(MOUSE_Left|MOUSE_Right))==(MOUSE_Left|MOUSE_Right)) Delta.Z = -MouseY;
	}
	unguard;
}

//
// Free movement in orthographic views, axial in perspective ones.
//
// FUNCTION: EDITOR 0x10256D00
void CalcMixedMoveRot
(
	UViewport*	Viewport,
	FLOAT		MouseX,
	FLOAT		MouseY,
	DWORD		Buttons,
	FVector&	Delta,
	FRotator&	DeltaRot
)
{
	guard(CalcMixedMoveRot);
	if( Viewport->IsOrtho() )
		CalcFreeMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
	else
		CalcAxialMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
	unguard;
}

/*-----------------------------------------------------------------------------
	Moving the camera.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x10256E10
void ViewportMoveRot
(
	UViewport*	Viewport,
	FVector&	Delta,
	FRotator&	DeltaRot
)
{
	guard(ViewportMoveRot);
	Viewport->Actor->ViewRotation.AddBounded( DeltaRot.Pitch, DeltaRot.Yaw, DeltaRot.Roll );
	Viewport->Actor->Location.AddBounded( Delta );
	unguard;
}

// FUNCTION: EDITOR 0x10257040
void ViewportMoveRotWithPhysics
(
	UViewport*	Viewport,
	FVector&	Delta,
	FRotator&	DeltaRot
)
{
	guard(ViewportMoveRotWithPhysics);
	Viewport->Actor->ViewRotation.AddBounded( 4.0*DeltaRot.Pitch, 4.0*DeltaRot.Yaw, 4.0*DeltaRot.Roll );
	Viewport->Actor->Location.AddBounded( Delta );
	unguard;
}

/*-----------------------------------------------------------------------------
	Scaling.
-----------------------------------------------------------------------------*/

//
// Whether each of a scale's components lies between Min and Max.
//
// FUNCTION: EDITOR 0x102572A0
UBOOL ScaleIsWithinBounds( FVector* V, FLOAT Min, FLOAT Max )
{
	guard(ScaleIsWithinBounds);
	FLOAT Temp;

	Temp = Abs(V->X);
	if( Temp<Min || Temp>Max )
		return 0;

	Temp = Abs (V->Y);
	if( Temp<Min || Temp>Max )
		return 0;

	Temp = Abs (V->Z);
	if( Temp<Min || Temp>Max )
		return 0;

	return 1;
	unguard;
}

/*-----------------------------------------------------------------------------
	Undoing movement.
-----------------------------------------------------------------------------*/

//
// On the first move since the button went down, save the selected actors
// (selecting the builder brush if nothing is) so the move can be undone.
//
// FUNCTION: EDITOR 0x10257360
void UEditorEngine::NoteActorMovement( ULevel* Level )
{
	guard(NoteActorMovement);
	UBOOL Found=0;
	if( !GUndo && !(GEditor->ClickFlags & CF_MOVE_ACTOR) )
	{
		GEditor->ClickFlags |= CF_MOVE_ACTOR;
		GEditor->Trans->Begin( TEXT("Actor movement") );
		GSnapping=0;
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && Actor->bSelected )
				break;
		}
		if( i==Level->Actors.Num() )
		{
			Level->Brush()->Modify();
			Level->Brush()->bSelected = 1;
			GEditor->NoteSelectionChange( Level );
		}
		for( i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && Actor->bSelected && Actor->bEdShouldSnap )
				GSnapping = 1;
		}
		for( i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && Actor->bSelected )
			{
				Actor->Modify();
				Actor->bEdSnap |= GSnapping;
				Found=1;
			}
		}
		GEditor->Trans->End();
	}
	unguard;
}

//
// The button is up: let the moved actors settle.
//
// FUNCTION: EDITOR 0x10257630
void UEditorEngine::FinishAllSnaps( ULevel* Level )
{
	guard(UEditorEngine::FinishAllSnaps);
	ClickFlags &= ~CF_MOVE_ACTOR;
	for( INT i=0; i<Level->Actors.Num(); i++ )
		if( Level->Actors(i) && Level->Actors(i)->bSelected )
			Level->Actors(i)->PostEditMove();
	unguard;
}

//
// Put the pivot at NewPivot, snapped to the grid if asked (moving the
// actors with it if asked), and move a lone selected brush's pivot there.
//
// FUNCTION: EDITOR 0x10257700
void UEditorEngine::SetPivot( FVector NewPivot, UBOOL SnapPivotToGrid, UBOOL DoMoveActors )
{
	guard(UEditorEngine::SetPivot);

	GPivotLocation   = NewPivot;
	GPivotRotation   = FRotator(0,0,0);
	GGridBase        = FVector(0,0,0);
	GSnappedLocation = GPivotLocation;
	GSnappedRotation = GPivotRotation;
	if( GSnapping || SnapPivotToGrid )
		Constraints.Snap( Level, GSnappedLocation, GGridBase, GSnappedRotation );
	if( SnapPivotToGrid )
	{
		if( DoMoveActors )
			MoveActors( Level, GSnappedLocation-GPivotLocation, FRotator(0,0,0), 0, NULL );
		GPivotLocation = GSnappedLocation;
		GPivotRotation = GSnappedRotation;
	}
	else
	{
		GGridBase = GPivotLocation - GSnappedLocation;
		GSnappedLocation = GPivotLocation;
		Constraints.Snap( Level, GSnappedLocation, GGridBase, GSnappedRotation );
		GPivotLocation = GSnappedLocation;
	}

	INT Count=0, SnapCount=0;
	AActor* SingleActor=NULL;
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		if( Level->Actors(i) && Level->Actors(i)->bSelected )
		{
			Count++;
			SnapCount += Level->Actors(i)->bEdShouldSnap;
			SingleActor = Level->Actors(i);
		}
	}
	if( Count==1 )
	{
		ABrush* Brush=Cast<ABrush>( SingleActor );
		if( Brush )
		{
			FModelCoords Coords, Uncoords;
			Brush->BuildCoords( &Coords, &Uncoords );
			Brush->Modify();
			Brush->PrePivot += (GSnappedLocation - Brush->Location).TransformVectorBy( Uncoords.PointXform );
			Brush->Location = GSnappedLocation;
			Brush->PostEditChange();
		}
	}
	GPivotShown = SnapCount>0 || Count>1;
	unguard;
}

// FUNCTION: EDITOR 0x10257CA0
void UEditorEngine::ResetPivot()
{
	guard(UEditorEngine::ResetPivot);
	GPivotShown = 0;
	GSnapping   = 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Moving actors.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x10257CC0
void MoveSingleActor( AActor* Actor, FVector Delta, FRotator DeltaRot )
{
	guard(MoveSingleActor);
	if( Delta != FVector(0,0,0) )
	{
		Actor->bDynamicLight = 1;
		Actor->bLightChanged = 1;
	}
	Actor->Location.AddBounded( Delta );
	Actor->Rotation += DeltaRot;
	if( Cast<APawn>( Actor ) )
		Cast<APawn>( Actor )->ViewRotation = Actor->Rotation;
	unguard;
}

//
// Move and turn the selected actors (and the camera's own, if given)
// about the pivot. Constrained, the pivot snaps and they follow it.
//
// FUNCTION: EDITOR 0x10257EE0
void MoveActors( ULevel* Level, FVector Delta, FRotator DeltaRot, UBOOL Constrained, APlayerPawn* ViewActor )
{
	guard(MoveActors);

	GEditor->NoteActorMovement( Level );
	if( Constrained )
	{
		FVector   OldLocation = GSnappedLocation;
		FRotator OldRotation = GSnappedRotation;
		GSnappedLocation      = (GPivotLocation += Delta   );
		GSnappedRotation      = (GPivotRotation += DeltaRot);
		if( GSnapping )
			GEditor->Constraints.Snap( Level, GSnappedLocation, GGridBase, GSnappedRotation );
		Delta                 = GSnappedLocation - OldLocation;
		DeltaRot              = GSnappedRotation - OldRotation;
	}
	if( Delta!=FVector(0,0,0) || DeltaRot!=FRotator(0,0,0) )
	{
		for( INT i=0; i<Level->Actors.Num(); i++ )
		{
			AActor* Actor = Level->Actors(i);
			if( Actor && (Actor->bSelected || Actor==ViewActor) )
			{
				FVector Arm   = GSnappedLocation - Actor->Location;
				FVector Rel   = Arm - Arm.TransformVectorBy(GMath.UnitCoords * DeltaRot);
				MoveSingleActor( Actor, Delta + Rel, DeltaRot );
			}
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Moving a brush's vertices.
-----------------------------------------------------------------------------*/

struct FPolyVertex
{
	FPolyVertex( INT i, INT j ) : PolyIndex(i), VertexIndex(j) {};
	INT PolyIndex;
	INT VertexIndex;
};

static AActor* VertexEditActor=NULL;
static TArray<FPolyVertex> VertexEditList;

//
// Take hold of the vertices of the selected brush that lie at the pivot.
//
// FUNCTION: EDITOR 0x10258410
void GrabVertex( ULevel* Level )
{
	guard(GrabVertex);

	if( VertexEditActor!=NULL )
		return;

	AActor* Actor=NULL;
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		Actor = Level->Actors(i);
		if( Actor && Actor->bSelected && Actor->IsBrush() )
		{
			VertexEditActor = Actor;
			break;
		}
	}
	if( VertexEditActor==NULL )
		return;

	VertexEditActor->Brush->Modify();
	UPolys* Polys = VertexEditActor->Brush->Polys;
	for( i=0; i<Polys->Element.Num(); i++ )
	{
		FCoords BrushC(VertexEditActor->ToWorld());
		for( INT j=0; j<Polys->Element(i).NumVertices; j++ )
		{
			FVector Location = Polys->Element(i).Vertex[j].TransformPointBy(BrushC);
			if( FDist( Location, GPivotLocation ) < GEditor->Constraints.SnapDistance ) {
				VertexEditList.AddItem( FPolyVertex( i, j ) );
			}
		}
	}

	unguard;
}

//
// Rebuild a polygon's normal and texture axes after its vertices have
// moved.
//
// FUNCTION: EDITOR 0x10258760
void RecomputePoly( FPoly* Poly, INT i )
{
	Poly->Normal   = FVector(0,0,0);
	Poly->TextureU = FVector(0,0,0);
	Poly->TextureV = FVector(0,0,0);

	// A polygon bent out of its plane cannot be normalised.
	try
	{
		Poly->Finalize( 0 );
	}
	catch(...)
	{
		debugf( TEXT("WARNING: FPoly::Finalize() failed on Poly %d  (You broke the poly!)"), i );
	}
}

//
// Let go of the vertices and settle the brush.
//
// FUNCTION: EDITOR 0x10258890
void ReleaseVertex( ULevel* Level )
{
	guard(ReleaseVertex);

	if( VertexEditActor==NULL )
		return;

	UPolys* Polys = VertexEditActor->Brush->Polys;
	for( INT i=0; i<Polys->Element.Num(); i++ )
		RecomputePoly( &Polys->Element(i), i );

	VertexEditActor->Brush->BuildBound();

	VertexEditActor=NULL;
	VertexEditList.Empty();

	unguard;
}

//
// Move the vertices being held.
//
// FUNCTION: EDITOR 0x102589B0
void MoveVertex( ULevel* Level, FVector Delta, UBOOL Constrained )
{
	guard(MoveVertex);

	GEditor->NoteActorMovement( Level );
	if( VertexEditActor==NULL )
		return;

	if( Constrained )
	{
		FVector OldLocation = GSnappedLocation;
		GSnappedLocation = ( GPivotLocation += Delta );
		if( GSnapping )
		{
			GGridBase = FVector(0,0,0);
			GEditor->Constraints.Snap( Level, GSnappedLocation, GGridBase, GSnappedRotation );
		}
		Delta = GSnappedLocation - OldLocation;
	}

	if( Delta!=FVector(0,0,0) )
	{
		UPolys* Polys = VertexEditActor->Brush->Polys;
		Polys->Element.ModifyAllItems();

		FModelCoords Uncoords;
		((ABrush*)VertexEditActor)->BuildCoords( NULL, &Uncoords );
		VertexEditActor->Brush->Modify();
		for( INT k=0; k<VertexEditList.Num(); k++ )
		{
			INT i = VertexEditList(k).PolyIndex;
			INT j = VertexEditList(k).VertexIndex;
			Polys->Element(i).Vertex[j] += Delta.TransformVectorBy( Uncoords.PointXform );
		}
		VertexEditActor->Brush->PostEditChange();
	}

	unguard;
}

/*-----------------------------------------------------------------------------
	Undoing texture movement.
-----------------------------------------------------------------------------*/

//
// On the first texture change since the button went down, save the
// selected surfaces so it can be undone.
//
// FUNCTION: EDITOR 0x10258DB0
void NoteTextureMovement( ULevel* Level )
{
	guard(NoteTextureMovement);
	if( !GUndo && !(GEditor->ClickFlags & CF_MOVE_TEXTURE) )
	{
		GEditor->Trans->Begin( TEXT("Texture movement") );
		Level->Model->ModifySelectedSurfs(1);
		GEditor->Trans->End ();
		GEditor->ClickFlags |= CF_MOVE_TEXTURE;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Dragging in a viewport.
-----------------------------------------------------------------------------*/

// Editor modes.
enum EEditorMode
{
	EM_None 			= 0,	// Editing disabled.
	EM_ViewportMove		= 1,	// Move the camera.
	EM_ViewportZoom		= 2,	// Move the camera with momentum.
	EM_BrushRotate		= 5,	// Rotate actors.
	EM_BrushSheer		= 6,	// Sheer brushes.
	EM_BrushScale		= 7,	// Scale brushes evenly.
	EM_BrushStretch		= 8,	// Scale brushes along an axis.
	EM_TexturePan		= 11,	// Pan textures.
	EM_TextureRotate	= 13,	// Rotate textures.
	EM_BrushSnap		= 18,	// Scale brushes so their edges stay on the grid.
	EM_TexView			= 19,	// Viewing a texture.
	EM_TexBrowser		= 20,	// Browsing textures.
	EM_MeshView			= 21,	// Viewing a mesh.
};

// 16.16 fixed point.
#define Fix(A)		(INT)((A)*65536.0)
#define Unfix(A)	((A)>>16)

// The Collective's spline tools (C3DEditor.cpp).
BYTE C3DAdjustCommander( ULevel* Level, FLOAT Delta );

//
// The mouse has moved by MouseX, MouseY with Buttons down: move the
// camera, or with Ctrl held do whatever the editor mode does to the
// selection.
//
// FUNCTION: EDITOR 0x10258EC0
void UEditorEngine::MouseDelta
(
	UViewport*	Viewport,
	DWORD		Buttons,
	FLOAT		MouseX,
	FLOAT		MouseY
)
{
	guard(UEditorEngine::MouseDelta);

	FVector     	Delta,Vector,SnapMin,SnapMax,DeltaMin,DeltaMax,DeltaFree;
	FRotator		DeltaRot;
	FLOAT			TempFloat,TempU,TempV,Speed;
	int				Temp;
	int				i;
	static FLOAT	TextureAngle=0.0;

	if( Viewport->Actor->RendMap==REN_TexView )
	{
		if( Buttons & MOUSE_FirstHit )
			Viewport->SetMouseCapture( 0, 1 );
		else if( Buttons & MOUSE_LastRelease )
			Viewport->SetMouseCapture( 0, 0 );
		return;
	}
	else if( Viewport->Actor->RendMap==REN_TexBrowser )
	{
		return;
	}

	ABrush* BrushActor = Viewport->Actor->GetLevel()->Brush();

	Delta.X    		= 0.0;  Delta.Y  		= 0.0;  Delta.Z   		= 0.0;
	DeltaRot.Pitch	= 0.0;  DeltaRot.Yaw	= 0.0;  DeltaRot.Roll	= 0.0;
	if( Buttons & MOUSE_FirstHit )
	{
		// A new drag.
		Viewport->SetMouseCapture( 1, 1 );
		ClickFlags &= ~(CF_MOVE_ALL);
		BrushActor->Modify();
		if( Mode==EM_BrushSnap )
		{
			BrushActor->TempScale = BrushActor->PostScale;
			GForceXSnap           = 0;
			GForceYSnap           = 0;
			GForceZSnap           = 0;
		}
		else if( Mode==EM_TextureRotate )
		{
			// Give each selected surface texture vectors of its own to turn.
			OriginalUVectors.Empty( Viewport->Actor->GetLevel()->Model->Surfs.Num() );
			OriginalVVectors.Empty( Viewport->Actor->GetLevel()->Model->Surfs.Num() );
			OrigNumVectors = Viewport->Actor->GetLevel()->Model->Vectors.Num();
			for( INT i=0; i<Viewport->Actor->GetLevel()->Model->Surfs.Num(); i++ )
			{
				FBspSurf* Surf = &Viewport->Actor->GetLevel()->Model->Surfs(i);
				OriginalUVectors.AddItem( Surf->vTextureU );
				OriginalVVectors.AddItem( Surf->vTextureV );
				if( Surf->PolyFlags & PF_Selected )
				{
					INT n			=  Viewport->Actor->GetLevel()->Model->Vectors.Add();
					FVector *V		= &Viewport->Actor->GetLevel()->Model->Vectors(n);
					*V				=  Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureU);
					Surf->vTextureU = n;
					n				=  Viewport->Actor->GetLevel()->Model->Vectors.Add();
					V				= &Viewport->Actor->GetLevel()->Model->Vectors(n);
					*V				=  Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureV);
					Surf->vTextureV = n;
					Surf->iLightMap = INDEX_NONE;
				}
			}
			TextureAngle = 0.0;
		}
	}
	if( Buttons & MOUSE_LastRelease )
	{
		// The drag is over.
		Viewport->SetMouseCapture( 0, 0 );
		FinishAllSnaps( Viewport->Actor->GetLevel() );
		if( OriginalUVectors.Num() )
		{
			// Merge the turned texture vectors back into the level's.
			FMemMark Mark(GMem);
			for( INT i=0; i<Viewport->Actor->GetLevel()->Model->Surfs.Num(); i++ )
			{
				FBspSurf *Surf = &Viewport->Actor->GetLevel()->Model->Surfs(i);
				if( Surf->PolyFlags & PF_Selected )
				{
					polyUpdateMaster (Viewport->Actor->GetLevel()->Model,i,1,0);
					Surf->vTextureU = bspAddVector(Viewport->Actor->GetLevel()->Model,&Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureU),0);
					Surf->vTextureV = bspAddVector(Viewport->Actor->GetLevel()->Model,&Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureV),0);
				}
			}
			Mark.Pop();
			OriginalUVectors.Empty();
			OriginalVVectors.Empty();
		}
	}

	switch( Mode )
	{
		case EM_None:
			debugf( NAME_Warning, TEXT("Editor is disabled") );
			break;
		case EM_ViewportMove:
			// Alt takes hold of a brush vertex at the pivot.
			if( Buttons & MOUSE_Alt )
				GrabVertex( Viewport->Actor->GetLevel() );
			else
				ReleaseVertex( Viewport->Actor->GetLevel() );
			goto ViewportMove;
		case EM_BrushRotate:
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
			CalcAxialRot( Viewport, MouseX, MouseY, Buttons, DeltaRot );
			if( DeltaRot != FRotator(0,0,0) )
			{
				NoteActorMovement( Level );
 				MoveActors( Level, FVector(0,0,0), DeltaRot, 1, (Buttons & MOUSE_Shift) ? Viewport->Actor : NULL );
			}
			break;
		case EM_BrushSheer:
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
			NoteActorMovement( Level );
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->IsBrush() && Actor->bSelected ) {
		   			((ABrush*)Actor)->Modify();
					((ABrush*)Actor)->MainScale.SheerRate = Clamp( ((ABrush*)Actor)->MainScale.SheerRate + (FLOAT)(-MouseY) / 240.0, -4.0, 4.0 );
				}
			}
			break;
		case EM_BrushScale:
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
			NoteActorMovement( Level );
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->bSelected )
				{
					if( Actor->IsBrush() )
					{
						ABrush* Brush = Cast<ABrush>(Actor);
		   				Brush->Modify();
						Vector = Brush->MainScale.Scale * (1 + (FLOAT)(-MouseY) / 256.0);
						if( ScaleIsWithinBounds(&Vector,0.05f,400.0f) )
						{
							Brush->MainScale.Scale = Vector;
						}
					}
					if( Buttons&MOUSE_Alt )
					{
						Actor->Location *= (1 + (FLOAT)(-MouseY) / 256.0);
					}
				}
			}
			break;
		case EM_BrushStretch:
			if (!(Buttons&MOUSE_Ctrl))
				goto ViewportMove;
			NoteActorMovement( Level );
			CalcAxialMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->bSelected ) {
					if( Actor->IsBrush() )
					{
						ABrush* Brush = Cast<ABrush>(Actor);
						Brush->Modify();
						Vector = Brush->MainScale.Scale;
						Vector.X *= (1 + Delta.X / 256.0);
						Vector.Y *= (1 + Delta.Y / 256.0);
						Vector.Z *= (1 + Delta.Z / 256.0);
						if( ScaleIsWithinBounds( &Vector, 0.05f, 400.0f ) )
						{
							Brush->MainScale.Scale = Vector;
						}
					}
					if( Buttons&MOUSE_Alt )
					{
						Actor->Location.X *= (1 + Delta.X / 256.0);
						Actor->Location.Y *= (1 + Delta.Y / 256.0);
						Actor->Location.Z *= (1 + Delta.Z / 256.0);
					}
				}
			}
			break;
		case EM_BrushSnap:
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
			NoteActorMovement( Level );
			CalcAxialMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->IsBrush() && Actor->bSelected ) {
		   			((ABrush*)Actor)->Modify();
					Vector = ((ABrush*)Actor)->TempScale.Scale;
					Vector.X *= (1 + Delta.X / 400.0);
					Vector.Y *= (1 + Delta.Y / 400.0);
					Vector.Z *= (1 + Delta.Z / 400.0);
					if( ScaleIsWithinBounds(&Vector,0.05f,400.0f) )
					{
						((ABrush*)Actor)->TempScale.Scale = Vector;
						((ABrush*)Actor)->PostScale.Scale = Vector;
						if( Viewport->Actor->GetLevel()->Brush()->Brush->Polys->Element.Num()==0 )
							break;
						FBox Box = ((ABrush*)Actor)->Brush->GetRenderBoundingBox( Actor, 1 );

						SnapMin   = Box.Min; Constraints.Snap(SnapMin,FVector(0,0,0));
						DeltaMin  = ((ABrush*)Actor)->Location - SnapMin;
						DeltaFree = ((ABrush*)Actor)->Location - Box.Min;
						SnapMin.X = ((ABrush*)Actor)->PostScale.Scale.X * DeltaMin.X/DeltaFree.X;
						SnapMin.Y = ((ABrush*)Actor)->PostScale.Scale.Y * DeltaMin.Y/DeltaFree.Y;
						SnapMin.Z = ((ABrush*)Actor)->PostScale.Scale.Z * DeltaMin.Z/DeltaFree.Z;

						SnapMax   = Box.Max; Constraints.Snap(SnapMax,FVector(0,0,0));
						DeltaMax  = ((ABrush*)Actor)->Location - SnapMax;
						DeltaFree = ((ABrush*)Actor)->Location - Box.Max;
						SnapMax.X = ((ABrush*)Actor)->PostScale.Scale.X * DeltaMax.X/DeltaFree.X;
						SnapMax.Y = ((ABrush*)Actor)->PostScale.Scale.Y * DeltaMax.Y/DeltaFree.Y;
						SnapMax.Z = ((ABrush*)Actor)->PostScale.Scale.Z * DeltaMax.Z/DeltaFree.Z;

						// Pick, per axis being dragged, the scale that puts the
						// nearer extent on the grid.
						if( GForceXSnap || Delta.X!=0 )
						{
							GForceXSnap = 1;
							if( (SnapMin.X>0.05) &&
								((SnapMax.X<=0.05) ||
								(Abs(SnapMin.X-((ABrush*)Actor)->PostScale.Scale.X) < Abs(SnapMax.X-((ABrush*)Actor)->PostScale.Scale.X))))
								((ABrush*)Actor)->PostScale.Scale.X = SnapMin.X;
							else if( SnapMax.X>0.05 )
								((ABrush*)Actor)->PostScale.Scale.X = SnapMax.X;
						}
						if( GForceYSnap || Delta.Y!=0 )
						{
							GForceYSnap = 1;
							if( (SnapMin.Y>0.05) &&
								((SnapMax.Y<=0.05) ||
								(Abs(SnapMin.Y-((ABrush*)Actor)->PostScale.Scale.Y) < Abs(SnapMax.Y-((ABrush*)Actor)->PostScale.Scale.Y))))
								((ABrush*)Actor)->PostScale.Scale.Y = SnapMin.Y;
							else if( SnapMax.Y>0.05 )
								((ABrush*)Actor)->PostScale.Scale.Y = SnapMax.Y;
						}
						if( GForceZSnap || Delta.Z!=0 )
						{
							GForceZSnap = 1;
							if( (SnapMin.Z>0.05) &&
								((SnapMax.Z<=0.05) ||
								(Abs(SnapMin.Z-((ABrush*)Actor)->PostScale.Scale.Z) < Abs(SnapMax.Z-((ABrush*)Actor)->PostScale.Scale.Z))) )
								((ABrush*)Actor)->PostScale.Scale.Z = SnapMin.Z;
							else if( SnapMax.Z>0.05 )
								((ABrush*)Actor)->PostScale.Scale.Z = SnapMax.Z;
						}
					}
				}
			}
			break;
		case EM_TexturePan:
		{
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
			NoteTextureMovement( Level );
			if( Buttons == (MOUSE_Left | MOUSE_Right) )
			{
				// Both buttons scale, by powers of two.
				GFixScale += Fix(MouseY)/64;
				TempFloat = 1.0;
				Temp = Unfix(GFixScale);
				while( Temp>0 ) {TempFloat *= 0.5; Temp--;}
				while( Temp<0 ) {TempFloat *= 2.0; Temp++;}

				if( Buttons & MOUSE_Left  )	TempU = TempFloat; else TempU = 1.0;
				if( Buttons & MOUSE_Right ) TempV = TempFloat; else TempV = 1.0;

				if( TempU!=1.0 || TempV!=1.0 )
					polyTexScale(Viewport->Actor->GetLevel()->Model,TempU,0.0,0.0,TempV,0);
				GFixScale &= 0xffff;
			}
			else if( Buttons & MOUSE_Left )
			{
				GFixPanU += Fix(MouseX)/16;  GFixPanV += Fix(MouseY)/16;
				polyTexPan(Viewport->Actor->GetLevel()->Model,Unfix(GFixPanU),Unfix(0),0);
				GFixPanU &= 0xffff; GFixPanV &= 0xffff;
			}
			else
			{
				GFixPanU += Fix(MouseX)/16;  GFixPanV += Fix(MouseY)/16;
				polyTexPan(Viewport->Actor->GetLevel()->Model,Unfix(0),Unfix(GFixPanV),0);
				GFixPanU &= 0xffff; GFixPanV &= 0xffff;
			}
			break;
		}
		case EM_TextureRotate:
		{
			if( !(Buttons&MOUSE_Ctrl) )
				goto ViewportMove;
#line 1195
			check(OriginalUVectors.Num()==Viewport->Actor->GetLevel()->Model->Surfs.Num());
			check(OriginalVVectors.Num()==Viewport->Actor->GetLevel()->Model->Surfs.Num());
			NoteTextureMovement( Level );
			TextureAngle += (FLOAT)MouseX / 256.0;
			for( INT i=0; i<Viewport->Actor->GetLevel()->Model->Surfs.Num(); i++ )
			{
				FBspSurf* Surf = &Viewport->Actor->GetLevel()->Model->Surfs(i);
				if( Surf->PolyFlags & PF_Selected )
				{
					FVector U		=  Viewport->Actor->GetLevel()->Model->Vectors(OriginalUVectors(i));
					FVector V		=  Viewport->Actor->GetLevel()->Model->Vectors(OriginalVVectors(i));
					FVector* NewU	= &Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureU);
					FVector* NewV	= &Viewport->Actor->GetLevel()->Model->Vectors(Surf->vTextureV);
					*NewU			= U * appCos(TextureAngle) + V * appSin(TextureAngle);
					*NewV			= V * appCos(TextureAngle) - U * appSin(TextureAngle);
				}
			}
			break;
		}
		default:
			debugf( NAME_Warning, TEXT("Unknown editor mode %i"), Mode );
		case EM_ViewportZoom:
			ViewportMove:
			if( Buttons & (MOUSE_FirstHit | MOUSE_LastRelease | MOUSE_SetMode | MOUSE_ExitMode) )
			{
				Viewport->Actor->Velocity = FVector(0,0,0);
			}
			else
			{
				if( !(Buttons & MOUSE_Ctrl) && (Buttons & MOUSE_Alt) )
				{
					// The vertex being held.
					CalcFreeMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
					Delta *= 0.25*MovementSpeed;
				}
				else if( !(Buttons & (MOUSE_Ctrl | MOUSE_Shift) ) )
				{
					// The camera; dragging right in an orthographic view pans.
					Speed = 0.30*MovementSpeed;
					if( Viewport->IsOrtho() && Buttons==MOUSE_Right )
					{
						Buttons = MOUSE_Left;
						Speed   = 0.60*MovementSpeed;
					}
					CalcFreeMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
					Delta *= Speed;
				}
				else
				{
					// The selection.
					CalcMixedMoveRot( Viewport, MouseX, MouseY, Buttons, Delta, DeltaRot );
					Delta *= 0.25*MovementSpeed;
				}
				if( Mode==EM_ViewportZoom )
				{
					Delta = (Viewport->Actor->Velocity += Delta);
				}
				if( !(Buttons & MOUSE_Ctrl) && (Buttons & MOUSE_Alt) )
				{
					MoveVertex( Level, Delta, 1 );
				}
				else if( !(Buttons & (MOUSE_Ctrl | MOUSE_Shift) ) )
				{
					ViewportMoveRotWithPhysics( Viewport, Delta, DeltaRot );
				}
				else if( !((Buttons & MOUSE_Ctrl) && (Buttons & MOUSE_Alt) && C3DAdjustCommander( Level, MouseX )) )
				{
					// Ctrl+Alt turns a selected spline commander instead, if there is one.
					MoveActors( Level, Delta, DeltaRot, 1, (Buttons & MOUSE_Shift) ? Viewport->Actor : NULL );
				}
			}
			break;
	}
	if( Viewport->Actor->RendMap != REN_MeshView )
	{
		Viewport->Actor->Rotation = Viewport->Actor->ViewRotation;
		Viewport->Actor->GetLevel()->SetActorZone( Viewport->Actor, 0, 0 );
	}

	unguardf(( TEXT("(Mode=%i)"), Mode ));
}

//
// The mouse has moved to X, Y: a texture being viewed may want to know.
//
// FUNCTION: EDITOR 0x1025AB60
void UEditorEngine::MousePosition( UViewport* Viewport, DWORD Buttons, FLOAT X, FLOAT Y )
{
	guard(UEditorEngine::MousePosition);
	if( edcamMode(Viewport)==EM_TexView )
	{
		UTexture* Texture = (UTexture *)Viewport->MiscRes;
		X *= (FLOAT)Texture->USize/Viewport->SizeX;
		Y *= (FLOAT)Texture->VSize/Viewport->SizeY;
		if( X>=0 && X<Texture->USize && Y>=0 && Y<Texture->VSize )
			Texture->MousePosition( Buttons, X, Y );
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Keys.
-----------------------------------------------------------------------------*/

//
// A key pressed in a viewport. Returns whether it was used.
//
// FUNCTION: EDITOR 0x1025ACC0
INT UEditorEngine::Key( UViewport* Viewport, EInputKey Key )
{
	guard(UEditorEngine::Key);
	if( Viewport->Input->KeyDown(IK_Alt) )
	{
		// Alt and a number: the view's rendering mode.
		switch( Key )
		{
			case IK_1:	return Viewport->Exec( TEXT("RMODE 1"), *GLog );
			case IK_2:	return Viewport->Exec( TEXT("RMODE 2"), *GLog );
			case IK_3:	return Viewport->Exec( TEXT("RMODE 3"), *GLog );
			case IK_4:	return Viewport->Exec( TEXT("RMODE 4"), *GLog );
			case IK_5:	return Viewport->Exec( TEXT("RMODE 5"), *GLog );
			default:	break;
		}
	}
	if( UEngine::Key( Viewport, Key ) )
	{
		return 1;
	}
	else if( Viewport->Actor->RendMap==REN_TexView )
	{
		return 0;
	}
	else if( Viewport->Actor->RendMap==REN_TexBrowser )
	{
		// Q takes the current texture off every surface and polygon.
		if( appToUpper(Key)=='Q' && CurrentTexture )
		{
			debugf(TEXT("Removing texture %s from level"),CurrentTexture->GetFullName());
			for( TArray<AActor*>::TIterator ItA(Viewport->Actor->GetLevel()->Actors); ItA; ++ItA )
			{
				AActor* Actor = *ItA;
				if( Actor )
				{
					UModel* M = Actor->IsA(ALevelInfo::StaticClass()) ? Actor->GetLevel()->Model : Actor->Brush;
					if( M )
					{
						for( TArray<FBspSurf>::TIterator ItS(M->Surfs); ItS; ++ItS )
							if( ItS->Texture==CurrentTexture )
								ItS->Texture = NULL;
						if( M->Polys )
							for( TArray<FPoly>::TIterator ItP(M->Polys->Element); ItP; ++ItP )
								if( ItP->Texture==CurrentTexture )
									ItP->Texture = NULL;
					}
				}
			}
			RedrawLevel(NULL);
		}
		return 0;
	}
	else if( Viewport->Actor->RendMap==REN_MeshView )
	{
		return 0;
	}
	else if( Viewport->Input->KeyDown(IK_Shift) )
	{
		// Shift and a letter: selection commands.
		switch( appToUpper(Key) )
		{
			case 'A': Exec( TEXT("ACTOR SELECT ALL"), *GLog ); return 1;
			case 'B': Exec( TEXT("POLY SELECT MATCHING BRUSH"), *GLog ); return 1;
			case 'C': Exec( TEXT("POLY SELECT ADJACENT COPLANARS"), *GLog ); return 1;
			case 'D': Exec( TEXT("ACTOR DUPLICATE"), *GLog ); return 1;
			case 'F': Exec( TEXT("POLY SELECT ADJACENT FLOORS"), *GLog ); return 1;
			case 'G': Exec( TEXT("POLY SELECT MATCHING GROUPS"), *GLog ); return 1;
			case 'I': Exec( TEXT("POLY SELECT MATCHING ITEMS"), *GLog ); return 1;
			case 'J': Exec( TEXT("POLY SELECT ADJACENT ALL"), *GLog ); return 1;
			case 'M': Exec( TEXT("POLY SELECT MEMORY SET"), *GLog ); return 1;
			case 'N': Exec( TEXT("SELECT NONE"), *GLog ); return 1;
			case 'O': Exec( TEXT("POLY SELECT MEMORY INTERSECT"), *GLog ); return 1;
			case 'Q': Exec( TEXT("POLY SELECT REVERSE"), *GLog ); return 1;
			case 'R': Exec( TEXT("POLY SELECT MEMORY RECALL"), *GLog ); return 1;
			case 'S': Exec( TEXT("POLY SELECT ALL"), *GLog ); return 1;
			case 'T': Exec( TEXT("POLY SELECT MATCHING TEXTURE"), *GLog ); return 1;
			case 'U': Exec( TEXT("POLY SELECT MEMORY UNION"), *GLog ); return 1;
			case 'W': Exec( TEXT("POLY SELECT ADJACENT WALLS"), *GLog ); return 1;
			case 'Y': Exec( TEXT("POLY SELECT ADJACENT SLANTS"), *GLog ); return 1;
			case 'X': Exec( TEXT("POLY SELECT MEMORY XOR"), *GLog ); return 1;
			case 'Z': Exec( TEXT("SELECT NONE"), *GLog ); return 1;
			default: return 0;
		}
	}
	else if( Viewport->Input->KeyDown(IK_Shift) )
	{
		// Shift is tested a second time, so this branch is never taken and
		// none of it reaches the binary. It still shaped the code around it:
		// the compiler chose its registers with these statements in place.
		// Only its outline shows that way (a switch of four or more cases,
		// one writing twice through Viewport->Actor); the cases here are
		// stand-ins of that shape, not the original's.
		switch( appToUpper(Key) )
		{
			case 'A': MovementSpeed = 1; return 1;
			case 'D': MovementSpeed = 4; return 1;
			case 'N': MovementSpeed = 16; return 1;
			case 'Z': Viewport->Actor->ViewRotation.Yaw = 0; Viewport->Actor->ViewRotation.Roll = 0; return 1;
			default: return 0;
		}
	}
	else if( !Viewport->Input->KeyDown(IK_Alt) )
	{
		// Plain keys: deleting, speed and what the view shows.
		switch( appToUpper(Key) )
		{
			case IK_Delete: Exec( TEXT("ACTOR DELETE"), *GLog ); return 1;
			case '1': MovementSpeed = 1; return 1;
			case '2': MovementSpeed = 4; return 1;
			case '3': MovementSpeed = 16; return 1;
			case 'B': Viewport->Actor->ShowFlags ^= SHOW_Brush; return 1;
			case 'H': Viewport->Actor->ShowFlags ^= SHOW_Actors; return 1;
			case 'K': Viewport->Actor->ShowFlags ^= SHOW_Backdrop; return 1;
			case 'R': Viewport->Actor->ShowFlags ^= SHOW_PlayerCtrl; return 1;
			case 'P': Viewport->Actor->ShowFlags ^= SHOW_Paths; return 1;
			case 'W': Viewport->Actor->ShowFlags ^= SHOW_World; return 1;
			case 'J': Viewport->Actor->ShowFlags ^= 0x10000; return 1;
			case 'C': Exec( TEXT("CAMERA COPYPOS"), *GLog ); return 1;
			default: return 0;
		}
	}
	else
	{
		return 0;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	The texture browser.
-----------------------------------------------------------------------------*/

// FUNCTION: EDITOR 0x1025B560
void DrawViewerBackground( FSceneNode* Frame )
{
	guard(DrawViewerBackground);
	Frame->Viewport->Canvas->DrawPattern( GEditor->Bkgnd, 0, 0, Frame->X, Frame->Y, 1.0, 0.0, 0.0, NULL, 1.0, FPlane(.4,.4,.4,0), FPlane(0,0,0,0), 0 );
	unguard;
}

// Calibration only: VC6 orders some choices by a hash of the numbers it gives
// names, which repeats every 64 names, and an empty struct counts as eight.
// With 39 to 56 more names ahead of CompareTextures, DrawTextureBrowser (which
// hands it to the sort) clears esi on both paths after `Temp +=` as the
// original does, instead of once where they join. Names added after
// CompareTextures do not count, and nothing else in this file moves.
struct FTextureBrowserSymbolCount0 {};
struct FTextureBrowserSymbolCount1 {};
struct FTextureBrowserSymbolCount2 {};
struct FTextureBrowserSymbolCount3 {};
struct FTextureBrowserSymbolCount4 {};
struct FTextureBrowserSymbolCount5 {};

// Textures in name order.
// FUNCTION: EDITOR 0x1025B6A0
static QSORT_RETURN CDECL CompareTextures( UTexture** A, UTexture** B )
{
	return appStricmp( (*A)->GetName(), (*B)->GetName() );
}

//
// The textures of the package being browsed (or of all of them), in rows
// of tiles Misc1 wide, scrolled by Misc2.
//
// FUNCTION: EDITOR 0x1025B6F0
void DrawTextureBrowser( FSceneNode* Frame )
{
	guard(DrawTextureBrowser);
	UObject* Pkg = Frame->Viewport->MiscRes;
	if( Pkg && Frame->Viewport->Group!=NAME_None )
		Pkg = FindObject<UPackage>( Pkg, *Frame->Viewport->Group );

	FMemMark Mark(GMem);
	enum {MAX=16384};
	UTexture**  List    = new(GMem,MAX)UTexture*;
	INT			Size	= Frame->Viewport->Actor->Misc1;
	INT			PerRow	= Frame->X/Size;
	INT			Space	= (Frame->X - Size*PerRow)/(PerRow+1);
	INT			VSkip	= (Size>=64) ? 10 : 0;

	INT n = 0;
	for( TObjectIterator<UTexture> It; It && n<MAX; ++It )
		if( It->IsIn(Pkg) )
			List[n++] = *It;
	appQsort( &List[0], n, sizeof(UTexture*), (QSORT_COMPARE)CompareTextures );

	INT YL = Space+(Size+Space+VSkip)*((n+PerRow-1)/PerRow);
	if( YL > 0 )
	{
		INT YOfs = -((Frame->Viewport->Actor->Misc2*Frame->Y)/512);
		for( INT i=0; i<n; i++ )
		{
			UTexture* Texture = List[i];
			INT X = (Size+Space)*(i%PerRow);
			INT Y = (Size+Space+VSkip)*(i/PerRow)+YOfs;
			if( Y+Size+Space+VSkip>0 && Y<Frame->Y )
			{
				PUSH_HIT(Frame,HBrowserTexture(Texture));
				if( Texture==GEditor->CurrentTexture )
					Frame->Viewport->Canvas->DrawPattern( GEditor->BkgndHi, X+1, Y+1, Size+Space*2-2, Size+Space*2+VSkip-2, 1.0, 0.0, 0.0, NULL, 1.0, FPlane(1.,1.,1.,0), FPlane(0,0,0,0), 0 );
				FLOAT Scale=0.125;
				while( Texture->USize/Scale>Size || Texture->VSize/Scale>Size )
					Scale *= 2;
				Frame->Viewport->Canvas->DrawPattern( Texture, X+Space, Y+Space, Size, Size, Scale, X+Space, Y+Space, NULL, 1.0, FPlane(1.,1.,1.,0), FPlane(0,0,0,0), 0 );
				if( Size>=64 )
				{
					// Its name, and at the larger sizes its size.
					FString Temp = Texture->GetName();
					if( Size>=128 )
						Temp += FString::Printf( TEXT(" (%ix%i)"), Texture->USize, Texture->VSize );
					Frame->Viewport->Canvas->SetClip( X, Y+Size+1, Size, Frame->Y-Y-Size-1 );

					Frame->Viewport->Canvas->WrappedPrintf( Frame->Viewport->Canvas->MedFont, 1, TEXT("%s"), *Temp );
					Frame->Viewport->Canvas->SetClip( 0, 0, Frame->X, Frame->Y );
				}
				POP_HIT(Frame);
			}
		}
	}
	Mark.Pop();
	GLastScroll = Max(0,(512*(YL-Frame->Y))/Frame->Y);
	unguard;
}

/*-----------------------------------------------------------------------------
	Buttons.
-----------------------------------------------------------------------------*/

// The button that shows and hides the viewport's menu.
struct HMenuToggleButton : public HHitProxy
{
	// FUNCTION: EDITOR 0x1025E8A0
	void Click( const FHitCause& Cause )
	{
		Cause.Viewport->Actor->ShowFlags ^= SHOW_Menu;
		Cause.Viewport->UpdateWindowFrame();
	}
};

// The button that turns player controls on and off.
struct HPlayerControlButton : public HHitProxy
{
	// FUNCTION: EDITOR 0x1025E8E0
	void Click( const FHitCause& Cause )
	{
		Cause.Viewport->Actor->ShowFlags ^= SHOW_PlayerCtrl;
		Cause.Viewport->Logf( NAME_Log, TEXT("Player controls are %s"), (Cause.Viewport->Actor->ShowFlags&SHOW_PlayerCtrl) ? TEXT("On") : TEXT("Off") );
	}
};

// One button; returns how much room it took.
// FUNCTION: EDITOR 0x1025E960
static INT DrawButton( FSceneNode* Frame, UTexture* Texture, INT X, INT Y )
{
	guard(DrawButton);
	Frame->Viewport->Canvas->DrawIcon( Texture, X+0.5, Y+0.5, Texture->USize, Texture->VSize, NULL, 0.0, FPlane(0.9,0.9,0.9,0), FPlane(0,0,0,0), 0 );
	return Texture->USize+2;
	unguard;
}

// The row of buttons in a viewport's corner.
// FUNCTION: EDITOR 0x1025E6E0
static void DrawButtons( FSceneNode* Frame )
{
	guard(DrawButtons);
	INT ButtonX=2;

	PUSH_HIT(Frame,HMenuToggleButton());
	ButtonX += DrawButton( Frame, (Frame->Viewport->Actor->ShowFlags&SHOW_Menu) ? GEditor->MenuUp : GEditor->MenuDn, ButtonX, 2 );
	POP_HIT(Frame);

	PUSH_HIT(Frame,HPlayerControlButton());
	if( !Frame->Viewport->IsOrtho() )
		ButtonX += DrawButton( Frame, (Frame->Viewport->Actor->ShowFlags&SHOW_PlayerCtrl) ? GEditor->PlyrOn : GEditor->PlyrOff, ButtonX, 2 );
	POP_HIT(Frame);

	unguard;
}

/*-----------------------------------------------------------------------------
	Drawing a viewport.
-----------------------------------------------------------------------------*/

extern FLOAT EdClipZ;

// The engine's C3D helpers (C3DEngine.cpp, CTVE_Spline.cpp), called through
// their import thunks.
void C3DValidateMeshState( AActor* Actor );
void C3DReinitialiseIfNecessary( AActor* Actor );
void C3DGetAnimState( AActor* Actor );
void C3DUpdateSplineVisuals( UViewport* Viewport, FSceneNode* Frame );
void C3DDrawSplinePaths( UViewport* Viewport, FSceneNode* Frame );

//
// Draw a viewport: a texture, the texture browser, a mesh, or the level
// with its brushes, actors and their extras.
//
// FUNCTION: EDITOR 0x1025BFE0
void UEditorEngine::Draw( UViewport* Viewport, UBOOL Blit, BYTE* HitData, INT* HitCount )
{
	FVector			OriginalLocation;
	FRotator		OriginalRotation;
	DWORD			ShowFlags=0;
	guard(UEditorEngine::Draw);
	APlayerPawn* Actor = Viewport->Actor;
	ShowFlags = Actor->ShowFlags;

	// Lock, clearing the screen where nothing else will.
	DWORD LockFlags = 0;
	FPlane ScreenClear(0,0,0,0);
	if( Actor->RendMap==REN_MeshView )
	{
		LockFlags |= LOCKR_ClearScreen;
	}
	if(	Viewport->IsOrtho()
	||	Viewport->IsWire()
	|| !(Viewport->Actor->ShowFlags & SHOW_Backdrop) )
	{
		ScreenClear = Viewport->IsOrtho() ? C_OrthoBackground.Plane() : C_WireBackground.Plane();
		LockFlags |= LOCKR_ClearScreen;
	}
	if( !Viewport->Lock(FVector(.5,.5,.5),FVector(0,0,0),ScreenClear,LockFlags,HitData,HitCount) )
	{
		return;
	}

	FSceneNode* Frame = Render->CreateMasterFrame( Viewport, Viewport->Actor->Location, Viewport->Actor->ViewRotation, NULL );
	Render->PreRender( Frame );
	Viewport->Canvas->Update( Frame );
	switch( Actor->RendMap )
	{
		case REN_TexView:
		{
			guard(REN_TexView);
#line 1555
			check(Viewport->MiscRes!=NULL);
			Actor->bHiddenEd = 1;
			Actor->bHidden   = 1;
			UTexture* Texture = (UTexture*)Viewport->MiscRes;
			PUSH_HIT(Frame,HTextureView(Texture,Frame->X,Frame->Y));
			Viewport->Canvas->DrawIcon( Texture->Get(Viewport->CurrentTime), 0, 0, Frame->X, Frame->Y, NULL, 1.0, FPlane(1,1,1,0), FPlane(0,0,0,0), PF_TwoSided );
			POP_HIT(Frame);
			unguard;
			break;
		}
		case REN_TexBrowser:
		{
			guard(REN_TexBrowser);
			Actor->bHiddenEd = 1;
			Actor->bHidden   = 1;
			DrawViewerBackground( Frame );
			DrawTextureBrowser( Frame );
			unguard;
			break;
		}
		case REN_MeshView:
		{
			guard(REN_MeshView);
			FLOAT DeltaTime = Viewport->CurrentTime - Viewport->LastUpdateTime;

			// Keep the camera at its distance, looking at the mesh.
			FVector NewLocation = Viewport->Actor->ViewRotation.Vector() * (-Actor->Location.Size());
			if( FDist(Actor->Location, NewLocation) > 0.05 )
				Actor->Location = NewLocation;

			// The sequence chosen.
			UMesh* Mesh = (UMesh*)Viewport->MiscRes;
			if( Actor->Misc1 < Mesh->AnimSeqs.Num() )
				Actor->AnimSequence = Mesh->AnimSeqs( Actor->Misc1 ).Name;
			else
				Actor->AnimSequence = NAME_None;
			const FMeshAnimSeq* Seq = Mesh->GetAnimSeq( Actor->AnimSequence );

			// Turn slowly if asked.
			if( Actor->ShowFlags & SHOW_Brush )
				Actor->ViewRotation.Yaw += Clamp(DeltaTime,0.f,0.2f) * 8192.0;

			Frame->ComputeRenderCoords( Viewport->Actor->Location, Viewport->Actor->ViewRotation );
			PUSH_HIT(Frame,HCoords(Frame));

			// Pose the camera's own actor as the mesh.
			OriginalLocation		= Actor->Location;
			Actor->Location			= FVector(0,0,0);
			Actor->bHiddenEd		= 1;
			Actor->bHidden			= 1;
			Actor->bSelected        = 0;
			Actor->bMeshCurvy       = 0;
			Actor->DrawType			= DT_Mesh;
			Actor->Mesh				= Mesh;
			Actor->Region			= FPointRegion(NULL,INDEX_NONE,0);
			Actor->bCollideWorld	= 0;
			Actor->bCollideActors	= 0;
			Actor->AmbientGlow      = 255;

			// Animate it, or show the frame chosen.
			FLOAT NumFrames = Seq ? Seq->NumFrames : 1.0;
			if( ShowFlags & SHOW_Backdrop )
			{
				FLOAT Rate        = Seq ? Seq->Rate / NumFrames : 1.0;
				Actor->AnimFrame += Clamp(Rate*DeltaTime,0.f,1.f);
				Actor->AnimFrame -= appFloor(Actor->AnimFrame);
			}
			else Actor->AnimFrame = Actor->Misc2 / NumFrames;
			if     ( ShowFlags & SHOW_Frame  )	Viewport->Actor->RendMap = REN_Wire;
			else if( ShowFlags & SHOW_Coords )	Viewport->Actor->RendMap = REN_Polys;
			else								Viewport->Actor->RendMap = REN_PlainTex;

			// A C3D mesh needs its state brought up to date.
			if( !Actor->bDeleteMe && Actor->Mesh && Actor->Mesh->C3DMesh )
			{
				if( !Actor->C3DOurMeshState || !Actor->C3DOurMeshState->Unknown1CC )
					C3DValidateMeshState( Actor );
				C3DReinitialiseIfNecessary( Actor );
				C3DGetAnimState( Actor );
			}

			Render->DrawActor( Frame, Viewport->Actor );
			Viewport->Canvas->CurX = 4;
			Viewport->Canvas->CurY = Frame->Y-12;
			Viewport->Canvas->WrappedPrintf
			(
				Viewport->Canvas->MedFont,
				1,
				TEXT("%s, Seq %i, Frame %i"),
				Viewport->MiscRes->GetName(),
				Viewport->Actor->Misc1,
				(INT)(Actor->AnimFrame / NumFrames)
			);
			Viewport->Actor->RendMap = REN_MeshView;
			Actor->Location		   = OriginalLocation;
			Actor->DrawType		   = DT_None;
			POP_HIT(Frame);
			unguard;
			break;
		}
		default:
		{
			Actor->bHiddenEd = Viewport->IsOrtho();
			if
			(	Viewport->IsOrtho()
				||	Viewport->IsWire()
				|| !(Viewport->Actor->ShowFlags & SHOW_Backdrop) )
				DrawWireBackground( Frame );
			PUSH_HIT(Frame,HCoords(Frame));
			C3DUpdateSplineVisuals( Viewport, Frame );

			// The level, and its brushes.
			UBOOL bStaticBrushes = Viewport->IsWire() && (Viewport->Actor->ShowFlags & SHOW_World);
			UBOOL bMovingBrushes = (Viewport->Actor->ShowFlags & SHOW_MovingBrushes)!=0;
			UBOOL bActiveBrush   = (Viewport->Actor->ShowFlags & SHOW_Brush)!=0;
			if( !Viewport->IsWire() )
				Render->DrawWorld( Frame );
			if( bStaticBrushes || bMovingBrushes || bActiveBrush )
				DrawLevelBrushes( Frame, bStaticBrushes, bMovingBrushes, bActiveBrush );
			if( Viewport->Actor->ShowFlags & SHOW_Paths )
				Render->DrawPaths( Frame );
			C3DDrawSplinePaths( Viewport, Frame );

			// The actors' extras.
			for( INT iActor=0; iActor<Viewport->Actor->GetLevel()->Actors.Num(); iActor++ )
			{
				AActor* Actor = Viewport->Actor->GetLevel()->Actors(iActor);
				if
				(	Actor
				&&	!Actor->bDeleteMe
				&&	!Actor->bHiddenEd
				&&	(	(Viewport->Actor->ShowFlags & SHOW_Actors)
					||	!Actor->bHidden
					||	((Viewport->Actor->ShowFlags & SHOW_Paths) && Actor->GetClass()->IsChildOf(ANavigationPoint::StaticClass())) ) )
				{
					// Leave out what is beyond the far clipping plane.
					if( EdClipZ > 0.0 && !Frame->Viewport->IsOrtho() )
					{
						FVector	Temp = Actor->Location - Frame->Coords.Origin;
						Temp     = Temp.TransformVectorBy( Frame->Coords );
						FLOAT Z  = Temp.Z; if (Abs (Z)<0.01) Z+=0.02;
						if( Z < 1.0 || Z > EdClipZ )
							continue;
					}

					PUSH_HIT(Frame,HActor(Actor));
					if( Actor->Mesh && Actor->Mesh->C3DMesh )
					{
						if( !Actor->C3DOurMeshState || !Actor->C3DOurMeshState->Unknown1CC )
							C3DValidateMeshState( Actor );
						C3DReinitialiseIfNecessary( Actor );
						C3DGetAnimState( Actor );
					}

					// Lines to what its event triggers.
					if( Actor->Event!=NAME_None && (Viewport->Actor->ShowFlags & 0x10000) )
					{
						for( INT iOther=0; iOther<Viewport->Actor->GetLevel()->Actors.Num(); iOther++ )
						{
							AActor* OtherActor = Viewport->Actor->GetLevel()->Actors( iOther );
							if
							(	(OtherActor)
							&&	(OtherActor->Tag == Actor->Event)
							&&	(GIsEditor ? !Actor->bHiddenEd : !Actor->bHidden)
							&&  (!Actor->bOnlyOwnerSee || Actor->IsOwnedBy(Viewport->Actor))
							&&	(!Actor->IsOwnedBy(Frame->Viewport->Actor) || !Actor->bOwnerNoSee || (Actor->IsOwnedBy(Frame->Viewport->Actor) && Frame->Viewport->Actor->bBehindView)) )
							{
								Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, Actor->Location, OtherActor->Location );
							}
						}
					}

					// Its radii, when selected.
					if( Viewport->IsOrtho() && (Viewport->Actor->ShowFlags & SHOW_ActorRadii) && Actor->bSelected )
					{
						if( !Actor->IsBrush() )
						{
							if( Actor->bCollideActors && Viewport->Actor->RendMap==REN_OrthXY )
								Render->DrawCircle( Frame, C_ActorArrow.Plane(), LINE_None, Actor->Location, Actor->CollisionRadius );
							FVector Ext(Actor->CollisionRadius,Actor->CollisionRadius,Actor->CollisionHeight);
							FVector Min(Actor->Location - Ext);
							FVector Max(Actor->Location + Ext);
							if( Actor->bCollideActors && Viewport->Actor->RendMap!=REN_OrthXY )
								Render->DrawBox( Frame, C_ActorArrow.Plane(), LINE_Transparent, Min, Max );
						}
						else if( Actor->IsBrush() && !Actor->bStatic )
						{
							FBox Box = Actor->GetPrimitive()->GetRenderBoundingBox( Actor, 0 );
							Render->DrawBox( Frame, C_ActorArrow.Plane(), LINE_Transparent, Box.Min, Box.Max );
						}
						if( Actor->LightType!=LT_None && Actor->bSelected && GIsEditor && Actor->LightBrightness && Actor->LightRadius )
							Render->DrawCircle( Frame, C_ActorArrow.Plane(), LINE_None, Actor->Location, Actor->WorldLightRadius() );
						if( Actor->LightType!=LT_None && Actor->bSelected && GIsEditor && Actor->VolumeBrightness && Actor->VolumeRadius )
							Render->DrawCircle( Frame, C_Mover.Plane(), LINE_None, Actor->Location, Actor->WorldVolumetricRadius() );
						if( Actor->AmbientSound && Actor->bSelected && GIsEditor )
							Render->DrawCircle( Frame, C_GroundHighlight.Plane(), LINE_None, Actor->Location, Actor->WorldSoundRadius() );
						if( Actor->bSelected && GIsEditor && Actor->IsA(ASpecialEvent::StaticClass()) && Cast<ASpecialEvent>(Actor)->Sound )
							Render->DrawCircle( Frame, C_GroundHighlight.Plane(), LINE_None, Actor->Location, Actor->WorldSoundRadius() );
					}

					// Which way it faces.
					if
					(	Viewport->IsOrtho()
					&&	Actor->bDirectional
					&&	(Cast<ACamera>(Actor) || Actor->bSelected) )
					{
						PUSH_HIT(Frame,HActor(Actor));
						FVector V = Actor->Location, A(0,0,0), B(0,0,0);
						FCoords C = GMath.UnitCoords / Actor->Rotation;
						Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, V + C.XAxis * 48, V );
						Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, V + C.XAxis * 48, V + C.XAxis * 16 + C.YAxis * 16 );
						Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, V + C.XAxis * 48, V + C.XAxis * 16 - C.YAxis * 16 );
						Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, V + C.XAxis * 48, V + C.XAxis * 16 + C.ZAxis * 16 );
						Viewport->RenDev->Draw3DLine( Frame, C_ActorArrow.Plane(), LINE_None, V + C.XAxis * 48, V + C.XAxis * 16 - C.ZAxis * 16 );
						POP_HIT(Frame);
					}
					POP_HIT(Frame);

					if( Viewport->IsWire() || (!Viewport->IsOrtho() && !(Viewport->Actor->ShowFlags & SHOW_World)) )
						Render->DrawActor( Frame, Actor );
				}
			}

			// The pivot.
			if( (Viewport->Actor->ShowFlags & SHOW_Actors) && GPivotShown )
			{
				FLOAT X, Y;
				FVector Location = GSnappedLocation;
				if( Render->Project( Frame, Location, X, Y, NULL ) )
				{
					PUSH_HIT(Frame,HGlobalPivot(Location));
					Viewport->RenDev->Draw2DPoint( Frame, C_BrushWire.Plane(), LINE_None, X-1, Y-1, X+1, Y+1, Location.Z );
					Viewport->RenDev->Draw2DPoint( Frame, C_BrushWire.Plane(), LINE_None, X,   Y-4, X,   Y+4, Location.Z );
					Viewport->RenDev->Draw2DPoint( Frame, C_BrushWire.Plane(), LINE_None, X-4, Y,   X+4, Y,   Location.Z );
					POP_HIT(Frame);
				}
			}
			if( !(Viewport->Actor->ShowFlags & SHOW_NoButtons) && !Viewport->IsFullscreen() )
				DrawButtons( Frame );
			POP_HIT(Frame);
			break;
		}
	}
	Render->PostRender( Frame );
	Viewport->Unlock( Blit );
	Render->FinishMasterFrame();
	unguardf(( TEXT("(Cam=%s,Flags=%i"), Viewport->GetName(), ShowFlags ));
}

/*-----------------------------------------------------------------------------
	Clicking.
-----------------------------------------------------------------------------*/

//
// A click at MouseX, MouseY: draw what is under it for hit testing, and
// pass whatever was hit to the editor's hit observer. C and a left click
// add the current class at the camera; S and a left click add a spline at
// the first selected actor with a mesh.
//
// FUNCTION: EDITOR 0x1025EAA0
void UEditorEngine::Click( UViewport* Viewport, DWORD Buttons, FLOAT MouseX, FLOAT MouseY )
{
	guard(UEditorEngine::Click);

	if( Buttons & MOUSE_Left )
	{
		if( Viewport->Input->KeyDown(IK_C) )
		{
			UClass* Class = GEditor->CurrentClass;
			if( Class )
			{
				TCHAR Cmd[256];
				appSprintf( Cmd, TEXT("ACTOR ADDATCAMERA CLASS=%s"), Class->GetName() );
				GEditor->Exec( Cmd, *GLog );
			}
			return;
		}
		else if( Viewport->Input->KeyDown(IK_S) )
		{
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->bSelected && Actor->Mesh )
				{
					TCHAR Cmd[256];
					appSprintf( Cmd, TEXT("ACTOR ADDSPLINEATACTOR CLASS=CTVE_SPLINE"), GEditor->CurrentClass->GetName() );
					GEditor->Exec( Cmd, *GLog );
					return;
				}
			}
		}
	}

	// Draw the few pixels about the click for their hit proxies.
	Viewport->HitX  = Clamp(appFloor(MouseX)-2,0,Viewport->SizeX);
	Viewport->HitY  = Clamp(appFloor(MouseY)-2,0,Viewport->SizeY);
	Viewport->HitXL = Clamp(appFloor(MouseX)+3,0,Viewport->SizeX) - Viewport->HitX;
	Viewport->HitYL = Clamp(appFloor(MouseY)+3,0,Viewport->SizeY) - Viewport->HitY;
	BYTE HitData[1024];
	INT HitCount=ARRAY_COUNT(HitData);
	Draw( Viewport, 0, HitData, &HitCount );

	if( Viewport->Input->KeyDown(IK_Shift) )
		Buttons |= MOUSE_Shift;
	if( Viewport->Input->KeyDown(IK_Ctrl) )
		Buttons |= MOUSE_Ctrl;
	if( Viewport->Input->KeyDown(IK_Alt) )
		Buttons |= MOUSE_Alt;

	FEditorHitObserver Observer;
	Viewport->ExecuteHits( FHitCause(&Observer,Viewport,Buttons,MouseX,MouseY), HitData, HitCount );
	unguard;
}

/*-----------------------------------------------------------------------------
	Editor modes.
-----------------------------------------------------------------------------*/

//
// Change mode, letting each viewport leave the old one and enter the new.
//
// FUNCTION: EDITOR 0x1025EE10
void UEditorEngine::edcamSetMode( int InMode )
{
	guard(UEditorEngine::edcamSetMode);
	if( Mode != EM_None )
		for( INT i=0; i<Client->Viewports.Num(); i++ )
			MouseDelta( Client->Viewports(i), MOUSE_ExitMode, 0, 0 );
	Mode = InMode;
	if( Mode != EM_None )
		for( INT i=0; i<Client->Viewports.Num(); i++ )
			MouseDelta( Client->Viewports(i), MOUSE_SetMode, 0, 0 );
	unguard;
}

//
// The mode a viewport is in: texture and mesh views have their own.
//
// FUNCTION: EDITOR 0x1025EF20
int UEditorEngine::edcamMode( UViewport* Viewport )
{
	guard(UEditorEngine::edcamMode);
#line 1978
	check(Viewport);
	check(Viewport->Actor);
	switch( Viewport->Actor->RendMap )
	{
		case REN_TexView:    return EM_TexView;
		case REN_TexBrowser: return EM_TexBrowser;
		case REN_MeshView:   return EM_MeshView;
	}
	return Mode;
	unguard;
}

/*-----------------------------------------------------------------------------
	Selection.
-----------------------------------------------------------------------------*/

//
// The selection has changed: tell the front end, and put the pivot on a
// lone selected actor.
//
// FUNCTION: EDITOR 0x1025F080
void UEditorEngine::NoteSelectionChange( ULevel* Level )
{
	guard(UEditorEngine::NoteSelectionChange);
	EdCallback( 21, 0 );

	INT Count=0;
	AActor* SingleActor=NULL;
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		if( Level->Actors(i) && Level->Actors(i)->bSelected )
		{
			SingleActor=Level->Actors(i);
			Count++;
		}
	}
	if( Count==0 ) ResetPivot();
	else if( Count==1 ) SetPivot( SingleActor->Location, 0, 0 );

	UpdatePropertiesWindows();
	unguard;
}

//
// Deselect every actor and surface.
//
// FUNCTION: EDITOR 0x1025F1B0
void UEditorEngine::SelectNone( ULevel *Level, UBOOL Notify )
{
	guard(UEditorEngine::SelectNone);
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* Actor = Level->Actors(i);
		if( Actor && Actor->bSelected )
		{
			Actor->Modify();
			Actor->bSelected = 0;
		}
	}
	for( i=0; i<Level->Model->Surfs.Num(); i++ )
	{
		FBspSurf& Surf = Level->Model->Surfs(i);
		if( Surf.PolyFlags & PF_Selected )
		{
			Level->Model->ModifySurf( i, 0 );
			Surf.PolyFlags &= ~PF_Selected;
		}
	}
	if( Notify )
		NoteSelectionChange( Level );
	unguard;
}

/*-----------------------------------------------------------------------------
	The Ed topic: the texture browser's scroll range and the current texture.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("Ed"),EdTopicHandler);

// FUNCTION: EDITOR 0x1025F310
void EdTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(EdTopicHandler::Get);
	if		(!appStricmp(Item,TEXT("LASTSCROLL")))	Ar.Logf(TEXT("%i"),GLastScroll);
	else if (!appStricmp(Item,TEXT("CURTEX")))		Ar.Log(GEditor->CurrentTexture ? GEditor->CurrentTexture->GetName() : TEXT("None"));
	unguard;
}

// FUNCTION: EDITOR 0x1025F470
void EdTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{}
