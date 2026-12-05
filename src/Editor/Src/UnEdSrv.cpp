/*=============================================================================
	UnEdSrv.cpp: the editor's command server. The editor's windows drive
	the engine through text commands, which Exec parses and carries out.
=============================================================================*/
#define C3D_EDSRV	// This file's copy of the C3D headers (C3DFlic.h, C3DMesh.h).
#include "EditorPrivate.h"
#include "../../Engine/Src/UnPath.h"

// The whole file is built without the optimizer.
#pragma optimize("", off)

// Parsing helpers (UnParams.cpp).
EDITOR_API UBOOL GetFVECTOR( const TCHAR* Stream, FVector& Value );
EDITOR_API UBOOL GetFROTATOR( const TCHAR* Stream, FRotator& Rotation, INT ScaleFactor );

// C3D mesh import (C3DEditor.cpp).
UMesh* C3DMeshImport( UEditorEngine* Ed, const TCHAR* MeshName, UObject* InParent, const TCHAR* FileName, ULODProcessInfo* LODInfo, FLOAT CharScale, UBOOL AnimsOnly );

// Engine helpers (C3DEngine.cpp), called through their import thunks.
bool C3DFindAnimation( UMesh* Mesh, C3DSTRING& Name, INT& Anim, INT& Alt, UMesh*& AnimMesh );
void C3DCleanUpSplines( ULevel* Level );

/*-----------------------------------------------------------------------------
	Macros.
-----------------------------------------------------------------------------*/

//
// Runs each line of a text file as a command.
//
// FUNCTION: EDITOR 0x1027ED10
void UEditorEngine::ExecMacro( const TCHAR* Filename, FOutputDevice& Ar )
{
	guard(UEditorEngine::ExecMacro);

	// Keep the text from being collected while its commands run.
	UTextBuffer* Text = ImportObject<UTextBuffer>( UObject::GetTransientPackage(), NAME_None, 0, Filename, NULL, NULL, NULL, GWarn );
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
	else Ar.Logf( NAME_ExecWarning, LocalizeError("FileNotFound",TEXT("UEditorEngine")), Filename );

	unguard;
}

// Logs a message as a command warning. (Nothing calls it.)
// FUNCTION: EDITOR 0x1027EFD0
void ExecWarning( const TCHAR* Msg, FOutputDevice& Ar )
{
	Ar.Logf( NAME_ExecWarning, Msg );
}

/*-----------------------------------------------------------------------------
	SafeExec.
-----------------------------------------------------------------------------*/

//
// The commands that are safe to run while the editor is busy elsewhere:
// macros, importing and loading.
// FUNCTION: EDITOR 0x1027F000
UBOOL UEditorEngine::SafeExec( const TCHAR* InStr, FOutputDevice& Ar )
{
	guard(UEditorEngine::SafeExec);
	TCHAR TempFname[256], TempStr[256], TempName[NAME_SIZE];
	const TCHAR* Str=InStr;
	if( ParseCommand(&Str,TEXT("MACRO")) || ParseCommand(&Str,TEXT("EXEC")) )
	{
		TCHAR Filename[64];
		if( ParseToken( Str, Filename, ARRAY_COUNT(Filename), 0 ) )
			ExecMacro( Filename, Ar );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("NEW")) )
	{
		// Make an object with a factory, or by importing a file.
		DWORD Flags = RF_Public|RF_Standalone;
		if( ParseCommand(&Str,TEXT("STANDALONE")) )
			Flags = RF_Public|RF_Standalone;
		else if( ParseCommand(&Str,TEXT("PUBLIC")) )
			Flags = RF_Public;
		else if( ParseCommand(&Str,TEXT("PRIVATE")) )
			Flags = 0;
		FString ClassName = ParseToken(Str,0);
		UClass* Class = FindObject<UClass>( ANY_PACKAGE, *ClassName );
		if( !Class )
		{
			Ar.Logf( NAME_ExecWarning, TEXT("Unrecognized or missing factor class %s"), *ClassName );
			return 1;
		}
		FString  PackageName  = ParentContext ? ParentContext->GetName() : TEXT("");
		FString  FileName     = TEXT("");
		FString  ObjectName   = TEXT("");
		UClass*  ContextClass = NULL;
		UObject* Context      = NULL;
		Parse( Str, TEXT("Package="), PackageName );
		Parse( Str, TEXT("File="), FileName );
		ParseObject( Str, TEXT("ContextClass="), UClass::StaticClass(), *(UObject**)&ContextClass, NULL );
		ParseObject( Str, TEXT("Context="), ContextClass, Context, NULL );
		if
		(	!Parse( Str, TEXT("Name="), ObjectName )
		&&	FileName!=TEXT("") )
		{
			// The object is named after the file.
			ObjectName = FileName;
			for( ; ; )
			{
				INT i=ObjectName.InStr(PATH_SEPARATOR);
				if( i==-1 )
					i=ObjectName.InStr(TEXT("/"));
				if( i==-1 )
					break;
				ObjectName = ObjectName.Mid( i+1 );
			}
			if( ObjectName.InStr(TEXT("."))>=0 )
				ObjectName = ObjectName.Left( ObjectName.InStr(TEXT(".")) );
		}
		UFactory* Factory = NULL;
		if( Class->IsChildOf(UFactory::StaticClass()) )
			Factory = ConstructObject<UFactory>( Class );
		UObject* Object = UFactory::StaticImportObject
		(
			Factory ? Factory->SupportedClass : Class,
			CreatePackage(NULL,*PackageName),
			*ObjectName,
			Flags,
			*FileName,
			Context,
			Factory,
			Str,
			GWarn
		);
		if( !Object )
			Ar.Logf( NAME_ExecWarning, TEXT("Failed factoring: %s"), InStr );
		GCache.Flush( 0, ~0, 1 );
		return 1;
	}
	else if( ParseCommand( &Str, TEXT("LOAD") ) )
	{
		// Load a package.
		if( Parse( Str, TEXT("FILE="), TempFname, 80 ) )
		{
			if( !ParentContext )
				Level->RememberActors();
			TCHAR PackageName[256]=TEXT("");
			UObject* Pkg=NULL;
			if( Parse( Str, TEXT("Package="), PackageName, ARRAY_COUNT(PackageName) ) )
			{
				TCHAR Temp[256], *End;
				appStrcpy( Temp, PackageName );
				End = appStrchr(Temp,'.');
				if( End )
					*End++ = 0;
				Pkg = CreatePackage( NULL, PackageName );
			}
			Pkg = LoadPackage( Pkg, TempFname, 0 );
			if( *PackageName )
				ResetLoaders( Pkg, 0, 1 );
			GCache.Flush();
			if( !ParentContext )
			{
				Level->ReconcileActors();
				RedrawLevel(Level);
			}
		}
		else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("Texture")) )
	{
		if( ParseCommand(&Str,TEXT("Import")) )
		{
			// Import a texture, or a FLIC animation as an animated texture.
			FName PkgName = ParentContext ? ParentContext->GetFName() : NAME_None;
			Parse( Str, TEXT("Package="), PkgName );
			if( PkgName!=NAME_None && Parse( Str, TEXT("File="), TempFname, ARRAY_COUNT(TempFname) ) )
			{
				C3DSTRING Path( TempFname ), Directory, Base, Ext;
				Path.SplitPath( Directory, Base, Ext );
				if( Ext==".flc" || Ext==".FLC" || Ext==".fli" || Ext==".FLI" )
				{
					UPackage* Pkg = CreatePackage(NULL,*PkgName);
					if( !Parse( Str, TEXT("Name="), TempName, NAME_SIZE ) )
					{
						// The texture is named after the file.
						TCHAR* End = TempFname + appStrlen(TempFname);
						while( End>TempFname && End[-1]!=PATH_SEPARATOR[0] && End[-1]!='/' )
							End--;
						appStrncpy( TempName, End, NAME_SIZE );
						if( appStrchr(TempName,'.') )
							*appStrchr(TempName,'.') = 0;
					}
					GWarn->BeginSlowTask( TEXT("Importing flic animation"), 1, 0 );
					extern TCHAR* GFile;
					GFile = TempFname;
					FName GroupName = NAME_None;
					if( Parse( Str, TEXT("GROUP="), GroupName ) && GroupName!=NAME_None )
						Pkg = CreatePackage(Pkg,*GroupName);
					UClass* FlicClass = UFliTexture::StaticClass();
					if( !StaticFindObject( FlicClass, Pkg, TempName ) )
					{
						C3DSTRING FlicFile( TempFname );
						C3DFLIC Animation;
						Animation.Load( FlicFile );
						if( Animation.Height>256 || Animation.Width>256 )
							Ar.Logf( NAME_ExecWarning, TEXT("Max Flic size is 256x256") );
						else
						{
							// The texture plays a copy of the animation of its own.
							UFliTexture* Texture = (UFliTexture*)StaticConstructObject( FlicClass, Pkg, TempName, RF_Public|RF_Standalone, NULL, GError );
							FlicClass = UC3DFLIC::StaticClass();
							Texture->Flic = (UC3DFLIC*)StaticConstructObject( FlicClass, Pkg, NAME_None, RF_Public|RF_Standalone, NULL, GError );
							Texture->Flic->Load( FlicFile );
							if( !Texture->Palette )
							{
								Texture->Palette = new( Texture->GetOuter(), NAME_None, RF_Public )UPalette;
								Texture->Palette->Colors.Add( 256 );
							}
							INT SizeU=1, SizeV=1;
							for( INT i=0; i<8; i++ )
							{
								if( SizeU<Texture->Flic->Width )
									SizeU *= 2;
								else
									break;
							}
							for( i=0; i<8; i++ )
							{
								if( SizeV<Texture->Flic->Height )
									SizeV *= 2;
								else
									break;
							}
							Texture->Init( SizeU, SizeV );
							Texture->PostLoad();
							Texture->Clear( TCLEAR_Temporal | TCLEAR_Bitmap );
						}
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Texture exists") );
					GWarn->EndSlowTask();
				}
				else
				{
					UPackage* Pkg = CreatePackage(NULL,*PkgName);
					if( !Parse( Str, TEXT("Name="), TempName, NAME_SIZE ) )
					{
						// The texture is named after the file.
						TCHAR* End = TempFname + appStrlen(TempFname);
						while( End>TempFname && End[-1]!=PATH_SEPARATOR[0] && End[-1]!='/' )
							End--;
						appStrncpy( TempName, End, NAME_SIZE );
						if( appStrchr(TempName,'.') )
							*appStrchr(TempName,'.') = 0;
					}
					GWarn->BeginSlowTask( TEXT("Importing texture"), 1, 0 );
					UBOOL DoMips=1;
					ParseUBOOL( Str, TEXT("Mips="), DoMips );
					extern TCHAR* GFile;
					GFile = TempFname;
					FName GroupName = NAME_None;
					if( Parse( Str, TEXT("GROUP="), GroupName ) && GroupName!=NAME_None )
						Pkg = CreatePackage(Pkg,*GroupName);
					UTexture* Texture = ImportObject<UTexture>( Pkg, TempName, RF_Public|RF_Standalone, TempFname );
					if( Texture )
					{
						DWORD TexFlags=0;
						if( !GIsEditor )
							Texture->LODSet = LODSET_Skin;
						Parse( Str, TEXT("LODSet="), Texture->LODSet );
						Parse( Str, TEXT("TexFlags="), TexFlags );
						Parse( Str, TEXT("FLAGS="),    Texture->PolyFlags );
						ParseObject<UTexture>( Str, TEXT("DETAIL="), Texture->DetailTexture, ANY_PACKAGE );
						ParseObject<UTexture>( Str, TEXT("MTEX="), Texture->MacroTexture, ANY_PACKAGE );
						ParseObject<UTexture>( Str, TEXT("NEXT="), Texture->AnimNext, ANY_PACKAGE );
						Texture->CreateMips( DoMips, 1 );
						Texture->CreateColorRange();
						UBOOL AlphaTrick=0;
						ParseUBOOL( Str, TEXT("ALPHATRICK="), AlphaTrick );
						if( AlphaTrick )
							for( INT i=0; i<256; i++ )
								Texture->Palette->Colors(i).A = Texture->Palette->Colors(i).B;
						debugf( NAME_Log, TEXT("Imported %s"), Texture->GetFullName() );
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Import texture %s from %s failed"), TempName, TempFname );
					GWarn->EndSlowTask();
					GCache.Flush( 0, ~0, 1 );
				}
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Missing file or name") );
			return 1;
		}
	}
	else if( ParseCommand(&Str,TEXT("HudTexture")) )
	{
		// Import a texture, or a FLIC animation, for the HUD. XP and YP
		// place it on an 800 by 600 screen, measured from the corner or
		// edge Justify names.
		FName PkgName = ParentContext ? ParentContext->GetFName() : NAME_None;
		Parse( Str, TEXT("Package="), PkgName );
		if( PkgName!=NAME_None && Parse( Str, TEXT("File="), TempFname, ARRAY_COUNT(TempFname) ) )
		{
			C3DSTRING Path( TempFname ), Directory, Base, Ext;
			Path.SplitPath( Directory, Base, Ext );
			if( Ext==".flc" || Ext==".FLC" || Ext==".fli" || Ext==".FLI" )
			{
				UPackage* Pkg = CreatePackage(NULL,*PkgName);
				if( !Parse( Str, TEXT("Name="), TempName, NAME_SIZE ) )
				{
					// The texture is named after the file.
					TCHAR* End = TempFname + appStrlen(TempFname);
					while( End>TempFname && End[-1]!=PATH_SEPARATOR[0] && End[-1]!='/' )
						End--;
					appStrncpy( TempName, End, NAME_SIZE );
					if( appStrchr(TempName,'.') )
						*appStrchr(TempName,'.') = 0;
				}
				GWarn->BeginSlowTask( TEXT("Importing flic animation"), 1, 0 );
				extern TCHAR* GFile;
				GFile = TempFname;
				FName GroupName = NAME_None;
				GroupName = TEXT("HudTextures");
				Pkg = CreatePackage(Pkg,*GroupName);
				UClass* FlicClass = UFliTexture::StaticClass();
				if( !StaticFindObject( FlicClass, Pkg, TempName ) )
				{
					C3DSTRING FlicFile( TempFname );
					C3DFLIC Animation;
					Animation.Load( FlicFile );
					if( Animation.Height>256 || Animation.Width>256 )
						Ar.Logf( NAME_ExecWarning, TEXT("Max Flic size is 256x256") );
					else
					{
						UFliTexture* Texture = (UFliTexture*)StaticConstructObject( FlicClass, Pkg, TempName, RF_Public|RF_Standalone, NULL, GError );
						FlicClass = UC3DFLIC::StaticClass();
						Texture->Flic = (UC3DFLIC*)StaticConstructObject( FlicClass, Pkg, NAME_None, RF_Public|RF_Standalone, NULL, GError );
						Texture->Flic->Load( FlicFile );
						if( !Texture->Palette )
						{
							Texture->Palette = new( Texture->GetOuter(), NAME_None, RF_Public )UPalette;
							Texture->Palette->Colors.Add( 256 );
						}
						INT SizeU=1, SizeV=1;
						for( INT i=0; i<8; i++ )
						{
							if( SizeU<Texture->Flic->Width )
								SizeU *= 2;
							else
								break;
						}
						for( i=0; i<8; i++ )
						{
							if( SizeV<Texture->Flic->Height )
								SizeV *= 2;
							else
								break;
						}
						Texture->Init( SizeU, SizeV );
						Texture->PostLoad();
						Texture->Clear( TCLEAR_Temporal | TCLEAR_Bitmap );
						Parse( Str, TEXT("XP="), Texture->Specular );
						Parse( Str, TEXT("YP="), Texture->Friction );
						Parse( Str, TEXT("Style="), Texture->Alpha );
						Texture->PrimeCount = 0;
						Parse( Str, TEXT("Justify="), Texture->PrimeCount );
						switch( Texture->PrimeCount )
						{
							case 1:
								Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
								Texture->Friction = (300.f - Texture->Friction*600.f) * -1.f;
								break;
							case 2:
								Texture->Specular = 800.f*Texture->Specular;
								Texture->Friction = 600.f - Texture->Friction*600.f;
								break;
							case 3:
								Texture->Specular = 800.f - Texture->Specular*800.f;
								Texture->Friction = 600.f - Texture->Friction*600.f;
								break;
							case 4:
								Texture->Specular = 800.f*Texture->Specular;
								Texture->Friction = 600.f*Texture->Friction;
								break;
							case 5:
								Texture->Specular = 800.f - Texture->Specular*800.f;
								Texture->Friction = 600.f*Texture->Friction;
								break;
							case 6:
								Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
								Texture->Friction = 600.f*Texture->Friction;
								break;
							case 7:
								Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
								Texture->Friction = 600.f - Texture->Friction*600.f;
								break;
						}
						Texture->Mode = 1;
					}
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Texture exists") );
				GWarn->EndSlowTask();
			}
			else
			{
				UPackage* Pkg = CreatePackage(NULL,*PkgName);
				if( !Parse( Str, TEXT("Name="), TempName, NAME_SIZE ) )
				{
					// The texture is named after the file.
					TCHAR* End = TempFname + appStrlen(TempFname);
					while( End>TempFname && End[-1]!=PATH_SEPARATOR[0] && End[-1]!='/' )
						End--;
					appStrncpy( TempName, End, NAME_SIZE );
					if( appStrchr(TempName,'.') )
						*appStrchr(TempName,'.') = 0;
				}
				GWarn->BeginSlowTask( TEXT("Importing texture"), 1, 0 );
				UBOOL DoMips=0;
				ParseUBOOL( Str, TEXT("Mips="), DoMips );
				extern TCHAR* GFile;
				GFile = TempFname;
				FName GroupName = NAME_None;
				GroupName = TEXT("HudTextures");
				Pkg = CreatePackage(Pkg,*GroupName);
				UTexture* Texture = ImportObject<UTexture>( Pkg, TempName, RF_Public|RF_Standalone, TempFname );
				if( Texture )
				{
					DWORD TexFlags=0;
					Parse( Str, TEXT("LODSet="), Texture->LODSet );
					Parse( Str, TEXT("TexFlags="), TexFlags );
					Parse( Str, TEXT("FLAGS="),    Texture->PolyFlags );
					ParseObject<UTexture>( Str, TEXT("DETAIL="), Texture->DetailTexture, ANY_PACKAGE );
					ParseObject<UTexture>( Str, TEXT("MTEX="), Texture->MacroTexture, ANY_PACKAGE );
					ParseObject<UTexture>( Str, TEXT("NEXT="), Texture->AnimNext, ANY_PACKAGE );
					Texture->PrimeCount = 0;
					Texture->PrimeCurrent = 0;
					Parse( Str, TEXT("XP="), Texture->Specular );
					Parse( Str, TEXT("YP="), Texture->Friction );
					Parse( Str, TEXT("Style="), Texture->Alpha );
					Texture->PrimeCount = 0;
					Parse( Str, TEXT("Justify="), Texture->PrimeCount );
					switch( Texture->PrimeCount )
					{
						case 1:
							Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
							Texture->Friction = (300.f - Texture->Friction*600.f) * -1.f;
							break;
						case 2:
							Texture->Specular = 800.f*Texture->Specular;
							Texture->Friction = 600.f - Texture->Friction*600.f;
							break;
						case 3:
							Texture->Specular = 800.f - Texture->Specular*800.f;
							Texture->Friction = 600.f - Texture->Friction*600.f;
							break;
						case 4:
							Texture->Specular = 800.f*Texture->Specular;
							Texture->Friction = 600.f*Texture->Friction;
							break;
						case 5:
							Texture->Specular = 800.f - Texture->Specular*800.f;
							Texture->Friction = 600.f*Texture->Friction;
							break;
						case 6:
							Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
							Texture->Friction = 600.f*Texture->Friction;
							break;
						case 7:
							Texture->Specular = (400.f - Texture->Specular*800.f) * -1.f;
							Texture->Friction = 600.f - Texture->Friction*600.f;
							break;
					}
					Texture->CreateColorRange();
					UBOOL AlphaTrick=0;
					ParseUBOOL( Str, TEXT("ALPHATRICK="), AlphaTrick );
					if( AlphaTrick )
						for( INT i=0; i<256; i++ )
							Texture->Palette->Colors(i).A = Texture->Palette->Colors(i).B;
					debugf( NAME_Log, TEXT("Imported %s"), Texture->GetFullName() );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Import texture %s from %s failed"), TempName, TempFname );
				GWarn->EndSlowTask();
				GCache.Flush( 0, ~0, 1 );
			}
		}
		else Ar.Logf( NAME_ExecWarning, TEXT("Missing file or name") );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("FONT")) )
	{
		if( ParseCommand(&Str,TEXT("IMPORT")) )
			return SafeExec( *(US+TEXT("NEW FONTFACTORY ")+Str), Ar );
	}
	else if( ParseCommand(&Str,TEXT("OBJ")) )
	{
		// The old object commands, passed on to their replacements.
		UClass* Type;
		if( ParseCommand( &Str, TEXT("LOAD") ) )
			return SafeExec( *(US+TEXT("LOAD ")+Str), Ar );
		else if( ParseCommand(&Str,TEXT("IMPORT")) )
			if( ParseObject<UClass>( Str, TEXT("TYPE="), Type, ANY_PACKAGE ) )
				return SafeExec( *(US+TEXT("NEW STANDALONE ")+Type->GetName()+TEXT(" ")+Str), Ar );
		return 0;
	}
	else if( ParseCommand( &Str, TEXT("MESHMAP")) )
	{
		if( ParseCommand( &Str, TEXT("SCALE") ) )
		{
			// Scale a mesh, then work out each texture's level of detail
			// factor: the average world size of a texel along its edges.
			UMesh* Mesh;
			if( ParseObject<UMesh>( Str, TEXT("MESHMAP="), Mesh, ANY_PACKAGE ) )
			{
				FVector Scale(0.f,0.f,0.f);
				GetFVECTOR( Str, Scale );
				Mesh->SetScale( Scale );
				FCoords Coords = GMath.UnitCoords * FVector(0.f,0.f,0.f) * Mesh->RotOrigin * FScale(Mesh->Scale,0.0f,SHEER_None);
				TArray<FLOAT> Sum(Mesh->TextureLOD.Num()), Edges(Mesh->TextureLOD.Num());
				{for( INT i=0; i<Mesh->TextureLOD.Num(); i++ )
					Sum(i)=Edges(i)=0.0;}
				{for( INT Frame=0; Frame<Mesh->AnimFrames; Frame++ )
				{
					for( INT i=0; i<Mesh->Tris.Num(); i++ )
					{
						FMeshTri& Tri = Mesh->Tris(i);
						for( INT j=0,k=2; j<3; k=j++ )
						{
							FLOAT Space  = (Mesh->Verts(Frame*Mesh->FrameVerts+Tri.iVertex[j]).Vector()-Mesh->Verts(Frame*Mesh->FrameVerts+Tri.iVertex[k]).Vector()).TransformVectorBy(Coords).Size();
							FLOAT Texels = appSqrt(Square((INT)Tri.Tex[j].U-(INT)Tri.Tex[k].U) + Square((INT)Tri.Tex[j].V-(INT)Tri.Tex[k].V));
							Sum  (Tri.TextureIndex) += (Space/(Texels+1.0));
							Edges(Tri.TextureIndex) += 1.0;
						}
					}
				}}
				{for( INT i=0; i<Mesh->TextureLOD.Num(); i++ )
				{
					Mesh->TextureLOD(i) = (Sum(i)/(0.01+Edges(i)));
					if( Edges(i)>0.0 )
						debugf( TEXT("Texture LOD factor for %s %i = %f"), Mesh->GetName(), i, Mesh->TextureLOD(i) );
				}}
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing meshmap") );
			return 1;
		}
		else if( ParseCommand( &Str, TEXT("SETTEXTURE") ) )
		{
			// Give a mesh a texture.
			UMesh* Mesh;
			UTexture* Texture;
			INT Num;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESHMAP="), Mesh, ANY_PACKAGE )
			&&	ParseObject<UTexture>( Str, TEXT("TEXTURE="), Texture, ANY_PACKAGE )
			&&	Parse( Str, TEXT("NUM="), Num )
			&&	Num<Mesh->Textures.Num() )
			{
				Mesh->Textures( Num ) = Texture;
				FLOAT TextureLod=1.0f;
				Parse( Str, TEXT("TLOD="), TextureLod );
				if( Num < Mesh->TextureLOD.Num() )
					Mesh->TextureLOD( Num ) *= TextureLod;
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Missing meshmap, texture, or num (%s)"), Str );
			return 1;
		}
	}
	else if( ParseCommand(&Str,TEXT("MESH")) )
	{
		if( ParseCommand(&Str,TEXT("IMPORT")) )
		{
			// Import a vertex animated mesh, with levels of detail unless
			// MLOD=0.
			TCHAR TempStr1[256];
			if
			(	Parse( Str, TEXT("MESH="), TempName, ARRAY_COUNT(TempName) )
			&&	Parse( Str, TEXT("ANIVFILE="), TempStr, ARRAY_COUNT(TempStr) )
			&&	Parse( Str, TEXT("DATAFILE="), TempStr1, ARRAY_COUNT(TempStr1) ) )
			{
				UBOOL Unmirror=0, ZeroTex=0; INT UnMirrorTex;
				ULODProcessInfo LODInfo;
				LODInfo.LevelOfDetail = 1;
				LODInfo.OldAnimFormat = 0;
				if( !Parse( Str, TEXT("REORDER="), LODInfo.OldAnimFormat ) )
					LODInfo.OldAnimFormat = 0;
				LODInfo.Style = 0;
				LODInfo.SampleFrame = 0;
				LODInfo.NoUVData = 0;
				ParseUBOOL( Str, TEXT("UNMIRROR="), Unmirror );
				ParseUBOOL( Str, TEXT("ZEROTEX="), ZeroTex );
				ParseUBOOL( Str, TEXT("MLOD="), LODInfo.LevelOfDetail );
				Parse( Str, TEXT("LODSTYLE="), LODInfo.Style );
				Parse( Str, TEXT("LODFRAME="), LODInfo.SampleFrame );
				ParseUBOOL( Str, TEXT("LODNOTEX="), LODInfo.NoUVData );
				ParseUBOOL( Str, TEXT("LODOLD="), LODInfo.OldAnimFormat );
				if( !Parse( Str, TEXT("UNMIRRORTEX="), UnMirrorTex ) )
					UnMirrorTex = -1;
				GMeshMem -= GMalloc->GetCurrentUsed();
				meshImport( TempName, ParentContext, TempStr, TempStr1, Unmirror, ZeroTex, UnMirrorTex, &LODInfo );
				GMeshMem += GMalloc->GetCurrentUsed();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH IMPORT") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("LODPARAMS")) )
		{
			// The level of detail settings of a mesh that has them.
			UMesh* Mesh;
			if( ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE ) )
			{
				if( Mesh->IsA(ULodMesh::StaticClass()) )
				{
					ULodMesh* LodMesh = (ULodMesh*)Mesh;
					Parse( Str, TEXT("MINVERTS="), LodMesh->LODMinVerts );
					Parse( Str, TEXT("STRENGTH="), LodMesh->LODStrength );
					Parse( Str, TEXT("MORPH="), LodMesh->LODMorph );
					Parse( Str, TEXT("HYSTERESIS="), LodMesh->LODHysteresis );
					Parse( Str, TEXT("ZDISP="), LodMesh->LODZDisplace );
					if( LodMesh->LODMorph<0.0f || LodMesh->LODMorph>1.0f )
					{
						LodMesh->LODMorph = 0.0f;
						Ar.Log( NAME_ExecWarning, TEXT("Bad LOD MORPH supplied.") );
					}
					if( LodMesh->LODMinVerts<0 || LodMesh->LODMinVerts>LodMesh->FrameVerts )
					{
						LodMesh->LODMinVerts = Max( 10, LodMesh->FrameVerts );
						Ar.Log( NAME_ExecWarning, TEXT("Bad LOD MINVERTS supplied.") );
					}
					if( LodMesh->LODStrength<0.00001f )
						LodMesh->LODStrength = 0.0f;
				}
				else Ar.Log( NAME_ExecWarning, TEXT("Need a LOD mesh (MLOD=1) for these LODPARAMS.") );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH LODPARAMS") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("C3DIMPORT")) )
		{
			// Import a mesh from a C3D file.
			if
			(	Parse( Str, TEXT("MESH="), TempName, ARRAY_COUNT(TempName) )
			&&	Parse( Str, TEXT("C3DFILE="), TempStr, ARRAY_COUNT(TempStr) ) )
			{
				ULODProcessInfo LODInfo;
				LODInfo.LevelOfDetail = 1;
				LODInfo.Style = 0;
				LODInfo.SampleFrame = 0;
				LODInfo.NoUVData = 0;
				LODInfo.OldAnimFormat = 0;
				FLOAT ImportScale = 1.f;
				UBOOL AnimationsOnly = 0;
				ParseUBOOL( Str, TEXT("MLOD="), LODInfo.LevelOfDetail );
				Parse( Str, TEXT("LODSTYLE="), LODInfo.Style );
				Parse( Str, TEXT("LODFRAME="), LODInfo.SampleFrame );
				ParseUBOOL( Str, TEXT("LODNOTEX="), LODInfo.NoUVData );
				ParseUBOOL( Str, TEXT("LODOLD="), LODInfo.OldAnimFormat );
				Parse( Str, TEXT("CHARSCALE="), ImportScale );
				ParseUBOOL( Str, TEXT("ANIMSONLY="), AnimationsOnly );
				UMesh* Mesh = C3DMeshImport( this, TempName, ParentContext, TempStr, &LODInfo, ImportScale, AnimationsOnly );

				// A check of the materials, switched off.
				if( 0 )
				{
					if( Mesh )
					{
						for( INT i=0; i<Mesh->C3DMesh->Materials.Num; i++ )
						{
							INT Texture = Mesh->C3DMesh->Materials[i].Texture;
							if( Texture<0 || Texture>=Mesh->C3DMesh->Textures.Num )
								Ar.Logf( NAME_ExecWarning, TEXT("BADMTR - Model %s has material (index %d) indexing into non-existant place in texture array."), TempName, i );
							else if( Mesh->C3DMesh->Materials[i].Unknown18==1 )
								Ar.Logf( NAME_ExecWarning, TEXT("DBLMTR - Model %s has two sided material (index %d) using texture %s"), TempName, i, *Mesh->C3DMesh->Textures[Texture].Name );
						}
					}
				}
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad C3D MESH IMPORT") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("C3DALTMESH")) )
		{
			// Let a mesh play another mesh's animations: list the other mesh
			// as an alternative, merge its sequences in name order and copy
			// across the animation groups this mesh lacks.
			UMesh* Mesh;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("ALTMESH="), TempStr, ARRAY_COUNT(TempStr) ) )
			{
				UMesh* AltMesh = FindObject<UMesh>( NULL, TempStr );
				if( Mesh->C3DMesh && AltMesh && AltMesh->C3DMesh )
				{
					Mesh->C3DMesh->AltMeshes.Add();
					Mesh->C3DMesh->AltMeshes[Mesh->C3DMesh->AltMeshes.Num-1].Name = TempStr;
					Mesh->C3DMesh->AltMeshes[Mesh->C3DMesh->AltMeshes.Num-1].Unknown08 = AltMesh;
					Mesh->C3DMesh->AltMeshes[Mesh->C3DMesh->AltMeshes.Num-1].Mesh = AltMesh->C3DMesh;
					C3DSTRING A, B;
					for( INT i=0; i<AltMesh->AnimSeqs.Num(); i++ )
					{
						INT j;
						for( j=0; j<Mesh->AnimSeqs.Num(); j++ )
						{
							A = *Mesh->AnimSeqs(j).Name;
							B = *AltMesh->AnimSeqs(i).Name;
							if( A.EqualsNoCase(B) )
								break;
						}
						if( j==Mesh->AnimSeqs.Num() )
						{
							INT k;
							for( k=0; k<Mesh->AnimSeqs.Num(); k++ )
							{
								A = *Mesh->AnimSeqs(k).Name;
								B = *AltMesh->AnimSeqs(i).Name;
								if( A.CompareNoCase(B) > 0 )
									break;
							}
							if( k==Mesh->AnimSeqs.Num() )
								new(Mesh->AnimSeqs)FMeshAnimSeq(AltMesh->AnimSeqs(i));
							else
								new(Mesh->AnimSeqs,k)FMeshAnimSeq(AltMesh->AnimSeqs(i));
						}
					}
					Mesh->C3DMesh->Root.TakePoseExceptThumbs( *Mesh->C3DMesh, AltMesh->C3DMesh->Root );
					Mesh->C3DMesh->AlignToExceptThumbs( *AltMesh->C3DMesh );
					Mesh->C3DMesh->PruneGroups();
					AltMesh->C3DMesh->PruneGroups();
					for( i=1; i<AltMesh->C3DMesh->Groups.Num; i++ )
					{
						INT l;
						for( l=1; l<Mesh->C3DMesh->Groups.Num; l++ )
							if( Mesh->C3DMesh->Groups[l].Name.EqualsNoCase(AltMesh->C3DMesh->Groups[i].Name) )
								break;
						if( l==Mesh->C3DMesh->Groups.Num )
							Mesh->C3DMesh->CopyGroup( *AltMesh->C3DMesh, i );
					}
				}
				else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH C3DALTMESH") );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH C3DALTMESH") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("PREATTACH")) )
		{
			// Store where an attachment point sits at a given time of an
			// animation, under a name of its own.
			INT AttachIdx = -1;
			C3DSTRING Search;
			UMesh* Mesh;
			FName EntryName, AttachPtName, Seq;
			FLOAT Time;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("NAME="), EntryName )
			&&	Parse( Str, TEXT("ATTACHPT="), AttachPtName )
			&&	Parse( Str, TEXT("SEQ="), Seq )
			&&	Parse( Str, TEXT("TIME="), Time ) )
			{
				if( Mesh->C3DMesh )
				{
					Search = appToAnsi(*EntryName);
					INT i;
					for( i=0; i<Mesh->C3DMesh->AttachPres.Num; i++ )
						if( Mesh->C3DMesh->AttachPres[i].Name.EqualsNoCase(Search) )
							break;
					if( i==Mesh->C3DMesh->AttachPres.Num )
					{
						Search = appToAnsi(*AttachPtName);
						for( i=0; i<Mesh->C3DMesh->AttachPts.Num && AttachIdx==-1; i++ )
							if( Mesh->C3DMesh->AttachPts[i].Name.EqualsNoCase(Search) )
								AttachIdx = i;
						if( AttachIdx!=-1 )
						{
							if( Time>=0.0 && Time<=1.0 )
							{
								C3DSTRING SeqStr( appToAnsi(*Seq) );
								INT Anim, Alt;
								UMesh* AnimMesh = NULL;
								if( C3DFindAnimation( Mesh, SeqStr, Anim, Alt, AnimMesh ) )
								{
									// Pose the mesh at that time.
									C3DMESHSTATE State;
									State.SetMesh( Mesh->C3DMesh );
									State.Groups[0].Alt = Alt;
									State.Groups[0].Name = AnimMesh->C3DMesh->AnimInfos[Anim].Name;
									State.Groups[0].Anim = Anim;
									State.Groups[0].Frame = Time * AnimMesh->C3DMesh->AnimInfos[Anim].Rate;
									State.Groups[0].BlendFrame = 0;
									State.Groups[0].Mode = 1;
									INT MeshKeys, NumBoneKeys, NumSkinKeys;
									AnimMesh->C3DMesh->GetAnimKeyCounts( MeshKeys, NumBoneKeys, NumSkinKeys, Anim );
									if( MeshKeys )
										State.Groups[0].Type = 2;
									else
										State.Groups[0].Type = 1;
									State.Animate();
									State.Skin();

									// Keep the attachment point's matrix in that pose.
									C3DTRMATRIX AttachMatrix;
									Mesh->C3DMesh->AttachPts[AttachIdx].GetMatrix( *Mesh->C3DMesh, State, AttachMatrix );
									INT Index = Mesh->C3DMesh->AttachPres.Add();
									Mesh->C3DMesh->AttachPres[Index].Name = appToAnsi(*EntryName);
									Mesh->C3DMesh->AttachPres[Index].Matrix = AttachMatrix;
								}
								else Ar.Logf( NAME_ExecWarning, TEXT("Unknown sequence in MESH PREATTACH %s"), *EntryName );
							}
							else Ar.Logf( NAME_ExecWarning, TEXT("Incorrect time in MESH PREATTACH %s"), *EntryName );
						}
						else Ar.Logf( NAME_ExecWarning, TEXT("No such attachment point in MESH PREATTACH %s"), *EntryName );
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Entry already exists in MESH PREATTACH %s"), *EntryName );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Not a C3DMesh in MESH PREATTACH %s"), *EntryName );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad MESH PREATTACH") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("C3DBONEADJ")) )
		{
			// Turn a bone by one quaternion and give it a new rest transform
			// from another.
			UMesh* Mesh;
			FName BoneName;
			FLOAT HX, HY, HZ, HW, RX, RY, RZ, RW;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("BONE="), BoneName )
			&&	Parse( Str, TEXT("HX="), HX )
			&&	Parse( Str, TEXT("HY="), HY )
			&&	Parse( Str, TEXT("HZ="), HZ )
			&&	Parse( Str, TEXT("HW="), HW )
			&&	Parse( Str, TEXT("RX="), RX )
			&&	Parse( Str, TEXT("RY="), RY )
			&&	Parse( Str, TEXT("RZ="), RZ )
			&&	Parse( Str, TEXT("RW="), RW ) )
			{
				if( Mesh->C3DMesh )
				{
					C3DSTRING BoneStr( appToAnsi(*BoneName) );
					C3DBONE* FoundBone = Mesh->C3DMesh->Root.FindBone( BoneStr );
					if( FoundBone )
					{
						C3DQUAT TurnQuat( HX, HY, HZ, HW );
						C3DTRMATRIX TurnMatrix;
						TurnQuat.ToMatrix( TurnMatrix );
						C3DQUAT RestQuat( RX, RY, RZ, RW );
						C3DTRMATRIX RestMatrix;
						RestQuat.ToMatrix( RestMatrix );
						FoundBone->Turn( TurnMatrix );
						FoundBone->Base = RestMatrix;
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Bone %s not found in MESH C3DBONEADJ"), *BoneStr );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Not a C3DMesh in MESH C3DBONEADJ") );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad MESH C3DBONEADJ") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("C3D_H_BONEADJ")) )
		{
			// Turn a bone by a matrix given element by element.
			UMesh* Mesh;
			FName BoneName;
			FLOAT H11, H12, H13, H21, H22, H23, H31, H32, H33, H41, H42, H43;
			INT HFLAG;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("BONE="), BoneName )
			&&	Parse( Str, TEXT("H11="), H11 )
			&&	Parse( Str, TEXT("H12="), H12 )
			&&	Parse( Str, TEXT("H13="), H13 )
			&&	Parse( Str, TEXT("H21="), H21 )
			&&	Parse( Str, TEXT("H22="), H22 )
			&&	Parse( Str, TEXT("H23="), H23 )
			&&	Parse( Str, TEXT("H31="), H31 )
			&&	Parse( Str, TEXT("H32="), H32 )
			&&	Parse( Str, TEXT("H33="), H33 )
			&&	Parse( Str, TEXT("H41="), H41 )
			&&	Parse( Str, TEXT("H42="), H42 )
			&&	Parse( Str, TEXT("H43="), H43 )
			&&	Parse( Str, TEXT("HFLAG="), HFLAG ) )
			{
				if( Mesh->C3DMesh )
				{
					C3DSTRING BoneStr( appToAnsi(*BoneName) );
					C3DBONE* FoundBone = Mesh->C3DMesh->Root.FindBone( BoneStr );
					if( FoundBone )
					{
						C3DTRMATRIX Matrix;
						Matrix.M[0][0] = H11; Matrix.M[0][1] = H12; Matrix.M[0][2] = H13;
						Matrix.M[1][0] = H21; Matrix.M[1][1] = H22; Matrix.M[1][2] = H23;
						Matrix.M[2][0] = H31; Matrix.M[2][1] = H32; Matrix.M[2][2] = H33;
						Matrix.M[3][0] = H41; Matrix.M[3][1] = H42; Matrix.M[3][2] = H43;
						Matrix.Flags = HFLAG;
						FoundBone->Turn( Matrix );
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Bone %s not found in MESH C3D_H_BONEADJ"), *BoneStr );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Not a C3DMesh in MESH C3D_H_BONEADJ") );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad MESH C3D_H_BONEADJ") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("C3D_R_BONEADJ")) )
		{
			// Give a bone a new rest transform, element by element.
			UMesh* Mesh;
			FName BoneName;
			FLOAT R11, R12, R13, R21, R22, R23, R31, R32, R33, R41, R42, R43;
			INT RFLAG;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("BONE="), BoneName )
			&&	Parse( Str, TEXT("R11="), R11 )
			&&	Parse( Str, TEXT("R12="), R12 )
			&&	Parse( Str, TEXT("R13="), R13 )
			&&	Parse( Str, TEXT("R21="), R21 )
			&&	Parse( Str, TEXT("R22="), R22 )
			&&	Parse( Str, TEXT("R23="), R23 )
			&&	Parse( Str, TEXT("R31="), R31 )
			&&	Parse( Str, TEXT("R32="), R32 )
			&&	Parse( Str, TEXT("R33="), R33 )
			&&	Parse( Str, TEXT("R41="), R41 )
			&&	Parse( Str, TEXT("R42="), R42 )
			&&	Parse( Str, TEXT("R43="), R43 )
			&&	Parse( Str, TEXT("RFLAG="), RFLAG ) )
			{
				if( Mesh->C3DMesh )
				{
					C3DSTRING BoneStr( appToAnsi(*BoneName) );
					C3DBONE* FoundBone = Mesh->C3DMesh->Root.FindBone( BoneStr );
					if( FoundBone )
					{
						C3DTRMATRIX Matrix;
						Matrix.M[0][0] = R11; Matrix.M[0][1] = R12; Matrix.M[0][2] = R13;
						Matrix.M[1][0] = R21; Matrix.M[1][1] = R22; Matrix.M[1][2] = R23;
						Matrix.M[2][0] = R31; Matrix.M[2][1] = R32; Matrix.M[2][2] = R33;
						Matrix.M[3][0] = R41; Matrix.M[3][1] = R42; Matrix.M[3][2] = R43;
						Matrix.Flags = RFLAG;
						FoundBone->Base = Matrix;
					}
					else Ar.Logf( NAME_ExecWarning, TEXT("Bone %s not found in MESH C3D_R_BONEADJ"), *BoneStr );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Not a C3DMesh in MESH C3D_R_BONEADJ") );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad MESH C3D_R_BONEADJ") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("ORIGIN")) )
		{
			// Where the mesh's origin is, and how it is turned on import.
			UMesh* Mesh;
			if( ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE ) )
			{
				GetFVECTOR( Str, Mesh->Origin );
				GetFROTATOR( Str, Mesh->RotOrigin, 256 );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH ORIGIN") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("SEQUENCE")) )
		{
			// Add an animation sequence, or replace the one of that name.
			UMesh* Mesh;
			FMeshAnimSeq Seq;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("SEQ="), Seq.Name )
			&&	Parse( Str, TEXT("STARTFRAME="), Seq.StartFrame )
			&&	Parse( Str, TEXT("NUMFRAMES="), Seq.NumFrames ) )
			{
				Parse( Str, TEXT("RATE="), Seq.Rate );
				Parse( Str, TEXT("GROUP="), Seq.Group );
				for( INT i=0; i<Mesh->AnimSeqs.Num(); i++ )
					if( Mesh->AnimSeqs(i).Name==Seq.Name )
						break;
				if( i<Mesh->AnimSeqs.Num() )
					Mesh->AnimSeqs(i) = Seq;
				else
					new(Mesh->AnimSeqs)FMeshAnimSeq( Seq );
				Mesh->AnimSeqs.Shrink();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Bad MESH SEQUENCE") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("NOTIFY")) )
		{
			// Call an actor function at a point of a sequence.
			UMesh* Mesh;
			FName SeqName;
			FMeshAnimNotify Notify;
			if
			(	ParseObject<UMesh>( Str, TEXT("MESH="), Mesh, ANY_PACKAGE )
			&&	Parse( Str, TEXT("SEQ="), SeqName )
			&&	Parse( Str, TEXT("TIME="), Notify.Time )
			&&	Parse( Str, TEXT("FUNCTION="), Notify.Function ) )
			{
				FMeshAnimSeq* Seq = Mesh->GetAnimSeq( SeqName );
				if( Seq )
					new(Seq->Notifys)FMeshAnimNotify( Notify );
				else
					Ar.Logf( NAME_ExecWarning, TEXT("Unknown sequence '%s' in MESH NOTIFY"), *SeqName );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad MESH NOTIFY: %s"), InStr );
			return 1;
		}
	}
	else if( ParseCommand(&Str,TEXT("AUDIO")) )
	{
		if( ParseCommand(&Str,TEXT("IMPORT")) )
		{
			// Import a sound through NEW SOUND, counting the memory it takes.
			FString File, Name, Group;
			Parse( Str, TEXT("FILE="), File );
			FString PkgName = ParentContext ? ParentContext->GetName() : Level->GetOuter()->GetName();
			Parse( Str, TEXT("PACKAGE="), PkgName );
			UPackage* Pkg = CreatePackage( NULL, *PkgName );
			if( Parse( Str, TEXT("GROUP="), Group ) && Group )
				Pkg = CreatePackage( Pkg, *Group );
			FString Cmd = FString(TEXT("")) + TEXT("NEW SOUND FILE=") + File + TEXT(" PACKAGE=") + PkgName;
			if( Parse( Str, TEXT("GROUP="), Group ) )
				Cmd = Cmd + TEXT(".") + Group;
			if( Parse( Str, TEXT("NAME="), Name ) )
				Cmd = Cmd + TEXT(" NAME=") + Name;
			GSoundMem -= GMalloc->GetCurrentUsed();
			UBOOL Result = SafeExec( *Cmd, Ar );
			GSoundMem += GMalloc->GetCurrentUsed();
			return Result;
		}
	}
	// No code, but it sets how much VC6 expands inline in this function.
	EMPTY_STATEMENTS(24)
	return 0;
	unguardf(( TEXT("(%s)"), InStr ));
}

/*-----------------------------------------------------------------------------
	Camera helpers.
-----------------------------------------------------------------------------*/

// Finds the first viewport that isn't orthographic, and the camera actor
// that belongs to it (the one tagged with the viewport's name).
// FUNCTION: EDITOR 0x10289A50
static void FindPerspectiveViewport( UClient* Client, ULevel* Level, UViewport*& Viewport, AActor*& Camera )
{
	for( INT i=0; i<Client->Viewports.Num(); i++ )
	{
		if( Client->Viewports(i) && !Client->Viewports(i)->IsOrtho() )
		{
			Viewport = Client->Viewports(i);
			break;
		}
	}
	if( Viewport )
	{
		for( INT j=0; j<Level->Actors.Num(); j++ )
		{
			if
			(	Level->Actors(j)
			&&	Cast<ACamera>(Level->Actors(j))
			&&	appStricmp( *Level->Actors(j)->Tag, Viewport->GetName() )==0 )
			{
				Camera = Level->Actors(j);
				break;
			}
		}
	}
}

// An angle in rotation units as whole degrees, from -180 to 180.
// FUNCTION: EDITOR 0x10289C80
static INT RotationToDegrees( INT Angle )
{
	while( Angle<-32768 )
		Angle += 65536;
	while( Angle>32767 )
		Angle -= 65536;
	return appRound( Angle / 16384.f * 90.f );
}

/*-----------------------------------------------------------------------------
	Duplicate actors.
-----------------------------------------------------------------------------*/

// Engine helper, declared here without the import attribute.
void C3DDestroyActor( AActor* Actor );

// Removes a duplicate actor from the level.
// FUNCTION: EDITOR 0x10289D00
static void DestroyDuplicate( ULevel* Level, AActor* Actor )
{
	C3DDestroyActor( Actor );
	Level->DestroyActor( Actor );
}

//
// Finds actors entered twice in the level's list, brushes with the same
// shape in the same place, and other actors of the same class sharing a
// location, rotation and tag. With Fix they are removed, otherwise they
// are logged and counted. Returns whether any were found.
//
// FUNCTION: EDITOR 0x10289D30
INT UEditorEngine::CheckForDups( ULevel* Level, INT& NumDupActors, INT& NumDupBrushes, INT Fix )
{
	NumDupBrushes = 0;
	NumDupActors = 0;
	SelectNone( Level, 0 );
	for( INT i=0; i<Level->Actors.Num(); i++ )
	{
		AActor* A = Level->Actors(i);
		if( A && !Cast<ACamera>(A) )
		{
			for( INT j=i+1; j<Level->Actors.Num(); j++ )
			{
				AActor* B = Level->Actors(j);
				if( B && !Cast<ACamera>(B) )
				{
					if( A==B )
					{
						if( Fix )
						{
							Level->Actors(i) = NULL;
							break;
						}
						else
						{
							debugf( TEXT("ACTOR ERROR: Duplicate entries in the actor array point to the same actor '%s'."), A->GetName() );
							NumDupActors++;
						}
					}
					else if
					(	A->GetClass()==B->GetClass()
					&&	A->Location==B->Location
					&&	A->Rotation==B->Rotation
					&&	A->PrePivot==B->PrePivot
					&&	A->Tag==B->Tag )
					{
						if( A->IsBrush() )
						{
							ABrush* BrushA = (ABrush*)A;
							ABrush* BrushB = (ABrush*)B;
							if
							(	BrushA->CsgOper==BrushB->CsgOper
							&&	BrushA->PostPivot==BrushB->PostPivot
							&&	BrushA->MainScale==BrushB->MainScale
							&&	BrushA->PostScale==BrushB->PostScale
							&&	BrushA->PolyFlags==BrushB->PolyFlags )
							{
								UModel* ModelA = BrushA->Brush;
								UModel* ModelB = BrushB->Brush;
								UPolys* PolysA = ModelA->Polys;
								UPolys* PolysB = ModelB->Polys;
								if( PolysA->Element.Num()==PolysB->Element.Num() )
								{
									for( INT k=0; k<PolysA->Element.Num(); k++ )
									{
										if( PolysA->Element(k).Base!=PolysB->Element(k).Base || PolysA->Element(k).Texture!=PolysB->Element(k).Texture )
											break;
										if( PolysA->Element(k).NumVertices==PolysB->Element(k).NumVertices )
										{
											for( INT v=0; v<PolysA->Element(k).NumVertices; v++ )
												if( PolysA->Element(k).Vertex[v]!=PolysB->Element(k).Vertex[v] )
													break;
											if( v!=PolysA->Element(k).NumVertices )
												break;
										}
									}
									if( k!=PolysA->Element.Num() )
										continue;
									if( Fix )
									{
										DestroyDuplicate( Level, A );
										i--;
										break;
									}
									else
									{
										debugf( TEXT("BRUSH ERROR: Duplicate brushes ('%s' and '%s') found. (JumpPos %d %d %d)"), A->GetName(), B->GetName(), appRound(A->Location.X), appRound(A->Location.Y), appRound(A->Location.Z) );
										NumDupBrushes++;
									}
								}
							}
						}
						else
						{
							if( Fix )
							{
								DestroyDuplicate( Level, A );
								i--;
								break;
							}
							else
							{
								debugf( TEXT("ACTOR ERROR: Similar actors ('%s' and '%s') found occupying same world location. (JumpPos %d %d %d)"), A->GetName(), B->GetName(), appRound(A->Location.X), appRound(A->Location.Y), appRound(A->Location.Z) );
								NumDupActors++;
							}
						}
					}
				}
			}
		}
	}
	return NumDupActors!=0 || NumDupBrushes!=0;
}

/*-----------------------------------------------------------------------------
	Exec.
-----------------------------------------------------------------------------*/

// Editor callbacks sent from here (EdHook.cpp has the others).
enum
{
	EDC_SelPolyChange	= 20,
	EDC_MapChange		= 42,
};

// The editor's modes (UnEditor.cpp has the rest).
enum
{
	EM_ViewportMove		= 1,
	EM_ViewportZoom		= 2,
	EM_BrushRotate		= 5,
	EM_BrushSheer		= 6,
	EM_BrushScale		= 7,
	EM_BrushStretch		= 8,
	EM_TexturePan		= 11,
	EM_TextureRotate	= 13,
	EM_TextureScale		= 14,
	EM_BrushSnap		= 18,
};

//
// The editor's command line: brushes, the BSP, actors, polygons, textures,
// modes, cameras and levels. SafeExec gets the command first.
//
// FUNCTION: EDITOR 0x1028A9F0
UBOOL UEditorEngine::Exec( const TCHAR* Stream, FOutputDevice& Ar )
{
	TCHAR ErrorTemp[256]=TEXT("Setup: ");
	guard(UEditorEngine::Exec);
	UBOOL Processed=0;
	_WORD Word1, Word2, Word4;
	INT Index1;
	TCHAR TempStr[256], TempFname[256], TempName[256], Temp[256];
	INT FovDeg, NewRoll;

	if( appStrlen(Stream)<200 )
	{
		appStrcat( ErrorTemp, Stream );
		debugf( NAME_Cmd, Stream );
	}

	UModel* Brush = Level ? Level->Brush()->Brush : NULL;
	appStrncpy( Temp, Stream, 256 );
	const TCHAR* Str = &Temp[0];
	appStrncpy( ErrorTemp, Str, 79 );
	ErrorTemp[79]=0;

	//
	// Brushes.
	//
	if( SafeExec( Stream, Ar ) )
	{
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("BRUSH")) )
	{
		if( ParseCommand(&Str,TEXT("APPLYTRANSFORM")) )
		{
			goto ApplyXf;
		}
		else if( ParseCommand(&Str,TEXT("SET")) )
		{
			// Replace the builder brush's polygons with the ones that follow.
			Trans->Begin( TEXT("Brush Set") );
			Brush->Modify();
			Constraints.Snap( NULL, Level->Brush()->Location, FVector(0,0,0), Level->Brush()->Rotation );
			FModelCoords TempCoords;
			Level->Brush()->BuildCoords( &TempCoords, NULL );
			Level->Brush()->Location -= Level->Brush()->PrePivot.TransformVectorBy( TempCoords.PointXform );
			Level->Brush()->PrePivot = FVector(0,0,0);
			Brush->Polys->Element.Empty();
			UPolysFactory* It = new UPolysFactory;
			It->FactoryCreateText( UPolys::StaticClass(), Brush->Polys->GetOuter(), Brush->Polys->GetName(), 0, Brush->Polys, TEXT("t3d"), Stream, Stream+appStrlen(Stream), GWarn );
			bspValidateBrush( Brush, 1, 1 );
			Brush->BuildBound();
			Trans->End();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("MORE")) )
		{
			// Add the polygons that follow to the builder brush.
			Trans->Continue();
			Brush->Modify();
			UPolysFactory* It = new UPolysFactory;
			It->FactoryCreateText( UPolys::StaticClass(), Brush->Polys->GetOuter(), Brush->Polys->GetName(), 0, Brush->Polys, TEXT("t3d"), Stream, Stream+appStrlen(Stream), GWarn );
			bspValidateBrush( Level->Brush()->Brush, 1, 1 );
			Brush->BuildBound();
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("RESET")) )
		{
			Trans->Begin( TEXT("Brush Reset") );
			Level->Brush()->Modify();
			Level->Brush()->InitPosRotScale();
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("MIRROR")) )
		{
			Trans->Begin( TEXT("Brush Mirror") );
			Level->Brush()->Modify();
			if( ParseCommand(&Str,TEXT("X")) )
				Level->Brush()->MainScale.Scale.X *= -1.0;
			if( ParseCommand(&Str,TEXT("Y")) )
				Level->Brush()->MainScale.Scale.Y *= -1.0;
			if( ParseCommand(&Str,TEXT("Z")) )
				Level->Brush()->MainScale.Scale.Z *= -1.0;
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SCALE")) )
		{
			Trans->Begin( TEXT("Brush Scale") );
			Level->Brush()->Modify();
			if( ParseCommand(&Str,TEXT("RESET")) )
			{
				Level->Brush()->MainScale = GMath.UnitScale;
				Level->Brush()->PostScale = GMath.UnitScale;
			}
			else
			{
				GetFVECTOR( Str, Level->Brush()->MainScale.Scale );
				Parse( Str, TEXT("SHEER="), Level->Brush()->MainScale.SheerRate );
				if( Parse( Str, TEXT("SHEERAXIS="), TempStr, 255 ) )
				{
					if( appStricmp(TempStr,TEXT("XY"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_XY;
					else if( appStricmp(TempStr,TEXT("XZ"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_XZ;
					else if( appStricmp(TempStr,TEXT("YX"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_YX;
					else if( appStricmp(TempStr,TEXT("YZ"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_YZ;
					else if( appStricmp(TempStr,TEXT("ZX"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_ZX;
					else if( appStricmp(TempStr,TEXT("ZY"))==0 )
						Level->Brush()->MainScale.SheerAxis = SHEER_ZY;
					else
						Level->Brush()->MainScale.SheerAxis = SHEER_None;
				}
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ROTATETO")) )
		{
			Trans->Begin( TEXT("Brush RotateTo") );
			Level->Brush()->Modify();
			GetFROTATOR( Str, Level->Brush()->Rotation, 256 );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ROTATEREL")) )
		{
			Trans->Begin( TEXT("Brush RotateRel") );
			Level->Brush()->Modify();
			FRotator TempRotation(0,0,0);
			GetFROTATOR( Str, TempRotation, 256 );
			Level->Brush()->Rotation += TempRotation;
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("MOVETO")) )
		{
			Trans->Begin( TEXT("Brush MoveTo") );
			Level->Brush()->Modify();
			GetFVECTOR( Str, Level->Brush()->Location );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("MOVEREL")) )
		{
			Trans->Begin( TEXT("Brush MoveRel") );
			Level->Brush()->Modify();
			FVector TempVector( 0, 0, 0 );
			GetFVECTOR( Str, TempVector );
			Level->Brush()->Location.AddBounded( TempVector );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ADD")) )
		{
			// Add the builder brush to the world.
			Trans->Begin( TEXT("Brush Add") );
			FinishAllSnaps( Level );
			INT DWord1=0;
			Parse( Str, TEXT("FLAGS="), DWord1 );
			Level->Modify();
			ABrush* NewBrush = csgAddOperation( Level->Brush(), Level, DWord1, CSG_Add );
			if( NewBrush )
				bspBrushCSG( NewBrush, Level->Model, DWord1, CSG_Add, 1 );
			Trans->End();
			RedrawLevel( Level );
			EdCallback( EDC_MapChange, 0 );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ADDMOVER")) )
		{
			// Make a mover from the builder brush.
			Trans->Begin( TEXT("Brush AddMover") );
			Level->Modify();
			FinishAllSnaps( Level );
			UClass* MoverClass = NULL;
			ParseObject<UClass>( Str, TEXT("CLASS="), MoverClass, ANY_PACKAGE );
			if( !MoverClass || !MoverClass->IsChildOf(AMover::StaticClass()) )
				MoverClass = AMover::StaticClass();
			Level->Modify();
			AMover* Actor = (AMover*)Level->SpawnActor( MoverClass, NAME_None, NULL, NULL, Level->Brush()->Location );
			if( Actor )
			{
				csgCopyBrush( Actor, Level->Brush(), 0, 0, 1 );
				Actor->PostEditChange();
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SUBTRACT")) )
		{
			Trans->Begin( TEXT("Brush Subtract") );
			FinishAllSnaps( Level );
			Level->Modify();
			ABrush* NewBrush = csgAddOperation( Level->Brush(), Level, 0, CSG_Subtract );
			if( NewBrush )
				bspBrushCSG( NewBrush, Level->Model, 0, CSG_Subtract, 1 );
			Trans->End();
			RedrawLevel( Level );
			EdCallback( EDC_MapChange, 0 );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("FROM")) )
		{
			// Make the builder brush from the world's intersection with it.
			if( ParseCommand(&Str,TEXT("INTERSECTION")) )
			{
				Ar.Log( TEXT("Brush from intersection") );
				Trans->Begin( TEXT("Brush From Intersection") );
				Brush->Modify();
				FinishAllSnaps( Level );
				bspBrushCSG( Level->Brush(), Level->Model, 0, CSG_Intersect, 0 );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("DEINTERSECTION")) )
			{
				Ar.Log( TEXT("Brush from deintersection") );
				Trans->Begin( TEXT("Brush From Deintersection") );
				Brush->Modify();
				FinishAllSnaps( Level );
				bspBrushCSG( Level->Brush(), Level->Model, 0, CSG_Deintersect, 0 );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("NEW")) )
		{
			Trans->Begin( TEXT("Brush New") );
			Brush->Modify();
			Brush->Polys->Element.Empty();
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("LOAD")) )
		{
			// Load a brush, keeping the builder brush where it is.
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				Trans->Reset( TEXT("loading brush") );
				FVector TempVector = Level->Brush()->Location;
				FRotator TempRotation = Level->Brush()->Rotation;
				LoadPackage( Level->GetOuter(), TempFname, 0 );
				Level->Brush()->Location = TempVector;
				Level->Brush()->Rotation = TempRotation;
				bspValidateBrush( Level->Brush()->Brush, 0, 1 );
				Cleanse( 1, TEXT("loading brush") );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("SAVE")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				C3DCleanUpSplines( Level );
				Ar.Logf( TEXT("Saving %s"), TempFname );
				SavePackage( Level->GetOuter(), Brush, 0, TempFname, GWarn );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("IMPORT")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				GWarn->BeginSlowTask( TEXT("Importing brush"), 1, 0 );
				Trans->Begin( TEXT("Brush Import") );
				Brush->Polys->Modify();
				Brush->Polys->Element.Empty();
				DWORD Flags=0;
				UBOOL Merge=0;
				ParseUBOOL( Str, TEXT("MERGE="), Merge );
				Parse( Str, TEXT("FLAGS="), Flags );
				Brush->Linked = 0;
				ImportObject<UPolys>( Brush->Polys->GetOuter(), Brush->Polys->GetName(), 0, TempFname );
				if( Flags )
					for( Word2=0; Word2<TempModel->Polys->Element.Num(); Word2++ )
						Brush->Polys->Element(Word2).PolyFlags |= Flags;
				for( INT i=0; i<Brush->Polys->Element.Num(); i++ )
					Brush->Polys->Element(i).iLink = i;
				if( Merge )
				{
					bspMergeCoplanars( Brush, 0, 1 );
					bspValidateBrush( Brush, 0, 1 );
				}
				Trans->End();
				GWarn->EndSlowTask();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("EXPORT")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				GWarn->BeginSlowTask( TEXT("Exporting brush"), 1, 0 );
				UExporter::ExportToFile( Brush->Polys, NULL, TempFname );
				GWarn->EndSlowTask();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
	}
	//
	// Cut and paste.
	//
	else if( ParseCommand(&Str,TEXT("EDIT")) )
	{
		if( ParseCommand(&Str,TEXT("CUT")) )
		{
			Trans->Begin( TEXT("Cut") );
			edactCopySelected( Level );
			edactDeleteSelected( Level );
			Trans->End();
			RedrawLevel( Level );
		}
		else if( ParseCommand(&Str,TEXT("COPY")) )
		{
			edactCopySelected( Level );
		}
		else if( ParseCommand(&Str,TEXT("PASTE")) )
		{
			Trans->Begin( TEXT("Cut") );
			SelectNone( Level, 1 );
			edactPasteSelected( Level );
			Trans->End();
			RedrawLevel( Level );
		}
	}
	//
	// The pivot.
	//
	else if( ParseCommand(&Str,TEXT("PIVOT")) )
	{
		if( ParseCommand(&Str,TEXT("HERE")) )
		{
			NoteActorMovement( Level );
			SetPivot( AddLocation, 0, 0 );
			FinishAllSnaps( Level );
			RedrawLevel( Level );
		}
		else if( ParseCommand(&Str,TEXT("SNAPPED")) )
		{
			NoteActorMovement( Level );
			SetPivot( AddLocation, 1, 0 );
			FinishAllSnaps( Level );
			RedrawLevel( Level );
		}
	}
	//
	// AI paths.
	//
	else if( ParseCommand(&Str,TEXT("PATHS")) )
	{
		if( ParseCommand(&Str,TEXT("BUILD")) )
		{
			Ar.Logf( TEXT("PATHS BUILD NO LONGER EXISTS - THE COLLECTIVE!") );
		}
		else if( ParseCommand(&Str,TEXT("SHOW")) )
		{
			FPathBuilder Builder;
			Trans->Reset( TEXT("Paths") );
			INT NumPaths = Builder.showPaths( Level );
			RedrawLevel( Level );
			Ar.Logf( TEXT(" %d Paths are visible!"), NumPaths );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("HIDE")) )
		{
			FPathBuilder Builder;
			Trans->Reset( TEXT("Paths") );
			INT NumPaths = Builder.hidePaths( Level );
			RedrawLevel( Level );
			Ar.Logf( TEXT(" %d Paths are hidden!"), NumPaths );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("REMOVE")) )
		{
			FPathBuilder Builder;
			Trans->Reset( TEXT("Paths") );
			INT NumPaths = Builder.removePaths( Level );
			RedrawLevel( Level );
			Ar.Logf( TEXT("Removed %d Paths"), NumPaths );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("UNDEFINE")) )
		{
			FPathBuilder Builder;
			Trans->Reset( TEXT("Paths") );
			Builder.undefinePaths( Level );
			RedrawLevel( Level );
		}
		else if( ParseCommand(&Str,TEXT("DEFINE")) )
		{
			FPathBuilder Builder;
			Trans->Reset( TEXT("Paths") );
			Builder.undefinePaths( Level );
			Builder.definePaths( Level );
			RedrawLevel( Level );
			Processed = 1;
		}
	}
	//
	// The BSP.
	//
	else if( ParseCommand(&Str,TEXT("BSP")) )
	{
		if( ParseCommand(&Str,TEXT("REBUILD")) )
		{
			// BSP REBUILD [LAME/GOOD/OPTIMAL] [BALANCE=0-100] [ZONES] [OPTGEOM]
			Trans->Reset( TEXT("rebuilding Bsp") );
			Ar.Log( TEXT("Bsp Rebuild") );
			EBspOptimization BspOpt;
			if( ParseCommand(&Str,TEXT("LAME")) )
				BspOpt = BSP_Lame;
			else if( ParseCommand(&Str,TEXT("GOOD")) )
				BspOpt = BSP_Good;
			else if( ParseCommand(&Str,TEXT("OPTIMAL")) )
				BspOpt = BSP_Optimal;
			else
				BspOpt = BSP_Good;
			if( !Parse( Str, TEXT("BALANCE="), Word2 ) )
				Word2 = 50;

			// The level remembers how it was built.
			Level->GetLevelInfo()->LastBuildBSPOpt = BspOpt;
			Level->GetLevelInfo()->LastBuildBSPBalance = Word2;

			GWarn->BeginSlowTask( TEXT("Rebuilding Bsp"), 1, 0 );
			GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Building polygons") );
			bspBuildFPolys( Level->Model, 1, 0 );
			GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Merging planars") );
			bspMergeCoplanars( Level->Model, 0, 0 );
			GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Partitioning") );
			bspBuild( Level->Model, BspOpt, Word2, 0, 0 );
			if( Parse( Str, TEXT("ZONES"), TempStr, 1 ) )
			{
				GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Building visibility zones") );
				TestVisibility( Level, Level->Model, 0, 0 );
			}
			if( Parse( Str, TEXT("OPTGEOM"), TempStr, 1 ) )
			{
				GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Optimizing geometry") );
				bspOptGeom( Level->Model );
			}
			Level->Model->Polys->Element.Empty();
			GWarn->EndSlowTask();
			GCache.Flush();
			RedrawLevel( Level );
			EdCallback( EDC_MapChange, 0 );
			Processed = 1;
		}
	}
	//
	// Lighting.
	//
	else if( ParseCommand(&Str,TEXT("LIGHT")) )
	{
		if( ParseCommand(&Str,TEXT("APPLY")) )
		{
			UBOOL Selected=0;
			ParseUBOOL( Str, TEXT("SELECTED="), Selected );
			shadowIlluminateBsp( Level, Selected );
			GCache.Flush();
			RedrawLevel( Level );
			Processed = 1;
		}
	}
	//
	// The map.
	//
	else if( ParseCommand(&Str,TEXT("MAP")) )
	{
		if( ParseCommand(&Str,TEXT("GRID")) )
		{
			// Settle the snaps on the old grid first.
			FinishAllSnaps( Level );
			GetFVECTOR( Str, Constraints.GridSize );
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ROTGRID")) )
		{
			FinishAllSnaps( Level );
			if( GetFROTATOR( Str, Constraints.RotGridSize, 256 ) )
				RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SELECT")) )
		{
			Trans->Begin( TEXT("Select") );
			if( ParseCommand(&Str,TEXT("ADDS")) )
				mapSelectOperation( Level, CSG_Add );
			else if( ParseCommand(&Str,TEXT("SUBTRACTS")) )
				mapSelectOperation( Level, CSG_Subtract );
			else if( ParseCommand(&Str,TEXT("SEMISOLIDS")) )
				mapSelectFlags( Level, PF_Semisolid );
			else if( ParseCommand(&Str,TEXT("NONSOLIDS")) )
				mapSelectFlags( Level, PF_NotSolid );
			else if( ParseCommand(&Str,TEXT("FIRST")) )
				mapSelectFirst( Level );
			else if( ParseCommand(&Str,TEXT("LAST")) )
				mapSelectLast( Level );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("DELETE")) )
		{
			Exec( TEXT("ACTOR DELETE"), Ar );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("BRUSH")) )
		{
			if( ParseCommand(&Str,TEXT("GET")) )
			{
				Trans->Begin( TEXT("Brush Get") );
				mapBrushGet( Level );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("PUT")) )
			{
				Trans->Begin( TEXT("Brush Put") );
				mapBrushPut( Level );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("SENDTO")) )
		{
			if( ParseCommand(&Str,TEXT("FIRST")) )
			{
				Trans->Begin( TEXT("Map SendTo Front") );
				mapSendToFirst( Level );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("LAST")) )
			{
				Trans->Begin( TEXT("Map SendTo Back") );
				mapSendToLast( Level );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("REBUILD")) )
		{
			Trans->Reset( TEXT("rebuilding map") );
			csgRebuild( Level );
			GCache.Flush();
			RedrawLevel( Level );
			EdCallback( EDC_MapChange, 0 );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("NEW")) )
		{
			Trans->Reset( TEXT("clearing map") );
			Level->RememberActors();
			Level = new( Level->GetOuter(), TEXT("MyLevel") )ULevel( this, 0 );
			Level->ReconcileActors();
			ResetSound();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			EdCallback( EDC_MapChange, 0 );
			Cleanse( 1, TEXT("starting new map") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("LOAD")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				Trans->Reset( TEXT("loading map") );
				GWarn->BeginSlowTask( TEXT("Loading map"), 1, 0 );
				Level->RememberActors();
				ResetLoaders( Level->GetOuter(), 0, 0 );
				LoadPackage( Level->GetOuter(), TempFname, LOAD_Forgiving );

				// The C3D mesh states of the old level go.
				for( INT i=0; i<Level->Actors.Num(); i++ )
				{
					AActor* Actor = Level->Actors(i);
					if( Actor && Actor->C3DOurMeshState )
						Actor->C3DOurMeshState = NULL;
				}
				{
					for( TObjectIterator<UC3DMESHSTATE> MeshStates; MeshStates; ++MeshStates )
						delete *MeshStates;
				}
				if( Level->GetLevelInfo() )
					Level->GetLevelInfo()->bBegunPlay = 0;
				while( Level->AudioTracker.Playing.Num()>0 )
					Level->AudioTracker.Playing.Remove( 0 );

				// The level is named after the file, without its path or extension.
				TCHAR* MapName = TempFname;
				while( 1 )
				{
					if( appStrchr(MapName,PATH_SEPARATOR[0]) )
						MapName = appStrchr(MapName,PATH_SEPARATOR[0])+1;
					else if( appStrchr(MapName,'/') )
						MapName = appStrchr(MapName,'/')+1;
					else if( appStrchr(MapName,':') )
						MapName = appStrchr(MapName,':')+1;
					else
						break;
				}
				TCHAR* Period = appStrchr(MapName,'.');
				if( Period )
					*Period = 0;
				Level->GetLevelInfo()->LevelName = MapName;

				Level->Engine = this;
				Level->ReconcileActors();
				ResetSound();
				bspValidateBrush( Level->Brush()->Brush, 0, 1 );
				GWarn->EndSlowTask();
				RedrawLevel( Level );
				EdCallback( EDC_MapChange, 0 );
				NoteSelectionChange( Level );
				Level->SetFlags( RF_Transactional );
				Level->Model->SetFlags( RF_Transactional );
				if( Level->Model->Polys )
					Level->Model->Polys->SetFlags( RF_Transactional );
				for( TObjectIterator<AActor> It; It; ++It )
				{
					for( INT i=0; i<Level->Actors.Num(); i++ )
						if( *It==Level->Actors(i) )
							break;
					if( i==Level->Actors.Num() )
					{
						It->bDeleteMe = 1;
					}
					else
					{
						It->bDeleteMe = 0;
						if( Cast<ACamera>(*It) )
							It->ClearFlags( RF_Transactional );
						else
							It->SetFlags( RF_Transactional );
					}
				}

				// Offer to fix actors and brushes that sit on top of each other.
				INT NumActors, NumBrushes;
				if( CheckForDups( Level, NumActors, NumBrushes, 0 ) )
					if( GWarn->YesNof( TEXT("%d Duplicate Actors and %d Duplicate Brushes were found in this level (see log window for details). Perform automatic fix?"), NumActors, NumBrushes ) )
						if( GWarn->YesNof( TEXT("DANGER: Make sure you have checked the log first and backed up this map. Are you sure you want to perform automatic fix?") ) )
							CheckForDups( Level, NumActors, NumBrushes, 1 );
				GCache.Flush();
				Cleanse( 0, TEXT("loading map") );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SAVE")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				Level->ShrinkLevel();
				Level->CleanupDestroyed( 1 );
				ALevelInfo* OldInfo = FindObject<ALevelInfo>( Level->GetOuter(), TEXT("LevelInfo0") );
				if( OldInfo && OldInfo!=Level->GetLevelInfo() )
					OldInfo->Rename();
				if( Level->GetLevelInfo()!=OldInfo )
					Level->GetLevelInfo()->Rename( TEXT("LevelInfo0") );
				INT Rebuilt=0;
				Parse( Str, TEXT("REBUILT="), Rebuilt );
				Level->GetLevelInfo()->bRebuilt = Rebuilt;
				debugf( TEXT("REBUILT: %d"), Rebuilt );

				// What the map browser shows without loading the map.
				ULevelSummary* Summary = Level->GetLevelInfo()->Summary = new( Level->GetOuter(), TEXT("LevelSummary"), RF_Public )ULevelSummary;
				Summary->Title = Level->GetLevelInfo()->Title;
				Summary->Author = Level->GetLevelInfo()->Author;
				Summary->IdealPlayerCount = Level->GetLevelInfo()->IdealPlayerCount;
				Summary->RecommendedEnemies = Level->GetLevelInfo()->RecommendedEnemies;
				Summary->RecommendedTeammates = Level->GetLevelInfo()->RecommendedTeammates;
				Summary->LevelEnterText = Level->GetLevelInfo()->LevelEnterText;

				GWarn->BeginSlowTask( TEXT("Saving map"), 1, 0 );
				SavePackage( Level->GetOuter(), Level, 0, TempFname, GWarn );
				GWarn->EndSlowTask();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("IMPORT")) )
		{
			Word1 = 1;
			DoImportMap:
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				Trans->Reset( TEXT("importing map") );
				GWarn->BeginSlowTask( TEXT("Importing map"), 1, 0 );
				Level->RememberActors();
				if( Word1 )
					Level = new( Level->GetOuter(), TEXT("MyLevel") )ULevel( this, 0 );
				ImportObject<ULevel>( Level->GetOuter(), Level->GetFName(), RF_Transactional, TempFname );
				GCache.Flush();
				Level->ReconcileActors();
				ResetSound();
				if( Word1 )
					SelectNone( Level, 0 );
				GWarn->EndSlowTask();
				RedrawLevel( Level );
				EdCallback( EDC_MapChange, 0 );
				NoteSelectionChange( Level );
				Cleanse( 1, TEXT("importing map") );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("IMPORTADD")) )
		{
			Word1 = 0;
			SelectNone( Level, 0 );
			goto DoImportMap;
		}
		else if( ParseCommand(&Str,TEXT("EXPORT")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				GWarn->BeginSlowTask( TEXT("Exporting map"), 1, 0 );
				for( FObjectIterator It; It; ++It )
					It->ClearFlags( RF_TagImp | RF_TagExp );
				UExporter::ExportToFile( Level, NULL, TempFname );
				GWarn->EndSlowTask();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SETBRUSH")) )
		{
			// Set the properties of the selected brushes.
			Trans->Begin( TEXT("Set Brush Properties") );
			Word1 = 0;
			INT SetPolyFlags = 0;
			INT ClearFlags = 0;
			FName GroupName = NAME_None;
			if( Parse( Str, TEXT("COLOR="), Word2 ) )
				Word1 |= MSB_BrushColor;
			if( Parse( Str, TEXT("GROUP="), GroupName ) )
				Word1 |= MSB_Group;
			if( Parse( Str, TEXT("SETFLAGS="), SetPolyFlags ) )
				Word1 |= MSB_PolyFlags;
			if( Parse( Str, TEXT("CLEARFLAGS="), ClearFlags ) )
				Word1 |= MSB_PolyFlags;
			mapSetBrush( Level, (EMapSetBrushFlags)Word1, Word2, GroupName, SetPolyFlags, ClearFlags );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SAVEPOLYS")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 79 ) )
			{
				UBOOL DoMerge = 1;
				ParseUBOOL( Str, TEXT("MERGE="), DoMerge );
				GWarn->BeginSlowTask( TEXT("Exporting map polys"), 1, 0 );
				GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Building polygons") );
				bspBuildFPolys( Level->Model, 0, 0 );
				if( DoMerge )
				{
					GWarn->StatusUpdatef( 0, 0, TEXT("%s"), TEXT("Merging planars") );
					bspMergeCoplanars( Level->Model, 0, 1 );
				}
				UExporter::ExportToFile( Level->Model->Polys, NULL, TempFname );
				Level->Model->Polys->Element.Empty();
				GWarn->EndSlowTask();
				RedrawLevel( Level );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("IMPORTALL")) )
		{
			// Import every .t3d map, rebuild it and save it as a .dsm, with all
			// texture and sound packages loaded first.
			FString Pattern;
			Pattern = TEXT("*.t3d");
			FString Spec = FString(TEXT("..")) * TEXT("Maps") * Pattern;
			TArray<FString> Maps = GFileManager->FindFiles( *Spec, 1, 0 );
			if( Maps.Num()==0 )
				GError->Logf( TEXT("Can't find files matching %s"), *Spec );
			Spec = FString(TEXT("..\\Textures\\*.utx"));
			TArray<FString> TextureFiles = GFileManager->FindFiles( *Spec, 1, 0 );
			for( INT i=0; i<TextureFiles.Num(); i++ )
			{
				GWarn->Logf( TEXT("Loading Texture Package '%s'..."), TextureFiles(i) );
				if( !LoadPackage( NULL, *TextureFiles(i), LOAD_NoWarn ) )
					GError->Logf( TEXT("ERROR: Can't load package '%s'"), TextureFiles(i) );
			}
			Spec = FString(TEXT("..\\Sounds\\*.uax"));
			TArray<FString> SoundPackages = GFileManager->FindFiles( *Spec, 1, 0 );
			for( i=0; i<SoundPackages.Num(); i++ )
			{
				GWarn->Logf( TEXT("Loading Sound Package '%s'..."), SoundPackages(i) );
				if( !LoadPackage( NULL, *SoundPackages(i), LOAD_NoWarn ) )
					GError->Logf( TEXT("ERROR: Can't load package '%s'"), SoundPackages(i) );
			}
			for( i=0; i<Maps.Num(); i++ )
			{
				FString Line = FString(TEXT("MAP IMPORT FILE=..\\Maps\\")) + Maps(i).LeftChop(3) + FString(TEXT("T3D"));
				Exec( *Line, *GLog );
				Exec( TEXT("MAP REBUILD"), *GLog );
				Exec( TEXT("BSP REBUILD GOOD BALANCE=15 ZONES OPTGEOM"), *GLog );
				Exec( TEXT("LIGHT APPLY SELECTED=off"), *GLog );
				Exec( TEXT("PATHS DEFINE"), *GLog );
				Line = FString(TEXT("MAP SAVE FILE=..\\Maps\\")) + Maps(i).LeftChop(3) + FString(TEXT("DSM"));
				Exec( *Line, *GLog );
				Exec( TEXT("MAP NEW"), *GLog );
			}
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("REBUILDALL")) )
		{
			// Define the paths of every map that hasn't been batch rebuilt.
			FString Pattern;
			Pattern = TEXT("*.dsm");
			FString Spec = FString(TEXT("..")) * TEXT("Maps") * Pattern;
			TArray<FString> Maps = GFileManager->FindFiles( *Spec, 1, 0 );
			if( Maps.Num()==0 )
				GError->Logf( TEXT("Can't find files matching %s"), *Spec );
			for( INT i=0; i<Maps.Num(); i++ )
			{
				FString Line = FString(TEXT("MAP LOAD FILE=..\\Maps\\")) + Maps(i).LeftChop(3) + FString(TEXT("DSM REDRAW=OFF"));
				Exec( *Line, *GLog );
				UBOOL Changed = 0;
				if( !Level->GetLevelInfo()->bRebuilt )
				{
					Exec( TEXT("PATHS DEFINE"), *GLog );
					Changed = 1;
				}
				if( Changed )
				{
					Line = FString(TEXT("MAP SAVE FILE=..\\Maps\\")) + Maps(i).LeftChop(3) + FString(TEXT("DSM REBUILT=1"));
					Exec( *Line, *GLog );
				}
				else debugf( TEXT("***** Map is either up to date or is flagged to refuse 'Full rebuild' *****") );
				Exec( TEXT("MAP NEW"), *GLog );
			}
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("VERIFYALL")) )
		{
			// Log the settings of every map, flagging the ones built wrongly.
			FString Pattern;
			Pattern = TEXT("*.dsm");
			FString Spec = FString(TEXT("..")) * TEXT("Maps") * Pattern;
			TArray<FString> Maps = GFileManager->FindFiles( *Spec, 1, 0 );
			if( Maps.Num()==0 )
				GError->Logf( TEXT("Can't find files matching %s"), *Spec );
			for( INT i=0; i<Maps.Num(); i++ )
			{
				FString Line = FString(TEXT("MAP LOAD FILE=..\\Maps\\")) + Maps(i).LeftChop(3) + FString(TEXT("DSM REDRAW=OFF"));
				Exec( *Line, *GLog );
				debugf( TEXT("") );
				debugf( TEXT("") );
				debugf( TEXT("") );
				debugf( TEXT("******************************************") );
				debugf( TEXT("******************************************") );
				debugf( TEXT("******************************************") );
				debugf( TEXT("VERIFY - MAP: %s"), *Maps(i) );
				debugf( TEXT("------------------------------------------") );
				debugf( TEXT("Level Title: %s"), *Level->GetLevelInfo()->Title );
				debugf( TEXT("Level Name: %s"), *Level->GetLevelInfo()->LevelName );
				debugf( TEXT("------------------------------------------") );
				debugf( TEXT("Dialog FIle: %s"), *Level->GetLevelInfo()->DialogFile );
				debugf( TEXT("------------------------------------------") );
				INT BspOpt = Level->GetLevelInfo()->LastBuildBSPOpt;
				debugf( TEXT("Last rebuild: %s"), BspOpt==BSP_Lame ? TEXT("Lame") : BspOpt==BSP_Good ? TEXT("GOOD") : BspOpt==BSP_Optimal ? TEXT("OPTIMAL") : TEXT("UNKNOWN") );
				if( BspOpt!=BSP_Optimal )
					debugf( TEXT("ERROR: Map was not rebuilt using 'Optimal' settings") );
				debugf( TEXT("Batch Rebuilt = %s"), Level->GetLevelInfo()->bRebuilt ? TEXT("True") : TEXT("False") );
				if( !Level->GetLevelInfo()->bRebuilt )
					debugf( TEXT("ERROR: Map has not been batch rebuilt.... paths may be corrupt") );
				debugf( TEXT("------------------------------------------") );
				debugf( TEXT("COMMUNICATOR SETTINGS:") );
				if( Level->GetLevelInfo()->bSisko )
					debugf( TEXT("                      Sisko") );
				if( Level->GetLevelInfo()->bWorf )
					debugf( TEXT("                      Worf") );
				if( Level->GetLevelInfo()->bKira )
					debugf( TEXT("                      Kira") );
				if( Level->GetLevelInfo()->bObrien )
					debugf( TEXT("                      Obrien") );
				if( Level->GetLevelInfo()->bDax )
					debugf( TEXT("                      Dax") );
				if( Level->GetLevelInfo()->bBashir )
					debugf( TEXT("                      Bashir") );
				if( Level->GetLevelInfo()->bOdo )
					debugf( TEXT("                      Odo") );
				if( Level->GetLevelInfo()->bGarak )
					debugf( TEXT("                      Garak") );
				if( Level->GetLevelInfo()->bObanak )
					debugf( TEXT("                      Obanak") );
				debugf( TEXT("") );
				debugf( TEXT("Sisko Mesh: %s"), Level->GetLevelInfo()->SiskoMesh==0 ? TEXT("Normal") : Level->GetLevelInfo()->SiskoMesh==1 ? TEXT("EVA") : TEXT("ES") );
				debugf( TEXT("Kira Mesh : %s"), Level->GetLevelInfo()->KiraMesh==0 ? TEXT("Normal") : Level->GetLevelInfo()->KiraMesh==1 ? TEXT("EVA") : TEXT("Cardassian") );
				debugf( TEXT("Worf Mesh : %s"), Level->GetLevelInfo()->WorfMesh==0 ? TEXT("Normal") : Level->GetLevelInfo()->WorfMesh==1 ? TEXT("EVA") : TEXT("ES") );
				debugf( TEXT("------------------------------------------") );
				debugf( TEXT("CanBeamDownItems: %s"), Level->GetLevelInfo()->bCanBeamDownItems ? TEXT("True") : TEXT("False") );
				debugf( TEXT("NoActionLevel: %s"), Level->GetLevelInfo()->bNoActionLevel ? TEXT("True") : TEXT("False") );
				debugf( TEXT("******************************************") );
				debugf( TEXT("******************************************") );
				debugf( TEXT("******************************************") );
				Exec( TEXT("MAP NEW"), *GLog );
			}
			Processed = 1;
		}
	}
	//
	// Selection.
	//
	else if( ParseCommand(&Str,TEXT("SELECT")) )
	{
		if( ParseCommand(&Str,TEXT("NONE")) )
		{
			Trans->Begin( TEXT("Select None") );
			SelectNone( Level, 1 );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( Parse( Str, TEXT("NAME="), TempName, NAME_SIZE ) )
		{
			// Select the actor of that name and bring the views to it.
			Trans->Begin( TEXT("Select a specific actor") );
			Level->Modify();
			SelectNone( Level, 0 );
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && appStricmp(Actor->GetName(),TempName)==0 )
				{
					Actor->bSelected = 1;
					UViewport* Viewport = NULL;
					AActor* Camera = NULL;
					for( INT j=0; j<Client->Viewports.Num(); j++ )
						Client->Viewports(j)->Actor->Location = Actor->Location;

					// The perspective view stands back from it.
					FindPerspectiveViewport( Client, Level, Viewport, Camera );
					if( Viewport )
						Viewport->Actor->Location = Actor->Location - Viewport->Actor->ViewRotation.Vector() * 50.f;
				}
			}
			Trans->End();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			Processed = 1;
		}
		Processed = 1;
	}
	else if( ParseCommand(&Str,TEXT("DELETE")) )
	{
		return Exec( TEXT("ACTOR DELETE"), *GLog );
	}
	else if( ParseCommand(&Str,TEXT("DUPLICATE")) )
	{
		return Exec( TEXT("ACTOR DUPLICATE"), *GLog );
	}
	//
	// Actors.
	//
	else if( ParseCommand(&Str,TEXT("ACTOR")) )
	{
		if( ParseCommand(&Str,TEXT("VERIFY")) )
		{
			// Select actors that are in the level's list more than once.
			SelectNone( Level, 0 );
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor )
				{
					for( INT j=i+1; j<Level->Actors.Num(); j++ )
					{
						AActor* Other = Level->Actors(j);
						if( Actor==Other )
							Actor->bSelected = 1;
					}
				}
			}
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ADDATCAMERA")) )
		{
			// Add an actor where the perspective view's camera is, facing
			// the same way.
			UClass* Class;
			if( ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE ) )
			{
				UViewport* Viewport = NULL;
				AActor* Camera = NULL;
				AActor* Default = Class->GetDefaultActor();
				FVector Collision = FVector( Default->CollisionRadius, Default->CollisionRadius, Default->CollisionHeight );
				FindPerspectiveViewport( Client, Level, Viewport, Camera );
				if( Camera )
				{
					AddActor( Level, Class, Camera->Location );
					for( INT i=0; i<Level->Actors.Num(); i++ )
					{
						if( Level->Actors(i) && Level->Actors(i)->bSelected )
						{
							Level->Actors(i)->Rotation = Camera->Rotation;
							break;
						}
					}
					RedrawLevel( Level );
				}
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("ADDSPLINEATACTOR")) )
		{
			// Add a spline where the selected actor is, moving it.
			UClass* Class;
			if( ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE ) )
			{
				AActor* Target = NULL;
				for( INT i=0; i<Level->Actors.Num(); i++ )
				{
					if( Level->Actors(i) && Level->Actors(i)->bSelected )
					{
						Target = Level->Actors(i);
						break;
					}
				}
				if( Target )
				{
					AddActor( Level, Class, Target->Location );
					for( INT j=0; j<Level->Actors.Num(); j++ )
					{
						if( Level->Actors(j) && Level->Actors(j)->bSelected )
						{
							ACTVE_Spline* Spline = Cast<ACTVE_Spline>(Level->Actors(j));
							if( Spline )
							{
								// A spline added at a spline moves what that one moves.
								if( Target->IsA(ACTVE_Spline::StaticClass()) )
									Spline->MoveActorTag = Cast<ACTVE_Spline>(Target)->MoveActorTag;
								else
									Spline->MoveActorTag = Target->Tag;
								Spline->bSelected = 0;
								Target->bSelected = 1;
								Spline->Rotation = Target->Rotation;
								break;
							}
						}
					}
					RedrawLevel( Level );
					Processed = 1;
				}
			}
		}
		else if( ParseCommand(&Str,TEXT("ADD")) )
		{
			// Add an actor where the user clicked, pushed out of the surface.
			UClass* Class;
			if( ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE ) )
			{
				AActor* Default = Class->GetDefaultActor();
				FVector Collision = FVector( Default->CollisionRadius, Default->CollisionRadius, Default->CollisionHeight );
				FVector Location = AddLocation + AddPlane * (FBoxPushOut(AddPlane,Collision) + 0.1);
				AddActor( Level, Class, Location );
				RedrawLevel( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("MIRROR")) )
		{
			Trans->Begin( TEXT("Mirroring Actors") );
			FVector V( 1, 1, 1 );
			GetFVECTOR( Str, V );
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				ABrush* Actor = Cast<ABrush>(Level->Actors(i));
				if( Actor && Actor->bSelected )
				{
					Actor->Modify();
					Actor->MainScale.Scale *= V;
				}
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("HIDE")) )
		{
			if( ParseCommand(&Str,TEXT("SELECTED")) )
			{
				Trans->Begin( TEXT("Hide Selected") );
				Level->Modify();
				edactHideSelected( Level );
				Trans->End();
				RedrawLevel( Level );
				SelectNone( Level, 0 );
				NoteSelectionChange( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("UNSELECTED")) )
			{
				Trans->Begin( TEXT("Hide Unselected") );
				Level->Modify();
				edactHideUnselected( Level );
				Trans->End();
				RedrawLevel( Level );
				SelectNone( Level, 0 );
				NoteSelectionChange( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("UNHIDE")) )
		{
			// Showing everything also turns the far clipping plane off.
			ResetZClipping();
			Trans->Begin( TEXT("UnHide All") );
			Level->Modify();
			edactUnHideAll( Level );
			Trans->End();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("APPLYTRANSFORM")) )
		{
			ApplyXf:
			Trans->Begin( TEXT("Apply brush transform") );
			Level->Modify();
			edactApplyTransform( Level );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("CLIP")) )
		{
			if( ParseCommand(&Str,TEXT("Z")) )
			{
				SetZClipping();
				RedrawLevel( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("REPLACE")) )
		{
			UClass* Class;
			if( ParseCommand(&Str,TEXT("BRUSH")) )
			{
				Trans->Begin( TEXT("Replace selected brush actors") );
				Level->Modify();
				edactReplaceSelectedBrush( Level );
				Trans->End();
				RedrawLevel( Level );
				NoteSelectionChange( Level );
				Processed = 1;
			}
			else if( ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE ) )
			{
				Trans->Begin( TEXT("Replace selected non-brush actors") );
				Level->Modify();
				edactReplaceSelectedWithClass( Level, Class );
				Trans->End();
				RedrawLevel( Level );
				NoteSelectionChange( Level );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("SELECT")) )
		{
			if( ParseCommand(&Str,TEXT("NONE")) )
			{
				return Exec( TEXT("SELECT NONE"), *GLog );
			}
			else if( ParseCommand(&Str,TEXT("ALL")) )
			{
				Trans->Begin( TEXT("Select All") );
				Level->Modify();
				edactSelectAll( Level );
				Trans->End();
				RedrawLevel( Level );
				NoteSelectionChange( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("INSIDE")) )
			{
				Trans->Begin( TEXT("Select Inside") );
				Level->Modify();
				edactSelectInside( Level );
				Trans->End();
				RedrawLevel( Level );
				NoteSelectionChange( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("INVERT")) )
			{
				Trans->Begin( TEXT("Select Invert") );
				Level->Modify();
				edactSelectInvert( Level );
				Trans->End();
				RedrawLevel( Level );
				NoteSelectionChange( Level );
				Processed = 1;
			}
			else if( ParseCommand(&Str,TEXT("OFCLASS")) )
			{
				UClass* Class;
				if( ParseObject<UClass>( Str, TEXT("CLASS="), Class, ANY_PACKAGE ) )
				{
					Trans->Begin( TEXT("Select of class") );
					Level->Modify();
					edactSelectOfClass( Level, Class );
					Trans->End();
					RedrawLevel( Level );
					NoteSelectionChange( Level );
				}
				else Ar.Log( NAME_ExecWarning, TEXT("Missing class") );
				Processed = 1;
			}
		}
		else if( ParseCommand(&Str,TEXT("DELETE")) )
		{
			Trans->Begin( TEXT("Delete Actors") );
			Level->Modify();
			edactDeleteSelected( Level );
			Trans->End();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("RESET")) )
		{
			Trans->Begin( TEXT("Reset Actors") );
			Level->Modify();
			UBOOL Location=0;
			UBOOL Pivot=0;
			UBOOL Rotation=0;
			UBOOL Scale=0;
			if( ParseCommand(&Str,TEXT("LOCATION")) )
			{
				Location = 1;
				ResetPivot();
			}
			else if( ParseCommand(&Str,TEXT("PIVOT")) )
			{
				Pivot = 1;
				ResetPivot();
			}
			else if( ParseCommand(&Str,TEXT("ROTATION")) )
			{
				Rotation = 1;
			}
			else if( ParseCommand(&Str,TEXT("SCALE")) )
			{
				Scale = 1;
			}
			else if( ParseCommand(&Str,TEXT("ALL")) )
			{
				Location = Rotation = Scale = 1;
				ResetPivot();
			}
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor && Actor->bSelected )
				{
					Actor->Modify();
					if( Location )
						Actor->Location = FVector(0,0,0);
					if( Location )
						Actor->PrePivot = FVector(0,0,0);
					if( Pivot && Cast<ABrush>(Actor) )
					{
						// Move the brush so its vertices stay put without the pivot.
						ABrush* Brush = Cast<ABrush>(Actor);
						FModelCoords Coords, Uncoords;
						Brush->BuildCoords( &Coords, &Uncoords );
						Brush->Location -= Brush->PrePivot.TransformVectorBy( Coords.PointXform );
						Brush->PrePivot = FVector(0,0,0);
						Brush->PostEditChange();
					}
					if( Rotation )
						Actor->Rotation = FRotator(0,0,0);
					if( Scale )
						Actor->DrawScale = 1.0f;
					if( Scale && Cast<ABrush>(Actor) )
					{
						Cast<ABrush>(Actor)->MainScale = GMath.UnitScale;
						Cast<ABrush>(Actor)->PostScale = GMath.UnitScale;
					}
				}
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("DUPLICATE")) )
		{
			Trans->Begin( TEXT("Duplicate Actors") );
			Level->Modify();
			edactDuplicateSelected( Level );
			Trans->End();
			RedrawLevel( Level );
			NoteSelectionChange( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("ALIGN")) )
		{
			Trans->Begin( TEXT("Align brush vertices") );
			Level->Modify();
			edactAlignVertices( Level );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("KEYFRAME")) )
		{
			INT Num=0;
			Parse( Str, TEXT("NUM="), Num );
			Trans->Begin( TEXT("Set mover keyframe") );
			Level->Modify();
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				AMover* Mover = Cast<AMover>(Level->Actors(i));
				if( Mover && Mover->bSelected )
				{
					Mover->Modify();
					Mover->KeyNum = Num;
					Mover->PostEditChange();
					SetPivot( Mover->Location, 0, 0 );
				}
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
	}
	//
	// Polygons.
	//
	else if( ParseCommand(&Str,TEXT("POLY")) )
	{
		if( ParseCommand(&Str,TEXT("SELECT")) )
		{
			// POLY SELECT [NONE/ALL/REVERSE/MATCHING/ADJACENT/MEMORY/ZONE]
			appSprintf( TempStr, TEXT("POLY SELECT %s"), Str );
			if( ParseCommand(&Str,TEXT("NONE")) )
			{
				return Exec( TEXT("SELECT NONE"), *GLog );
			}
			else if( ParseCommand(&Str,TEXT("ALL")) )
			{
				Trans->Begin( TempStr );
				SelectNone( Level, 0 );
				polySelectAll( Level->Model );
				NoteSelectionChange( Level );
				Processed = 1;
				Trans->End();
			}
			else if( ParseCommand(&Str,TEXT("REVERSE")) )
			{
				Trans->Begin( TempStr );
				polySelectReverse( Level->Model );
				EdCallback( EDC_SelPolyChange, 0 );
				Processed = 1;
				Trans->End();
			}
			else if( ParseCommand(&Str,TEXT("MATCHING")) )
			{
				Trans->Begin( TempStr );
				if( ParseCommand(&Str,TEXT("GROUPS")) )
					polySelectMatchingGroups( Level->Model );
				else if( ParseCommand(&Str,TEXT("ITEMS")) )
					polySelectMatchingItems( Level->Model );
				else if( ParseCommand(&Str,TEXT("BRUSH")) )
					polySelectMatchingBrush( Level->Model );
				else if( ParseCommand(&Str,TEXT("TEXTURE")) )
					polySelectMatchingTexture( Level->Model );
				EdCallback( EDC_SelPolyChange, 0 );
				Processed = 1;
				Trans->End();
			}
			else if( ParseCommand(&Str,TEXT("ADJACENT")) )
			{
				Trans->Begin( TempStr );
				if( ParseCommand(&Str,TEXT("ALL")) )
					polySelectAdjacents( Level->Model );
				else if( ParseCommand(&Str,TEXT("COPLANARS")) )
					polySelectCoplanars( Level->Model );
				else if( ParseCommand(&Str,TEXT("WALLS")) )
					polySelectAdjacentWalls( Level->Model );
				else if( ParseCommand(&Str,TEXT("FLOORS")) )
					polySelectAdjacentFloors( Level->Model );
				else if( ParseCommand(&Str,TEXT("CEILINGS")) )
					polySelectAdjacentFloors( Level->Model );
				else if( ParseCommand(&Str,TEXT("SLANTS")) )
					polySelectAdjacentSlants( Level->Model );
				EdCallback( EDC_SelPolyChange, 0 );
				Processed = 1;
				Trans->End();
			}
			else if( ParseCommand(&Str,TEXT("MEMORY")) )
			{
				Trans->Begin( TempStr );
				if( ParseCommand(&Str,TEXT("SET")) )
					polyMemorizeSet( Level->Model );
				else if( ParseCommand(&Str,TEXT("RECALL")) )
					polyRememberSet( Level->Model );
				else if( ParseCommand(&Str,TEXT("UNION")) )
					polyUnionSet( Level->Model );
				else if( ParseCommand(&Str,TEXT("INTERSECT")) )
					polyIntersectSet( Level->Model );
				else if( ParseCommand(&Str,TEXT("XOR")) )
					polyXorSet( Level->Model );
				EdCallback( EDC_SelPolyChange, 0 );
				Processed = 1;
				Trans->End();
			}
			else if( ParseCommand(&Str,TEXT("ZONE")) )
			{
				Trans->Begin( TempStr );
				polySelectZone( Level->Model );
				EdCallback( EDC_SelPolyChange, 0 );
				Processed = 1;
				Trans->End();
			}
			RedrawLevel( Level );
		}
		else if( ParseCommand(&Str,TEXT("DEFAULT")) )
		{
			// POLY DEFAULT TEXTURE=...
			CurrentTexture = NULL;
			ParseObject<UTexture>( Str, TEXT("TEXTURE="), CurrentTexture, ANY_PACKAGE );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SETTEXTURE")) )
		{
			Trans->Begin( TEXT("Poly SetTexture") );
			Level->Model->ModifySelectedSurfs( 1 );
			for( Index1=0; Index1<Level->Model->Surfs.Num(); Index1++ )
			{
				if( Level->Model->Surfs(Index1).PolyFlags & PF_Selected )
				{
					Level->Model->Surfs(Index1).Texture = CurrentTexture;
					polyUpdateMaster( Level->Model, Index1, 0, 0 );
				}
			}
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SET")) )
		{
			// POLY SET [TEXTURE=...] [SETFLAGS=...] [CLEARFLAGS=...]
			Trans->Begin( TEXT("Poly Set") );
			Level->Model->ModifySelectedSurfs( 1 );
			UTexture* Texture;
			if( ParseObject<UTexture>( Str, TEXT("TEXTURE="), Texture, ANY_PACKAGE ) )
			{
				for( Index1=0; Index1<Level->Model->Surfs.Num(); Index1++ )
				{
					if( Level->Model->Surfs(Index1).PolyFlags & PF_Selected )
					{
						Level->Model->Surfs(Index1).Texture = Texture;
						polyUpdateMaster( Level->Model, Index1, 0, 0 );
					}
				}
			}
			Word4 = 0;
			INT DWord1 = 0;
			INT DWord2 = 0;
			if( Parse( Str, TEXT("SETFLAGS="), DWord1 ) )
				Word4 = 1;
			if( Parse( Str, TEXT("CLEARFLAGS="), DWord2 ) )
				Word4 = 1;
			if( Word4 )
				polySetAndClearPolyFlags( Level->Model, DWord1, DWord2, 1, 1 );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("TEXSCALE")) )
		{
			// POLY TEXSCALE [RELATIVE] [UU=..] [UV=..] [VU=..] [VV=..]
			Trans->Begin( TEXT("Poly Texscale") );
			Level->Model->ModifySelectedSurfs( 1 );
			Word2 = 1;
			if( ParseCommand(&Str,TEXT("RELATIVE")) )
				Word2 = 0;
			TexScale:
			FLOAT UU, UV, VU, VV;
			UU = 1.0;
			Parse( Str, TEXT("UU="), UU );
			UV = 0.0;
			Parse( Str, TEXT("UV="), UV );
			VU = 0.0;
			Parse( Str, TEXT("VU="), VU );
			VV = 1.0;
			Parse( Str, TEXT("VV="), VV );
			polyTexScale( Level->Model, UU, UV, VU, VV, Word2 );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("TEXMULT")) )
		{
			Trans->Begin( TEXT("Poly Texmult") );
			Level->Model->ModifySelectedSurfs( 1 );
			Word2 = 0;
			goto TexScale;
		}
		else if( ParseCommand(&Str,TEXT("TEXPAN")) )
		{
			// POLY TEXPAN [RESET] [U=..] [V=..]
			Trans->Begin( TEXT("Poly Texpan") );
			Level->Model->ModifySelectedSurfs( 1 );
			if( ParseCommand(&Str,TEXT("RESET")) )
				polyTexPan( Level->Model, 0, 0, 1 );
			Word1 = 0;
			Parse( Str, TEXT("U="), Word1 );
			Word2 = 0;
			Parse( Str, TEXT("V="), Word2 );
			polyTexPan( Level->Model, Word1, Word2, 0 );
			Trans->End();
			RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("TEXALIGN")) )
		{
			// POLY TEXALIGN [DEFAULT/FLOOR/WALLDIR/WALLPAN/WALLCOLUMN/ONETILE] [TEXELS=..]
			ETexAlign TexAlign;
			if( ParseCommand(&Str,TEXT("DEFAULT")) )
				TexAlign = TEXALIGN_Default;
			else if( ParseCommand(&Str,TEXT("FLOOR")) )
				TexAlign = TEXALIGN_Floor;
			else if( ParseCommand(&Str,TEXT("WALLDIR")) )
				TexAlign = TEXALIGN_WallDir;
			else if( ParseCommand(&Str,TEXT("WALLPAN")) )
				TexAlign = TEXALIGN_WallPan;
			else if( ParseCommand(&Str,TEXT("WALLCOLUMN")) )
				TexAlign = TEXALIGN_WallColumn;
			else if( ParseCommand(&Str,TEXT("ONETILE")) )
				TexAlign = TEXALIGN_OneTile;
			else
				goto SkipAlign;
			{
				INT DWord1=0;
				Parse( Str, TEXT("TEXELS="), DWord1 );
				Trans->Begin( TEXT("Poly Texalign") );
				Level->Model->ModifySelectedSurfs( 1 );
				polyTexAlign( Level->Model, TexAlign, DWord1 );
				Trans->End();
				RedrawLevel( Level );
				Processed = 1;
			}
			SkipAlign:;
		}
	}
	//
	// Textures.
	//
	else if( ParseCommand(&Str,TEXT("Texture")) )
	{
		if( ParseCommand(&Str,TEXT("Clear")) )
		{
			UTexture* Texture;
			if( ParseObject<UTexture>( Str, TEXT("NAME="), Texture, ANY_PACKAGE ) )
				Texture->Clear( TCLEAR_Temporal );
		}
		else if( ParseCommand(&Str,TEXT("SCALE")) )
		{
			// Scale every texture of the browser's package and group.
			FLOAT DeltaScale;
			Parse( Str, TEXT("DELTA="), DeltaScale );
			if( DeltaScale <= 0 )
			{
				Ar.Logf( NAME_ExecWarning, TEXT("Invalid DeltaScale setting") );
				return 1;
			}
			UViewport* CurrentViewport = NULL;
			for( INT i=0; i<Client->Viewports.Num(); i++ )
				if( Client->Viewports(i)->Current )
					CurrentViewport = Client->Viewports(i);
			if( CurrentViewport==NULL )
			{
				Ar.Logf( NAME_ExecWarning, TEXT("Current viewport not found") );
				return 1;
			}
			UObject* Pkg = CurrentViewport->MiscRes;
			if( Pkg && CurrentViewport->Group!=NAME_None )
				Pkg = FindObject<UPackage>( Pkg, *CurrentViewport->Group );

			// Gather them first: scaling may move things in the object list.
			FMemMark Mark(GMem);
			enum {MAX=16384};
			UTexture** List = new(GMem,MAX)UTexture*;
			INT n = 0;
			for( TObjectIterator<UTexture> It; It && n<MAX; ++It )
				if( It->IsIn(Pkg) )
					List[n++] = *It;
			for( i=0; i<n; i++ )
			{
				UTexture* Texture = List[i];
				Texture->DrawScale *= DeltaScale;
			}
			Mark.Pop();
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("New")) )
		{
			FName GroupName = NAME_None;
			FName PackageName;
			UClass* TextureClass;
			INT USize, VSize;
			if
			(	Parse( Str, TEXT("NAME="), TempName, NAME_SIZE )
			&&	ParseObject<UClass>( Str, TEXT("CLASS="), TextureClass, ANY_PACKAGE )
			&&	Parse( Str, TEXT("USIZE="), USize )
			&&	Parse( Str, TEXT("VSIZE="), VSize )
			&&	Parse( Str, TEXT("PACKAGE="), PackageName )
			&&	TextureClass->IsChildOf( UTexture::StaticClass() )
			&&	PackageName!=NAME_None )
			{
				UPackage* Pkg = CreatePackage( NULL, *PackageName );
				if( Parse( Str, TEXT("GROUP="), GroupName ) && GroupName!=NAME_None )
					Pkg = CreatePackage( Pkg, *GroupName );
				if( !StaticFindObject( TextureClass, Pkg, TempName ) )
				{
					UTexture* Result = (UTexture*)StaticConstructObject( TextureClass, Pkg, TempName, RF_Public|RF_Standalone, NULL, GError );
					if( !Result->Palette )
					{
						Result->Palette = new( Result->GetOuter(), NAME_None, RF_Public )UPalette;
						Result->Palette->Colors.Add( 256 );
					}
					Result->Init( USize, VSize );
					Result->PostLoad();
					Result->Clear( TCLEAR_Temporal | TCLEAR_Bitmap );
				}
				else Ar.Logf( NAME_ExecWarning, TEXT("Texture exists") );
			}
			else Ar.Logf( NAME_ExecWarning, TEXT("Bad TEXTURE NEW") );
			Processed = 1;
		}
	}
	//
	// The editor mode and its settings.
	//
	else if( ParseCommand(&Str,TEXT("MODE")) )
	{
		Word1 = Mode;
		Word2 = Mode;
		UBOOL DWord1;
		if( ParseUBOOL( Str, TEXT("GRID="), DWord1 ) )
		{
			// Settle the snaps under the old settings first.
			FinishAllSnaps( Level );
			Constraints.GridEnabled = DWord1;
			Word1 = MAXWORD;
		}
		if( ParseUBOOL( Str, TEXT("ROTGRID="), DWord1 ) )
		{
			FinishAllSnaps( Level );
			Constraints.RotGridEnabled = DWord1;
			Word1 = MAXWORD;
		}
		if( ParseUBOOL( Str, TEXT("SNAPVERTEX="), DWord1 ) )
		{
			FinishAllSnaps( Level );
			Constraints.SnapVertices = DWord1;
			Word1 = MAXWORD;
		}
		Parse( Str, TEXT("SPEED="), MovementSpeed );
		Parse( Str, TEXT("SNAPDIST="), Constraints.SnapDistance );
		if( ParseCommand(&Str,TEXT("CAMERAMOVE")) )
			Word2 = EM_ViewportMove;
		else if( ParseCommand(&Str,TEXT("CAMERAZOOM")) )
			Word2 = EM_ViewportZoom;
		else if( ParseCommand(&Str,TEXT("BRUSHROTATE")) )
			Word2 = EM_BrushRotate;
		else if( ParseCommand(&Str,TEXT("BRUSHSHEER")) )
			Word2 = EM_BrushSheer;
		else if( ParseCommand(&Str,TEXT("BRUSHSCALE")) )
			Word2 = EM_BrushScale;
		else if( ParseCommand(&Str,TEXT("BRUSHSTRETCH")) )
			Word2 = EM_BrushStretch;
		else if( ParseCommand(&Str,TEXT("BRUSHSNAP")) )
			Word2 = EM_BrushSnap;
		else if( ParseCommand(&Str,TEXT("TEXTUREPAN")) )
			Word2 = EM_TexturePan;
		else if( ParseCommand(&Str,TEXT("TEXTUREROTATE")) )
			Word2 = EM_TextureRotate;
		else if( ParseCommand(&Str,TEXT("TEXTURESCALE")) )
			Word2 = EM_TextureScale;
		if( Word2 != Word1 )
		{
			edcamSetMode( Word2 );
			RedrawLevel( Level );
		}
		Processed = 1;
	}
	//
	// Undo and redo.
	//
	else if( ParseCommand(&Str,TEXT("TRANSACTION")) )
	{
		if( ParseCommand(&Str,TEXT("UNDO")) )
		{
			if( Trans->Undo() )
				RedrawLevel( Level );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("REDO")) )
		{
			if( Trans->Redo() )
				RedrawLevel( Level );
			Processed = 1;
		}
		NoteSelectionChange( Level );
		EdCallback( EDC_MapChange, 0 );
	}
	//
	// Objects.
	//
	else if( ParseCommand(&Str,TEXT("OBJ")) )
	{
		if( ParseCommand(&Str,TEXT("EXPORT")) )
		{
			FName Package = NAME_None;
			UClass* Type;
			UObject* Res;
			Parse( Str, TEXT("PACKAGE="), Package );
			if
			(	ParseObject<UClass>( Str, TEXT("TYPE="), Type, ANY_PACKAGE )
			&&	Parse( Str, TEXT("FILE="), TempFname, 80 )
			&&	ParseObject( Str, TEXT("NAME="), Type, Res, ANY_PACKAGE ) )
			{
				for( FObjectIterator It; It; ++It )
					It->ClearFlags( RF_TagImp | RF_TagExp );
				UExporter* Exporter = UExporter::FindExporter( Res, appFExt(TempFname) );
				if( Exporter )
				{
					Exporter->ParseParms( Str );
					UExporter::ExportToFile( Res, Exporter, TempFname );
					delete Exporter;
				}
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing file, name, or type") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("SavePackage")) )
		{
			UPackage* Pkg;
			if
			(	Parse( Str, TEXT("File="), TempFname, 79 )
			&&	ParseObject<UPackage>( Str, TEXT("Package="), Pkg, NULL ) )
			{
				GWarn->BeginSlowTask( TEXT("Saving package"), 1, 0 );
				SavePackage( Pkg, NULL, RF_Standalone, TempFname, GWarn );
				GWarn->EndSlowTask();
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
	}
	//
	// Classes.
	//
	else if( ParseCommand(&Str,TEXT("CLASS")) )
	{
		if( ParseCommand(&Str,TEXT("SPEW")) )
		{
			// Export the source of the changed classes, or of all of them.
			UBOOL All = ParseCommand(&Str,TEXT("ALL"));
			for( TObjectIterator<UClass> It; It; ++It )
			{
				if( It->ScriptText && (All || (It->GetFlags() & RF_SourceModified)) )
				{
					appStrcpy( TempFname, TEXT("..") PATH_SEPARATOR );
					appStrcat( TempFname, It->GetOuter()->GetName() );
					GFileManager->MakeDirectory( TempFname, 0 );
					appStrcat( TempFname, PATH_SEPARATOR TEXT("Classes") );
					GFileManager->MakeDirectory( TempFname, 0 );
					appStrcat( TempFname, PATH_SEPARATOR );
					appStrcat( TempFname, It->GetName() );
					appStrcat( TempFname, TEXT(".uc") );
					debugf( NAME_Log, TEXT("Spewing: %s"), TempFname );
					UExporter::ExportToFile( *It, NULL, TempFname );
				}
			}
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("LOAD")) )
		{
			if( Parse( Str, TEXT("FILE="), TempFname, 80 ) )
			{
				Ar.Logf( TEXT("Loading class from %s..."), TempFname );
				if( appStrfind(TempFname,TEXT("UC")) )
				{
					FName PkgName, ObjName;
					if
					(	Parse( Str, TEXT("PACKAGE="), PkgName )
					&&	Parse( Str, TEXT("NAME="), ObjName ) )
						ImportObject<UClass>( CreatePackage(NULL,*PkgName), ObjName, RF_Public|RF_Standalone, TempFname );
					else
						Ar.Log( TEXT("Missing package name") );
				}
				else if( appStrfind(TempFname,TEXT("U")) )
				{
					// A package whose classes lost their links needs recompiling.
					UPackage* Pkg = Cast<UPackage>(LoadPackage( NULL, TempFname, LOAD_Forgiving ));
					if( Pkg && (Pkg->PackageFlags & PKG_BrokenLinks) )
					{
						debugf( TEXT("Some classes were broken; a recompile is required") );
						for( TObjectIterator<UClass> It; It; ++It )
						{
							if( It->IsIn(Pkg) )
							{
								It->Dependencies.Empty();
								It->Script.Empty();
							}
						}
					}
				}
				else Ar.Log( NAME_ExecWarning, TEXT("Unrecognized file type") );
			}
			else Ar.Log( NAME_ExecWarning, TEXT("Missing filename") );
			Processed = 1;
		}
		else if( ParseCommand(&Str,TEXT("NEW")) )
		{
			UClass* Parent;
			FName PackageName;
			if
			(	ParseObject<UClass>( Str, TEXT("PARENT="), Parent, ANY_PACKAGE )
			&&	Parse( Str, TEXT("PACKAGE="), PackageName )
			&&	Parse( Str, TEXT("NAME="), TempStr, NAME_SIZE ) )
			{
				UPackage* Pkg = CreatePackage( NULL, *PackageName );
				UClass* Class = new( Pkg, TempStr, RF_Public|RF_Standalone )UClass( Parent );
				if( Class )
					Class->ScriptText = new( Class->GetOuter(), TempStr, RF_NotForClient|RF_NotForServer )UTextBuffer;
				else
					Ar.Log( NAME_ExecWarning, TEXT("Class not found") );
			}
			Processed = 1;
		}
	}
	//
	// The script compiler.
	//
	else if( ParseCommand(&Str,TEXT("SCRIPT")) )
	{
		if( ParseCommand(&Str,TEXT("MAKE")) )
		{
			GWarn->BeginSlowTask( TEXT("Compiling scripts"), 0, 0 );
			UBOOL All  = ParseCommand(&Str,TEXT("ALL"));
			UBOOL Boot = ParseCommand(&Str,TEXT("BOOT"));
			MakeScripts( GWarn, All, Boot );
			GWarn->EndSlowTask();
			UpdatePropertiesWindows();
			Processed = 1;
		}
	}
	//
	// Viewports and their cameras.
	//
	else if( ParseCommand(&Str,TEXT("CAMERA")) )
	{
		UBOOL DoUpdate = ParseCommand(&Str,TEXT("UPDATE"));
		UBOOL DoOpen   = ParseCommand(&Str,TEXT("OPEN"));
		if( (DoUpdate || DoOpen) && Level )
		{
			UViewport* Viewport;
			UBOOL Temp=0;
			TCHAR TempStr[NAME_SIZE];
			if( Parse( Str, TEXT("NAME="), TempStr, NAME_SIZE ) )
			{
				Viewport = FindObject<UViewport>( Client, TempStr );
				if( !Viewport )
				{
					Viewport = Client->NewViewport( TempStr );
					Level->SpawnViewActor( Viewport );
					Viewport->Input->Init( Viewport );
					DoOpen = 1;
				}
				else Temp = 1;
			}
			else
			{
				Viewport = Client->NewViewport( NAME_None );
				Level->SpawnViewActor( Viewport );
				Viewport->Input->Init( Viewport );
				DoOpen = 1;
			}
#line 3412
			check(Viewport->Actor);

			DWORD hWndParent=0;
			Parse( Str, TEXT("HWND="), hWndParent );

			INT NewX=Viewport->SizeX, NewY=Viewport->SizeY;
			Parse( Str, TEXT("XR="), NewX );
			if( NewX<0 )
				NewX = 0;
			Parse( Str, TEXT("YR="), NewY );
			if( NewY<0 )
				NewY = 0;
			Viewport->Actor->FovAngle = FovAngleDegrees;
			Viewport->Actor->Misc1 = 0;
			Viewport->Actor->Misc2 = 0;
			Viewport->MiscRes = NULL;
			Parse( Str, TEXT("FLAGS="), Viewport->Actor->ShowFlags );
			Viewport->Actor->ShowFlags |= SHOW_CTVEPlay;
			Parse( Str, TEXT("REN="), Viewport->Actor->RendMap );
			Parse( Str, TEXT("MISC1="), Viewport->Actor->Misc1 );
			Parse( Str, TEXT("MISC2="), Viewport->Actor->Misc2 );
			FName GroupName = NAME_None;
			if( Parse( Str, TEXT("GROUP="), GroupName ) )
				Viewport->Group = GroupName;
			if( appStricmp(*Viewport->Group,TEXT("(All)"))==0 )
				Viewport->Group = NAME_None;

			switch( Viewport->Actor->RendMap )
			{
				case REN_TexView:
					ParseObject<UTexture>( Str, TEXT("TEXTURE="), *(UTexture**)&Viewport->MiscRes, ANY_PACKAGE );
					if( !Viewport->MiscRes )
						Viewport->MiscRes = Viewport->Actor->Level->DefaultTexture;
					break;
				case REN_MeshView:
					if( !Temp )
					{
						Viewport->Actor->Location = FVector(100.0f,100.0f,+60.0f);
						Viewport->Actor->ViewRotation.Yaw = 0x6000;
					}
					ParseObject<UMesh>( Str, TEXT("MESH="), *(UMesh**)&Viewport->MiscRes, ANY_PACKAGE );
					break;
				case REN_TexBrowser:
					ParseObject<UPackage>( Str, TEXT("PACKAGE="), *(UPackage**)&Viewport->MiscRes, NULL );
					break;
			}
			if( DoOpen )
			{
				INT OpenX = INDEX_NONE;
				INT OpenY = INDEX_NONE;
				Parse( Str, TEXT("X="), OpenX );
				Parse( Str, TEXT("Y="), OpenY );
				Viewport->OpenWindow( hWndParent, 0, NewX, NewY, OpenX, OpenY );
				if( appStricmp(Viewport->GetName(),TEXT("Standard3V"))==0 )
					ResetSound();
			}
			else Draw( Viewport, 1, NULL, NULL );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("HIDESTANDARD")) )
		{
			Client->ShowViewportWindows( SHOW_StandardView, 0 );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("CLOSE")) )
		{
			UViewport* Viewport;
			if( ParseCommand(&Str,TEXT("ALL")) )
			{
				for( INT i=Client->Viewports.Num()-1; i>=0; i-- )
					delete Client->Viewports(i);
			}
			else if( ParseCommand(&Str,TEXT("FREE")) )
			{
				for( INT i=Client->Viewports.Num()-1; i>=0; i-- )
					if( appStrstr( Client->Viewports(i)->GetName(), TEXT("STANDARD") )==0 )
						delete Client->Viewports(i);
			}
			else if( ParseObject<UViewport>( Str, TEXT("NAME="), Viewport, GetTransientPackage() ) )
			{
				delete Viewport;
			}
			else Ar.Log( TEXT("Missing name") );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("ALIGN")) )
		{
			// Put every camera where the current viewport's camera is.
			APlayerPawn* Camera = NULL;
			for( INT i=0; i<Client->Viewports.Num(); i++ )
			{
				if( Client->Viewports(i)->Current )
				{
					Camera = Client->Viewports(i)->Actor;
					break;
				}
			}
			if( !Camera )
			{
				Ar.Log( TEXT("Can't find current camera") );
				return 1;
			}
			for( i=0; i<Client->Viewports.Num(); i++ )
			{
				Client->Viewports(i)->Actor->Location = Camera->Location;
				Client->Viewports(i)->Actor->Rotation = Camera->Rotation;
			}
			Ar.Log( TEXT("Aligned camera on current viewport.") );
			RedrawLevel( Level );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("SELECT")) )
		{
			// Select the named actor and point every camera at it.
			if( Parse( Str, TEXT("NAME="), TempStr, NAME_SIZE ) )
			{
				AActor* Actor = NULL;
				for( INT i=0; i<Level->Actors.Num(); i++ )
				{
					Actor = Level->Actors(i);
					if( Actor && appStrcmp( Actor->GetName(), TempStr )==0 )
					{
						Actor->Modify();
						Actor->bSelected = 1;
						break;
					}
				}
				if( !Actor )
				{
					Ar.Log( TEXT("Can't find the specified name.") );
					return 0;
				}
				for( i=0; i<Client->Viewports.Num(); i++ )
				{
					APlayerPawn* Camera = Client->Viewports(i)->Actor;
					Camera->Location = Actor->Location - Camera->Rotation.Vector() * 48.f;
				}
				Ar.Log( TEXT("Aligned camera on named object.") );
				RedrawLevel( Level );
				return 1;
			}
			return 0;
		}
		else if( ParseCommand(&Str,TEXT("COPYPOS")) )
		{
			// Put the perspective camera's position on the clipboard, relative
			// to the selected actor if there is one.
			UViewport* Viewport = NULL;
			AActor* Camera = NULL;
			AActor* Selected = NULL;
			FindPerspectiveViewport( Client, Level, Viewport, Camera );
			if( Camera )
			{
				TCHAR Text[256];
				for( INT i=0; i<Level->Actors.Num(); i++ )
				{
					if( Level->Actors(i) && Level->Actors(i)->bSelected )
					{
						Selected = Level->Actors(i);
						break;
					}
				}
				if( Selected )
				{
					FVector Offset = (Viewport->Actor->Location - Selected->Location).TransformVectorBy( GMath.UnitCoords / Selected->Rotation );
					FRotator Rot = Viewport->Actor->ViewRotation - Selected->Rotation;
					appSprintf( Text, TEXT("CAM(R:%d,%d,%d,%d,%d,%d F:%d)"), appRound(Offset.X), appRound(Offset.Y), appRound(Offset.Z), RotationToDegrees(Rot.Pitch), RotationToDegrees(Rot.Yaw), RotationToDegrees(Rot.Roll), appRound(Viewport->Actor->FovAngle) );
				}
				else
				{
					FVector Location = Viewport->Actor->Location;
					FRotator Rot = Viewport->Actor->ViewRotation;
					appSprintf( Text, TEXT("CAM(A:%d,%d,%d,%d,%d,%d F:%d)"), appRound(Location.X), appRound(Location.Y), appRound(Location.Z), RotationToDegrees(Rot.Pitch), RotationToDegrees(Rot.Yaw), RotationToDegrees(Rot.Roll), appRound(Viewport->Actor->FovAngle) );
				}
				appClipboardCopy( Text );
				debugf( TEXT("Clipboard: %s"), Text );
			}
			return 1;
		}
		else if( Parse( Str, TEXT("FOV="), FovDeg ) )
		{
			UViewport* Viewport = NULL;
			AActor* Camera = NULL;
			FindPerspectiveViewport( Client, Level, Viewport, Camera );
			if( Viewport )
				Viewport->Actor->FovAngle = FovDeg;
			debugf( TEXT("SET FOV: %d"), FovDeg );
			RedrawLevel( Level );
			return 1;
		}
		else if( Parse( Str, TEXT("ROLL="), NewRoll ) )
		{
			UViewport* Viewport = NULL;
			AActor* Camera = NULL;
			FindPerspectiveViewport( Client, Level, Viewport, Camera );
			if( Camera )
				Viewport->Actor->ViewRotation.Roll = NewRoll * 16384.f / 90.f;
			debugf( TEXT("SET ROLL: %d"), NewRoll );
			RedrawLevel( Level );
			return 1;
		}
		return 0;
	}

	//
	// The level.
	//
	if( ParseCommand(&Str,TEXT("LEVEL")) )
	{
		if( ParseCommand(&Str,TEXT("REDRAW")) )
		{
			RedrawLevel( Level );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("LINKS")) )
		{
			// List the teleporters, counting the ones that leave the level.
			Results->Text.Empty();
			INT Internal=0, External=0;
			Results->Logf( TEXT("Level links:\r\n") );
			for( INT i=0; i<Level->Actors.Num(); i++ )
			{
				if( Cast<ATeleporter>(Level->Actors(i)) )
				{
					ATeleporter& Teleporter = *(ATeleporter*)Level->Actors(i);
					Results->Logf( TEXT("   %s\r\n"), Teleporter.URL );
					if( appStrchr(*Teleporter.URL,'//') )
						External++;
					else
						Internal++;
				}
			}
			Results->Logf( TEXT("End, %i internal link(s), %i external.\r\n"), Internal, External );
			return 1;
		}
		else if( ParseCommand(&Str,TEXT("VALIDATE")) )
		{
			// Check the level is fit to play.
			Results->Text.Empty();
			Results->Log( TEXT("Level validation:\r\n") );
			if( Level->Model->Nodes.Num() == 0 )
			{
				Results->Log( TEXT("Error: Level is empty!\r\n") );
				return 1;
			}
			for( INT i=0; i<Level->Actors.Num(); i++ )
				if( Cast<APlayerStart>(Level->Actors(i)) )
					break;
			if( i == Level->Actors.Num() )
			{
				Results->Log( TEXT("Error: Missing PlayerStart actor!\r\n") );
				return 1;
			}
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				if( Cast<APlayerStart>(Level->Actors(i)) )
				{
					FCheckResult Hit(0.0f);
					if( !Level->Model->PointCheck( Hit, NULL, Level->Actors(i)->Location, FVector(0,0,0), 0 ) )
					{
						Results->Log( TEXT("Error: PlayerStart doesn't fit!\r\n") );
						return 1;
					}
				}
			}
			if( GEditor && !GEditor->CheckScripts( GWarn, UObject::StaticClass(), *Results ) )
			{
				Results->Logf( TEXT("\r\nError: Scripts need to be rebuilt!\r\n") );
				return 1;
			}
			if( Level->GetLevelInfo()->Title==TEXT("") )
			{
				Results->Logf( TEXT("Error: Level is missing a title!") );
				return 1;
			}
			else if( Level->GetLevelInfo()->Title==TEXT("Untitled") )
			{
				Results->Logf( TEXT("Warning: Level is untitled\r\n") );
			}
			for( i=0; i<Level->Actors.Num(); i++ )
			{
				AActor* Actor = Level->Actors(i);
				if( Actor )
				{
					guard(CheckingActors);
#line 3711
					check(Actor->GetClass()!=NULL);
					check(Actor->GetStateFrame());
					check(Actor->GetStateFrame()->Object==Actor);
					check(Actor->Level!=NULL);
					check(Actor->GetLevel()!=NULL);
					check(Actor->GetLevel()==Level);
					check(Actor->GetLevel()->Actors(0)!=NULL);
					check(Actor->GetLevel()->Actors(0)==Actor->Level);
					unguardf(( TEXT("(%i %s)"), i, Actor->GetFullName() ));
				}
			}
			Results->Logf( TEXT("Success: Level validation succeeded!\r\n") );
			return 1;
		}
		else
		{
			return 0;
		}
	}
	//
	// Other handlers.
	//
	else if( ParseCommand(&Str,TEXT("FIX")) )
	{
		// Sound radii used to count in quarters.
		for( INT i=0; i<Level->Actors.Num(); i++ )
			if( Level->Actors(i) )
				Level->Actors(i)->SoundRadius = Clamp( 4*Level->Actors(i)->SoundRadius, 0, 255 );
	}
	else if( ParseCommand(&Str,TEXT("MAYBEAUTOSAVE")) )
	{
		if( AutoSave && ++AutoSaveCount>=AutosaveTimeMinutes )
		{
			AutoSaveIndex = (AutoSaveIndex+1)%10;
			SaveConfig();
			TCHAR Cmd[256];
			appSprintf( Cmd, TEXT("MAP SAVE FILE=%s..") PATH_SEPARATOR TEXT("Maps") PATH_SEPARATOR TEXT("Auto%i.unr"), appBaseDir(), AutoSaveIndex );
			debugf( NAME_Log, TEXT("Autosaving '%s'"), Cmd );
			Exec( Cmd, Ar );
			AutoSaveCount = 0;
		}
	}
	else if( ParseCommand(&Str,TEXT("HOOK")) )
	{
		return HookExec( Str, Ar );
	}
	else if( HookExec( Str, Ar ) )
	{
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("AUDIO")) )
	{
		if( ParseCommand(&Str,TEXT("PLAY")) )
		{
			// Play a sound in the mesh viewer, or else in the 3D view.
			UViewport* MeshViewport = FindObject<UViewport>( ANY_PACKAGE, TEXT("MeshViewCam") );
			if( MeshViewport && Audio )
			{
				USound* Sound;
				if( ParseObject<USound>( Str, TEXT("NAME="), Sound, ANY_PACKAGE ) )
					Audio->PlaySound( MeshViewport->Actor, 2*SLOT_Misc, Sound ? Sound : (USound*)-1, MeshViewport->Actor->Location, 1.0, 4096.0, 1.0, -1.0 );
			}
			else
			{
				UViewport* Viewport = FindObject<UViewport>( ANY_PACKAGE, TEXT("Standard3V") );
				if( Viewport && Audio )
				{
					USound* Sound;
					if( ParseObject<USound>( Str, TEXT("NAME="), Sound, ANY_PACKAGE ) )
						Audio->PlaySound( Viewport->Actor, 2*SLOT_Misc, Sound ? Sound : (USound*)-1, Viewport->Actor->Location, 1.0, 4096.0, 1.0, -1.0 );
				}
				else Ar.Logf( TEXT("Can't find viewport for sound") );
			}
			Processed = 1;
		}
	}
	else if( ParseCommand(&Str,TEXT("SETCURRENTCLASS")) )
	{
		ParseObject<UClass>( Str, TEXT("CLASS="), CurrentClass, ANY_PACKAGE );
	}
	else if( ParseCommand(&Str,TEXT("MUSIC")) )
	{
		UViewport* Viewport = NULL;
		for( INT i=0; i<Client->Viewports.Num(); i++ )
			if( appStricmp(Client->Viewports(i)->GetName(),TEXT("Standard3V"))==0 )
				Viewport = Client->Viewports(i);
		if( !Viewport || !Audio )
		{
			Ar.Logf( TEXT("Can't find viewport for music") );
		}
		else if( ParseCommand(&Str,TEXT("PLAY")) )
		{
			UMusic* Music;
			if( ParseObject<UMusic>( Str, TEXT("NAME="), Music, ANY_PACKAGE ) )
			{
				Viewport->Actor->Song        = Music;
				Viewport->Actor->SongSection = 0;
				Viewport->Actor->Transition  = MTRAN_Fade;
			}
		}
		Processed = 1;
	}
	else if( Level && Level->Exec(Stream,Ar) )
	{
		Processed = 1;
	}
	else if( UEngine::Exec(Stream,Ar) )
	{
		Processed = 1;
	}
	else if( ParseCommand(&Str,TEXT("SELECTNAME")) )
	{
		FName FindName = NAME_None;
		Parse( Str, TEXT("NAME="), FindName );
		for( INT i=0; i<Level->Actors.Num(); i++ )
			if( Level->Actors(i) )
				Level->Actors(i)->bSelected = Level->Actors(i)->GetFName()==FindName;
	}
	else if( ParseCommand(&Str,TEXT("DUMPINT")) )
	{
		// Write the localizable text of a package to its .int file.
		while( *Str==' ' )
			Str++;
		UObject* Pkg = LoadPackage( NULL, Str, LOAD_AllowDll );
		if( Pkg )
		{
			TCHAR Tmp[256], Loc[256];
			appStrcpy( Tmp, Str );
			if( appStrchr(Tmp,'.') )
				*appStrchr(Tmp,'.') = 0;
			appStrcat( Tmp, TEXT(".int") );
			appStrcpy( Loc, appBaseDir() );
			appStrcat( Loc, Tmp );
			for( FObjectIterator It; It; ++It )
			{
				if( It->IsIn(Pkg) )
				{
					TCHAR Temp[1024], TempKey[1024], TempValue[1024], *Value;
					UClass* Class = Cast<UClass>( *It );
					if( Class )
					{
						// The localized defaults of a class.
						for( TFieldIterator<UProperty> ItP(Class); ItP; ++ItP )
							if( ItP->PropertyFlags & CPF_Localized )
								for( INT i=0; i<ItP->ArrayDim; i++ )
									if( ItP->ExportText( i, Value=Temp, &Class->Defaults(0), ItP->GetOuter()!=Class ? &Class->GetSuperClass()->Defaults(0) : NULL, 0 ) )
									{
										const TCHAR* Key = ItP->GetName();
										if( ItP->ArrayDim!=1 )
										{
											appSprintf( TempKey, TEXT("%s[%i]"), ItP->GetName(), i );
											Key = TempKey;
										}
										if( Value[0]==' ' || (*Value&&Value[appStrlen(TempValue)-1]==' ') )
										{
											appSprintf( TempValue, TEXT("\"%s\""), Value );
											Value = TempValue;
										}
										GConfig->SetString( Class->GetName(), Key, Value, Loc );
									}
					}
					else
					{
						// The localized properties of an object.
						for( TFieldIterator<UProperty> ItP(It->GetClass()); ItP; ++ItP )
							if( ItP->PropertyFlags & CPF_Localized )
								for( INT i=0; i<ItP->ArrayDim; i++ )
									if( ItP->ExportText( i, Value=Temp, (BYTE*)*It, &It->GetClass()->Defaults(0), 0 ) )
									{
										const TCHAR* Key = ItP->GetName();
										if( ItP->ArrayDim!=1 )
										{
											appSprintf( TempKey, TEXT("%s[%i]"), ItP->GetName(), i );
											Key = TempKey;
										}
										if( Value[0]==' ' || (*Value&&Value[appStrlen(TempValue)-1]==' ') )
										{
											appSprintf( TempValue, TEXT("\"%s\""), Value );
											Value = TempValue;
										}
										GConfig->SetString( It->GetName(), Key, Value, Loc );
									}
					}
				}
			}
			GConfig->Flush( 0 );
			Ar.Logf( TEXT("Generated %s"), Loc );
		}
		else Ar.Logf( TEXT("LoadPackage failed") );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("JUMPTO")) || ParseCommand(&Str,TEXT("JUMPPOS")) )
	{
		TCHAR A[32], B[32], C[32];
		ParseToken( Str, A, ARRAY_COUNT(A), 0 );
		ParseToken( Str, B, ARRAY_COUNT(B), 0 );
		ParseToken( Str, C, ARRAY_COUNT(C), 0 );
		for( INT i=0; i<Client->Viewports.Num(); i++ )
			Client->Viewports(i)->Actor->Location = FVector(appAtoi(A),appAtoi(B),appAtoi(C));
		RedrawLevel( Level );
		return 1;
	}
	else if( ParseCommand(&Str,TEXT("LSTAT")) )
	{
		// Light map statistics.
		TArray<FVector> Sizes;
		for( INT i=0; i<Level->Model->LightMap.Num(); i++ )
			new(Sizes)FVector( Level->Model->LightMap(i).UClamp, Level->Model->LightMap(i).VClamp, 0 );
		debugf( TEXT("LightMap Sizes: ") );
		INT DX[17], DY[17], Size=0, Under32=0, Under64=0;
		for( i=0; i<9; i++ )
			DX[i] = DY[i] = 0;
		for( i=0; i<Sizes.Num(); i++ )
		{
			DX[appCeilLogTwo(Sizes(i).X)]++;
			DY[appCeilLogTwo(Sizes(i).Y)]++;
			Size += Sizes(i).X*Sizes(i).Y;
			if( Sizes(i).X<=32 && Sizes(i).Y<=32 )
				Under32++;
			if( Sizes(i).X<=64 && Sizes(i).Y<=64 )
				Under64++;
		}
		debugf( TEXT("Size=%iK elements"), Size/1024 );
		debugf( TEXT("Under32=%f%% Under64=%f%%"), 100.0*Under32/Sizes.Num(), 100.0*Under64/Sizes.Num() );
		for( i=0; i<9; i++ )
		{
			debugf
			(
				TEXT("Distribution (%i..%i) X=%f%% Y=%f%%"),
				(1<<i)/2+1,
				(1<<i),
				100.0*DX[i]/Sizes.Num(),
				100.0*DY[i]/Sizes.Num()
			);
		}
		debugf( TEXT("Collision hulls=%i"), Level->Model->LeafHulls.Num() );
		return 1;
	}
	// No code, but it sets how much VC6 expands inline in this function.
	EMPTY_STATEMENTS(12)
	return Processed;
	unguardf(( TEXT("(%s)%s"), ErrorTemp, appStrlen(ErrorTemp)>=69 ? TEXT("..") : TEXT("") ));
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
