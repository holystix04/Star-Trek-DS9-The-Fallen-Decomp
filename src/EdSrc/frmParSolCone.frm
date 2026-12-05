VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolCone 
   Caption         =   "Build a Cone/Spire"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmParSolCone.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   150
   ClientHeight    =   6795
   ClientLeft      =   1695
   ClientTop       =   1200
   ClientWidth     =   2850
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
      Left            =   120
      Top             =   3120
      Width           =   1572
      TabIndex        =   12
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
   Begin Threed.SSPanel SSPanel1 
      Height          =   2535
      Left            =   120
      Top             =   120
      Width           =   2655
      TabIndex        =   21
      _Version        =   65536
      _ExtentX        =   4683
      _ExtentY        =   4471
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
      Begin VB.Line Line8 
         X1              =   720
         Y1              =   1560
         X2              =   720
         Y2              =   1920
      End
      Begin VB.Line Line9 
         X1              =   1320
         Y1              =   1920
         X2              =   720
         Y2              =   1920
      End
      Begin VB.Line Line10 
         X1              =   1320
         Y1              =   1560
         X2              =   1320
         Y2              =   2040
      End
      Begin VB.Line Line11 
         X1              =   2400
         Y1              =   1560
         X2              =   2400
         Y2              =   2040
      End
      Begin VB.Line Line12 
         X1              =   1320
         Y1              =   2040
         X2              =   2400
         Y2              =   2040
      End
      Begin VB.Line Line14 
         X1              =   120
         Y1              =   1560
         X2              =   240
         Y2              =   1560
      End
      Begin VB.Line Line15 
         X1              =   120
         Y1              =   1560
         X2              =   120
         Y2              =   120
      End
      Begin VB.Line Line16 
         X1              =   120
         Y1              =   120
         X2              =   1200
         Y2              =   120
      End
      Begin VB.Line Line17 
         X1              =   1440
         Y1              =   120
         X2              =   1920
         Y2              =   120
      End
      Begin VB.Line Line18 
         X1              =   1920
         Y1              =   960
         X2              =   1800
         Y2              =   960
      End
      Begin VB.Line Line19 
         X1              =   1920
         Y1              =   120
         X2              =   1920
         Y2              =   960
      End
      Begin VB.Label Label1 
         Caption         =   "Cap Height"
         BackColor       =   &H00C0C0C0&
         Height          =   495
         Left            =   2040
         Top             =   120
         Width           =   615
         TabIndex        =   25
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
         Caption         =   "Outer Radius"
         BackColor       =   &H00C0C0C0&
         Height          =   255
         Left            =   1320
         Top             =   2160
         Width           =   1215
         TabIndex        =   24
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
      Begin VB.Label Label3 
         Caption         =   "Inner Radius"
         BackColor       =   &H00C0C0C0&
         Height          =   255
         Left            =   240
         Top             =   2040
         Width           =   1095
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
      Begin VB.Label Label4 
         Caption         =   "Height"
         BackColor       =   &H00C0C0C0&
         Height          =   255
         Left            =   240
         Top             =   600
         Width           =   615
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
      Begin VB.Shape Shape1 
         BorderColor     =   &H0000FFFF&
         Height          =   495
         Left            =   240
         Top             =   1320
         Width           =   2175
         Shape           =   2
      End
      Begin VB.Shape Shape2 
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   720
         Top             =   1440
         Width           =   1215
         Shape           =   2
      End
      Begin VB.Shape Shape3 
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   960
         Top             =   840
         Width           =   735
         Shape           =   2
      End
      Begin VB.Line Line7 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   960
         X2              =   1680
         Y2              =   960
      End
      Begin VB.Line Line1 
         BorderColor     =   &H0000FFFF&
         X1              =   1320
         Y1              =   120
         X2              =   240
         Y2              =   1560
      End
      Begin VB.Line Line2 
         BorderColor     =   &H0000FFFF&
         X1              =   1320
         Y1              =   120
         X2              =   2400
         Y2              =   1560
      End
      Begin VB.Line Line20 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1560
         X2              =   1920
         Y2              =   1560
      End
      Begin VB.Line Line4 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1560
         X2              =   960
         Y2              =   960
      End
      Begin VB.Line Line5 
         BorderColor     =   &H0000FFFF&
         X1              =   1680
         Y1              =   960
         X2              =   1920
         Y2              =   1560
      End
      Begin VB.Line Line21 
         BorderColor     =   &H0000FFFF&
         X1              =   960
         Y1              =   960
         X2              =   1320
         Y2              =   120
      End
      Begin VB.Line Line22 
         BorderColor     =   &H0000FFFF&
         X1              =   1680
         Y1              =   960
         X2              =   1320
         Y2              =   120
      End
      Begin VB.Line Line3 
         BorderColor     =   &H0000FFFF&
         X1              =   720
         Y1              =   1560
         X2              =   240
         Y2              =   1560
      End
      Begin VB.Line Line6 
         BorderColor     =   &H0000FFFF&
         X1              =   2400
         Y1              =   1560
         X2              =   1920
         Y2              =   1560
      End
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   1080
      Top             =   6360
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
   Begin VB.TextBox Group 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   5400
      Width           =   1455
      Text            =   "Cone"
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
   Begin VB.OptionButton optCapped 
      Caption         =   "Capped"
      Height          =   255
      Left            =   1920
      Top             =   2760
      Width           =   975
      TabIndex        =   11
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
   Begin VB.OptionButton optHollow 
      Caption         =   "Hollow"
      Height          =   255
      Left            =   960
      Top             =   2760
      Width           =   855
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
   Begin VB.OptionButton optSolid 
      Caption         =   "Solid"
      Height          =   255
      Left            =   120
      Top             =   2760
      Width           =   735
      TabIndex        =   9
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
   Begin VB.CommandButton Command3 
      Caption         =   "&Close"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   1800
      Top             =   6360
      Width           =   855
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
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   120
      Top             =   6360
      Width           =   855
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
   Begin VB.TextBox txtSides 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   4920
      Width           =   1455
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
   Begin VB.TextBox txtCapHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   3840
      Width           =   1455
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
   Begin VB.TextBox txtOuterRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   4200
      Width           =   1455
      Text            =   "512"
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
   Begin VB.TextBox txtInnerRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   4560
      Width           =   1455
      Text            =   "512-16"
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
   Begin VB.TextBox txtHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   3480
      Width           =   1455
      Text            =   "512"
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
   Begin VB.Label Trigger 
      Caption         =   "Trigger"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   2040
      Top             =   6000
      Width           =   612
      Visible         =   0   'False
      TabIndex        =   20
      Appearance      =   0
   End
   Begin VB.Label Label11 
      Caption         =   "Item Names are: Outer, Base, Inner, Cap"
      BackColor       =   &H00C0C0C0&
      Height          =   492
      Left            =   360
      Top             =   5760
      Width           =   2292
      TabIndex        =   19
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
   Begin VB.Label Label10 
      Caption         =   "Group Name"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   120
      Top             =   5400
      Width           =   972
      TabIndex        =   18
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
      Appearance      =   0
   End
   Begin VB.Label Label9 
      Caption         =   "Sides"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   252
      Left            =   600
      Top             =   4920
      Width           =   492
      TabIndex        =   17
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
      Caption         =   "Inner Radius"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   252
      Left            =   120
      Top             =   4560
      Width           =   972
      TabIndex        =   16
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
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   252
      Left            =   600
      Top             =   3480
      Width           =   492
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
   Begin VB.Label Label6 
      Caption         =   "Cap Height"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   252
      Left            =   240
      Top             =   3840
      Width           =   852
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
   Begin VB.Label Label5 
      Caption         =   "Outer Radius"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   252
      Left            =   120
      Top             =   4200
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
End
Attribute VB_Name = "frmParSolCone"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local94K As Variant
    Dim LocalA4O As Variant
    Dim LocalB4K As Variant
    Dim LocalB6 As Integer
    Dim LocalB8 As Integer
    Dim LocalBA As Integer
    Dim LocalC0B As String
    Dim LocalD0N As Variant
    Dim LocalE0N As Variant
    Dim LocalF0 As Variant
    Dim Local100D As Variant
    Dim Local110L As Variant
    Dim Local120B As Variant
    Dim Local130N As Variant
    Dim Local140E As Variant
    Dim Local148 As Double
    Dim Local158O As Variant
    Dim Local15A As Integer
    Dim Local15C As Integer
    Dim Local15E As Integer
    Dim Local160 As Integer
    Dim Local162 As Integer
    Dim Local174G As Variant
    Dim Local178 As Single
    Dim Local17C As Single
    Dim Local180 As Single
    Call undefs_Proc22("Cone")
    If Not undefs_Proc29((txtOuterRadius.Text), Local148) Then
        Exit Sub
    End If
    Local94K = Int(Local148)
    If Not undefs_Proc29((txtInnerRadius.Text), Local148) Then
        Exit Sub
    End If
    LocalA4O = Int(Local148)
    If Not undefs_Proc29((txtHeight.Text), Local148) Then
        Exit Sub
    End If
    LocalB4K = Int(Local148)
    If Not undefs_Proc29((txtCapHeight.Text), Local148) Then
        Exit Sub
    End If
    LocalBA = Int(Local148)
    If Not undefs_Proc29((txtSides.Text), Local148) Then
        Exit Sub
    End If
    LocalB6 = Int(Local148)
    LocalC0B = UCase$(frmParSolCone.Group.Text)
    LocalE0N = CInt(frmParSolCone.optSolid.Value)
    LocalD0N = CInt(frmParSolCone.optHollow.Value)
    LocalF0 = CInt(frmParSolCone.optCapped.Value)
    If LocalE0N And LocalB6 > 210 Then
        Call MsgBox("Number of Sides Cannot exceed 210 on Solid Cone.", 0&)
        Exit Sub
    End If
    If LocalD0N And LocalB6 > 80 Then
        Call MsgBox("Number of Sides Cannot exceed 80 on Hollow Cone.", 0&)
        Exit Sub
    End If
    If LocalF0 And LocalB6 > 50 Then
        Call MsgBox("Number of Sides Cannot exceed 70 on Capped Cone.", 0&)
        Exit Sub
    End If
    If Local94K <= 0 Or LocalB4K <= 0 Or LocalB6 <= 0 Then
        Call MsgBox("Please use positive numbers greater than 0.", 0&)
        Exit Sub
    End If
    If (LocalD0N Or LocalF0) And LocalA4O >= Local94K Then
        Call MsgBox("Outer Radius must be larger than Inner Radius.", 0&)
        Exit Sub
    End If
    If (LocalD0N Or LocalF0) And LocalA4O <= 0 Then
        Call MsgBox("Inner Radius Must be Larger than 0.", 0&)
        Exit Sub
    End If
    If (LocalD0N Or LocalF0) And LocalBA <= 0 Then
        Call MsgBox("Cap Height Must be Larger than 0.", 0&)
        Exit Sub
    End If
    If (LocalD0N Or LocalF0) And LocalBA >= LocalB4K Then
        Call MsgBox("Cap Height must be smaller than the Cone Height", 0&)
        Exit Sub
    End If
    Local160 = 0
    Local174G = 4 * Atn(1)
    Local110L = 2 * Local174G / LocalB6
    Local130N = Local110L / 2
    Local140E = Local110L / 2
    If Me.chkAlignSide.Value = 1 Then
        LocalA4O = 1 / (Cos(Local140E) / LocalA4O)
        Local94K = 1 / (Cos(Local140E) / Local94K)
    End If
    Local178 = Local94K
    Local17C = 0
    Local180 = -LocalB4K / 2
    Local100D = Local130N
    Local162 = 0
    For Local158O = 1 To LocalB6
        Local178 = Local94K * Cos(Local100D)
        Local17C = Local94K * Sin(Local100D)
        Local160 = Local160 + 1
        Call undefs_Proc1((Local160))
        gundefs_4.F0(Local160).FD4 = LocalC0B
        gundefs_4.F0(Local160).FD8 = "Outer"
        gundefs_4.F0(Local160).F30 = 3
        If Local158O < LocalB6 Then
            Local120B = Local100D + Local110L
        Else
            Local120B = Local130N
        End If
        Call undefs_Proc9(Local160, 3, Local178, Local17C, Local180)
        Local178 = 0
        Local17C = 0
        Local180 = LocalB4K / 2
        Call undefs_Proc9(Local160, 2, Local178, Local17C, Local180)
        Local178 = Local94K * Cos(Local120B)
        Local17C = Local94K * Sin(Local120B)
        Local180 = -LocalB4K / 2
        Call undefs_Proc9(Local160, 1, Local178, Local17C, Local180)
        Local100D = Local100D + Local110L
    Next Local158O
    If LocalE0N Then
        If LocalB6 > 12 Then
            Local15C = LocalB6
            Local15E = 6
            Do While Local15C > 0
                Local160 = Local160 + 1
                Call undefs_Proc1((Local160))
                gundefs_4.F0(Local160).FD4 = LocalC0B
                gundefs_4.F0(Local160).FD8 = "Base"
                If Local15C >= Local15E Then
                    Local15A = Local15E
                Else
                    Local15A = Local15C + 1
                End If
                Local162 = Local15A + 1
                gundefs_4.F0(Local160).F30 = Local162
                For Local158O = 1 To Local15A
                    Local178 = Local94K * Cos(Local100D)
                    Local17C = Local94K * Sin(Local100D)
                    Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                    Local162 = Local162 - 1
                    If Local158O < Local15A Then
                        Local100D = Local100D + Local110L
                    End If
                    If Local158O < Local15A Then
                        Local15C = Local15C - 1
                    End If
                Next Local158O
                Local178 = 0
                Local17C = 0
                Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                Local162 = Local162 - 1
            Loop
        End If
        If LocalB6 <= 12 Then
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Base"
            gundefs_4.F0(Local160).F30 = LocalB6
            Local162 = LocalB6 + 1
            For Local158O = 1 To LocalB6
                Local178 = Local94K * Cos(Local100D)
                Local17C = Local94K * Sin(Local100D)
                Local162 = Local162 - 1
                Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                If Local158O < LocalB6 Then
                    Local100D = Local100D + Local110L
                Else
                    Local100D = 0
                End If
            Next Local158O
        End If
    End If
    If LocalF0 Then
        LocalB8 = LocalA4O * (LocalBA / LocalB4K)
        For Local158O = 1 To LocalB6
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Inner"
            gundefs_4.F0(Local160).F30 = 4
            If Local158O < LocalB6 Then
                Local120B = Local100D + Local110L
            Else
                Local120B = Local130N
            End If
            Local178 = LocalA4O * Cos(Local100D)
            Local17C = LocalA4O * Sin(Local100D)
            Local180 = -LocalB4K / 2
            Call undefs_Proc9(Local160, 1, Local178, Local17C, Local180)
            Local178 = LocalB8 * Cos(Local100D)
            Local17C = LocalB8 * Sin(Local100D)
            Local180 = LocalB4K / 2 - LocalBA
            Call undefs_Proc9(Local160, 2, Local178, Local17C, Local180)
            Local178 = LocalB8 * Cos(Local120B)
            Local17C = LocalB8 * Sin(Local120B)
            Local180 = LocalB4K / 2 - LocalBA
            Call undefs_Proc9(Local160, 3, Local178, Local17C, Local180)
            Local178 = LocalA4O * Cos(Local120B)
            Local17C = LocalA4O * Sin(Local120B)
            Local180 = -LocalB4K / 2
            Call undefs_Proc9(Local160, 4, Local178, Local17C, Local180)
            Local100D = Local100D + Local110L
        Next Local158O
        If LocalB6 <= 12 Then
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Cap"
            gundefs_4.F0(Local160).F30 = LocalB6
            Local162 = LocalB6 + 1
            Local180 = LocalB4K / 2 - LocalBA
            For Local158O = 1 To LocalB6
                Local178 = LocalB8 * Cos(Local100D)
                Local17C = LocalB8 * Sin(Local100D)
                Local162 = Local162 - 1
                Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                Local100D = Local100D + Local110L
            Next Local158O
        End If
        If LocalB6 > 12 Then
            Local180 = LocalB4K / 2 - LocalBA
            Local15C = LocalB6
            Local15E = 6
            Do While Local15C > 0
                Local160 = Local160 + 1
                Call undefs_Proc1((Local160))
                gundefs_4.F0(Local160).FD4 = LocalC0B
                gundefs_4.F0(Local160).FD8 = "Cap"
                If Local15C >= Local15E Then
                    Local15A = Local15E
                Else
                    Local15A = Local15C + 1
                End If
                Local162 = Local15A + 1
                gundefs_4.F0(Local160).F30 = Local162
                For Local158O = 1 To Local15A
                    Local178 = LocalB8 * Cos(Local100D)
                    Local17C = LocalB8 * Sin(Local100D)
                    Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                    Local162 = Local162 - 1
                    If Local158O <> Local15A Then
                        Local100D = Local100D + Local110L
                    End If
                    If Local158O <> Local15A Then
                        Local15C = Local15C - 1
                    End If
                Next Local158O
                Local178 = 0
                Local17C = 0
                Call undefs_Proc9(Local160, Local162, Local178, Local17C, Local180)
                Local162 = Local162 - 1
            Loop
        End If
        For Local158O = 1 To LocalB6
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Bottom"
            gundefs_4.F0(Local160).F30 = 4
            Call undefs_Proc9(Local160, 1, gundefs_4.F0(Local158O).F34(3&).F0, gundefs_4.F0(Local158O).F34(3&).F4, gundefs_4.F0(Local158O).F34(3&).F8)
            Call undefs_Proc9(Local160, 2, gundefs_4.F0(Local158O + LocalB6).F34(1&).F0, gundefs_4.F0(Local158O + LocalB6).F34(1&).F4, gundefs_4.F0(Local158O + LocalB6).F34(1&).F8)
            Call undefs_Proc9(Local160, 3, gundefs_4.F0(Local158O + LocalB6).F34(4&).F0, gundefs_4.F0(Local158O + LocalB6).F34(4&).F4, gundefs_4.F0(Local158O + LocalB6).F34(4&).F8)
            Call undefs_Proc9(Local160, 4, gundefs_4.F0(Local158O).F34(1&).F0, gundefs_4.F0(Local158O).F34(1&).F4, gundefs_4.F0(Local158O).F34(1&).F8)
        Next Local158O
    End If
    If LocalD0N Then
        Local178 = LocalA4O * Cos(Local100D)
        Local17C = LocalA4O * Sin(Local100D)
        Local180 = -LocalB4K / 2
        For Local158O = 1 To LocalB6
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Inner"
            gundefs_4.F0(Local160).F30 = 3
            Call undefs_Proc9(Local160, 1, Local178, Local17C, Local180)
            Local178 = 0
            Local17C = 0
            Local180 = LocalB4K / 2 - LocalBA
            Call undefs_Proc9(Local160, 2, Local178, Local17C, Local180)
            Local178 = LocalA4O * Cos(Local100D + Local110L)
            Local17C = LocalA4O * Sin(Local100D + Local110L)
            Local180 = -LocalB4K / 2
            Call undefs_Proc9(Local160, 3, Local178, Local17C, Local180)
            Local100D = Local100D + Local110L
        Next Local158O
        For Local158O = 1 To LocalB6
            Local160 = Local160 + 1
            Call undefs_Proc1((Local160))
            gundefs_4.F0(Local160).FD4 = LocalC0B
            gundefs_4.F0(Local160).FD8 = "Bottom"
            gundefs_4.F0(Local160).F30 = 4
            Call undefs_Proc9(Local160, 1, gundefs_4.F0(Local158O).F34(3&).F0, gundefs_4.F0(Local158O).F34(3&).F4, gundefs_4.F0(Local158O).F34(3&).F8)
            Call undefs_Proc9(Local160, 2, gundefs_4.F0(Local158O + LocalB6).F34(1&).F0, gundefs_4.F0(Local158O + LocalB6).F34(1&).F4, gundefs_4.F0(Local158O + LocalB6).F34(1&).F8)
            Call undefs_Proc9(Local160, 3, gundefs_4.F0(Local158O + LocalB6).F34(3&).F0, gundefs_4.F0(Local158O + LocalB6).F34(3&).F4, gundefs_4.F0(Local158O + LocalB6).F34(3&).F8)
            Call undefs_Proc9(Local160, 4, gundefs_4.F0(Local158O).F34(1&).F0, gundefs_4.F0(Local158O).F34(1&).F4, gundefs_4.F0(Local158O).F34(1&).F8)
        Next Local158O
    End If
    gundefs_4.FD7B4 = Local160
    For Local160 = 1 To gundefs_4.FD7B4
        For Local158O = 1 To gundefs_4.F0(Local160).F30
        Next Local158O
    Next Local160
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built Cone"
End Sub

Private Sub Command1_Click()
    Call UNMAIN_Proc2(150)
End Sub

Private Sub Command3_Click()
    Hide
End Sub

Private Sub frmParSolCone_Proc3()
    Dim Local94F As Variant
    Dim LocalA4N As Variant
    Dim LocalA8 As Long
    Local94F = 8421504
    LocalA4N = 65535
    LocalA8 = 33023
    If optSolid.Value Then
        Line4.BorderColor = Local94F
        Line5.BorderColor = Local94F
        Line7.BorderColor = Local94F
        Line20.BorderColor = LocalA4N
        Line21.BorderColor = Local94F
        Line22.BorderColor = Local94F
        Shape2.BorderColor = Local94F
        Shape3.BorderColor = Local94F
    Else
        If optHollow.Value Then
            Line4.BorderColor = LocalA4N
            Line5.BorderColor = LocalA4N
            Line7.BorderColor = Local94F
            Line20.BorderColor = Local94F
            Line21.BorderColor = LocalA4N
            Line22.BorderColor = LocalA4N
            Shape2.BorderColor = LocalA8
            Shape3.BorderColor = Local94F
        Else
            If optCapped.Value Then
                Line4.BorderColor = LocalA4N
                Line5.BorderColor = LocalA4N
                Line7.BorderColor = LocalA4N
                Line20.BorderColor = Local94F
                Line21.BorderColor = Local94F
                Line22.BorderColor = Local94F
                Shape2.BorderColor = LocalA8
                Shape3.BorderColor = LocalA8
            End If
        End If
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildCone", 0
    frmParSolCone_Proc3
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub optCapped_Click()
    frmParSolCone_Proc3
End Sub

Private Sub optHollow_Click()
    frmParSolCone_Proc3
End Sub

Private Sub optSolid_Click()
    frmParSolCone_Proc3
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub txtHeight_GotFocus()
    Call undefs_Proc35(txtHeight)
End Sub

Private Sub txtCapHeight_GotFocus()
    Call undefs_Proc35(txtCapHeight)
End Sub

Private Sub txtOuterRadius_GotFocus()
    Call undefs_Proc35(txtOuterRadius)
End Sub

Private Sub txtInnerRadius_GotFocus()
    Call undefs_Proc35(txtInnerRadius)
End Sub

Private Sub txtSides_GotFocus()
    Call undefs_Proc35(txtSides)
End Sub

Private Sub Group_GotFocus()
    Call undefs_Proc35(Group)
End Sub

