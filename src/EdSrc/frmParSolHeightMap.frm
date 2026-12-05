VERSION 5.00
Begin VB.Form frmParSolHeightMap 
   Caption         =   "Build Landscape"
   BackColor       =   &H80000005&
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmParSolHeightMap.frx":0000
   LinkTopic       =   "Form6"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   5535
   ClientLeft      =   1365
   ClientTop       =   4035
   ClientWidth     =   11565
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   1
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   Appearance      =   0
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton Command10 
      Caption         =   "&Import..."
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   3600
      Top             =   4680
      Width           =   975
      TabIndex        =   20
      Appearance      =   0
   End
   Begin VB.CheckBox Check3 
      Caption         =   "Invert terrain"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   720
      Top             =   3840
      Width           =   1695
      TabIndex        =   21
      Appearance      =   0
   End
   Begin VB.HScrollBar HScroll3 
      Height          =   255
      Left            =   960
      Top             =   4800
      Width           =   1455
      TabIndex        =   22
   End
   Begin VB.CheckBox Check4 
      Caption         =   "Use picture's dimensions"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   720
      Top             =   4080
      Width           =   2535
      TabIndex        =   23
      Value           =   1
      Appearance      =   0
   End
   Begin VB.HScrollBar HScroll1 
      Height          =   255
      Left            =   7560
      Top             =   3120
      Width           =   1335
      TabIndex        =   53
   End
   Begin VB.HScrollBar HScroll2 
      Height          =   255
      Left            =   7560
      Top             =   3840
      Width           =   1335
      TabIndex        =   52
   End
   Begin VB.CommandButton Command9 
      Caption         =   "&Apply Terrain"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   9960
      Top             =   4800
      Width           =   1335
      TabIndex        =   51
      Appearance      =   0
   End
   Begin VB.CheckBox Check1 
      Caption         =   "Add to existing terrain"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   7320
      Top             =   4680
      Width           =   2175
      TabIndex        =   50
      Appearance      =   0
   End
   Begin VB.CheckBox Check2 
      Caption         =   "Affect only editing range"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   7320
      Top             =   4920
      Width           =   2415
      TabIndex        =   49
      Appearance      =   0
   End
   Begin VB.CommandButton Command11 
      Caption         =   "<-"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   9840
      Top             =   3120
      Width           =   255
      TabIndex        =   48
      Appearance      =   0
   End
   Begin VB.CommandButton Command12 
      Caption         =   "->"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   10800
      Top             =   3120
      Width           =   255
      TabIndex        =   47
      Appearance      =   0
   End
   Begin VB.TextBox Text7 
      BackColor       =   &H00C0C0C0&
      Height          =   285
      Left            =   10200
      Top             =   3120
      Width           =   495
      Text            =   "4"
      TabIndex        =   46
      Appearance      =   0
   End
   Begin VB.CommandButton Command1 
      Caption         =   "Smooth"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   7440
      Top             =   2160
      Width           =   855
      TabIndex        =   15
      Appearance      =   0
   End
   Begin VB.CommandButton Command3 
      Caption         =   "Sharpen"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   8400
      Top             =   2160
      Width           =   855
      TabIndex        =   16
      Appearance      =   0
   End
   Begin VB.OptionButton Option1 
      Caption         =   "Entire Brush"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   9600
      Top             =   720
      Width           =   1335
      TabIndex        =   45
      Appearance      =   0
   End
   Begin VB.OptionButton Option2 
      Caption         =   "Editing range only"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   9000
      Top             =   1080
      Width           =   1935
      TabIndex        =   44
      Appearance      =   0
   End
   Begin VB.TextBox Text6 
      BackColor       =   &H00C0C0C0&
      Height          =   285
      Left            =   8520
      Top             =   600
      Width           =   495
      Text            =   "4"
      TabIndex        =   43
      Appearance      =   0
   End
   Begin VB.CommandButton Command6 
      Caption         =   "->"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   9000
      Top             =   600
      Width           =   255
      TabIndex        =   42
      Appearance      =   0
   End
   Begin VB.CommandButton Command7 
      Caption         =   "<-"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   8280
      Top             =   600
      Width           =   255
      TabIndex        =   41
      Appearance      =   0
   End
   Begin VB.CommandButton Command8 
      Caption         =   "Noise"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   9360
      Top             =   2160
      Width           =   855
      TabIndex        =   40
      Appearance      =   0
   End
   Begin VB.OptionButton Option3 
      Caption         =   "Linear"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   5280
      Top             =   1560
      Width           =   1455
      TabIndex        =   37
      Appearance      =   0
   End
   Begin VB.OptionButton Option4 
      Caption         =   "Quadratic"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   5280
      Top             =   1320
      Width           =   1455
      TabIndex        =   36
      Value           =   -1  'True
      Appearance      =   0
   End
   Begin VB.TextBox Text5 
      BackColor       =   &H00C0C0C0&
      Height          =   285
      Left            =   5760
      Top             =   480
      Width           =   495
      Text            =   "4"
      TabIndex        =   35
      Appearance      =   0
   End
   Begin VB.CommandButton Command4 
      Caption         =   "->"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   6360
      Top             =   480
      Width           =   255
      TabIndex        =   34
      Appearance      =   0
   End
   Begin VB.CommandButton Command5 
      Caption         =   "<-"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   5400
      Top             =   480
      Width           =   255
      TabIndex        =   33
      Appearance      =   0
   End
   Begin VB.OptionButton Option5 
      Caption         =   "Rough (no falloff)"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   5280
      Top             =   1800
      Width           =   2055
      TabIndex        =   32
      Appearance      =   0
   End
   Begin VB.OptionButton Option6 
      Caption         =   "Blumpy"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   5280
      Top             =   2040
      Width           =   975
      TabIndex        =   31
      Appearance      =   0
   End
   Begin VB.CheckBox Check6 
      Caption         =   "Special"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   3360
      Top             =   1200
      Width           =   975
      TabIndex        =   14
      Appearance      =   0
   End
   Begin VB.CheckBox Check5 
      Caption         =   "Brush"
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   3360
      Top             =   960
      Width           =   735
      TabIndex        =   28
      Appearance      =   0
   End
   Begin VB.TextBox Text4 
      BackColor       =   &H00808080&
      ForeColor       =   &H00FFFF00&
      Height          =   285
      Left            =   1320
      Top             =   480
      Width           =   735
      Text            =   "500"
      TabIndex        =   12
      Appearance      =   0
   End
   Begin VB.TextBox Text3 
      BackColor       =   &H00808080&
      ForeColor       =   &H00FFFF00&
      Height          =   285
      Left            =   1320
      Top             =   840
      Width           =   975
      Text            =   "Scape"
      TabIndex        =   3
      Appearance      =   0
   End
   Begin VB.TextBox Text2 
      BackColor       =   &H00808080&
      ForeColor       =   &H00FFFF00&
      Height          =   285
      Left            =   1320
      Top             =   120
      Width           =   735
      Text            =   "50"
      TabIndex        =   0
      Appearance      =   0
   End
   Begin VB.TextBox Text1 
      BackColor       =   &H00808080&
      ForeColor       =   &H00FFFF00&
      Height          =   285
      Left            =   3360
      Top             =   120
      Width           =   735
      Text            =   "20"
      TabIndex        =   1
      Appearance      =   0
   End
   Begin VB.TextBox Height 
      BackColor       =   &H00808080&
      ForeColor       =   &H00FFFF00&
      Height          =   285
      Left            =   3360
      Top             =   480
      Width           =   735
      Text            =   "20"
      TabIndex        =   2
      Appearance      =   0
   End
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   120
      Top             =   1800
      Width           =   975
      TabIndex        =   4
      Default         =   -1  'True
      Appearance      =   0
   End
   Begin VB.CommandButton Command2 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   3480
      Top             =   1800
      Width           =   975
      TabIndex        =   6
      Appearance      =   0
   End
   Begin VB.Label Label16 
      Caption         =   "You can import a terrain map from a PCX file.  The file must have 256 shades of gray and a linear palette."
      BackColor       =   &H00808080&
      ForeColor       =   &H80000008&
      Height          =   615
      Left            =   720
      Top             =   2760
      Width           =   3615
      TabIndex        =   24
      Appearance      =   0
   End
   Begin VB.Label Label17 
      Caption         =   "Import Options"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   600
      Top             =   3480
      Width           =   1695
      TabIndex        =   25
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label18 
      Caption         =   "Import Scale"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   600
      Top             =   4440
      Width           =   1575
      TabIndex        =   26
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label12 
      Caption         =   "Fractal base level"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7320
      Top             =   3480
      Width           =   2535
      TabIndex        =   29
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label13 
      Caption         =   "Terrain: Mostly water"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   9000
      Top             =   3840
      Width           =   2175
      TabIndex        =   30
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label14 
      Caption         =   "Magnitude"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7320
      Top             =   2760
      Width           =   2535
      TabIndex        =   57
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label15 
      Caption         =   "Options"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7320
      Top             =   4320
      Width           =   1455
      TabIndex        =   56
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label20 
      Caption         =   "50%"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   9000
      Top             =   3120
      Width           =   855
      TabIndex        =   55
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label21 
      Caption         =   "Scale"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   9840
      Top             =   2760
      Width           =   735
      TabIndex        =   54
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label9 
      Caption         =   "Apply Filter"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7800
      Top             =   1800
      Width           =   2535
      TabIndex        =   17
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label10 
      Caption         =   "Filter Magnitude"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7920
      Top             =   120
      Width           =   2535
      TabIndex        =   18
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label11 
      Caption         =   "Area to filter"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   7680
      Top             =   1440
      Width           =   2535
      TabIndex        =   19
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label6 
      Caption         =   "Radius of editing range"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   4680
      Top             =   120
      Width           =   3015
      TabIndex        =   39
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label8 
      Caption         =   "Editing range falloff"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   375
      Left            =   4680
      Top             =   960
      Width           =   2415
      TabIndex        =   38
      BackStyle       =   0
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   12
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.Label Label19 
      Caption         =   "Type"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   2760
      Top             =   960
      Width           =   495
      TabIndex        =   27
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label5 
      Caption         =   "X Cells"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   2640
      Top             =   120
      Width           =   615
      TabIndex        =   13
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Trigger 
      Caption         =   "Trigger"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   1800
      Top             =   1920
      Width           =   615
      Visible         =   0   'False
      TabIndex        =   11
      Appearance      =   0
   End
   Begin VB.Label Label4 
      Caption         =   "Item Name is Cell"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   0
      Top             =   1200
      Width           =   1815
      TabIndex        =   10
      Alignment       =   2
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label3 
      Caption         =   "Group Name"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   120
      Top             =   840
      Width           =   1095
      TabIndex        =   9
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label2 
      Caption         =   "Heigh Span"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   120
      Top             =   480
      Width           =   1095
      TabIndex        =   8
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label1 
      Caption         =   "Y Cells"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   2640
      Top             =   480
      Width           =   615
      TabIndex        =   7
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
   Begin VB.Label Label7 
      Caption         =   "Side Length"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   120
      Top             =   120
      Width           =   1095
      TabIndex        =   5
      Alignment       =   1
      BackStyle       =   0
      Appearance      =   0
   End
End
Attribute VB_Name = "frmParSolHeightMap"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    ' (empty)
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, (frmMain.hwnd), 0
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

