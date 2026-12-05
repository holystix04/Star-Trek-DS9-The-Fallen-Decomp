VERSION 5.00
Begin VB.Form frmSoundImportDlg 
   Caption         =   "Import a sound"
   Icon            =   "frmSoundImportDlg.frx":0000
   LinkTopic       =   "Form2"
   ClientHeight    =   2400
   ClientLeft      =   4305
   ClientTop       =   6870
   ClientWidth     =   4860
   PaletteMode     =   1
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   3660
      Top             =   1980
      Width           =   1155
      TabIndex        =   6
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton OK 
      Caption         =   "&Ok"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   60
      Top             =   1980
      Width           =   1095
      TabIndex        =   3
      Default         =   -1  'True
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Skip"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   2460
      Top             =   1980
      Width           =   1155
      TabIndex        =   5
   End
   Begin VB.Frame Frame1 
      Caption         =   "Sound name"
      Height          =   1815
      Left            =   60
      Top             =   60
      Width           =   4755
      TabIndex        =   7
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.TextBox SoundPackage 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   960
         Top             =   1320
         Width           =   2415
         Text            =   "General"
         TabIndex        =   2
         MaxLength       =   15
      End
      Begin VB.TextBox SoundGroup 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   960
         Top             =   960
         Width           =   2415
         Text            =   "General"
         TabIndex        =   1
         MaxLength       =   15
      End
      Begin VB.TextBox SoundName 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   960
         Top             =   600
         Width           =   2415
         Text            =   "???"
         TabIndex        =   0
         MaxLength       =   15
      End
      Begin VB.Label Label2 
         Caption         =   "Package:"
         Height          =   255
         Left            =   60
         Top             =   1320
         Width           =   795
         TabIndex        =   12
         Alignment       =   1
      End
      Begin VB.Label Label4 
         Caption         =   "Group:"
         Height          =   255
         Left            =   60
         Top             =   960
         Width           =   795
         TabIndex        =   11
         Alignment       =   1
      End
      Begin VB.Label Label3 
         Caption         =   "Name:"
         Height          =   255
         Left            =   60
         Top             =   660
         Width           =   795
         TabIndex        =   10
         Alignment       =   1
      End
      Begin VB.Label Fname 
         Caption         =   "Fname"
         Height          =   255
         Left            =   960
         Top             =   360
         Width           =   3495
         TabIndex        =   9
      End
      Begin VB.Label Label1 
         Caption         =   "File:"
         Height          =   255
         Left            =   120
         Top             =   360
         Width           =   735
         TabIndex        =   8
         Alignment       =   1
      End
   End
   Begin VB.CommandButton OkAll 
      Caption         =   "Ok to &All"
      Height          =   375
      Left            =   1200
      Top             =   1980
      Width           =   1215
      TabIndex        =   4
   End
End
Attribute VB_Name = "frmSoundImportDlg"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Variant
Dim m44 As Integer

Private Sub Cancel_Click()
    gUNMAIN_E = 1
    m44 = 0
    Hide
End Sub

Private Sub Form_Activate()
    SoundGroup.Text = frmSoundFXBrowser.GrpList.List(frmSoundFXBrowser.GrpList.ListIndex)
    SoundPackage.Text = frmSoundFXBrowser.PkgList.List(frmSoundFXBrowser.PkgList.ListIndex)
    DoNext
End Sub

Private Sub Form_Load()
    m44 = 0
    gUNMAIN_0.MakeFormFit Me
End Sub

Public Sub DoNext()
    Fname.Caption = undefs_Proc11(gUNMAIN_20)
    If Fname.Caption = "" Then
        gUNMAIN_E = 0
        m44 = 0
        Hide
    End If
    SoundName.Text = undefs_Proc12(Fname.Caption)
    If m44 = 1 Then
        Ok_Click
    End If
End Sub

Private Sub Ok_Click()
    Dim Local88K As String
    Dim Local8C As String
    Local88K = Trim(SoundName)
    Local8C = Trim(SoundPackage)
    gUNMAIN_E = 0
    If Len(Local88K) = 0& Or Len(Local88K) > 31& Or Len(Local8C) = 0& Or Len(Local8C) > 31& Then
        Call MsgBox("Sound name, group, and package must be given, and must be 1-31 characters each", 16&)
    Else
        gUNMAIN_0.BeginSlowTask "Importing sounds"
        gUNMAIN_0.ServerExec "AUDIO IMPORT" & " FILE=" & undefs_Proc31((Fname.Caption)) & " NAME=" & undefs_Proc31(Local88K) & " PACKAGE=" & undefs_Proc31(Local8C) & " GROUP=" & undefs_Proc31((SoundGroup.Text))
        gUNMAIN_0.EndSlowTask
        DoNext
    End If
End Sub

Private Sub OkAll_Click()
    m44 = 1
    Ok_Click
End Sub

