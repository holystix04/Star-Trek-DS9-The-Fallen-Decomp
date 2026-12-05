/*=============================================================================
	UnCamera.cpp: Viewports, scene frames and the generic render device.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnRender.h"
#include "UnNet.h"

/*-----------------------------------------------------------------------------
	URenderDevice.
-----------------------------------------------------------------------------*/

#define LINE_NEAR_CLIP_Z 1.0

//
// Register the configurable properties.
//
// FUNCTION: ENGINE 0x103D7BA0
void URenderDevice::StaticConstructor()
{
	guard(URenderDevice::StaticConstructor);

	new(GetClass(),TEXT("VolumetricLighting"),RF_Public)UBoolProperty(CPP_PROPERTY(VolumetricLighting), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("ShinySurfaces"),     RF_Public)UBoolProperty(CPP_PROPERTY(ShinySurfaces     ), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("Coronas"),           RF_Public)UBoolProperty(CPP_PROPERTY(Coronas           ), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("HighDetailActors"),  RF_Public)UBoolProperty(CPP_PROPERTY(HighDetailActors  ), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("Description"),       RF_Public)UStrProperty(CPP_PROPERTY(Description        ), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("DescFlags"),         RF_Public)UIntProperty(CPP_PROPERTY(DescFlags          ), TEXT("Client"), CPF_Config );
	new(GetClass(),TEXT("DetailTextures"),    RF_Public)UBoolProperty(CPP_PROPERTY(DetailTextures    ), TEXT("Client"), CPF_Config );

	DecompFormat = TEXF_P8;

	unguard;
}

//
// Clip a line to the frame and draw it.
//
// FUNCTION: ENGINE 0x103D7EE0
void URenderDevice::Draw2DClippedLine
(
	FSceneNode*		Frame,
	FPlane			Color,
	DWORD			LineFlags,
	FVector			P1,
	FVector			P2
)
{
	guard(URenderDevice::Draw2DClippedLine);

	// Left and right.
	if( P1.X > P2.X )
		Exchange( P1, P2 );
	if( P2.X<0 || P1.X>Frame->FX )
		return;
	if( P1.X<0 )
	{
		if( Abs(P2.X-P1.X)<0.001 )
			return;
		P1.Y += (0-P1.X)*(P2.Y-P1.Y)/(P2.X-P1.X);
		P1.X  = 0;
	}
	if( P2.X>=Frame->FX )
	{
		if( Abs(P2.X-P1.X)<0.001 )
			return;
		P2.Y += ((Frame->FX-1.0)-P2.X)*(P2.Y-P1.Y)/(P2.X-P1.X);
		P2.X  = Frame->FX-1.0;
	}

	// Top and bottom.
	if( P1.Y > P2.Y )
		Exchange( P1, P2 );
	if( P2.Y < 0 || P1.Y > Frame->FY )
		return;
	if( P1.Y < 0 )
	{
		if( Abs(P2.Y-P1.Y)<0.001 )
			return;
		P1.X += (0-P1.Y)*(P2.X-P1.X)/(P2.Y-P1.Y);
		P1.Y  = 0;
	}
	if( P2.Y >= Frame->FY )
	{
		if( Abs(P2.Y-P1.Y)<0.001 )
			return;
		P2.X += ((Frame->FY-1.0)-P2.Y)*(P2.X-P1.X)/(P2.Y-P1.Y);
		P2.Y  = Frame->FY-1.0;
	}

	// Rounding may have left a point just outside.
	ClipFloatFromZero(P1.X,Frame->FX);
	ClipFloatFromZero(P2.X,Frame->FX);
	ClipFloatFromZero(P1.Y,Frame->FY);
	ClipFloatFromZero(P2.Y,Frame->FY);

	Draw2DLine( Frame, Color, LineFlags, P1, P2 );

	unguard;
}

// FUNCTION: ENGINE 0x103D8340
UBOOL URenderDevice::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UVRenderDevice::Exec);

	if( ParseCommand(&Cmd,TEXT("GetDetailTextures")) )
	{
		Ar.Logf( TEXT("%i"), DetailTextures );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("ToggleDetailTextures")) )
	{
		DetailTextures ^= 1;
		SaveConfig();
		return 1;
	}
	else
		return 0;

	unguard;
}

//
// Transform a line to the screen, clip it and draw it.
//
// FUNCTION: ENGINE 0x103D8470
void URenderDevice::Draw3DLine
(
	FSceneNode*		Frame,
	FPlane			Color,
	DWORD			LineFlags,
	FVector			P1,
	FVector			P2
)
{
	guard(URenderDevice::Draw3DLine);
	FLOAT SX2 = Frame->FX2;
	FLOAT SY2 = Frame->FY2;

	// Transform.
	P1 = P1.TransformPointBy( Frame->Coords );
	P2 = P2.TransformPointBy( Frame->Coords );
	if( Frame->Viewport->IsOrtho() )
	{
		// Zoom.
		P1 = P1 / Frame->Zoom + FVector( SX2, SY2, 0 );
		P2 = P2 / Frame->Zoom + FVector( SX2, SY2, 0 );

		// A line seen end on is a point.
		if( Abs(P2.X-P1.X)+Abs(P1.Y-P2.Y)<0.2 )
		{
			if( Frame->Viewport->Actor->OrthoZoom < ORTHO_LOW_DETAIL )
				Draw2DPoint( Frame, Color, LINE_None, P1.X-1, P1.Y-1, P1.X+1, P1.Y+1, 1.f );
			return;
		}
	}
	else
	{
		// Nothing to draw if the ends meet.
		FVector D = P2-P1;
		if( D.SizeSquared() < Square(0.01) )
			return;

		// Clip to the near plane.
		if( P1.Z <= LINE_NEAR_CLIP_Z )
		{
			if( P2.Z<(LINE_NEAR_CLIP_Z-0.01) )
				return;
			P1.X +=  (LINE_NEAR_CLIP_Z-P1.Z) * D.X/D.Z;
			P1.Y +=  (LINE_NEAR_CLIP_Z-P1.Z) * D.Y/D.Z;
			P1.Z  =  (LINE_NEAR_CLIP_Z);
		}
		else if( P2.Z<(LINE_NEAR_CLIP_Z-0.01) )
		{
			P2.X += (LINE_NEAR_CLIP_Z-P2.Z) * D.X/D.Z;
			P2.Y += (LINE_NEAR_CLIP_Z-P2.Z) * D.Y/D.Z;
			P2.Z =  (LINE_NEAR_CLIP_Z);
		}

		// Perspective.
		P1.Z = 1.0/P1.Z; P1.X = P1.X * Frame->Proj.Z * P1.Z + SX2; P1.Y = P1.Y * Frame->Proj.Z * P1.Z + SY2;
		P2.Z = 1.0/P2.Z; P2.X = P2.X * Frame->Proj.Z * P2.Z + SX2; P2.Y = P2.Y * Frame->Proj.Z * P2.Z + SY2;
	}

	Draw2DClippedLine( Frame, Color, LineFlags, P1, P2 );

	unguard;
}

/*-----------------------------------------------------------------------------
	UViewport.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x103D8AB0
void UViewport::Serialize( FArchive& Ar )
{
	guard(UViewport::Serialize);
	Super::Serialize( Ar );
	Ar << Console << MiscRes << Canvas << RenDev << Input;
	unguard;
}
// FUNCTION: ENGINE 0x103D8B90
void* UViewport::GetServer()
{
	guard(UViewport::GetServer);
	return NULL;
	unguard;
}
IMPLEMENT_CLASS(UViewport);

/*-----------------------------------------------------------------------------
	Dragging.
-----------------------------------------------------------------------------*/

//
// Start or stop dragging the mouse. Returns whether it was dragged before.
//
// FUNCTION: ENGINE 0x103D8C90
UBOOL UViewport::SetDrag( UBOOL NewDrag )
{
	guard(UViewport::SetDrag);
	UBOOL Result = Dragging;
	Dragging = NewDrag;
	if( GIsRunning )
	{
		if( Dragging && !Result )
		{
			// The first button went down.
			GetOuterUClient()->Engine->MouseDelta( this, MOUSE_FirstHit, 0, 0 );
		}
		else if( Result && !Dragging )
		{
			// The last button went up.
			GetOuterUClient()->Engine->MouseDelta( this, MOUSE_LastRelease, 0, 0 );
		}
	}
	return Result;
	unguard;
}

/*-----------------------------------------------------------------------------
	Scene frames.
-----------------------------------------------------------------------------*/

//
// Set up the frame's coordinates for a view.
//
// FUNCTION: ENGINE 0x103D8D80
void FSceneNode::ComputeRenderCoords( FVector& Location, FRotator& Rotation )
{
	guard(UViewport::ComputeRenderCoords);
#line 255
	check(Viewport->Actor);
	Coords =
	(	Viewport->Actor->RendMap==REN_OrthXY ? FCoords(FVector(0,0,0),FVector(+1,0,0),FVector(0,+1,0),FVector(0,0,+1))
	:	Viewport->Actor->RendMap==REN_OrthXZ ? FCoords(FVector(0,0,0),FVector(+1,0,0),FVector(0,0,-1),FVector(0,+1,0))
	:	Viewport->Actor->RendMap==REN_OrthYZ ? FCoords(FVector(0,0,0),FVector(0,+1,0),FVector(0,0,-1),FVector(+1,0,0))
	:								           GMath.ViewCoords / Rotation) / Location;
	Uncoords = Coords.Transpose();
	ComputeRenderSize();
	unguard;
}

//
// Precompute what depends on the frame's size and field of view.
//
// FUNCTION: ENGINE 0x103D9180
void FSceneNode::ComputeRenderSize()
{
	guard(FSceneNode::ComputeRenderSize);

	FX 			= (FLOAT)X;
	FY 			= (FLOAT)Y;
	FX2			= FX * 0.5;
	FY2			= FY * 0.5;
	FX15		= (FX+1.0001) * 0.5;
	FY15		= (FY+1.0001) * 0.5;
	Proj		= FVector( 0.5-0.5*FX, 0.5-0.5*FY, 0.5*FX / appTan(Viewport->Actor->FovAngle * PI/360.0) );
	RProj		= FVector( 1/Proj.X, 1/Proj.Y, 1/Proj.Z );
	Zoom 		= Viewport->Actor->OrthoZoom / (FX * 15.0);
	PrjXM		= (0  - FX2)*(-RProj.Z);
	PrjXP		= (FX - FX2)*(+RProj.Z);
	PrjYM		= (0  - FY2)*(-RProj.Z);
	PrjYP		= (FY - FY2)*(+RProj.Z);

	// The view's edges and sides, and its corners on the far plane.
	FLOAT TempSigns[2]={-1.f,+1.f};
	for( INT i=0; i<2; i++ )
	{
		for( INT j=0; j<2; j++ )
		{
			FVector& Side   = ViewSides[i*2+j];
			FVector& Corner = FarCorners[i*2+j];
			Side    = Corner = FVector(TempSigns[i] * FX2, TempSigns[j] * FY2, Proj.Z).UnsafeNormal();
			Side    = Side.TransformVectorBy(Uncoords);
			Corner *= -FarPlane.W / Max(Corner.Z,0.75f);
			Corner  = Corner.TransformPointBy(Uncoords);
		}
		ViewPlanes[i] = FPlane
		(
			Coords.Origin,
			FVector(0,TempSigns[i] / FY2,1.0/Proj.Z).UnsafeNormal().TransformVectorBy(Uncoords)
		);
		ViewPlanes[i+2] = FPlane
		(
			Coords.Origin,
			FVector(TempSigns[i] / FX2,0,1.0/Proj.Z).UnsafeNormal().TransformVectorBy(Uncoords)
		);
	}

	// Tell the render device.
	Viewport->RenDev->SetSceneNode( this );

	unguard;
}

/*-----------------------------------------------------------------------------
	Creating and destroying viewports.
-----------------------------------------------------------------------------*/

//
// Create a viewport without a window.
//
// FUNCTION: ENGINE 0x103D9A80
UViewport::UViewport()
{
	guard(UViewport::UViewport);

	// Add it to the client.
	GetOuterUClient()->Viewports.AddItem( this );

	// Create the canvas.
	UClass* CanvasClass = StaticLoadClass( UCanvas::StaticClass(), NULL, TEXT("ini:Engine.Engine.Canvas"), NULL, LOAD_NoFail, NULL );
	Canvas = CastChecked<UCanvas>(StaticConstructObject( CanvasClass ));
	Canvas->Init( this );

	// Create the input system.
	UClass* InputClass = StaticLoadClass( UInput::StaticClass(), NULL, TEXT("ini:Engine.Engine.Input"), NULL, LOAD_NoFail, NULL );
	Input = (UInput*)StaticConstructObject( InputClass );

	LastUpdateTime = appSeconds();

	unguard;
}

//
// Close the window and delete what the viewport owns.
//
// FUNCTION: ENGINE 0x103D9D20
void UViewport::Destroy()
{
	guard(UViewport::Destroy);

	// Let go of the audio.
	if( GetOuterUClient()->Engine->Audio && GetOuterUClient()->Engine->Audio->GetViewport()==this )
		GetOuterUClient()->Engine->Audio->SetViewport( NULL );

	guard(CloseWindow);
	CloseWindow();
	unguard;

	guard(ExitInput);
	delete Input;
	unguard;

	guard(DeleteConsole);
	if( Console )
		delete Console;
	unguard;

	guard(DeleteCanvas);
	delete Canvas;
	unguard;

	guard(DeleteRenDev);
	if( RenDev )
	{
		RenDev->Exit();
		delete RenDev;
	}
	unguard;

	// Remove it from the client.
	GetOuterUClient()->Viewports.RemoveItem( this );

	Super::Destroy();
	unguardobj;
}

/*---------------------------------------------------------------------------------------
	Viewport information.
---------------------------------------------------------------------------------------*/

//
// Is this a wireframe view?
//
// FUNCTION: ENGINE 0x103DA090
UBOOL UViewport::IsWire()
{
	guard(UViewport::IsWire);
	return
	Actor &&
	(	Actor->GetLevel()->Model->Nodes.Num()==0
	||	Actor->RendMap==REN_OrthXY
	||	Actor->RendMap==REN_OrthXZ
	||	Actor->RendMap==REN_OrthYZ
	||	Actor->RendMap==REN_Wire );
	unguard;
}

/*-----------------------------------------------------------------------------
	Locking and unlocking.
-----------------------------------------------------------------------------*/

//
// Get ready to render.
//
// FUNCTION: ENGINE 0x103DA0E0
UBOOL UViewport::Lock( FPlane FlashScale, FPlane FlashFog, FPlane ScreenClear, DWORD RenderLockFlags, BYTE* HitData, INT* HitSize )
{
	guard(UViewport::Lock);
#line 439
	check(RenDev);

	CurrentTime = appSeconds();
	HitTesting = HitData!=NULL;
	RenderFlags = RenderLockFlags;
	ExtraPolyFlags = ((Actor->RendMap==REN_PolyCuts) || (Actor->RendMap==REN_Zones)) ? PF_NoMerge : 0;
	FrameCount++;

	RenDev->Lock( FlashScale, FlashFog, ScreenClear, RenderLockFlags, HitData, HitSize );
	return 1;
	unguard;
}

//
// Done rendering.
//
// FUNCTION: ENGINE 0x103DA2B0
void UViewport::Unlock( UBOOL Blit )
{
	guard(UViewport::Unlock);
#line 462
	check(Actor);
	check(RenDev);
	check(HitSizes.Num()==0);

	RenDev->Unlock( Blit );
	if( Blit )
		LastUpdateTime = CurrentTime;

	unguard;
}

//
// Save the screen as a bitmap file of 16 or 24 bits per pixel.
//
// FUNCTION: ENGINE 0x103DA3F0
void UViewport::DumpScreen( TCHAR* Filename, INT BitCount )
{
	FMemMark Mark(GMem);
	FColor* Buf;
	// Read through a reference (no code of its own): the original's operands of
	// the SizeX*SizeY products load in this order with it.
	const INT& Bits = BitCount;
	if( Bits==16 )
		Buf = (FColor*)appMalloc( SizeY*SizeX*2, TEXT("ScreenShot") );
	else
		Buf = new(GMem,SizeY*SizeX)FColor;
	RenDev->ReadPixels( Buf, BitCount );
	if( BitCount==32 )
		BitCount = 24;
	FArchive* Ar = GFileManager->CreateFileWriter( Filename );
	if( Ar )
	{
		#pragma pack (push,1)
		struct BITMAPFILEHEADER
		{
			_WORD   bfType;
			DWORD   bfSize;
			_WORD   bfReserved1;
			_WORD   bfReserved2;
			DWORD   bfOffBits;
		} FH;
		struct BITMAPINFOHEADER
		{
			DWORD  biSize;
			INT    biWidth;
			INT    biHeight;
			_WORD  biPlanes;
			_WORD  biBitCount;
			DWORD  biCompression;
			DWORD  biSizeImage;
			INT    biXPelsPerMeter;
			INT    biYPelsPerMeter;
			DWORD  biClrUsed;
			DWORD  biClrImportant;
		} IH;
		#pragma pack (pop)

		// File header.
		FH.bfType		= 'B' + 256*'M';
		FH.bfSize		= sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + BitCount/8 * SizeY * SizeX;
		FH.bfReserved1	= 0;
		FH.bfReserved2	= 0;
		FH.bfOffBits	= sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		Ar->Serialize( &FH, sizeof(FH) );

		// Info header.
		IH.biSize			= sizeof(BITMAPINFOHEADER);
		IH.biWidth			= SizeX;
		IH.biHeight			= SizeY;
		IH.biPlanes			= 1;
		IH.biBitCount		= BitCount;
		IH.biCompression	= 0;
		IH.biSizeImage		= 0;
		IH.biXPelsPerMeter	= 0;
		IH.biYPelsPerMeter	= 0;
		IH.biClrUsed		= 0;
		IH.biClrImportant	= 0;
		Ar->Serialize( &IH, sizeof(IH) );

		// Pixels, from the bottom up.
		if( BitCount==16 )
		{
			for( INT i=SizeY-1; i>=0; i-- )
				Ar->Serialize( &((_WORD*)Buf)[i*SizeX], SizeX*2 );
		}
		else
		{
			for( INT i=SizeY-1; i>=0; i-- )
				for( INT j=0; j<SizeX; j++ )
					Ar->Serialize( &Buf[i*SizeX+j], 3 );
		}

		delete Ar;
	}
	Mark.Pop();
}

/*-----------------------------------------------------------------------------
	Command line.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x103DA660
UBOOL UViewport::Exec( const TCHAR* Cmd, FOutputDevice& Ar )
{
	guard(UViewport::Exec);
#line 575
	check(Actor);
	if( Input && Input->Exec(Cmd,Ar) )
	{
		return 1;
	}
	else if( RenDev && RenDev->Exec(Cmd,Ar) )
	{
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("GETPING")) )
	{
		Ar.Logf( TEXT("0") );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("INJECT")) )
	{
		UNetDriver* Driver = Actor->GetLevel()->NetDriver;
		if( Driver && Driver->ServerConnection )
		{
			Ar.Logf(TEXT("Injecting: %s"),Cmd);
			Driver->ServerConnection->Logf( Cmd );
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("NETSPEED")) )
	{
		INT Rate = appAtoi(Cmd);
		UNetDriver* Driver = Actor->GetLevel()->NetDriver;
		GetDefault<UPlayer>()->ConfiguredInternetSpeed = Rate;
		GetDefault<UPlayer>()->SaveConfig();
		if( Rate>=500 && Driver && Driver->ServerConnection )
		{
			if( !Driver->ServerConnection->URL.HasOption(TEXT("LAN")) )
			{
				CurrentNetSpeed = Driver->ServerConnection->CurrentNetSpeed = Clamp( Rate, 500, Driver->MaxClientRate );
				Driver->ServerConnection->Logf( TEXT("NETSPEED %i"), Rate );
			}
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("LANSPEED")) )
	{
		INT Rate = appAtoi(Cmd);
		UNetDriver* Driver = Actor->GetLevel()->NetDriver;
		GetDefault<UPlayer>()->ConfiguredInternetSpeed = Rate;
		GetDefault<UPlayer>()->SaveConfig();
		if( Rate>=500 && Driver && Driver->ServerConnection )
		{
			if( Driver->ServerConnection->URL.HasOption(TEXT("LAN")) )
			{
				CurrentNetSpeed = Driver->ServerConnection->CurrentNetSpeed = Clamp( Rate, 500, Driver->MaxClientRate );
				Driver->ServerConnection->Logf( TEXT("NETSPEED %i"), Rate );
			}
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SHOWALL")) )
	{
		for( INT i=0; i<Actor->GetLevel()->Actors.Num(); i++ )
			if( Actor->GetLevel()->Actors(i) )
				Actor->GetLevel()->Actors(i)->bHidden = 0;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("REPORT")) )
	{
		FStringOutputDevice Str;
		Str.Log ( TEXT("Report:\r\n") );
		// __DATE__ and __TIME__ of the original build.
		Str.Logf( TEXT("   Version: %s %s\r\n"), appFromAnsi("Nov  6 2000"), appFromAnsi("12:45:06") );
		Str.Logf( TEXT("   Player class: %s\r\n"), Actor->GetClass()->GetName() );
		Str.Logf( TEXT("   URL: %s\r\n"), *Actor->GetLevel()->URL.String() );
		Str.Logf( TEXT("   Location: %i %i %i\r\n"), (INT)Actor->Location.X, (INT)Actor->Location.Y, (INT)Actor->Location.Z );
		if( Actor->Level->Game==NULL )
		{
			Str.Logf( TEXT("   Network client\r\n") );
		}
		else
		{
			Str.Logf( TEXT("   Game class: %s\r\n"), Actor->Level->Game->GetClass()->GetName() );
			Str.Logf( TEXT("   Difficulty: %i\r\n"), Actor->Level->Game->Difficulty );
		}
		appClipboardCopy( *Str );
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SHOT")) )
	{
		// Find a free name.
		TCHAR File[32];
		for( INT i=0; i<256; i++ )
		{
			appSprintf( File, TEXT("Shot%04i.bmp"), i );
			if( GFileManager->FileSize(File) < 0 )
				break;
		}
		if( GFileManager->FileSize(File) < 0 )
		{
			GetOuterUClient()->Engine->Draw( this );
			DumpScreen( File, 32 );
		}
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SHOWWORLD")) )
	{
		Actor->ShowFlags |= SHOW_World;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("HIDEWORLD")) )
	{
		Actor->ShowFlags &= ~SHOW_World;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("SHOWACTORS")) )
	{
		Actor->ShowFlags |= SHOW_Actors;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("HIDEACTORS")) )
	{
		Actor->ShowFlags &= ~SHOW_Actors;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("RMODE")) )
	{
		INT Mode = appAtoi(Cmd);
		if( Mode>REN_None && Mode<REN_MAX )
			Actor->RendMap = Mode;
		return 1;
	}
	else if( ParseCommand(&Cmd,TEXT("EXEC")) )
	{
		TCHAR Filename[64];
		if( ParseToken( Cmd, Filename, ARRAY_COUNT(Filename), 0 ) )
			ExecMacro( Filename, Ar );
		return 1;
	}
	else if( Console && Console->ScriptConsoleExec(Cmd,Ar,Actor) )
	{
		return 1;
	}
	else if( UPlayer::Exec(Cmd,Ar) )
	{
		return 1;
	}
	else return 0;
	unguard;
}

//
// Run the commands in a text file.
//
// FUNCTION: ENGINE 0x103DB1B0
void UViewport::ExecMacro( const TCHAR* Filename, FOutputDevice& Ar )
{
	guard(UViewport::ExecMacro);

	UTextBuffer* Text = ImportObject<UTextBuffer>( GetTransientPackage(), NAME_None, 0, Filename );
	if( Text )
	{
		Text->AddToRoot();
		debugf( TEXT("Execing %s"), Filename );
		TCHAR Temp[256];
		const TCHAR* Data = *Text->Text;
		while( ParseLine( &Data, Temp, ARRAY_COUNT(Temp) ) )
			Exec( Temp, Ar );
		Text->RemoveFromRoot();
		delete Text;
	}
	else Ar.Logf( NAME_ExecWarning, LocalizeError("FileNotFound",TEXT("Core")), Filename );

	unguard;
}

/*-----------------------------------------------------------------------------
	FOutputDevice interface.
-----------------------------------------------------------------------------*/

//
// Print a message on the viewport's console.
//
// FUNCTION: ENGINE 0x103DB380
void UViewport::Serialize( const TCHAR* Data, EName MsgType )
{
	guard(UViewport::Serialize);
	if( Console )
		Console->Serialize( Data, MsgType );
	unguard;
}

/*-----------------------------------------------------------------------------
	Input.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x103DB440
void UViewport::ReadInput( FLOAT DeltaSeconds )
{
	guard(UViewport::ReadInput);
#line 778
	check(Input);

	// Update the devices.
	if( DeltaSeconds!=-1.0 )
		UpdateInput( 0 );

	// Read what they sent.
	Input->ReadInput( DeltaSeconds, *GLog );

	unguard;
}

/*-----------------------------------------------------------------------------
	Hit testing.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x103DB530
void UViewport::PushHit( const HHitProxy& Hit, INT Size )
{
	guard(UViewport::PushHit);

	Hit.Size = Size;
	HitSizes.AddItem(Size);
	RenDev->PushHit( (BYTE*)&Hit, Size );

	unguard;
}

// FUNCTION: ENGINE 0x103DB640
void UViewport::PopHit( UBOOL bForce )
{
	guard(UViewport::PopHit);
	checkSlow(RenDev);
	checkSlow(HitTesting);
#line 816
	check(HitSizes.Num());

	RenDev->PopHit( HitSizes.Pop(), bForce );

	unguard;
}

//
// Link the hits in a buffer together and click on the innermost one.
//
// FUNCTION: ENGINE 0x103DB7F0
void UViewport::ExecuteHits( const FHitCause& Cause, BYTE* HitData, INT HitSize )
{
	guard(UViewport::ExecuteHits);

	HHitProxy* TopHit=NULL;
	while( HitSize>0 )
	{
		HHitProxy* ThisHit = (HHitProxy*)HitData;
		HitData           += ThisHit->Size;
		HitSize           -= ThisHit->Size;
		ThisHit->Parent    = TopHit;
		TopHit             = ThisHit;
	}
#line 840
	check(HitSize==0);

	if( TopHit )
		TopHit->Click( Cause );

	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
