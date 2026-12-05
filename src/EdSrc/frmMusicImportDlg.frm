VERSION 5.00
Begin VB.Form frmMusicImportDlg 
   Caption         =   "Imort Music"
   Icon            =   "frmMusicImportDlg.frx":0000
   LinkTopic       =   "Form2"
   ClientHeight    =   1590
   ClientLeft      =   4305
   ClientTop       =   4365
   ClientWidth     =   4935
   PaletteMode     =   1
   Begin VB.CommandButton OkAll 
      Caption         =   "Ok to &All"
      Height          =   375
      Left            =   1260
      Top             =   1200
      Width           =   1215
      TabIndex        =   8
   End
   Begin VB.Frame Frame1 
      Caption         =   "Music name"
      Height          =   1155
      Left            =   60
      Top             =   0
      Width           =   4755
      TabIndex        =   3
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.TextBox MusicName 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   1500
         Top             =   660
         Width           =   2955
         Text            =   "???"
         TabIndex        =   4
         MaxLength       =   15
      End
      Begin VB.Label Label1 
         Caption         =   "File:"
         Height          =   255
         Left            =   120
         Top             =   360
         Width           =   1275
         TabIndex        =   7
         Alignment       =   1
      End
      Begin VB.Label Fname 
         Caption         =   "Fname"
         Height          =   255
         Left            =   1500
         Top             =   360
         Width           =   2955
         TabIndex        =   6
      End
      Begin VB.Label Label3 
         Caption         =   "Song Name:"
         Height          =   255
         Left            =   60
         Top             =   660
         Width           =   1335
         TabIndex        =   5
         Alignment       =   1
      End
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Skip"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   2580
      Top             =   1200
      Width           =   1095
      TabIndex        =   2
   End
   Begin VB.CommandButton OK 
      Caption         =   "&Ok"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   60
      Top             =   1200
      Width           =   1095
      TabIndex        =   1
      Default         =   -1  'True
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   3720
      Top             =   1200
      Width           =   1095
      TabIndex        =   0
      Cancel          =   -1  'True
   End
End
Attribute VB_Name = "frmMusicImportDlg"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Variant
Dim m44 As Integer

Public Sub DoNext()
    Fname.Caption = undefs_Proc11(gUNMAIN_20)
    If frmMusicImportDlg.Fname.Caption = "" Then
        gUNMAIN_E = 0
        m44 = 0
        Unload Me
    End If
    frmMusicImportDlg.MusicName.Text = undefs_Proc12(Fname.Caption)
    If m44 = 1 Then
        Ok_Click
    End If
End Sub

Private Sub Cancel_Click()
    gUNMAIN_E = 1
    m44 = 0
    Hide
End Sub

Private Sub Form_Activate()
    DoNext
End Sub

Private Sub Form_Load()
    m44 = 0
    gUNMAIN_0.MakeFormFit Me
End Sub

Private Sub Ok_Click()
    Dim Local88K As String
    Dim Local8C As String
    Local88K = frmMusicImportDlg.Fname.Caption
    Local8C = Trim(frmMusicImportDlg.MusicName)
    gUNMAIN_E = 0
    If Len(Local8C) = 0& Or Len(Local8C) > 15& Then
        Call MsgBox("Music name name must be given, and must be 1-15 characters", 16&)
    Else
        gUNMAIN_0.ServerExec "MUSIC IMPORT FILE=" & undefs_Proc31(Local88K) & " NAME=" & undefs_Proc31(Local8C)
        DoNext
    End If
End Sub

Private Sub OkAll_Click()
    m44 = 1
    Ok_Click
End Sub

