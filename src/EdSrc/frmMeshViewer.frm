VERSION 5.00
Begin VB.Form frmMeshViewer 
   Caption         =   "Mesh Browser"
   BorderStyle     =   3
   Icon            =   "frmMeshViewer.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   5460
   ClientLeft      =   945
   ClientTop       =   3150
   ClientWidth     =   6915
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.Frame Frame2 
      Caption         =   "Texture"
      Height          =   5355
      Left            =   7080
      Top             =   60
      Width           =   4275
      TabIndex        =   22
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.CommandButton ApplyTexture 
         Caption         =   "Apply"
         Height          =   255
         Left            =   1560
         Top             =   480
         Width           =   1335
         TabIndex        =   39
      End
      Begin VB.CommandButton Command5 
         Caption         =   "<- Add"
         Height          =   255
         Left            =   3000
         Top             =   540
         Width           =   1155
         TabIndex        =   30
      End
      Begin VB.CommandButton Command4 
         Caption         =   "Remove ->"
         Height          =   255
         Left            =   3000
         Top             =   840
         Width           =   1155
         TabIndex        =   29
      End
      Begin VB.CommandButton Command3 
         Caption         =   "Browse"
         Height          =   255
         Left            =   3000
         Top             =   240
         Width           =   1155
         TabIndex        =   28
      End
      Begin VB.CommandButton Command2 
         Caption         =   "<"
         Height          =   315
         Left            =   60
         Top             =   780
         Width           =   210
         TabIndex        =   27
         Tag             =   "Previous mesh"
      End
      Begin VB.CommandButton Command1 
         Caption         =   ">"
         Height          =   315
         Left            =   270
         Top             =   780
         Width           =   210
         TabIndex        =   26
         Tag             =   "Next mesh"
      End
      Begin VB.ComboBox Combo1 
         Height          =   315
         Left            =   540
         Top             =   780
         Width           =   2355
         Text            =   "Combo1"
         TabIndex        =   24
      End
      Begin VB.PictureBox Picture1 
         BackColor       =   &H00000000&
         Height          =   4110
         Left            =   120
         Top             =   1140
         Width           =   4050
         TabIndex        =   23
         ScaleMode       =   3
      End
      Begin VB.Label Label5 
         Caption         =   "Current Texture:"
         Height          =   255
         Left            =   120
         Top             =   540
         Width           =   1455
         TabIndex        =   25
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Animation Control"
      Height          =   5355
      Left            =   4440
      Top             =   60
      Width           =   2415
      TabIndex        =   1
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   1
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.CheckBox AutoDolly 
         Caption         =   "Auto Dolly"
         Height          =   255
         Left            =   120
         Top             =   3540
         Width           =   1275
         TabIndex        =   42
         Tag             =   "Continuously rotate the mesh"
      End
      Begin VB.CommandButton Command6 
         Caption         =   "Home"
         Height          =   255
         Left            =   1500
         Top             =   3480
         Width           =   795
         Enabled         =   0   'False
         TabIndex        =   41
      End
      Begin VB.CheckBox ShowSelection 
         Caption         =   "Show selection"
         Height          =   255
         Left            =   120
         Top             =   4020
         Width           =   1755
         Enabled         =   0   'False
         TabIndex        =   40
      End
      Begin VB.CommandButton PanDown 
         Height          =   255
         Left            =   1740
         Top             =   3120
         Width           =   255
         Enabled         =   0   'False
         TabIndex        =   38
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
      Begin VB.CommandButton PanRight 
         Height          =   255
         Left            =   1980
         Top             =   2880
         Width           =   255
         Enabled         =   0   'False
         TabIndex        =   37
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
      Begin VB.CommandButton PanLeft 
         Height          =   255
         Left            =   1500
         Top             =   2880
         Width           =   255
         Enabled         =   0   'False
         TabIndex        =   36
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
      Begin VB.CommandButton PanUp 
         Height          =   255
         Left            =   1740
         Top             =   2640
         Width           =   255
         Enabled         =   0   'False
         TabIndex        =   35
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
      Begin VB.OptionButton ModeView 
         Caption         =   "View It"
         Height          =   255
         Left            =   120
         Top             =   4620
         Width           =   855
         Enabled         =   0   'False
         TabIndex        =   33
         Tag             =   "See texture-mapped mesh"
      End
      Begin VB.OptionButton ModeTexture 
         Caption         =   "Texture It"
         Height          =   255
         Left            =   1200
         Top             =   4620
         Width           =   1095
         Enabled         =   0   'False
         TabIndex        =   32
         Tag             =   "See mesh polygons"
      End
      Begin VB.CheckBox RotateAround 
         Caption         =   "Rotate Around"
         Height          =   255
         Left            =   120
         Top             =   3780
         Width           =   1755
         Enabled         =   0   'False
         TabIndex        =   31
         Value           =   1
      End
      Begin VB.OptionButton ViewPolys 
         Caption         =   "Polygons"
         Height          =   255
         Left            =   120
         Top             =   2940
         Width           =   1335
         TabIndex        =   21
         Tag             =   "See mesh polygons"
      End
      Begin VB.CommandButton Close 
         Caption         =   "&Close"
         Height          =   315
         Left            =   1620
         Top             =   4980
         Width           =   675
         TabIndex        =   3
         Cancel          =   -1  'True
         Tag             =   "Close this window"
      End
      Begin VB.CommandButton SeqMinus 
         Caption         =   "<"
         Height          =   315
         Left            =   60
         Top             =   1320
         Width           =   210
         TabIndex        =   19
         Tag             =   "Previous sequence"
      End
      Begin VB.CommandButton SeqPlus 
         Caption         =   ">"
         Height          =   315
         Left            =   270
         Top             =   1320
         Width           =   210
         TabIndex        =   18
         Tag             =   "Next sequence"
      End
      Begin VB.CommandButton MeshPlus 
         Caption         =   ">"
         Height          =   315
         Left            =   270
         Top             =   600
         Width           =   210
         TabIndex        =   16
         Tag             =   "Next mesh"
      End
      Begin VB.CommandButton MeshMinus 
         Caption         =   "<"
         Height          =   315
         Left            =   60
         Top             =   600
         Width           =   210
         TabIndex        =   17
         Tag             =   "Previous mesh"
      End
      Begin VB.CommandButton Refresh 
         Caption         =   "&Refresh"
         Height          =   315
         Left            =   840
         Top             =   4980
         Width           =   735
         TabIndex        =   15
         Tag             =   "Refresh the mesh list"
      End
      Begin VB.OptionButton ViewTextured 
         Caption         =   "Textured"
         Height          =   255
         Left            =   120
         Top             =   2700
         Width           =   1335
         TabIndex        =   14
         Value           =   -1  'True
         Tag             =   "See texture-mapped mesh"
      End
      Begin VB.CommandButton FramePlay 
         Caption         =   "Play >>"
         Height          =   255
         Left            =   1200
         Top             =   2040
         Width           =   855
         TabIndex        =   12
         Tag             =   "Play/stop this animation"
      End
      Begin VB.CommandButton FramePlus 
         Caption         =   ">"
         Height          =   255
         Left            =   840
         Top             =   2040
         Width           =   255
         TabIndex        =   11
         Tag             =   "View next frame"
      End
      Begin VB.CommandButton FrameMinus 
         Caption         =   "<"
         Height          =   255
         Left            =   600
         Top             =   2040
         Width           =   255
         TabIndex        =   10
         Tag             =   "View previous frame"
      End
      Begin VB.CommandButton FrameZero 
         Caption         =   "0"
         Height          =   255
         Left            =   120
         Top             =   2040
         Width           =   375
         TabIndex        =   9
         Tag             =   "Go to first frame"
      End
      Begin VB.ComboBox AnimSeqCombo 
         Style           =   2
         Height          =   315
         Left            =   510
         Top             =   1320
         Width           =   1815
         TabIndex        =   7
         Tag             =   "Animation sequence to view"
      End
      Begin VB.ComboBox MeshCombo 
         Style           =   2
         Height          =   315
         Left            =   540
         Top             =   600
         Width           =   1815
         TabIndex        =   5
         Sorted          =   -1  'True
         Tag             =   "Mesh to view"
      End
      Begin VB.CommandButton Help 
         Caption         =   "&Help"
         Height          =   315
         Left            =   120
         Top             =   4980
         Width           =   675
         TabIndex        =   2
         Tag             =   "Get help"
      End
      Begin VB.Label Label6 
         Caption         =   "Mode:"
         Height          =   255
         Left            =   120
         Top             =   4380
         Width           =   1095
         Enabled         =   0   'False
         TabIndex        =   34
      End
      Begin VB.Label Label3 
         Caption         =   "Options:"
         Height          =   255
         Left            =   120
         Top             =   3300
         Width           =   1455
         TabIndex        =   20
      End
      Begin VB.Label Label4 
         Caption         =   "View:"
         Height          =   255
         Left            =   120
         Top             =   2460
         Width           =   1095
         TabIndex        =   13
      End
      Begin VB.Label FrameLabel 
         Caption         =   "Frame 0 of 0"
         Height          =   255
         Left            =   120
         Top             =   1800
         Width           =   1815
         TabIndex        =   8
      End
      Begin VB.Label Label2 
         Caption         =   "Animation Sequence:"
         Height          =   255
         Left            =   120
         Top             =   1080
         Width           =   1575
         TabIndex        =   6
      End
      Begin VB.Label Label1 
         Caption         =   "Mesh:"
         Height          =   255
         Left            =   120
         Top             =   360
         Width           =   1815
         TabIndex        =   4
      End
   End
   Begin VB.PictureBox MeshCamHolder 
      BackColor       =   &H00000000&
      Height          =   5430
      Left            =   0
      Top             =   0
      Width           =   4440
      TabIndex        =   0
      ScaleMode       =   3
   End
End
Attribute VB_Name = "frmMeshViewer"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer
Dim m36 As Integer
Dim m38 As Integer

Public Function GetCurrent() As String
    GetCurrent = MeshCombo.Text
End Function

Private Sub Close_Click()
    Unload Me
End Sub

Private Sub Form_Load()
    Dim Local88 As String
    gUNMAIN_0.SetOnTop Me, "MeshViewer", 2
    UpdateMeshList "Open"
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
    gUNMAIN_0.ServerExec "CAMERA CLOSE NAME=MeshViewCam"
End Sub

Public Sub UpdateMeshList(Cmd As String)
    Dim Local88K As String
    Dim Local8C As String
    MeshCombo.Clear
    Local88K = gUNMAIN_0.ServerGetProp("OBJ", "Query Type=Mesh")
    Do
        Local8C = undefs_Proc32(Local88K)
        If Local8C = "" Then
            Exit Do
        End If
        MeshCombo.AddItem Local8C
    Loop
    If MeshCombo.ListCount > 0 Then
        MeshCombo.ListIndex = 0
    End If
    UpdateFrameList Cmd
End Sub

Public Sub UpdateFrameList(Cmd As String)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8C As String
    AnimSeqCombo.Clear
    If MeshCombo.ListIndex >= 0 Then
        Local88 = Val(gUNMAIN_0.ServerGetProp("MESH", "NUMANIMSEQS" & " NAME=" & undefs_Proc31((MeshCombo.List(MeshCombo.ListIndex)))))
        For Local86 = 0 To Local88 - 1
            Local8C = Trim(gUNMAIN_0.ServerGetProp("MESH", "ANIMSEQ" & " NAME=" & undefs_Proc31((MeshCombo.List(MeshCombo.ListIndex))) & " NUM=" & Trim(Str(Local86))))
            If Local8C <> "" Then
                AnimSeqCombo.AddItem Local8C
            End If
        Next Local86
        If AnimSeqCombo.ListCount > 0 Then
            AnimSeqCombo.ListIndex = 0
        End If
    End If
    UpdateFrame Cmd
End Sub

Public Sub UpdateFrame(Cmd As String)
    m34 = 0
    If AnimSeqCombo.ListCount > 0 Then
        m36 = Val(Right(AnimSeqCombo.Text, 3&))
    Else
        m36 = 0
    End If
    UpdateFrameCaption Cmd
End Sub

Public Sub UpdateFrameCaption(Cmd As String)
    Dim Local88 As String
    If UCase(Cmd) = "OPEN" Then
        Local88 = " XR=" & Trim(Str(MeshCamHolder.ScaleWidth)) & " YR=" & Trim(Str(MeshCamHolder.ScaleHeight))
    End If
    If m38 Then
        FrameLabel.Caption = "Playing " & Trim(Str(m36)) & " frames..."
    Else
        FrameLabel.Caption = "Frame " & Trim(Str(m34 + 0)) & " of " & Trim(Str(m36))
    End If
    If MeshCombo.ListCount <= 0 Then
        gUNMAIN_0.ServerExec "CAMERA CLOSE NAME=MeshViewCam"
    Else
        gUNMAIN_0.ServerExec "CAMERA " & Cmd & " NAME=MeshViewCam X=0 Y=0" & " MESH=" & undefs_Proc31((MeshCombo.Text)) & " REN=" & Trim(Str(18)) & " FLAGS=" & Trim(Str(8704 + IIf(m38, 4, 0) + IIf(m38 = 1 Or AutoDolly.Value, 16384, 0) + IIf(AutoDolly.Value, 64, 0) + IIf(ViewPolys.Value, 16, 0))) & " HWND=" & Trim(Str(MeshCamHolder.hwnd)) & " MISC1=" & Trim(Left(Right(AnimSeqCombo.Text, 7&), 3&)) & " MISC2=" & Trim(Str(m34)) & Local88
    End If
End Sub

Private Sub FramePlay_Click()
    If m38 = 1 Then
        FramePlay.Caption = "Play >>"
        FrameZero.Enabled = -1
        FrameMinus.Enabled = -1
        FramePlus.Enabled = -1
        m38 = 0
    Else
        FramePlay.Caption = "Stop"
        FrameZero.Enabled = 0
        FrameMinus.Enabled = 0
        FramePlus.Enabled = 0
        m38 = 1
    End If
    UpdateFrameCaption "Update"
End Sub

Private Sub FrameZero_Click()
    m34 = 0
    UpdateFrameCaption "Update"
End Sub

Private Sub FrameMinus_Click()
    m34 = m34 - 1
    If m34 < 0 Then
        m34 = m36 - 1
    End If
    If m34 < 0 Then
        m34 = 0
    End If
    UpdateFrameCaption "Update"
End Sub

Private Sub FramePlus_Click()
    m34 = m34 + 1
    If m34 >= m36 Then
        m34 = 0
    End If
    UpdateFrameCaption "Update"
End Sub

Private Sub Refresh_Click()
    UpdateMeshList "Update"
End Sub

Private Sub MeshCombo_Click()
    UpdateFrameList "Update"
End Sub

Private Sub AnimSeqCombo_Click()
    UpdateFrame "Update"
End Sub

Private Sub MeshMinus_Click()
    If MeshCombo.ListIndex >= 0 Then
        If MeshCombo.ListIndex > 0 Then
            MeshCombo.ListIndex = MeshCombo.ListIndex - 1
        Else
            If MeshCombo.ListCount > 0 Then
                MeshCombo.ListIndex = MeshCombo.ListCount - 1
            End If
        End If
    End If
End Sub

Private Sub MeshPlus_Click()
    If MeshCombo.ListIndex >= 0 Then
        If MeshCombo.ListIndex + 1 < MeshCombo.ListCount Then
            MeshCombo.ListIndex = MeshCombo.ListIndex + 1
        Else
            MeshCombo.ListIndex = 0
        End If
    End If
End Sub

Private Sub SeqMinus_Click()
    If AnimSeqCombo.ListIndex >= 0 Then
        If AnimSeqCombo.ListIndex > 0 Then
            AnimSeqCombo.ListIndex = AnimSeqCombo.ListIndex - 1
        Else
            If AnimSeqCombo.ListCount > 0 Then
                AnimSeqCombo.ListIndex = AnimSeqCombo.ListCount - 1
            End If
        End If
    End If
End Sub

Private Sub SeqPlus_Click()
    If AnimSeqCombo.ListIndex >= 0 Then
        If AnimSeqCombo.ListIndex + 1 < AnimSeqCombo.ListCount Then
            AnimSeqCombo.ListIndex = AnimSeqCombo.ListIndex + 1
        Else
            AnimSeqCombo.ListIndex = 0
        End If
    End If
End Sub

Private Sub ViewPolys_Click()
    UpdateFrameCaption "Update"
End Sub

Private Sub ViewTextured_Click()
    UpdateFrameCaption "Update"
End Sub

Private Sub frmMeshViewer_Proc21()
    UpdateFrameCaption "Update"
End Sub

Private Sub AutoDolly_Click()
    UpdateFrameCaption "Update"
End Sub

