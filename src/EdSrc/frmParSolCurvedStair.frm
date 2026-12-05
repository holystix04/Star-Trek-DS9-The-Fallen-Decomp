VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolCurvedStair 
   Caption         =   "Build a Curved Stair"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmParSolCurvedStair.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   151
   ClientHeight    =   6450
   ClientLeft      =   7170
   ClientTop       =   1875
   ClientWidth     =   2970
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
   Begin VB.CheckBox chkAlignSide 
      Caption         =   "Align to Side"
      Height          =   252
      Left            =   720
      Top             =   2400
      Width           =   1812
      TabIndex        =   11
      Value           =   1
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
   Begin VB.CheckBox CCWSelect 
      Caption         =   "Counter Clockwise"
      Height          =   252
      Left            =   720
      Top             =   2160
      Width           =   2172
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
   Begin VB.TextBox FirstStep 
      BackColor       =   &H00FFFFFF&
      Height          =   288
      Left            =   1440
      Top             =   2880
      Width           =   1452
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
      Height          =   1935
      Left            =   120
      Top             =   120
      Width           =   2775
      TabIndex        =   20
      _Version        =   65536
      _ExtentX        =   4895
      _ExtentY        =   3413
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
      Begin VB.Line Line34 
         X1              =   2400
         Y1              =   960
         X2              =   2400
         Y2              =   1560
      End
      Begin VB.Line Line2 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   1080
         X2              =   1440
         Y2              =   840
      End
      Begin VB.Line Line3 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   600
         X2              =   1800
         Y2              =   480
      End
      Begin VB.Line Line4 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   240
         X2              =   2400
         Y2              =   240
      End
      Begin VB.Line Line5 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   1080
         X2              =   600
         Y2              =   1080
      End
      Begin VB.Line Line6 
         BorderColor     =   &H0000FFFF&
         X1              =   600
         Y1              =   1080
         X2              =   600
         Y2              =   1320
      End
      Begin VB.Line Line7 
         BorderColor     =   &H0000FFFF&
         X1              =   600
         Y1              =   1320
         X2              =   1200
         Y2              =   1320
      End
      Begin VB.Line Line8 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   1080
         X2              =   1200
         Y2              =   1320
      End
      Begin VB.Line Line11 
         BorderColor     =   &H0000FFFF&
         X1              =   1200
         Y1              =   1320
         X2              =   1440
         Y2              =   1080
      End
      Begin VB.Line Line12 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   1080
         X2              =   1800
         Y2              =   960
      End
      Begin VB.Line Line13 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   960
         X2              =   2400
         Y2              =   960
      End
      Begin VB.Line Line14 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   240
         X2              =   1800
         Y2              =   480
      End
      Begin VB.Line Line15 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   600
         X2              =   1440
         Y2              =   840
      End
      Begin VB.Line Line16 
         BorderColor     =   &H0000FFFF&
         X1              =   2400
         Y1              =   240
         X2              =   2400
         Y2              =   960
      End
      Begin VB.Line Line1 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   840
         X2              =   960
         Y2              =   720
      End
      Begin VB.Line Line9 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   600
         X2              =   960
         Y2              =   480
      End
      Begin VB.Line Line10 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   480
         X2              =   1680
         Y2              =   240
      End
      Begin VB.Line Line17 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   720
         X2              =   600
         Y2              =   1080
      End
      Begin VB.Line Line18 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   480
         X2              =   960
         Y2              =   720
      End
      Begin VB.Line Line19 
         BorderColor     =   &H0000FFFF&
         X1              =   1680
         Y1              =   240
         X2              =   960
         Y2              =   480
      End
      Begin VB.Line Line20 
         BorderColor     =   &H0000FFFF&
         X1              =   1680
         Y1              =   120
         X2              =   1680
         Y2              =   240
      End
      Begin VB.Line Line21 
         BorderColor     =   &H0000FFFF&
         X1              =   1680
         Y1              =   120
         X2              =   1800
         Y2              =   240
      End
      Begin VB.Line Line22 
         BorderColor     =   &H0000FFFF&
         X1              =   2400
         Y1              =   240
         X2              =   2280
         Y2              =   120
      End
      Begin VB.Line Line23 
         BorderColor     =   &H0000FFFF&
         X1              =   2280
         Y1              =   120
         X2              =   1680
         Y2              =   120
      End
      Begin VB.Line Line24 
         BorderColor     =   &H0000FFFF&
         X1              =   1440
         Y1              =   840
         X2              =   1440
         Y2              =   1080
      End
      Begin VB.Line Line25 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   480
         X2              =   1800
         Y2              =   960
      End
      Begin VB.Line Line29 
         X1              =   480
         Y1              =   1080
         X2              =   600
         Y2              =   1080
      End
      Begin VB.Line Line30 
         X1              =   480
         Y1              =   1320
         X2              =   480
         Y2              =   1080
      End
      Begin VB.Line Line31 
         X1              =   480
         Y1              =   1320
         X2              =   600
         Y2              =   1320
      End
      Begin VB.Label Label8 
         Caption         =   "Inner Radius"
         BackColor       =   &H00C0C0C0&
         Height          =   255
         Left            =   1320
         Top             =   1560
         Width           =   1215
         TabIndex        =   23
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
         Caption         =   "Step Height"
         Height          =   495
         Left            =   120
         Top             =   600
         Width           =   495
         TabIndex        =   22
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
      Begin VB.Line Line27 
         X1              =   2400
         Y1              =   1560
         X2              =   1200
         Y2              =   1560
      End
      Begin VB.Label Label1 
         Caption         =   "Step Width"
         BackColor       =   &H00808080&
         ForeColor       =   &H80000008&
         Height          =   255
         Left            =   360
         Top             =   1440
         Width           =   975
         TabIndex        =   21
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
         Appearance      =   0
      End
      Begin VB.Line Line28 
         X1              =   600
         Y1              =   1320
         X2              =   600
         Y2              =   1440
      End
      Begin VB.Line Line32 
         X1              =   600
         Y1              =   1440
         X2              =   1200
         Y2              =   1440
      End
      Begin VB.Line Line33 
         X1              =   1200
         Y1              =   1320
         X2              =   1200
         Y2              =   1560
      End
   End
   Begin VB.CommandButton Help 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   1200
      Top             =   6000
      Width           =   735
      TabIndex        =   8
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
   Begin VB.TextBox StepWidth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3960
      Width           =   1455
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
   Begin VB.TextBox Group 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   5040
      Width           =   1455
      Text            =   "CStair"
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
   Begin VB.TextBox NumSteps 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   4680
      Width           =   1455
      Text            =   "4"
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
   Begin VB.TextBox CurveAngle 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   4320
      Width           =   1455
      Text            =   "90"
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
   Begin VB.TextBox InnerRad 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3600
      Width           =   1455
      Text            =   "256-16"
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
   Begin VB.TextBox StepHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3240
      Width           =   1455
      Text            =   "16"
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
   Begin VB.CommandButton Close 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   2040
      Top             =   6000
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
      Appearance      =   0
   End
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      BackColor       =   &H80000005&
      Height          =   372
      Left            =   120
      Top             =   6000
      Width           =   972
      TabIndex        =   7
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
   Begin VB.Label Label9 
      Caption         =   "Add to First Step"
      Height          =   252
      Left            =   120
      Top             =   2880
      Width           =   1212
      TabIndex        =   24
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
      Top             =   5640
      Width           =   732
      Visible         =   0   'False
      TabIndex        =   19
      Alignment       =   2
      Appearance      =   0
   End
   Begin VB.Label Label11 
      Caption         =   "Step Width"
      Height          =   252
      Left            =   120
      Top             =   3960
      Width           =   1212
      TabIndex        =   18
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
   Begin VB.Label Label7 
      Caption         =   "Item Names are: Step, Rise, Side, Base, Back"
      Height          =   492
      Left            =   480
      Top             =   5400
      Width           =   2292
      TabIndex        =   17
      Alignment       =   2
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
      Caption         =   "Group Name"
      Height          =   252
      Left            =   240
      Top             =   5040
      Width           =   1092
      TabIndex        =   16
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
   Begin VB.Label Label5 
      Caption         =   "Angle of Curve"
      Height          =   252
      Left            =   240
      Top             =   4320
      Width           =   1092
      TabIndex        =   15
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
   Begin VB.Label Label4 
      Caption         =   "Number of Steps"
      Height          =   252
      Left            =   120
      Top             =   4680
      Width           =   1212
      TabIndex        =   14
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
   Begin VB.Label Label3 
      Caption         =   "Inner Radius"
      Height          =   252
      Left            =   120
      Top             =   3600
      Width           =   1212
      TabIndex        =   13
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
   Begin VB.Label Label2 
      Caption         =   "Step Height"
      Height          =   252
      Left            =   240
      Top             =   3240
      Width           =   1092
      TabIndex        =   12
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
End
Attribute VB_Name = "frmParSolCurvedStair"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local86 As Integer
    Dim Local8C As String
    Dim Unused90 As Long
    Dim Local92 As Integer
    Dim Unused98 As Long
    Dim LocalA8 As Variant
    Dim LocalB0 As Double
    Dim LocalB4 As Single
    Dim LocalCCA(4) As Integer
    Dim LocalCE As Integer
    Dim LocalD0 As Integer
    Dim LocalD2 As Integer
    Dim LocalD4 As Integer
    Dim LocalD6 As Integer
    Dim LocalE8F As Variant
    Dim LocalF8N As Variant
    Dim Local108L As Variant
    Dim Local118E As Variant
    Dim Local128L As Variant
    Dim Local12C As Single
    Dim Local130 As Single
    Dim Local134 As Single
    Dim Local138 As Single
    Call undefs_Proc22("CurvedStair")
    Local8C = UCase$(Local8C)
    If Not undefs_Proc29((InnerRad.Text), LocalB0) Then
        Exit Sub
    End If
    LocalCE = Int(LocalB0)
    If Not undefs_Proc29((StepWidth.Text), LocalB0) Then
        Exit Sub
    End If
    LocalD0 = Int(LocalB0) + LocalCE
    If Not undefs_Proc29((StepHeight.Text), LocalB0) Then
        Exit Sub
    End If
    LocalD2 = Int(LocalB0)
    If Not undefs_Proc29((NumSteps.Text), LocalB0) Then
        Exit Sub
    End If
    LocalD4 = Int(LocalB0)
    If Not undefs_Proc29((CurveAngle.Text), LocalB0) Then
        Exit Sub
    End If
    LocalB4 = LocalB0
    If Not undefs_Proc29((FirstStep.Text), LocalB0) Then
        Exit Sub
    End If
    LocalD6 = LocalB0
    If Me.CCWSelect.Value = 0 Then
        LocalCCA(1&) = 1
        LocalCCA(2&) = 2
        LocalCCA(3&) = 3
        LocalCCA(4&) = 4
    Else
        LocalCCA(1&) = 4
        LocalCCA(2&) = 3
        LocalCCA(3&) = 2
        LocalCCA(4&) = 1
    End If
    If LocalB4 > 360 Then
        Call MsgBox("Use Spiral Staircase for 360 degree or greater angles.", 0&)
        Exit Sub
    End If
    If LocalD6 < 0 Then
        Call MsgBox("FirstStep must be zero(0) or greater.", 0&)
        Exit Sub
    End If
    If LocalCE <= 0 Or LocalD0 <= 0 Or LocalD2 <= 0 Or LocalD0 <= LocalCE Or LocalD4 <= 0 Then
        Call MsgBox("All Values must be greater than 0.", 0&)
        Exit Sub
    End If
    LocalA8 = 4 * Atn(1)
    If Me.CCWSelect.Value = 1 Then
        LocalF8N = -(2 * LocalA8 / (360 / LocalB4) / LocalD4)
    Else
        LocalF8N = 2 * LocalA8 / (360 / LocalB4) / LocalD4
    End If
    Local128L = LocalF8N / 2
    If Me.chkAlignSide.Value = 1 Then
        LocalCE = 1 / (Cos(Local128L) / LocalCE)
        LocalD0 = 1 / (Cos(Local128L) / LocalD0)
    End If
    LocalE8F = 0
    Local12C = 0
    Local130 = 0
    Local134 = Int(-((LocalD2 * LocalD4 + LocalD6) / 2))
    Local92 = 0
    Local134 = Int(-((LocalD2 * LocalD4 + LocalD6) / 2)) + LocalD2
    Local138 = Int(-((LocalD2 * LocalD4 + LocalD6) / 2)) - LocalD6
    For Local86 = 1 To LocalD4
        Local92 = Local92 + 1
        Call undefs_Proc1((Local92))
        gundefs_4.F0(Local92).FD4 = Local8C
        gundefs_4.F0(Local92).FD8 = "Step"
        gundefs_4.F0(Local92).F30 = 4
        Local12C = LocalCE * Cos(LocalE8F)
        Local130 = LocalCE * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local134)
        Local12C = LocalCE * Cos(LocalE8F + LocalF8N)
        Local130 = LocalCE * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local134)
        Local12C = LocalD0 * Cos(LocalE8F + LocalF8N)
        Local130 = LocalD0 * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local134)
        Local12C = LocalD0 * Cos(LocalE8F)
        Local130 = LocalD0 * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local134)
        Local92 = Local92 + 1
        Call undefs_Proc1((Local92))
        gundefs_4.F0(Local92).FD4 = Local8C
        gundefs_4.F0(Local92).FD8 = "Base"
        gundefs_4.F0(Local92).F30 = 4
        Local12C = LocalCE * Cos(LocalE8F)
        Local130 = LocalCE * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local138)
        Local12C = LocalCE * Cos(LocalE8F + LocalF8N)
        Local130 = LocalCE * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local138)
        Local12C = LocalD0 * Cos(LocalE8F + LocalF8N)
        Local130 = LocalD0 * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local138)
        Local12C = LocalD0 * Cos(LocalE8F)
        Local130 = LocalD0 * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local138)
        Local92 = Local92 + 1
        Call undefs_Proc1((Local92))
        gundefs_4.F0(Local92).FD4 = Local8C
        gundefs_4.F0(Local92).FD8 = "Rise"
        gundefs_4.F0(Local92).F30 = 4
        If Local86 = 1 Then
            Local12C = LocalCE * Cos(LocalE8F)
            Local130 = LocalCE * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local134)
            Local12C = LocalCE * Cos(LocalE8F)
            Local130 = LocalCE * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local138)
            Local12C = LocalD0 * Cos(LocalE8F)
            Local130 = LocalD0 * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local138)
            Local12C = LocalD0 * Cos(LocalE8F)
            Local130 = LocalD0 * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local134)
        Else
            Local12C = LocalCE * Cos(LocalE8F)
            Local130 = LocalCE * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local134)
            Local12C = LocalCE * Cos(LocalE8F)
            Local130 = LocalCE * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local134 - LocalD2)
            Local12C = LocalD0 * Cos(LocalE8F)
            Local130 = LocalD0 * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local134 - LocalD2)
            Local12C = LocalD0 * Cos(LocalE8F)
            Local130 = LocalD0 * Sin(LocalE8F)
            Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local134)
        End If
        Local92 = Local92 + 1
        Call undefs_Proc1((Local92))
        gundefs_4.F0(Local92).FD4 = Local8C
        gundefs_4.F0(Local92).FD8 = "Side"
        gundefs_4.F0(Local92).F30 = 4
        Local12C = LocalCE * Cos(LocalE8F)
        Local130 = LocalCE * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local134)
        Local12C = LocalCE * Cos(LocalE8F + LocalF8N)
        Local130 = LocalCE * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local134)
        Local12C = LocalCE * Cos(LocalE8F + LocalF8N)
        Local130 = LocalCE * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local138)
        Local12C = LocalCE * Cos(LocalE8F)
        Local130 = LocalCE * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local138)
        Local92 = Local92 + 1
        Call undefs_Proc1((Local92))
        gundefs_4.F0(Local92).FD4 = Local8C
        gundefs_4.F0(Local92).FD8 = "Side"
        gundefs_4.F0(Local92).F30 = 4
        Local12C = LocalD0 * Cos(LocalE8F)
        Local130 = LocalD0 * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local134)
        Local12C = LocalD0 * Cos(LocalE8F + LocalF8N)
        Local130 = LocalD0 * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local134)
        Local12C = LocalD0 * Cos(LocalE8F + LocalF8N)
        Local130 = LocalD0 * Sin(LocalE8F + LocalF8N)
        Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local138)
        Local12C = LocalD0 * Cos(LocalE8F)
        Local130 = LocalD0 * Sin(LocalE8F)
        Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local138)
        LocalE8F = LocalE8F + LocalF8N
        Local134 = Local134 + LocalD2
    Next Local86
    Local92 = Local92 + 1
    Call undefs_Proc1((Local92))
    gundefs_4.F0(Local92).FD4 = Local8C
    gundefs_4.F0(Local92).FD8 = "Back"
    gundefs_4.F0(Local92).F30 = 4
    Local12C = LocalCE * Cos(LocalE8F)
    Local130 = LocalCE * Sin(LocalE8F)
    Call undefs_Proc9(Local92, LocalCCA(1&), Local12C, Local130, Local134 - LocalD2)
    Local12C = LocalD0 * Cos(LocalE8F)
    Local130 = LocalD0 * Sin(LocalE8F)
    Call undefs_Proc9(Local92, LocalCCA(2&), Local12C, Local130, Local134 - LocalD2)
    Local12C = LocalD0 * Cos(LocalE8F)
    Local130 = LocalD0 * Sin(LocalE8F)
    Call undefs_Proc9(Local92, LocalCCA(3&), Local12C, Local130, Local138)
    Local12C = LocalCE * Cos(LocalE8F)
    Local130 = LocalCE * Sin(LocalE8F)
    Call undefs_Proc9(Local92, LocalCCA(4&), Local12C, Local130, Local138)
    gundefs_4.FD7B4 = Local92
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Curved Stair"
End Sub

Private Sub Close_Click()
    frmParSolCurvedStair.Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildCurvedStair", 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Help_Click()
    Call UNMAIN_Proc2(151)
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub FirstStep_GotFocus()
    Call undefs_Proc35(FirstStep)
End Sub

Private Sub StepHeight_GotFocus()
    Call undefs_Proc35(StepHeight)
End Sub

Private Sub InnerRad_GotFocus()
    Call undefs_Proc35(InnerRad)
End Sub

Private Sub StepWidth_GotFocus()
    Call undefs_Proc35(StepWidth)
End Sub

Private Sub CurveAngle_GotFocus()
    Call undefs_Proc35(CurveAngle)
End Sub

Private Sub NumSteps_GotFocus()
    Call undefs_Proc35(NumSteps)
End Sub

Private Sub Group_GotFocus()
    Call undefs_Proc35(Group)
End Sub

