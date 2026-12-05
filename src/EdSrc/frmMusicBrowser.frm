VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmMusicBrowser 
   Caption         =   "Music Browser"
   BorderStyle     =   0
   Icon            =   "frmMusicBrowser.frx":0000
   LinkTopic       =   "Form2"
   ClientHeight    =   5865
   ClientLeft      =   1305
   ClientTop       =   2820
   ClientWidth     =   2490
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.PictureBox MusicHolder 
      Height          =   4875
      Left            =   60
      Top             =   60
      Width           =   2355
      TabIndex        =   7
      Begin VB.ListBox SongList 
         BackColor       =   &H8000000F&
         Height          =   4815
         Left            =   0
         Top             =   0
         Width           =   2295
         TabIndex        =   8
         Sorted          =   -1  'True
         IntegralHeight  =   0   'False
      End
   End
   Begin Threed.SSPanel MusicButtonPanel 
      Height          =   855
      Left            =   0
      Top             =   4980
      Width           =   2415
      TabIndex        =   0
      _Version        =   65536
      _ExtentX        =   4260
      _ExtentY        =   1508
      _StockProps     =   15
      ForeColor       =   -2147483630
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
      Begin VB.CommandButton MusicExport 
         Caption         =   "&Export"
         Height          =   255
         Left            =   1200
         Top             =   540
         Width           =   1155
         TabIndex        =   6
      End
      Begin VB.CommandButton MusicImport 
         Caption         =   "&Import"
         Height          =   255
         Left            =   60
         Top             =   540
         Width           =   1155
         TabIndex        =   5
      End
      Begin VB.CommandButton MusicSave 
         Caption         =   "&Save"
         Height          =   255
         Left            =   1200
         Top             =   300
         Width           =   1155
         TabIndex        =   4
      End
      Begin VB.CommandButton MusicLoad 
         Caption         =   "&Load"
         Height          =   255
         Left            =   60
         Top             =   300
         Width           =   1155
         TabIndex        =   3
      End
      Begin VB.CommandButton MusicStop 
         Caption         =   "&Stop"
         Height          =   255
         Left            =   1200
         Top             =   60
         Width           =   1155
         TabIndex        =   2
      End
      Begin VB.CommandButton MusicTest 
         Caption         =   "&Play"
         Height          =   255
         Left            =   60
         Top             =   60
         Width           =   1155
         TabIndex        =   1
      End
   End
End
Attribute VB_Name = "frmMusicBrowser"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "MusicBrowser", 1
    MusicButtonPanel.Top = Height - MusicButtonPanel.Height
    MusicHolder.Height = Height - MusicButtonPanel.Height
    SongList.Height = MusicHolder.ScaleHeight
    BrowserRefresh ""
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub MusicExport_Click()
    Dim Local88 As String
    If GetCurrent = "" Then
        Exit Sub
    End If
    Local88 = gUNMAIN_0.ServerGetProp("Music", "FileType PACKAGE=" & GetCurrent & " NAME=" & GetCurrent)
    On Error GoTo L20A
    gUNMAIN_0.ServerDisable
    frmDialogs.MusicExportDlg.filename = Trim(GetCurrent) & "." & Local88
    frmDialogs.MusicExportDlg.DialogTitle = "Export music " & GetCurrent
    frmDialogs.MusicExportDlg.ShowSave
    Call UNMAIN_Proc8(frmDialogs.MusicExportDlg)
    On Error GoTo 0
    If frmDialogs.MusicExportDlg.filename <> "" Then
        gUNMAIN_0.ServerExec "OBJ EXPORT TYPE=MUSIC" & " PACKAGE=" & undefs_Proc31((GetCurrent)) & " NAME=" & undefs_Proc31((GetCurrent)) & " FILE=" & undefs_Proc31((frmDialogs.MusicExportDlg.filename))
    End If
L20A:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub MusicImport_Click()
    Dim Local88K As String
    Dim Local8C As String
    gUNMAIN_0.ServerDisable
    On Error GoTo L139
    frmDialogs.MusicImportDlg.filename = ""
    frmDialogs.MusicImportDlg.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.MusicImportDlg)
    Local88K = Trim(frmDialogs.MusicImportDlg.filename)
    Do While Local88K <> ""
        Local8C = undefs_Proc11(Local88K)
        gUNMAIN_0.ServerExec "OBJ IMPORT STANDALONE TYPE=MUSIC FILE=" & undefs_Proc31(Local8C) & " NAME=" & undefs_Proc12(Local8C) & " PACKAGE=" & undefs_Proc31((undefs_Proc12(Local8C)))
    Loop
    If gUNMAIN_E = 0 Then
        BrowserRefresh (undefs_Proc12(Local8C))
    End If
L139:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub MusicLoad_Click()
    Dim Local88K As String
    Dim Local8C As String
    On Error GoTo L106
    gUNMAIN_0.ServerDisable
    frmDialogs.MusicLoadDlg.filename = ""
    frmDialogs.MusicLoadDlg.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.MusicLoadDlg)
    On Error GoTo 0
    If frmDialogs.MusicLoadDlg.filename <> "" Then
        Local88K = frmDialogs.MusicLoadDlg.filename
        Do While Local88K <> ""
            Local8C = undefs_Proc11(Local88K)
            gUNMAIN_0.ServerExec "OBJ LOAD FILE=" & undefs_Proc31(Local8C)
        Loop
        BrowserRefresh (undefs_Proc12(Local8C))
    End If
L106:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub MusicSave_Click()
    If GetCurrent = "" Then
        Exit Sub
    End If
    On Error GoTo L176
    gUNMAIN_0.ServerDisable
    frmDialogs.MusicSaveDlg.filename = Trim(GetCurrent) & ".umx"
    frmDialogs.MusicSaveDlg.DialogTitle = "Save music " & GetCurrent
    frmDialogs.MusicSaveDlg.ShowSave
    Call UNMAIN_Proc8(frmDialogs.MusicSaveDlg)
    On Error GoTo 0
    If frmDialogs.MusicSaveDlg.filename <> "" Then
        gUNMAIN_0.ServerExec "OBJ SAVEPACKAGE PACKAGE=" & undefs_Proc31((GetCurrent)) & " FILE=" & undefs_Proc31((frmDialogs.MusicSaveDlg.filename))
    End If
L176:
    gUNMAIN_0.ServerEnable
End Sub

Public Function GetCurrent() As String
    If SongList.ListIndex >= 0 Then
        GetCurrent = SongList.List(SongList.ListIndex)
    End If
End Function

Public Sub BrowserHide()
    Unload Me
End Sub

Public Sub BrowserRefresh(N As String)
    Dim Local88K As String
    Dim Local8C As String
    Dim Local8E As Integer
    SongList.Clear
    Local88K = gUNMAIN_0.ServerGetProp("OBJ", "QUERY TYPE=MUSIC")
    Do While Local88K <> ""
        Local8C = undefs_Proc32(Local88K)
        SongList.AddItem Local8C
    Loop
    If SongList.ListCount > 0 Then
        SongList.ListIndex = 0
    End If
    For Local8E = 0 To SongList.ListCount - 1
        If UCase(SongList.List(Local8E)) = UCase(N) Then
            SongList.ListIndex = Local8E
        End If
    Next Local8E
End Sub

Public Sub BrowserShow()
    Show
End Sub

Private Sub MusicStop_Click()
    gUNMAIN_0.ServerExec "MUSIC PLAY NAME=None"
End Sub

Private Sub MusicTest_Click()
    If GetCurrent <> "" Then
        gUNMAIN_0.ServerExec "MUSIC PLAY NAME=" & GetCurrent
    End If
End Sub

Private Sub SongList_DblClick()
    MusicTest_Click
End Sub

