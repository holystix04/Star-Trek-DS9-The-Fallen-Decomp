VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolCube 
   Caption         =   "Build a Cube"
   ForeColor       =   &H00C0C0C0&
   BorderStyle     =   4
   Icon            =   "frmParSolCube.frx":0000
   LinkTopic       =   "Form5"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   153
   ClientHeight    =   4395
   ClientLeft      =   5145
   ClientTop       =   4095
   ClientWidth     =   2490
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
   Begin Threed.SSPanel SSPanel1 
      Height          =   1455
      Left            =   120
      Top             =   120
      Width           =   1455
      TabIndex        =   17
      _Version        =   65536
      _ExtentX        =   2566
      _ExtentY        =   2566
      _StockProps     =   15
      ForeColor       =   -2147483640
      BackColor       =   12632256
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   700
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BevelInner      =   1
      Begin VB.Line Line1 
         BorderColor     =   &H0000FFFF&
         X1              =   120
         Y1              =   120
         X2              =   1080
         Y2              =   120
      End
      Begin VB.Line Line2 
         BorderColor     =   &H0000FFFF&
         X1              =   1080
         Y1              =   120
         X2              =   1080
         Y2              =   1080
      End
      Begin VB.Line Line3 
         BorderColor     =   &H0000FFFF&
         X1              =   120
         Y1              =   120
         X2              =   120
         Y2              =   1080
      End
      Begin VB.Line Line4 
         BorderColor     =   &H0000FFFF&
         X1              =   120
         Y1              =   1080
         X2              =   1080
         Y2              =   1080
      End
      Begin VB.Line Line5 
         BorderColor     =   &H0000FFFF&
         X1              =   1320
         Y1              =   360
         X2              =   1320
         Y2              =   1320
      End
      Begin VB.Line Line6 
         BorderColor     =   &H0000FFFF&
         X1              =   360
         Y1              =   1320
         X2              =   1320
         Y2              =   1320
      End
      Begin VB.Line Line7 
         BorderColor     =   &H0000FFFF&
         X1              =   1080
         Y1              =   120
         X2              =   1320
         Y2              =   360
      End
      Begin VB.Line Line8 
         BorderColor     =   &H0000FFFF&
         X1              =   120
         Y1              =   1080
         X2              =   360
         Y2              =   1320
      End
      Begin VB.Line Line9 
         BorderColor     =   &H0000FFFF&
         X1              =   1080
         Y1              =   1080
         X2              =   1320
         Y2              =   1320
      End
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   960
      Top             =   3960
      Width           =   615
      TabIndex        =   6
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
   Begin VB.OptionButton IsSolid 
      Caption         =   "Solid"
      Height          =   255
      Left            =   1680
      Top             =   1080
      Width           =   735
      TabIndex        =   8
      Value           =   -1  'True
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
   Begin VB.OptionButton IsHollow 
      Caption         =   "Hollow"
      Height          =   255
      Left            =   1680
      Top             =   1320
      Width           =   855
      TabIndex        =   9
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
   Begin VB.TextBox Group 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   3120
      Width           =   1095
      Text            =   "Rect"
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
   Begin VB.TextBox RWidth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   2040
      Width           =   1095
      Text            =   "256"
      TabIndex        =   1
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
   Begin VB.TextBox RBreadth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   2400
      Width           =   1095
      Text            =   "256"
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
   Begin VB.TextBox RThickness 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   2760
      Width           =   1095
      Text            =   "16"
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
   Begin VB.TextBox RHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   1680
      Width           =   1095
      Text            =   "256"
      TabIndex        =   0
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
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      Height          =   375
      Left            =   120
      Top             =   3960
      Width           =   735
      TabIndex        =   5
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
   Begin VB.CommandButton Command2 
      Caption         =   "&Close"
      Height          =   375
      Left            =   1680
      Top             =   3960
      Width           =   735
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
   Begin VB.Label Trigger 
      Caption         =   "Trigger"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   1680
      Top             =   720
      Width           =   615
      Visible         =   0   'False
      TabIndex        =   16
      Appearance      =   0
   End
   Begin VB.Label Label10 
      Caption         =   "Group Name"
      Height          =   255
      Left            =   240
      Top             =   3120
      Width           =   975
      TabIndex        =   15
      Alignment       =   1
      BackStyle       =   0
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
   Begin VB.Label Label8 
      Caption         =   "Wall Thickness"
      Height          =   255
      Left            =   0
      Top             =   2760
      Width           =   1215
      TabIndex        =   14
      Alignment       =   1
      BackStyle       =   0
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
   Begin VB.Label Label7 
      Caption         =   "Height"
      Height          =   255
      Left            =   600
      Top             =   1680
      Width           =   615
      TabIndex        =   13
      Alignment       =   1
      BackStyle       =   0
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
      Caption         =   "Width"
      Height          =   255
      Left            =   720
      Top             =   2040
      Width           =   495
      TabIndex        =   12
      Alignment       =   1
      BackStyle       =   0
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
      Caption         =   "Breadth"
      Height          =   255
      Left            =   600
      Top             =   2400
      Width           =   615
      TabIndex        =   11
      Alignment       =   1
      BackStyle       =   0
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
   Begin VB.Label Label11 
      Caption         =   "Item Names are: Floor,Ceiling,Wall,Outside"
      Height          =   375
      Left            =   240
      Top             =   3480
      Width           =   2175
      TabIndex        =   10
      Alignment       =   2
      BackStyle       =   0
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
Attribute VB_Name = "frmParSolCube"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local88 As Single
    Dim Local8C As Single
    Dim Local90 As Single
    Dim Local94 As Single
    Dim Local9C As Double
    Dim LocalA0 As String
    Dim LocalA2 As Boolean
    Call undefs_Proc22("Cube")
    If Not undefs_Proc29((RHeight.Text), Local9C) Then
        Exit Sub
    End If
    Local88 = Local9C / 2
    If Not undefs_Proc29((RWidth.Text), Local9C) Then
        Exit Sub
    End If
    Local8C = Local9C / 2
    If Not undefs_Proc29((RBreadth.Text), Local9C) Then
        Exit Sub
    End If
    Local90 = Local9C / 2
    If Not undefs_Proc29((RThickness.Text), Local9C) Then
        Exit Sub
    End If
    Local94 = Local9C
    LocalA0 = UCase$(LocalA0)
    LocalA2 = IsHollow.Value
    If Local88 <= 0 Or Local8C <= 0 Or Local90 <= 0 Then
        Call MsgBox("You must give all numbers, and they all must be positive and nonzero", 0&)
        Exit Sub
    End If
    If LocalA2 Then
        If Local94 <= 0 Then
            Call MsgBox("Thickness must be positive!", 0&)
            Exit Sub
        End If
        If Local94 >= Local88 Or Local94 >= Local8C Or Local94 >= Local90 Then
            Call MsgBox("Wall is too thick for its size!", 0&)
            Exit Sub
        End If
    End If
    gundefs_4.FD7B4 = 6
    Call undefs_Proc6(1, (1), 1, Local90, Local8C, Local88, LocalA0, "OUTSIDE")
    Call undefs_Proc6(2, (4), -1, Local90, Local8C, -Local88, LocalA0, "OUTSIDE")
    Call undefs_Proc7(3, 1, 1, Local90, Local8C, Local88, LocalA0, "OUTSIDE")
    Call undefs_Proc7(4, 4, -1, Local90, -Local8C, Local88, LocalA0, "OUTSIDE")
    Call undefs_Proc8(5, 4, -1, Local90, Local8C, Local88, LocalA0, "OUTSIDE")
    Call undefs_Proc8(6, 1, 1, -Local90, Local8C, Local88, LocalA0, "OUTSIDE")
    If LocalA2 Then
        gundefs_4.FD7B4 = 12
        Local88 = Local88 - Local94
        Local8C = Local8C - Local94
        Local90 = Local90 - Local94
        Call undefs_Proc6(7, (4), -1, Local90, Local8C, Local88, LocalA0, "CEILING")
        Call undefs_Proc6(8, (1), 1, Local90, Local8C, -Local88, LocalA0, "FLOOR")
        Call undefs_Proc7(9, 4, -1, Local90, Local8C, Local88, LocalA0, "WALL")
        Call undefs_Proc7(10, 1, 1, Local90, -Local8C, Local88, LocalA0, "WALL")
        Call undefs_Proc8(11, 1, 1, Local90, Local8C, Local88, LocalA0, "WALL")
        Call undefs_Proc8(12, 4, -1, -Local90, Local8C, Local88, LocalA0, "WALL")
    End If
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Cube"
End Sub

Private Sub Command1_Click()
    Call UNMAIN_Proc2(153)
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildCube", 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub RHeight_GotFocus()
    Call undefs_Proc35(RHeight)
End Sub

Private Sub RWidth_GotFocus()
    Call undefs_Proc35(RWidth)
End Sub

Private Sub RBreadth_GotFocus()
    Call undefs_Proc35(RBreadth)
End Sub

Private Sub RThickness_GotFocus()
    Call undefs_Proc35(RThickness)
End Sub

Private Sub Group_GotFocus()
    Call undefs_Proc35(Group)
End Sub

