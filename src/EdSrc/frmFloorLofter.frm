VERSION 5.00
Begin VB.Form frmFloorLofter 
   Caption         =   "Terra-U"
   BackColor       =   &H00000000&
   ForeColor       =   &H00000000&
   Icon            =   "frmFloorLofter.frx":0000
   LinkTopic       =   "Form2"
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   5790
   ClientLeft      =   2385
   ClientTop       =   2730
   ClientWidth     =   10230
   PaletteMode     =   1
   Begin VB.CommandButton btnAdvInt 
      Caption         =   "Advanced"
      Height          =   375
      Left            =   7680
      Top             =   120
      Width           =   975
      TabIndex        =   19
   End
   Begin VB.CheckBox chkRevTriangle 
      Index           =   100
      BackColor       =   &H00000000&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   960
      Top             =   2400
      Width           =   255
      Visible         =   0   'False
      TabIndex        =   18
   End
   Begin VB.TextBox txtRendScale 
      Height          =   285
      Left            =   7200
      Top             =   120
      Width           =   375
      Text            =   "1"
      TabIndex        =   17
   End
   Begin VB.TextBox txtFloorY 
      Height          =   285
      Left            =   4200
      Top             =   120
      Width           =   375
      Text            =   "4"
      TabIndex        =   13
   End
   Begin VB.TextBox txtFloorX 
      Height          =   285
      Left            =   3600
      Top             =   120
      Width           =   375
      Text            =   "4"
      TabIndex        =   12
   End
   Begin VB.TextBox txtCellSize 
      Height          =   285
      Left            =   5520
      Top             =   120
      Width           =   495
      Text            =   "64"
      TabIndex        =   10
   End
   Begin VB.CommandButton btnLevelInc 
      Caption         =   ">>"
      Height          =   375
      Left            =   2280
      Top             =   120
      Width           =   375
      TabIndex        =   7
   End
   Begin VB.CommandButton btnLevelDec 
      Caption         =   "<<"
      Height          =   375
      Left            =   1800
      Top             =   120
      Width           =   375
      TabIndex        =   6
   End
   Begin VB.CommandButton btnLoft 
      Caption         =   "Render"
      Height          =   375
      Left            =   120
      Top             =   120
      Width           =   975
      TabIndex        =   5
   End
   Begin VB.Label Label2 
      Caption         =   "Render Scale :"
      Height          =   375
      Left            =   6120
      Top             =   120
      Width           =   1095
      TabIndex        =   16
   End
   Begin VB.Label Label9 
      Caption         =   "Level : "
      Height          =   255
      Left            =   1080
      Top             =   120
      Width           =   735
      TabIndex        =   15
      Alignment       =   1
   End
   Begin VB.Label Label7 
      Caption         =   "Terra Grid : "
      Height          =   255
      Left            =   2760
      Top             =   120
      Width           =   855
      TabIndex        =   11
      Alignment       =   2
   End
   Begin VB.Label Label8 
      Caption         =   "X"
      Height          =   255
      Left            =   3960
      Top             =   120
      Width           =   255
      TabIndex        =   14
      Alignment       =   2
   End
   Begin VB.Label Label6 
      Caption         =   "Cell Size : "
      Height          =   255
      Left            =   4680
      Top             =   120
      Width           =   855
      TabIndex        =   9
      Alignment       =   2
   End
   Begin VB.Line RightSide 
      BorderColor     =   &H000000FF&
      X1              =   6600
      Y1              =   4320
      X2              =   6600
      Y2              =   5040
   End
   Begin VB.Line LeftSide 
      BorderColor     =   &H000000FF&
      X1              =   840
      Y1              =   4320
      X2              =   840
      Y2              =   5040
   End
   Begin VB.Line Base 
      BorderColor     =   &H000000FF&
      X1              =   1200
      Y1              =   5040
      X2              =   6360
      Y2              =   5040
   End
   Begin VB.Shape VertexBlock 
      Index           =   100
      BackColor       =   &H00000000&
      BorderColor     =   &H00000000&
      Height          =   135
      Left            =   6240
      Top             =   4200
      Width           =   135
      Visible         =   0   'False
      FillColor       =   &H0080FF80&
      BackStyle       =   1
      FillStyle       =   0
   End
   Begin VB.Shape VertexMarker 
      BorderColor     =   &H0080FFFF&
      Height          =   135
      Left            =   1080
      Top             =   4200
      Width           =   135
      Shape           =   3
   End
   Begin VB.Line FLine 
      Index           =   100
      BorderColor     =   &H00FF0000&
      X1              =   1200
      Y1              =   4320
      X2              =   6360
      Y2              =   4320
      Visible         =   0   'False
   End
   Begin VB.Line Line1 
      X1              =   9600
      Y1              =   0
      X2              =   0
      Y2              =   0
   End
   Begin VB.Label txtFloorLevel 
      Caption         =   " - -"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   1320
      Top             =   360
      Width           =   375
      TabIndex        =   8
      Alignment       =   1
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.Label txtVertexZ 
      Caption         =   " - -"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   9720
      Top             =   240
      Width           =   375
      TabIndex        =   4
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
   End
   Begin VB.Label txtVertexY 
      Caption         =   " - -"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   9240
      Top             =   240
      Width           =   495
      TabIndex        =   3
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
   End
   Begin VB.Label txtVertexX 
      Caption         =   " - -"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   8760
      Top             =   240
      Width           =   495
      TabIndex        =   2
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
   End
   Begin VB.Label txtVertexNum 
      Caption         =   " - -"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   9480
      Top             =   0
      Width           =   495
      TabIndex        =   1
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
   End
   Begin VB.Label Label1 
      Caption         =   "Vertex :"
      BackColor       =   &H00C0C0C0&
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   8760
      Top             =   0
      Width           =   735
      TabIndex        =   0
      Alignment       =   1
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
   End
   Begin VB.Shape Shape1 
      BackColor       =   &H00C0C0C0&
      BorderColor     =   &H00FFFFFF&
      Height          =   615
      Left            =   0
      Top             =   0
      Width           =   10215
      BackStyle       =   1
   End
   Begin VB.Menu File2D 
      Caption         =   "&File"
      Begin VB.Menu New2D 
         Caption         =   "&New"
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
      Begin VB.Menu Sep 
         Caption         =   "-"
      End
      Begin VB.Menu mnuGetPCX 
         Caption         =   "&Get PCX"
      End
      Begin VB.Menu Sep2 
         Caption         =   "-"
      End
      Begin VB.Menu Exit 
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuZoom 
      Caption         =   "&Zoom"
      Begin VB.Menu ZoomIn2x 
         Caption         =   "Zoom In 2x"
      End
      Begin VB.Menu ZoomOut2x 
         Caption         =   "Zoom Out 2x"
      End
   End
   Begin VB.Menu mnuLoft 
      Caption         =   "&Render"
      Begin VB.Menu Loft2D 
         Caption         =   "&Render"
      End
   End
   Begin VB.Menu Help 
      Caption         =   "&Help"
      Enabled         =   0   'False
   End
End
Attribute VB_Name = "frmFloorLofter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer
Dim Unused36 As Integer
Dim m38 As Integer
Dim m3A As Integer
Dim m3C(100) As Integer
Dim m54(100) As Integer
Dim m6C As String

Private Sub btnAdvInt_Click()
    Dim Unused88 As Long
    If m3A = -1 Then
        m3A = 0
    Else
        m3A = -1
    End If
    frmFloorLofter_Proc31
End Sub

Private Sub btnLevelDec_Click()
    Dim Unused88 As Long
    If gFloor_3322 - 1 > 0 Then
        gFloor_3322 = gFloor_3322 - 1
        frmFloorLofter_Proc24
        Me.txtFloorLevel.Caption = gFloor_3322
        frmFloorLofter_Proc33 gFloor_3322
    End If
End Sub

Private Sub btnLevelInc_Click()
    Dim Unused88 As Long
    If gFloor_3322 + 1 <= gFloor_0.F2 + 1 Then
        gFloor_3322 = gFloor_3322 + 1
        frmFloorLofter_Proc24
        Me.txtFloorLevel.Caption = gFloor_3322
        frmFloorLofter_Proc33 gFloor_3322
    End If
End Sub

Private Sub btnLoft_Click()
    SendFloor
End Sub

Private Sub chkRevTriangle_Click(index As Integer)
    Dim Local86 As Integer
    Local86 = index + gFloor_0.F0 * (gFloor_3322 - 1)
    If chkRevTriangle(index).Value = 1 Then
        gFloor_3330(Local86) = -1
    Else
        gFloor_3330(Local86) = 0
    End If
End Sub

Private Sub Exit_Click()
    Unload Me
End Sub

Private Sub Form_KeyDown(KeyCode As Integer, Shift As Integer)
    Dim Unused86 As Integer
    Select Case KeyCode
    Case 33&
        btnLevelInc_Click
    Case 34&
        btnLevelDec_Click
    Case 36&
        gFloor_3322 = 1
        frmFloorLofter_Proc24
        Me.txtFloorLevel.Caption = gFloor_3322
        frmFloorLofter_Proc33 gFloor_3322
    Case 35&
        gFloor_3322 = gFloor_0.F0 + 1
        frmFloorLofter_Proc24
        Me.txtFloorLevel.Caption = gFloor_3322
        frmFloorLofter_Proc33 gFloor_3322
    End Select
End Sub

Private Sub Form_Load()
    Dim Unused88 As Long
    KeyPreview = -1
    m6C = ""
    gUNMAIN_0.SetOnTop Me, "FloorLofter", 0
    frmFloorLofter_Proc30
    gFloor_3324 = Me.txtFloorX.Text / 8
    gFloor_332C = 8
    gFloor_3390 = 64
    gFloor_3322 = 1
    m38 = Val(Me.txtRendScale.Text)
    m3A = 0
    gFloor_0.F0 = Val(Me.txtFloorX.Text)
    gFloor_0.F2 = Val(Me.txtFloorY.Text)
    SetFViewPort
    InitFloor
    frmFloorLofter_Proc27
    frmFloorLofter_Proc32
    frmFloorLofter_Proc31
    frmFloorLofter_Proc33 gFloor_3322
    frmFloorLofter_Proc24
    frmFloorLofter_Proc26 1
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    Dim Local88 As Integer
    frmFloorLofter_Proc25 X, Y, 0
    For Local86 = 1 To gFloor_0.F0 + 1
        Local88 = gFloor_3322 * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local86 - 1
        If Abs(gFloor_0.F4(Local88).F0 - X) + Abs(gFloor_0.F4(Local88).F8 - Y) < 16 Then
            gFloor_3320 = Local88
            frmFloorLofter_Proc26 Local86
            gFloor_3328 = 1
            Exit For
        End If
    Next Local86
    If Abs(Me.Base.Y1 - Y) < 4 Then
        gFloor_3328 = 3
    End If
    Me.txtVertexNum.Caption = gFloor_3320
    Me.txtVertexX.Caption = gFloor_0.F4(gFloor_3320).F0
    Me.txtVertexY.Caption = gFloor_0.F4(gFloor_3320).F4
    Me.txtVertexZ.Caption = gFloor_0.F4(gFloor_3320).F8
End Sub

Private Sub Form_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Unused8A As Integer
    Local86 = gFloor_332C * Int(X / gFloor_332C)
    Local88 = gFloor_332C * Int(Y / gFloor_332C)
    frmFloorLofter_Proc25 X, Y, -1
    If gFloor_3328 = 1 Then
        gFloor_0.F4(gFloor_3320).F8 = Local88
        Me.txtVertexX.Caption = gFloor_0.F4(gFloor_3320).F0
        Me.txtVertexY.Caption = gFloor_0.F4(gFloor_3320).F4
        Me.txtVertexZ.Caption = gFloor_0.F4(gFloor_3320).F8
        frmFloorLofter_Proc24
    End If
    If gFloor_3328 = 3 Then
        Me.Base.Y1 = Local88
        Me.Base.Y2 = Local88
        gFloor_3390 = Local88
        Me.LeftSide.Y2 = gFloor_3390
        Me.RightSide.Y2 = gFloor_3390
    End If
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If gFloor_3328 = 2 Then
        SetFViewPort
    End If
    gFloor_3328 = 0
End Sub

Private Sub Form_Resize()
    ' (empty)
End Sub

Private Sub Form_Unload(Cancel As Integer)
    frmFloorLofter_Proc38
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Loft2D_Click()
    SendFloor
End Sub

Private Sub mnuGetPCX_Click()
    frmFloorLofter_Proc36
End Sub

Private Sub New2D_Click()
    m6C = ""
    Caption = "Floor Lofter"
    frmFloorLofter_Proc30
    InitFloor
    frmFloorLofter_Proc32
    gFloor_3324 = Me.txtFloorX.Text / 8
    SetFViewPort
    frmFloorLofter_Proc24
    frmFloorLofter_Proc31
    frmFloorLofter_Proc33 gFloor_3322
End Sub

Private Sub Open2D_Click()
    Dim Local94G As Variant
    Dim Local98D As String
    Dim LocalA8J As Variant
    Dim LocalB8B As Variant
    Dim UnusedBC As Long
    Dim LocalC0B As String
    gUNMAIN_0.ServerDisable
    frmDialogs.FloorOpen.filename = ""
    frmDialogs.FloorOpen.Action = 1
    gUNMAIN_0.ServerEnable
    On Error GoTo L2EC
    If frmDialogs.FloorOpen.filename <> "" Then
        Local94G = FreeFile()
        Open frmDialogs.FloorOpen.filename For Input As #Local94G
        frmFloorLofter_Proc30
        If EOF(Local94G) Then
        Else
            Input #Local94G, gFloor_331C, gFloor_331E
            Input #Local94G, gFloor_0.F0, gFloor_0.F2
            Me.txtFloorX.Text = gFloor_0.F0
            Me.txtFloorY.Text = gFloor_0.F2
            Input #Local94G, Local98D
            txtCellSize.Text = Local98D
            Input #Local94G, Local98D
            txtRendScale.Text = Local98D
            Input #Local94G, gFloor_3390
            For LocalA8J = 1 To (gFloor_0.F0 + 1) * (gFloor_0.F2 + 1)
                Input #Local94G, gFloor_0.F4(LocalA8J).F0, gFloor_0.F4(LocalA8J).F4, gFloor_0.F4(LocalA8J).F8
            Next LocalA8J
            For LocalA8J = 1 To gFloor_0.F0 * gFloor_0.F2
                Input #Local94G, Local98D
                If Local98D = "True" Then
                    gFloor_3330(LocalA8J) = -1
                Else
                    gFloor_3330(LocalA8J) = 0
                End If
            Next LocalA8J
        End If
        Close #Local94G
    End If
    On Error GoTo 0
    SetFOrigin gFloor_331C, gFloor_331E
    m6C = frmDialogs.FloorOpen.filename
    Caption = "Floor Lofter" & " - " & m6C
    SetFViewPort
    frmFloorLofter_Proc27
    frmFloorLofter_Proc31
    frmFloorLofter_Proc33 gFloor_3322
    frmFloorLofter_Proc24
    frmFloorLofter_Proc26 1
    Exit Sub
    On Error GoTo 0
    Close #Local94G
    frmFloorLofter_Proc30
    Exit Sub
L2EC:
    On Error GoTo 0
    Call MsgBox("Couldn't open 2D Shape (Probably bad format)", 48&)
    frmFloorLofter_Proc30
End Sub

Private Sub Save2D_Click()
    Dim Local94G As Variant
    Dim LocalA4N As Variant
    Dim LocalB4F As Variant
    Dim UnusedB8 As Long
    If m6C = "" Then
        gUNMAIN_0.ServerDisable
        frmDialogs.FloorSave.Flags = 2&
        frmDialogs.FloorSave.Action = 2
        m6C = frmDialogs.FloorSave.filename
        gUNMAIN_0.ServerEnable
    End If
    On Error GoTo L2CD
    If m6C <> "" Then
        On Error GoTo L2CD
        Local94G = FreeFile()
        Open m6C For Output As #Local94G
        Print #Local94G, "   " & gFloor_331C & "," & gFloor_331E
        Print #Local94G, "   " & gFloor_0.F0 & "," & gFloor_0.F2
        Print #Local94G, "   " & txtCellSize.Text
        Print #Local94G, "   " & txtRendScale.Text
        Print #Local94G, "   " & gFloor_3390
        For LocalA4N = 1 To (gFloor_0.F0 + 1) * (gFloor_0.F2 + 1)
            Print #Local94G, "   " & gFloor_0.F4(LocalA4N).F0 & "," & gFloor_0.F4(LocalA4N).F4 & "," & gFloor_0.F4(LocalA4N).F8
        Next LocalA4N
        For LocalA4N = 1 To gFloor_0.F0 * gFloor_0.F2
            Print #Local94G, gFloor_3330(LocalA4N)
        Next LocalA4N
        Close #Local94G
    End If
    Caption = "Floor Lofter" & " - " & m6C
    Exit Sub
L2CD:
    Call MsgBox("Couldn't save Terra Shape", 48&)
End Sub

Private Sub SaveAs2D_Click()
    m6C = ""
    Save2D_Click
End Sub

Public Sub InitFloor()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    For Local86 = 0 To 1089
        gFloor_0.F4(Local86).F0 = 0
        gFloor_0.F4(Local86).F4 = 0
        gFloor_0.F4(Local86).F8 = 0
    Next Local86
    m34 = Val(Me.txtCellSize.Text)
    Local8A = 1
    For Local86 = 0 To gFloor_0.F2
        For Local88 = 0 To gFloor_0.F0
            gFloor_0.F4(Local8A).F0 = Local88 * m34 - gFloor_0.F0 * m34 / 2
            gFloor_0.F4(Local8A).F4 = Local86 * m34 - gFloor_0.F2 * m34 / 2
            gFloor_0.F4(Local8A).F8 = 0
            Local8A = Local8A + 1
        Next Local88
    Next Local86
    frmFloorLofter_Proc23 (Int(gFloor_0.F4(1&).F0)), (Int(gFloor_0.F4(1&).F4))
    Me.txtVertexNum.Caption = gFloor_3320
    Me.txtVertexX.Caption = gFloor_0.F4(gFloor_3320).F0
    Me.txtVertexY.Caption = gFloor_0.F4(gFloor_3320).F4
    Me.txtVertexZ.Caption = gFloor_0.F4(gFloor_3320).F8
End Sub

Public Sub SendFloor()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Unused8A As Integer
    Dim Local8C As Integer
    Dim Local90 As String
    Dim Local92 As Integer
    Dim Local98 As Single
    Dim Local9C As Single
    Dim LocalA0 As Single
    Dim LocalA2 As Integer
    Dim LocalA4 As Integer
    Dim LocalA6 As Integer
    Call undefs_Proc22("FloorLofter")
    Local90 = "Floor"
    Me.MousePointer = 11
    m38 = Val(Me.txtRendScale.Text)
    LocalA2 = 0
    LocalA6 = 0
    Local8C = 0
    For Local86 = 1 To gFloor_0.F2
        For Local88 = 1 To gFloor_0.F0
            Local8C = Local8C + 1
            Local92 = Local86 * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local88 - 1
            LocalA4 = frmFloorLofter_Proc28(LocalA6, Local8C, Local92, LocalA2)
        Next Local88
    Next Local86
    For Local86 = 1 To gFloor_0.F0
        LocalA2 = LocalA2 + 1
        Call undefs_Proc1((LocalA2))
        gundefs_4.F0(LocalA2).FD4 = Local90
        gundefs_4.F0(LocalA2).FD8 = Local90 & "XSIDE1"
        gundefs_4.F0(LocalA2).F30 = 4
        Local98 = gFloor_0.F4(Local86).F0
        Local9C = gFloor_0.F4(Local86).F4
        LocalA0 = gFloor_0.F4(Local86).F8
        Call undefs_Proc9(LocalA2, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local86 + 1).F0
        Local9C = gFloor_0.F4(Local86 + 1).F4
        LocalA0 = gFloor_0.F4(Local86 + 1).F8
        Call undefs_Proc9(LocalA2, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local86 + 1).F0
        Local9C = gFloor_0.F4(Local86 + 1).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local86).F0
        Local9C = gFloor_0.F4(Local86).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        If LocalA2 > 100 Then
            gundefs_4.FD7B4 = LocalA2
            If LocalA6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            LocalA6 = 1
            LocalA2 = 0
        End If
    Next Local86
    For Local86 = 1 To gFloor_0.F0
        Local92 = (gFloor_0.F2 + 1) * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local86 - 1
        LocalA2 = LocalA2 + 1
        Call undefs_Proc1((LocalA2))
        gundefs_4.F0(LocalA2).FD4 = Local90
        gundefs_4.F0(LocalA2).FD8 = Local90 & "XSIDE2"
        gundefs_4.F0(LocalA2).F30 = 4
        Local98 = gFloor_0.F4(Local92).F0
        Local9C = gFloor_0.F4(Local92).F4
        LocalA0 = gFloor_0.F4(Local92).F8
        Call undefs_Proc9(LocalA2, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + 1).F0
        Local9C = gFloor_0.F4(Local92 + 1).F4
        LocalA0 = gFloor_0.F4(Local92 + 1).F8
        Call undefs_Proc9(LocalA2, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + 1).F0
        Local9C = gFloor_0.F4(Local92 + 1).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92).F0
        Local9C = gFloor_0.F4(Local92).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        If LocalA2 > 100 Then
            gundefs_4.FD7B4 = LocalA2
            If LocalA6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            LocalA6 = 1
            LocalA2 = 0
        End If
    Next Local86
    For Local86 = 1 To gFloor_0.F2
        Local92 = Local86 * (gFloor_0.F0 + 1) - gFloor_0.F0
        LocalA2 = LocalA2 + 1
        Call undefs_Proc1((LocalA2))
        gundefs_4.F0(LocalA2).FD4 = Local90
        gundefs_4.F0(LocalA2).FD8 = Local90 & "YSIDE1"
        gundefs_4.F0(LocalA2).F30 = 4
        Local98 = gFloor_0.F4(Local92).F0
        Local9C = gFloor_0.F4(Local92).F4
        LocalA0 = gFloor_0.F4(Local92).F8
        Call undefs_Proc9(LocalA2, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + (gFloor_0.F0 + 1)).F0
        Local9C = gFloor_0.F4(Local92 + (gFloor_0.F0 + 1)).F4
        LocalA0 = gFloor_0.F4(Local92 + (gFloor_0.F0 + 1)).F8
        Call undefs_Proc9(LocalA2, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + (gFloor_0.F0 + 1)).F0
        Local9C = gFloor_0.F4(Local92 + (gFloor_0.F0 + 1)).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92).F0
        Local9C = gFloor_0.F4(Local92).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        If LocalA2 > 50 Then
            gundefs_4.FD7B4 = LocalA2
            If LocalA6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            LocalA6 = 1
            LocalA2 = 0
        End If
        LocalA2 = LocalA2 + 1
        Call undefs_Proc1((LocalA2))
        gundefs_4.F0(LocalA2).FD4 = Local90
        gundefs_4.F0(LocalA2).FD8 = Local90 & "YSIDE2"
        gundefs_4.F0(LocalA2).F30 = 4
        Local98 = gFloor_0.F4(Local92 + gFloor_0.F0).F0
        Local9C = gFloor_0.F4(Local92 + gFloor_0.F0).F4
        LocalA0 = gFloor_0.F4(Local92 + gFloor_0.F0).F8
        Call undefs_Proc9(LocalA2, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + 2 * gFloor_0.F0 + 1).F0
        Local9C = gFloor_0.F4(Local92 + 2 * gFloor_0.F0 + 1).F4
        LocalA0 = gFloor_0.F4(Local92 + 2 * gFloor_0.F0 + 1).F8
        Call undefs_Proc9(LocalA2, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + 2 * gFloor_0.F0 + 1).F0
        Local9C = gFloor_0.F4(Local92 + 2 * gFloor_0.F0 + 1).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Local92 + gFloor_0.F0).F0
        Local9C = gFloor_0.F4(Local92 + gFloor_0.F0).F4
        LocalA0 = gFloor_3390
        Call undefs_Proc9(LocalA2, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        If LocalA2 > 50 Then
            gundefs_4.FD7B4 = LocalA2
            If LocalA6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            LocalA6 = 1
            LocalA2 = 0
        End If
    Next Local86
    LocalA2 = LocalA2 + 1
    Call undefs_Proc1((LocalA2))
    gundefs_4.F0(LocalA2).FD4 = Local90
    gundefs_4.F0(LocalA2).FD8 = Local90 & "BOTTOM"
    gundefs_4.F0(LocalA2).F30 = 4
    Local98 = gFloor_0.F4(1&).F0
    Local9C = gFloor_0.F4(1&).F4
    LocalA0 = gFloor_3390
    Call undefs_Proc9(LocalA2, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
    Local98 = gFloor_0.F4(gFloor_0.F0 + 1).F0
    Local9C = gFloor_0.F4(gFloor_0.F0 + 1).F4
    LocalA0 = gFloor_3390
    Call undefs_Proc9(LocalA2, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
    Local98 = gFloor_0.F4(gFloor_0.F0 + 1).F0
    Local9C = gFloor_0.F4(gFloor_0.F0 + 1).F4 + m34 * gFloor_0.F2
    LocalA0 = gFloor_3390
    Call undefs_Proc9(LocalA2, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
    Local98 = gFloor_0.F4(1&).F0
    Local9C = gFloor_0.F4(1&).F4 + m34 * gFloor_0.F2
    LocalA0 = gFloor_3390
    Call undefs_Proc9(LocalA2, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
    Me.MousePointer = 1
    gundefs_4.FD7B4 = LocalA2
    If LocalA6 > 0 Then
        Call undefs_Proc0(-1)
    Else
        Call undefs_Proc0(0)
    End If
End Sub

Public Sub SetFViewPort()
    Dim Local94G As Variant
    Dim Local96 As Integer
    Dim LocalA8J As Variant
    Dim LocalB8B As Variant
    If frmTwoDee.WindowState <> 1 And gFloor_3324 <> 0 Then
        ScaleMode = 0
        ScaleMode = 1
        Local94G = ScaleWidth
        Local96 = ScaleHeight
        ScaleWidth = Local94G * gFloor_3324 / Screen.TwipsPerPixelX
        ScaleHeight = Local96 * gFloor_3324 / Screen.TwipsPerPixelY
        ScaleLeft = -(ScaleWidth / 2) + gFloor_331C
        ScaleTop = -(ScaleHeight / 2) + gFloor_331E
        SetFOrigin gFloor_331C, gFloor_331E
    End If
End Sub

Public Sub SetFOrigin(NewOX As Integer, NewOY As Integer)
    gFloor_331C = NewOX
    gFloor_331E = NewOY
End Sub

Private Sub frmFloorLofter_Proc23(Arg1 As Integer, Arg2 As Integer)
    VertexMarker.Left = Arg1 - 4 * gFloor_3324
    VertexMarker.Top = Arg2 - 4 * gFloor_3324
    VertexMarker.Visible = -1
End Sub

Private Sub frmFloorLofter_Proc24()
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local86 = 1 To gFloor_0.F0
        If Not m3C(Local86) Then
            Load FLine(Local86)
            m3C(Local86) = -1
        End If
        Local88 = gFloor_3322 * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local86 - 1
        FLine(Local86).X1 = gFloor_0.F4(Local88).F0
        FLine(Local86).Y1 = gFloor_0.F4(Local88).F8
        FLine(Local86).X2 = gFloor_0.F4(Local88 + 1).F0
        FLine(Local86).Y2 = gFloor_0.F4(Local88 + 1).F8
        FLine(Local86).Visible = -1
        If Not m54(Local86) Then
            Load VertexBlock(Local86)
            m54(Local86) = -1
        End If
        VertexBlock(Local86).Left = gFloor_0.F4(Local88).F0 - 4 * gFloor_3324
        VertexBlock(Local86).Top = gFloor_0.F4(Local88).F8 - 4 * gFloor_3324
        VertexBlock(Local86).Visible = -1
    Next Local86
    If Not m54(Local86) Then
        Load VertexBlock(Local86)
        m54(Local86) = -1
    End If
    Local88 = gFloor_3322 * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local86 - 1
    VertexBlock(Local86).Left = gFloor_0.F4(Local88).F0 - 4 * gFloor_3324
    VertexBlock(Local86).Top = gFloor_0.F4(Local88).F8 - 4 * gFloor_3324
    VertexBlock(Local86).Visible = -1
    Me.Base.X1 = gFloor_0.F4(1&).F0
    Me.Base.Y1 = gFloor_3390
    Me.Base.X2 = gFloor_0.F4(gFloor_0.F0 + 1).F0
    Me.Base.Y2 = gFloor_3390
    Local88 = gFloor_3322 * (gFloor_0.F0 + 1) - gFloor_0.F0
    Me.LeftSide.X1 = gFloor_0.F4(Local88).F0
    Me.LeftSide.Y1 = gFloor_0.F4(Local88).F8
    Me.LeftSide.X2 = gFloor_0.F4(Local88).F0
    Me.LeftSide.Y2 = Me.Base.Y1
    Me.RightSide.X1 = gFloor_0.F4(Local88 + gFloor_0.F0).F0
    Me.RightSide.Y1 = gFloor_0.F4(Local88 + gFloor_0.F0).F8
    Me.RightSide.X2 = gFloor_0.F4(Local88 + gFloor_0.F0).F0
    Me.RightSide.Y2 = Me.Base.Y2
    frmFloorLofter_Proc23 gFloor_331C, gFloor_331E
End Sub

Private Sub frmFloorLofter_Proc25(Arg1 As Single, Arg2 As Single, Arg3 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local86 = 1 To gFloor_0.F0 + 1
        Local88 = gFloor_3322 * (gFloor_0.F0 + 1) - gFloor_0.F0 + Local86 - 1
        If Abs(gFloor_0.F4(Local88).F0 - Arg1) + Abs(gFloor_0.F4(Local88).F8 - Arg2) < 16 Then
            MousePointer = 2
            Exit For
        Else
            If Abs(Me.Base.Y1 - Arg2) < 4 Then
                MousePointer = 2
            Else
                MousePointer = 1
            End If
        End If
    Next Local86
End Sub

Private Sub frmFloorLofter_Proc26(Arg1 As Integer)
    Dim Local86 As Integer
    For Local86 = 1 To gFloor_0.F0 + 1
        If m54(Local86) Then
            VertexBlock(Local86).FillColor = 49152
        Else
            Unload VertexBlock(Local86)
        End If
    Next Local86
    If m54(Arg1) Then
        VertexBlock(Arg1).FillColor = 8454143
    Else
        Unload VertexBlock(Local86)
    End If
End Sub

Private Sub frmFloorLofter_Proc27()
    Me.Base.X1 = 64 - gFloor_0.F0 * 64 / 2 - 64 * gFloor_3324
    Me.Base.Y1 = gFloor_3390 * gFloor_3324
    Me.Base.X2 = 64 + gFloor_0.F0 * 64 / 2 - 64 * gFloor_3324
    Me.Base.Y2 = gFloor_3390 * gFloor_3324
    Me.LeftSide.X1 = gFloor_0.F0 * 64 / 2 * gFloor_3324
    Me.LeftSide.Y1 = 0 * gFloor_3324
    Me.LeftSide.X2 = gFloor_0.F0 * 64 / 2 * gFloor_3324
    Me.LeftSide.Y2 = gFloor_3390 * gFloor_3324
    Me.RightSide.X1 = gFloor_0.F0 * 64 / 2 * gFloor_3324
    Me.RightSide.Y1 = 0 * gFloor_3324
    Me.RightSide.X2 = gFloor_0.F0 * 64 / 2 * gFloor_3324
    Me.RightSide.Y2 = gFloor_3390 * gFloor_3324
    Me.txtFloorLevel.Caption = gFloor_3322
    Me.Shape1.Width = Me.Width
    Me.Line1.X1 = Me.Width
End Sub

Private Function frmFloorLofter_Proc28(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Integer) As Integer
    Dim Unused8C As Long
    Dim Local90 As Single
    Dim Local94 As String
    Dim Local98 As Single
    Dim Local9C As Single
    Dim LocalA0 As Single
    Local94 = "Floor"
    m38 = Val(Me.txtRendScale.Text)
    Local90 = gFloor_0.F4(Arg3).F8
    If Local90 = gFloor_0.F4(Arg3 + 1).F8 And Local90 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F8 And Local90 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F8 Then
        Arg4 = Arg4 + 1
        Call undefs_Proc1((Arg4))
        gundefs_4.F0(Arg4).FD4 = Local94
        gundefs_4.F0(Arg4).FD8 = Local94 & "TOP"
        gundefs_4.F0(Arg4).F30 = 4
        Local98 = gFloor_0.F4(Arg3).F0
        Local9C = gFloor_0.F4(Arg3).F4
        LocalA0 = gFloor_0.F4(Arg3).F8
        Call undefs_Proc9(Arg4, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Arg3 + 1).F0
        Local9C = gFloor_0.F4(Arg3 + 1).F4
        LocalA0 = gFloor_0.F4(Arg3 + 1).F8
        Call undefs_Proc9(Arg4, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F0
        Local9C = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F4
        LocalA0 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F8
        Call undefs_Proc9(Arg4, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        Local98 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F0
        Local9C = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F4
        LocalA0 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F8
        Call undefs_Proc9(Arg4, 4, Local98 * m38, Local9C * m38, -LocalA0 * m38)
        frmFloorLofter_Proc28 = 0
        If Arg4 > 100 Then
            gundefs_4.FD7B4 = Arg4
            If Arg1 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Arg1 = 1
            Arg4 = 0
        End If
    Else
        If gFloor_3330(Arg2) = 0 Then
            Arg4 = Arg4 + 1
            Call undefs_Proc1((Arg4))
            gundefs_4.F0(Arg4).FD4 = Local94
            gundefs_4.F0(Arg4).FD8 = Local94 & "TOP"
            gundefs_4.F0(Arg4).F30 = 3
            Local98 = gFloor_0.F4(Arg3).F0
            Local9C = gFloor_0.F4(Arg3).F4
            LocalA0 = gFloor_0.F4(Arg3).F8
            Call undefs_Proc9(Arg4, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            Local98 = gFloor_0.F4(Arg3 + 1).F0
            Local9C = gFloor_0.F4(Arg3 + 1).F4
            LocalA0 = gFloor_0.F4(Arg3 + 1).F8
            Call undefs_Proc9(Arg4, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            Local98 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F0
            Local9C = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F4
            LocalA0 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F8
            Call undefs_Proc9(Arg4, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            Arg4 = Arg4 + 1
            Call undefs_Proc1((Arg4))
            gundefs_4.F0(Arg4).FD4 = Local94
            gundefs_4.F0(Arg4).FD8 = Local94 & "TOP"
            gundefs_4.F0(Arg4).F30 = 3
            Local98 = gFloor_0.F4(Arg3).F0
            Local9C = gFloor_0.F4(Arg3).F4
            LocalA0 = gFloor_0.F4(Arg3).F8
            Call undefs_Proc9(Arg4, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            Local98 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F0
            Local9C = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F4
            LocalA0 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F8
            Call undefs_Proc9(Arg4, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            Local98 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F0
            Local9C = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F4
            LocalA0 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F8
            Call undefs_Proc9(Arg4, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
            frmFloorLofter_Proc28 = -1
            If Arg4 > 100 Then
                gundefs_4.FD7B4 = Arg4
                If Arg1 > 0 Then
                    Call undefs_Proc0(-1)
                Else
                    Call undefs_Proc0(0)
                End If
                Arg1 = 1
                Arg4 = 0
            End If
        Else
            If gFloor_3330(Arg2) = -1 Then
                Arg4 = Arg4 + 1
                Call undefs_Proc1((Arg4))
                gundefs_4.F0(Arg4).FD4 = Local94
                gundefs_4.F0(Arg4).FD8 = Local94 & "TOP"
                gundefs_4.F0(Arg4).F30 = 3
                Local98 = gFloor_0.F4(Arg3 + 1).F0
                Local9C = gFloor_0.F4(Arg3 + 1).F4
                LocalA0 = gFloor_0.F4(Arg3 + 1).F8
                Call undefs_Proc9(Arg4, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                Local98 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F0
                Local9C = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F4
                LocalA0 = gFloor_0.F4(Arg3 + 1 + gFloor_0.F0 + 1).F8
                Call undefs_Proc9(Arg4, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                Local98 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F0
                Local9C = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F4
                LocalA0 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F8
                Call undefs_Proc9(Arg4, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                Arg4 = Arg4 + 1
                Call undefs_Proc1((Arg4))
                gundefs_4.F0(Arg4).FD4 = Local94
                gundefs_4.F0(Arg4).FD8 = Local94 & "TOP"
                gundefs_4.F0(Arg4).F30 = 3
                Local98 = gFloor_0.F4(Arg3 + 1).F0
                Local9C = gFloor_0.F4(Arg3 + 1).F4
                LocalA0 = gFloor_0.F4(Arg3 + 1).F8
                Call undefs_Proc9(Arg4, 1, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                Local98 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F0
                Local9C = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F4
                LocalA0 = gFloor_0.F4(Arg3 + gFloor_0.F0 + 1).F8
                Call undefs_Proc9(Arg4, 2, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                Local98 = gFloor_0.F4(Arg3).F0
                Local9C = gFloor_0.F4(Arg3).F4
                LocalA0 = gFloor_0.F4(Arg3).F8
                Call undefs_Proc9(Arg4, 3, Local98 * m38, Local9C * m38, -LocalA0 * m38)
                frmFloorLofter_Proc28 = -1
                If Arg4 > 100 Then
                    gundefs_4.FD7B4 = Arg4
                    If Arg1 > 0 Then
                        Call undefs_Proc0(-1)
                    Else
                        Call undefs_Proc0(0)
                    End If
                    Arg1 = 1
                    Arg4 = 0
                End If
            Else
                Call MsgBox("Don't know what to do with this!", 0&)
            End If
        End If
    End If
End Function

Private Sub frmFloorLofter_Proc29()
    ' (empty)
End Sub

Private Sub frmFloorLofter_Proc30()
    Dim Local86 As Integer
    For Local86 = 0 To 1089
        gFloor_0.F4(Local86).F0 = 0
        gFloor_0.F4(Local86).F4 = 0
        gFloor_0.F4(Local86).F8 = 0
    Next Local86
    For Local86 = 1 To 100
        If m3C(Local86) Then
            FLine(Local86).Visible = 0
            Unload FLine(Local86)
            m3C(Local86) = 0
        End If
    Next Local86
    For Local86 = 1 To 100
        If m54(Local86) Then
            VertexBlock(Local86).Visible = 0
            Unload VertexBlock(Local86)
            m54(Local86) = 0
        End If
    Next Local86
    frmFloorLofter_Proc32
    gFloor_3324 = 1
    gFloor_332C = 8
    gFloor_3322 = 1
    gFloor_3390 = 64
    gFloor_0.F0 = Val(Me.txtFloorX.Text)
    gFloor_0.F2 = Val(Me.txtFloorY.Text)
    SetFViewPort
    frmFloorLofter_Proc27
End Sub

Private Sub frmFloorLofter_Proc31()
    Dim Local86 As Integer
    For Local86 = 1 To gFloor_0.F0
        If gFloor_3360(Local86) = 0 Then
            Load chkRevTriangle(Local86)
            gFloor_3360(Local86) = -1
        End If
        Me.chkRevTriangle(Local86).Left = gFloor_0.F4(Local86).F0 + (gFloor_0.F4(Local86 + 1).F0 - gFloor_0.F4(Local86).F0) / 2 - 4 * gFloor_3324
        Me.chkRevTriangle(Local86).Top = gFloor_3390 / 2 - 4 * gFloor_3324
        If m3A = -1 Then
            Me.chkRevTriangle(Local86).Visible = -1
        Else
            Me.chkRevTriangle(Local86).Visible = 0
        End If
    Next Local86
End Sub

Private Sub frmFloorLofter_Proc32()
    Dim Local86 As Integer
    For Local86 = 1 To 33
        If gFloor_3360(Local86) = -1 Then
            Me.chkRevTriangle(Local86).Visible = 0
            Unload chkRevTriangle(Local86)
        End If
        gFloor_3360(Local86) = 0
    Next Local86
    For Local86 = 1 To 1089
        gFloor_3330(Local86) = 0
    Next Local86
End Sub

Private Sub frmFloorLofter_Proc33(Arg1 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local86 = 1 To gFloor_0.F0
        Local88 = (Arg1 - 1) * gFloor_0.F0 + Local86
        If gFloor_3330(Local88) = -1 Then
            Me.chkRevTriangle(Local86).Value = 1
        Else
            Me.chkRevTriangle(Local86).Value = 0
        End If
    Next Local86
End Sub

Private Sub ZoomIn2X_Click()
    gFloor_3324 = gFloor_3324 / 2
    SetFViewPort
    frmFloorLofter_Proc24
    frmFloorLofter_Proc31
End Sub

Private Sub ZoomOut2X_Click()
    gFloor_3324 = gFloor_3324 * 2
    SetFViewPort
    frmFloorLofter_Proc24
    frmFloorLofter_Proc31
End Sub

Private Sub frmFloorLofter_Proc36()
    Dim Local94G As Variant
    Dim Local98D As String
    Dim LocalA8J As Variant
    Dim LocalB8B As Variant
    Dim UnusedBA As Integer
    Dim LocalBC As Byte
    Dim LocalBE As Byte
    Dim LocalC4 As Long
    Dim LocalC8J As String
    On Error GoTo L1D7
    gUNMAIN_0.ServerDisable
    frmDialogs.FHmapOpen.filename = ""
    frmDialogs.FHmapOpen.Action = 1
    gUNMAIN_0.ServerEnable
    If frmDialogs.FHmapOpen.filename <> "" Then
        Local94G = FreeFile()
        Open frmDialogs.FHmapOpen.filename For Binary Access Read As #Local94G
        Seek #Local94G, 129&
        If EOF(Local94G) Then
        Else
            LocalC4 = 1&
            MousePointer = 11
            Do While LocalC4 < 64001 And Not EOF(Local94G)
                Get #Local94G, , LocalBC
                If LocalBC >= 192 Then
                    LocalBE = LocalBC - 192
                    Get #Local94G, , LocalBC
                    For LocalA8J = 1 To LocalBE
                        gFloor_3378(LocalC4) = LocalBC
                        LocalC4 = LocalC4 + 1&
                    Next LocalA8J
                Else
                    gFloor_3378(LocalC4) = LocalBC
                    LocalC4 = LocalC4 + 1&
                End If
            Loop
            MousePointer = 0
        End If
        Close #Local94G
    End If
    frmFloorLofter_Proc37
    Exit Sub
    On Error GoTo 0
    Close #Local94G
    Exit Sub
    On Error GoTo 0
    Call MsgBox("Couldn't open PCX hight map Check Format (320x200)", 48&)
    Exit Sub
L1D7:
    gUNMAIN_0.ServerEnable
End Sub

Private Sub frmFloorLofter_Proc37()
    Dim Local86 As Integer
    Dim Local88 As Integer
    For Local88 = 1 To gFloor_0.F2 + 1
        For Local86 = 1 To gFloor_0.F0 + 1
            gFloor_0.F4((Local88 - 1) * (gFloor_0.F0 + 1) + Local86).F8 = -gFloor_3378((Local88 - 1) * 320 + Local86) * 16
        Next Local86
    Next Local88
    SetFViewPort
    frmFloorLofter_Proc27
    frmFloorLofter_Proc31
    frmFloorLofter_Proc33 gFloor_3322
    frmFloorLofter_Proc24
End Sub

Private Sub frmFloorLofter_Proc38()
    Dim Local86 As Integer
    For Local86 = 1 To 33
        If gFloor_3360(Local86) = -1 Then
            Me.chkRevTriangle(Local86).Visible = 0
            Unload chkRevTriangle(Local86)
        End If
        gFloor_3360(Local86) = 0
    Next Local86
    For Local86 = 1 To 100
        If m3C(Local86) Then
            FLine(Local86).Visible = 0
            Unload FLine(Local86)
            m3C(Local86) = 0
        End If
    Next Local86
    For Local86 = 1 To 100
        If m54(Local86) Then
            VertexBlock(Local86).Visible = 0
            Unload VertexBlock(Local86)
            m54(Local86) = 0
        End If
    Next Local86
End Sub

