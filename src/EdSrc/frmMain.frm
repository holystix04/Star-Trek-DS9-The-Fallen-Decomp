VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Object = "{6B7E6392-850A-101B-AFC0-4210102A8DA7}#1.2#0"; "COMCTL32.OCX"
Object = "{27395F88-0C0C-101B-A3C9-08002B2F49FB}#1.1#0"; "PICCLP32.OCX"
Begin VB.MDIForm frmMain 
   Caption         =   "UnrealEd"
   BackColor       =   &H00000000&
   WindowState     =   2
   ScrollBars      =   0   'False
   Icon            =   "frmMain.frx":0000
   LinkTopic       =   "Form1"
   Visible         =   0   'False
   ClientHeight    =   8130
   ClientLeft      =   2085
   ClientTop       =   1845
   ClientWidth     =   15960
   AutoShowChildren=   0   'False
   Begin Threed.SSPanel SSPanel1 
      Height          =   255
      Left            =   0
      Top             =   0
      Width           =   15960
      TabIndex        =   9
      _Version        =   65536
      _ExtentX        =   28152
      _ExtentY        =   450
      _StockProps     =   15
      ForeColor       =   -2147483640
      BackColor       =   12632256
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Align           =   1
      Begin VB.TextBox ProgressText 
         BackColor       =   &H8000000F&
         Height          =   285
         Left            =   3000
         Top             =   30
         Width           =   8655
         Visible         =   0   'False
         TabIndex        =   11
         BorderStyle     =   0
         Locked          =   -1  'True
      End
      Begin ComctlLib.ProgressBar ProgressBar 
         Height          =   255
         Left            =   0
         Top             =   0
         Width           =   2895
         Visible         =   0   'False
         TabIndex        =   10
         _ExtentX        =   5106
         _ExtentY        =   450
         _Version        =   327682
         Appearance      =   1
      End
   End
   Begin Threed.SSPanel Toolbar 
      Height          =   7875
      Left            =   0
      Top             =   255
      Width           =   2070
      Visible         =   0   'False
      TabIndex        =   1
      _Version        =   65536
      _ExtentX        =   3651
      _ExtentY        =   13891
      _StockProps     =   15
      ForeColor       =   -2147483640
      BackColor       =   -2147483633
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Align           =   3
      Begin VB.Timer Timer 
         Interval        =   60000
         Left            =   600
         Top             =   120
      End
      Begin VB.TextBox Callback 
         Height          =   345
         Left            =   120
         Top             =   120
         Width           =   345
         Visible         =   0   'False
         Text            =   "Callback"
         TabIndex        =   8
         MultiLine       =   -1  'True
      End
      Begin VB.PictureBox Holder 
         BackColor       =   &H00808080&
         Height          =   4695
         Left            =   0
         Top             =   1080
         Width           =   1815
         TabIndex        =   3
         Begin Threed.SSRibbon ToolIcons 
            Index           =   0
            Height          =   615
            Left            =   0
            Top             =   0
            Width           =   615
            Visible         =   0   'False
            TabIndex        =   4
            _Version        =   65536
            _ExtentX        =   1085
            _ExtentY        =   1085
            _StockProps     =   65
            BackColor       =   8421504
            PictureDnChange =   0
            RoundedCorners  =   0   'False
            BevelWidth      =   0
            Outline         =   0   'False
         End
         Begin VB.Label StatusText 
            Caption         =   "Status"
            Height          =   495
            Left            =   0
            Top             =   600
            Width           =   1695
            TabIndex        =   5
            Alignment       =   2
            BackStyle       =   0
         End
      End
      Begin VB.VScrollBar Scroller 
         Height          =   5775
         Left            =   1800
         Top             =   0
         Width           =   245
         Visible         =   0   'False
         TabIndex        =   2
      End
   End
   Begin Threed.SSPanel BrowserPanel 
      Height          =   7875
      Left            =   13530
      Top             =   255
      Width           =   2430
      Visible         =   0   'False
      TabIndex        =   0
      _Version        =   65536
      _ExtentX        =   4286
      _ExtentY        =   13891
      _StockProps     =   15
      ForeColor       =   -2147483640
      BackColor       =   -2147483633
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BorderWidth     =   0
      Align           =   4
      Begin VB.ComboBox BrowserTopicCombo 
         Style           =   2
         BackColor       =   &H00C0C0C0&
         Height          =   315
         Left            =   810
         Top             =   45
         Width           =   1605
         TabIndex        =   6
         Tag             =   "Various resources you can browse"
      End
      Begin VB.Label Label1 
         Caption         =   "Browse"
         Height          =   300
         Left            =   75
         Top             =   75
         Width           =   735
         TabIndex        =   7
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   9
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
      End
   End
   Begin PicClip.PictureClip HiPics 
      _ExtentX        =   7408
      _ExtentY        =   9260
      _Version        =   327681
      Rows            =   10
      Cols            =   8
      Picture         =   "frmMain.frx":030A
      Left            =   6600
      Top             =   480
   End
   Begin PicClip.PictureClip Pics 
      _ExtentX        =   7408
      _ExtentY        =   9260
      _Version        =   327681
      Rows            =   10
      Cols            =   8
      Picture         =   "frmMain.frx":1842E
      Left            =   2280
      Top             =   480
   End
   Begin VB.Menu File 
      Caption         =   "&File"
      Begin VB.Menu New 
         Caption         =   "&New level"
      End
      Begin VB.Menu Open 
         Caption         =   "&Open level"
         Shortcut        =   ^O
      End
      Begin VB.Menu Save 
         Caption         =   "&Save level"
         Shortcut        =   ^L
      End
      Begin VB.Menu SaveAs 
         Caption         =   "Save &As..."
         Shortcut        =   ^E
      End
      Begin VB.Menu ZWOOP 
         Caption         =   "-"
      End
      Begin VB.Menu PlayLevel 
         Caption         =   "&Play level"
         Shortcut        =   ^P
      End
      Begin VB.Menu X 
         Caption         =   "-"
      End
      Begin VB.Menu ImportLevel 
         Caption         =   "&Import Level"
      End
      Begin VB.Menu ExportLevel 
         Caption         =   "&Export level"
      End
      Begin VB.Menu ZSTOS 
         Caption         =   "-"
      End
      Begin VB.Menu Exit 
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu Edit 
      Caption         =   "&Edit"
      Begin VB.Menu EditCut 
         Caption         =   "Cu&t"
         Shortcut        =   ^X
      End
      Begin VB.Menu EditCopy 
         Caption         =   "&Copy"
         Shortcut        =   ^C
      End
      Begin VB.Menu EditPaste 
         Caption         =   "&Paste"
         Shortcut        =   ^V
      End
      Begin VB.Menu EditDivider1 
         Caption         =   "-"
      End
      Begin VB.Menu EditUndo 
         Caption         =   "&Undo"
         Shortcut        =   ^Z
      End
      Begin VB.Menu EditRedo 
         Caption         =   "&Redo"
         Shortcut        =   ^R
      End
      Begin VB.Menu ZBORE 
         Caption         =   "-"
      End
      Begin VB.Menu EditFind 
         Visible         =   0   'False
         Caption         =   "&Find"
         Shortcut        =   ^F
      End
      Begin VB.Menu EditFindNext 
         Visible         =   0   'False
         Caption         =   "Find &Next"
         Shortcut        =   {F3}
      End
      Begin VB.Menu EditDivider2 
         Visible         =   0   'False
         Caption         =   "-"
      End
      Begin VB.Menu Duplicate 
         Caption         =   "&Duplicate"
         Shortcut        =   ^W
      End
      Begin VB.Menu Delete 
         Caption         =   "Delete"
         Shortcut        =   {DEL}
      End
      Begin VB.Menu XXX 
         Caption         =   "-"
      End
      Begin VB.Menu SelectNone 
         Caption         =   "Select &None"
      End
      Begin VB.Menu SelectAll 
         Caption         =   "Select &All"
      End
      Begin VB.Menu SelectDialog 
         Caption         =   "Select Polys..."
         Begin VB.Menu SelMatchGroups 
            Caption         =   "Matching Groups (Shift-G)"
         End
         Begin VB.Menu SelMatchItems 
            Caption         =   "Matching Items (Shift-I)"
         End
         Begin VB.Menu SelMatchBrush 
            Caption         =   "Matching Brush (Shift-B)"
         End
         Begin VB.Menu SelMatchTex 
            Caption         =   "Matching Texture (Shift-T)"
         End
         Begin VB.Menu WZYRA 
            Caption         =   "-"
         End
         Begin VB.Menu SelAllAdj 
            Caption         =   "All Adjacents (Shift-J)"
         End
         Begin VB.Menu SelCoplAdj 
            Caption         =   "Adjacent Coplanars (Shift-C)"
         End
         Begin VB.Menu SelAdjWalls 
            Caption         =   "Adjacent Walls (Shift-W)"
         End
         Begin VB.Menu SelAdjFloors 
            Caption         =   "Adjacent Floors/Ceils (Shift-F)"
         End
         Begin VB.Menu SelAdjSlants 
            Caption         =   "Adjacent Slants (Shift-S)"
         End
         Begin VB.Menu ZIJWZ 
            Caption         =   "-"
         End
         Begin VB.Menu SelReverse 
            Caption         =   "Reverse (Shift-Q)"
         End
         Begin VB.Menu WIJQZA 
            Caption         =   "-"
         End
         Begin VB.Menu SelMemorize 
            Caption         =   "Memorize Set (Shift-M)"
         End
         Begin VB.Menu SelRecall 
            Caption         =   "Recall Memory (Shift-R)"
         End
         Begin VB.Menu SelIntersection 
            Caption         =   "Or with Memory (Shift-O)"
         End
         Begin VB.Menu SelUnion 
            Caption         =   "And with Memory (Shift-U)"
         End
         Begin VB.Menu SelXor 
            Caption         =   "Xor with Memory (Shift-X)"
         End
      End
   End
   Begin VB.Menu ScriptMenu 
      Caption         =   "&Script"
      Begin VB.Menu ScriptMakeChanged 
         Caption         =   "&Compile Changed Scripts"
         Shortcut        =   {F7}
      End
      Begin VB.Menu ScriptMakeAll 
         Caption         =   "Compile &All Scripts"
      End
   End
   Begin VB.Menu Brush 
      Caption         =   "&Brush"
      Begin VB.Menu BrushAdd 
         Caption         =   "&Add"
         Shortcut        =   ^A
      End
      Begin VB.Menu BrushSubtract 
         Caption         =   "&Subtract"
         Shortcut        =   ^S
      End
      Begin VB.Menu BrushIntersect 
         Caption         =   "&Intersect"
         Shortcut        =   ^N
      End
      Begin VB.Menu BrushDeintersect 
         Caption         =   "&Deintersect"
         Shortcut        =   ^D
      End
      Begin VB.Menu AddMovableBrush 
         Caption         =   "&Add Movable Brush"
      End
      Begin VB.Menu AddSpecial 
         Caption         =   "&Add Special..."
      End
      Begin VB.Menu ZRK 
         Caption         =   "-"
      End
      Begin VB.Menu ParametricSolids 
         Caption         =   "&Parametric solids"
         Begin VB.Menu ParSolRect 
            Caption         =   "&Rectangle"
         End
         Begin VB.Menu ParSolTube 
            Caption         =   "Cyllinder/Tube"
         End
         Begin VB.Menu ParSolCone 
            Caption         =   "Cone/Spire"
         End
         Begin VB.Menu ParSolLinearStair 
            Caption         =   "Linear Staircase"
         End
         Begin VB.Menu ParSolSpiralStair 
            Caption         =   "Spiral Staircase"
         End
         Begin VB.Menu CurvedStair 
            Caption         =   "Curved Staircase"
         End
         Begin VB.Menu ParSolSphereDome 
            Caption         =   "Sphere/Dome"
         End
      End
      Begin VB.Menu ZGYM 
         Caption         =   "-"
      End
      Begin VB.Menu BrushReset 
         Caption         =   "R&eset"
         Begin VB.Menu ResetRotation 
            Caption         =   "&Rotation"
         End
         Begin VB.Menu ResetScale 
            Caption         =   "&Scale"
         End
         Begin VB.Menu ResetPosition 
            Caption         =   "&Position"
         End
         Begin VB.Menu ZYCLUNT 
            Caption         =   "-"
         End
         Begin VB.Menu ResetAll 
            Caption         =   "&All"
         End
      End
      Begin VB.Menu ZZZ 
         Caption         =   "-"
      End
      Begin VB.Menu LoadBrush 
         Caption         =   "&Load"
         Shortcut        =   ^B
      End
      Begin VB.Menu SaveBrush 
         Caption         =   "&Save"
      End
      Begin VB.Menu SaveBrushAs 
         Caption         =   "Sa&ve As..."
      End
      Begin VB.Menu XCYZ 
         Caption         =   "-"
      End
      Begin VB.Menu BrushImport 
         Caption         =   "&Import..."
      End
      Begin VB.Menu BrushExport 
         Caption         =   "&Export..."
      End
      Begin VB.Menu BrushHull 
         Visible         =   0   'False
         Caption         =   "&Advanced.."
         Begin VB.Menu AddCutaway 
            Caption         =   "&Cutaway Zone"
         End
         Begin VB.Menu BrushSliceTex 
            Caption         =   "No-&Terrain Zone"
         End
         Begin VB.Menu AddNoCut 
            Caption         =   "&No-Cut Zone"
         End
      End
   End
   Begin VB.Menu Camera 
      Caption         =   "&Camera"
      Begin VB.Menu CamAllViews 
         Caption         =   "&All Views"
      End
      Begin VB.Menu CamTwoViews 
         Caption         =   "&Persp + Overhead"
      End
      Begin VB.Menu CamPersp 
         Caption         =   "P&ersp Only"
      End
      Begin VB.Menu CamOvh 
         Caption         =   "&Overhead Only"
      End
      Begin VB.Menu ZILBERT 
         Caption         =   "-"
      End
      Begin VB.Menu CamOpenFree 
         Caption         =   "&Open Free Camera"
      End
      Begin VB.Menu CamCloseAllFree 
         Caption         =   "&Close All Free Cameras"
      End
      Begin VB.Menu CameraResetAll 
         Caption         =   "&Reset All"
      End
   End
   Begin VB.Menu Options 
      Caption         =   "&Options"
      Begin VB.Menu ActorProperties 
         Caption         =   "&Actor properties..."
         Shortcut        =   {F4}
      End
      Begin VB.Menu SurfaceProperties 
         Caption         =   "&Surface properties..."
         Shortcut        =   {F5}
      End
      Begin VB.Menu Project 
         Caption         =   "&Level properties..."
         Shortcut        =   {F6}
      End
      Begin VB.Menu Rebuild 
         Caption         =   "&Rebuild..."
         Shortcut        =   {F8}
      End
      Begin VB.Menu Preferences 
         Caption         =   "&Preferences..."
      End
      Begin VB.Menu ValidateLevel 
         Caption         =   "&Validate Level"
      End
      Begin VB.Menu ViewLevelLinks 
         Caption         =   "&Show Links"
      End
   End
   Begin VB.Menu WIndow 
      Caption         =   "&Window"
      Begin VB.Menu MeshViewer 
         Caption         =   "&Mesh Viewer"
      End
      Begin VB.Menu WindowLog 
         Caption         =   "&Log"
      End
      Begin VB.Menu ScriptResults 
         Caption         =   "&Results"
      End
      Begin VB.Menu TwoDee 
         Caption         =   "&2D Shape Editor (Experimental)"
      End
      Begin VB.Menu FloorLofter 
         Caption         =   "Floor Lofter (Experimental)"
      End
      Begin VB.Menu ZFUS 
         Caption         =   "-"
      End
      Begin VB.Menu WinToolbar 
         Caption         =   "&Toolbar"
         Begin VB.Menu WinToolbarLeft 
            Caption         =   "&Left"
         End
         Begin VB.Menu WinToolbarRight 
            Caption         =   "&Right"
         End
      End
      Begin VB.Menu WinPanel 
         Visible         =   0   'False
         Caption         =   "&Panel"
         Begin VB.Menu WinPanelBottom 
            Caption         =   "&Bottom"
         End
         Begin VB.Menu WinPanelTop 
            Caption         =   "&Top"
         End
         Begin VB.Menu WinPanelHide 
            Caption         =   "&Hide"
         End
      End
      Begin VB.Menu WinBrowser 
         Caption         =   "&Browser"
         Begin VB.Menu WinBrowserRight 
            Caption         =   "&Right"
         End
         Begin VB.Menu WinBrowserLeft 
            Caption         =   "&Left"
         End
         Begin VB.Menu WinBrowserHide 
            Caption         =   "&Hide"
         End
      End
   End
   Begin VB.Menu Help 
      Caption         =   "&Help"
      Begin VB.Menu About 
         Caption         =   "&About UnrealEd"
      End
      Begin VB.Menu EpicWeb 
         Caption         =   "&Epic's Web Site"
      End
      Begin VB.Menu QIDJWE 
         Caption         =   "-"
      End
      Begin VB.Menu HelpIndex 
         Caption         =   "&Help Topics"
         Shortcut        =   {F1}
      End
      Begin VB.Menu HelpCam 
         Caption         =   "Help on &Cameras"
         Shortcut        =   {F2}
      End
      Begin VB.Menu RelNotes 
         Caption         =   "&Release Notes"
      End
      Begin VB.Menu ZIELZEB 
         Caption         =   "-"
      End
      Begin VB.Menu UnrealScriptHelp 
         Caption         =   "&UnrealScript help"
      End
   End
End
Attribute VB_Name = "frmMain"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Public hwndScript As Long
Public ScriptForm As frmScriptEd
Dim m3C As Integer

Private Sub About_Click()
    frmDialogs.About.ShowHelp
End Sub

Private Sub frmMain_Proc1()
    gUNMAIN_0.BeginSlowTask "Adding brush to world"
    gUNMAIN_0.ServerExec "BRUSH ADD CUTFIRST"
    gUNMAIN_0.EndSlowTask
End Sub

Private Sub ActorProperties_Click()
    gUNMAIN_0.ServerExec "HOOK ACTORPROPERTIES"
End Sub

Private Sub AddCutaway_Click()
    gUNMAIN_0.BeginSlowTask "Adding Cutaway Zone"
    gUNMAIN_0.ServerExec "BRUSH ADD CUTAWAY"
    gUNMAIN_0.EndSlowTask
End Sub

Private Sub AddMovableBrush_Click()
    gUNMAIN_0.ServerExec "BRUSH ADDMOVABLE"
End Sub

Private Sub AddNoCut_Click()
    gUNMAIN_0.BeginSlowTask "Adding No-Cut Zone"
    gUNMAIN_0.ServerExec "BRUSH ADD NOCUT"
    gUNMAIN_0.EndSlowTask
    Call MsgBox("A no-cut zone will be added.  This will take effect the next time you rebuild geometry.", 64&, "Adding No-Cut Zone")
End Sub

Private Sub AddSpecial_Click()
    frmAddSpecial.Show
End Sub

Private Sub frmMain_Proc7(Arg1 As Integer, Arg2 As Variant, Arg3 As Variant, Arg4 As Variant)
    If Arg1 = 2 Then
        PopupMenu frmPopups.Browser
    End If
End Sub

Private Sub frmMain_Proc8(Arg1 As Integer, Arg2 As Variant, Arg3 As Variant, Arg4 As Variant)
    If Arg1 = 2 Then
        PopupMenu frmPopups.Browser
    End If
End Sub

Private Sub BrowserTopicCombo_Click()
    gUNMAIN_0.SetBrowserTopic (BrowserTopicCombo.Text)
End Sub

Private Sub BrushAdd_Click()
    gUNMAIN_0.ServerExec "BRUSH ADD"
End Sub

Private Sub BrushDeintersect_Click()
    gUNMAIN_0.ServerExec "BRUSH FROM DEINTERSECTION"
End Sub

Private Sub BrushExport_Click()
    Dim Local88 As String
    On Error GoTo LBB
    gUNMAIN_0.ServerDisable
    frmDialogs.ExportBrush.ShowSave
    Local88 = frmDialogs.ExportBrush.filename
    Call UNMAIN_Proc8(frmDialogs.ExportBrush)
    If Local88 <> "" Then
        gUNMAIN_0.BeginSlowTask "Exporting brush"
        gUNMAIN_0.ServerExec "BRUSH EXPORT FILE=" & undefs_Proc31(Local88)
        gUNMAIN_0.EndSlowTask
    End If
LBB:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub BrushImport_Click()
    On Error GoTo LC3
    gUNMAIN_0.ServerDisable
    frmDialogs.ImportBrush.filename = ""
    frmDialogs.ImportBrush.DefaultExt = "t3d"
    frmDialogs.ImportBrush.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.ImportBrush)
    If frmDialogs.ImportBrush.filename <> "" Then
        frmBrushImp.Show 1
    End If
LC3:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub BrushIntersect_Click()
    gUNMAIN_0.ServerExec "BRUSH FROM INTERSECTION"
End Sub

Private Sub BrushReset_Click()
    gUNMAIN_0.ServerExec "BRUSH RESET"
End Sub

Private Sub BrushSliceTex_Click()
    gUNMAIN_0.BeginSlowTask "Adding No-Terrain Zone"
    gUNMAIN_0.ServerExec "BRUSH ADD NOTERRAIN"
    gUNMAIN_0.EndSlowTask
    Call MsgBox("A No-Terrain zone will be added.  This will take effect the next time you rebuild geometry.  See the terrain help for complete information on using No-Terrain zones in UnrealEd.", 64&, "Adding No-Terrain Zone")
End Sub

Private Sub BrushSubtract_Click()
    gUNMAIN_0.ServerExec "BRUSH SUBTRACT"
End Sub

Private Sub frmMain_Proc18()
    gUNMAIN_0.ServerExec "CAMERA LOOK AHEAD"
End Sub

Private Sub frmMain_Proc19()
    gUNMAIN_0.ServerExec "CAMERA LOOK DOWN"
End Sub

Private Sub frmMain_Proc20()
    gUNMAIN_0.ServerExec "CAMERA LOOK EAST"
End Sub

Private Sub frmMain_Proc21()
    gUNMAIN_0.ServerExec "CAMERA LOOK ENTIREMAP"
End Sub

Private Sub frmMain_Proc22()
    gUNMAIN_0.ServerExec "CAMERA LOOK NORTH"
End Sub

Private Sub frmMain_Proc23()
    gUNMAIN_0.ServerExec "CAMERA LOOK SOUTH"
End Sub

Private Sub frmMain_Proc24()
    gUNMAIN_0.ServerExec "CAMERA LOOK UP"
End Sub

Private Sub frmMain_Proc25()
    gUNMAIN_0.ServerExec "CAMERA LOOK WEST"
End Sub

Private Sub frmMain_Proc26()
    frmClassBrowser.Show
End Sub

Private Sub CamAllViews_Click()
    gUNMAIN_0.CameraVertRatio = 0.66
    gUNMAIN_0.CameraLeftRatio = 0.5
    gUNMAIN_0.CameraRightRatio = 0.5
    ResizeAll -1
End Sub

Private Sub CamCloseAllFree_Click()
    gUNMAIN_0.ServerExec "CAMERA CLOSE FREE"
End Sub

Private Sub CameraResetAll_Click()
    gUNMAIN_0.ServerExec "CAMERA CLOSE ALL"
    gUNMAIN_0.CameraVertRatio = 0.66
    gUNMAIN_0.CameraLeftRatio = 0.5
    gUNMAIN_0.CameraRightRatio = 0.5
    ResizeAll 0
End Sub

Private Sub CamOpenFree_Click()
    gUNMAIN_0.OpenFreeCamera
End Sub

Private Sub CamOvh_Click()
    gUNMAIN_0.CameraVertRatio = 1#
    gUNMAIN_0.CameraLeftRatio = 1#
    ResizeAll -1
End Sub

Private Sub CamPersp_Click()
    gUNMAIN_0.CameraVertRatio = 1#
    gUNMAIN_0.CameraLeftRatio = 0#
    ResizeAll -1
End Sub

Private Sub CamTwoViews_Click()
    gUNMAIN_0.CameraVertRatio = 1#
    gUNMAIN_0.CameraLeftRatio = 0.4
    ResizeAll -1
End Sub

Private Sub frmMain_Proc34()
    Call UNMAIN_Proc2(123)
End Sub

Private Sub CurvedStair_Click()
    frmParSolCurvedStair.Show
End Sub

Private Sub Delete_Click()
    If MsgBox("Are you sure you want to delete?", 1&) = 1& Then
        gUNMAIN_0.ServerExec "DELETE"
    End If
End Sub

Private Sub frmMain_Proc37()
    ' (empty)
End Sub

Private Sub Duplicate_Click()
    gUNMAIN_0.ServerExec "DUPLICATE"
End Sub

Private Sub EditCopy_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditCopy_Click
    Else
        gUNMAIN_0.ServerExec "EDIT COPY"
    End If
End Sub

Private Sub EditCut_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditCut_Click
    Else
        gUNMAIN_0.ServerExec "EDIT CUT"
    End If
End Sub

Private Sub EditFind_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditFind_Click
    End If
End Sub

Private Sub EditFindNext_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditFindNext_Click
    End If
End Sub

Private Sub EditPaste_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditPaste_Click
    Else
        gUNMAIN_0.ServerExec "EDIT PASTE"
    End If
End Sub

Private Sub frmMain_Proc44()
    gUNMAIN_0.ServerExec "LAUNCH WEB"
End Sub

Private Sub EpicWeb_Click()
    gUNMAIN_0.ServerExec "LAUNCH WEB"
End Sub

Private Sub Exit_Click()
    Unload Me
End Sub

Private Sub ExportLevel_Click()
    Dim Local88 As String
    On Error GoTo LC0
    gUNMAIN_0.ServerDisable
    frmDialogs.ExportMap.ShowSave
    Local88 = frmDialogs.ExportMap.filename
    Call UNMAIN_Proc8(frmDialogs.ExportMap)
    If Local88 <> "" Then
        Call UNMAIN_Proc6
        gUNMAIN_0.BeginSlowTask "Exporting map"
        gUNMAIN_0.ServerExec "MAP EXPORT FILE=" & undefs_Proc31(Local88)
        gUNMAIN_0.EndSlowTask
    End If
LC0:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub FloorLofter_Click()
    frmFloorLofter.Show
End Sub

Private Sub frmMain_Proc49()
    frmMain.PopupMenu frmPopups.Help
End Sub

Private Sub HelpCam_Click()
    gUNMAIN_0.Tools.Handlers(gUNMAIN_0.ToolMode).DoHelp gUNMAIN_0.ToolMode, gUNMAIN_0
End Sub

Private Sub HelpIndex_Click()
    frmDialogs.HelpContents.HelpFile = App.Path & "\\help\\unrealed.hlp"
    frmDialogs.HelpContents.ShowHelp
End Sub

Private Sub Holder_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode = 112& Then
        KeyCode = 0
        gUNMAIN_0.Tools.Handlers(gUNMAIN_0.MRUTool).DoHelp gUNMAIN_0.MRUTool, gUNMAIN_0
    End If
End Sub

Private Sub ImportLevel_Click()
    On Error GoTo L166
    gUNMAIN_0.ServerDisable
    frmDialogs.ImportMap.filename = ""
    frmDialogs.ImportMap.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.ImportMap)
    If frmDialogs.ImportMap.filename <> "" Then
        frmImportMap.Show 1
        If gUNMAIN_12 Then
            gUNMAIN_0.BeginSlowTask "Importing map"
            If gUNMAIN_18 Then
                gUNMAIN_0.ServerExec "MAP IMPORTADD FILE=" & undefs_Proc31((frmDialogs.ImportMap.filename))
            Else
                gUNMAIN_0.ServerExec "MAP IMPORT FILE=" & undefs_Proc31((frmDialogs.ImportMap.filename))
            End If
            gUNMAIN_0.EndSlowTask
            Call UNMAIN_Proc7
        End If
    End If
L166:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub LoadBrush_Click()
    On Error GoTo L119
    gUNMAIN_0.ServerDisable
    frmDialogs.BrushOpen.filename = ""
    frmDialogs.BrushOpen.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.BrushOpen)
    If frmDialogs.BrushOpen.filename <> "" Then
        Call UNMAIN_Proc8(frmDialogs.BrushOpen)
        gUNMAIN_0.BrushFname = frmDialogs.BrushOpen.filename
        gUNMAIN_0.ServerExec "BRUSH LOAD FILE=" & undefs_Proc31((gUNMAIN_0.BrushFname))
    End If
L119:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub frmMain_Proc55()
    gUNMAIN_0.ServerExec "CAMERA SIZE XR=320 YR=200"
End Sub

Private Sub frmMain_Proc56()
    gUNMAIN_0.ServerExec "CAMERA SIZE XR=400 YR=300"
End Sub

Private Sub frmMain_Proc57()
    gUNMAIN_0.ServerExec "CAMERA SIZE XR=480 YR=360"
End Sub

Private Sub frmMain_Proc58()
    gUNMAIN_0.ServerExec "CAMERA SIZE XR=560 YR=420"
End Sub

Private Sub frmMain_Proc59()
    gUNMAIN_0.ServerExec "CAMERA SIZE XR=640 YR=480"
End Sub

Private Sub frmMain_Proc60()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=FLAT"
End Sub

Private Sub frmMain_Proc61()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=FLATNORMS"
End Sub

Private Sub frmMain_Proc62()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=ILLUM"
End Sub

Private Sub frmMain_Proc63()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=SHADE"
End Sub

Private Sub frmMain_Proc64()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=MAP3D"
End Sub

Private Sub frmMain_Proc65()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=TEXTURES"
End Sub

Private Sub frmMain_Proc66()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=MAPXY"
End Sub

Private Sub frmMain_Proc67()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=MAPXZ"
End Sub

Private Sub frmMain_Proc68()
    gUNMAIN_0.ServerExec "CAMERA SET MODE=MAPYZ"
End Sub

Private Sub MDIForm_Load()
    Dim Local94F As Variant
    Dim Local98C As String
    Dim Local9CM As String
    Dim LocalA0C As String
    Dim UnusedA4 As Long
    If InStr(1&, UCase(Command$()), "RESET", 0&) Then
        Call MsgBox("Your UnrealEd settings have been reset.", 0&)
        gundefs_0 = -1
    End If
    Call UNMAIN_Proc0
    Set gUNMAIN_0 = New UnrealEdApp
    gUNMAIN_0.Startup = 1
    App.Title = gUNMAIN_0.EditorAppName
    frmMain.Caption = gUNMAIN_0.EditorAppName
    frmMain.Show
    gUNMAIN_0.GetProfile
    gUNMAIN_0.InitServer (frmMain.hwnd), (frmMain.Callback.hwnd)
    frmDialogs.ToolHelp.HelpFile = App.HelpFile
    frmDialogs.RelNotes.HelpFile = App.HelpFile
    frmDialogs.HelpContents.HelpFile = App.HelpFile
    frmDialogs.About.HelpFile = App.HelpFile
    Call gUNMAIN_0.Tools.InitTools(gUNMAIN_0)
    gUNMAIN_0.Startup = 0
    m3C = 1
    gUNMAIN_0.ServerExec "APP HIDE"
    gUNMAIN_0.ServerExec "MAP GRID X=16 Y=16 Z=16 BASE=ABSOLUTE SHOW2D=ON SHOW3D=OFF"
    gUNMAIN_0.ServerExec "MAP ROTGRID PITCH=4 YAW=4 ROLL=4"
    gUNMAIN_0.ServerExec "MODE CAMERAMOVE GRID=ON ROTGRID=ON SNAPTOPIVOT=ON SNAPDIST=10"
    ResizeAll 0
    frmMain_Proc143
    gUNMAIN_0.StatusText "UnrealEd is ready to go"
    gUNMAIN_0.RegisterBrowserTopic frmTexBrowser, "Textures"
    gUNMAIN_0.RegisterBrowserTopic frmClassBrowser, "Classes"
    gUNMAIN_0.RegisterBrowserTopic frmSoundFXBrowser, "SoundFX"
    gUNMAIN_0.RegisterBrowserTopic frmMusicBrowser, "Music"
    gUNMAIN_0.SetBrowserTopic (gUNMAIN_0.InitialBrowserTopic)
    PreferencesChange
    gundefs_0 = 0
    If undefs_Proc30((Command$()), "FILE=", LocalA0C) Then
        If InStr(1&, LocalA0C, ":", 0&) = 0& And Left(LocalA0C, 1&) <> "\" Then
            LocalA0C = App.Path & "\" & LocalA0C
        End If
        gUNMAIN_0.BeginSlowTask "Loading " & LocalA0C
        gUNMAIN_0.ServerExec "MAP LOAD FILE=" & undefs_Proc31(LocalA0C)
        gUNMAIN_0.EndSlowTask
        gUNMAIN_0.MapFname = LocalA0C
        Caption = gUNMAIN_0.EditorAppName & " - " & gUNMAIN_0.MapFname
        gUNMAIN_0.LoadParamsFromLevel
        ResizeAll -1
    End If
End Sub

Private Sub MDIForm_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If (Button And 2) <> 0 Then
        PopupMenu frmPopups.Window
    End If
End Sub

Private Sub MDIForm_Resize()
    ResizeAll -1
End Sub

Private Sub MDIForm_Unload(Cancel As Integer)
    Dim Unused88 As Long
    Dim Local8C As Long
    gUNMAIN_0.UnloadBrowser
    For Local8C = Forms.Count - 1 To 0& Step -1&
        Unload Forms(Local8C)
    Next Local8C
    gUNMAIN_0.SaveProfile
    gUNMAIN_0.ExitServer
    End
End Sub

Private Sub MeshViewer_Click()
    frmMeshViewer.Show
End Sub

Private Sub New_Click()
    gUNMAIN_0.ServerDisable
    If MsgBox("Are you sure you want to create a new map?", 1&) = 1& Then
        gUNMAIN_0.MapFname = ""
        frmMain.Caption = gUNMAIN_0.EditorAppName
        gUNMAIN_0.ServerExec "MAP NEW"
        Call UNMAIN_Proc7
    End If
    gUNMAIN_0.ServerEnable
End Sub

Private Sub frmMain_Proc75()
    gUNMAIN_0.ServerExec "HOOK ACTORPROPERTIES"
End Sub

Private Sub Open_Click()
    On Error GoTo L17B
    gUNMAIN_0.ServerDisable
    frmDialogs.MapOpen.filename = ""
    frmDialogs.MapOpen.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.MapOpen)
    If frmDialogs.MapOpen.filename <> "" Then
        gUNMAIN_0.MapFname = frmDialogs.MapOpen.filename
        Caption = gUNMAIN_0.EditorAppName & " - " & gUNMAIN_0.MapFname
        gUNMAIN_0.BeginSlowTask "Loading map"
        gUNMAIN_0.ServerExec "MAP LOAD FILE=" & undefs_Proc31((gUNMAIN_0.MapFname)) & " REDRAW=OFF"
        gUNMAIN_0.EndSlowTask
        gUNMAIN_0.LoadParamsFromLevel
        ResizeAll -1
        Call UNMAIN_Proc7
    End If
L17B:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub frmMain_Proc77(Arg1 As Integer, Arg2 As Variant, Arg3 As Variant, Arg4 As Variant)
    If Arg1 = 2 Then
        PopupMenu frmPopups.Panel
    End If
End Sub

Private Sub ParSolCone_Click()
    frmParSolCone.Show
End Sub

Private Sub frmMain_Proc79()
    frmParSolHeightMap.Show
End Sub

Private Sub ParSolLinearStair_Click()
    frmParSolLinearStair.Show
End Sub

Private Sub ParSolRect_Click()
    frmParSolCube.Show
End Sub

Private Sub ParSolSphereDome_Click()
    frmParSolSphere.Show
End Sub

Private Sub ParSolSpiralStair_Click()
    frmParSolSpiralStair.Show
End Sub

Private Sub ParSolTube_Click()
    frmParSolTube.Show
End Sub

Private Sub frmMain_Proc85()
    frmSurfaceProps.Show
End Sub

Private Sub frmMain_Proc86()
    PlayLevel_Click
End Sub

Private Sub Preferences_Click()
    gUNMAIN_0.ServerExec "HOOK PREFERENCES"
End Sub

Private Sub Project_Click()
    gUNMAIN_0.ServerExec "HOOK LEVELPROPERTIES"
End Sub

Private Sub Rebuild_Click()
    frmRebuilder.Show
    frmRebuilder.SetFocus
End Sub

Private Sub EditRedo_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditRedo_Click
    Else
        gUNMAIN_0.ServerExec "TRANSACTION REDO"
    End If
End Sub

Private Sub RelNotes_Click()
    frmDialogs.RelNotes.ShowHelp
End Sub

Private Sub ResetAll_Click()
    gUNMAIN_0.ServerExec "BRUSH RESET"
End Sub

Private Sub ResetPosition_Click()
    gUNMAIN_0.ServerExec "BRUSH MOVETO X=0 Y=0 Z=0"
End Sub

Private Sub ResetRotation_Click()
    gUNMAIN_0.ServerExec "BRUSH ROTATETO PITCH=0 YAW=0 ROLL=0"
End Sub

Private Sub ResetScale_Click()
    gUNMAIN_0.ServerExec "BRUSH SCALE X=1 Y=1 Z=1 SHEER=0"
End Sub

Private Sub Save_Click()
    On Error GoTo L163
    If gUNMAIN_0.MapFname = "" Then
        gUNMAIN_0.ServerDisable
        frmDialogs.MapSaveAs.ShowSave
        gUNMAIN_0.MapFname = frmDialogs.MapSaveAs.filename
        gUNMAIN_0.ServerEnable
        Call UNMAIN_Proc8(frmDialogs.MapSaveAs)
    End If
    If gUNMAIN_0.MapFname <> "" Then
        Call UNMAIN_Proc6
        Caption = gUNMAIN_0.EditorAppName & " - " & gUNMAIN_0.MapFname
        gUNMAIN_0.BeginSlowTask "Saving map"
        gUNMAIN_0.SaveParamsToLevel
        gUNMAIN_0.ServerExec "MAP SAVE FILE=" & undefs_Proc31((gUNMAIN_0.MapFname))
        gUNMAIN_0.EndSlowTask
    End If
L163:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SaveAs_Click()
    gUNMAIN_0.MapFname = ""
    Save_Click
End Sub

Private Sub SaveBrush_Click()
    On Error GoTo LE8
    If gUNMAIN_0.BrushFname = "" Then
        gUNMAIN_0.ServerDisable
        frmDialogs.BrushSave.ShowSave
        gUNMAIN_0.BrushFname = frmDialogs.BrushSave.filename
        Call UNMAIN_Proc8(frmDialogs.BrushSave)
    End If
    If gUNMAIN_0.BrushFname <> "" Then
        gUNMAIN_0.ServerExec "BRUSH SAVE FILE=" & undefs_Proc31((gUNMAIN_0.BrushFname))
    End If
LE8:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SaveBrushAs_Click()
    gUNMAIN_0.BrushFname = ""
    SaveBrush_Click
End Sub

Private Sub frmMain_Proc100()
    ScriptForm.ScriptEditDefaults_Click
End Sub

Public Sub ScriptMakeAll_Click()
    gUNMAIN_0.BeginSlowTask "Compiling all scripts"
    Call UNMAIN_Proc6
    gUNMAIN_0.ServerExec "SCRIPT MAKE ALL"
    gUNMAIN_0.EndSlowTask
    frmClassBrowser.ProcessResults
End Sub

Public Sub ScriptMakeChanged_Click()
    gUNMAIN_0.BeginSlowTask "Compiling changed scripts"
    Call UNMAIN_Proc6
    gUNMAIN_0.ServerExec "SCRIPT MAKE"
    gUNMAIN_0.EndSlowTask
    frmClassBrowser.ProcessResults
End Sub

Private Sub ScriptResults_Click()
    frmResults.UpdateResults
End Sub

Private Sub SelAdjFloors_Click()
    gUNMAIN_0.ServerExec "POLY SELECT ADJACENT FLOORS"
End Sub

Private Sub SelAdjSlants_Click()
    gUNMAIN_0.ServerExec "POLY SELECT ADJACENT SLANTS"
End Sub

Private Sub SelAdjWalls_Click()
    gUNMAIN_0.ServerExec "POLY SELECT ADJACENT WALLS"
End Sub

Private Sub SelAllAdj_Click()
    gUNMAIN_0.ServerExec "POLY SELECT ADJACENT ALL"
End Sub

Private Sub SelCoplAdj_Click()
    gUNMAIN_0.ServerExec "POLY SELECT ADJACENT COPLANARS"
End Sub

Private Sub SelectAll_Click()
    gUNMAIN_0.ServerExec "SELECT ALL"
End Sub

Private Sub SelectNone_Click()
    gUNMAIN_0.ServerExec "SELECT NONE"
End Sub

Private Sub SelIntersection_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MEMORY INTERSECTION"
End Sub

Private Sub SelMatchBrush_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MATCHING BRUSH"
End Sub

Private Sub SelMatchGroups_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MATCHING GROUPS"
End Sub

Private Sub SelMatchItems_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MATCHING ITEMS"
End Sub

Private Sub SelMatchTex_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MATCHING TEXTURE"
End Sub

Private Sub SelMemorize_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MEMORY SET"
End Sub

Private Sub SelRecall_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MEMORY RECALL"
End Sub

Private Sub SelReverse_Click()
    gUNMAIN_0.ServerExec "POLY SELECT REVERSE"
End Sub

Private Sub SelUnion_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MEMORY UNION"
End Sub

Private Sub SelXor_Click()
    gUNMAIN_0.ServerExec "POLY SELECT MEMORY XOR"
End Sub

Private Sub frmMain_Proc121()
    gUNMAIN_0.ServerExec "CAMERA SET BACKDROP=TOGGLE"
End Sub

Private Sub frmMain_Proc122()
    gUNMAIN_0.ServerExec "CAMERA SET BRUSH=TOGGLE"
End Sub

Private Sub frmMain_Proc123()
    gUNMAIN_0.ServerExec "CAMERA SET GRID=TOGGLE"
End Sub

Private Sub frmMain_Proc124()
    gUNMAIN_0.ServerExec "CAMERA SET OCCLUSION=TOGGLE"
End Sub

Private Sub frmMain_Proc125()
    ' (empty)
End Sub

Private Sub frmMain_Proc126()
    gUNMAIN_0.BrowserPos = 0
    ResizeAll -1
End Sub

Private Sub frmMain_Proc127()
    gUNMAIN_0.BrowserPos = 0
    ResizeAll 0
End Sub

Private Sub SurfaceProperties_Click()
    frmSurfaceProps.Show
End Sub

Private Sub Timer_Timer()
    gUNMAIN_0.ServerExec "MaybeAutoSave"
End Sub

Private Sub TWODEE_Click()
    frmTwoDee.Show
End Sub

Private Sub EditUndo_Click()
    If hwndScript <> 0& Then
        ScriptForm.EditUndo_Click
    Else
        gUNMAIN_0.ServerExec "TRANSACTION UNDO"
    End If
End Sub

Private Sub UnrealScriptHelp_Click()
    ' (empty)
End Sub

Private Sub ValidateLevel_Click()
    frmResults.UpdateStatus "Validating level:"
    gUNMAIN_0.ServerExec "LEVEL VALIDATE"
    frmResults.UpdateResults
    frmResults.Results_DblClick
End Sub

Public Sub ViewLevelLinks_Click()
    frmResults.UpdateStatus "Level links:"
    gUNMAIN_0.ServerExec "LEVEL LINKS"
    frmResults.UpdateResults
    frmResults.Results_DblClick
End Sub

Private Sub WinBrowserHide_Click()
    gUNMAIN_0.BrowserPos = 2
    ResizeAll -1
End Sub

Private Sub WinBrowserLeft_Click()
    gUNMAIN_0.BrowserPos = 1
    ResizeAll -1
End Sub

Private Sub WinBrowserRight_Click()
    gUNMAIN_0.BrowserPos = 0
    ResizeAll -1
End Sub

Private Sub WindowLog_Click()
    gUNMAIN_0.ServerExec "SHOWLOG"
End Sub

Private Sub WinToolbarLeft_Click()
    gUNMAIN_0.ToolbarPos = 0
    ResizeAll -1
End Sub

Private Sub WinToolbarRight_Click()
    gUNMAIN_0.ToolbarPos = 1
    ResizeAll -1
End Sub

Private Sub frmMain_Proc141(Arg1 As Integer, Arg2 As Variant)
    If Arg1 = 112& Then
        Arg1 = 0
        gUNMAIN_0.Tools.Handlers(gUNMAIN_0.MRUTool).DoHelp gUNMAIN_0.MRUTool, gUNMAIN_0
    End If
End Sub

Private Sub frmMain_Proc142()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    gUNMAIN_5E = 45
    Local86 = 111 * Screen.TwipsPerPixelX
    Local88 = 557 * Screen.TwipsPerPixelY
    Local8A = Toolbar.Height - 32 * Screen.TwipsPerPixelY
    Holder.Top = 1 * Screen.TwipsPerPixelY
    Holder.Height = Local88 + 5 * Screen.TwipsPerPixelY
    Holder.Width = Local86 - 3 * Screen.TwipsPerPixelX
    If Local88 > Local8A Then
        If gUNMAIN_0.ToolbarPos = 0 Then
            Holder.Left = 2 * Screen.TwipsPerPixelX
            Scroller.Left = Local86 - 2 * Screen.TwipsPerPixelX
        Else
            Holder.Left = Scroller.Width + 2 * Screen.TwipsPerPixelX
            Scroller.Left = 1 * Screen.TwipsPerPixelX
        End If
        Toolbar.Width = Local86 + 13 * Screen.TwipsPerPixelX
        Scroller.Height = Toolbar.Height
        Scroller.Min = 0
        Scroller.Max = Local88 - Local8A
        Scroller.Value = Scroller.Min
        Scroller.LargeChange = Local8A
        Scroller.SmallChange = Local8A / 8
        Scroller.Visible = -1
    Else
        Holder.Left = 2 * Screen.TwipsPerPixelX
        Toolbar.Width = Local86
        Scroller.Visible = 0
    End If
    StatusText.Top = Holder.Height - 33 * Screen.TwipsPerPixelY
    StatusText.Left = 2 * Screen.TwipsPerPixelX
    StatusText.Width = Holder.Width - 10 * Screen.TwipsPerPixelX
End Sub

Private Sub frmMain_Proc143()
    Dim Local94F As Variant
    Dim LocalA4O As Variant
    Dim LocalB4 As Variant
    Dim UnusedB6 As Integer
    Dim LocalB8 As Boolean
    Dim LocalBC As String
    gUNMAIN_0.GridMode = -1
    gUNMAIN_0.RotGridMode = -1
    gUNMAIN_0.SpeedMode = 1
    gUNMAIN_0.SnapVertex = -1
    For LocalB4 = 0 To gUNMAIN_5E - 1
        Local94F = Int(LocalB4 / 3)
        LocalA4O = LocalB4 Mod 3
        If LocalB4 <> 0 Then
            Load ToolIcons(LocalB4)
        End If
        ToolIcons(LocalB4).Left = LocalA4O * 35 * Screen.TwipsPerPixelX
        ToolIcons(LocalB4).Top = Local94F * 35 * Screen.TwipsPerPixelY
        ToolIcons(LocalB4).Width = 35 * Screen.TwipsPerPixelX
        ToolIcons(LocalB4).Height = 35 * Screen.TwipsPerPixelY
        ToolIcons(LocalB4).GroupNumber = LocalB4
    Next LocalB4
    ToolIcons(0).Tag = "CAMERAMOVE"
    ToolIcons(1).Tag = "CAMERAZOOM"
    ToolIcons(3).Tag = "BRUSHROTATE"
    ToolIcons(4).Tag = "BRUSHSHEER"
    ToolIcons(6).Tag = "BRUSHSCALE"
    ToolIcons(7).Tag = "BRUSHSTRETCH"
    ToolIcons(9).Tag = "BRUSHSNAP"
    ToolIcons(10).Tag = "POLY SELECT ALL"
    ToolIcons(12).Tag = "ACTOR SELECT ALL"
    ToolIcons(13).Tag = "ACTOR SELECT INSIDE"
    ToolIcons(15).Tag = "SELECT NONE"
    ToolIcons(16).Tag = "ACTOR SELECT INVERT"
    ToolIcons(18).Tag = "ACTOR REPLACE BRUSH"
    ToolIcons(19).Tag = "ACTOR REPLACE"
    ToolIcons(21).Tag = "TRANSACTION UNDO"
    ToolIcons(22).Tag = "TRANSACTION REDO"
    ToolIcons(24).Tag = "TEXTUREPAN"
    ToolIcons(25).Tag = "TEXTUREROTATE"
    ToolIcons(27).Tag = "ACTOR HIDE UNSELECTED"
    ToolIcons(28).Tag = "ACTOR UNHIDE ALL"
    ToolIcons(30).Tag = "ACTOR HIDE SELECTED"
    ToolIcons(31).Tag = "ACTOR CLIP Z"
    ToolIcons(34).Tag = "SNAPVERTEX"
    ToolIcons(36).Tag = "HELP"
    ToolIcons(37).Tag = "SPEED"
    ToolIcons(39).Tag = "GRID"
    ToolIcons(40).Tag = "ROTGRID"
    ToolIcons(2).Tag = "BRUSH ADD"
    ToolIcons(5).Tag = "BRUSH SUBTRACT"
    ToolIcons(8).Tag = "BRUSH FROM INTERSECTION"
    ToolIcons(11).Tag = "BRUSH FROM DEINTERSECTION"
    ToolIcons(14).Tag = "BRUSH ADD SPECIAL"
    ToolIcons(17).Tag = "BRUSH ADDMOVER"
    ToolIcons(20).Tag = "CUBE"
    ToolIcons(23).Tag = "SPHERE"
    ToolIcons(26).Tag = "CYLINDER"
    ToolIcons(29).Tag = "CONE"
    ToolIcons(32).Tag = "STAIR"
    ToolIcons(35).Tag = "SPIRAL"
    ToolIcons(38).Tag = "CURVEDSTAIR"
    ToolIcons(41).Tag = "SHEET"
    gUNMAIN_10 = 1
    For LocalB4 = 0 To gUNMAIN_5E - 1
        gUNMAIN_0.Tools.GetPicture ToolIcons(LocalB4).Tag, ToolIcons(LocalB4)
        gUNMAIN_0.Tools.Handlers(ToolIcons(LocalB4).Tag).GetStatus ToolIcons(LocalB4).Tag, gUNMAIN_0, LocalBC, LocalB8
        gUNMAIN_0.Tools.Highlight (ToolIcons(LocalB4).Tag), LocalB8
        ToolIcons(LocalB4).Visible = True
    Next LocalB4
    StatusText.ZOrder
    gUNMAIN_10 = 0
    gUNMAIN_0.Tools.Handlers("CAMERAMOVE").DoClick "CAMERAMOVE", gUNMAIN_0
End Sub

Private Sub Scroller_Scroll()
    Holder.Top = -Scroller.Value
End Sub

Private Sub Scroller_Change()
    Scroller_Scroll
End Sub

Private Sub ToolIcons_Click(index As Integer, Value As Integer)
    Dim Unused88 As Long
    Dim Local8C As String
    If gUNMAIN_10 = 0 Then
        gUNMAIN_10 = 1
        Local8C = ToolIcons(index).Tag
        gUNMAIN_0.Tools.Handlers(Local8C).DoClick Local8C, gUNMAIN_0
        gUNMAIN_0.MRUTool = Local8C
        gUNMAIN_10 = 0
    End If
End Sub

Private Sub ToolIcons_MouseDown(index As Integer, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Unused88 As Long
    Dim Local8C As String
    Dim Unused90 As Long
    If (Button And 2) <> 0 Then
        Set gUNMAIN_54 = ToolIcons(index)
        gUNMAIN_58 = 0
        gUNMAIN_5A = index
        Call UNMAIN_Proc1(ToolIcons(index).Tag, frmMain)
    End If
End Sub

Public Sub ResizeAll(Reopen As Boolean)
    Dim Local86 As Integer
    If m3C = 0 Then
        Exit Sub
    End If
    If WindowState = 1 Then
        Exit Sub
    End If
    If ScaleWidth < 480 * Screen.TwipsPerPixelX Then
        Width = Width - ScaleWidth + 480 * Screen.TwipsPerPixelX
        Local86 = -1
    End If
    If ScaleHeight < 280 * Screen.TwipsPerPixelY Then
        Height = Height - ScaleHeight + 280 * Screen.TwipsPerPixelY
        Local86 = -1
    End If
    If Local86 Then
        Exit Sub
    End If
    gUNMAIN_1C = 1
    frmCameraHolder.Visible = 0
    If gUNMAIN_0.BrowserPos = 2 Then
        BrowserPanel.Visible = False
    Else
        If BrowserPanel.Visible = 0 Then
            BrowserPanel.Align = 0
        End If
        BrowserPanel.Visible = True
        If gUNMAIN_0.BrowserPos = 0 Then
            BrowserPanel.Align = 4
        Else
            BrowserPanel.Align = 3
        End If
        If BrowserTopicCombo.Text <> "" Then
            gUNMAIN_0.ReloadBrowser
        End If
    End If
    If gUNMAIN_0.ToolbarPos = 0 Then
        Toolbar.Align = 3
    Else
        Toolbar.Align = 4
    End If
    Toolbar.Visible = True
    frmMain_Proc142
    frmCameraHolder.SetPos
    frmCameraHolder.OpenCameras (Reopen)
    frmCameraHolder.Show
    gUNMAIN_0.NoteResize
End Sub

Private Sub Callback_KeyPress(KeyAscii As Integer)
    Dim Local86 As Integer
    Dim Local8C As String
    Dim Local8E As Boolean
    Dim Local90 As Boolean
    Dim Local94H As String
    Dim Local98C As String
    Dim Local9A As Integer
    Local9A = KeyAscii - 32
    If Local9A = 1 Then
        Local98C = gUNMAIN_0.ServerGetProp("OBJ", "BROWSECLASS")
        LocalD8O = UCase(Local98C)
        If LocalD8O = "PALETTE" Then
            gUNMAIN_0.SetBrowserTopic "Textures"
        Else
            If LocalD8O = "TEXTURE" Then
                gUNMAIN_0.SetBrowserTopic "Textures"
            Else
                If LocalD8O = "CLASS" Then
                    gUNMAIN_0.SetBrowserTopic "Classes"
                Else
                    If LocalD8O = "MUSIC" Then
                        gUNMAIN_0.SetBrowserTopic "Music"
                    Else
                        If LocalD8O = "SOUND" Then
                            gUNMAIN_0.SetBrowserTopic "SoundFX"
                        Else
                            If LocalD8O = "MESH" Then
                                frmMeshViewer.Show
                            End If
                        End If
                    End If
                End If
            End If
        End If
        Dim LocalF8N As Variant
    Else
        If Local9A = 2 Then
            Local98C = gUNMAIN_0.ServerGetProp("OBJ", "BROWSECLASS")
            LocalF8N = UCase(Local98C)
            If LocalF8N = "PALETTE" Then
                Local94H = gUNMAIN_0.ServerGetProp("TEXTURE", "PALETTE TEXTURE=" & gUNMAIN_0.GetBrowserCurrentItem("Textures"))
            Else
                If LocalF8N = "TEXTURE" Then
                    Local94H = gUNMAIN_0.GetBrowserCurrentItem("Textures")
                Else
                    If LocalF8N = "CLASS" Then
                        Local94H = gUNMAIN_0.CurrentClass
                    Else
                        If LocalF8N = "SOUND" Then
                            Local94H = gUNMAIN_0.GetBrowserCurrentItem("SoundFX")
                        Else
                            If LocalF8N = "MUSIC" Then
                                Local94H = gUNMAIN_0.GetBrowserCurrentItem("Music")
                            Else
                                If LocalF8N = "MESH" Then
                                    Local94H = frmMeshViewer.GetCurrent
                                End If
                            End If
                        End If
                    End If
                End If
            End If
            If Local94H <> "" Then
                gUNMAIN_0.ServerSetProp "OBJ", "NOTECURRENT", "CLASS=" & Local98C & " OBJECT=" & Local94H
            End If
        Else
            If Local9A = 10 Then
                frmTexBrowser.BrowserRefresh
            Else
                If Local9A = 21 Then
                    If gUNMAIN_30 = 1 Then
                        frmSurfaceProps.GetSelectedPolys
                    End If
                Else
                    If Local9A = 23 Then
                        frmTexBrowser.BrowserRefresh
                        frmTexBrowser.TextureList_MouseDown 2, 0, (0), (0)
                    Else
                        If Local9A = 24 Then
                            frmPopups2.prProperties.Caption = "Surface &Properties (" & gUNMAIN_0.ServerGetProp("Polys", "NumSelected") & " selected)..."
                            frmPopups2.prApplyTex.Caption = "Apply &Texture " & frmTexBrowser.GetCurrent
                            frmPopups2.AddClassHere.Visible = gUNMAIN_0.CurrentClass <> "Light"
                            frmPopups2.AddClassHere.Caption = "&Add " & gUNMAIN_0.CurrentClass & " here"
                            PopupMenu frmPopups2.PolyRtClick
                        Else
                            If Local9A = 25 Then
                                Local86 = Val(gUNMAIN_0.ServerGetProp("Actor", "NumSelected"))
                                gUNMAIN_2C = gUNMAIN_0.ServerGetProp("Actor", "ClassSelected")
                                Local90 = gUNMAIN_0.ServerGetProp("Actor", "ISKINDOF CLASS=BRUSH") <> 0
                                frmPopups2.Mirror.Visible = Local90
                                frmPopups2.Order.Visible = Local90
                                frmPopups2.CopyPolygons.Visible = Local90
                                frmPopups2.Solidity.Visible = Local90
                                frmPopups2.SelectBrushes.Visible = Local90
                                Local8E = gUNMAIN_0.ServerGetProp("Actor", "ISKINDOF CLASS=MOVER") <> 0
                                frmPopups2.arMoverKeyframe.Visible = Local8E
                                If gUNMAIN_2C <> "" Then
                                    frmPopups2.arProps.Caption = gUNMAIN_2C & " &Properties (" & Trim(Str(Local86)) & " selected)..."
                                    frmPopups2.arSelectAllOfType.Caption = "Select all " & gUNMAIN_2C & " actors"
                                    frmPopups2.arSelectAllOfType.Visible = -1
                                    frmPopups2.arScriptEdit.Visible = -1
                                Else
                                    frmPopups2.arProps.Caption = "Actor &Properties (" & Trim(Str(Local86)) & " selected)..."
                                    frmPopups2.arSelectAllOfType.Visible = 0
                                    frmPopups2.arScriptEdit.Visible = 0
                                End If
                                PopupMenu frmPopups2.ActorRtClick
                            Else
                                If Local9A = 27 Then
                                    frmPopups.AddClassHere.Visible = -1
                                    frmPopups.AddClassHere.Visible = gUNMAIN_0.CurrentClass <> "Light"
                                    frmPopups.AddClassHere.Caption = "&Add " & gUNMAIN_0.CurrentClass & " here"
                                    frmPopups.AddLightHere.Visible = -1
                                    frmPopups.AddDivider.Visible = -1
                                    frmPopups.Pivot.Visible = -1
                                    PopupMenu frmPopups.Window
                                Else
                                    If Local9A = 26 Then
                                        frmPopups.AddClassHere.Visible = 0
                                        frmPopups.AddLightHere.Visible = 0
                                        frmPopups.AddDivider.Visible = 0
                                        frmPopups.Pivot.Visible = 0
                                        PopupMenu frmPopups.Window
                                    End If
                                End If
                            End If
                        End If
                    End If
                End If
            End If
        End If
    End If
End Sub

Public Sub PreferencesChange()
    ' (empty)
End Sub

Private Sub PlayLevel_Click()
    Call UNMAIN_Proc6
    gUNMAIN_0.ServerExec "HOOK PLAYMAP"
End Sub

