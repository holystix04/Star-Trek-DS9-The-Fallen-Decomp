VERSION 5.00
Begin VB.Form frmScriptFind 
   Caption         =   "Find Text"
   Icon            =   "frmScriptFind.frx":0000
   LinkTopic       =   "Form2"
   ClientHeight    =   2085
   ClientLeft      =   1980
   ClientTop       =   6585
   ClientWidth     =   5505
   PaletteMode     =   1
   Begin VB.Frame Frame3 
      Caption         =   "Goto line"
      Height          =   555
      Left            =   2460
      Top             =   1500
      Width           =   1695
      TabIndex        =   15
      Begin VB.TextBox LineNum 
         Height          =   285
         Left            =   60
         Top             =   180
         Width           =   1095
         Text            =   "Text1"
         TabIndex        =   17
      End
      Begin VB.CommandButton Go 
         Caption         =   "&Go"
         Height          =   255
         Left            =   1200
         Top             =   180
         Width           =   435
         TabIndex        =   16
      End
   End
   Begin VB.CommandButton DoReplace 
      Caption         =   "&Replace"
      Height          =   315
      Left            =   4260
      Top             =   540
      Width           =   1155
      TabIndex        =   5
   End
   Begin VB.Frame Frame2 
      Caption         =   "Options"
      Height          =   615
      Left            =   2460
      Top             =   840
      Width           =   1695
      TabIndex        =   14
      Begin VB.CheckBox CaseSensitive 
         Caption         =   "Match Ca&se"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   1515
         TabIndex        =   11
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Search"
      Height          =   1215
      Left            =   60
      Top             =   840
      Width           =   2295
      TabIndex        =   12
      Begin VB.OptionButton SearchAll 
         Caption         =   "&All Scripts"
         Height          =   255
         Left            =   120
         Top             =   780
         Width           =   2115
         Enabled         =   0   'False
         TabIndex        =   10
      End
      Begin VB.OptionButton SearchParents 
         Caption         =   "Current + &Parent Scripts"
         Height          =   195
         Left            =   120
         Top             =   540
         Width           =   2115
         Enabled         =   0   'False
         TabIndex        =   9
      End
      Begin VB.OptionButton SearchCurrent 
         Caption         =   "&Current Script"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   1815
         TabIndex        =   8
         Value           =   -1  'True
      End
   End
   Begin VB.CommandButton DoCancel 
      Caption         =   "&Cancel"
      Height          =   315
      Left            =   4260
      Top             =   1740
      Width           =   1155
      TabIndex        =   7
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton DoReplaceAll 
      Caption         =   "Replace &All"
      Height          =   315
      Left            =   4260
      Top             =   900
      Width           =   1155
      TabIndex        =   6
   End
   Begin VB.CommandButton DoFind 
      Caption         =   "Find &Next"
      Height          =   315
      Left            =   4260
      Top             =   120
      Width           =   1155
      TabIndex        =   4
      Default         =   -1  'True
   End
   Begin VB.TextBox ReplaceText 
      Height          =   315
      Left            =   1320
      Top             =   480
      Width           =   2835
      TabIndex        =   3
   End
   Begin VB.TextBox FindText 
      Height          =   315
      Left            =   1320
      Top             =   120
      Width           =   2835
      TabIndex        =   1
   End
   Begin VB.Label ScriptName 
      Caption         =   "ScriptName"
      Height          =   255
      Left            =   4260
      Top             =   1380
      Width           =   1215
      Visible         =   0   'False
      TabIndex        =   13
   End
   Begin VB.Label Label2 
      Caption         =   "Replace &With:"
      Height          =   255
      Left            =   120
      Top             =   540
      Width           =   1035
      TabIndex        =   2
      Alignment       =   1
   End
   Begin VB.Label Label1 
      Caption         =   "&Find Text:"
      Height          =   255
      Left            =   60
      Top             =   180
      Width           =   1095
      TabIndex        =   0
      Alignment       =   1
   End
End
Attribute VB_Name = "frmScriptFind"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub DoCancel_Click()
    Hide
End Sub

Private Sub DoFind_Click()
    gUNMAIN_14 = 1
    Hide
End Sub

Private Sub DoReplace_Click()
    gUNMAIN_14 = 2
    Hide
End Sub

Private Sub DoReplaceAll_Click()
    gUNMAIN_14 = 3
    Hide
End Sub

Private Sub FindText_GotFocus()
    FindText.SelStart = 0&
    FindText.SelLength = Len(FindText.Text)
End Sub

Private Sub Go_Click()
    gUNMAIN_14 = 4
    Hide
End Sub

Private Sub ReplaceText_GotFocus()
    ReplaceText.SelStart = 0&
    ReplaceText.SelLength = Len(ReplaceText.Text)
End Sub

Private Sub Form_Activate()
    gUNMAIN_0.MakeFormFit Me
    FindText.SelStart = 0&
    FindText.SelLength = Len(frmScriptFind.FindText.Text)
    FindText.SetFocus
    gUNMAIN_12 = 0
End Sub

