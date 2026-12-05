VERSION 5.00
Begin VB.Form frmImportMap 
   Caption         =   "Import a map"
   BorderStyle     =   3
   Icon            =   "frmImportMap.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ClientHeight    =   1530
   ClientLeft      =   2340
   ClientTop       =   5205
   ClientWidth     =   2925
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.Frame Frame1 
      Caption         =   "Import Map Options"
      Height          =   975
      Left            =   120
      Top             =   120
      Width           =   2775
      TabIndex        =   2
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.OptionButton ImpExisting 
         Caption         =   "Add contents to existing map"
         Height          =   255
         Left            =   120
         Top             =   600
         Width           =   2415
         TabIndex        =   4
      End
      Begin VB.OptionButton ImpNew 
         Caption         =   "Import a new map"
         Height          =   255
         Left            =   120
         Top             =   360
         Width           =   1695
         TabIndex        =   3
         Value           =   -1  'True
      End
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      Height          =   375
      Left            =   1920
      Top             =   1140
      Width           =   975
      TabIndex        =   1
      Cancel          =   -1  'True
   End
   Begin VB.CommandButton Import 
      Caption         =   "&Import"
      Height          =   375
      Left            =   120
      Top             =   1140
      Width           =   975
      TabIndex        =   0
      Default         =   -1  'True
   End
End
Attribute VB_Name = "frmImportMap"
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
    If gUNMAIN_18 Then
        ImpExisting.Value = -1
    Else
        ImpNew.Value = -1
    End If
End Sub

Private Sub Import_Click()
    If Not gUNMAIN_18 Then
        gUNMAIN_0.MapFname = ""
        frmMain.Caption = gUNMAIN_0.EditorAppName & " - Newly-imported map"
    End If
    gUNMAIN_12 = -1
    gUNMAIN_18 = ImpExisting.Value
    Unload Me
End Sub

