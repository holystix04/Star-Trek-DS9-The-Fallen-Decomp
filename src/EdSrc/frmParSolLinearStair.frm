VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolLinearStair 
   Caption         =   "Build a Linear Staircase"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmParSolLinearStair.frx":0000
   LinkTopic       =   "Form3"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   152
   ClientHeight    =   5295
   ClientLeft      =   6720
   ClientTop       =   1635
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
   Begin VB.TextBox FirstStep 
      BackColor       =   &H00FFFFFF&
      Height          =   288
      Left            =   1320
      Top             =   2160
      Width           =   1092
      Text            =   "0"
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
   Begin Threed.SSPanel SSPanel1 
      Height          =   1815
      Left            =   120
      Top             =   120
      Width           =   2295
      TabIndex        =   16
      _Version        =   65536
      _ExtentX        =   4048
      _ExtentY        =   3201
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
         X1              =   480
         Y1              =   1080
         X2              =   840
         Y2              =   1440
      End
      Begin VB.Line Line2 
         BorderColor     =   &H0000FFFF&
         X1              =   840
         Y1              =   1440
         X2              =   1080
         Y2              =   1440
      End
      Begin VB.Line Line3 
         BorderColor     =   &H0000FFFF&
         X1              =   840
         Y1              =   1680
         X2              =   840
         Y2              =   1440
      End
      Begin VB.Line Line4 
         BorderColor     =   &H0000FFFF&
         X1              =   480
         Y1              =   1320
         X2              =   480
         Y2              =   1080
      End
      Begin VB.Line Line5 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1080
         X2              =   480
         Y2              =   1080
      End
      Begin VB.Line Line6 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1080
         X2              =   1080
         Y2              =   1440
      End
      Begin VB.Line Line7 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   840
         X2              =   1080
         Y2              =   1200
      End
      Begin VB.Line Line8 
         BorderColor     =   &H0000FFFF&
         X1              =   1080
         Y1              =   1200
         X2              =   1320
         Y2              =   1200
      End
      Begin VB.Line Line9 
         BorderColor     =   &H0000FFFF&
         X1              =   1080
         Y1              =   1440
         X2              =   1080
         Y2              =   1200
      End
      Begin VB.Line Line10 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1080
         X2              =   720
         Y2              =   840
      End
      Begin VB.Line Line11 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   840
         X2              =   720
         Y2              =   840
      End
      Begin VB.Line Line12 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   840
         X2              =   1320
         Y2              =   1200
      End
      Begin VB.Line Line13 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   600
         X2              =   1320
         Y2              =   960
      End
      Begin VB.Line Line14 
         BorderColor     =   &H0000FFFF&
         X1              =   1320
         Y1              =   960
         X2              =   1560
         Y2              =   960
      End
      Begin VB.Line Line15 
         BorderColor     =   &H0000FFFF&
         X1              =   1320
         Y1              =   1200
         X2              =   1320
         Y2              =   960
      End
      Begin VB.Line Line16 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   840
         X2              =   960
         Y2              =   600
      End
      Begin VB.Line Line17 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   600
         X2              =   960
         Y2              =   600
      End
      Begin VB.Line Line18 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   600
         X2              =   1560
         Y2              =   960
      End
      Begin VB.Line Line19 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   360
         X2              =   1560
         Y2              =   720
      End
      Begin VB.Line Line20 
         BorderColor     =   &H0000FFFF&
         X1              =   1560
         Y1              =   720
         X2              =   1800
         Y2              =   720
      End
      Begin VB.Line Line21 
         BorderColor     =   &H0000FFFF&
         X1              =   1560
         Y1              =   960
         X2              =   1560
         Y2              =   720
      End
      Begin VB.Line Line22 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   600
         X2              =   1200
         Y2              =   360
      End
      Begin VB.Line Line24 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   360
         X2              =   1800
         Y2              =   720
      End
      Begin VB.Line Line25 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   360
         X2              =   1440
         Y2              =   360
      End
      Begin VB.Line Line26 
         BorderColor     =   &H0000FFFF&
         X1              =   480
         Y1              =   1320
         X2              =   840
         Y2              =   1680
      End
      Begin VB.Line Line27 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   720
         X2              =   1800
         Y2              =   1680
      End
      Begin VB.Line Line28 
         BorderColor     =   &H0000FFFF&
         X1              =   840
         Y1              =   1680
         X2              =   1800
         Y2              =   1680
      End
      Begin VB.Line Line29 
         X1              =   360
         Y1              =   1080
         X2              =   360
         Y2              =   1320
      End
      Begin VB.Line Line30 
         X1              =   480
         Y1              =   1080
         X2              =   360
         Y2              =   1080
      End
      Begin VB.Line Line31 
         X1              =   480
         Y1              =   1320
         X2              =   360
         Y2              =   1320
      End
      Begin VB.Line Line32 
         X1              =   1200
         Y1              =   240
         X2              =   1200
         Y2              =   120
      End
      Begin VB.Line Line33 
         X1              =   1440
         Y1              =   120
         X2              =   1200
         Y2              =   120
      End
      Begin VB.Line Line34 
         X1              =   1440
         Y1              =   240
         X2              =   1440
         Y2              =   120
      End
      Begin VB.Line Line35 
         X1              =   1560
         Y1              =   360
         X2              =   1920
         Y2              =   720
      End
      Begin VB.Line Line36 
         X1              =   1440
         Y1              =   360
         X2              =   1560
         Y2              =   360
      End
      Begin VB.Line Line37 
         X1              =   1800
         Y1              =   720
         X2              =   1920
         Y2              =   720
      End
      Begin VB.Label Label4 
         Caption         =   "Width"
         Height          =   255
         Left            =   1680
         Top             =   240
         Width           =   495
         TabIndex        =   19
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
      Begin VB.Label Label1 
         Caption         =   "Height"
         Height          =   255
         Left            =   120
         Top             =   840
         Width           =   495
         TabIndex        =   18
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
      Begin VB.Label Label2 
         Caption         =   "Length"
         Height          =   255
         Left            =   600
         Top             =   120
         Width           =   495
         TabIndex        =   17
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
   Begin VB.CommandButton Help 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   960
      Top             =   4800
      Width           =   615
      TabIndex        =   7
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
   Begin VB.TextBox StepLength 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   2520
      Width           =   1095
      Text            =   "32"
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
   Begin VB.TextBox NumSteps 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   3600
      Width           =   1095
      Text            =   "8"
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
   Begin VB.TextBox StepWidth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   3240
      Width           =   1095
      Text            =   "256"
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
   Begin VB.TextBox StepHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   2880
      Width           =   1095
      Text            =   "16"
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
   Begin VB.TextBox Group 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1320
      Top             =   3960
      Width           =   1095
      Text            =   "Group"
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
   Begin VB.CommandButton Command2 
      Caption         =   "&Close"
      Height          =   375
      Left            =   1680
      Top             =   4800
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
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      Height          =   375
      Left            =   120
      Top             =   4800
      Width           =   735
      TabIndex        =   6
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
   Begin VB.Label Label3 
      Caption         =   "Add to First Step"
      Height          =   252
      Left            =   0
      Top             =   2160
      Width           =   1212
      TabIndex        =   20
      Alignment       =   1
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
      Height          =   252
      Left            =   0
      Top             =   4560
      Width           =   612
      Visible         =   0   'False
      TabIndex        =   15
      Appearance      =   0
   End
   Begin VB.Label Label5 
      Caption         =   "Step Width"
      Height          =   252
      Left            =   0
      Top             =   3240
      Width           =   1212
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
   Begin VB.Label Label6 
      Caption         =   "Step Height"
      Height          =   252
      Left            =   0
      Top             =   2880
      Width           =   1212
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
   Begin VB.Label Label7 
      Caption         =   "Step Length"
      Height          =   252
      Left            =   240
      Top             =   2520
      Width           =   972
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
   Begin VB.Label Label8 
      Caption         =   "Number of steps"
      Height          =   252
      Left            =   0
      Top             =   3600
      Width           =   1212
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
   Begin VB.Label Label10 
      Caption         =   "Group Name"
      Height          =   252
      Left            =   0
      Top             =   3960
      Width           =   1212
      TabIndex        =   10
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
      Caption         =   "Item Names are: Step, Rise, Side, Base, Back"
      Height          =   492
      Left            =   120
      Top             =   4320
      Width           =   2292
      TabIndex        =   9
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
   Begin VB.Line Line23 
      X1              =   1440
      Y1              =   -120
      X2              =   1200
      Y2              =   -120
   End
End
Attribute VB_Name = "frmParSolLinearStair"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8C As String
    Dim Unused90 As Long
    Dim Unused94 As Long
    Dim Local9C As Double
    Dim UnusedA0 As Long
    Dim LocalA2 As Integer
    Dim LocalA4 As Integer
    Dim LocalA6 As Integer
    Dim LocalA8 As Integer
    Dim LocalAA As Integer
    Dim LocalB0 As Single
    Dim LocalB4 As Single
    Dim LocalB8 As Single
    Dim LocalBC As Single
    Call undefs_Proc22("Stair")
    Local8C = UCase$(frmParSolLinearStair.Group.Text)
    If Not undefs_Proc29((StepWidth.Text), Local9C) Then
        Exit Sub
    End If
    LocalA2 = Int(Local9C)
    If Not undefs_Proc29((StepLength.Text), Local9C) Then
        Exit Sub
    End If
    LocalA4 = Int(Local9C)
    If Not undefs_Proc29((StepHeight.Text), Local9C) Then
        Exit Sub
    End If
    LocalA6 = Int(Local9C)
    If Not undefs_Proc29((NumSteps.Text), Local9C) Then
        Exit Sub
    End If
    LocalA8 = Int(Local9C)
    If Not undefs_Proc29((FirstStep.Text), Local9C) Then
        Exit Sub
    End If
    LocalAA = Int(Local9C)
    LocalB4 = Int(-(LocalA2 / 2))
    LocalB8 = Int(-(LocalA4 * LocalA8 / 2))
    LocalBC = Int(-((LocalA6 * LocalA8 - LocalAA) / 2))
    LocalB0 = Int(-((LocalA6 * LocalA8 + LocalAA) / 2))
    If LocalA2 <= 0 Or LocalA4 <= 0 Or LocalA6 <= 0 Or LocalA8 <= 0 Then
        Call MsgBox("You must use positive, non-zero values for Length, Width, Height, and Number of Steps.", 0&)
        Exit Sub
    End If
    If LocalA8 = 1 Then
        Call MsgBox("A 1-step Staircase is a cube. Use the cube brush.", 0&)
        Exit Sub
    End If
    If LocalA8 > 45 Then
        Call MsgBox("Sorry, you must have 45 or fewer steps.", 0&)
        Exit Sub
    End If
    For Local86 = 1 To LocalA8
        Local88 = Local88 + 1
        Call undefs_Proc1((Local88))
        gundefs_4.F0(Local88).FD4 = Local8C
        gundefs_4.F0(Local88).FD8 = "Rise"
        gundefs_4.F0(Local88).F30 = 4
        If Local86 = 1 Then
            Call undefs_Proc9(Local88, 4, LocalB4, LocalB8, LocalB0)
            Call undefs_Proc9(Local88, 3, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 2, LocalB4 + LocalA2, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 1, LocalB4 + LocalA2, LocalB8, LocalB0)
        Else
            Call undefs_Proc9(Local88, 4, LocalB4, LocalB8, LocalBC)
            Call undefs_Proc9(Local88, 3, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 2, LocalB4 + LocalA2, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 1, LocalB4 + LocalA2, LocalB8, LocalBC)
        End If
        LocalBC = LocalBC + LocalA6
        Local88 = Local88 + 1
        Call undefs_Proc1((Local88))
        gundefs_4.F0(Local88).FD4 = Local8C
        gundefs_4.F0(Local88).FD8 = "Step"
        gundefs_4.F0(Local88).F30 = 4
        Call undefs_Proc9(Local88, 4, LocalB4, LocalB8, LocalBC)
        Call undefs_Proc9(Local88, 3, LocalB4, LocalB8 + LocalA4, LocalBC)
        Call undefs_Proc9(Local88, 2, LocalB4 + LocalA2, LocalB8 + LocalA4, LocalBC)
        Call undefs_Proc9(Local88, 1, LocalB4 + LocalA2, LocalB8, LocalBC)
        LocalB8 = LocalB8 + LocalA4
    Next Local86
    Local88 = Local88 + 1
    Call undefs_Proc1((Local88))
    gundefs_4.F0(Local88).FD4 = Local8C
    gundefs_4.F0(Local88).FD8 = "Back"
    gundefs_4.F0(Local88).F30 = 4
    LocalBC = LocalBC - LocalA6
    Call undefs_Proc9(Local88, 1, LocalB4, LocalB8, LocalB0)
    Call undefs_Proc9(Local88, 2, LocalB4, LocalB8, LocalBC + LocalA6)
    Call undefs_Proc9(Local88, 3, LocalB4 + LocalA2, LocalB8, LocalBC + LocalA6)
    Call undefs_Proc9(Local88, 4, LocalB4 + LocalA2, LocalB8, LocalB0)
    Local88 = Local88 + 1
    Call undefs_Proc1((Local88))
    gundefs_4.F0(Local88).FD4 = Local8C
    gundefs_4.F0(Local88).FD8 = "Base"
    gundefs_4.F0(Local88).F30 = 4
    Call undefs_Proc9(Local88, 1, LocalB4, LocalB8, LocalB0)
    Call undefs_Proc9(Local88, 2, LocalB4 + LocalA2, LocalB8, LocalB0)
    Call undefs_Proc9(Local88, 3, LocalB4 + LocalA2, LocalB8 - LocalA4 * NumSteps.Text, LocalB0)
    Call undefs_Proc9(Local88, 4, LocalB4, LocalB8 - LocalA4 * NumSteps.Text, LocalB0)
    LocalB4 = Int(-(LocalA2 / 2))
    LocalB8 = Int(-(LocalA4 * LocalA8 / 2))
    LocalBC = Int(-((LocalA6 * LocalA8 - LocalAA) / 2))
    For Local86 = 1 To CInt(NumSteps.Text)
        Local88 = Local88 + 1
        Call undefs_Proc1((Local88))
        gundefs_4.F0(Local88).FD4 = Local8C
        gundefs_4.F0(Local88).FD8 = "Side"
        gundefs_4.F0(Local88).F30 = 4
        If Local86 = 1 Then
            Call undefs_Proc9(Local88, 1, LocalB4, LocalB8, LocalB0)
            Call undefs_Proc9(Local88, 2, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 3, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 4, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalB0)
        Else
            Call undefs_Proc9(Local88, 1, LocalB4, LocalB8, LocalBC)
            Call undefs_Proc9(Local88, 2, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 3, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 4, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC)
        End If
        LocalBC = LocalBC + LocalA6
        LocalB8 = LocalB8 + LocalA4
    Next Local86
    LocalB4 = Int(LocalA2 / 2)
    LocalB8 = Int(-(LocalA4 * LocalA8 / 2))
    LocalBC = Int(-((LocalA6 * LocalA8 - LocalAA) / 2))
    For Local86 = 1 To CInt(NumSteps.Text)
        Local88 = Local88 + 1
        Call undefs_Proc1((Local88))
        gundefs_4.F0(Local88).FD4 = Local8C
        gundefs_4.F0(Local88).FD8 = "Side"
        gundefs_4.F0(Local88).F30 = 4
        If Local86 = 1 Then
            Call undefs_Proc9(Local88, 4, LocalB4, LocalB8, LocalB0)
            Call undefs_Proc9(Local88, 3, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 2, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 1, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalB0)
        Else
            Call undefs_Proc9(Local88, 4, LocalB4, LocalB8, LocalBC)
            Call undefs_Proc9(Local88, 3, LocalB4, LocalB8, LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 2, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC + LocalA6)
            Call undefs_Proc9(Local88, 1, LocalB4, (Int(LocalA4 * NumSteps.Text / 2)), LocalBC)
        End If
        LocalBC = LocalBC + LocalA6
        LocalB8 = LocalB8 + LocalA4
    Next Local86
    gundefs_4.FD7B4 = Local88
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Stair"
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildStair", 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Help_Click()
    Call UNMAIN_Proc2(152)
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub FirstStep_GotFocus()
    Call undefs_Proc35(FirstStep)
End Sub

Private Sub StepLength_GotFocus()
    Call undefs_Proc35(StepLength)
End Sub

Private Sub StepHeight_GotFocus()
    Call undefs_Proc35(StepHeight)
End Sub

Private Sub StepWidth_GotFocus()
    Call undefs_Proc35(StepWidth)
End Sub

Private Sub NumSteps_GotFocus()
    Call undefs_Proc35(NumSteps)
End Sub

Private Sub Group_GotFocus()
    Call undefs_Proc35(Group)
End Sub

