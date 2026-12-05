VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmSoundFXBrowser 
   Caption         =   "Sound Browser"
   BorderStyle     =   0
   Icon            =   "frmSoundFXBrowser.frx":0000
   LinkTopic       =   "Form2"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ClientHeight    =   6420
   ClientLeft      =   6945
   ClientTop       =   2535
   ClientWidth     =   2445
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.ComboBox PkgList 
      Style           =   2
      BackColor       =   &H00C0C0C0&
      Height          =   315
      Left            =   60
      Top             =   0
      Width           =   2310
      MousePointer    =   1
      TabIndex        =   10
      List            =   "frmSoundFXBrowser.frx":0004
      Sorted          =   -1  'True
      Tag             =   "Current texture family"
      ItemData        =   "frmSoundFXBrowser.frx":0006
   End
   Begin VB.ComboBox GrpList 
      Style           =   2
      BackColor       =   &H00C0C0C0&
      Height          =   315
      Left            =   60
      Top             =   300
      Width           =   2310
      MousePointer    =   1
      TabIndex        =   9
      List            =   "frmSoundFXBrowser.frx":0008
      Sorted          =   -1  'True
      Tag             =   "Current texture family"
      ItemData        =   "frmSoundFXBrowser.frx":000A
   End
   Begin VB.PictureBox SoundsHolder 
      Height          =   4395
      Left            =   60
      Top             =   660
      Width           =   2355
      TabIndex        =   7
      Begin VB.ListBox SoundList 
         BackColor       =   &H8000000F&
         Height          =   4275
         Left            =   0
         Top             =   0
         Width           =   2295
         TabIndex        =   8
         Sorted          =   -1  'True
         IntegralHeight  =   0   'False
      End
   End
   Begin Threed.SSPanel SoundButtonPanel 
      Height          =   1035
      Left            =   0
      Top             =   5100
      Width           =   2415
      TabIndex        =   0
      _Version        =   65536
      _ExtentX        =   4260
      _ExtentY        =   1826
      _StockProps     =   15
      ForeColor       =   -2147483630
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
      Begin VB.CommandButton SoundExport 
         Caption         =   "&Export"
         Height          =   255
         Left            =   1200
         Top             =   780
         Width           =   1155
         TabIndex        =   6
      End
      Begin VB.CommandButton SoundSave 
         Caption         =   "&Save"
         Height          =   255
         Left            =   1200
         Top             =   540
         Width           =   1155
         TabIndex        =   2
      End
      Begin VB.CommandButton Delete 
         Caption         =   "&Delete"
         Height          =   255
         Left            =   1200
         Top             =   300
         Width           =   1155
         TabIndex        =   11
      End
      Begin VB.CommandButton SoundImport 
         Caption         =   "&Import"
         Height          =   255
         Left            =   60
         Top             =   780
         Width           =   1155
         TabIndex        =   5
      End
      Begin VB.CommandButton SoundLoad 
         Caption         =   "&Load"
         Height          =   255
         Left            =   60
         Top             =   540
         Width           =   1155
         TabIndex        =   1
      End
      Begin VB.CommandButton SoundStop 
         Caption         =   "&Stop"
         Height          =   255
         Left            =   60
         Top             =   300
         Width           =   1155
         TabIndex        =   3
      End
      Begin VB.CommandButton SoundTest 
         Caption         =   "&Play"
         Height          =   255
         Left            =   60
         Top             =   60
         Width           =   2295
         TabIndex        =   4
      End
   End
End
Attribute VB_Name = "frmSoundFXBrowser"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer

Private Sub Delete_Click()
    Dim Local88 As String
    Local88 = gUNMAIN_0.ServerGetProp("Obj", "Delete Class=Sound Object=" & GetCurrent)
    If Local88 = "" Then
        frmSoundFXBrowser_Proc4 (PkgList.List(PkgList.ListIndex)), (GrpList.List(GrpList.ListIndex)), ""
    Else
        Call MsgBox(Local88, 0&, "Can't delete sound")
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "SoundBrowser", 1
    SoundButtonPanel.Top = Height - SoundButtonPanel.Height
    SoundsHolder.Height = SoundButtonPanel.Top - SoundsHolder.Top
    SoundList.Height = SoundsHolder.ScaleHeight
    frmSoundFXBrowser_Proc4 "", "", ""
End Sub

Public Function GetCurrent() As String
    If SoundList.ListIndex >= 0 Then
        GetCurrent = SoundList.List(SoundList.ListIndex)
    End If
End Function

Public Sub BrowserShow()
    Show
End Sub

Private Sub frmSoundFXBrowser_Proc4(Arg1 As String, Arg2 As String, Arg3 As String)
    Dim Local88 As String
    Dim Local8A As Integer
    If m34 Then
        Exit Sub
    End If
    m34 = -1
    PkgList.Clear
    Local88 = gUNMAIN_0.ServerGetProp("OBJ", "PACKAGES CLASS=Sound")
    Do While Local88 <> ""
        PkgList.AddItem undefs_Proc33(Local88)
    Loop
    If PkgList.ListCount = 0 Then
        PkgList.AddItem "(none)"
    End If
    PkgList.ListIndex = 0
    For Local8A = 0 To PkgList.ListCount - 1
        If PkgList.List(Local8A) = Arg1 Then
            PkgList.ListIndex = Local8A
        End If
    Next Local8A
    GrpList.Clear
    GrpList.AddItem "(All)"
    Local88 = gUNMAIN_0.ServerGetProp("OBJ", "GROUPS CLASS=Sound PACKAGE=" & PkgList.List(PkgList.ListIndex))
    Do While Local88 <> ""
        GrpList.AddItem undefs_Proc33(Local88)
    Loop
    If GrpList.ListCount > 1 Then
        GrpList.ListIndex = 1
    Else
        GrpList.ListIndex = 0
    End If
    For Local8A = 0 To GrpList.ListCount - 1
        If GrpList.List(Local8A) = Arg2 Then
            GrpList.ListIndex = Local8A
        End If
    Next Local8A
    SoundList.Clear
    Local88 = gUNMAIN_0.ServerGetProp("OBJ", "QUERY TYPE=Sound PACKAGE=" & PkgList.List(PkgList.ListIndex) & " GROUP=" & GrpList.List(GrpList.ListIndex))
    Do While Local88 <> ""
        SoundList.AddItem undefs_Proc32(Local88)
    Loop
    If SoundList.ListCount = 0 Then
        SoundList.AddItem "(none)"
    End If
    SoundList.ListIndex = 0
    For Local8A = 0 To SoundList.ListCount - 1
        If SoundList.List(Local8A) = Arg3 Then
            SoundList.ListIndex = Local8A
        End If
    Next Local8A
    m34 = 0
End Sub

Public Sub BrowserHide()
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub frmSoundFXBrowser_Proc7()
    Hide
End Sub

Private Sub GrpList_Click()
    frmSoundFXBrowser_Proc4 (PkgList.List(PkgList.ListIndex)), (GrpList.List(GrpList.ListIndex)), ""
End Sub

Private Sub PkgList_Click()
    frmSoundFXBrowser_Proc4 (PkgList.List(PkgList.ListIndex)), "", ""
End Sub

Private Sub SoundExport_Click()
    Dim Local88 As String
    If GetCurrent = "" Then
        Exit Sub
    End If
    Local88 = gUNMAIN_0.ServerGetProp("Sound", "FileType PACKAGE=" & PkgList.List(PkgList.ListIndex) & " NAME=" & GetCurrent)
    On Error GoTo L255
    gUNMAIN_0.ServerDisable
    frmDialogs.SoundExportDlg.filename = Trim(GetCurrent) & "." & Local88
    frmDialogs.SoundExportDlg.DialogTitle = "Export sound " & GetCurrent
    frmDialogs.SoundExportDlg.ShowSave
    Call UNMAIN_Proc8(frmDialogs.SoundExportDlg)
    On Error GoTo 0
    If frmDialogs.SoundExportDlg.filename <> "" Then
        gUNMAIN_0.ServerExec "OBJ EXPORT TYPE=SOUND" & " PACKAGE=" & undefs_Proc31((PkgList.List(PkgList.ListIndex))) & " NAME=" & undefs_Proc31((GetCurrent)) & " FILE=" & undefs_Proc31((frmDialogs.SoundExportDlg.filename))
    End If
L255:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SoundList_DblClick()
    SoundTest_Click
End Sub

Private Sub SoundTest_Click()
    If GetCurrent <> "" Then
        gUNMAIN_0.ServerExec "AUDIO PLAY NAME=" & GetCurrent
    End If
End Sub

Private Sub SoundImport_Click()
    Dim Local88K As String
    Dim Local8C As String
    On Error GoTo L125
    gUNMAIN_0.ServerDisable
    frmDialogs.SoundImportDlg.filename = ""
    frmDialogs.SoundImportDlg.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.SoundImportDlg)
    On Error GoTo 0
    gUNMAIN_20 = Trim(frmDialogs.SoundImportDlg.filename)
    frmSoundImportDlg.Show 1
    frmSoundFXBrowser_Proc4 (frmSoundImportDlg.SoundPackage.Text), frmSoundImportDlg.SoundGroup, frmSoundImportDlg.SoundName
L125:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SoundLoad_Click()
    Dim Local88K As String
    Dim Local8C As String
    On Error GoTo L11E
    gUNMAIN_0.ServerDisable
    frmDialogs.SoundLoadDlg.filename = ""
    frmDialogs.SoundLoadDlg.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.SoundLoadDlg)
    On Error GoTo 0
    If frmDialogs.SoundLoadDlg.filename <> "" Then
        Local88K = frmDialogs.SoundLoadDlg.filename
        Do While Local88K <> ""
            Local8C = undefs_Proc12(Local88K)
            gUNMAIN_0.ServerExec "OBJ LOAD FILE=" & undefs_Proc31((undefs_Proc11(Local88K)))
        Loop
        frmSoundFXBrowser_Proc4 Local8C, "", ""
    End If
L11E:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SoundSave_Click()
    On Error GoTo L1A7
    gUNMAIN_0.ServerDisable
    frmDialogs.SoundSaveDlg.filename = PkgList.List(PkgList.ListIndex) & ".uax"
    frmDialogs.SoundSaveDlg.DialogTitle = "Save sound package " & PkgList.List(PkgList.ListIndex)
    frmDialogs.SoundSaveDlg.ShowSave
    Call UNMAIN_Proc8(frmDialogs.SoundSaveDlg)
    On Error GoTo 0
    If frmDialogs.SoundSaveDlg.filename <> "" Then
        gUNMAIN_0.ServerExec "OBJ SAVEPACKAGE PACKAGE=" & PkgList.List(PkgList.ListIndex) & " FILE=" & undefs_Proc31((frmDialogs.SoundSaveDlg.filename))
    End If
L1A7:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SoundStop_Click()
    gUNMAIN_0.ServerExec "AUDIO PLAY NAME=None"
End Sub

