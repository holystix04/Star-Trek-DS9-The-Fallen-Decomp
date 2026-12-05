VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmTexBrowser 
   Caption         =   "Texture Browser"
   FillColor       =   &H00FFFFFF&
   BorderStyle     =   0
   Icon            =   "frmTexBrowser.frx":0000
   LinkTopic       =   "Form1"
   ClientHeight    =   4305
   ClientLeft      =   6045
   ClientTop       =   3900
   ClientWidth     =   2445
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.ComboBox TexGroup 
      Style           =   2
      BackColor       =   &H00C0C0C0&
      Height          =   315
      Left            =   60
      Top             =   300
      Width           =   2310
      MousePointer    =   1
      TabIndex        =   18
      List            =   "frmTexBrowser.frx":030A
      Sorted          =   -1  'True
      Tag             =   "Current texture family"
      ItemData        =   "frmTexBrowser.frx":030C
   End
   Begin VB.VScrollBar BrowserScroller 
      Height          =   2070
      Left            =   0
      Top             =   1020
      Width           =   255
      TabIndex        =   8
      Max             =   16384
   End
   Begin VB.PictureBox BrowserHolder 
      BackColor       =   &H00C0C0C0&
      Height          =   2115
      Left            =   60
      Top             =   1000
      Width           =   2370
      TabIndex        =   7
      ScaleMode       =   3
   End
   Begin VB.ComboBox TexSet 
      Style           =   2
      BackColor       =   &H00C0C0C0&
      Height          =   315
      Left            =   600
      Top             =   0
      Width           =   1770
      MousePointer    =   1
      TabIndex        =   0
      List            =   "frmTexBrowser.frx":030E
      Sorted          =   -1  'True
      Tag             =   "Current texture family"
      ItemData        =   "frmTexBrowser.frx":0310
   End
   Begin Threed.SSPanel TexPanel 
      Height          =   975
      Left            =   0
      Top             =   3300
      Width           =   2400
      TabIndex        =   9
      _Version        =   65536
      _ExtentX        =   4233
      _ExtentY        =   1720
      _StockProps     =   15
      ForeColor       =   -2147483640
      BackColor       =   -2147483633
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9
         Charset         =   0
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Alignment       =   2
      Begin VB.CommandButton BroExport 
         Caption         =   "E&xport"
         Height          =   255
         Left            =   1200
         Top             =   720
         Width           =   1215
         TabIndex        =   11
         Tag             =   "Export textures"
      End
      Begin VB.CommandButton BroSave 
         Caption         =   "&Save"
         Height          =   255
         Left            =   1200
         Top             =   480
         Width           =   1275
         TabIndex        =   13
         Tag             =   "Save texture families"
      End
      Begin VB.CommandButton BroDelete 
         Caption         =   "&Delete"
         Height          =   255
         Left            =   1200
         Top             =   240
         Width           =   1215
         TabIndex        =   10
         Tag             =   "Delete this texture"
      End
      Begin VB.CommandButton BroImport 
         Caption         =   "&Import"
         Height          =   255
         Left            =   0
         Top             =   720
         Width           =   1215
         TabIndex        =   12
         Tag             =   "Import textures"
      End
      Begin VB.CommandButton New 
         Caption         =   "&New"
         Height          =   255
         Left            =   1200
         Top             =   0
         Width           =   1215
         TabIndex        =   17
         Tag             =   "Edit this texture's properties"
      End
      Begin VB.CommandButton BroLoad 
         Caption         =   "&Load"
         Height          =   255
         Left            =   0
         Top             =   480
         Width           =   1215
         TabIndex        =   14
         Tag             =   "Load texture families"
      End
      Begin VB.CommandButton BroApply 
         Caption         =   "&Apply"
         Height          =   255
         Left            =   0
         Top             =   240
         Width           =   1215
         TabIndex        =   16
         Tag             =   "Apply this texture to selected polys"
      End
      Begin VB.CommandButton BroEdit 
         Caption         =   "&Edit"
         Height          =   255
         Left            =   0
         Top             =   0
         Width           =   1215
         TabIndex        =   15
         Tag             =   "Edit this texture's properties"
      End
   End
   Begin Threed.SSRibbon Tex1 
      Height          =   315
      Left            =   825
      Top             =   640
      Width           =   315
      Tag             =   "View large textures"
      TabIndex        =   6
      _Version        =   65536
      _ExtentX        =   556
      _ExtentY        =   556
      _StockProps     =   65
      BackColor       =   12632256
      GroupAllowAllUp =   0   'False
      RoundedCorners  =   0   'False
      BevelWidth      =   1
      PictureUp       =   "frmTexBrowser.frx":0312
      PictureDn       =   "frmTexBrowser.frx":0424
   End
   Begin Threed.SSRibbon Tex2 
      Height          =   315
      Left            =   1140
      Top             =   640
      Width           =   315
      Tag             =   "View medium textures"
      TabIndex        =   5
      _Version        =   65536
      _ExtentX        =   556
      _ExtentY        =   556
      _StockProps     =   65
      BackColor       =   12632256
      Value           =   -1  'True
      GroupAllowAllUp =   0   'False
      RoundedCorners  =   0   'False
      BevelWidth      =   1
      PictureUp       =   "frmTexBrowser.frx":0440
      PictureDn       =   "frmTexBrowser.frx":0552
   End
   Begin Threed.SSRibbon Tex4 
      Height          =   315
      Left            =   1455
      Top             =   640
      Width           =   315
      Tag             =   "View small textures"
      TabIndex        =   4
      _Version        =   65536
      _ExtentX        =   556
      _ExtentY        =   556
      _StockProps     =   65
      BackColor       =   12632256
      GroupAllowAllUp =   0   'False
      RoundedCorners  =   0   'False
      BevelWidth      =   1
      PictureUp       =   "frmTexBrowser.frx":056E
      PictureDn       =   "frmTexBrowser.frx":0680
   End
   Begin Threed.SSRibbon TexSphere 
      Height          =   315
      Left            =   2040
      Top             =   640
      Width           =   315
      Tag             =   "Show textures as spheres"
      TabIndex        =   3
      _Version        =   65536
      _ExtentX        =   556
      _ExtentY        =   556
      _StockProps     =   65
      BackColor       =   12632256
      GroupNumber     =   2
      RoundedCorners  =   0   'False
      BevelWidth      =   1
      PictureUp       =   "frmTexBrowser.frx":069C
      PictureDn       =   "frmTexBrowser.frx":07AE
   End
   Begin Threed.SSCommand SetPlus 
      Height          =   315
      Left            =   315
      Top             =   0
      Width           =   270
      Tag             =   "Next texture family"
      TabIndex        =   2
      _Version        =   65536
      _ExtentX        =   476
      _ExtentY        =   556
      _StockProps     =   78
      Caption         =   ">"
      ForeColor       =   -2147483630
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   1
      RoundedCorners  =   0   'False
   End
   Begin Threed.SSCommand SetMinus 
      Height          =   315
      Left            =   60
      Top             =   0
      Width           =   270
      Tag             =   "Previous texture family"
      TabIndex        =   1
      _Version        =   65536
      _ExtentX        =   476
      _ExtentY        =   556
      _StockProps     =   78
      Caption         =   "<"
      ForeColor       =   -2147483630
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   1
      RoundedCorners  =   0   'False
   End
   Begin Threed.SSCommand GroupPlus 
      Height          =   315
      Left            =   315
      Top             =   660
      Width           =   270
      Tag             =   "Next texture family"
      TabIndex        =   19
      _Version        =   65536
      _ExtentX        =   476
      _ExtentY        =   556
      _StockProps     =   78
      Caption         =   ">"
      ForeColor       =   -2147483630
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   1
      RoundedCorners  =   0   'False
   End
   Begin Threed.SSCommand GroupMinus 
      Height          =   315
      Left            =   60
      Top             =   660
      Width           =   270
      Tag             =   "Previous texture family"
      TabIndex        =   20
      _Version        =   65536
      _ExtentX        =   476
      _ExtentY        =   556
      _StockProps     =   78
      Caption         =   "<"
      ForeColor       =   -2147483630
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelWidth      =   1
      RoundedCorners  =   0   'False
   End
End
Attribute VB_Name = "frmTexBrowser"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As String
Dim m38 As String
Dim m3C As Integer

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "TextureBrowser", 1
    TexPanel.Top = Height - TexPanel.Height
    BrowserHolder.Height = Height - BrowserHolder.Top - TexPanel.Height
    BrowserScroller.Height = BrowserHolder.Height - 2 * Screen.TwipsPerPixelY
    frmTexBrowser_Proc10 "", ""
End Sub

Public Sub BrowserShow()
    Show
    DoBrowserCam "OPEN"
End Sub

Public Sub BrowserRefresh()
    DoBrowserCam "OPEN"
End Sub

Public Sub BrowserHide()
    gUNMAIN_0.ServerExec "CAMERA CLOSE NAME=BrowserCam"
End Sub

Public Function GetCurrent() As String
    GetCurrent = gUNMAIN_0.ServerGetProp("ED", "CURTEX")
End Function

Private Sub BroLoad_Click()
    Dim Local88 As String
    Dim Local8C As String
    On Error GoTo L20C
    gUNMAIN_0.ServerDisable
    frmDialogs.TexFamLoad.filename = ""
    frmDialogs.TexFamLoad.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.TexFamLoad)
    If frmDialogs.TexFamLoad.filename <> "" Then
        Screen.MousePointer = 11
        Local88 = Trim(frmDialogs.TexFamLoad.filename)
        Do While Local88 <> ""
            gUNMAIN_0.BeginSlowTask "Loading textures"
            Local8C = undefs_Proc11(Local88)
            gUNMAIN_0.ServerExec "OBJ LOAD FILE=" & undefs_Proc31(Local8C)
            gUNMAIN_0.EndSlowTask
        Loop
        Do While InStr(1&, Local8C, "\", 0&)
            Local8C = Mid(Local8C, InStr(1&, Local8C, "\", 0&) + 1&)
        Loop
        If InStr(1&, Local8C, ".", 0&) Then
            Local8C = Left(Local8C, InStr(1&, Local8C, ".", 0&) - 1&)
        End If
        frmTexBrowser_Proc10 Local8C, ""
        Screen.MousePointer = 0
    End If
L20C:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub BroSave_Click()
    Dim Local88K As String
    Dim Local8C As String
    Local8C = frmTexBrowser_Proc11
    If Local8C = "" Then
        frmTexBrowser_Proc15
    Else
        If InStr(1&, Local8C, " ", 0&) > 0& Then
            Local88K = Left(Local8C, InStr(1&, Local8C, " ", 0&) - 1&)
        Else
            Local88K = Local8C
        End If
        frmDialogs.TexFamSave.filename = Trim(Local88K) & ".utx"
        On Error GoTo L1B9
LBB:
        On Error GoTo L1AD
        gUNMAIN_0.ServerDisable
        frmDialogs.TexFamSave.DialogTitle = "Save " & Local8C & " texture Set"
        frmDialogs.TexFamSave.ShowSave
        gUNMAIN_0.ServerEnable
        Call UNMAIN_Proc8(frmDialogs.TexFamSave)
        On Error GoTo 0
        Local88K = frmDialogs.TexFamSave.filename
        If Local88K <> "" Then
            gUNMAIN_0.ServerExec "OBJ SAVEPACKAGE PACKAGE=" & undefs_Proc31(Local8C) & " FILE=" & undefs_Proc31(Local88K)
        End If
    End If
L1AD:
    gUNMAIN_0.ServerEnable
    Exit Sub
L1B9:
    Local88K = ""
    frmDialogs.TexFamSave.filename = ""
    On Error GoTo 0
    GoTo LBB
End Sub

Private Sub BroImport_Click()
    Dim Local88 As String
    On Error GoTo L227
    gUNMAIN_0.ServerDisable
    frmDialogs.TexImport.filename = ""
    frmDialogs.TexImport.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.TexImport)
    gUNMAIN_20 = Trim(frmDialogs.TexImport.filename)
    frmTexImport.TexSet.Text = frmTexBrowser_Proc11
    If frmTexImport.TexSet.Text = "" Or frmTexImport.TexSet.Text = "(All)" Then
        frmTexImport.TexSet.Text = "Untitled"
    End If
    frmTexImport.TexGroup.Text = frmTexBrowser_Proc12
    If frmTexImport.TexGroup.Text = "" Or frmTexImport.TexGroup.Text = "(All)" Then
        frmTexImport.TexGroup.Text = "None"
    End If
    frmTexImport.Show 1
    If gUNMAIN_E = 0 Then
        frmTexBrowser_Proc10 (frmTexImport.TexSet.Text), frmTexImport.TexGroup
    End If
L227:
    gUNMAIN_0.ServerEnable
End Sub

Public Sub BroDelete_Click()
    Dim Local88 As String
    Dim Local8C As String
    Local8C = gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture")
    gUNMAIN_0.ServerExec "POLY DEFAULT TEXTURE=Default"
    Local88 = gUNMAIN_0.ServerGetProp("Obj", "Delete Class=Texture Package=None Object=" & Local8C)
    If Local88 = "" Then
        DoBrowserCam "UPDATE"
    Else
        Call MsgBox(Local88, 0&, "Can't delete texture")
    End If
End Sub

Public Sub BroExport_Click()
    On Error GoTo L14D
    gUNMAIN_0.ServerDisable
    frmDialogs.ExportTex.DialogTitle = "Export texture " & gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture")
    frmDialogs.ExportTex.ShowSave
    Call UNMAIN_Proc8(frmDialogs.ExportTex)
    If frmDialogs.ExportTex.filename <> "" Then
        gUNMAIN_0.ServerExec "OBJ EXPORT TYPE=TEXTURE NAME=" & undefs_Proc31((gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture"))) & "FILE=" & undefs_Proc31((frmDialogs.ExportTex.filename))
    End If
L14D:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub frmTexBrowser_Proc10(Arg1 As String, Arg2 As String)
    Dim Local88K As String
    Dim Unused8C As Long
    Dim Local90K As String
    Dim Local92 As Integer
    Dim Local98D As String
    m3C = -1
    If Arg1 <> "" Then
        m34 = Arg1
    Else
        If TexSet.ListIndex >= 0 Then
            m34 = TexSet.List(TexSet.ListIndex)
        Else
            m34 = ""
        End If
    End If
    Local90K = gUNMAIN_0.ServerGetProp("Obj", "Packages Class=Texture")
    TexSet.Clear
    TexSet.AddItem "(All)"
    TexSet.ListIndex = 0
    Do While Local90K <> ""
        TexSet.AddItem undefs_Proc33(Local90K)
    Loop
    For Local92 = 0 To TexSet.ListCount - 1
        If TexSet.List(Local92) = m34 Then
            TexSet.ListIndex = Local92
        End If
    Next Local92
    TexGroup.Clear
    If TexSet.ListIndex >= 0 Then
        TexGroup.AddItem "(All)"
        TexGroup.ListIndex = 0
        Local90K = gUNMAIN_0.ServerGetProp("Obj", "Groups Class=Texture Package=" & TexSet.List(TexSet.ListIndex))
        Do While Local90K <> ""
            TexGroup.AddItem undefs_Proc33(Local90K)
        Loop
        For Local92 = 0 To TexGroup.ListCount = 1
            If TexGroup.List(Local92) = Arg2 Then
                TexGroup.ListIndex = Local92
            End If
        Next Local92
    End If
    DoBrowserCam "UPDATE"
    m3C = 0
End Sub

Private Function frmTexBrowser_Proc11() As String
    Dim Local8C As String
    If TexSet.ListIndex < 0 Then
        frmTexBrowser_Proc11 = ""
    Else
        If TexSet.List(TexSet.ListIndex) = "(none)" Then
            frmTexBrowser_Proc11 = ""
        Else
            frmTexBrowser_Proc11 = Trim(TexSet.List(TexSet.ListIndex))
        End If
    End If
End Function

Private Function frmTexBrowser_Proc12() As String
    Dim Local8C As String
    If TexGroup.ListIndex < 0 Then
        frmTexBrowser_Proc12 = ""
    Else
        If TexGroup.List(TexGroup.ListIndex) = "(none)" Then
            frmTexBrowser_Proc12 = ""
        Else
            frmTexBrowser_Proc12 = Trim(TexGroup.List(TexGroup.ListIndex))
        End If
    End If
End Function

Public Sub BroApply_Click()
    gUNMAIN_0.ServerExec "POLY SET TEXTURE=" & GetCurrent
    gUNMAIN_0.ServerExec "POLY DEFAULT TEXTURE=" & GetCurrent
End Sub

Public Sub BrowserEdit_Click()
    ' (empty)
End Sub

Private Sub frmTexBrowser_Proc15()
    Call MsgBox("You must position the cursor on a texture Set name first", 16&)
End Sub

Private Sub GroupMinus_Click()
    If TexGroup.ListIndex = 0 Then
        TexGroup.ListIndex = TexGroup.ListCount - 1
    Else
        TexGroup.ListIndex = TexGroup.ListIndex - 1
    End If
End Sub

Private Sub GroupPlus_Click()
    If TexGroup.ListIndex = TexGroup.ListCount - 1 Then
        TexGroup.ListIndex = 0
    Else
        TexGroup.ListIndex = TexGroup.ListIndex + 1
    End If
End Sub

Private Sub New_Click()
    frmNewTex.Show 1
    If gUNMAIN_12 = 1 Then
        frmTexBrowser_Proc10 (frmNewTex.TexSet.Text), frmNewTex.TexGroup
        gUNMAIN_0.ServerExec "HOOK TEXTUREPROPERTIES TEXTURE=" & frmNewTex.TexName.Text
        frmTexProp.SetTexture (frmNewTex.TexName.Text)
    End If
End Sub

Private Sub TexGroup_Click()
    DoBrowserCam "UPDATE"
End Sub

Private Sub TexSet_Click()
    If Not m3C Then
        BrowserScroller.Value = 0
        frmTexBrowser_Proc10 (TexSet.List(TexSet.ListIndex)), (TexGroup.List(TexGroup.ListIndex))
    End If
End Sub

Private Sub BrowserScroller_Scroll()
    DoBrowserCam "UPDATE"
End Sub

Private Sub BrowserScroller_Change()
    DoBrowserCam "UPDATE"
    TexSet.SetFocus
End Sub

Public Sub BroEdit_Click()
    gUNMAIN_0.ServerExec "HOOK TEXTUREPROPERTIES TEXTURE=" & gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture")
    frmTexProp.SetTexture (gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture"))
End Sub

Public Sub DoBrowserCam(Cmd As String)
    Dim Local86 As Integer
    Dim Local8C As Long
    Dim Local90 As String
    If Tex1.Value Then
        Local86 = 128
    Else
        If Tex2.Value Then
            Local86 = 64
        Else
            If Tex4.Value Then
                Local86 = 32
            Else
                Local86 = 0
            End If
        End If
    End If
    If Local86 = 0 Then
        BrowserScroller.Visible = 0
        gUNMAIN_0.ServerExec "CAMERA CLOSE NAME=BrowserCam"
    Else
        gUNMAIN_0.ServerExec "CAMERA " & Cmd & " X=10 Y=0" & " XR=" & Trim(Str(BrowserHolder.ScaleWidth - 10)) & " YR=" & Trim(Str(BrowserHolder.ScaleHeight)) & " FLAGS=" & Trim(Str(8777)) & " HWND=" & Trim(Str(BrowserHolder.hwnd)) & " MISC1=" & Trim(Str(Local86)) & " MISC2=" & Trim(Str(BrowserScroller.Value)) & " REN=" & Trim(Str(17)) & " NAME=BrowserCam PACKAGE=" & undefs_Proc31((TexSet.List(TexSet.ListIndex))) & " GROUP=" & undefs_Proc31((TexGroup.List(TexGroup.ListIndex)))
        Local90 = gUNMAIN_0.ServerGetProp("ED", "LASTSCROLL")
        Local8C = Val(Local90)
        If Local8C <= 32767& Then
            BrowserScroller.Max = Local8C
        Else
            BrowserScroller.Max = 32767
        End If
        BrowserScroller.LargeChange = 512
        BrowserScroller.SmallChange = 64
        BrowserScroller.Visible = -1
    End If
End Sub

Private Sub SetMinus_Click()
    If TexSet.ListIndex = 0 Then
        TexSet.ListIndex = TexSet.ListCount - 1
    Else
        TexSet.ListIndex = TexSet.ListIndex - 1
    End If
End Sub

Private Sub SetPlus_Click()
    If TexSet.ListIndex = TexSet.ListCount - 1 Then
        TexSet.ListIndex = 0
    Else
        TexSet.ListIndex = TexSet.ListIndex + 1
    End If
End Sub

Private Sub Tex1_Click(Value As Integer)
    DoBrowserCam "UPDATE"
End Sub

Private Sub Tex2_Click(Value As Integer)
    DoBrowserCam "UPDATE"
End Sub

Private Sub Tex4_Click(Value As Integer)
    DoBrowserCam "UPDATE"
End Sub

Private Sub TexSphere_Click(Value As Integer)
    frmTexBrowser_Proc10 "", ""
End Sub

Private Sub frmTexBrowser_Proc31(Arg1 As Variant)
    DoBrowserCam "UPDATE"
End Sub

Public Sub TextureList_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 2 Then
        frmPopups.TBProperties.Caption = "&Edit " & gUNMAIN_0.ServerGetProp("Texture", "CurrentTexture") & " properties..."
        PopupMenu frmPopups.TexBrowser
    End If
End Sub

Private Sub frmTexBrowser_Proc33()
    If frmTexBrowser_Proc11 <> "(All)" Then
        gUNMAIN_0.ServerExec "Texture Kill PACKAGE=" & frmTexBrowser_Proc11
        frmTexBrowser_Proc10 "", ""
    End If
End Sub

