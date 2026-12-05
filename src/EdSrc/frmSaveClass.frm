VERSION 5.00
Begin VB.Form frmSaveClass 
   Caption         =   "Save Actor Classes"
   Icon            =   "frmSaveClass.frx":0000
   LinkTopic       =   "Form1"
   ClientHeight    =   990
   ClientLeft      =   2820
   ClientTop       =   10140
   ClientWidth     =   5220
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.Frame Frame2 
      Caption         =   "Package to save"
      Height          =   915
      Left            =   120
      Top             =   60
      Width           =   3975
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
      Begin VB.ComboBox Combo1 
         Style           =   2
         Height          =   315
         Left            =   180
         Top             =   420
         Width           =   3675
         TabIndex        =   4
      End
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      Height          =   375
      Left            =   4200
      Top             =   600
      Width           =   975
      TabIndex        =   1
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton Save 
      Caption         =   "&Save"
      Height          =   375
      Left            =   4200
      Top             =   180
      Width           =   975
      TabIndex        =   0
      Default         =   -1  'True
   End
   Begin VB.Label ClassName 
      Caption         =   "ClassName (invisible)"
      Height          =   735
      Left            =   4200
      Top             =   1020
      Width           =   975
      Visible         =   0   'False
      TabIndex        =   2
   End
End
Attribute VB_Name = "frmSaveClass"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Cancel_Click()
    gUNMAIN_E = 1
    Unload Me
End Sub

Private Sub Form_Load()
    Dim Local88K As String
    Dim Local8C As String
    gUNMAIN_0.MakeFormFit Me
    Local88K = gUNMAIN_0.ServerGetProp("OBJ", "PACKAGES CLASS=Class")
    Do While Local88K <> ""
        Local8C = undefs_Proc33(Local88K)
        Combo1.AddItem Local8C
    Loop
    Combo1.ListIndex = 0
End Sub

Private Sub Save_Click()
    gUNMAIN_20 = Combo1.Text
    gUNMAIN_12 = 1
    gUNMAIN_E = 0
    Unload Me
End Sub

