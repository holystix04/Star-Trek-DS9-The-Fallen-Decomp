#define EDITOR_API DLL_EXPORT
#include "Editor.h"
#include "EditorEngine.h"
#include "UnRender.h"

#pragma optimize("", off)

enum { EM_BrushSnap=18 };

// FUNCTION: EDITOR 0x10277C60
void UEditorEngine::DrawFPoly( FSceneNode* Frame, FPoly* Poly, FPlane Color, DWORD LineFlags )
{
	guard(UEditorEngine::DrawFPoly);
	FVector* Current = Poly->Vertex;
	FVector* Previous = &Poly->Vertex[Poly->NumVertices-1];
	for( INT Index=0; Index<Poly->NumVertices; Index++ )
	{
		if( (Poly->PolyFlags & PF_NotSolid) || Current->X>=Previous->X )
			Frame->Viewport->RenDev->Draw3DLine(Frame,Color,LineFlags,*Current,*Previous);
		Previous = Current++;
	}
	unguard;
}

// FUNCTION: EDITOR 0x10277E10
void UEditorEngine::DrawBoundingBox( FSceneNode* Frame, FBox* Bounds, AActor* Actor )
{
	guard(UEditorEngine::DrawBoundingBox);
	FVector B[2], P, Q;
	FLOAT SX, SY;
	INT i, j, k;
	B[0] = Bounds->Min;
	B[1] = Bounds->Max;
	for( i=0; i<2; i++ )
		for( j=0; j<2; j++ )
		{
			P.X = B[i].X;
			Q.X = B[i].X;
			P.Y = B[j].Y;
			Q.Y = B[j].Y;
			P.Z = B[0].Z;
			Q.Z = B[1].Z;
			Frame->Viewport->RenDev->Draw3DLine(Frame,C_ScaleBox.Plane(),LINE_Transparent,P,Q);

			P.Y = B[i].Y;
			Q.Y = B[i].Y;
			P.Z = B[j].Z;
			Q.Z = B[j].Z;
			P.X = B[0].X;
			Q.X = B[1].X;
			Frame->Viewport->RenDev->Draw3DLine(Frame,C_ScaleBox.Plane(),LINE_Transparent,P,Q);

			P.Z = B[i].Z;
			Q.Z = B[i].Z;
			P.X = B[j].X;
			Q.X = B[j].X;
			P.Y = B[0].Y;
			Q.Y = B[1].Y;
			Frame->Viewport->RenDev->Draw3DLine(Frame,C_ScaleBox.Plane(),LINE_Transparent,P,Q);
		}
	for( i=0; i<2; i++ )
		for( j=0; j<2; j++ )
			for( k=0; k<2; k++ )
			{
				P.X = B[i].X;
				P.Y = B[j].Y;
				P.Z = B[k].Z;
				if( Render->Project(Frame,P,SX,SY,NULL) )
				{
					if( Actor )
						PUSH_HIT(Frame,HBrushVertex(CastChecked<ABrush>(Actor),P));
					Frame->Viewport->RenDev->Draw2DPoint(Frame,C_ScaleBoxHi.Plane(),LINE_None,SX-1,SY-1,SX+1,SY+1,P.Z);
					if( Actor )
						POP_HIT(Frame);
				}
			}
	unguard;
}

// GLOBAL: EDITOR 0x103CB65C
FLOAT EdClipZ = 0.0f;

// FUNCTION: EDITOR 0x10278610
void UEditorEngine::SetZClipping()
{
	guard(UEditorEngine::SetZClipping);
	if( EdClipZ>0.0 )
	{
		ResetZClipping();
		return;
	}

	ABrush* Actor = Level->Brush();
	UModel* Brush = Actor->Brush;
	FSceneNode* Frame = NULL;
	for( INT i=0; i<Client->Viewports.Num(); i++ )
	{
		UViewport* Viewport = Client->Viewports(i);
		if( Viewport && !Viewport->IsOrtho() && Viewport->IsWire() )
		{
			Frame = Render->CreateMasterFrame(Viewport,Viewport->Actor->Location,Viewport->Actor->ViewRotation,NULL);
			break;
		}
	}
	if( Frame )
	{
		FBox Box = Brush->GetRenderBoundingBox(Actor,0);
		FVector Temp = Box.Max - Frame->Coords.Origin;
		Temp = Temp.TransformVectorBy(Frame->Coords);
		if( Temp.Z>1.0 )
			EdClipZ = Temp.Z;
		Render->FinishMasterFrame();
	}
	unguard;
}

// FUNCTION: EDITOR 0x10278BA0
void UEditorEngine::ResetZClipping()
{
	EdClipZ = 0.0f;
}

// FUNCTION: EDITOR 0x10278BC0
void UEditorEngine::DrawLevelBrush( FSceneNode* Frame, ABrush* Actor, UBOOL bStatic, UBOOL bDynamic, UBOOL bActive )
{
	guard(UEditorEngine::DrawLevelBrush);
	UModel* Brush = Actor->Brush;
#line 148
	check(Brush);

	if( Actor==Level->Brush() )
	{
		if( !bActive )
			return;
	}
	else if( Actor->IsMovingBrush() )
	{
		if( !bDynamic )
			return;
	}
	else if( Actor->IsStaticBrush() )
	{
		if( !bStatic )
			return;
	}
	if( Actor->bHiddenEd )
		return;

	FScreenBounds Bounds;
	FBox Box = Brush->GetRenderBoundingBox(Actor,0);
	if( EdClipZ>0.0 && !Frame->Viewport->IsOrtho() )
	{
		FVector Temp = Box.Max - Frame->Coords.Origin;
		Temp = Temp.TransformVectorBy(Frame->Coords);
		FLOAT Z = Temp.Z;
		if( Abs(Z)<0.01 )
			Z += 0.02;
		if( Z<1.0 || Z>EdClipZ )
			return;
	}
	if( !Render->BoundVisible(Frame,&Box,NULL,Bounds) )
		return;

	FPlane WireColor(0,0,0,0);
	DWORD LineFlags = LINE_None;
	UBOOL bDrawPivot = 0;
	UBOOL bDrawVertices = 0;
	UBOOL bDrawSelected = 0;
	if( Actor==Level->Brush() )
	{
		WireColor = C_BrushWire.Plane();
		LineFlags |= LINE_Transparent;
		bDrawPivot = 1;
		bDrawVertices = 1;
		bDrawSelected = Actor->bSelected;
		if( GEditor->Mode==EM_BrushSnap )
		{
			FBox Box = Frame->Viewport->Actor->GetLevel()->Brush()->Brush->GetRenderBoundingBox(
				Frame->Viewport->Actor->GetLevel()->Brush(),1);
			DrawBoundingBox(Frame,&Box,Frame->Viewport->Actor->GetLevel()->Brush());
		}
		PUSH_HIT(Frame,HActor(Actor));
	}
	else if( Actor->IsMovingBrush() )
	{
		WireColor = C_Mover.Plane();
		bDrawPivot = Actor->bSelected;
		bDrawVertices = Actor->bSelected;
		bDrawSelected = Actor->bSelected;
		PUSH_HIT(Frame,HActor(Actor));
	}
	else if( Actor->IsStaticBrush() )
	{
		WireColor = Actor->bColored ? Actor->BrushColor.Plane()
			: Actor->CsgOper==CSG_Subtract ? C_SubtractWire.Plane()
			: Actor->CsgOper!=CSG_Add ? C_GreyWire.Plane()
			: Actor->PolyFlags&PF_Portal ? C_SemiSolidWire.Plane()
			: Actor->PolyFlags&PF_NotSolid ? C_NonSolidWire.Plane()
			: Actor->PolyFlags&PF_Semisolid ? C_ScaleBoxHi.Plane()
			: C_AddWire.Plane();
		bDrawPivot = Actor->bSelected;
		bDrawVertices = Actor->bSelected;
		bDrawSelected = Actor->bSelected;
		PUSH_HIT(Frame,HActor(Actor));
	}

	FMemMark Mark(GMem);
	FPoly* TransformedEdPolys = new(GMem,Brush->Polys->Element.Num()) FPoly;
	FVector Vertex, *VertPtr, *V1;
	FLOAT X, Y;
	FPlane DrawColor, VertexColor, PivColor;
	FVector Location = Actor->Location;
	FRotator Rotation = Actor->Rotation;
	FCoords Coords = GMath.UnitCoords * Actor->PostScale * Rotation * Actor->MainScale;
	Coords.Origin = Frame->Coords.Origin;

	DrawColor = WireColor * (bDrawSelected ? 1.0 : 0.5);
	VertexColor = WireColor * 1.2f;
	PivColor = WireColor;
	INT NumTransformed = 0;
	FPoly* EdPoly = TransformedEdPolys;
	for( INT i=0; i<Brush->Polys->Element.Num(); i++ )
	{
		*EdPoly = Brush->Polys->Element(i);
		EdPoly->Normal = EdPoly->Normal.TransformVectorBy(Coords);
		if( !Frame->Viewport->IsOrtho() || Frame->Viewport->Actor->OrthoZoom<ORTHO_LOW_DETAIL
			|| (EdPoly->PolyFlags&PF_NotSolid) || (Frame->Coords.ZAxis|EdPoly->Normal)!=0.0 )
		{
			VertPtr = EdPoly->Vertex;
			for( INT j=0; j<EdPoly->NumVertices; j++ )
				*VertPtr++ = (*VertPtr-Actor->PrePivot).TransformVectorBy(Coords)+Location;
			DrawFPoly(Frame,EdPoly,DrawColor,LineFlags);
			NumTransformed++;
			EdPoly++;
		}
	}
	POP_HIT(Frame);

	if( bDrawVertices && Brush->Polys->Element.Num()>0 )
	{
		for( INT i=0; i<NumTransformed; i++ )
		{
			EdPoly = &TransformedEdPolys[i];
			V1 = EdPoly->Vertex;
			for( INT j=0; j<EdPoly->NumVertices; j++, V1++ )
			{
				if( Render->Project(Frame,*V1,X,Y,NULL) )
				{
					PUSH_HIT(Frame,HBrushVertex(Actor,EdPoly->Vertex[j]));
					Frame->Viewport->RenDev->Draw2DPoint(Frame,VertexColor,LINE_None,X-1,Y-1,X+1,Y+1,V1->Z);
					POP_HIT(Frame);
				}
			}
		}

		Vertex = -Actor->PrePivot.TransformVectorBy(Coords)+Location;
		if( Render->Project(Frame,Vertex,X,Y,NULL) )
		{
			PUSH_HIT(Frame,HBrushVertex(Actor,Vertex));
			Frame->Viewport->RenDev->Draw2DPoint(Frame,VertexColor,LINE_None,X-1,Y-1,X+1,Y+1,Vertex.Z);
			POP_HIT(Frame);
		}
	}
	Mark.Pop();
	unguard;
}

// FUNCTION: EDITOR 0x1027B9F0
void UEditorEngine::DrawLevelBrushes( FSceneNode* Frame, UBOOL bStatic, UBOOL bDynamic, UBOOL bActive )
{
	guard(UEditorEngine::DrawLevelBrushes);
	ULevel* Level = Frame->Viewport->Actor->GetLevel();
	for( DWORD bStaticPass=0; bStaticPass<2; bStaticPass++ )
	{
		for( INT iActor=1; iActor<Level->Actors.Num(); iActor++ )
		{
			AActor* Actor = Level->Actors(iActor);
			if( Actor && Actor->IsBrush() && Actor->bStatic!=bStaticPass )
				DrawLevelBrush(Frame,(ABrush*)Actor,bStatic,bDynamic,bActive);
		}
		DrawLevelBrush(Frame,Level->Brush(),bStatic,bDynamic,bActive);
	}
	unguard;
}

// FUNCTION: EDITOR 0x1027BCC0
void UEditorEngine::DrawGridSection( FSceneNode* Frame, INT ViewportLocX, INT ViewportSXR,
	INT ViewportGridY, FVector* A, FVector* B, FLOAT* AX, FLOAT* BX, INT AlphaCase )
{
	guard(UEditorEngine::DrawGridSection);
	if( !ViewportGridY )
		return;
#line 363
	check(Frame->Viewport->IsOrtho());

	FLOAT Start = (INT)((ViewportLocX-(ViewportSXR>>1)*Frame->Zoom)/ViewportGridY)-1.0;
	FLOAT End = (INT)((ViewportLocX+(ViewportSXR>>1)*Frame->Zoom)/ViewportGridY)+1.0;
	INT Dist = (INT)(Frame->X*Frame->Zoom/ViewportGridY);
	FLOAT Alpha;
	INT IncBits = 0;
	if( Dist+Dist>=Frame->X/4 )
	{
		while( (Dist>>IncBits)>=Frame->X/4 )
			IncBits++;
		Alpha = 2-2*(FLOAT)Dist/(FLOAT)((1<<IncBits)*Frame->X/4);
	}
	else
		Alpha = 1.0;

	INT iStart = Max((INT)Start,-32768/ViewportGridY)>>IncBits;
	INT iEnd = Min((INT)End,32768/ViewportGridY)>>IncBits;
	for( INT i=iStart; i<iEnd; i++ )
	{
		*AX = (i*ViewportGridY)<<IncBits;
		*BX = (i*ViewportGridY)<<IncBits;
		if( (i&1)!=AlphaCase )
		{
			FPlane Background = C_OrthoBackground.Plane();
			FPlane Grid = FPlane(0.5f,0.5f,0.5f,0.0f);
			FPlane Color = Background+(Grid-Background)*(((i<<IncBits)&7) ? 0.5 : 1.0);
			if( i&1 )
				Color = Background+(Color-Background)*Alpha;
			Frame->Viewport->RenDev->Draw3DLine(Frame,Color,LINE_None,*A,*B);
		}
	}
	unguard;
}

#define DRAW_WORLD_BOX( Flags ) \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B1,B2); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B3,B4); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B5,B6); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B7,B8); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B1,B3); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B5,B7); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B2,B4); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B6,B8); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B1,B5); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B2,B6); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B3,B7); \
	Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),Flags,B4,B8);

// FUNCTION: EDITOR 0x1027C730
void UEditorEngine::DrawWireBackground( FSceneNode* Frame )
{
	guard(UEditorEngine::DrawWireBackground);
	FVector V;
	Render->Deproject(Frame,Frame->Viewport->HitX+Frame->Viewport->HitXL/2,
		Frame->Viewport->HitY+Frame->Viewport->HitYL/2,V);
	PUSH_HIT(Frame,HBackdrop(V));
	POP_HIT_FORCE(Frame);

	FVector Origin = Frame->Coords.Origin;
	FVector B1(32768.0,32767.0,32767.0);
	FVector B2(-32768.0,32767.0,32767.0);
	FVector B3(32768.0,-32767.0,32767.0);
	FVector B4(-32768.0,-32767.0,32767.0);
	FVector B5(32768.0,32767.0,-32767.0);
	FVector B6(-32768.0,32767.0,-32767.0);
	FVector B7(32768.0,-32767.0,-32767.0);
	FVector B8(-32768.0,-32767.0,-32767.0);
	FVector A, B;
	INT i, j;

	if( Frame->Viewport->IsOrtho() )
	{
		if( Frame->Viewport->Actor->ShowFlags & SHOW_Frame )
		{
			for( INT AlphaCase=0; AlphaCase<=1; AlphaCase++ )
			{
				if( Frame->Viewport->Actor->RendMap==REN_OrthXY )
				{
					A.Y = 32767.0; A.Z = 0.0;
					B.Y = -32767.0; B.Z = 0.0;
					DrawGridSection(Frame,Origin.X,Frame->X,GEditor->Constraints.GridSize.X,&A,&B,&A.X,&B.X,AlphaCase);

					A.X = 32767.0; A.Z = 0.0;
					B.X = -32767.0; B.Z = 0.0;
					DrawGridSection(Frame,Origin.Y,Frame->Y,GEditor->Constraints.GridSize.Y,&A,&B,&A.Y,&B.Y,AlphaCase);
				}
				else if( Frame->Viewport->Actor->RendMap==REN_OrthXZ )
				{
					A.Z = 32767.0; A.Y = 0.0;
					B.Z = -32767.0; B.Y = 0.0;
					DrawGridSection(Frame,Origin.X,Frame->X,GEditor->Constraints.GridSize.X,&A,&B,&A.X,&B.X,AlphaCase);

					A.X = 32767.0; A.Y = 0.0;
					B.X = -32767.0; B.Y = 0.0;
					DrawGridSection(Frame,Origin.Z,Frame->Y,GEditor->Constraints.GridSize.Z,&A,&B,&A.Z,&B.Z,AlphaCase);
				}
				else if( Frame->Viewport->Actor->RendMap==REN_OrthYZ )
				{
					A.Z = 32767.0; A.X = 0.0;
					B.Z = -32767.0; B.X = 0.0;
					DrawGridSection(Frame,Origin.Y,Frame->X,GEditor->Constraints.GridSize.Y,&A,&B,&A.Y,&B.Y,AlphaCase);

					A.Y = 32767.0; A.X = 0.0;
					B.Y = -32767.0; B.X = 0.0;
					DrawGridSection(Frame,Origin.Z,Frame->Y,GEditor->Constraints.GridSize.Z,&A,&B,&A.Z,&B.Z,AlphaCase);
				}
			}

			FPlane Color = Frame->Viewport->IsOrtho() ? C_WireGridAxis.Plane() : C_GroundHighlight.Plane();
			A.X = 32767.0; A.Y = 0; A.Z = 0;
			B.X = -32767.0; B.Y = 0; B.Z = 0;
			Frame->Viewport->RenDev->Draw3DLine(Frame,Color,LINE_None,A,B);
			A.X = 0; A.Y = 32767.0; A.Z = 0;
			B.X = 0; B.Y = -32767.0; B.Z = 0;
			Frame->Viewport->RenDev->Draw3DLine(Frame,Color,LINE_None,A,B);
			A.X = 0; A.Y = 0; A.Z = 32767.0;
			B.X = 0; B.Y = 0; B.Z = -32767.0;
			Frame->Viewport->RenDev->Draw3DLine(Frame,Color,LINE_None,A,B);
		}

		DRAW_WORLD_BOX(LINE_Transparent);
	}
	else if( (Frame->Viewport->Actor->ShowFlags & SHOW_Frame) && !(Frame->Viewport->Actor->ShowFlags & SHOW_Backdrop) )
	{
		Frame->Viewport->RenDev->Draw3DLine(Frame,C_WorldBox.Plane(),LINE_DepthCued,B1,B2);
		DRAW_WORLD_BOX(LINE_DepthCued);

		j = (63-1)/2;
		for( i=0; i<63; i++ )
		{
			A.X = 32767.0*(-1.0+2.0*i/(63-1));
			B.X = A.X;
			A.Y = 32767; B.Y = -32767.0;
			A.Z = 0.0; B.Z = 0.0;
			Frame->Viewport->RenDev->Draw3DLine(Frame,i==j ? C_GroundHighlight.Plane() : C_GroundPlane.Plane(),LINE_DepthCued,A,B);

			A.Y = A.X; B.Y = B.X;
			A.X = 32767.0; B.X = -32767.0;
			Frame->Viewport->RenDev->Draw3DLine(Frame,i==j ? C_GroundHighlight.Plane() : C_GroundPlane.Plane(),LINE_DepthCued,A,B);
		}
	}
	unguard;
}

#undef DRAW_WORLD_BOX
