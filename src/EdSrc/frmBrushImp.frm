VERSION 5.00
Begin VB.Form frmBrushImp 
   Caption         =   "Import a brush"
   Icon            =   "frmBrushImp.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   ClientHeight    =   3690
   ClientLeft      =   4395
   ClientTop       =   2940
   ClientWidth     =   4425
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      Height          =   375
      Left            =   3000
      Top             =   3240
      Width           =   1335
      TabIndex        =   9
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton Ok 
      Caption         =   "&Ok"
      Height          =   375
      Left            =   120
      Top             =   3240
      Width           =   1095
      TabIndex        =   8
      Default         =   -1  'True
   End
   Begin VB.PictureBox Picture1 
      Picture         =   "frmBrushImp.frx":030A
      Height          =   480
      Left            =   120
      Top             =   2040
      Width           =   480
      TabIndex        =   6
      AutoSize        =   -1  'True
      BorderStyle     =   0
   End
   Begin VB.Frame Frame2 
      Caption         =   "Cleanup"
      Height          =   855
      Left            =   120
      Top             =   1080
      Width           =   4215
      TabIndex        =   3
      Begin VB.OptionButton Option4 
         Caption         =   "Keep original polygons intact"
         Height          =   255
         Left            =   120
         Top             =   480
         Width           =   3975
         TabIndex        =   5
      End
      Begin VB.OptionButton MergeCoplanars 
         Caption         =   "Merge coplanar polygons"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   3975
         TabIndex        =   4
         Value           =   -1  'True
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Solidity"
      Height          =   855
      Left            =   120
      Top             =   120
      Width           =   4215
      TabIndex        =   0
      Begin VB.OptionButton Option2 
         Caption         =   "Nonsolid (contains gaps or holes)"
         Height          =   255
         Left            =   120
         Top             =   480
         Width           =   3855
         TabIndex        =   2
      End
      Begin VB.OptionButton Solid 
         Caption         =   "Solid mesh (continuous mesh, no gaps or holes)."
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   3855
         TabIndex        =   1
         Value           =   -1  'True
      End
   End
   Begin VB.Label Label1 
      Caption         =   "Warning! UnrealEd is not intended to work with large brushes containing over 500 polygons.  Importing brushes that are too large, or brushes that are not solid, may result in loss of data or incorrect geometry."
      Height          =   975
      Left            =   720
      Top             =   2040
      Width           =   3615
      TabIndex        =   7
   End
End
Attribute VB_Name = "frmBrushImp"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Cancel_Click()
    Me.Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.MakeFormFit Me
End Sub

Private Sub Ok_Click()
    gUNMAIN_0.BeginSlowTask "Importing brush"
    gUNMAIN_0.ServerExec "BRUSH IMPORT FILE=" & undefs_Proc31((frmDialogs.ImportBrush.filename)) & " MERGE=" & undefs_Proc21(MergeCoplanars.Value) & " FLAGS=" & IIf(Solid.Value, 0, 8&)
    gUNMAIN_0.EndSlowTask
    Me.Hide
End Sub

