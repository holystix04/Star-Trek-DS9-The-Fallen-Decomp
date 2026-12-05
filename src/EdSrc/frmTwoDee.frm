VERSION 5.00
Begin VB.Form frmTwoDee 
   Caption         =   "2D Editor"
   BackColor       =   &H00000000&
   ForeColor       =   &H80000008&
   ScaleHeight     =   5439.357
   ScaleMode       =   0  'User
   ScaleWidth      =   7752.72
   Icon            =   "frmTwoDee.frx":0000
   LinkTopic       =   "Form4"
   Visible         =   0   'False
   HelpContextID   =   127
   ClientHeight    =   5445
   ClientLeft      =   2310
   ClientTop       =   2655
   ClientWidth     =   7755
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
   PaletteMode     =   1
   Begin VB.CommandButton Command2 
      Caption         =   "Stats"
      BackColor       =   &H80000005&
      Height          =   372
      Left            =   8760
      Top             =   7320
      Width           =   972
      Visible         =   0   'False
      TabIndex        =   0
      Appearance      =   0
   End
   Begin VB.CommandButton Command1 
      Caption         =   "Outer"
      BackColor       =   &H80000005&
      Height          =   372
      Left            =   8760
      Top             =   6840
      Width           =   972
      Visible         =   0   'False
      TabIndex        =   5
      Appearance      =   0
   End
   Begin VB.Image Image1 
      Height          =   2052
      Left            =   2880
      Top             =   1920
      Width           =   2532
      Enabled         =   0   'False
      Visible         =   0   'False
      Appearance      =   0
   End
   Begin VB.Line GridLn 
      Index           =   9999
      BorderColor     =   &H00C00000&
      X1              =   960.7175
      Y1              =   2399.511
      X2              =   2160.365
      Y2              =   2399.511
      Visible         =   0   'False
      DrawMode        =   15
   End
   Begin VB.Line Origin1 
      BorderColor     =   &H0000FF00&
      X1              =   2760.188
      Y1              =   2054.868
      X2              =   2760.188
      Y2              =   2254.661
   End
   Begin VB.Line Origin2 
      BorderColor     =   &H0000FF00&
      X1              =   2655.219
      Y1              =   2159.759
      X2              =   2855.16
      Y2              =   2159.759
   End
   Begin VB.Shape VertexMarker 
      BackColor       =   &H0000FFFF&
      BorderColor     =   &H0000FFFF&
      Height          =   100
      Left            =   1320
      Top             =   1440
      Width           =   100
      Visible         =   0   'False
      Shape           =   3
   End
   Begin VB.Line Ln 
      Index           =   9999
      BorderColor     =   &H00FF8080&
      X1              =   1319.612
      Y1              =   1439.507
      X2              =   3000.118
      Y2              =   1439.507
      Visible         =   0   'False
   End
   Begin VB.Label SSExists 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1560
      Top             =   7200
      Width           =   252
      Visible         =   0   'False
      TabIndex        =   41
      Appearance      =   0
   End
   Begin VB.Label txtVertexY 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8760
      Top             =   8160
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   35
      Appearance      =   0
   End
   Begin VB.Label txtOriginY 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8760
      Top             =   7800
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   40
      Appearance      =   0
   End
   Begin VB.Label txtVertexX 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8160
      Top             =   8160
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   39
      Appearance      =   0
   End
   Begin VB.Label Label19 
      Caption         =   "Vertex"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   6480
      Top             =   8160
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   38
      Appearance      =   0
   End
   Begin VB.Label txtOriginX 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8160
      Top             =   7800
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   37
      Appearance      =   0
   End
   Begin VB.Label Label1 
      Caption         =   "Origin"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   6480
      Top             =   7800
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   36
      Appearance      =   0
   End
   Begin VB.Label STs3 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8160
      Top             =   7440
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   1
      Appearance      =   0
   End
   Begin VB.Label STs2 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8160
      Top             =   7200
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   2
      Appearance      =   0
   End
   Begin VB.Label STs1 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   8160
      Top             =   6960
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   3
      Appearance      =   0
   End
   Begin VB.Label Label18 
      Caption         =   "Side 3    :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   6480
      Top             =   7440
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   4
      Appearance      =   0
   End
   Begin VB.Label Label17 
      Caption         =   "Side 2    :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   6480
      Top             =   7200
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   34
      Appearance      =   0
   End
   Begin VB.Label Label16 
      Caption         =   "Side 1    :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   6480
      Top             =   6960
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   33
      Appearance      =   0
   End
   Begin VB.Label STv3 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   5880
      Top             =   8160
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   32
      Appearance      =   0
   End
   Begin VB.Label Label15 
      Caption         =   "Vertex 3 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   4320
      Top             =   8160
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   31
      Appearance      =   0
   End
   Begin VB.Label STv2 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   5880
      Top             =   7920
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   30
      Appearance      =   0
   End
   Begin VB.Label Label14 
      Caption         =   "Vertex 2 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   4320
      Top             =   7920
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   29
      Appearance      =   0
   End
   Begin VB.Label STv1 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   5880
      Top             =   7680
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   28
      Appearance      =   0
   End
   Begin VB.Label Label13 
      Caption         =   "Vertex 1 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   4320
      Top             =   7680
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   27
      Appearance      =   0
   End
   Begin VB.Label SCurTri 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   372
      Left            =   5880
      Top             =   7320
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   26
      Appearance      =   0
   End
   Begin VB.Label Label12 
      Caption         =   "Current Triangle"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   372
      Left            =   4320
      Top             =   7320
      Width           =   1572
      Visible         =   0   'False
      TabIndex        =   25
      Appearance      =   0
   End
   Begin VB.Label SShare2 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1200
      Top             =   8160
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   24
      Appearance      =   0
   End
   Begin VB.Label Label11 
      Caption         =   "Share 2 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   0
      Top             =   8160
      Width           =   1212
      Visible         =   0   'False
      TabIndex        =   23
      Appearance      =   0
   End
   Begin VB.Label SShare1 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1200
      Top             =   7920
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   22
      Appearance      =   0
   End
   Begin VB.Label Label10 
      Caption         =   "Share 1 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   0
      Top             =   7920
      Width           =   1212
      Visible         =   0   'False
      TabIndex        =   21
      Appearance      =   0
   End
   Begin VB.Label Ssv2 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1200
      Top             =   7680
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   20
      Appearance      =   0
   End
   Begin VB.Label Label9 
      Caption         =   "Vertex 2 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   0
      Top             =   7680
      Width           =   1212
      Visible         =   0   'False
      TabIndex        =   19
      Appearance      =   0
   End
   Begin VB.Label Ssv1 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1200
      Top             =   7440
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   18
      Appearance      =   0
   End
   Begin VB.Label Label8 
      Caption         =   "Vertex 1 :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   0
      Top             =   7440
      Width           =   1212
      Visible         =   0   'False
      TabIndex        =   17
      Appearance      =   0
   End
   Begin VB.Label SCurSide 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1200
      Top             =   7200
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   16
      Appearance      =   0
   End
   Begin VB.Label Label7 
      Caption         =   "Current Side"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   0
      Top             =   7200
      Width           =   1212
      Visible         =   0   'False
      TabIndex        =   15
      Appearance      =   0
   End
   Begin VB.Label SNumVert 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   3720
      Top             =   8160
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   14
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label Label6 
      Caption         =   "Number of Verticies :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1920
      Top             =   8160
      Width           =   1812
      Visible         =   0   'False
      TabIndex        =   13
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label SNumSides 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   3720
      Top             =   7920
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   12
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label Label5 
      Caption         =   "Number of Sides :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1920
      Top             =   7920
      Width           =   1812
      Visible         =   0   'False
      TabIndex        =   11
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label SNumTri 
      Caption         =   "- -"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   3720
      Top             =   7680
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   10
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label Label4 
      Caption         =   "Number of Triangles :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1920
      Top             =   7680
      Width           =   1812
      Visible         =   0   'False
      TabIndex        =   9
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label SNumMesh 
      Caption         =   "- - "
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   3720
      Top             =   7440
      Width           =   492
      Visible         =   0   'False
      TabIndex        =   8
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label Label3 
      Caption         =   "Number Of Meshes :"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1920
      Top             =   7440
      Width           =   1812
      Visible         =   0   'False
      TabIndex        =   7
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Label Label2 
      Caption         =   "Statistics"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   372
      Left            =   1920
      Top             =   7080
      Width           =   2292
      Visible         =   0   'False
      TabIndex        =   6
      BorderStyle     =   1
      Appearance      =   0
   End
   Begin VB.Line Line1 
      BorderColor     =   &H00C0C0C0&
      X1              =   5759.306
      Y1              =   7440.281
      X2              =   10559.89
      Y2              =   7440.281
      Visible         =   0   'False
      BorderStyle     =   0
   End
   Begin VB.Image Grid1 
      Picture         =   "frmTwoDee.frx":0004
      Height          =   7200
      Left            =   0
      Top             =   0
      Width           =   9600
      Enabled         =   0   'False
      Appearance      =   0
   End
   Begin VB.Menu File2D 
      Caption         =   "&File"
      Begin VB.Menu New2D 
         Caption         =   "&New 2D Shape"
      End
      Begin VB.Menu Open2D 
         Caption         =   "&Open"
      End
      Begin VB.Menu Save2D 
         Caption         =   "&Save"
      End
      Begin VB.Menu SaveAs2D 
         Caption         =   "Save &As..."
      End
      Begin VB.Menu fgoi 
         Caption         =   "-"
      End
      Begin VB.Menu DebugShape 
         Caption         =   "&Debug"
      End
   End
   Begin VB.Menu Shape2D 
      Caption         =   "&Shape"
      Begin VB.Menu NewAdd 
         Caption         =   "New &Additive"
      End
      Begin VB.Menu MoveShape 
         Caption         =   "&Move"
         Enabled         =   0   'False
      End
      Begin VB.Menu Rotate 
         Caption         =   "Rotate 90'"
      End
      Begin VB.Menu Scale 
         Caption         =   "Scale"
         Begin VB.Menu ShapeIn2x 
            Caption         =   "In 2X"
         End
         Begin VB.Menu ShapeOut2x 
            Caption         =   "Out 2X"
         End
      End
      Begin VB.Menu Trans 
         Caption         =   "&Translate"
         Begin VB.Menu FlipH 
            Caption         =   "Flip Horizontal"
            Enabled         =   0   'False
         End
         Begin VB.Menu FlipV 
            Caption         =   "Flip Vertical"
            Enabled         =   0   'False
         End
      End
      Begin VB.Menu Delete 
         Caption         =   "&Delete"
      End
   End
   Begin VB.Menu Vertex2D 
      Caption         =   "&Vertex"
      Begin VB.Menu VertIns 
         Caption         =   "&Insert"
         Shortcut        =   ^I
      End
      Begin VB.Menu VertDel 
         Caption         =   "&Delete"
         Shortcut        =   ^D
      End
      Begin VB.Menu LimitAngles 
         Caption         =   "Limit Angles"
      End
   End
   Begin VB.Menu Grid2D 
      Caption         =   "&Grid"
      Begin VB.Menu ShowGrid 
         Caption         =   "Grid Visible"
         Checked         =   -1  'True
      End
      Begin VB.Menu GridSnap 
         Caption         =   "&Snap to grid"
         Checked         =   -1  'True
         Shortcut        =   ^S
      End
   End
   Begin VB.Menu Loft2D 
      Caption         =   "&Loft"
      Begin VB.Menu Sheet2D 
         Caption         =   "Build &Sheet"
      End
      Begin VB.Menu Revolve2D 
         Caption         =   "&Revolve"
      End
      Begin VB.Menu Extrude2D 
         Caption         =   "&Extrude"
      End
      Begin VB.Menu ExtrudePoint 
         Caption         =   "Extrude to &Point"
      End
      Begin VB.Menu ExtrudeBevel 
         Caption         =   "&Bevel"
      End
      Begin VB.Menu ExtrudeMarker 
         Caption         =   "Extrude along Marker Path"
         Enabled         =   0   'False
      End
   End
   Begin VB.Menu Zoom2D 
      Caption         =   "&Zoom"
      Begin VB.Menu ZoomIn2X 
         Caption         =   "&In 2X"
         Shortcut        =   ^Z
      End
      Begin VB.Menu ZoomOut2X 
         Caption         =   "&Out 2X"
         Shortcut        =   ^O
      End
   End
   Begin VB.Menu Image 
      Caption         =   "&Image"
      Begin VB.Menu LoadImage 
         Caption         =   "&Load Image"
      End
      Begin VB.Menu HideImage 
         Caption         =   "&Hide Image"
      End
   End
   Begin VB.Menu Help 
      Caption         =   "&Help"
      Begin VB.Menu Help2D 
         Caption         =   "2D Editor &Help"
      End
   End
   Begin VB.Menu mnuUndo 
      Caption         =   "&Undo"
   End
End
Attribute VB_Name = "frmTwoDee"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Type Rec1
    Unknown As Long
End Type

Private Type Rec12
    Unknown As Long
End Type

Private Type Rec15
    Unknown As Long
End Type

Private Type Rec16
    Unknown As Long
End Type

Dim Unused34 As Long
Dim m38 As Variant
Dim m48 As Integer
Dim Unused4A As Integer
Dim m4C As String

Private Sub frmTwoDee_Proc0(Arg1 As Integer)
    Dim Local86 As Integer
    Local86 = gTWODEE_0 * 16
    gTWODEE_0 = gTWODEE_0 + 1
    gTWODEE_4(gTWODEE_0).F0 = 3
    gTWODEE_4(gTWODEE_0).F4 = 1
    gTWODEE_4(gTWODEE_0).F6 = Arg1
    gTWODEE_4(gTWODEE_0).F8(3&).F4 = 0 + Local86
    gTWODEE_4(gTWODEE_0).F8(3&).F8 = -64 + Local86
    gTWODEE_4(gTWODEE_0).F8(2&).F4 = -64 + Local86
    gTWODEE_4(gTWODEE_0).F8(2&).F8 = 64 + Local86
    gTWODEE_4(gTWODEE_0).F8(1&).F4 = 64 + Local86
    gTWODEE_4(gTWODEE_0).F8(1&).F8 = 64 + Local86
    gTWODEE_4(gTWODEE_0).F8(1&).FC = 2
    gTWODEE_4(gTWODEE_0).F8(2&).FC = 2
    gTWODEE_4(gTWODEE_0).F8(3&).FC = 2
    gTWODEE_4(gTWODEE_0).F8(1&).F0 = -1
    gTWODEE_4(gTWODEE_0).F8(2&).F0 = -1
    gTWODEE_4(gTWODEE_0).F8(3&).F0 = -1
    gTWODEE_4(gTWODEE_0).F1D3A(1&).F2(1&) = 1
    gTWODEE_4(gTWODEE_0).F1D3A(1&).F2(2&) = 2
    gTWODEE_4(gTWODEE_0).F1D3A(1&).F2(3&) = 3
    gTWODEE_4(gTWODEE_0).F1D3A(1&).FA(1&) = 1
    gTWODEE_4(gTWODEE_0).F1D3A(1&).FA(2&) = 2
    gTWODEE_4(gTWODEE_0).F1D3A(1&).FA(3&) = 3
    gTWODEE_4(gTWODEE_0).F1D3A(1&).F0 = -1
    gTWODEE_4(gTWODEE_0).F2 = gTWODEE_4(gTWODEE_0).F2 + 1
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(1&) = 1
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(2&) = 2
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F0 = -1
    gTWODEE_4(gTWODEE_0).F2 = gTWODEE_4(gTWODEE_0).F2 + 1
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(1&) = 2
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(2&) = 3
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F0 = -1
    gTWODEE_4(gTWODEE_0).F2 = gTWODEE_4(gTWODEE_0).F2 + 1
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(1&) = 3
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F2(2&) = 1
    gTWODEE_4(gTWODEE_0).F17B4(gTWODEE_4(gTWODEE_0).F2).F0 = -1
    gTWODEE_4(gTWODEE_0).F8(1&).F10(1&) = 1
    gTWODEE_4(gTWODEE_0).F8(1&).F10(2&) = 3
    gTWODEE_4(gTWODEE_0).F8(2&).F10(1&) = 1
    gTWODEE_4(gTWODEE_0).F8(2&).F10(2&) = 2
    gTWODEE_4(gTWODEE_0).F8(3&).F10(1&) = 2
    gTWODEE_4(gTWODEE_0).F8(3&).F10(2&) = 3
    gTWODEE_4(gTWODEE_0).F8(1&).FE = 1
    gTWODEE_4(gTWODEE_0).F8(2&).FE = 1
    gTWODEE_4(gTWODEE_0).F8(3&).FE = 1
    gTWODEE_4(gTWODEE_0).F17B4(1&).F8(1&) = 1
    gTWODEE_4(gTWODEE_0).F17B4(1&).F8(2&) = 0
    gTWODEE_4(gTWODEE_0).F17B4(2&).F8(1&) = 1
    gTWODEE_4(gTWODEE_0).F17B4(2&).F8(2&) = 0
    gTWODEE_4(gTWODEE_0).F17B4(3&).F8(1&) = 1
    gTWODEE_4(gTWODEE_0).F17B4(3&).F8(2&) = 0
End Sub

Private Function frmTwoDee_Proc1(Arg1 As Double) As Double
    frmTwoDee_Proc1 = Atn(-Arg1 / Sqr(1 - Arg1 * Arg1)) + 3.14159265358979 * 0.5
End Function

Private Function frmTwoDee_Proc2(Arg1 As Integer, Arg2 As Integer) As Integer
    Dim Local90 As Double
    Dim Local98 As Double
    Dim LocalA0 As Double
    Dim UnusedA4 As Long
    Dim UnusedA8 As Long
    Dim LocalB0 As Double
    Dim LocalB8 As Double
    Dim LocalC0 As Double
    Dim LocalC8 As Double
    LocalC8 = Sqr((gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(2&)).F4 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(1&)).F4) ^ 2 + (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(2&)).F8 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(1&)).F8) ^ 2)
    LocalA0 = LocalC8
    LocalC8 = Sqr((gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(3&)).F4 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(2&)).F4) ^ 2 + (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(3&)).F8 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(2&)).F8) ^ 2)
    Local90 = LocalC8
    LocalC8 = Sqr((gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(1&)).F4 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(3&)).F4) ^ 2 + (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(1&)).F8 - gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F1D3A(Arg2).F2(3&)).F8) ^ 2)
    Local98 = LocalC8
    LocalB0 = (Local98 ^ 2 + LocalA0 ^ 2 - Local90 ^ 2) / (2 * Local98 * LocalA0)
    LocalB8 = (Local90 ^ 2 + LocalA0 ^ 2 - Local98 ^ 2) / (2 * Local90 * LocalA0)
    LocalC0 = (Local90 ^ 2 + Local98 ^ 2 - LocalA0 ^ 2) / (2 * Local90 * Local98)
    If LocalB0 > 0.98 Or LocalB0 < -0.98 Or (LocalB8 > 0.98 Or LocalB8 < -0.98) Or (LocalC0 > 0.98 Or LocalC0 < -0.98) Then
        frmTwoDee_Proc2 = -1
    Else
        frmTwoDee_Proc2 = 1
    End If
End Function

Private Sub frmTwoDee_Proc3()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    For Local86 = 0 To 4000
        If gTWODEE_34(Local86) Then
            Unload Ln(Local86)
            gTWODEE_34(Local86) = 0
        End If
    Next Local86
    For Local86 = 1 To gTWODEE_0
        gTWODEE_4(Local86).F6 = 0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            gTWODEE_4(Local86).F8(Local88).F4 = 0
            gTWODEE_4(Local86).F8(Local88).F8 = 0
            gTWODEE_4(Local86).F8(Local88).FE = 0
            For Local8A = 1 To gTWODEE_4(Local86).F8(Local88).FC
                gTWODEE_4(Local86).F8(Local88).F10(Local8A) = 0
            Next Local8A
            gTWODEE_4(Local86).F8(Local88).FC = 0
        Next Local88
        gTWODEE_4(Local86).F0 = 0
        For Local88 = 1 To gTWODEE_4(Local86).F2
            gTWODEE_4(Local86).F17B4(Local88).F2(1&) = 0
            gTWODEE_4(Local86).F17B4(Local88).F2(2&) = 0
            gTWODEE_4(Local86).F17B4(Local88).F8(1&) = 0
            gTWODEE_4(Local86).F17B4(Local88).F8(2&) = 0
        Next Local88
        gTWODEE_4(Local86).F2 = 0
        For Local88 = 1 To gTWODEE_4(Local86).F4
            gTWODEE_4(Local86).F1D3A(Local88).F0 = 0
            For Local8A = 1 To 3
                gTWODEE_4(Local86).F1D3A(Local88).F2(Local8A) = 0
                gTWODEE_4(Local86).F1D3A(Local88).FA(Local8A) = 0
            Next Local8A
        Next Local88
        gTWODEE_4(Local86).F4 = 0
    Next Local86
    gTWODEE_0 = 0
    gTWODEE_72 = 0
    gTWODEE_74 = 0
End Sub

Private Sub Command1_Click()
    frmTwoDee_Proc53 gTWODEE_4E
End Sub

Private Sub Command2_Click()
    frmTwoDee_Proc51
End Sub

Private Sub DebugShape_Click()
    DebugShape.Checked = Not DebugShape.Checked
    If DebugShape.Checked Then
        frmTwoDee_Proc48
    Else
        frmTwoDee_Proc27
    End If
End Sub

Private Sub Delete_Click()
    frmTwoDee_Proc8 (gTWODEE_4E)
    gTWODEE_4E = 1
    gTWODEE_50 = 1
    gTWODEE_52 = 1
    frmTwoDee_Proc11
End Sub

Private Sub frmTwoDee_Proc8(Arg1 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    For Local88 = 1 To gTWODEE_4(Arg1).F2
        Local8A = Arg1 - 1 + (Local88 - 1) * 100
        If gTWODEE_34(Local8A) Then
            Unload Ln(Local8A)
            gTWODEE_34(Local8A) = 0
        End If
    Next Local88
    For Local86 = Arg1 To gTWODEE_0 - 1
        gTWODEE_4(Local86) = gTWODEE_4(Local86 + 1)
    Next Local86
    For Local88 = 1 To gTWODEE_4(gTWODEE_0).F2
        Local8A = gTWODEE_0 - 1 + (Local88 - 1) * 100
        If gTWODEE_34(Local8A) Then
            Unload Ln(Local8A)
            gTWODEE_34(Local8A) = 0
        End If
    Next Local88
    gTWODEE_4(gTWODEE_0).F2 = 0
    gTWODEE_4(gTWODEE_0).F0 = 0
    gTWODEE_4(gTWODEE_0).F4 = 0
    gTWODEE_0 = gTWODEE_0 - 1
    frmTwoDee_Proc11
    If gTWODEE_0 = 0 Then
        frmTwoDee_Proc0 -1
    End If
End Sub

Private Sub frmTwoDee_Proc9(Arg1 As Integer)
    Dim Local94F As Variant
    Dim LocalA4O As Variant
    Dim LocalB4G As Variant
    Dim LocalB6 As Integer
    Dim LocalB8 As Integer
    gTWODEE_4(gTWODEE_4E).F17B4(Arg1).F0 = 0
    For Local94F = 1 To gTWODEE_4(gTWODEE_4E).F0
        LocalB8 = 0
        For LocalA4O = 1 To gTWODEE_4(gTWODEE_4E).F8(Local94F).FC
            If LocalB8 Or gTWODEE_4(gTWODEE_4E).F8(Local94F).F10(LocalA4O) = Arg1 Then
                LocalB8 = -1
                gTWODEE_4(gTWODEE_4E).F8(Local94F).F10(LocalA4O) = gTWODEE_4(gTWODEE_4E).F8(Local94F).F10(LocalA4O + 1)
                If LocalA4O = gTWODEE_4(gTWODEE_4E).F8(Local94F).FC Then
                    gTWODEE_4(gTWODEE_4E).F8(Local94F).F10(gTWODEE_4(gTWODEE_4E).F8(Local94F).FC) = 0
                    gTWODEE_4(gTWODEE_4E).F8(Local94F).FE = 1
                    gTWODEE_4(gTWODEE_4E).F8(Local94F).FC = gTWODEE_4(gTWODEE_4E).F8(Local94F).FC - 1
                End If
            End If
        Next LocalA4O
    Next Local94F
    gTWODEE_4(gTWODEE_4E).F17B4(Arg1).F0 = 0
    LocalB6 = gTWODEE_4E - 1 + (Arg1 - 1) * 100
    If gTWODEE_34(LocalB6) Then
        Unload Ln(LocalB6)
        gTWODEE_34(LocalB6) = 0
    End If
End Sub

Private Sub frmTwoDee_Proc10(Arg1 As Integer)
    Dim Local86 As Integer
    For Local86 = 1 To gTWODEE_4(gTWODEE_4E).F8(Arg1).FC
        gTWODEE_4(gTWODEE_4E).F8(Arg1).F10(Local86) = 0
    Next Local86
    gTWODEE_4(gTWODEE_4E).F8(Arg1).FC = 0
    gTWODEE_4(gTWODEE_4E).F8(Arg1).FE = 0
    gTWODEE_4(gTWODEE_4E).F8(Arg1).F0 = 0
    gTWODEE_4(gTWODEE_4E).F8(Arg1).F4 = 0
    gTWODEE_4(gTWODEE_4E).F8(Arg1).F8 = 0
End Sub

Private Sub frmTwoDee_Proc11()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F4
            If gTWODEE_4(Local86).F1D3A(Local88).F0 = -1 Then
                For Local8A = 1 To 3
                    Local8C = gTWODEE_4(Local86).F1D3A(Local88).FA(Local8A)
                    DrawSide Local86, Local8C, 1
                Next Local8A
            End If
        Next Local88
    Next Local86
    If gTWODEE_4E <> 0 And gTWODEE_50 <> 0 Then
        VertexMarker.Left = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4 - 4 * gTWODEE_78
        VertexMarker.Top = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8 - 4 * gTWODEE_78
        VertexMarker.Visible = -1
    Else
        VertexMarker.Visible = 0
    End If
    ReOrderLayers
    Me.Grid1.Left = -Me.Grid1.Width / 2
    Me.Grid1.Top = -Me.Grid1.Height / 2
    Me.Image1.Left = -Me.Image1.Width / 2
    Me.Image1.Top = -Me.Image1.Height / 2
End Sub

Private Sub frmTwoDee_Proc12()
    Grid1.Visible = -1
    ReOrderLayers
End Sub

Public Sub DrawSide(MeshNum As Integer, SideNum As Integer, Thick As Integer)
    Dim Local86 As Integer
    Local86 = MeshNum - 1 + (SideNum - 1) * 100
    If Not gTWODEE_34(Local86) Then
        Load Ln(Local86)
        gTWODEE_34(Local86) = -1
    End If
    Ln(Local86).X1 = gTWODEE_4(MeshNum).F8(gTWODEE_4(MeshNum).F17B4(SideNum).F2(1&)).F4
    Ln(Local86).Y1 = gTWODEE_4(MeshNum).F8(gTWODEE_4(MeshNum).F17B4(SideNum).F2(1&)).F8
    Ln(Local86).X2 = gTWODEE_4(MeshNum).F8(gTWODEE_4(MeshNum).F17B4(SideNum).F2(2&)).F4
    Ln(Local86).Y2 = gTWODEE_4(MeshNum).F8(gTWODEE_4(MeshNum).F17B4(SideNum).F2(2&)).F8
    Ln(Local86).Visible = -1
    Ln(Local86).BorderWidth = Thick
    If gTWODEE_4(MeshNum).F6 = -1 Then
        Ln(Local86).BorderColor = 16744576
    Else
        Ln(Local86).BorderColor = 255&
    End If
End Sub

Private Sub frmTwoDee_Proc14(Arg1 As Integer, Arg2 As Integer)
    DrawSide Arg1, gTWODEE_4(Arg1).F1D3A(Arg2).FA(1&), 1
    DrawSide Arg1, gTWODEE_4(Arg1).F1D3A(Arg2).FA(2&), 1
    DrawSide Arg1, gTWODEE_4(Arg1).F1D3A(Arg2).FA(3&), 1
    If gTWODEE_4E <> 0 And gTWODEE_50 <> 0 Then
        VertexMarker.Left = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4 - 4 * gTWODEE_78
        VertexMarker.Top = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8 - 4 * gTWODEE_78
        VertexMarker.Visible = -1
    Else
        VertexMarker.Visible = 0
    End If
End Sub

Private Sub Extrude2D_Click()
    frmExtrude.Show
End Sub

Private Sub ExtrudeBevel_Click()
    frmBevel.Show
End Sub

Private Sub ExtrudePoint_Click()
    frmExPoint.Show
End Sub

Private Sub FlipH_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Unused8A As Integer
    Dim Local8C As Integer
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            If gTWODEE_4(Local86).F8(Local88).F0 Then
                gTWODEE_4(Local86).F8(Local88).F8 = -gTWODEE_4(Local86).F8(Local88).F8
            End If
        Next Local88
    Next Local86
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F4
            If gTWODEE_4(Local86).F1D3A(Local88).F0 Then
                Local8C = gTWODEE_4(Local86).F1D3A(Local88).F2(2&)
                gTWODEE_4(Local86).F1D3A(Local88).F2(2&) = gTWODEE_4(Local86).F1D3A(Local88).F2(3&)
                gTWODEE_4(Local86).F1D3A(Local88).F2(3&) = Local8C
            End If
        Next Local88
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub FlipV_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Unused8C As Long
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            If gTWODEE_4(Local86).F8(Local88).F0 Then
                gTWODEE_4(Local86).F8(Local88).F4 = -gTWODEE_4(Local86).F8(Local88).F4
            End If
        Next Local88
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub Form_Load()
    Dim Local86 As Integer
    gUNMAIN_0.SetOnTop Me, "2DEditor", 0
    For Local86 = 0 To 3999
        gTWODEE_34(Local86) = 0
    Next Local86
    gTWODEE_78 = 1
    gTWODEE_7E = -1
    frmTwoDee_Proc3
    frmTwoDee_Proc0 -1
    frmTwoDee_Proc44
    frmTwoDee_Proc11
    Me.Grid1.Left = 0 - Me.Grid1.Width / 2
    Me.Grid1.Top = 0 - Me.Grid1.Height / 2
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    frmTwoDee_Proc42 X, Y, 0
    If gTWODEE_4E <> 0 Then
        gTWODEE_7C = 1
    Else
        If Abs(X - gTWODEE_72) + Abs(Y - gTWODEE_74) < 16 Then
            gTWODEE_7C = 2
        Else
            gTWODEE_7C = 0
        End If
    End If
    frmTwoDee_Proc61
End Sub

Private Sub Form_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    Dim Local98B As Variant
    Dim LocalA8K As Variant
    Dim LocalB8C As Variant
    Dim LocalC8K As Variant
    Dim LocalCA As Integer
    Dim LocalCC As Integer
    Dim LocalCE As Integer
    Dim LocalD0 As Integer
    If gTWODEE_7E Then
        LocalCA = 16 * Int(X / 16)
        LocalCC = 16 * Int(Y / 16)
    Else
        LocalCA = X
        LocalCC = Y
    End If
    If gTWODEE_7C = 1 Then
        MousePointer = 2
        For Local86 = 1 To gTWODEE_4(gTWODEE_4E).F4
            For Local98B = 1 To 3
                If gTWODEE_4(gTWODEE_4E).F1D3A(Local86).F2(Local98B) = gTWODEE_50 Then
                    If gTWODEE_4E <> 0 And gTWODEE_50 <> 0 Then
                        LocalCE = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4
                        LocalD0 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8
                        gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4 = LocalCA
                        gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8 = LocalCC
                        If gTWODEE_80 Then
                            If frmTwoDee_Proc2(gTWODEE_4E, Local86) = -1 Then
                                LocalCA = LocalCE
                                LocalCC = LocalD0
                                gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4 = LocalCA
                                gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8 = LocalCC
                                X = LocalCA
                                Y = LocalCC
                                gTWODEE_7C = 0
                            End If
                        End If
                        For LocalA8K = 1 To gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).FC
                            If gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F10(LocalA8K) = gTWODEE_52 Then
                                DrawSide gTWODEE_4E, gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F10(LocalA8K), 2
                            Else
                                DrawSide gTWODEE_4E, gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F10(LocalA8K), 1
                            End If
                        Next LocalA8K
                        VertexMarker.Left = LocalCA - 4 * gTWODEE_78
                        VertexMarker.Top = LocalCC - 4 * gTWODEE_78
                    End If
                End If
            Next Local98B
        Next Local86
    Else
        If gTWODEE_7C = 2 Then
            frmTwoDee_Proc43 LocalCA, LocalCC
        Else
            frmTwoDee_Proc42 X, Y, -1
        End If
    End If
    txtOriginX.Caption = gTWODEE_72
    txtOriginY.Caption = gTWODEE_74
    txtVertexX.Caption = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4
    txtVertexY.Caption = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If gTWODEE_7C = 2 Then
        frmTwoDee_Proc44
        frmTwoDee_Proc11
    End If
    gTWODEE_7C = 0
End Sub

Private Sub Form_Resize()
    If Not m48 Then
        m48 = -1
        If WindowState = 1 Then
            Show
            SetFocus
        Else
            frmTwoDee_Proc44
            frmTwoDee_Proc11
        End If
        m48 = 0
    End If
End Sub

Private Sub Form_Unload(Cancel As Integer)
    frmTwoDee_Proc3
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub GridSnap_Click()
    GridSnap.Checked = Not GridSnap.Checked
    gTWODEE_7E = GridSnap.Checked
End Sub

Private Sub frmTwoDee_Proc27()
    Label1.Visible = 0
    Label2.Visible = 0
    Label3.Visible = 0
    Label4.Visible = 0
    Label5.Visible = 0
    Label6.Visible = 0
    Label7.Visible = 0
    Label8.Visible = 0
    Label9.Visible = 0
    Label10.Visible = 0
    Label11.Visible = 0
    Label12.Visible = 0
    Label13.Visible = 0
    Label14.Visible = 0
    Label15.Visible = 0
    Label16.Visible = 0
    Label17.Visible = 0
    Label18.Visible = 0
    Label19.Visible = 0
    SCurSide.Visible = 0
    SCurTri.Visible = 0
    SNumMesh.Visible = 0
    SNumTri.Visible = 0
    SNumSides.Visible = 0
    SNumVert.Visible = 0
    SSExists.Visible = 0
    SShare1.Visible = 0
    SShare2.Visible = 0
    Ssv1.Visible = 0
    Ssv2.Visible = 0
    STs1.Visible = 0
    STs2.Visible = 0
    STs3.Visible = 0
    STv1.Visible = 0
    STv2.Visible = 0
    STv3.Visible = 0
    txtOriginX.Visible = 0
    txtOriginY.Visible = 0
    txtVertexX.Visible = 0
    txtVertexY.Visible = 0
    Command1.Visible = 0
    Command2.Visible = 0
End Sub

Private Sub frmTwoDee_Proc28()
    Grid1.Visible = 0
End Sub

Private Sub Help2D_Click()
    Call UNMAIN_Proc2(127)
End Sub

Private Sub HideImage_Click()
    HideImage.Checked = Not HideImage.Checked
    If HideImage.Checked = -1 Then
        Me.Image1.Visible = 0
    Else
        Me.Image1.Visible = -1
    End If
End Sub

Private Sub LimitAngles_Click()
    LimitAngles.Checked = Not LimitAngles.Checked
    gTWODEE_80 = LimitAngles.Checked
End Sub

Private Sub LoadImage_Click()
    Dim Local88 As String
    On Error GoTo L168
    gUNMAIN_0.ServerDisable
    frmDialogs.TwoDeeTexture.filename = ""
    frmDialogs.TwoDeeTexture.ShowOpen
    On Error GoTo L174
    If frmDialogs.TwoDeeTexture.filename <> "" Then
        Me.Image1.Picture = LoadPicture(frmDialogs.TwoDeeTexture.filename)
        If Me.HideImage.Checked = 0 Then
            Me.Image1.Visible = -1
        End If
        Me.Image1.Left = -Me.Image1.Width / 2
        Me.Image1.Top = -Me.Image1.Height / 2
        ReOrderLayers
    End If
L168:
    gUNMAIN_0.ServerEnable
    Exit Sub
L174:
    On Error GoTo 0
    Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
End Sub

Private Sub mnuUndo_Click()
    Dim Local86 As Integer
    gTWODEE_4(gTWODEE_4E) = gTWODEE_1C(gTWODEE_4C)
    For Local86 = 0 To 4000
        If gTWODEE_34(Local86) Then
            Unload Ln(Local86)
            gTWODEE_34(Local86) = 0
        End If
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub New2D_Click()
    m4C = ""
    frmDialogs.TwoDeeSave.filename = ""
    Caption = "2D Shape Editor"
    frmTwoDee_Proc3
    frmTwoDee_Proc43 0, 0
    frmTwoDee_Proc0 -1
    frmTwoDee_Proc11
End Sub

Private Sub NewAdd_Click()
    frmTwoDee_Proc0 -1
    frmTwoDee_Proc11
End Sub

Private Sub frmTwoDee_Proc36()
    frmTwoDee_Proc0 0
    frmTwoDee_Proc11
End Sub

Private Sub Open2D_Click()
    Dim Local94G As Variant
    Dim Local98D As String
    Dim LocalA8J As Variant
    Dim LocalB8B As Variant
    Dim LocalBA As Integer
    Dim LocalC0B As String
    On Error GoTo L721
    gUNMAIN_0.ServerDisable
    frmDialogs.TwoDeeOpen.filename = ""
    frmDialogs.TwoDeeOpen.ShowOpen
    gUNMAIN_0.ServerEnable
    On Error GoTo L6E6
    If frmDialogs.TwoDeeOpen.filename <> "" Then
        Local94G = FreeFile()
        Open frmDialogs.TwoDeeOpen.filename For Input As #Local94G
        frmTwoDee_Proc3
        gTWODEE_0 = 1
LC7:
        If EOF(Local94G) Then
        Else
            Input #Local94G, Local98D
            If UCase(Left(Local98D, 3&)) = "ADD" Then
                gTWODEE_4(gTWODEE_0).F6 = -1
                Local98D = Mid(Local98D, 4&)
            Else
                If UCase(Left(Local98D, 8&)) = "SUBTRACT" Then
                    gTWODEE_4(gTWODEE_0).F6 = 0
                    Local98D = Mid(Local98D, 9&)
                Else
                    If UCase(Left(Local98D, 6&)) = "ORIGIN" Then
                        Input #Local94G, gTWODEE_72, gTWODEE_74
                        GoTo LC7
                    Else
                        GoTo LC7
                    End If
                End If
            End If
            Input #Local94G, Local98D
            LocalBA = Val(Local98D)
            If LocalBA = 0 Then
                Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
                GoTo L6CD
            End If
            gTWODEE_4(gTWODEE_0).F0 = LocalBA
            For LocalA8J = 1 To LocalBA
                Input #Local94G, gTWODEE_4(gTWODEE_0).F8(LocalA8J).F0
                Input #Local94G, gTWODEE_4(gTWODEE_0).F8(LocalA8J).F4, gTWODEE_4(gTWODEE_0).F8(LocalA8J).F8
                Input #Local94G, gTWODEE_4(gTWODEE_0).F8(LocalA8J).FE
                Input #Local94G, gTWODEE_4(gTWODEE_0).F8(LocalA8J).FC
                For LocalB8B = 1 To gTWODEE_4(gTWODEE_0).F8(LocalA8J).FC
                    Input #Local94G, gTWODEE_4(gTWODEE_0).F8(LocalA8J).F10(LocalB8B)
                Next LocalB8B
            Next LocalA8J
            Input #Local94G, Local98D
            LocalBA = Val(Local98D)
            If LocalBA = 0 Then
                Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
                GoTo L6CD
            End If
            gTWODEE_4(gTWODEE_0).F2 = LocalBA
            For LocalA8J = 1 To LocalBA
                Input #Local94G, gTWODEE_4(gTWODEE_0).F17B4(LocalA8J).F0
                Input #Local94G, gTWODEE_4(gTWODEE_0).F17B4(LocalA8J).F2(1&), gTWODEE_4(gTWODEE_0).F17B4(LocalA8J).F2(2&)
                Input #Local94G, gTWODEE_4(gTWODEE_0).F17B4(LocalA8J).F8(1&), gTWODEE_4(gTWODEE_0).F17B4(LocalA8J).F8(2&)
            Next LocalA8J
            Input #Local94G, Local98D
            LocalBA = Val(Local98D)
            If LocalBA = 0 Then
                Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
                GoTo L6CD
            End If
            gTWODEE_4(gTWODEE_0).F4 = LocalBA
            For LocalA8J = 1 To LocalBA
                Input #Local94G, gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).F0
                Input #Local94G, gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).F2(1&), gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).F2(2&), gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).F2(3&)
                Input #Local94G, gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).FA(1&), gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).FA(2&), gTWODEE_4(gTWODEE_0).F1D3A(LocalA8J).FA(3&)
            Next LocalA8J
            gTWODEE_0 = gTWODEE_0 + 1
            GoTo LC7
        End If
        gTWODEE_0 = gTWODEE_0 - 1
        Close #Local94G
    End If
    On Error GoTo 0
    frmTwoDee_Proc43 gTWODEE_72, gTWODEE_74
    frmTwoDee_Proc44
    frmTwoDee_Proc11
    m4C = frmDialogs.TwoDeeOpen.filename
    Caption = "2D Shape Editor" & " - " & m4C
    Exit Sub
L6CD:
    On Error GoTo 0
    Close #Local94G
    frmTwoDee_Proc3
    frmTwoDee_Proc0 -1
    Exit Sub
L6E6:
    On Error GoTo 0
    Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
    frmTwoDee_Proc3
    frmTwoDee_Proc0 -1
L721:
End Sub

Private Sub Revolve2D_Click()
    frmRevolve.Show
End Sub

Private Sub Rotate_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Unused8A As Integer
    Dim Local8C As Integer
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            If gTWODEE_4(Local86).F8(Local88).F0 Then
                Local8C = gTWODEE_4(Local86).F8(Local88).F4
                gTWODEE_4(Local86).F8(Local88).F4 = gTWODEE_4(Local86).F8(Local88).F8
                gTWODEE_4(Local86).F8(Local88).F8 = -Local8C
            End If
        Next Local88
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub Save2D_Click()
    Dim Local94G As Variant
    Dim LocalA4N As Variant
    Dim LocalB4F As Variant
    Dim LocalB6 As Integer
    If m4C = "" Then
        On Error GoTo L716
        gUNMAIN_0.ServerDisable
        frmDialogs.TwoDeeSave.Flags = 2&
        frmDialogs.TwoDeeSave.ShowSave
        m4C = frmDialogs.TwoDeeSave.filename
        gUNMAIN_0.ServerEnable
    End If
    On Error GoTo L6EC
    If m4C <> "" Then
        On Error GoTo L6EC
        Local94G = FreeFile()
        Open m4C For Output As #Local94G
        Print #Local94G, "ORIGIN"
        Print #Local94G, "   " & gTWODEE_72 & "," & gTWODEE_74
        Print #Local94G,
        For LocalA4N = 1 To gTWODEE_0
            If gTWODEE_4(LocalA4N).F6 Then
                Print #Local94G, "ADD "
            Else
                Print #Local94G, "SUBTRACT "
            End If
            Print #Local94G, "   " & gTWODEE_4(LocalA4N).F0
            For LocalB4F = 1 To gTWODEE_4(LocalA4N).F0
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F8(LocalB4F).F0
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F8(LocalB4F).F4 & "," & gTWODEE_4(LocalA4N).F8(LocalB4F).F8
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F8(LocalB4F).FE
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F8(LocalB4F).FC
                For LocalB6 = 1 To gTWODEE_4(LocalA4N).F8(LocalB4F).FC
                    Print #Local94G, "      " & gTWODEE_4(LocalA4N).F8(LocalB4F).F10(LocalB6)
                Next LocalB6
            Next LocalB4F
            Print #Local94G, "   " & gTWODEE_4(LocalA4N).F2
            For LocalB4F = 1 To gTWODEE_4(LocalA4N).F2
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F17B4(LocalB4F).F0
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F17B4(LocalB4F).F2(1&) & "," & gTWODEE_4(LocalA4N).F17B4(LocalB4F).F2(2&)
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F17B4(LocalB4F).F8(1&) & "," & gTWODEE_4(LocalA4N).F17B4(LocalB4F).F8(2&)
            Next LocalB4F
            Print #Local94G, "   " & gTWODEE_4(LocalA4N).F4
            For LocalB4F = 1 To gTWODEE_4(LocalA4N).F4
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).F0
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).F2(1&) & "," & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).F2(2&) & "," & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).F2(3&)
                Print #Local94G, "      " & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).FA(1&) & "," & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).FA(2&) & "," & gTWODEE_4(LocalA4N).F1D3A(LocalB4F).FA(3&)
            Next LocalB4F
            Print #Local94G,
        Next LocalA4N
        Close #Local94G
    End If
    Caption = "2D Shape Editor" & " - " & m4C
    Exit Sub
L6EC:
    Call MsgBox("Couldn't save 2D Shape", 48&)
    Exit Sub
L716:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub SaveAs2D_Click()
    m4C = ""
    Save2D_Click
End Sub

Private Sub frmTwoDee_Proc42(Arg1 As Single, Arg2 As Single, Arg3 As Integer)
    Dim Local94J As Variant
    Dim LocalA4N As Variant
    Dim LocalB4F As Variant
    Dim LocalC4A As Variant
    Dim LocalD4H As Variant
    Dim LocalE4 As Variant
    Dim LocalF4E As Variant
    Dim Local104E As Variant
    Dim Unused106 As Integer
    Dim Local108 As Integer
    Dim Local10A As Integer
    Dim Local10C As Integer
    Local108 = gTWODEE_4E
    Local10A = gTWODEE_50
    Local10C = gTWODEE_52
    If Not Arg3 Then
        If gTWODEE_4E <> 0 And gTWODEE_50 <> 0 Then
            VertexMarker.Visible = 0
        End If
        If gTWODEE_4E <> 0 And gTWODEE_52 <> 0 Then
            DrawSide gTWODEE_4E, gTWODEE_52, 1
        End If
        gTWODEE_4E = 0
        gTWODEE_50 = 0
        gTWODEE_52 = 0
    End If
    LocalD4H = -1
    For LocalA4N = 1 To gTWODEE_0
        For LocalB4F = 1 To gTWODEE_4(LocalA4N).F0
            If gTWODEE_4(LocalA4N).F8(LocalB4F).F0 = -1 Then
                LocalC4A = Abs(gTWODEE_4(LocalA4N).F8(LocalB4F).F4 - Arg1) + Abs(gTWODEE_4(LocalA4N).F8(LocalB4F).F8 - Arg2)
                If LocalC4A < 16 And (LocalD4H = -1 Or LocalC4A < LocalD4H) Then
                    If Arg3 Then
                        MousePointer = 2
                        Exit Sub
                    End If
                    LocalD4H = LocalC4A
                    gTWODEE_4E = LocalA4N
                    gTWODEE_50 = LocalB4F
                End If
            End If
        Next LocalB4F
    Next LocalA4N
    If Arg3 Then
        MousePointer = 0
        Exit Sub
    End If
    If gTWODEE_50 <> 0 Then
        Local104E = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).FE - 1
        If Local104E < 1 Then
            Local104E = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).FC
        End If
        If gTWODEE_4E = Local108 And gTWODEE_50 = Local10A And gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F0 Then
            gTWODEE_52 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F10(Local104E)
            gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).FE = Local104E
        Else
            gTWODEE_52 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F10(gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).FE)
        End If
        VertexMarker.Left = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F4 - 4 * gTWODEE_78
        VertexMarker.Top = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_50).F8 - 4 * gTWODEE_78
        VertexMarker.Visible = -1
        If gTWODEE_52 = 0 Then
            Call MsgBox("CurSide = 0 ARRRGGG!", 0&)
            Call MsgBox("This Shape will now Self Destruct", 0&)
            Exit Sub
        End If
        DrawSide gTWODEE_4E, gTWODEE_52, 2
    End If
End Sub

Private Sub frmTwoDee_Proc43(Arg1 As Integer, Arg2 As Integer)
    gTWODEE_72 = Arg1
    gTWODEE_74 = Arg2
    Origin1.X1 = gTWODEE_72 - 10 * gTWODEE_78
    Origin1.X2 = gTWODEE_72 + 10 * gTWODEE_78
    Origin1.Y1 = gTWODEE_74
    Origin1.Y2 = gTWODEE_74
    Origin2.X1 = gTWODEE_72
    Origin2.X2 = gTWODEE_72
    Origin2.Y1 = gTWODEE_74 + 10 * gTWODEE_78
    Origin2.Y2 = gTWODEE_74 - 10 * gTWODEE_78
End Sub

Private Sub frmTwoDee_Proc44()
    Dim Local94G As Variant
    Dim Local96 As Integer
    Dim LocalA8J As Variant
    Dim LocalB8B As Variant
    If frmTwoDee.WindowState <> 1 And gTWODEE_78 <> 0 Then
        ScaleMode = 0
        ScaleMode = 1
        Local94G = ScaleWidth
        Local96 = ScaleHeight
        ScaleWidth = Local94G * gTWODEE_78 / Screen.TwipsPerPixelX
        ScaleHeight = Local96 * gTWODEE_78 / Screen.TwipsPerPixelY
        ScaleLeft = -(ScaleWidth / 2) + gTWODEE_72
        ScaleTop = -(ScaleHeight / 2) + gTWODEE_74
        frmTwoDee_Proc43 gTWODEE_72, gTWODEE_74
    End If
End Sub

Private Sub ShapeIn2x_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            If gTWODEE_4(Local86).F8(Local88).F0 Then
                gTWODEE_4(Local86).F8(Local88).F4 = gTWODEE_4(Local86).F8(Local88).F4 / 2
                gTWODEE_4(Local86).F8(Local88).F8 = gTWODEE_4(Local86).F8(Local88).F8 / 2
            End If
        Next Local88
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub ShapeOut2x_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local86 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(Local86).F0
            If gTWODEE_4(Local86).F8(Local88).F0 Then
                gTWODEE_4(Local86).F8(Local88).F4 = gTWODEE_4(Local86).F8(Local88).F4 * 2
                gTWODEE_4(Local86).F8(Local88).F8 = gTWODEE_4(Local86).F8(Local88).F8 * 2
            End If
        Next Local88
    Next Local86
    frmTwoDee_Proc11
End Sub

Private Sub frmTwoDee_Proc47(Arg1 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Local8E As Integer
    Dim Local90 As Integer
    Dim Local92 As Integer
    For Local92 = 1 To 3
        Local88 = gTWODEE_4(gTWODEE_4E).F1D3A(Arg1).FA(Local92)
        Local86 = gTWODEE_4E - 1 + (Local88 - 1) * 100
        If Not gTWODEE_34(Local86) Then
            Load Ln(Local86)
            gTWODEE_34(Local86) = -1
        End If
        Ln(Local86).X1 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(1&)).F4
        Ln(Local86).Y1 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(1&)).F8
        Ln(Local86).X2 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(2&)).F4
        Ln(Local86).Y2 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(2&)).F8
        Ln(Local86).Visible = -1
        Ln(Local86).BorderWidth = 1
        Ln(Local86).BorderColor = 8947848
    Next Local92
    For Local92 = 1 To 3
        If gTWODEE_4(gTWODEE_4E).F1D3A(Arg1).FA(Local92) = gTWODEE_52 Then
            Local90 = Local92
        End If
    Next Local92
    Local8A = Local90 - 1
    If Local8A < 1 Then
        Local8A = 3
    End If
    For Local92 = 1 To 3
        Local8C = gTWODEE_4(gTWODEE_4E).F1D3A(Arg1).F2(Local92)
        If Local8C <> gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F2(1&) And Local8C <> gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F2(2&) Then
            Local8E = Local8C
        End If
    Next Local92
End Sub

Private Sub frmTwoDee_Proc48()
    Label1.Visible = -1
    Label2.Visible = -1
    Label3.Visible = -1
    Label4.Visible = -1
    Label5.Visible = -1
    Label6.Visible = -1
    Label7.Visible = -1
    Label8.Visible = -1
    Label9.Visible = -1
    Label10.Visible = -1
    Label11.Visible = -1
    Label12.Visible = -1
    Label13.Visible = -1
    Label14.Visible = -1
    Label15.Visible = -1
    Label16.Visible = -1
    Label17.Visible = -1
    Label18.Visible = -1
    Label19.Visible = -1
    SCurSide.Visible = -1
    SCurTri.Visible = -1
    SNumMesh.Visible = -1
    SNumTri.Visible = -1
    SNumSides.Visible = -1
    SNumVert.Visible = -1
    SSExists.Visible = -1
    SShare1.Visible = -1
    SShare2.Visible = -1
    Ssv1.Visible = -1
    Ssv2.Visible = -1
    STs1.Visible = -1
    STs2.Visible = -1
    STs3.Visible = -1
    STv1.Visible = -1
    STv2.Visible = -1
    STv3.Visible = -1
    txtOriginX.Visible = -1
    txtOriginY.Visible = -1
    txtVertexX.Visible = -1
    txtVertexY.Visible = -1
    Command1.Visible = -1
    Command2.Visible = -1
End Sub

Private Sub Sheet2D_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Local90 As Single
    Dim Local94 As Single
    Dim Local98 As Single
    If gTWODEE_4E = 0 Then
        gTWODEE_4E = 1
    End If
    Local86 = 0
    For Local88 = 1 To gTWODEE_0
        For Local8A = 1 To gTWODEE_4(Local88).F4
            If gTWODEE_4(Local88).F1D3A(Local8A).F0 Then
                Local86 = Local86 + 1
                Call undefs_Proc1((Local86))
                gundefs_4.F0(Local86).FD4 = "Sheet"
                gundefs_4.F0(Local86).FD8 = "Sheet" & "Custom"
                gundefs_4.F0(Local86).F30 = 3
                gundefs_4.F0(Local86).FD0 = 8&
                For Local8C = 1 To 3
                    Local90 = gTWODEE_4(Local88).F8(gTWODEE_4(Local88).F1D3A(Local8A).F2(Local8C)).F4
                    Local94 = gTWODEE_4(Local88).F8(gTWODEE_4(Local88).F1D3A(Local8A).F2(Local8C)).F8
                    Local98 = 0
                    Call undefs_Proc9(Local86, Local8C, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                Next Local8C
            End If
        Next Local8A
    Next Local88
    gundefs_4.FD7B4 = Local86
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Sheet"
End Sub

Private Sub ShowGrid_Click()
    ShowGrid.Checked = Not ShowGrid.Checked
    If ShowGrid.Checked = -1 Then
        frmTwoDee_Proc12
    Else
        frmTwoDee_Proc28
    End If
End Sub

Private Sub frmTwoDee_Proc51()
    Dim Local86 As Integer
    SNumMesh.Caption = gTWODEE_0
    SNumTri.Caption = gTWODEE_4(gTWODEE_4E).F4
    SNumSides.Caption = gTWODEE_4(gTWODEE_4E).F2
    SNumVert.Caption = gTWODEE_4(gTWODEE_4E).F0
    SCurSide.Caption = gTWODEE_52
    If gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F0 Then
        SSExists.Caption = "T"
    Else
        SSExists.Caption = "F"
    End If
    Ssv1.Caption = gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F2(1&)
    Ssv2.Caption = gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F2(2&)
    SShare1.Caption = gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F8(1&)
    SShare2.Caption = gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F8(2&)
    Local86 = gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F8(1&)
    SCurTri.Caption = Local86
    STv1.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).F2(1&)
    STv2.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).F2(2&)
    STv3.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).F2(3&)
    STs1.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).FA(1&)
    STs2.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).FA(2&)
    STs3.Caption = gTWODEE_4(gTWODEE_4E).F1D3A(Local86).FA(3&)
End Sub

Private Sub frmTwoDee_Proc52(Arg1 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    For Local8A = 1 To 3
        Local88 = gTWODEE_4(gTWODEE_4E).F1D3A(Arg1).FA(Local8A)
        Local86 = gTWODEE_4E - 1 + (Local88 - 1) * 100
        If Not gTWODEE_34(Local86) Then
            Load Ln(Local86)
            gTWODEE_34(Local86) = -1
        End If
        Ln(Local86).X1 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(1&)).F4
        Ln(Local86).Y1 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(1&)).F8
        Ln(Local86).X2 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(2&)).F4
        Ln(Local86).Y2 = gTWODEE_4(gTWODEE_4E).F8(gTWODEE_4(gTWODEE_4E).F17B4(Local88).F2(2&)).F8
        Ln(Local86).Visible = -1
        Ln(Local86).BorderWidth = 1
        Ln(Local86).BorderColor = 8947848
    Next Local8A
End Sub

Private Sub frmTwoDee_Proc53(Arg1 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local90() As Integer
    Dim Local92 As Integer
    Dim Unused94 As Integer
    Dim Unused98 As Long
    Dim Local9A As Integer
    ReDim Local90(100&)
    Local8A = 0
    Local9A = 0
    For Local86 = 1 To gTWODEE_4(Arg1).F4
        For Local88 = 1 To 3
            Local92 = gTWODEE_4(Arg1).F1D3A(Local86).FA(Local88)
            If gTWODEE_4(Arg1).F17B4(Local92).F8(2&) = 0 Then
                If gTWODEE_4(Arg1).F17B4(Local92).F0 = -1 Then
                    DrawSide Arg1, Local92, 2
                End If
            End If
        Next Local88
    Next Local86
End Sub

Private Sub frmTwoDee_Proc54(Arg1 As Integer, Arg2 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Unused8E As Integer
    Dim Local90 As Integer
    Dim LocalA0 As Variant
    Dim LocalB0 As Variant
    Dim LocalB2 As Integer
    Dim LocalB4 As Integer
    Dim LocalB6 As Integer
    Dim LocalB8 As Integer
    Dim LocalBA As Integer
    Dim LocalBC As Integer
    Dim UnusedBE As Integer
    Dim LocalC0 As Integer
    Dim LocalC2 As Integer
    Dim LocalC4 As Integer
    Dim LocalC6 As Integer
    Dim LocalC8 As Integer
    Dim LocalCA As Integer
    frmTwoDee_Proc61
    LocalC4 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F8(1&)
    LocalC6 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F8(2&)
    For LocalB8 = 1 To 3
        LocalB6 = gTWODEE_4(Arg1).F1D3A(LocalC6).F2(LocalB8)
        If LocalB6 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) And LocalB6 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) Then
            LocalB2 = LocalB6
        End If
    Next LocalB8
    If gTWODEE_4(Arg1).F8(LocalB2).FC + 2 > 20 Then
        Call MsgBox("Too many Sides touching the Vertex Opposite", 0&)
        Exit Sub
    End If
    For LocalB8 = 1 To 3
        If gTWODEE_4(Arg1).F1D3A(LocalC6).FA(LocalB8) = gTWODEE_52 Then
            LocalA0 = LocalB8
        End If
    Next LocalB8
    LocalB6 = LocalA0 - 1
    If LocalB6 < 1 Then
        LocalB6 = 3
    End If
    LocalC0 = gTWODEE_4(Arg1).F1D3A(LocalC6).FA(LocalB6)
    For LocalB8 = 1 To 3
        LocalB6 = gTWODEE_4(Arg1).F1D3A(LocalC6).FA(LocalB8)
        If LocalB6 <> gTWODEE_52 And LocalB6 <> LocalC0 Then
            LocalC8 = LocalB6
        End If
    Next LocalB8
    For LocalB8 = 1 To 3
        LocalB6 = gTWODEE_4(Arg1).F1D3A(LocalC4).F2(LocalB8)
        If LocalB6 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) And LocalB6 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) Then
            LocalB4 = LocalB6
        End If
    Next LocalB8
    If gTWODEE_4(Arg1).F8(LocalB4).FC + 2 > 20 Then
        Call MsgBox("Too many Sides touching the Vertex Opposite", 0&)
        Exit Sub
    End If
    For LocalB8 = 1 To 3
        If gTWODEE_4(Arg1).F1D3A(LocalC4).FA(LocalB8) = gTWODEE_52 Then
            LocalB0 = LocalB8
        End If
    Next LocalB8
    LocalB6 = LocalB0 - 1
    If LocalB6 < 1 Then
        LocalB6 = 3
    End If
    LocalC2 = gTWODEE_4(Arg1).F1D3A(LocalC4).FA(LocalB6)
    For LocalB8 = 1 To 3
        LocalB6 = gTWODEE_4(Arg1).F1D3A(LocalC4).FA(LocalB8)
        If LocalB6 <> gTWODEE_52 And LocalB6 <> LocalC2 Then
            LocalCA = LocalB6
        End If
    Next LocalB8
    If gTWODEE_4(Arg1).F0 + 1 > 100 Then
        Call MsgBox("Slow down Jackson! Adding this Vertex will exceed the Vertex Limit.", 0&)
        Exit Sub
    End If
    gTWODEE_4(Arg1).F0 = gTWODEE_4(Arg1).F0 + 1
    Local86 = gTWODEE_4(Arg1).F0
    gTWODEE_4(Arg1).F8(Local86).FC = 0
    gTWODEE_4(Arg1).F8(Local86).F0 = -1
    If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = gTWODEE_4(Arg1).F17B4(LocalC0).F2(1&) Then
        LocalBA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
        LocalBC = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
    Else
        If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = gTWODEE_4(Arg1).F17B4(LocalC0).F2(1&) Then
            LocalBA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
            LocalBC = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
        Else
            If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = gTWODEE_4(Arg1).F17B4(LocalC0).F2(2&) Then
                LocalBA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
                LocalBC = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
            Else
                If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = gTWODEE_4(Arg1).F17B4(LocalC0).F2(2&) Then
                    LocalBA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
                    LocalBC = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
                End If
            End If
        End If
    End If
    gTWODEE_4(Arg1).F8(Local86).F4 = (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)).F4 + gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)).F4) / 2
    gTWODEE_4(Arg1).F8(Local86).F8 = (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)).F8 + gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)).F8) / 2
    gTWODEE_4(Arg1).F2 = gTWODEE_4(Arg1).F2 + 1
    Local88 = gTWODEE_4(Arg1).F2
    gTWODEE_4(Arg1).F17B4(Local88).F2(1&) = Local86
    gTWODEE_4(Arg1).F17B4(Local88).F2(2&) = LocalBA
    gTWODEE_4(Arg1).F17B4(Local88).F0 = -1
    For LocalB8 = 1 To gTWODEE_4(Arg1).F8(LocalBA).FC
        If gTWODEE_4(Arg1).F8(LocalBA).F10(LocalB8) = gTWODEE_52 Then
            gTWODEE_4(Arg1).F8(LocalBA).F10(LocalB8) = Local88
        End If
    Next LocalB8
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = Local88
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = gTWODEE_52
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = LocalBC
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = Local86
    gTWODEE_4(Arg1).F2 = gTWODEE_4(Arg1).F2 + 1
    Local8A = gTWODEE_4(Arg1).F2
    gTWODEE_4(Arg1).F17B4(Local8A).F2(1&) = Local86
    gTWODEE_4(Arg1).F17B4(Local8A).F2(2&) = LocalB2
    gTWODEE_4(Arg1).F17B4(Local8A).F0 = -1
    gTWODEE_4(Arg1).F8(LocalB2).FC = gTWODEE_4(Arg1).F8(LocalB2).FC + 1
    gTWODEE_4(Arg1).F8(LocalB2).F10(gTWODEE_4(Arg1).F8(LocalB2).FC) = Local8A
    gTWODEE_4(Arg1).F8(Local86).FE = 1
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = Local8A
    gTWODEE_4(Arg1).F1D3A(LocalC6).F2(1&) = LocalBC
    gTWODEE_4(Arg1).F1D3A(LocalC6).F2(2&) = LocalB2
    gTWODEE_4(Arg1).F1D3A(LocalC6).F2(3&) = Local86
    gTWODEE_4(Arg1).F1D3A(LocalC6).FA(1&) = LocalC8
    gTWODEE_4(Arg1).F1D3A(LocalC6).FA(2&) = Local8A
    gTWODEE_4(Arg1).F1D3A(LocalC6).FA(3&) = gTWODEE_52
    gTWODEE_4(Arg1).F4 = gTWODEE_4(Arg1).F4 + 1
    Local90 = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F1D3A(Local90).F0 = -1
    gTWODEE_4(Arg1).F1D3A(Local90).F2(1&) = LocalBA
    gTWODEE_4(Arg1).F1D3A(Local90).F2(2&) = Local86
    gTWODEE_4(Arg1).F1D3A(Local90).F2(3&) = LocalB2
    gTWODEE_4(Arg1).F1D3A(Local90).FA(1&) = Local88
    gTWODEE_4(Arg1).F1D3A(Local90).FA(2&) = Local8A
    gTWODEE_4(Arg1).F1D3A(Local90).FA(3&) = LocalC0
    gTWODEE_4(Arg1).F17B4(Local8A).F8(1&) = LocalC6
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F8(1&) = LocalC6
    gTWODEE_4(Arg1).F17B4(Local8A).F8(2&) = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F17B4(Local88).F8(1&) = gTWODEE_4(Arg1).F4
    If gTWODEE_4(Arg1).F17B4(LocalC0).F8(2&) = LocalC6 Then
        gTWODEE_4(Arg1).F17B4(LocalC0).F8(2&) = gTWODEE_4(Arg1).F4
    Else
        gTWODEE_4(Arg1).F17B4(LocalC0).F8(1&) = gTWODEE_4(Arg1).F4
    End If
    frmTwoDee_Proc52 LocalC6
    frmTwoDee_Proc52 gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F2 = gTWODEE_4(Arg1).F2 + 1
    Local8C = gTWODEE_4(Arg1).F2
    gTWODEE_4(Arg1).F17B4(Local8C).F2(1&) = Local86
    gTWODEE_4(Arg1).F17B4(Local8C).F0 = -1
    gTWODEE_4(Arg1).F17B4(Local8C).F2(2&) = LocalB4
    gTWODEE_4(Arg1).F8(LocalB4).FC = gTWODEE_4(Arg1).F8(LocalB4).FC + 1
    gTWODEE_4(Arg1).F8(LocalB4).F10(gTWODEE_4(Arg1).F8(LocalB4).FC) = Local8C
    gTWODEE_4(Arg1).F8(Local86).FE = 1
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = Local8C
    gTWODEE_4(Arg1).F1D3A(LocalC4).F2(1&) = LocalBA
    gTWODEE_4(Arg1).F1D3A(LocalC4).F2(2&) = LocalB4
    gTWODEE_4(Arg1).F1D3A(LocalC4).F2(3&) = Local86
    gTWODEE_4(Arg1).F1D3A(LocalC4).FA(1&) = LocalCA
    gTWODEE_4(Arg1).F1D3A(LocalC4).FA(2&) = Local8C
    gTWODEE_4(Arg1).F1D3A(LocalC4).FA(3&) = Local88
    gTWODEE_4(Arg1).F4 = gTWODEE_4(Arg1).F4 + 1
    Local90 = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F1D3A(Local90).F0 = -1
    gTWODEE_4(Arg1).F1D3A(Local90).F2(1&) = LocalBC
    gTWODEE_4(Arg1).F1D3A(Local90).F2(2&) = Local86
    gTWODEE_4(Arg1).F1D3A(Local90).F2(3&) = LocalB4
    gTWODEE_4(Arg1).F1D3A(Local90).FA(1&) = gTWODEE_52
    gTWODEE_4(Arg1).F1D3A(Local90).FA(2&) = Local8C
    gTWODEE_4(Arg1).F1D3A(Local90).FA(3&) = LocalC2
    gTWODEE_4(Arg1).F17B4(Local8C).F8(1&) = LocalC4
    gTWODEE_4(Arg1).F17B4(Local8C).F8(2&) = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F17B4(Local88).F8(2&) = LocalC4
    gTWODEE_4(Arg1).F17B4(LocalCA).F8(1&) = LocalC4
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F8(2&) = gTWODEE_4(Arg1).F4
    If gTWODEE_4(Arg1).F17B4(LocalC2).F8(2&) = LocalC4 Then
        gTWODEE_4(Arg1).F17B4(LocalC2).F8(2&) = gTWODEE_4(Arg1).F4
    Else
        gTWODEE_4(Arg1).F17B4(LocalC2).F8(1&) = gTWODEE_4(Arg1).F4
    End If
End Sub

Private Sub frmTwoDee_Proc55(Arg1 As Integer, Arg2 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Unused8C As Integer
    Dim Local8E As Integer
    Dim LocalA0 As Variant
    Dim LocalA2 As Integer
    Dim LocalA4 As Integer
    Dim LocalA6 As Integer
    Dim LocalA8 As Integer
    Dim LocalAA As Integer
    Dim LocalAC As Integer
    Dim LocalAE As Integer
    Dim LocalB0 As Integer
    frmTwoDee_Proc61
    LocalAE = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F8(1&)
    For LocalA6 = 1 To 3
        LocalA4 = gTWODEE_4(Arg1).F1D3A(LocalAE).F2(LocalA6)
        If LocalA4 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) And LocalA4 <> gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) Then
            LocalA2 = LocalA4
        End If
    Next LocalA6
    If gTWODEE_4(Arg1).F8(LocalA2).FC + 2 > 20 Then
        Call MsgBox("Too many Sides touching the Vertex Opposite", 0&)
        Exit Sub
    End If
    For LocalA6 = 1 To 3
        If gTWODEE_4(Arg1).F1D3A(LocalAE).FA(LocalA6) = gTWODEE_52 Then
            LocalA0 = LocalA6
        End If
    Next LocalA6
    LocalA4 = LocalA0 - 1
    If LocalA4 < 1 Then
        LocalA4 = 3
    End If
    LocalAC = gTWODEE_4(Arg1).F1D3A(LocalAE).FA(LocalA4)
    For LocalA6 = 1 To 3
        LocalA4 = gTWODEE_4(Arg1).F1D3A(LocalAE).FA(LocalA6)
        If LocalA4 <> gTWODEE_52 And LocalA4 <> LocalAC Then
            LocalB0 = LocalA4
        End If
    Next LocalA6
    If gTWODEE_4(Arg1).F0 + 1 > 100 Then
        Call MsgBox("Slow down Jackson! Adding this Vertex will exceed the Vertex Limit.", 0&)
        Exit Sub
    End If
    gTWODEE_4(Arg1).F0 = gTWODEE_4(Arg1).F0 + 1
    Local86 = gTWODEE_4(Arg1).F0
    gTWODEE_4(Arg1).F8(Local86).FC = 0
    gTWODEE_4(Arg1).F8(Local86).F0 = -1
    If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = gTWODEE_4(Arg1).F17B4(LocalAC).F2(1&) Then
        LocalA8 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
        LocalAA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
    Else
        If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = gTWODEE_4(Arg1).F17B4(LocalAC).F2(1&) Then
            LocalA8 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
            LocalAA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
        Else
            If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = gTWODEE_4(Arg1).F17B4(LocalAC).F2(2&) Then
                LocalA8 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
                LocalAA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
            Else
                If gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = gTWODEE_4(Arg1).F17B4(LocalAC).F2(2&) Then
                    LocalA8 = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)
                    LocalAA = gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)
                End If
            End If
        End If
    End If
    gTWODEE_4(Arg1).F8(Local86).F4 = (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)).F4 + gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)).F4) / 2
    gTWODEE_4(Arg1).F8(Local86).F8 = (gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&)).F8 + gTWODEE_4(Arg1).F8(gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&)).F8) / 2
    If gTWODEE_4(Arg1).F2 + 2 > 100 Then
        Call MsgBox("Adding this Vertex will exceed the Side Limit.", 0&)
        gTWODEE_4(Arg1).F0 = gTWODEE_4(Arg1).F0 - 1
        gTWODEE_4(Arg1).F8(Local86).F0 = 0
        Exit Sub
    End If
    gTWODEE_4(Arg1).F2 = gTWODEE_4(Arg1).F2 + 1
    Local88 = gTWODEE_4(Arg1).F2
    gTWODEE_4(Arg1).F17B4(Local88).F2(1&) = Local86
    gTWODEE_4(Arg1).F17B4(Local88).F2(2&) = LocalA8
    gTWODEE_4(Arg1).F17B4(Local88).F0 = -1
    For LocalA6 = 1 To gTWODEE_4(Arg1).F8(LocalA8).FC
        If gTWODEE_4(Arg1).F8(LocalA8).F10(LocalA6) = gTWODEE_52 Then
            gTWODEE_4(Arg1).F8(LocalA8).F10(LocalA6) = Local88
        End If
    Next LocalA6
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = Local88
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = gTWODEE_52
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(1&) = LocalAA
    gTWODEE_4(Arg1).F17B4(gTWODEE_52).F2(2&) = Local86
    gTWODEE_4(Arg1).F2 = gTWODEE_4(Arg1).F2 + 1
    Local8A = gTWODEE_4(Arg1).F2
    gTWODEE_4(Arg1).F17B4(Local8A).F2(1&) = Local86
    gTWODEE_4(Arg1).F17B4(Local8A).F0 = -1
    gTWODEE_4(Arg1).F17B4(Local8A).F2(2&) = LocalA2
    gTWODEE_4(Arg1).F8(LocalA2).FC = gTWODEE_4(Arg1).F8(LocalA2).FC + 1
    gTWODEE_4(Arg1).F8(LocalA2).F10(gTWODEE_4(Arg1).F8(LocalA2).FC) = Local8A
    gTWODEE_4(Arg1).F8(Local86).FE = 1
    gTWODEE_4(Arg1).F8(Local86).FC = gTWODEE_4(Arg1).F8(Local86).FC + 1
    gTWODEE_4(Arg1).F8(Local86).F10(gTWODEE_4(Arg1).F8(Local86).FC) = Local8A
    gTWODEE_4(Arg1).F1D3A(LocalAE).F2(1&) = LocalAA
    gTWODEE_4(Arg1).F1D3A(LocalAE).F2(2&) = LocalA2
    gTWODEE_4(Arg1).F1D3A(LocalAE).F2(3&) = Local86
    gTWODEE_4(Arg1).F1D3A(LocalAE).FA(1&) = LocalB0
    gTWODEE_4(Arg1).F1D3A(LocalAE).FA(2&) = Local8A
    gTWODEE_4(Arg1).F1D3A(LocalAE).FA(3&) = gTWODEE_52
    gTWODEE_4(Arg1).F4 = gTWODEE_4(Arg1).F4 + 1
    Local8E = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F1D3A(Local8E).F2(1&) = LocalA8
    gTWODEE_4(Arg1).F1D3A(Local8E).F2(2&) = Local86
    gTWODEE_4(Arg1).F1D3A(Local8E).F2(3&) = LocalA2
    gTWODEE_4(Arg1).F1D3A(Local8E).FA(1&) = Local88
    gTWODEE_4(Arg1).F1D3A(Local8E).FA(2&) = Local8A
    gTWODEE_4(Arg1).F1D3A(Local8E).FA(3&) = LocalAC
    gTWODEE_4(Arg1).F1D3A(Local8E).F0 = -1
    gTWODEE_4(Arg1).F17B4(Local8A).F8(1&) = LocalAE
    gTWODEE_4(Arg1).F17B4(Local8A).F8(2&) = gTWODEE_4(Arg1).F4
    gTWODEE_4(Arg1).F17B4(Local88).F8(1&) = gTWODEE_4(Arg1).F4
    If gTWODEE_4(Arg1).F17B4(LocalAC).F8(2&) = LocalAE Then
        gTWODEE_4(Arg1).F17B4(LocalAC).F8(2&) = gTWODEE_4(Arg1).F4
    Else
        gTWODEE_4(Arg1).F17B4(LocalAC).F8(1&) = gTWODEE_4(Arg1).F4
    End If
End Sub

Private Sub VertDel_Click()
    Dim Local94F As Variant
    Dim LocalA4O As Variant
    Dim LocalB4G As Variant
    Dim LocalC4P As Variant
    Dim LocalD4F As Variant
    Dim UnusedD8 As Long
    Dim LocalE8J As Variant
    Dim UnusedEC As Long
    Dim LocalEE As Integer
    Dim LocalF0 As Integer
    Dim LocalF2 As Integer
    Dim LocalF4 As Integer
    Dim LocalF6 As Integer
    Dim LocalF8 As Integer
    Dim LocalFA As Integer
    MousePointer = 11
    frmTwoDee_Proc11
    LocalEE = 0
    For Local94F = 1 To gTWODEE_4(gTWODEE_4E).F4
        For LocalA4O = 1 To 3
            LocalF8 = gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).FA(LocalA4O)
            If gTWODEE_4(gTWODEE_4E).F17B4(LocalF8).F8(2&) = 0 Then
                If gTWODEE_4(gTWODEE_4E).F17B4(LocalF8).F0 = -1 Then
                    If gTWODEE_4(gTWODEE_4E).F17B4(LocalF8).F2(1&) = gTWODEE_50 Or gTWODEE_4(gTWODEE_4E).F17B4(LocalF8).F2(2&) = gTWODEE_50 Then
                        LocalEE = -1
                    End If
                End If
            End If
        Next LocalA4O
    Next Local94F
    If LocalEE = 0 Then
        Call MsgBox("You can only DELETE a vertex from the outside edge.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    LocalC4P = gTWODEE_4(gTWODEE_4E).F4
    For Local94F = 1 To LocalC4P
        For LocalA4O = 1 To 3
            If gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).F2(LocalA4O) = gTWODEE_50 Then
                LocalFA = Local94F
                For LocalB4G = 1 To 3
                    LocalF4 = gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).FA(LocalB4G)
                    If gTWODEE_4(gTWODEE_4E).F17B4(LocalF4).F2(1&) <> gTWODEE_50 And gTWODEE_4(gTWODEE_4E).F17B4(LocalF4).F2(2&) <> gTWODEE_50 Then
                        LocalF6 = LocalF4
                    Else
                        If LocalF0 = 0 Then
                            LocalF0 = LocalF4
                        Else
                            LocalF2 = LocalF4
                        End If
                    End If
                Next LocalB4G
                If gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F8(1&) = LocalFA Then
                    gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F8(1&) = gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F8(2&)
                End If
                gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F8(2&) = 0
                If gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F8(1&) = 0 Then
                    frmTwoDee_Proc9 LocalF6
                    If gTWODEE_4(gTWODEE_4E).F17B4(LocalF0).F2(1&) = gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(1&) Then
                        frmTwoDee_Proc10 gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(1&)
                    Else
                        If gTWODEE_4(gTWODEE_4E).F17B4(LocalF0).F2(2&) = gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(1&) Then
                            frmTwoDee_Proc10 gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(1&)
                        Else
                            If gTWODEE_4(gTWODEE_4E).F17B4(LocalF0).F2(1&) = gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(2&) Then
                                frmTwoDee_Proc10 gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(2&)
                            Else
                                If gTWODEE_4(gTWODEE_4E).F17B4(LocalF0).F2(2&) = gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(2&) Then
                                    frmTwoDee_Proc10 gTWODEE_4(gTWODEE_4E).F17B4(LocalF6).F2(2&)
                                Else
                                    Call MsgBox("Couldn't delete one of the vertices. Dang!", 0&)
                                    Call MsgBox("This Shape will now Self Destruct.", 0&)
                                    MousePointer = 0
                                    Exit Sub
                                End If
                            End If
                        End If
                    End If
                    frmTwoDee_Proc9 LocalF6
                End If
                frmTwoDee_Proc9 LocalF0
                frmTwoDee_Proc9 LocalF2
                LocalF0 = 0
                LocalF2 = 0
            End If
        Next LocalA4O
    Next Local94F
    For Local94F = 1 To LocalC4P
        For LocalA4O = 1 To 3
            If gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).F2(LocalA4O) = gTWODEE_50 Then
                gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).F0 = 0
                For LocalB4G = 1 To 3
                    gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).F2(LocalB4G) = 0
                    gTWODEE_4(gTWODEE_4E).F1D3A(Local94F).FA(LocalB4G) = 0
                Next LocalB4G
            End If
        Next LocalA4O
    Next Local94F
    frmTwoDee_Proc10 gTWODEE_50
    gTWODEE_50 = 0
    gTWODEE_52 = 0
    frmTwoDee_Proc11
    MousePointer = 0
End Sub

Private Sub VertIns_Click()
    Dim Local94 As Variant
    Dim Unused98 As Long
    If gTWODEE_4(gTWODEE_4E).F17B4(gTWODEE_52).F8(2&) = 0 Then
        frmTwoDee_Proc55 gTWODEE_4E, gTWODEE_52
    Else
        frmTwoDee_Proc54 gTWODEE_4E, gTWODEE_52
    End If
    frmTwoDee_Proc11
    frmTwoDee_Proc11
End Sub

Private Sub ZoomIn2X_Click()
    gTWODEE_78 = gTWODEE_78 / 2
    frmTwoDee_Proc44
    frmTwoDee_Proc12
    frmTwoDee_Proc11
End Sub

Private Sub ZoomOut2X_Click()
    gTWODEE_78 = gTWODEE_78 * 2
    frmTwoDee_Proc44
    frmTwoDee_Proc12
    frmTwoDee_Proc11
End Sub

Public Sub ReOrderLayers()
    Image1.ZOrder 1
    Grid1.ZOrder 1
End Sub

Private Sub frmTwoDee_Proc61()
    Dim Local94 As Variant
    Dim Unused98 As Long
    gTWODEE_4C = gTWODEE_4E
    gTWODEE_1C(gTWODEE_4C) = gTWODEE_4(gTWODEE_4E)
End Sub

