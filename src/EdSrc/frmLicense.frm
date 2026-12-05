VERSION 5.00
Begin VB.Form frmLicense 
   Caption         =   "Licensing Notice"
   ForeColor       =   &H80000008&
   Icon            =   "frmLicense.frx":0000
   LinkTopic       =   "Form1"
   HelpContextID   =   105
   ClientHeight    =   4800
   ClientLeft      =   1305
   ClientTop       =   1635
   ClientWidth     =   6930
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
   Begin VB.CommandButton RelNotes 
      Caption         =   "Release Notes"
      Height          =   375
      Left            =   3960
      Top             =   4320
      Width           =   1335
      TabIndex        =   10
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
   Begin VB.CommandButton Agree 
      Caption         =   "I &Agree"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   5400
      Top             =   4320
      Width           =   1095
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
      Appearance      =   0
   End
   Begin VB.CommandButton Cancel 
      Caption         =   "&Cancel"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   2760
      Top             =   4320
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
      Appearance      =   0
   End
   Begin VB.Image Image1 
      Picture         =   "frmLicense.frx":030A
      Height          =   1140
      Left            =   240
      Top             =   240
      Width           =   1530
   End
   Begin VB.Label Label8 
      Caption         =   "Epic MegaGames, Inc."
      Height          =   375
      Left            =   1920
      Top             =   720
      Width           =   3015
      TabIndex        =   9
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   13.5
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.Label Label7 
      Caption         =   "Thanks."
      Height          =   255
      Left            =   240
      Top             =   4440
      Width           =   735
      TabIndex        =   8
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
   Begin VB.Label Label6 
      Caption         =   "3. Upon written request from Epic, destroy all copies of the software and return all materials associated with it."
      Height          =   495
      Left            =   240
      Top             =   3840
      Width           =   6375
      TabIndex        =   7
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
   Begin VB.Label Label5 
      Caption         =   "2. Keep all files, game design plans, business plans, and technology confidential by only discussing it with others who are under a non-disclosure agreement with Epic MegaGames, Inc."
      Height          =   615
      Left            =   240
      Top             =   3120
      Width           =   6255
      TabIndex        =   6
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
      Caption         =   "1. Use it solely in conjunction with development of products or product content for publication by Epic MegaGames, Inc."
      Height          =   495
      Left            =   240
      Top             =   2520
      Width           =   6375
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
   Begin VB.Label Label3 
      Caption         =   "To use this software, you must agree to:"
      Height          =   255
      Left            =   240
      Top             =   2160
      Width           =   3495
      TabIndex        =   4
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
      Caption         =   "This is a confidential development tool and is a trade secret of Epic MegaGames.  All distribution, intended otherwise, is strictly prohibited."
      Height          =   495
      Left            =   240
      Top             =   1680
      Width           =   6495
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
   Begin VB.Label Label1 
      Caption         =   "Confidential Development Software"
      Height          =   375
      Left            =   1920
      Top             =   1080
      Width           =   4695
      TabIndex        =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   13.5
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
   End
End
Attribute VB_Name = "frmLicense"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Cancel_Click()
    End
End Sub

Private Sub Agree_Click()
    Unload Me
End Sub

Private Sub Form_Load()
    gUNMAIN_0.MakeFormFit Me
End Sub

Private Sub RelNotes_Click()
    frmDialogs.RelNotes.ShowHelp
End Sub

