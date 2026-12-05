VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "UnrealEdApp"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Declare Function EdExec Lib "Editor.dll" Alias "_EdExec@4" (ByVal p1 As String) As Long
Private Declare Function EdInitServer Lib "Editor.dll" Alias "_EdInitServer@8" (ByVal p1 As Long, ByVal p2 As Long) As Long
Private Declare Function EdExitServer Lib "Editor.dll" Alias "_EdExitServer@0" () As Long
Private Declare Function EdSetProp Lib "Editor.dll" Alias "_EdSetProp@12" (ByVal p1 As String, ByVal p2 As String, ByVal p3 As String) As Long
Private Declare Function EdGetProp Lib "Editor.dll" Alias "_EdGetProp@8" (ByVal p1 As String, ByVal p2 As String) As String

Private Type Rec4
    F0 As Long
    F4 As Long
    F8 As Long
    FC As Long
    F10 As String
    F14 As Long
    F18 As Form
End Type

Private Type Rec5
    F0 As Variant
    F10 As String
    F14 As Integer
     Pad16 As Integer
End Type

Public Tools As UnrealTools
Public EditorAppName As String
Public MapFname As String
Public BrushFname As String
Public Startup As Integer
Public Version As String
Public GameCommandLine As String
Public Licensed As Integer
Public GodMode As Integer
Public hWndEditor As Long
Public ToolMode As String
Public MRUTool As String
Public GridMode As Boolean
Public RotGridMode As Boolean
Public SpeedMode As Integer
Public SnapVertex As Boolean
Public ToolbarPos As Integer
Public BrowserPos As Integer
Public PanelButton As Integer
Public BrowserButton As Integer
Public GridX As Integer
Public GridY As Integer
Public GridZ As Integer
Public CameraVertRatio As Single
Public CameraLeftRatio As Single
Public CameraRightRatio As Single
Public CurrentClass As String
Public BaseDir As String
Public MapDir As String
Public TextureDir As String
Public ToolDir As String
Public ClassDir As String
Public ShapeDir As String
Public BrushDir As String
Public ModelDir As String
Public SoundDir As String
Public MusicDir As String
Public Gridding As Boolean
Public CurBrowserTopic As String
Public InitialBrowserTopic As String
Dim mBC As Integer
Dim mBE As Integer
Dim UnusedC0 As Integer
Dim mC2 As Integer
Dim mC4(200) As Rec4
Dim mDC As Integer
Dim UnusedDE As Integer
Dim mE0(20) As Rec5
Dim mF8 As Integer
Dim UnusedFA As Integer
Dim UnusedFC As Long
Dim Unused100 As Long
Dim Unused104 As Long

Private Sub Class_Initialize()
    Set Tools = New UnrealTools
    Version = "0.48"
    EditorAppName = "UnrealEd"
    hWndEditor = 0&
    ToolMode = "CAMERAMOVE"
    MRUTool = "CAMERAMOVE"
    SpeedMode = 1
    GridMode = 0
    RotGridMode = 0
    SnapVertex = -1
    CurrentClass = "Light"
    GridX = 10
    GridY = 10
    GridZ = 10
End Sub

Private Sub Class_Terminate()
    ' (empty)
End Sub

Public Sub CreateNewLevel(Title As String, Creator As String)
    ' (empty)
End Sub

Public Sub ShowEditor()
    ' (empty)
End Sub

Public Sub HideEditor()
    ' (empty)
End Sub

Public Sub OpenCamera(Reopen As Boolean, X As Integer, Y As Integer, XR As Integer, YR As Integer, Flags As Long, RenType As Long, Name As String)
    Dim Local88 As String
    Local88 = "CAMERA OPEN"
    Local88 = Local88 & " HWND=" & Trim(Str(frmCameraHolder.hwnd))
    Local88 = Local88 & " X=" & Trim(Str(X))
    Local88 = Local88 & " Y=" & Trim(Str(Y))
    Local88 = Local88 & " XR=" & Trim(Str(XR))
    Local88 = Local88 & " YR=" & Trim(Str(YR))
    If Not Reopen Then
        Local88 = Local88 & " FLAGS=" & Trim(Str(Flags))
        Local88 = Local88 & " REN=" & Trim(Str(RenType))
    End If
    If Name <> "" Then
        Local88 = Local88 & " NAME=" & undefs_Proc31(Name)
    End If
    ServerExec Local88
End Sub

Public Sub OpenFreeCamera()
    Dim Unused88 As Long
    If Screen.Width = 640 * Screen.TwipsPerPixelX Then
        gUNMAIN_0.OpenCamera 0, mBC + 112 + 13, mBE + 76, 320, 200, 269&, 5&, ""
    Else
        If Screen.Width = 800 * Screen.TwipsPerPixelX Then
            gUNMAIN_0.OpenCamera 0, mBC + 112 + 13, mBE + 76, 400, 300, 269&, 5&, ""
        Else
            If Screen.Width = 1280 * Screen.TwipsPerPixelX Then
                gUNMAIN_0.OpenCamera 0, mBC + 112, mBE + 76, 640, 480, 269&, 5&, ""
            Else
                gUNMAIN_0.OpenCamera 0, mBC + 112, mBE + 76, 560, 400, 269&, 5&, ""
            End If
        End If
    End If
    mBC = mBC + 32
    If mBC > 400 Then
        mBC = 0
    End If
    mBE = mBE + 32
    If mBE > 300 Then
        mBC = 0
    End If
End Sub

Public Sub SetGridSize(X As Integer, Y As Integer, Z As Integer)
    If Not Gridding Then
        Gridding = -1
        ServerExec "MAP GRID X=" & Trim(Str(X)) & " Y=" & Trim(Str(Y)) & " Z=" & Trim(Str(Z))
        GridX = X
        GridY = Y
        GridZ = Z
        Gridding = 0
    End If
End Sub

Public Sub SetGridMode(OnOff As Boolean)
    If GridMode <> OnOff And Not Gridding Then
        Gridding = -1
        Tools.Handlers("GRID").DoClick "GRID", gUNMAIN_0
        Gridding = 0
    End If
End Sub

Public Sub BeginSlowTask(Descr As String)
    frmMain.ProgressBar.Visible = True
    frmMain.ProgressText.Visible = -1
    Screen.MousePointer = 11
End Sub

Public Sub EndSlowTask()
    frmMain.ProgressBar.Visible = False
    frmMain.ProgressText.Visible = 0
    Screen.MousePointer = 0
End Sub

Public Sub SaveProfile()
    Dim Local88 As String
    Dim Unused8A As Integer
    Dim Local8C As Integer
    Call undefs_Proc13("UnrealEd")
    Call undefs_Proc15("NewDirectoriesDirectories")
    Call undefs_Proc16("Maps", MapDir)
    Call undefs_Proc16("Textures", TextureDir)
    Call undefs_Proc16("Tools", ToolDir)
    Call undefs_Proc16("Shapes", ShapeDir)
    Call undefs_Proc16("Brushes", BrushDir)
    Call undefs_Proc16("Models", ModelDir)
    Call undefs_Proc16("Sounds", SoundDir)
    Call undefs_Proc16("Music", MusicDir)
    Call undefs_Proc15("Preferences")
    Call undefs_Proc16("ToolbarPos", (Str(ToolbarPos)))
    Call undefs_Proc16("BrowserPos", (Str(BrowserPos)))
    Call undefs_Proc16("PanelButton", (Str(PanelButton)))
    Call undefs_Proc16("BrowserButton", (Str(BrowserButton)))
    Call undefs_Proc16("CameraVertRatio", (Str(CameraVertRatio)))
    Call undefs_Proc16("CameraLeftRatio", (Str(CameraLeftRatio)))
    Call undefs_Proc16("CameraRightRatio", (Str(CameraRightRatio)))
    Call undefs_Proc16("BrowserTopic", InitialBrowserTopic)
    Call undefs_Proc16("GodMode", (Str(GodMode)))
    Call undefs_Proc16("GameCommandLine", GameCommandLine)
    Local88 = ""
    Call undefs_Proc15("Windows")
    For Local8C = 1 To mC2
        If Local8C > 1 Then
            Local88 = Local88 & ";"
        End If
        Local88 = Local88 & mC4(Local8C).F10 & "=" & Trim(Str(mC4(Local8C).F0)) & "," & Trim(Str(mC4(Local8C).F4)) & "," & Trim(Str(mC4(Local8C).F8)) & "," & Trim(Str(mC4(Local8C).FC))
    Next Local8C
    Call undefs_Proc16("Settings", Local88)
    Call undefs_Proc14
End Sub

Public Sub GetProfile()
    Dim Local88K As String
    Dim Local8C As String
    Dim Local8E As Integer
    If undefs_Proc30((Command$()), "PATH=", Local88K) Then
        If Mid$(Local88K, 2&, 1) = ":" Then
            Call ChDrive(Left$(Local88K, 2&))
        End If
        Call ChDir(Local88K)
        BaseDir = Local88K & "\"
    Else
        If Mid$(App.Path, 2&, 1) = ":" Then
            Call ChDrive(Left$(App.Path, 2&))
        End If
        Call ChDir(App.Path)
        BaseDir = App.Path & "\"
    End If
    App.HelpFile = BaseDir & "Help\" & EditorAppName & ".hlp"
    Call undefs_Proc13("UnrealEd")
    Call undefs_Proc15("License")
    If undefs_Proc17("License", "") <> "" Then
        Licensed = 1
    End If
    Call undefs_Proc15("NewDirectories")
    MapDir = undefs_Proc17("Maps", "..\Maps")
    TextureDir = undefs_Proc17("Textures", "..\Textures")
    ToolDir = undefs_Proc17("Tools", "..\Tools")
    ShapeDir = undefs_Proc17("Shapes", "..\Shapes")
    BrushDir = undefs_Proc17("Brushes", "..\Brushes")
    ModelDir = undefs_Proc17("Models", "..\Models")
    SoundDir = undefs_Proc17("Sounds", "..\Sounds")
    MusicDir = undefs_Proc17("Music", "..\Music")
    Call undefs_Proc15("Preferences")
    GameCommandLine = undefs_Proc17("GameCommandLine", "")
    ToolbarPos = Val(undefs_Proc17("ToolbarPos", "0"))
    BrowserPos = Val(undefs_Proc17("BrowserPos", "0"))
    PanelButton = Val(undefs_Proc17("PanelButton", "2"))
    BrowserButton = Val(undefs_Proc17("BrowserButton", "0"))
    CameraVertRatio = Val(undefs_Proc17("CameraVertRatio", "0.66"))
    CameraLeftRatio = Val(undefs_Proc17("CameraLeftRatio", "0.5"))
    CameraRightRatio = Val(undefs_Proc17("CameraRightRatio", "0.5"))
    InitialBrowserTopic = undefs_Proc17("BrowserTopic", "Textures")
    GodMode = Val(undefs_Proc17("GodMode", "0"))
    Call undefs_Proc15("Windows")
    Local88K = undefs_Proc17("Settings", "")
    mC2 = 0
    Do While Local88K <> ""
        Local8E = InStr(1&, Local88K, ";", 0&)
        If Local8E = 0 Then
            Local8C = Local88K
            Local88K = ""
            If InStr(1&, Local8C, "=", 0&) = 0& Then
                Exit Do
            End If
        Else
            Local8C = Left(Local88K, Local8E - 1)
            Local88K = Mid(Local88K, Local8E + 1)
        End If
        mC2 = mC2 + 1
        Local8E = InStr(1&, Local8C, "=", 0&)
        mC4(mC2).F10 = Left(Local8C, Local8E - 1)
        Local8C = Mid(Local8C, Local8E + 1)
        Local8E = InStr(1&, Local8C, ",", 0&)
        mC4(mC2).F0 = Val(Left(Local8C, Local8E - 1))
        Local8C = Mid(Local8C, Local8E + 1)
        Local8E = InStr(1&, Local8C, ",", 0&)
        mC4(mC2).F4 = Val(Left(Local8C, Local8E - 1))
        Local8C = Mid(Local8C, Local8E + 1)
        Local8E = InStr(1&, Local8C, ",", 0&)
        mC4(mC2).F8 = Val(Left(Local8C, Local8E - 1))
        Local8C = Mid(Local8C, Local8E + 1)
        mC4(mC2).FC = Val(Local8C)
        mC4(mC2).F14 = 0&
    Loop
    Call undefs_Proc14
    frmDialogs.ExportBrush.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.BrushDir
    frmDialogs.ImportBrush.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.BrushDir
    frmDialogs.TexFamLoad.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.TextureDir
    frmDialogs.TexFamSave.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.TextureDir
    frmDialogs.TexImport.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.TextureDir
    frmDialogs.ExportTex.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.TextureDir
    frmDialogs.BrushOpen.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.BrushDir
    frmDialogs.ExportMap.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MapDir
    frmDialogs.ImportMap.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MapDir
    frmDialogs.MapOpen.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MapDir
    frmDialogs.MapSaveAs.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MapDir
    frmDialogs.BrushSave.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.BrushDir
    frmDialogs.TwoDeeOpen.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.ShapeDir
    frmDialogs.TwoDeeSave.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.ShapeDir
    frmDialogs.AddFile.InitDir = gUNMAIN_0.BaseDir
    frmDialogs.SoundImportDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.SoundDir
    frmDialogs.SoundExportDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.SoundDir
    frmDialogs.SoundSaveDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.SoundDir
    frmDialogs.SoundLoadDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.SoundDir
    frmDialogs.MusicImportDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MusicDir
    frmDialogs.MusicExportDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MusicDir
    frmDialogs.MusicSaveDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MusicDir
    frmDialogs.MusicLoadDlg.InitDir = gUNMAIN_0.BaseDir & gUNMAIN_0.MusicDir
End Sub

Public Sub StatusText(S As String)
    frmMain.StatusText.Caption = S
End Sub

Public Sub SetOnTop(F As Variant, Name As String, Pos As Integer)
    Dim Unused88 As Long
    Dim Local8A As Integer
    Dim Local90 As Long
    Dim Local94 As Long
    Dim Local98 As Long
    Dim Local9C As Long
    Select Case Pos
    Case 0
    Case 2
    Case 1
        Call SetParent(F.hwnd, frmMain.BrowserPanel.hwnd)
        Call GetClientRect(frmMain.BrowserPanel.hwnd, Local9C)
        Call SetWindowPos(F.hwnd, 0&, 0&, 24&, Local94 - Local9C, Local90 - Local98 - 24&, 0&)
        F.Height = frmMain.BrowserPanel.Height - 24 * Screen.TwipsPerPixelY
        Exit Sub
    End Select
    For Local8A = 1 To mC2
        If Name = mC4(Local8A).F10 Then
            F.Left = mC4(Local8A).F0
            F.Top = mC4(Local8A).F4
            If F.BorderStyle = 2 Or F.BorderStyle = 5 Then
                F.Width = mC4(Local8A).F8
                F.Height = mC4(Local8A).FC
            End If
            F.Left = mC4(Local8A).F0
            F.Top = mC4(Local8A).F4
            GoTo L2EB
        End If
    Next Local8A
    mC2 = mC2 + 1
    Local8A = mC2
    mC4(Local8A).F0 = F.Left
    mC4(Local8A).F8 = F.Width
    mC4(Local8A).F4 = F.Top
    mC4(Local8A).FC = F.Height
L2EB:
    If F.Left + F.Width > Screen.Width Then
        F.Left = Screen.Width - F.Width
    End If
    If F.Left < 0 Then
        F.Left = 0
    End If
    F.Tag = Name
    mC4(Local8A).F10 = Name
    Set mC4(Local8A).F18 = F
    mC4(Local8A).F14 = 1&
    ToppenFormWindow F
End Sub

Public Sub ToppenFormWindow(F As Variant)
    Dim Unused88 As Long
    MakeFormFit F
    If F.MDIChild Then
        F.ZOrder
    Else
        Call SetWindowLongA(F.hwnd, -8&, frmMain.hwnd)
    End If
    F.ZOrder
End Sub

Public Sub MakeFormFit(F As Variant)
    If F.Width > frmMain.ScaleWidth And (F.BorderStyle = 2 Or F.BorderStyle = 5) Then
        F.Left = 0
        F.Width = frmMain.ScaleWidth
    Else
        If F.WindowState = 0 Then
            If F.Left + F.Width > frmMain.ScaleWidth Then
                F.Left = frmMain.ScaleWidth - F.Width
            End If
            If F.Top < 0 Then
                F.Top = 0
            End If
        End If
    End If
    If F.Height > frmMain.ScaleHeight And (F.BorderStyle = 2 Or F.BorderStyle = 5) Then
        F.Top = 0
        F.Height = frmMain.ScaleHeight
    Else
        If F.Top + F.Height > frmMain.ScaleHeight Then
            F.Top = frmMain.ScaleHeight - F.Height
        End If
        If F.Top < 0 Then
            F.Top = 0
        End If
    End If
End Sub

Public Sub NoteResize()
    Dim Local86 As Integer
    For Local86 = 1 To mC2
        If mC4(Local86).F14 = 1& Then
            ToppenFormWindow mC4(Local86).F18
        End If
    Next Local86
End Sub

Public Function MakeParams() As String
    Dim Local8C As String
    Local8C = Local8C & "CAMERAVERT=" & Trim(Str(CameraVertRatio)) & Chr(13&)
    Local8C = Local8C & "CAMERALEFT=" & Trim(Str(CameraLeftRatio)) & Chr(13&)
    Local8C = Local8C & "CAMERARIGHT=" & Trim(Str(CameraRightRatio)) & Chr(13&)
    MakeParams = Local8C
End Function

Public Sub SaveParamsToLevel()
    Dim Local88 As String
    Local88 = MakeParams
    gUNMAIN_0.ServerSetProp "Lev", "6", Local88
End Sub

Public Sub SetParams(Params As String)
    Dim Local88 As String
    If undefs_Proc30(Params, "CAMERAVERT=", Local88) Then
        CameraVertRatio = Val(Local88)
    End If
    If undefs_Proc30(Params, "CAMERALEFT=", Local88) Then
        CameraLeftRatio = Val(Local88)
    End If
    If undefs_Proc30(Params, "CAMERARIGHT=", Local88) Then
        CameraRightRatio = Val(Local88)
    End If
End Sub

Public Sub LoadParamsFromLevel()
    Dim Local88 As String
    Local88 = gUNMAIN_0.ServerGetProp("Lev", "6")
    SetParams (Local88)
End Sub

Public Sub EndOnTop(F As Variant)
    Dim Local86 As Integer
    Dim Local8C As Long
    Dim Local90 As Long
    Dim Local94 As Long
    Dim Local98 As Long
    If F.WindowState <> 1 Then
        For Local86 = 1 To mC2
            If F.Tag = mC4(Local86).F10 Then
                If mC4(Local86).F14 = 1& Then
                    mC4(Local86).F18.Hide
                    Call SetParent(F.hwnd, 0&)
                    Call GetWindowRect(F.hwnd, Local98)
                    mC4(Local86).F0 = Local98 * Screen.TwipsPerPixelX
                    mC4(Local86).F4 = Local94 * Screen.TwipsPerPixelY
                    mC4(Local86).FC = (Local8C - Local94) * Screen.TwipsPerPixelY
                    mC4(Local86).F8 = (Local90 - Local98) * Screen.TwipsPerPixelX
                    Set mC4(Local86).F18 = Nothing
                    mC4(Local86).F14 = 0&
                End If
                Exit Sub
            End If
        Next Local86
    End If
    Debug.Print "" & F.Caption & ""
End Sub

Public Sub RegisterBrowserTopic(BrowserForm As Variant, TopicName As String)
    frmMain.BrowserTopicCombo.AddItem TopicName
    Set mE0(mDC).F0 = BrowserForm
    mE0(mDC).F10 = TopicName
    mE0(mDC).F14 = 0
    mDC = mDC + 1
End Sub

Public Sub SetBrowserTopic(TopicName As String)
    Dim Local94 As Variant
    If mF8 = 0 Then
        mF8 = 1
        If TopicName <> CurBrowserTopic Then
            For Local94 = 0 To mDC - 1
                If mE0(Local94).F10 = CurBrowserTopic Then
                    mE0(Local94).F0.BrowserHide
                End If
            Next Local94
        End If
        For Local94 = 0 To mDC - 1
            If mE0(Local94).F10 = TopicName Then
                mE0(Local94).F0.BrowserShow
                mE0(Local94).F14 = -1
                frmMain.BrowserTopicCombo.ListIndex = Local94
                CurBrowserTopic = TopicName
                InitialBrowserTopic = TopicName
                mF8 = 0
                Exit Sub
            End If
        Next Local94
        Call MsgBox("Topic " & TopicName & " doesn't exist", 0&, "SetBrowserTopic problem")
    End If
    mF8 = 0
End Sub

Public Sub ReloadBrowser()
    Dim Local86 As Integer
    For Local86 = 0 To mDC - 1
        Unload mE0(Local86).F0
        If mE0(Local86).F10 = CurBrowserTopic Then
            mE0(Local86).F0.BrowserShow
        End If
    Next Local86
End Sub

Public Sub UnloadBrowser()
    Dim Local94 As Variant
    For Local94 = 0 To mDC - 1
        Unload mE0(Local94).F0
        Set mE0(Local94).F0 = Nothing
    Next Local94
End Sub

Public Function GetBrowserCurrentItem(TopicName As String) As String
    Dim Local8A As Integer
    GetBrowserCurrentItem = ""
    If CurBrowserTopic = TopicName Then
        For Local8A = 0 To mDC - 1
            If mE0(Local8A).F10 = TopicName Then
                GetBrowserCurrentItem = mE0(Local8A).F0.GetCurrent
                Exit Function
            End If
        Next Local8A
    End If
End Function

Public Sub ServerEnable()
    Call ChDir(gUNMAIN_0.BaseDir)
End Sub

Public Sub ServerDisable()
    ' (empty)
End Sub

Public Sub InitServer(hWndMain As Long, hWndCallback As Long)
    Dim Local88 As String
    Call EdInitServer(hWndMain, hWndCallback)
    ServerExec "HIDELOG"
    ServerExec "APP SET" & " ProgressBar=" & Trim(Str(frmMain.ProgressBar.hwnd)) & " ProgressText=" & Trim(Str(frmMain.ProgressText.hwnd))
    hWndEditor = hWndMain
End Sub

Public Sub ExitServer()
    Call EdExitServer
End Sub

Public Sub ServerExec(S As String)
    Call EdExec(S)
End Sub

Public Sub ServerSetProp(Topic As String, Item As String, Value As String)
    Call EdSetProp(Topic, Item, Value)
End Sub

Public Function ServerGetProp(Topic As String, Item As String) As String
    ServerGetProp = EdGetProp(Topic, Item)
End Function

