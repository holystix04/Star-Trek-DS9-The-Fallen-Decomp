VERSION 5.00
Begin VB.Form frmNewTex 
   Caption         =   "Create a new texture"
   BorderStyle     =   3
   Icon            =   "frmNewTex.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ClientHeight    =   3105
   ClientLeft      =   4680
   ClientTop       =   9120
   ClientWidth     =   4245
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.Frame Frame2 
      Caption         =   "Size"
      Height          =   675
      Left            =   60
      Top             =   1980
      Width           =   4095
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
      Begin VB.ComboBox VSize 
         Style           =   2
         Height          =   315
         Left            =   2820
         Top             =   240
         Width           =   1035
         TabIndex        =   4
      End
      Begin VB.ComboBox USize 
         Style           =   2
         Height          =   315
         Left            =   900
         Top             =   240
         Width           =   1035
         TabIndex        =   11
      End
      Begin VB.Label Label4 
         Caption         =   "V-Size:"
         Height          =   195
         Left            =   2040
         Top             =   300
         Width           =   675
         TabIndex        =   12
         Alignment       =   1
      End
      Begin VB.Label Label2 
         Caption         =   "U-Size:"
         Height          =   195
         Left            =   120
         Top             =   300
         Width           =   675
         TabIndex        =   10
         Alignment       =   1
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Texture"
      Height          =   1875
      Left            =   60
      Top             =   60
      Width           =   4095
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
      Begin VB.TextBox TexGroup 
         Height          =   315
         Left            =   1020
         Top             =   1080
         Width           =   2775
         Text            =   "Text1"
         TabIndex        =   14
      End
      Begin VB.ComboBox TexClass 
         Style           =   2
         Height          =   315
         Left            =   1020
         Top             =   1440
         Width           =   2775
         TabIndex        =   2
      End
      Begin VB.TextBox TexSet 
         Height          =   315
         Left            =   1020
         Top             =   720
         Width           =   2775
         Text            =   "Text1"
         TabIndex        =   1
      End
      Begin VB.TextBox TexName 
         Height          =   315
         Left            =   1020
         Top             =   360
         Width           =   2775
         Text            =   "Text1"
         TabIndex        =   0
      End
      Begin VB.Label Label6 
         Caption         =   "Group:"
         Height          =   255
         Left            =   120
         Top             =   1140
         Width           =   855
         TabIndex        =   15
         Alignment       =   1
      End
      Begin VB.Label Label5 
         Caption         =   "Class:"
         Height          =   255
         Left            =   180
         Top             =   1500
         Width           =   795
         TabIndex        =   13
         Alignment       =   1
      End
      Begin VB.Label Label3 
         Caption         =   "Package:"
         Height          =   255
         Left            =   120
         Top             =   780
         Width           =   855
         TabIndex        =   9
         Alignment       =   1
      End
      Begin VB.Label Label1 
         Caption         =   "Name:"
         Height          =   255
         Left            =   120
         Top             =   420
         Width           =   855
         TabIndex        =   8
         Alignment       =   1
      End
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      Height          =   375
      Left            =   3300
      Top             =   2700
      Width           =   855
      TabIndex        =   6
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton Ok 
      Caption         =   "C&reate this texture"
      Height          =   375
      Left            =   60
      Top             =   2700
      Width           =   1815
      TabIndex        =   5
      Default         =   -1  'True
   End
End
Attribute VB_Name = "frmNewTex"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer

Private Sub Cancel_Click()
    gUNMAIN_12 = 0
    Hide
End Sub

Private Sub Form_Activate()
    Dim Local88K As String
    Dim Local8C As String
    gUNMAIN_12 = 0
    m34 = m34 + 1
    TexName.Text = "MyTex" & Trim(Str(m34))
    TexSet.Text = frmTexBrowser.TexSet.Text
    If TexSet.Text = "(All)" Then
        TexSet.Text = "MyTextures"
    End If
    TexGroup.Text = frmTexBrowser.TexGroup.Text
    If TexGroup.Text = "(All)" Then
        TexGroup.Text = "None"
    End If
    TexClass.Clear
    Local88K = gUNMAIN_0.ServerGetProp("Class", "GetChildren Class=Texture Concrete=1")
    Local8C = undefs_Proc32(Local88K)
    Do While Local8C <> ""
        TexClass.AddItem Local8C
        If UCase(Local8C) = "FIRETEXTURE" Then
            TexClass.ListIndex = TexClass.ListCount - 1
        End If
        Local8C = undefs_Proc32(Local88K)
    Loop
    If TexClass.ListIndex < 0 Then
        TexClass.ListIndex = 0
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "NewClass", 0
    USize.AddItem "1"
    USize.AddItem "2"
    USize.AddItem "4"
    USize.AddItem "8"
    USize.AddItem "16"
    USize.AddItem "32"
    USize.AddItem "64"
    USize.AddItem "128"
    USize.AddItem "256"
    USize.ListIndex = 8
    VSize.AddItem "1"
    VSize.AddItem "2"
    VSize.AddItem "4"
    VSize.AddItem "8"
    VSize.AddItem "16"
    VSize.AddItem "32"
    VSize.AddItem "64"
    VSize.AddItem "128"
    VSize.AddItem "256"
    VSize.ListIndex = 8
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Ok_Click()
    gUNMAIN_0.ServerExec "TEXTURE NEW" & " NAME=" & undefs_Proc31((TexName.Text)) & " CLASS=" & TexClass.Text & " GROUP=" & TexGroup.Text & " USIZE=" & USize.Text & " VSIZE=" & VSize.Text & " PACKAGE=" & undefs_Proc31((TexSet.Text))
    gUNMAIN_12 = 1
    Hide
End Sub

