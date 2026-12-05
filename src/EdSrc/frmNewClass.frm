VERSION 5.00
Begin VB.Form frmNewClass 
   Caption         =   "Create a new actor class"
   Icon            =   "frmNewClass.frx":0000
   LinkTopic       =   "Form1"
   ClientHeight    =   2175
   ClientLeft      =   3765
   ClientTop       =   8385
   ClientWidth     =   4590
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.Frame Frame1 
      Caption         =   "Actor Class"
      Height          =   1575
      Left            =   120
      Top             =   120
      Width           =   4335
      TabIndex        =   4
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.TextBox NewPackageName 
         Height          =   285
         Left            =   2040
         Top             =   1080
         Width           =   2175
         TabIndex        =   1
      End
      Begin VB.TextBox NewClassName 
         Height          =   285
         Left            =   2040
         Top             =   720
         Width           =   2175
         TabIndex        =   0
      End
      Begin VB.Label Label3 
         Caption         =   "Package name:"
         Height          =   255
         Left            =   240
         Top             =   1080
         Width           =   1695
         TabIndex        =   8
         Alignment       =   1
      End
      Begin VB.Label ParentClassName 
         Caption         =   "ParentClassName"
         Height          =   255
         Left            =   2040
         Top             =   360
         Width           =   1695
         TabIndex        =   7
      End
      Begin VB.Label Label2 
         Caption         =   "New actor class name:"
         Height          =   255
         Left            =   240
         Top             =   720
         Width           =   1695
         TabIndex        =   6
         Alignment       =   1
      End
      Begin VB.Label Label1 
         Caption         =   "Parent class:"
         Height          =   255
         Left            =   360
         Top             =   360
         Width           =   1575
         TabIndex        =   5
         Alignment       =   1
      End
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      Height          =   375
      Left            =   3600
      Top             =   1800
      Width           =   855
      TabIndex        =   3
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton Ok 
      Caption         =   "C&reate this actor class"
      Height          =   375
      Left            =   120
      Top             =   1800
      Width           =   1815
      TabIndex        =   2
      Default         =   -1  'True
   End
End
Attribute VB_Name = "frmNewClass"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Cancel_Click()
    gUNMAIN_12 = 0
    Unload Me
End Sub

Private Sub Form_Load()
    gUNMAIN_0.MakeFormFit Me
End Sub

Private Sub Ok_Click()
    gUNMAIN_12 = 1
    gUNMAIN_20 = NewClassName.Text
    gUNMAIN_24 = NewPackageName.Text
    Unload Me
End Sub

