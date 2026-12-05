VERSION 5.00
Begin VB.Form frmTexProp 
   Caption         =   "Texture Properties"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmTexProp.frx":0000
   LinkTopic       =   "Form8"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   123
   ClientHeight    =   4695
   ClientLeft      =   3630
   ClientTop       =   3945
   ClientWidth     =   5385
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton Clear 
      Caption         =   "Clear"
      Height          =   315
      Left            =   1500
      Top             =   0
      Width           =   975
      TabIndex        =   2
   End
   Begin VB.ComboBox Zoom 
      Style           =   2
      Height          =   315
      Left            =   120
      Top             =   0
      Width           =   1335
      TabIndex        =   1
   End
   Begin VB.PictureBox Holder 
      BackColor       =   &H00000000&
      Height          =   4335
      Left            =   0
      Top             =   360
      Width           =   5415
      TabIndex        =   0
      BorderStyle     =   0
   End
End
Attribute VB_Name = "frmTexProp"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer

Private Sub Clear_Click()
    gUNMAIN_0.ServerExec "TEXTURE CLEAR NAME=" & undefs_Proc31((Caption))
End Sub

Private Sub Form_Load()
    m34 = -1
    gUNMAIN_0.SetOnTop Me, "TextureProperties", 2
    Zoom.AddItem "25%"
    Zoom.AddItem "50%"
    Zoom.AddItem "100%"
    Zoom.AddItem "200%"
    Zoom.ListIndex = 2
    m34 = 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
    gUNMAIN_0.ServerExec "CAMERA CLOSE NAME=TexPropCam"
End Sub

Public Sub SetTexture(Name As String)
    Dim Local88 As String
    Dim Local90 As Double
    Caption = Name
    Local88 = gUNMAIN_0.ServerGetProp("Texture", "SIZE TEXTURE=" & Caption)
    If InStr(1&, Local88, ",", 0&) >= 0& Then
        Holder.Visible = 0
        Local90 = Val(Zoom.Text) / 100
        Holder.Width = Local90 * Screen.TwipsPerPixelX * Val(Local88)
        Holder.Height = Local90 * Screen.TwipsPerPixelY * Val(Mid(Local88, InStr(1&, Local88, ",", 0&) + 1&))
        If Holder.Width < Clear.Left + Clear.Width Then
            Width = Clear.Left + Clear.Width + Width - ScaleWidth
        Else
            Width = Holder.Width + Width - ScaleWidth
        End If
        Height = Holder.Height + Holder.Top + Height - ScaleHeight
        gUNMAIN_0.ServerExec "CAMERA OPEN " & " TEXTURE=" & undefs_Proc31((Caption)) & " NAME=TexPropCam X=0 Y=0" & " XR=" & Trim(Str(Holder.ScaleWidth / Screen.TwipsPerPixelX)) & " YR=" & Trim(Str(Holder.ScaleHeight / Screen.TwipsPerPixelY)) & " REN=" & Trim(Str(16)) & " FLAGS=" & Trim(Str(-7680)) & " HWND=" & Trim(Str(Holder.hwnd))
        Holder.Visible = -1
        Show
    Else
        Unload Me
    End If
End Sub

Private Sub Zoom_Click()
    If Not m34 Then
        SetTexture (Caption)
    End If
End Sub

