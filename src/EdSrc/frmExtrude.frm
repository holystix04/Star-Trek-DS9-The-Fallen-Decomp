VERSION 5.00
Begin VB.Form frmExtrude 
   Caption         =   "2D Extruder"
   ForeColor       =   &H00400000&
   BorderStyle     =   3
   Icon            =   "frmExtrude.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   109
   ClientHeight    =   1860
   ClientLeft      =   4875
   ClientTop       =   7830
   ClientWidth     =   4095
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
   Begin VB.CommandButton btnCancel 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   2880
      Top             =   1440
      Width           =   1095
      TabIndex        =   9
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
      Appearance      =   0
   End
   Begin VB.TextBox txtDepth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   3000
      Top             =   600
      Width           =   972
      Text            =   "64"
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
   Begin VB.TextBox txtGroupName 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   3000
      Top             =   240
      Width           =   972
      Text            =   "2DLoft"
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
   Begin VB.Frame Frame1 
      Caption         =   "Loft Plane"
      Height          =   1095
      Left            =   120
      Top             =   120
      Width           =   1755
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
      Begin VB.OptionButton optLoftZ 
         Caption         =   "Z (Room outline)"
         Height          =   255
         Left            =   120
         Top             =   720
         Width           =   1575
         TabIndex        =   4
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
      Begin VB.OptionButton optLoftY 
         Caption         =   "Y (Hall outline)"
         Height          =   255
         Left            =   120
         Top             =   480
         Width           =   1515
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
      Begin VB.OptionButton optLoftX 
         Caption         =   "X"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   1515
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
   End
   Begin VB.CommandButton btnLoft 
      Caption         =   "&Build"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   120
      Top             =   1440
      Width           =   1215
      TabIndex        =   0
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
   Begin VB.Label Label2 
      Caption         =   "Depth"
      Height          =   255
      Left            =   2040
      Top             =   600
      Width           =   855
      TabIndex        =   6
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
   Begin VB.Label Label1 
      Caption         =   " Group Name"
      Height          =   255
      Left            =   1920
      Top             =   240
      Width           =   975
      TabIndex        =   5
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
Attribute VB_Name = "frmExtrude"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub btnCancel_Click()
    btnCancel.Default = -1
    Hide
End Sub

Private Sub btnLoft_Click()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Local90 As Single
    Dim Local94 As Single
    Dim Local98 As Single
    Dim Local9A As Integer
    Dim Local9C As Integer
    Dim Local9E As Integer
    Dim LocalA0 As Integer
    Dim LocalA2 As Integer
    Dim LocalA8 As String
    Dim LocalAA As Integer
    Dim LocalB0 As String
    Dim LocalB2 As Integer
    Call undefs_Proc22("2dEditor")
    LocalA8 = frmExtrude.txtGroupName.Text
    LocalAA = Val(frmExtrude.txtDepth.Text)
    If frmExtrude.optLoftX.Value = -1 Then
        LocalB0 = "X"
    Else
        If frmExtrude.optLoftY.Value = -1 Then
            LocalB0 = "Y"
        Else
            If frmExtrude.optLoftZ.Value = -1 Then
                LocalB0 = "Z"
            End If
        End If
    End If
    Hide
    If gTWODEE_4E = 0 Then
        gTWODEE_4E = 1
    End If
    Local86 = 0
    For LocalB2 = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(LocalB2).F4
            If gTWODEE_4(LocalB2).F1D3A(Local88).F0 Then
                Local86 = Local86 + 1
                Call undefs_Proc1((Local86))
                gundefs_4.F0(Local86).FD4 = LocalA8
                gundefs_4.F0(Local86).FD8 = LocalA8 & "END"
                gundefs_4.F0(Local86).F30 = 3
                For Local8A = 1 To 3
                    If LocalB0 = "X" Then
                        Local98 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                        Local94 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                        Local90 = -LocalAA / 2
                        Local9A = Local8A
                    Else
                        If LocalB0 = "Y" Then
                            Local90 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                            Local98 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                            Local94 = -LocalAA / 2
                            Local9A = Local8A
                        Else
                            If LocalB0 = "Z" Then
                                Local90 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                                Local94 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                                Local98 = -LocalAA / 2
                                Local9A = 4 - Local8A
                            End If
                        End If
                    End If
                    Call undefs_Proc9(Local86, Local9A, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                Next Local8A
                Local86 = Local86 + 1
                Call undefs_Proc1((Local86))
                gundefs_4.F0(Local86).FD4 = LocalA8
                gundefs_4.F0(Local86).FD8 = LocalA8 & "TOP"
                gundefs_4.F0(Local86).F30 = 3
                For Local8A = 1 To 3
                    If LocalB0 = "X" Then
                        Local98 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                        Local94 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                        Local90 = LocalAA / 2
                        Local9A = 4 - Local8A
                    Else
                        If LocalB0 = "Y" Then
                            Local90 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                            Local98 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                            Local94 = LocalAA / 2
                            Local9A = 4 - Local8A
                        Else
                            If LocalB0 = "Z" Then
                                Local90 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F4
                                Local94 = gTWODEE_4(LocalB2).F8(gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8A)).F8
                                Local98 = LocalAA / 2
                                Local9A = Local8A
                            End If
                        End If
                    End If
                    Call undefs_Proc9(Local86, Local9A, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                Next Local8A
                For Local8A = 1 To 3
                    LocalA2 = gTWODEE_4(LocalB2).F1D3A(Local88).FA(Local8A)
                    If gTWODEE_4(LocalB2).F17B4(LocalA2).F8(2&) = 0 Then
                        If gTWODEE_4(LocalB2).F17B4(LocalA2).F0 = -1 Then
                            frmTwoDee.DrawSide LocalB2, LocalA2, 2
                            Local9C = 0
                            Local9E = 0
                            For Local8C = 1 To 3
                                If gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8C) = gTWODEE_4(LocalB2).F17B4(LocalA2).F2(1&) Or gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8C) = gTWODEE_4(LocalB2).F17B4(LocalA2).F2(2&) Then
                                    If Local9C = 0 Then
                                        Local9C = gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8C)
                                    Else
                                        Local9E = gTWODEE_4(LocalB2).F1D3A(Local88).F2(Local8C)
                                        If Local8C = 3 And Local8A <> 2 Then
                                            LocalA0 = Local9C
                                            Local9C = Local9E
                                            Local9E = LocalA0
                                        End If
                                    End If
                                End If
                            Next Local8C
                            Local86 = Local86 + 1
                            Call undefs_Proc1((Local86))
                            gundefs_4.F0(Local86).FD4 = LocalA8
                            gundefs_4.F0(Local86).FD8 = LocalA8 & "SIDE"
                            gundefs_4.F0(Local86).F30 = 4
                            If LocalB0 = "X" Then
                                Local98 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                Local94 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                Local90 = -LocalAA / 2
                                Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                Local94 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                Local90 = -LocalAA / 2
                                Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                Local94 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                Local90 = LocalAA / 2
                                Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                Local94 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                Local90 = LocalAA / 2
                                Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                            Else
                                If LocalB0 = "Y" Then
                                    Local90 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                    Local98 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                    Local94 = -LocalAA / 2
                                    Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                    Local98 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                    Local94 = -LocalAA / 2
                                    Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                    Local98 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                    Local94 = LocalAA / 2
                                    Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                    Local98 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                    Local94 = LocalAA / 2
                                    Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Else
                                    If LocalB0 = "Z" Then
                                        Local90 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                        Local94 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                        Local98 = -LocalAA / 2
                                        Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                        Local94 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                        Local98 = -LocalAA / 2
                                        Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalB2).F8(Local9E).F4
                                        Local94 = gTWODEE_4(LocalB2).F8(Local9E).F8
                                        Local98 = LocalAA / 2
                                        Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalB2).F8(Local9C).F4
                                        Local94 = gTWODEE_4(LocalB2).F8(Local9C).F8
                                        Local98 = LocalAA / 2
                                        Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    End If
                                End If
                            End If
                        End If
                    End If
                Next Local8A
            End If
        Next Local88
    Next LocalB2
    gundefs_4.FD7B4 = Local86
    Call undefs_Proc0(0)
End Sub

Private Sub frmExtrude_Proc2()
    ' (empty)
End Sub

Private Sub frmExtrude_Proc3()
    ' (empty)
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "Extruder", 0
End Sub

Private Sub frmExtrude_Proc5()
    ' (empty)
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub frmExtrude_Proc7()
    ' (empty)
End Sub

