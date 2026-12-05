#define EDITOR_API DLL_EXPORT
#include "Editor.h"
#include "EditorEngine.h"

// FUNCTION: EDITOR 0x10260D70
void FEditorConstraints::Snap( FVector& Point, FVector GridBase )
{
	guard(FEditorConstraints::Snap);
	if( GridEnabled )
		Point = (Point-GridBase).GridSnap(GridSize) + GridBase;
	unguard;
}

// FUNCTION: EDITOR 0x10260EE0
void FEditorConstraints::Snap( FRotator& Rotation )
{
	guard(FEditorConstraints::Snap);
	if( RotGridEnabled )
		Rotation = Rotation.GridSnap(RotGridSize);
	unguard;
}

// FUNCTION: EDITOR 0x10261020
UBOOL FEditorConstraints::Snap( ULevel* Level, FVector& Location, FVector GridBase, FRotator& Rotation )
{
	guard(FEditorConstraints::Snap);
	UBOOL SnappedToVertex = 0;
	Snap(Rotation);
	if( Level && SnapVertices )
	{
		FVector Vertex;
		INT VertexIndex;
		if( Level->Model->FindNearestVertex(Location,Vertex,SnapDistance,VertexIndex)>=0.0 )
		{
			Location = Vertex;
			SnappedToVertex = 1;
		}
	}
	if( !SnappedToVertex )
		Snap(Location,GridBase);
	return SnappedToVertex;
	unguard;
}
