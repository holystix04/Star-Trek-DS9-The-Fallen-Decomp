VERSION 5.00
Begin VB.Form frmTexImport 
   Caption         =   "Import Texture"
   ForeColor       =   &H80000008&
   BorderStyle     =   3
   Icon            =   "frmTexImport.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   HelpContextID   =   125
   ClientHeight    =   3375
   ClientLeft      =   2295
   ClientTop       =   3015
   ClientWidth     =   4920
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   1
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton OkAll 
      Caption         =   "Ok to &All"
      Height          =   375
      Left            =   1320
      Top             =   2940
      Width           =   1215
      TabIndex        =   2
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.Frame Frame2 
      Caption         =   "Properties"
      Height          =   975
      Left            =   60
      Top             =   1860
      Width           =   4755
      TabIndex        =   13
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.CheckBox Blur 
         Caption         =   "Blur the texture"
         Height          =   195
         Left            =   2520
         Top             =   600
         Width           =   1875
         TabIndex        =   15
         Tag             =   "2"
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.CheckBox BumpMap 
         Caption         =   "Import as bump map"
         Height          =   195
         Left            =   2520
         Top             =   360
         Width           =   1875
         TabIndex        =   14
         Tag             =   "2"
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.CheckBox DoMips 
         Caption         =   "Generate Mipmaps"
         Height          =   195
         Left            =   240
         Top             =   600
         Width           =   1875
         TabIndex        =   6
         Value           =   1
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.CheckBox DoMasked 
         Caption         =   "Masked"
         Height          =   195
         Left            =   240
         Top             =   360
         Width           =   1875
         TabIndex        =   5
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Texture"
      Height          =   1695
      Left            =   60
      Top             =   120
      Width           =   4755
      TabIndex        =   8
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.TextBox TexGroup 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   1320
         Top             =   900
         Width           =   2295
         Text            =   "TexGroup"
         TabIndex        =   16
         MaxLength       =   15
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.TextBox TexName 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   1320
         Top             =   540
         Width           =   2295
         Text            =   "TexName"
         TabIndex        =   7
         MaxLength       =   15
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.TextBox TexSet 
         BackColor       =   &H00FFFFFF&
         Height          =   285
         Left            =   1320
         Top             =   1260
         Width           =   2295
         Text            =   "TexFamily"
         TabIndex        =   0
         MaxLength       =   15
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label2 
         Caption         =   "Group:"
         Height          =   255
         Left            =   180
         Top             =   900
         Width           =   975
         TabIndex        =   17
         Alignment       =   1
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label1 
         Caption         =   "File:"
         Height          =   255
         Left            =   120
         Top             =   300
         Width           =   975
         TabIndex        =   12
         Alignment       =   1
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Fname 
         Caption         =   "Fname"
         Height          =   255
         Left            =   1320
         Top             =   300
         Width           =   3315
         TabIndex        =   11
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label3 
         Caption         =   "Name:"
         Height          =   255
         Left            =   60
         Top             =   600
         Width           =   1095
         TabIndex        =   10
         Alignment       =   1
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label4 
         Caption         =   "Package:"
         Height          =   255
         Left            =   180
         Top             =   1260
         Width           =   975
         TabIndex        =   9
         Alignment       =   1
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Skip"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   2640
      Top             =   2940
      Width           =   1095
      TabIndex        =   3
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.CommandButton OK 
      Caption         =   "&Ok"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   120
      Top             =   2940
      Width           =   1095
      TabIndex        =   1
      Default         =   -1  'True
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   3780
      Top             =   2940
      Width           =   1095
      TabIndex        =   4
      Cancel          =   -1  'True
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
End
Attribute VB_Name = "frmTexImport"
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

Public Sub DoNext()
    Fname.Caption = undefs_Proc11(gUNMAIN_20)
    If Fname.Caption = "" Then
        gUNMAIN_E = 0
        m44 = 0
        Hide
    End If
    TexName.Text = undefs_Proc12(Fname.Caption)
    If TexName.Text = "(All)" Then
        TexName.Text = "Untitled"
    End If
    If m44 = 1 Then
        Ok_Click
    End If
End Sub

Private Sub Form_Activate()
    TexSet.SelStart = 0&
    TexSet.SelLength = Len(TexSet.Text)
    TexSet.SetFocus
    DoNext
End Sub

Private Sub Form_Load()
    m44 = 0
    gUNMAIN_0.MakeFormFit Me
End Sub

Private Sub Ok_Click()
    Dim Local88L As String
    Dim Local8C As String
    Dim Local90J As String
    Dim Local94 As Long
    Local88L = Fname.Caption
    Local8C = Trim(frmTexImport.TexName)
    Local90J = Trim(frmTexImport.TexSet)
    gUNMAIN_E = 0
    If Len(Local8C) = 0& Or Len(Local8C) > 15& Or Len(Local90J) = 0& Or Len(Local90J) > 15& Then
        Call MsgBox("Texture name and Set name must be given, and must be 1-31 characters each", 16&)
    Else
        Local94 = 0&
        If BumpMap.Value Then
            Local94 = Local94 + 2&
        End If
        If Blur.Value Then
            Local94 = Local94 + 4&
        End If
        gUNMAIN_0.BeginSlowTask "Importing Texture"
        gUNMAIN_0.ServerExec "TEXTURE IMPORT FILE=" & undefs_Proc31(Local88L) & " NAME=" & undefs_Proc31(Local8C) & " PACKAGE=" & undefs_Proc31(Local90J) & " GROUP=" & undefs_Proc31((TexGroup.Text)) & " MIPS=" & undefs_Proc21(DoMips.Value) & " FLAGS=" & Trim(Str(IIf(DoMasked.Value, 2&, 0))) & " TEXFLAGS=" & Trim(Str(Local94))
        gUNMAIN_0.EndSlowTask
        DoNext
    End If
End Sub

Private Sub OkAll_Click()
    m44 = 1
    Ok_Click
End Sub

