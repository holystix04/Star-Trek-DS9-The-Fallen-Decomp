VERSION 5.00
Begin VB.Form frmCameraHolder 
   BackColor       =   &H00000000&
   BorderStyle     =   3
   Icon            =   "frmCameraHolder.frx":0000
   LinkTopic       =   "Form2"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   6990
   ClientLeft      =   2640
   ClientTop       =   3150
   ClientWidth     =   6690
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Moveable        =   0   'False
   Begin VB.OLE LBox 
      BackColor       =   &H00808080&
      Height          =   150
      Left            =   4485
      Top             =   2880
      Width           =   150
      Visible         =   0   'False
      TabIndex        =   4
      MousePointer    =   15
   End
   Begin VB.OLE RBox 
      BackColor       =   &H00808080&
      Height          =   165
      Left            =   4560
      Top             =   3090
      Width           =   150
      Visible         =   0   'False
      TabIndex        =   3
      MousePointer    =   15
   End
   Begin VB.OLE VBar 
      BackColor       =   &H00808080&
      Height          =   1170
      Left            =   720
      Top             =   3240
      Width           =   135
      Visible         =   0   'False
      TabIndex        =   2
      MousePointer    =   9
   End
   Begin VB.OLE LBar 
      BackColor       =   &H00808080&
      Height          =   150
      Left            =   2220
      Top             =   4020
      Width           =   1815
      Visible         =   0   'False
      TabIndex        =   1
      MousePointer    =   7
   End
   Begin VB.OLE RBar 
      BackColor       =   &H00808080&
      Height          =   150
      Left            =   1800
      Top             =   3720
      Width           =   1815
      Visible         =   0   'False
      TabIndex        =   0
      MousePointer    =   7
   End
End
Attribute VB_Name = "frmCameraHolder"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public CX As Variant
Public CY As Variant
Public CXL As Variant
Public CYL As Integer
Dim m66 As Integer
Dim m68 As Integer
Dim Unused6A As Integer
Dim m6C As Variant
Dim m7C As Integer
Dim m7E As Integer
Dim m80 As Integer
Dim m82 As Integer

Private Sub Form_GotFocus()
    ZOrder 1
End Sub

Private Sub Form_Load()
    Dim Local88 As Long
    Local88 = GetWindow(frmMain.hwnd, 5&)
    Call SetWindowLongA(hwnd, -8&, Local88)
End Sub

Private Sub VBar_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    ZOrder
    If Button = 1 Then
        gUNMAIN_0.ServerExec "CAMERA HIDESTANDARD"
        m66 = 1
        m80 = X
    End If
End Sub

Private Sub VBar_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    If m66 And Button = 1 Then
        Local86 = VBar.Left + X - m80
        If Local86 < 0 Then
            VBar.Left = 0
        Else
            If Local86 > CXL - VBar.Width Then
                VBar.Left = CXL - VBar.Width
            Else
                VBar.Left = Local86
            End If
        End If
        LBox.Left = VBar.Left
        RBox.Left = VBar.Left
        LBar.Width = VBar.Left
        RBar.Left = VBar.Left + VBar.Width
        RBar.Width = CXL - (VBar.Left + VBar.Width)
        gUNMAIN_0.CameraVertRatio = VBar.Left / (CXL - VBar.Width)
    End If
End Sub

Private Sub VBar_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m66 Then
        frmMain.ResizeAll -1
    End If
    m66 = 0
End Sub

Private Sub LBar_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 1 Then
        gUNMAIN_0.ServerExec "CAMERA HIDESTANDARD"
        m68 = 1
        m82 = Y
    End If
End Sub

Private Sub LBar_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    If m68 And Button = 1 Then
        Local86 = LBar.Top + Y - m82
        If Local86 < 0 Then
            LBar.Top = 0
        Else
            If Local86 > CYL - LBar.Height Then
                LBar.Top = CYL - LBar.Height
            Else
                LBar.Top = Local86
            End If
        End If
        LBox.Top = LBar.Top
        gUNMAIN_0.CameraLeftRatio = LBar.Top / CSng(CY + CYL - LBar.Height)
    End If
End Sub

Private Sub LBar_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m68 Then
        frmMain.ResizeAll -1
    End If
    m68 = 0
End Sub

Private Sub RBar_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 1 Then
        gUNMAIN_0.ServerExec "CAMERA HIDESTANDARD"
        m6C = 1
        m82 = Y
    End If
End Sub

Private Sub RBar_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim Local86 As Integer
    If m6C And Button = 1 Then
        Local86 = RBar.Top + Y - m82
        If Local86 < 0 Then
            RBar.Top = 0
        Else
            If Local86 > CYL - RBar.Height Then
                RBar.Top = CYL - RBar.Height
            Else
                RBar.Top = Local86
            End If
        End If
        RBox.Top = RBar.Top
        gUNMAIN_0.CameraRightRatio = RBar.Top / CSng(CYL - RBar.Height)
    End If
End Sub

Private Sub RBar_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m6C Then
        frmMain.ResizeAll -1
    End If
    m6C = 0
End Sub

Private Sub LBox_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 1 Then
        gUNMAIN_0.ServerExec "CAMERA HIDESTANDARD"
        m7C = 1
        m68 = 1
        m66 = 1
        m80 = X - LBox.Left + VBar.Left
        m82 = Y - LBox.Top + LBar.Top
    End If
End Sub

Private Sub LBox_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m7C And Button = 1 Then
        VBar_MouseMove Button, Shift, X, Y
        LBar_MouseMove Button, Shift, X, Y
    End If
End Sub

Private Sub LBox_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m7C Then
        frmMain.ResizeAll -1
    End If
    m7C = 0
    m68 = 0
    m66 = 0
End Sub

Private Sub RBox_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 1 Then
        gUNMAIN_0.ServerExec "CAMERA HIDESTANDARD"
        m7E = 1
        m6C = 1
        m66 = 1
        m80 = X - RBox.Left + VBar.Left
        m82 = Y - RBox.Top + RBar.Top
    End If
End Sub

Private Sub RBox_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m7E And Button = 1 Then
        VBar_MouseMove Button, Shift, X, Y
        RBar_MouseMove Button, Shift, X, Y
    End If
End Sub

Private Sub RBox_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If m7E Then
        frmMain.ResizeAll -1
    End If
    m7E = 0
    m6C = 0
    m66 = 0
End Sub

Public Sub OpenCameras(Reopen As Boolean)
    ZOrder 1
    gUNMAIN_0.OpenCamera Reopen, 0, 0, VBar.Left / Screen.TwipsPerPixelX, LBar.Top / Screen.TwipsPerPixelY, 1737&, 13&, "Standard1V"
    gUNMAIN_0.OpenCamera Reopen, (VBar.Left + VBar.Width) / Screen.TwipsPerPixelX, 0, (CXL - VBar.Left - VBar.Width) / Screen.TwipsPerPixelX, RBar.Top / Screen.TwipsPerPixelY, 1737&, 14&, "Standard2V"
    gUNMAIN_0.OpenCamera Reopen, 0, (LBar.Top + LBar.Height) / Screen.TwipsPerPixelY, VBar.Left / Screen.TwipsPerPixelX, (CYL - LBar.Top - LBar.Height) / Screen.TwipsPerPixelY, 1993&, 5&, "Standard3V"
    gUNMAIN_0.OpenCamera Reopen, (VBar.Left + VBar.Width) / Screen.TwipsPerPixelX, (RBar.Top + RBar.Height) / Screen.TwipsPerPixelY, (CXL - VBar.Left - VBar.Width) / Screen.TwipsPerPixelX, (CYL - RBar.Top - RBar.Height) / Screen.TwipsPerPixelY, 1737&, 15&, "Standard4V"
End Sub

Public Sub SetPos()
    VBar.Visible = 0
    LBar.Visible = 0
    RBar.Visible = 0
    LBox.Visible = 0
    RBox.Visible = 0
    Width = frmMain.ScaleWidth
    Height = frmMain.ScaleHeight
    CX = 0
    CY = 0
    CXL = ScaleWidth
    CYL = ScaleHeight
    If ScaleWidth >= 160 * Screen.TwipsPerPixelX And ScaleHeight >= 120 * Screen.TwipsPerPixelY And gUNMAIN_0.Startup = 0 Then
        VBar.Top = 0
        VBar.Height = CYL
        VBar.Left = gUNMAIN_0.CameraVertRatio * (CXL - VBar.Width)
        If VBar.Left < 0 Then
            VBar.Left = 0
        End If
        If VBar.Left > CXL - VBar.Width Then
            VBar.Left = CXL - VBar.Width
        End If
        LBar.Left = 0
        LBar.Width = VBar.Left
        LBar.Top = gUNMAIN_0.CameraLeftRatio * (CYL - LBar.Height)
        If LBar.Top < 0 Then
            LBar.Top = 0
        End If
        If LBar.Top > CYL - LBar.Height Then
            LBar.Top = CYL - LBar.Height
        End If
        RBar.Left = VBar.Left + VBar.Width
        RBar.Width = CXL - (VBar.Left + VBar.Width)
        RBar.Top = gUNMAIN_0.CameraRightRatio * (CYL - RBar.Height)
        If RBar.Top < 0 Then
            RBar.Top = 0
        End If
        If RBar.Top > CYL - RBar.Height Then
            RBar.Top = CYL - RBar.Height
        End If
        LBox.Left = VBar.Left
        LBox.Top = LBar.Top
        RBox.Left = VBar.Left
        RBox.Top = RBar.Top
        VBar.Visible = -1
        LBar.Visible = -1
        RBar.Visible = -1
        LBox.Visible = -1
        RBox.Visible = -1
    End If
End Sub

