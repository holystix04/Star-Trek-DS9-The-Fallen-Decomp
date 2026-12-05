VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolTube 
   Caption         =   "Build a Tube/Cyllinder"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmParSolTube.frx":0000
   LinkTopic       =   "Form2"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   156
   ClientHeight    =   5400
   ClientLeft      =   7650
   ClientTop       =   1620
   ClientWidth     =   2295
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
      Top             =   2160
      Width           =   1452
      TabIndex        =   10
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
   Begin VB.CommandButton Command1 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   840
      Top             =   4920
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
   Begin VB.TextBox txtTubeHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   2520
      Width           =   975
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
   Begin VB.TextBox txtInnerRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   3240
      Width           =   975
      Text            =   "512-16"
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
   Begin VB.TextBox txtOuterRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   2880
      Width           =   975
      Text            =   "512"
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
   Begin VB.TextBox txtSides 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   3600
      Width           =   975
      Text            =   "8"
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
   Begin VB.TextBox txtGroup 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1200
      Top             =   3960
      Width           =   975
      Text            =   "Tube"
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
   Begin VB.OptionButton optSolid 
      Caption         =   "Solid"
      Height          =   255
      Left            =   120
      Top             =   1800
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
   Begin VB.OptionButton optHollow 
      Caption         =   "Hollow"
      Height          =   255
      Left            =   1080
      Top             =   1800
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
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      Height          =   375
      Left            =   120
      Top             =   4920
      Width           =   615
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
      Left            =   1560
      Top             =   4920
      Width           =   615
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
   Begin Threed.SSPanel SSPanel1 
      Height          =   1575
      Left            =   120
      Top             =   120
      Width           =   2055
      TabIndex        =   18
      _Version        =   65536
      _ExtentX        =   3625
      _ExtentY        =   2778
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
         X1              =   240
         Y1              =   360
         X2              =   240
         Y2              =   1200
      End
      Begin VB.Line Line2 
         BorderColor     =   &H0000FFFF&
         X1              =   1800
         Y1              =   360
         X2              =   1800
         Y2              =   1200
      End
      Begin VB.Line Line3 
         BorderColor     =   &H0000FFFF&
         X1              =   480
         Y1              =   360
         X2              =   480
         Y2              =   1200
      End
      Begin VB.Line Line4 
         BorderColor     =   &H0000FFFF&
         X1              =   1560
         Y1              =   360
         X2              =   1560
         Y2              =   1200
      End
      Begin VB.Shape Shape4 
         BackColor       =   &H00C0C0C0&
         Height          =   495
         Left            =   240
         Top             =   720
         Width           =   1575
         BorderStyle     =   0
         BackStyle       =   1
      End
      Begin VB.Shape Shape5 
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   480
         Top             =   1080
         Width           =   1095
         Shape           =   2
      End
      Begin VB.Shape Shape6 
         BackColor       =   &H00C0C0C0&
         Height          =   255
         Left            =   480
         Top             =   960
         Width           =   1095
         BorderStyle     =   0
         BackStyle       =   1
      End
      Begin VB.Shape Shape3 
         BorderColor     =   &H000080FF&
         Height          =   495
         Left            =   240
         Top             =   120
         Width           =   1575
         Shape           =   2
      End
      Begin VB.Shape Shape2 
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   480
         Top             =   240
         Width           =   1095
         Shape           =   2
      End
      Begin VB.Shape Shape1 
         BorderColor     =   &H000080FF&
         Height          =   495
         Left            =   240
         Top             =   960
         Width           =   1575
         Shape           =   2
      End
   End
   Begin VB.Label Trigger 
      Caption         =   "Trigger"
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   252
      Left            =   1560
      Top             =   4680
      Width           =   612
      Visible         =   0   'False
      TabIndex        =   17
      Appearance      =   0
   End
   Begin VB.Label Label5 
      Caption         =   "Inner Radius"
      Height          =   252
      Left            =   120
      Top             =   3240
      Width           =   972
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
   Begin VB.Label Label6 
      Caption         =   "Outer Radius"
      Height          =   252
      Left            =   120
      Top             =   2880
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
      Height          =   252
      Left            =   600
      Top             =   2520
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
   Begin VB.Label Label9 
      Caption         =   "Sides"
      Height          =   252
      Left            =   600
      Top             =   3600
      Width           =   492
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
   Begin VB.Label Label10 
      Caption         =   "Group Name"
      Height          =   252
      Left            =   120
      Top             =   3960
      Width           =   972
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
   Begin VB.Label Label11 
      Caption         =   "Item Names are: Outer, Inner, Top, Base"
      Height          =   492
      Left            =   0
      Top             =   4320
      Width           =   2292
      TabIndex        =   11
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
Attribute VB_Name = "frmParSolTube"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local94 As Variant
    Dim LocalA4P As Variant
    Dim LocalB4 As Variant
    Dim LocalB6 As Integer
    Dim LocalBC As String
    Dim LocalCC As Variant
    Dim LocalDCH As Variant
    Dim LocalEC As Variant
    Dim LocalFCF As Variant
    Dim Local10CK As Variant
    Dim Local11C As Variant
    Dim Local12CC As Variant
    Dim Local134 As Double
    Dim Local136 As Integer
    Dim Local138 As Integer
    Dim Local13A As Integer
    Dim Local13C As Integer
    Dim Local13E As Integer
    Dim Local150O As Variant
    Dim Local154 As Single
    Dim Local158 As Single
    Dim Local15C As Single
    Call undefs_Proc22("Cylinder")
    If Not undefs_Proc29((txtOuterRadius.Text), Local134) Then
        Exit Sub
    End If
    Local94 = Int(Local134)
    If Not undefs_Proc29((txtInnerRadius.Text), Local134) Then
        Exit Sub
    End If
    LocalA4P = Int(Local134)
    If Not undefs_Proc29((txtTubeHeight.Text), Local134) Then
        Exit Sub
    End If
    LocalB4 = Int(Local134)
    If Not undefs_Proc29((txtSides.Text), Local134) Then
        Exit Sub
    End If
    LocalB6 = Int(Local134)
    LocalBC = UCase$(frmParSolTube.txtGroup.Text)
    LocalCC = CInt(frmParSolTube.optHollow.Value)
    If Not LocalCC And LocalB6 > 100 Then
        Call MsgBox("You must have less than 100 Sides for Solid Tube", 0&)
        Exit Sub
    End If
    If LocalCC And LocalB6 > 45 Then
        Call MsgBox("You must have less than 45 Sides for Hollow Tube", 0&)
        Exit Sub
    End If
    If LocalCC And LocalA4P >= Local94 Then
        Call MsgBox("The Inner Radius must be smaller than the Outer Radius", 0&)
        Exit Sub
    End If
    Local13C = 0
    Local150O = 4 * Atn(1)
    LocalEC = 2 * Local150O / LocalB6
    Local10CK = LocalEC / 2
    Local11C = LocalEC / 2
    If Me.chkAlignSide.Value = 1 Then
        LocalA4P = 1 / (Cos(Local10CK) / LocalA4P)
        Local94 = 1 / (Cos(Local10CK) / Local94)
    End If
    Local154 = Local94
    Local158 = 0
    Local15C = -LocalB4 / 2
    LocalDCH = Local11C
    Local13E = 0
    For Local12CC = 1 To LocalB6
        Local154 = Local94 * Cos(LocalDCH)
        Local158 = Local94 * Sin(LocalDCH)
        Local13C = Local13C + 1
        Call undefs_Proc1((Local13C))
        gundefs_4.F0(Local13C).FD4 = LocalBC
        gundefs_4.F0(Local13C).FD8 = "Outer"
        gundefs_4.FD7B4 = LocalB6
        gundefs_4.F0(Local13C).F30 = 4
        If Local12CC < LocalB6 Then
            LocalFCF = LocalDCH + LocalEC
        Else
            LocalFCF = Local11C
        End If
        Call undefs_Proc9(Local13C, 4, Local154, Local158, Local15C)
        Local15C = LocalB4 / 2
        Call undefs_Proc9(Local13C, 3, Local154, Local158, Local15C)
        Local154 = Local94 * Cos(LocalFCF)
        Local158 = Local94 * Sin(LocalFCF)
        Call undefs_Proc9(Local13C, 2, Local154, Local158, Local15C)
        Local154 = Local94 * Cos(LocalFCF)
        Local158 = Local94 * Sin(LocalFCF)
        Local15C = -LocalB4 / 2
        Call undefs_Proc9(Local13C, 1, Local154, Local158, Local15C)
        LocalDCH = LocalDCH + LocalEC
    Next Local12CC
    Local15C = -LocalB4 / 2
    If Not LocalCC Then
        If LocalB6 > 12 Then
            LocalDCH = Local11C
            Local138 = LocalB6
            Local13A = 6
            Do While Local138 > 0
                Local13C = Local13C + 1
                Call undefs_Proc1((Local13C))
                gundefs_4.F0(Local13C).FD4 = LocalBC
                gundefs_4.F0(Local13C).FD8 = "Base"
                gundefs_4.FD7B4 = Local13C
                If Local138 >= Local13A Then
                    Local136 = Local13A
                Else
                    Local136 = Local138 + 1
                End If
                Local13E = Local136 + 1
                gundefs_4.F0(Local13C).F30 = Local13E
                For Local12CC = 1 To Local136
                    Local154 = Local94 * Cos(LocalDCH)
                    Local158 = Local94 * Sin(LocalDCH)
                    Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
                    Local13E = Local13E - 1
                    If Local12CC < Local136 Then
                        LocalDCH = LocalDCH + LocalEC
                    End If
                    If Local12CC < Local136 Then
                        Local138 = Local138 - 1
                    End If
                Next Local12CC
                Local154 = 0
                Local158 = 0
                Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
                Local13E = Local13E - 1
            Loop
            Local15C = LocalB4 / 2
            Local138 = LocalB6
            LocalDCH = Local11C
            Local13A = 6
            Do While Local138 > 0
                Local13C = Local13C + 1
                Call undefs_Proc1((Local13C))
                gundefs_4.F0(Local13C).FD4 = LocalBC
                gundefs_4.F0(Local13C).FD8 = "Base"
                gundefs_4.FD7B4 = Local13C
                If Local138 >= Local13A Then
                    Local136 = Local13A
                Else
                    Local136 = Local138 + 1
                End If
                Local13E = 1
                For Local12CC = 1 To Local136
                    gundefs_4.F0(Local13C).F30 = Local13E
                    Local154 = Local94 * Cos(LocalDCH)
                    Local158 = Local94 * Sin(LocalDCH)
                    Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
                    Local13E = Local13E + 1
                    If Local12CC <> Local136 Then
                        LocalDCH = LocalDCH + LocalEC
                    End If
                    If Local12CC <> Local136 Then
                        Local138 = Local138 - 1
                    End If
                Next Local12CC
                gundefs_4.F0(Local13C).F30 = Local13E
                Local154 = 0
                Local158 = 0
                Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
            Loop
        End If
        If LocalB6 <= 12 Then
            Local13C = Local13C + 1
            Call undefs_Proc1((Local13C))
            gundefs_4.F0(Local13C).FD4 = LocalBC
            gundefs_4.F0(Local13C).FD8 = "Base"
            gundefs_4.FD7B4 = Local13C
            gundefs_4.F0(Local13C).F30 = LocalB6
            Local13E = LocalB6 + 1
            LocalDCH = Local11C
            For Local12CC = 1 To LocalB6
                Local154 = Local94 * Cos(LocalDCH)
                Local158 = Local94 * Sin(LocalDCH)
                Local13E = Local13E - 1
                Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
                LocalDCH = LocalDCH + LocalEC
            Next Local12CC
            Local13E = 0
            Local13C = Local13C + 1
            Call undefs_Proc1((Local13C))
            gundefs_4.F0(Local13C).FD4 = LocalBC
            gundefs_4.F0(Local13C).FD8 = "Top"
            gundefs_4.FD7B4 = Local13C
            gundefs_4.F0(Local13C).F30 = LocalB6
            LocalDCH = Local11C
            Local15C = LocalB4 / 2
            For Local12CC = 1 To LocalB6
                Local154 = Local94 * Cos(LocalDCH)
                Local158 = Local94 * Sin(LocalDCH)
                Local13E = Local13E + 1
                Call undefs_Proc9(Local13C, Local13E, Local154, Local158, Local15C)
                LocalDCH = LocalDCH + LocalEC
            Next Local12CC
        End If
    End If
    If LocalCC Then
        Local154 = LocalA4P
        Local158 = 0
        Local15C = -LocalB4 / 2
        LocalDCH = Local11C
        Local13E = 0
        For Local12CC = 1 To LocalB6
            Local154 = LocalA4P * Cos(LocalDCH)
            Local158 = LocalA4P * Sin(LocalDCH)
            Local13C = Local13C + 1
            Call undefs_Proc1((Local13C))
            gundefs_4.F0(Local13C).FD4 = LocalBC
            gundefs_4.F0(Local13C).FD8 = "Inner"
            gundefs_4.FD7B4 = LocalB6
            gundefs_4.F0(Local13C).F30 = 4
            If Local12CC < LocalB6 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local11C
            End If
            Call undefs_Proc9(Local13C, 1, Local154, Local158, Local15C)
            Local15C = LocalB4 / 2
            Call undefs_Proc9(Local13C, 2, Local154, Local158, Local15C)
            Local154 = LocalA4P * Cos(LocalFCF)
            Local158 = LocalA4P * Sin(LocalFCF)
            Call undefs_Proc9(Local13C, 3, Local154, Local158, Local15C)
            Local154 = LocalA4P * Cos(LocalFCF)
            Local158 = LocalA4P * Sin(LocalFCF)
            Local15C = -LocalB4 / 2
            Call undefs_Proc9(Local13C, 4, Local154, Local158, Local15C)
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
        For Local12CC = 1 To LocalB6
            Local13C = Local13C + 1
            Call undefs_Proc1((Local13C))
            gundefs_4.F0(Local13C).FD4 = LocalBC
            gundefs_4.F0(Local13C).FD8 = "Bottom"
            gundefs_4.FD7B4 = LocalB6
            gundefs_4.F0(Local13C).F30 = 4
            Call undefs_Proc9(Local13C, 1, gundefs_4.F0(Local12CC).F34(4&).F0, gundefs_4.F0(Local12CC).F34(4&).F4, gundefs_4.F0(Local12CC).F34(4&).F8)
            Call undefs_Proc9(Local13C, 2, gundefs_4.F0(Local12CC + LocalB6).F34(1&).F0, gundefs_4.F0(Local12CC + LocalB6).F34(1&).F4, gundefs_4.F0(Local12CC + LocalB6).F34(1&).F8)
            Call undefs_Proc9(Local13C, 3, gundefs_4.F0(Local12CC + LocalB6).F34(4&).F0, gundefs_4.F0(Local12CC + LocalB6).F34(4&).F4, gundefs_4.F0(Local12CC + LocalB6).F34(4&).F8)
            Call undefs_Proc9(Local13C, 4, gundefs_4.F0(Local12CC).F34(1&).F0, gundefs_4.F0(Local12CC).F34(1&).F4, gundefs_4.F0(Local12CC).F34(1&).F8)
        Next Local12CC
        For Local12CC = 1 To LocalB6
            Local13C = Local13C + 1
            Call undefs_Proc1((Local13C))
            gundefs_4.F0(Local13C).FD4 = LocalBC
            gundefs_4.F0(Local13C).FD8 = "Top"
            gundefs_4.FD7B4 = LocalB6
            gundefs_4.F0(Local13C).F30 = 4
            Call undefs_Proc9(Local13C, 4, gundefs_4.F0(Local12CC).F34(3&).F0, gundefs_4.F0(Local12CC).F34(3&).F4, gundefs_4.F0(Local12CC).F34(3&).F8)
            Call undefs_Proc9(Local13C, 3, gundefs_4.F0(Local12CC + LocalB6).F34(2&).F0, gundefs_4.F0(Local12CC + LocalB6).F34(2&).F4, gundefs_4.F0(Local12CC + LocalB6).F34(2&).F8)
            Call undefs_Proc9(Local13C, 2, gundefs_4.F0(Local12CC + LocalB6).F34(3&).F0, gundefs_4.F0(Local12CC + LocalB6).F34(3&).F4, gundefs_4.F0(Local12CC + LocalB6).F34(3&).F8)
            Call undefs_Proc9(Local13C, 1, gundefs_4.F0(Local12CC).F34(2&).F0, gundefs_4.F0(Local12CC).F34(2&).F4, gundefs_4.F0(Local12CC).F34(2&).F8)
        Next Local12CC
    End If
    gundefs_4.FD7B4 = Local13C
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Tube"
End Sub

Private Sub Command1_Click()
    Call UNMAIN_Proc2(156)
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub frmParSolTube_Proc3()
    Dim Local94F As Variant
    Dim LocalA4N As Variant
    Dim LocalA8 As Long
    Local94F = 8421504
    LocalA4N = 65535
    LocalA8 = 33023
    If optSolid.Value Then
        Shape2.BorderColor = Local94F
        Shape5.BorderColor = Local94F
        Line3.BorderColor = Local94F
        Line4.BorderColor = Local94F
    Else
        Shape2.BorderColor = LocalA8
        Shape5.BorderColor = LocalA8
        Line3.BorderColor = LocalA4N
        Line4.BorderColor = LocalA4N
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildTube", 0
    frmParSolTube_Proc3
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub optHollow_Click()
    frmParSolTube_Proc3
End Sub

Private Sub frmParSolTube_Proc7()
    ' (empty)
End Sub

Private Sub optSolid_Click()
    frmParSolTube_Proc3
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub txtTubeHeight_GotFocus()
    Call undefs_Proc35(txtTubeHeight)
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

Private Sub txtGroup_GotFocus()
    Call undefs_Proc35(txtGroup)
End Sub

