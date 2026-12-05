#include "EditorPrivate.h"

// FUNCTION: EDITOR 0x1023CD40
void UBrushBuilder::execBeginBrush( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execBeginBrush);
	P_GET_UBOOL_OPTX(ShouldMerge,0);
	P_GET_NAME_OPTX(NewGroup,NAME_None);
	P_FINISH;
	Group = NewGroup;
	MergeCoplanars = ShouldMerge;
	Vertices.Empty();
	Polys.Empty();
	unguard;
}

// Replaces the level's builder brush with the polygons the script made,
// splitting any with more vertices than an FPoly holds into a fan.
// FUNCTION: EDITOR 0x1023CEF0
void UBrushBuilder::execEndBrush( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execEndBrush);
	P_FINISH;
	UModel* Brush = GEditor->Level ? GEditor->Level->Brush()->Brush : NULL;
	if( Brush!=NULL )
	{
		GEditor->Trans->Begin( TEXT("Brush Set") );
		Brush->Modify();
		GEditor->Level->Brush()->Modify();
		GEditor->Level->Brush()->Group = Group;
		GEditor->Constraints.Snap( NULL, GEditor->Level->Brush()->Location, FVector(0,0,0), GEditor->Level->Brush()->Rotation );

		// Keep the brush where it is while its pivot goes back to the origin.
		FModelCoords TempCoords;
		GEditor->Level->Brush()->BuildCoords( &TempCoords, NULL );
		GEditor->Level->Brush()->Location -= GEditor->Level->Brush()->PrePivot.TransformVectorBy( TempCoords.PointXform );
		GEditor->Level->Brush()->PrePivot = FVector(0,0,0);

		Brush->Polys->Element.Empty();
		for( TArray<FBuilderPoly>::TIterator It(Polys); It; ++It )
		{
			// Reversed polygons have their vertex order flipped.
			if( It->Direction<0 )
				for( INT j=0; j<It->VertexIndices.Num()/2; j++ )
					Exchange( It->VertexIndices(j), It->VertexIndices.Last(j) );
			for( ; ; )
			{
				INT iMax = Min<INT>( FPoly::MAX_VERTICES, It->VertexIndices.Num() );
				FPoly Poly;
				Poly.Init();
				Poly.ItemName = It->Item;
				Poly.Base = Vertices(It->VertexIndices(0));
				Poly.PolyFlags = It->PolyFlags;
				for( INT j=0; j<iMax; j++ )
					Poly.Vertex[Poly.NumVertices++] = Vertices(It->VertexIndices(j));
				Poly.Finalize( 1 );
				new(Brush->Polys->Element)FPoly(Poly);
				if( iMax==It->VertexIndices.Num() )
					break;
				// Keep the first vertex and the last one used, for the next piece.
				It->VertexIndices.Remove( 1, iMax-2 );
			}
		}
		if( MergeCoplanars )
			GEditor->bspMergeCoplanars( Brush, 0, 1 );
		GEditor->bspValidateBrush( Brush, 1, 1 );
		Brush->BuildBound();
		GEditor->Trans->End();
		GEditor->RedrawLevel( GEditor->Level );
		GEditor->NoteSelectionChange( GEditor->Level );
	}
	*(DWORD*)Result = 1;
	unguard;
}

// FUNCTION: EDITOR 0x1023D920
void UBrushBuilder::execGetVertexCount( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execGetVertexCount);
	P_FINISH;
	*(INT*)Result = Vertices.Num();
	unguard;
}

// FUNCTION: EDITOR 0x1023D950
void UBrushBuilder::execGetVertex( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execGetVertex);
	P_GET_INT(Index);
	P_FINISH;
	*(FVector*)Result = Vertices.IsValidIndex(Index) ? Vertices(Index) : FVector(0,0,0);
	unguard;
}

// FUNCTION: EDITOR 0x1023DA70
void UBrushBuilder::execGetPolyCount( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execGetPolyCount);
	P_FINISH;
	*(INT*)Result = Polys.Num();
	unguard;
}

// FUNCTION: EDITOR 0x1023DAA0
void UBrushBuilder::execBadParameters( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execBadParameters);
	P_GET_STR(Message);
	P_FINISH;
	GWarn->Logf( NAME_UserPrompt, Message!=TEXT("") ? *Message : TEXT("Bad parameters in brush builder") );
	unguard;
}

// FUNCTION: EDITOR 0x1023DC70
void UBrushBuilder::execVertexv( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execVertexv);
	P_GET_VECTOR(Vertex);
	P_FINISH;
	*(INT*)Result = Vertices.Num();
	new(Vertices) FVector(Vertex);
	unguard;
}

// FUNCTION: EDITOR 0x1023DDA0
void UBrushBuilder::execVertex3f( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execVertex3f);
	P_GET_FLOAT(X);
	P_GET_FLOAT(Y);
	P_GET_FLOAT(Z);
	P_FINISH;
	*(INT*)Result = Vertices.Num();
	new(Vertices) FVector(X,Y,Z);
	unguard;
}

// FUNCTION: EDITOR 0x1023DF30
void UBrushBuilder::execPoly3i( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execPoly3i);
	P_GET_INT(Winding);
	P_GET_INT(A);
	P_GET_INT(B);
	P_GET_INT(C);
	P_GET_NAME_OPTX(ItemName,NAME_None);
	P_GET_INT_OPTX(Flags,0);
	P_FINISH;
	new(Polys) FBuilderPoly;
	Polys.Last().Direction = Winding;
	new(Polys.Last().VertexIndices) INT(A);
	new(Polys.Last().VertexIndices) INT(B);
	new(Polys.Last().VertexIndices) INT(C);
	Polys.Last().PolyFlags = Flags;
	unguard;
}

// FUNCTION: EDITOR 0x1023E250
void UBrushBuilder::execPoly4i( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execPoly4i);
	P_GET_INT(Winding);
	P_GET_INT(A);
	P_GET_INT(B);
	P_GET_INT(C);
	P_GET_INT(D);
	P_GET_NAME_OPTX(ItemName,NAME_None);
	P_GET_INT_OPTX(Flags,0);
	P_FINISH;
	new(Polys) FBuilderPoly;
	Polys.Last().Direction = Winding;
	new(Polys.Last().VertexIndices) INT(A);
	new(Polys.Last().VertexIndices) INT(B);
	new(Polys.Last().VertexIndices) INT(C);
	new(Polys.Last().VertexIndices) INT(D);
	Polys.Last().PolyFlags = Flags;
	unguard;
}

// FUNCTION: EDITOR 0x1023E5A0
void UBrushBuilder::execPolyBegin( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execPolyBegin);
	P_GET_INT(Winding);
	P_GET_NAME_OPTX(ItemName,NAME_None);
	P_GET_INT_OPTX(Flags,0);
	P_FINISH;
	new(Polys) FBuilderPoly;
	Polys.Last().Direction = Winding;
	Polys.Last().PolyFlags = Flags;
	unguard;
}

// FUNCTION: EDITOR 0x1023E780
void UBrushBuilder::execPolyi( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execPolyi);
	P_GET_INT(Index);
	P_FINISH;
	new(Polys.Last().VertexIndices) INT(Index);
	unguard;
}

// FUNCTION: EDITOR 0x1023E8E0
void UBrushBuilder::execPolyEnd( FFrame& Stack, RESULT_DECL )
{
	guard(UBrushBuilder::execPolyEnd);
	P_FINISH;
	unguard;
}

IMPLEMENT_CLASS(UBrushBuilder);
