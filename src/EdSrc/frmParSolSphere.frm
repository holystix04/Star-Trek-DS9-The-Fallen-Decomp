VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolSphere 
   Caption         =   "Build a Sphere/Dome"
   ForeColor       =   &H00C0C0C0&
   BorderStyle     =   4
   Icon            =   "frmParSolSphere.frx":0000
   LinkTopic       =   "Form5"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   154
   ClientHeight    =   5475
   ClientLeft      =   6930
   ClientTop       =   2715
   ClientWidth     =   2640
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
      Height          =   2175
      Left            =   120
      Top             =   120
      Width           =   2415
      TabIndex        =   17
      _Version        =   65536
      _ExtentX        =   4260
      _ExtentY        =   3836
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
      Begin VB.Shape Shape7 
         BackColor       =   &H00808080&
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   360
         Top             =   1560
         Width           =   1695
         Shape           =   2
      End
      Begin VB.Shape Shape2 
         BackColor       =   &H00808080&
         BorderColor     =   &H0000C0C0&
         Height          =   1455
         Left            =   360
         Top             =   360
         Width           =   1695
         Shape           =   2
      End
      Begin VB.Shape Shape6 
         BackColor       =   &H00808080&
         BorderColor     =   &H000080FF&
         Height          =   255
         Left            =   360
         Top             =   360
         Width           =   1695
         Shape           =   2
      End
      Begin VB.Shape Shape3 
         BackColor       =   &H00808080&
         BorderColor     =   &H000080FF&
         Height          =   1935
         Left            =   480
         Top             =   120
         Width           =   1695
         Shape           =   2
      End
      Begin VB.Shape Shape4 
         BackColor       =   &H00808080&
         BorderColor     =   &H000080FF&
         Height          =   1935
         Left            =   960
         Top             =   120
         Width           =   735
         Shape           =   2
      End
      Begin VB.Shape Shape5 
         BackColor       =   &H00808080&
         BorderColor     =   &H000080FF&
         Height          =   495
         Left            =   120
         Top             =   840
         Width           =   2175
         Shape           =   2
      End
      Begin VB.Shape Shape1 
         BackColor       =   &H00808080&
         BorderColor     =   &H0000FFFF&
         Height          =   1935
         Left            =   120
         Top             =   120
         Width           =   2175
         Shape           =   2
      End
   End
   Begin VB.CommandButton Help 
      Caption         =   "&Help"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   960
      Top             =   5040
      Width           =   735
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
      Left            =   720
      Top             =   2400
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
      Left            =   1560
      Top             =   2400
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
      Left            =   1440
      Top             =   4200
      Width           =   1095
      Text            =   "Dome"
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
   Begin VB.TextBox InnerRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3120
      Width           =   1095
      Text            =   "512-16"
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
   Begin VB.TextBox RadialStripes 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3480
      Width           =   1095
      Text            =   "8"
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
   Begin VB.TextBox VerticalStripes 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   3840
      Width           =   1095
      Text            =   "4"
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
   Begin VB.TextBox OuterRadius 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   1440
      Top             =   2760
      Width           =   1095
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
   Begin VB.CommandButton Build 
      Caption         =   "&Build"
      Height          =   375
      Left            =   120
      Top             =   5040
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
      Left            =   1800
      Top             =   5040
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
      BackColor       =   &H00FFFFFF&
      Height          =   255
      Left            =   360
      Top             =   4800
      Width           =   615
      Visible         =   0   'False
      TabIndex        =   16
   End
   Begin VB.Label Label10 
      Caption         =   "Group Name"
      Height          =   255
      Left            =   240
      Top             =   4200
      Width           =   1095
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
      Caption         =   "Vertical Stripes"
      Height          =   255
      Left            =   0
      Top             =   3840
      Width           =   1335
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
      Caption         =   "Outer Radius"
      Height          =   255
      Left            =   120
      Top             =   2760
      Width           =   1215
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
      Caption         =   "Inner Radius"
      Height          =   255
      Left            =   120
      Top             =   3120
      Width           =   1215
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
      Caption         =   "Radial Sides"
      Height          =   255
      Left            =   120
      Top             =   3480
      Width           =   1215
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
      Caption         =   "Item Names are: Outside, Inside"
      Height          =   375
      Left            =   120
      Top             =   4560
      Width           =   2535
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
Attribute VB_Name = "frmParSolSphere"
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
    Dim Local12CH As Variant
    Dim Local13C As Variant
    Dim Local14CB As Variant
    Dim Local15CJ As Variant
    Dim Local16CE As Variant
    Dim Local17CN As Variant
    Dim Local180 As Single
    Dim Local184 As Single
    Dim Local188 As Single
    Dim Local18C As Single
    Dim Local194 As Double
    Call undefs_Proc22("Sphere")
    If Not undefs_Proc29((OuterRadius.Text), Local194) Then
        Exit Sub
    End If
    Local94 = Int(Local194)
    If Not undefs_Proc29((InnerRadius.Text), Local194) Then
        Exit Sub
    End If
    LocalA4P = Int(Local194)
    If Not undefs_Proc29((RadialStripes.Text), Local194) Then
        Exit Sub
    End If
    LocalB4 = Int(Local194)
    If Not undefs_Proc29((VerticalStripes.Text), Local194) Then
        Exit Sub
    End If
    LocalB6 = Int(Local194)
    LocalBC = UCase$(frmParSolSphere.Group.Text)
    LocalCC = CInt(frmParSolSphere.IsHollow.Value)
    If Local94 = 0 Or LocalA4P = 0 Or LocalB4 = 0 Or LocalB6 = 0 Then
        Call MsgBox("You must give all numbers, and they all must be nonzero", 0&)
        Exit Sub
    End If
    If LocalCC And LocalA4P + 10 >= Local94 Then
        Call MsgBox("Inner radius must be 10 larger than outer radius", 0&)
        Exit Sub
    End If
    If Local94 < 48 Then
        Call MsgBox("Outer radius must be at least 48, preferably larger", 0&)
    End If
    If LocalB4 < 3 Then
        Call MsgBox("You need at least 3 radial stripes", 0&)
        Exit Sub
    End If
    If LocalB6 < 2 Then
        Call MsgBox("You need at least 2 vertical stripes", 0&)
        Exit Sub
    End If
    Local15CJ = 0
    Local17CN = 4 * Atn(1)
    LocalDCH = 0
    LocalEC = 2 * Local17CN / LocalB4
    Local12CH = Local10CK / LocalB6
    For Local13C = 1 To LocalB4
        If Local13C < LocalB4 Then
            LocalFCF = LocalDCH + LocalEC
        Else
            LocalFCF = 0
        End If
        For Local14CB = 1 To LocalB6
            Local180 = -1 + 2 * (Local14CB - 1) / LocalB6
            Local184 = -1 + 2 * (Local14CB - 0) / LocalB6
            Local188 = Sqr(1 - Local180 ^ 2)
            Local18C = Sqr(1 - Local184 ^ 2)
            Local15CJ = Local15CJ + 1
            Call undefs_Proc1((Local15CJ))
            Local16CE = 0
            Local16CE = 1
            gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = Local94 * Local188 * Cos(LocalDCH)
            gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = Local94 * Local188 * Sin(LocalDCH)
            gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = Local94 * Local180
            If Local14CB > 1 Then
                Local16CE = Local16CE + 1
                gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = Local94 * Local188 * Cos(LocalFCF)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = Local94 * Local188 * Sin(LocalFCF)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = Local94 * Local180
            End If
            Local16CE = Local16CE + 1
            gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = Local94 * Local18C * Cos(LocalFCF)
            gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = Local94 * Local18C * Sin(LocalFCF)
            gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = Local94 * Local184
            If Local14CB < LocalB6 Then
                Local16CE = Local16CE + 1
                gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = Local94 * Local18C * Cos(LocalDCH)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = Local94 * Local18C * Sin(LocalDCH)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = Local94 * Local184
            End If
            gundefs_4.F0(Local15CJ).F30 = Local16CE
            gundefs_4.F0(Local15CJ).FD4 = LocalBC
            gundefs_4.F0(Local15CJ).FD8 = "OUTSIDE"
            If LocalCC Then
                Local15CJ = Local15CJ + 1
                Call undefs_Proc1((Local15CJ))
                If Local14CB = 1 Or Local14CB = LocalB6 Then
                    Local16CE = 3
                Else
                    Local16CE = 4
                End If
                gundefs_4.F0(Local15CJ).F30 = Local16CE
                gundefs_4.F0(Local15CJ).FD4 = LocalBC
                gundefs_4.F0(Local15CJ).FD8 = "INSIDE"
                gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = LocalA4P * Local188 * Cos(LocalDCH)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = LocalA4P * Local188 * Sin(LocalDCH)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = LocalA4P * Local180
                If Local14CB > 1 Then
                    Local16CE = Local16CE - 1
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = LocalA4P * Local188 * Cos(LocalFCF)
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = LocalA4P * Local188 * Sin(LocalFCF)
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = LocalA4P * Local180
                End If
                Local16CE = Local16CE - 1
                gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = LocalA4P * Local18C * Cos(LocalFCF)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = LocalA4P * Local18C * Sin(LocalFCF)
                gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = LocalA4P * Local184
                If Local14CB < LocalB6 Then
                    Local16CE = Local16CE - 1
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F0 = LocalA4P * Local18C * Cos(LocalDCH)
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F4 = LocalA4P * Local18C * Sin(LocalDCH)
                    gundefs_4.F0(Local15CJ).F34(Local16CE).F8 = LocalA4P * Local184
                End If
            End If
        Next Local14CB
        LocalDCH = LocalDCH + LocalEC
    Next Local13C
    gundefs_4.FD7B4 = Local15CJ
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Sphere"
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub frmParSolSphere_Proc2(Arg1 As Integer)
    Dim Local94F As Variant
    Dim LocalA4N As Variant
    Dim LocalA8 As Long
    Local94F = 8421504
    LocalA4N = 49344
    LocalA8 = 33023
    If IsHollow.Value Then
        Shape2.BorderColor = LocalA4N
        Shape2.ZOrder
    Else
        Shape2.BorderColor = Local94F
    End If
    If Arg1 = 0 Then
        Shape5.BorderColor = Local94F
        Shape6.BorderColor = Local94F
        Shape7.BorderColor = Local94F
        Shape3.BorderColor = Local94F
        Shape4.BorderColor = Local94F
    Else
        If Arg1 = 2 Then
            Shape5.BorderColor = LocalA8
            Shape5.ZOrder
            Shape6.BorderColor = LocalA8
            Shape6.ZOrder
            Shape7.BorderColor = LocalA8
            Shape7.ZOrder
            Shape3.BorderColor = Local94F
            Shape4.BorderColor = Local94F
        Else
            If Arg1 = 1 Then
                Shape5.BorderColor = Local94F
                Shape6.BorderColor = Local94F
                Shape7.BorderColor = Local94F
                Shape3.BorderColor = LocalA8
                Shape3.ZOrder
                Shape4.BorderColor = LocalA8
                Shape4.ZOrder
            End If
        End If
    End If
    Shape1.ZOrder
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildSphere", 0
    frmParSolSphere_Proc2 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Help_Click()
    Call UNMAIN_Proc2(154)
End Sub

Private Sub IsHollow_Click()
    frmParSolSphere_Proc2 0
End Sub

Private Sub IsSolid_Click()
    frmParSolSphere_Proc2 1
End Sub

Private Sub Label5_Click()
    frmParSolSphere_Proc2 1
End Sub

Private Sub Label8_Click()
    frmParSolSphere_Proc2 2
End Sub

Private Sub RadialStripes_Change()
    frmParSolSphere_Proc2 1
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub VerticalStripes_Change()
    frmParSolSphere_Proc2 2
End Sub

Private Sub OuterRadius_GotFocus()
    Call undefs_Proc35(OuterRadius)
End Sub

Private Sub InnerRadius_GotFocus()
    Call undefs_Proc35(InnerRadius)
End Sub

Private Sub RadialStripes_GotFocus()
    Call undefs_Proc35(RadialStripes)
End Sub

Private Sub VerticalStripes_GotFocus()
    Call undefs_Proc35(VerticalStripes)
End Sub

Private Sub Group_GotFocus()
    Call undefs_Proc35(Group)
End Sub

