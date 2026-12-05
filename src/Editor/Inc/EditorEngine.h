#ifndef _INC_EDITORENGINE
#define _INC_EDITORENGINE

#include "Engine.h"

class WObjectProperties;
class WConfigProperties;
class WProperties;
struct ULODProcessInfo;
struct FSceneNode;

enum EBspOptimization { BSP_Lame, BSP_Good, BSP_Optimal };
enum EMapSetBrushFlags { MSB_BrushColor=1, MSB_Group=2, MSB_PolyFlags=4 };
enum ENodePlace { NODE_Back, NODE_Front, NODE_Plane, NODE_Root };
enum ETexAlign
{
	TEXALIGN_Default,
	TEXALIGN_Floor,
	TEXALIGN_WallDir,
	TEXALIGN_WallPan,
	TEXALIGN_OneTile,
	TEXALIGN_WallColumn
};

class EDITOR_API UTransactor : public UObject
{
	DECLARE_ABSTRACT_CLASS(UTransactor,UObject,CLASS_Transient,Editor)

	virtual void Reset( const TCHAR* Action )=0;
	virtual void Begin( const TCHAR* SessionName )=0;
	virtual void End()=0;
	virtual void Continue()=0;
	virtual UBOOL CanUndo( FString* Description=NULL )=0;
	virtual UBOOL CanRedo( FString* Description=NULL )=0;
	virtual UBOOL Undo()=0;
	virtual UBOOL Redo()=0;
	virtual FTransactionBase* CreateInternalTransaction()=0;
};

class EDITOR_API FConstraints
{
public:
	virtual void Snap( FVector& Point, FVector GridBase )=0;
	virtual void Snap( FRotator& Rotation )=0;
	virtual UBOOL Snap( ULevel* Level, FVector& Location, FVector GridBase, FRotator& Rotation )=0;
};

class EDITOR_API FEditorConstraints : public FConstraints
{
public:
	BITFIELD GridEnabled:1;
	BITFIELD SnapVertices:1;
	FLOAT SnapDistance;
	FVector GridSize;
	UBOOL RotGridEnabled;
	FRotator RotGridSize;

	void Snap( FVector& Point, FVector GridBase );
	void Snap( FRotator& Rotation );
	UBOOL Snap( ULevel* Level, FVector& Location, FVector GridBase, FRotator& Rotation );
};

//
// Passes the editor's clicks on to the handler for what was hit.
//
class EDITOR_API FEditorHitObserver : public FHitObserver
{
public:
	// FHitObserver interface.
	void Click( const FHitCause& Cause, const HHitProxy& Hit )
	{
		if     ( Hit.IsA(TEXT("HBspSurf"        )) ) Click( Cause, *(HBspSurf        *)&Hit );
		else if( Hit.IsA(TEXT("HActor"          )) ) Click( Cause, *(HActor          *)&Hit );
		else if( Hit.IsA(TEXT("HBrushVertex"    )) ) Click( Cause, *(HBrushVertex    *)&Hit );
		else if( Hit.IsA(TEXT("HGlobalPivot"    )) ) Click( Cause, *(HGlobalPivot    *)&Hit );
		else if( Hit.IsA(TEXT("HBrowserTexture" )) ) Click( Cause, *(HBrowserTexture *)&Hit );
		else FHitObserver::Click( Cause, Hit );
	}

	// FEditorHitObserver interface.
	virtual void Click( const FHitCause& Cause, const struct HBspSurf&        Hit );
	virtual void Click( const FHitCause& Cause, const struct HActor&          Hit );
	virtual void Click( const FHitCause& Cause, const struct HBrushVertex&    Hit );
	virtual void Click( const FHitCause& Cause, const struct HGlobalPivot&    Hit );
	virtual void Click( const FHitCause& Cause, const struct HBrowserTexture& Hit );
};

/*-----------------------------------------------------------------------------
	The editor's hit proxies.
-----------------------------------------------------------------------------*/

// A texture shown in a viewport.
struct HTextureView : public HHitProxy
{
	DECLARE_HIT_PROXY(HTextureView,HHitProxy)
	UTexture* Texture;
	INT ViewX, ViewY;
	HTextureView( UTexture* InTexture, INT InX, INT InY ) : Texture(InTexture), ViewX(InX), ViewY(InY) {}
	void Click( const FHitCause& Cause );
};

// A vertex of a brush.
struct HBrushVertex : public HHitProxy
{
	DECLARE_HIT_PROXY(HBrushVertex,HHitProxy)
	ABrush* Brush;
	FVector Location;
	HBrushVertex( ABrush* InBrush, FVector InLocation ) : Brush(InBrush), Location(InLocation) {}
};

// The pivot of the selection.
struct HGlobalPivot : public HHitProxy
{
	DECLARE_HIT_PROXY(HGlobalPivot,HHitProxy)
	FVector Location;
	HGlobalPivot( FVector InLocation ) : Location(InLocation) {}
};

// A texture in the texture browser.
struct HBrowserTexture : public HHitProxy
{
	DECLARE_HIT_PROXY(HBrowserTexture,HHitProxy)
	UTexture* Texture;
	HBrowserTexture( UTexture* InTexture ) : Texture(InTexture) {}
};

// Empty space behind everything.
struct HBackdrop : public HHitProxy
{
	DECLARE_HIT_PROXY(HBackdrop,HHitProxy)
	FVector Location;
	HBackdrop( FVector InLocation ) : Location(InLocation) {}
	void Click( const FHitCause& Cause );
};

// Calibration only, for C3DEditor.cpp (see EditorPrivate.h): 49 symbols
// here put the register reloads in UEditorEngine's implicit copy
// constructor in the original's order.
#ifdef C3DEDITOR_SYMBOL_COUNTS
struct FC3DEditorEngineCount0 {};
struct FC3DEditorEngineCount1 {};
struct FC3DEditorEngineCount2 {};
struct FC3DEditorEngineCount3 {};
struct FC3DEditorEngineCount4 {};
struct FC3DEditorEngineCount5 {};
class FC3DEditorEngineCount6;
#endif

class EDITOR_API UEditorEngine : public UEngine, public FNotifyHook
{
	DECLARE_CLASS(UEditorEngine,UEngine,CLASS_Transient|CLASS_Config,Editor)

	ULevel* Level;
	UModel* TempModel;
	UTexture* CurrentTexture;
	UClass* CurrentClass;
	UTransactor* Trans;
	UTextBuffer* Results;
	WObjectProperties* ActorProperties;
	WObjectProperties* LevelProperties;
	WConfigProperties* Preferences;
	WProperties* UseDest;
	INT AutosaveCounter;
	INT Pad[3];

	UTexture *MenuUp, *MenuDn, *CollOn, *CollOff, *PlyrOn, *PlyrOff, *LiteOn, *LiteOff;
	UTexture *Bad, *Bkgnd, *BkgndHi;
	BITFIELD bFastRebuild:1;
	BITFIELD bBootstrapping:1;
	INT AutoSaveIndex;
	INT AutoSaveCount;
	INT Mode;
	DWORD ClickFlags;
	FLOAT MovementSpeed;
	UObject* ParentContext;
	FVector AddLocation;
	FPlane AddPlane;
	TArray<UObject*> Tools;
	UClass* BrowseClass;
	FEditorConstraints Constraints;
	FLOAT FovAngleDegrees;
	BITFIELD GodMode:1;
	BITFIELD AutoSave:1;
	BYTE AutosaveTimeMinutes;
	FStringNoInit GameCommandLine;
	TArray<FString> EditPackages;

	FColor C_WorldBox, C_GroundPlane, C_GroundHighlight, C_BrushWire;
	FColor C_Pivot, C_Select, C_Current, C_AddWire, C_SubtractWire, C_GreyWire;
	FColor C_BrushVertex, C_BrushSnap, C_Invalid, C_ActorWire, C_ActorHiWire;
	FColor C_Black, C_White, C_Mask, C_SemiSolidWire, C_NonSolidWire;
	FColor C_WireBackground, C_WireGridAxis, C_ActorArrow, C_ScaleBox, C_ScaleBoxHi;
	FColor C_ZoneWire, C_Mover, C_OrthoBackground;

	UEditorEngine();
	void StaticConstructor();
	void InitEditor();
	void Destroy();
	void Serialize( FArchive& Ar );
	void NotifyDestroy( void* Src );
	void NotifyPreChange( void* Src );
	void NotifyPostChange( void* Src );
	void NotifyExec( void* Src, const TCHAR* Cmd );
	UBOOL HookExec( const TCHAR* Cmd, FOutputDevice& Ar );

	void Init();
	UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar );
	UBOOL Key( UViewport* Viewport, EInputKey Key );
	void Tick( FLOAT DeltaSeconds );
	void Draw( UViewport* Viewport, UBOOL Blit, BYTE* HitData, INT* HitSize );
	void MouseDelta( UViewport* Viewport, DWORD Buttons, FLOAT DX, FLOAT DY );
	void MousePosition( UViewport* Viewport, DWORD Buttons, FLOAT X, FLOAT Y );
	void Click( UViewport* Viewport, DWORD Buttons, FLOAT X, FLOAT Y );
	void SetClientTravel( UPlayer* Viewport, const TCHAR* NextURL, UBOOL bItems, ETravelType TravelType ) {}
	INT edcamMode( UViewport* Viewport );
	void ExecMacro( const TCHAR*, FOutputDevice& );

	virtual INT SafeExec( TCHAR const*, FOutputDevice& );
	virtual void Cleanse( INT, TCHAR const* );
	virtual void FinishAllSnaps( ULevel* );
	virtual void RedrawLevel( ULevel* );
	virtual void ResetSound();
	virtual void AddActor( ULevel*, UClass*, FVector );
	virtual void NoteSelectionChange( ULevel* );
	virtual void NoteActorMovement( ULevel* );
	virtual void SetPivot( FVector, INT, INT );
	virtual void ResetPivot();
	virtual void UpdatePropertiesWindows();
	virtual UTransactor* CreateTrans();
	virtual void edcamSetMode( INT );
	virtual void csgPrepMovingBrush( ABrush* );
	virtual void csgCopyBrush( ABrush*, ABrush*, DWORD, DWORD, INT );
	virtual ABrush* csgAddOperation( ABrush*, ULevel*, DWORD, ECsgOper );
	virtual void csgRebuild( ULevel* );
	virtual TCHAR const* csgGetName( ECsgOper );
	virtual INT polyFindMaster( UModel*, INT, FPoly& );
	virtual void polyUpdateMaster( UModel*, INT, INT, INT );
	virtual void polyFindByFlags( UModel*, DWORD, DWORD, void (__cdecl*)(UModel*, INT) );
	virtual void polyFindByBrush( UModel*, ABrush*, INT, void (__cdecl*)(UModel*, INT) );
	virtual void polySetAndClearPolyFlags( UModel*, DWORD, DWORD, INT, INT );
	virtual void SelectNone( ULevel*, INT );
	virtual void polyResetSelection( UModel* );
	virtual void polySelectAll( UModel* );
	virtual void polySelectMatchingGroups( UModel* );
	virtual void polySelectMatchingItems( UModel* );
	virtual void polySelectCoplanars( UModel* );
	virtual void polySelectAdjacents( UModel* );
	virtual void polySelectAdjacentWalls( UModel* );
	virtual void polySelectAdjacentFloors( UModel* );
	virtual void polySelectAdjacentSlants( UModel* );
	virtual void polySelectMatchingBrush( UModel* );
	virtual void polySelectMatchingTexture( UModel* );
	virtual void polySelectReverse( UModel* );
	virtual void polyMemorizeSet( UModel* );
	virtual void polyRememberSet( UModel* );
	virtual void polyXorSet( UModel* );
	virtual void polyUnionSet( UModel* );
	virtual void polyIntersectSet( UModel* );
	virtual void polySelectZone( UModel* );
	virtual void polyTexPan( UModel*, INT, INT, INT );
	virtual void polyTexScale( UModel*, FLOAT, FLOAT, FLOAT, FLOAT, INT );
	virtual void polyTexAlign( UModel*, ETexAlign, DWORD );
	virtual void mapSelectOperation( ULevel*, ECsgOper );
	virtual void mapSelectFlags( ULevel*, DWORD );
	virtual void mapSelectFirst( ULevel* );
	virtual void mapSelectLast( ULevel* );
	virtual void mapBrushGet( ULevel* );
	virtual void mapBrushPut( ULevel* );
	virtual void mapSendToFirst( ULevel* );
	virtual void mapSendToLast( ULevel* );
	virtual void mapSetBrush( ULevel*, EMapSetBrushFlags, _WORD, FName, DWORD, DWORD );
	virtual void edactSelectAll( ULevel* );
	virtual void edactSelectInside( ULevel* );
	virtual void edactSelectInvert( ULevel* );
	virtual void edactSelectOfClass( ULevel*, UClass* );
	virtual void edactDeleteSelected( ULevel* );
	virtual void edactDuplicateSelected( ULevel* );
	virtual void edactCopySelected( ULevel* );
	virtual void edactPasteSelected( ULevel* );
	virtual void edactReplaceSelectedBrush( ULevel* );
	virtual void edactReplaceSelectedWithClass( ULevel*, UClass* );
	virtual void edactReplaceClassWithClass( ULevel*, UClass*, UClass* );
	virtual void edactAlignVertices( ULevel* );
	virtual void edactHideSelected( ULevel* );
	virtual void edactHideUnselected( ULevel* );
	virtual void edactUnHideAll( ULevel* );
	virtual void edactApplyTransform( ULevel* );
	virtual void bspRepartition( UModel*, INT, INT );
	virtual INT bspAddVector( UModel*, FVector*, INT );
	virtual INT bspAddPoint( UModel*, FVector*, INT );
	virtual INT bspNodeToFPoly( UModel*, INT, FPoly* );
	virtual void bspBuild( UModel*, EBspOptimization, INT, INT, INT );
	virtual void bspRefresh( UModel*, INT );
	virtual void bspCleanup( UModel* );
	virtual void bspBuildBounds( UModel* );
	virtual void bspBuildFPolys( UModel*, INT, INT );
	virtual void bspMergeCoplanars( UModel*, INT, INT );
	virtual INT bspBrushCSG( ABrush*, UModel*, DWORD, ECsgOper, INT );
	virtual void bspOptGeom( UModel* );
	virtual void bspValidateBrush( UModel*, INT, INT );
	virtual INT bspAddNode( UModel*, INT, ENodePlace, DWORD, FPoly* );
	virtual void shadowIlluminateBsp( ULevel*, INT );
	virtual void meshImport( TCHAR const*, UObject*, TCHAR const*, TCHAR const*, INT, INT, INT, ULODProcessInfo* );
	virtual void meshBuildBounds( UMesh* );
	virtual void meshLODProcess( ULodMesh*, ULODProcessInfo* );
	virtual void TestVisibility( ULevel*, UModel*, INT, INT );
	virtual INT MakeScripts( FFeedbackContext*, INT, INT );
	virtual INT CheckScripts( FFeedbackContext*, UClass*, FOutputDevice& );
	virtual void Get( TCHAR const*, TCHAR const*, FOutputDevice& );
	virtual void Set( TCHAR const*, TCHAR const*, TCHAR const* );
	virtual void EdCallback( DWORD, INT );
	virtual void SetZClipping();
	virtual void ResetZClipping();
	virtual void DrawFPoly( FSceneNode*, FPoly*, FPlane, DWORD );
	virtual void DrawGridSection( FSceneNode*, INT, INT, INT, FVector*, FVector*, FLOAT*, FLOAT*, INT );
	virtual void DrawWireBackground( FSceneNode* );
	virtual void DrawLevelBrushes( FSceneNode*, INT, INT, INT );
	virtual void DrawLevelBrush( FSceneNode*, ABrush*, INT, INT, INT );
	virtual void DrawBoundingBox( FSceneNode*, FBox*, AActor* );
	virtual INT CheckForDups( ULevel*, INT&, INT&, INT );
};

extern EDITOR_API UEditorEngine* GEditor;

typedef char FEditorLevelOffset[(offsetof(UEditorEngine,Level)==0x74) ? 1 : -1];
typedef char FEditorEngineSize[(sizeof(UEditorEngine)==0x1DC) ? 1 : -1];

#endif
