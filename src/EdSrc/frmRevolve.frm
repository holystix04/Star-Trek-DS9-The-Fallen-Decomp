VERSION 5.00
Begin VB.Form frmRevolve 
   Caption         =   "2D Revolver"
   ForeColor       =   &H80000008&
   BorderStyle     =   3
   Icon            =   "frmRevolve.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   110
   ClientHeight    =   1875
   ClientLeft      =   1530
   ClientTop       =   4215
   ClientWidth     =   4620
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
   Begin VB.CommandButton btnLoft 
      Caption         =   "&Build"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   120
      Top             =   1440
      Width           =   1215
      TabIndex        =   8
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
   Begin VB.Frame Frame1 
      Caption         =   "Loft Plane"
      Height          =   1092
      Left            =   120
      Top             =   120
      Width           =   1212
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
      Begin VB.OptionButton optLoftX 
         Caption         =   "X"
         Height          =   252
         Left            =   120
         Top             =   240
         Width           =   372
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
      Begin VB.OptionButton optLoftY 
         Caption         =   "Y"
         Height          =   252
         Left            =   120
         Top             =   480
         Width           =   372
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
      Begin VB.OptionButton optLoftZ 
         Caption         =   "Z"
         Height          =   252
         Left            =   120
         Top             =   720
         Width           =   492
         TabIndex        =   5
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
   End
   Begin VB.TextBox txtGroupName 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   3480
      Top             =   240
      Width           =   972
      Text            =   "2DLoft"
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
   Begin VB.CommandButton btnCancel 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   3240
      Top             =   1440
      Width           =   1215
      TabIndex        =   2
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
   Begin VB.TextBox txtCycle 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   3480
      Top             =   600
      Width           =   975
      Text            =   "6"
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
   Begin VB.TextBox txtNumSteps 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   3480
      Top             =   960
      Width           =   975
      Text            =   "6"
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
   Begin VB.Label Label1 
      Caption         =   " Group Name"
      Height          =   255
      Left            =   2160
      Top             =   240
      Width           =   1215
      TabIndex        =   9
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
      Caption         =   "Sides per 360 degrees"
      Height          =   255
      Left            =   1440
      Top             =   600
      Width           =   1935
      TabIndex        =   11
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
      Caption         =   "Number of Sides"
      Height          =   255
      Left            =   1800
      Top             =   960
      Width           =   1575
      TabIndex        =   10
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
Attribute VB_Name = "frmRevolve"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub btnCancel_Click()
    Hide
End Sub

Private Sub btnLoft_Click()
    Dim Local86 As Integer
    Dim Local8C As String
    Dim Local9CK As Variant
    Dim LocalACD As Variant
    Dim LocalBCJ As Variant
    Dim LocalCCC As Variant
    Dim LocalD0 As Single
    Dim LocalD4 As Single
    Dim LocalD6 As Integer
    Dim LocalD8 As Integer
    Dim LocalDA As Integer
    Dim LocalDC As Integer
    Dim LocalDE As Integer
    Dim LocalF0 As Variant
    Dim LocalF4 As Single
    Dim LocalF8 As Single
    Dim LocalFC As Single
    Dim LocalFE As Integer
    Dim Unused100 As Integer
    Dim Local102 As Integer
    Dim Local104 As Integer
    Dim Local106 As Integer
    Dim Local108 As Integer
    Dim Local10A As Integer
    Dim Local10C As Integer
    Dim Local110K As String
    Dim Local112 As Integer
    Call undefs_Proc22("2dEditor")
    Local8C = frmRevolve.txtGroupName.Text
    Local86 = Val(frmRevolve.txtCycle.Text)
    LocalD6 = Val(frmRevolve.txtNumSteps.Text)
    If frmRevolve.optLoftX.Value = -1 Then
        Local110K = "X"
    Else
        If frmRevolve.optLoftY.Value = -1 Then
            Local110K = "Y"
        Else
            If frmRevolve.optLoftZ.Value = -1 Then
                Local110K = "Z"
            End If
        End If
    End If
    Hide
    LocalF0 = 4 * Atn(1)
    LocalACD = 2 * LocalF0 / Local86
    Local9CK = 0
    LocalDE = 0
    Local10A = 0
    Local10C = 0
    If gTWODEE_4E = 0 Then
        gTWODEE_4E = 1
    End If
    For Local108 = 1 To gTWODEE_0
        Local10A = 0
        Local10C = 0
        For LocalD8 = 1 To gTWODEE_4(Local108).F4
            If gTWODEE_4(Local108).F1D3A(LocalD8).F0 Then
                For LocalDA = 1 To 3
                    If gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72 > 0 Then
                        Local10A = -1
                    Else
                        If gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72 < 0 Then
                            Local10C = -1
                        End If
                    End If
                Next LocalDA
            End If
        Next LocalD8
        If Local10A And Local10C Then
            Call MsgBox("The shape must be completely left or right of the Origin", 0&)
            Exit Sub
        End If
        For LocalD8 = 1 To gTWODEE_4(Local108).F4
            If gTWODEE_4(Local108).F1D3A(LocalD8).F0 Then
                If LocalD6 < Local86 Then
                    LocalDE = LocalDE + 1
                    Call undefs_Proc1((LocalDE))
                    gundefs_4.F0(LocalDE).FD4 = Local8C
                    gundefs_4.F0(LocalDE).FD8 = Local8C & "TOP"
                    gundefs_4.F0(LocalDE).F30 = 3
                    For LocalDA = 1 To 3
                        If Local110K = "Y" Then
                            LocalFC = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(0)
                            LocalF8 = gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74
                            LocalF4 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(0)
                            If Local10A = -1 Then
                                Local112 = LocalDA
                            Else
                                Local112 = 4 - LocalDA
                            End If
                        Else
                            If Local110K = "X" Then
                                LocalFC = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(0)
                                LocalF4 = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74)
                                LocalF8 = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(0)
                                If Local10A = -1 Then
                                    Local112 = 4 - LocalDA
                                Else
                                    Local112 = 4
                                End If
                            Else
                                If Local110K = "Z" Then
                                    LocalF4 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(0)
                                    LocalF8 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(0)
                                    LocalFC = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74)
                                    If Local10A = -1 Then
                                        Local112 = 4 - LocalDA
                                    Else
                                        Local112 = LocalDA
                                    End If
                                End If
                            End If
                        End If
                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                    Next LocalDA
                End If
                For LocalDA = 1 To 3
                    LocalFE = gTWODEE_4(Local108).F1D3A(LocalD8).FA(LocalDA)
                    If gTWODEE_4(Local108).F17B4(LocalFE).F8(2&) = 0 Then
                        If gTWODEE_4(Local108).F17B4(LocalFE).F0 = -1 Then
                            frmTwoDee.DrawSide Local108, LocalFE, 2
                            Local102 = 0
                            Local104 = 0
                            For LocalDC = 1 To 3
                                If gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDC) = gTWODEE_4(Local108).F17B4(LocalFE).F2(1&) Or gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDC) = gTWODEE_4(Local108).F17B4(LocalFE).F2(2&) Then
                                    If Local102 = 0 Then
                                        Local102 = gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDC)
                                    Else
                                        Local104 = gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDC)
                                        If LocalDC = 3 And LocalDA <> 2 Then
                                            Local106 = Local102
                                            Local102 = Local104
                                            Local104 = Local106
                                        End If
                                    End If
                                End If
                            Next LocalDC
                            LocalD0 = gTWODEE_4(Local108).F8(Local102).F4 - gTWODEE_72
                            LocalD4 = gTWODEE_4(Local108).F8(Local104).F4 - gTWODEE_72
                            Local9CK = 0
                            For LocalDC = 1 To LocalD6
                                If LocalD0 <> 0 And LocalD4 <> 0 Then
                                    LocalDE = LocalDE + 1
                                    Call undefs_Proc1((LocalDE))
                                    gundefs_4.F0(LocalDE).FD4 = Local8C
                                    gundefs_4.F0(LocalDE).FD8 = Local8C & "SIDE"
                                    gundefs_4.F0(LocalDE).F30 = 4
                                    If Local110K = "Y" Then
                                        LocalFC = LocalD0 * Cos(Local9CK)
                                        LocalF8 = gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74
                                        LocalF4 = LocalD0 * Sin(Local9CK)
                                        If Local10A Then
                                            Local112 = 4
                                        Else
                                            Local112 = 1
                                        End If
                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                        LocalFC = LocalD4 * Cos(Local9CK)
                                        LocalF8 = gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74
                                        LocalF4 = LocalD4 * Sin(Local9CK)
                                        If Local10A Then
                                            Local112 = 3
                                        Else
                                            Local112 = 2
                                        End If
                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                        LocalFC = LocalD4 * Cos(Local9CK + LocalACD)
                                        LocalF8 = gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74
                                        LocalF4 = LocalD4 * Sin(Local9CK + LocalACD)
                                        If Local10A Then
                                            Local112 = 2
                                        Else
                                            Local112 = 3
                                        End If
                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                        LocalFC = LocalD0 * Cos(Local9CK + LocalACD)
                                        LocalF8 = gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74
                                        LocalF4 = LocalD0 * Sin(Local9CK + LocalACD)
                                        If Local10A Then
                                            Local112 = 1
                                        Else
                                            Local112 = 4
                                        End If
                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                    Else
                                        If Local110K = "X" Then
                                            LocalFC = LocalD0 * Cos(Local9CK)
                                            LocalF4 = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                            LocalF8 = -LocalD0 * Sin(Local9CK)
                                            If Local10A Then
                                                Local112 = 1
                                            Else
                                                Local112 = 4
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            LocalFC = LocalD4 * Cos(Local9CK)
                                            LocalF4 = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                            LocalF8 = -LocalD4 * Sin(Local9CK)
                                            If Local10A Then
                                                Local112 = 2
                                            Else
                                                Local112 = 3
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            LocalFC = LocalD4 * Cos(Local9CK + LocalACD)
                                            LocalF4 = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                            LocalF8 = -LocalD4 * Sin(Local9CK + LocalACD)
                                            If Local10A Then
                                                Local112 = 3
                                            Else
                                                Local112 = 2
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            LocalFC = LocalD0 * Cos(Local9CK + LocalACD)
                                            LocalF4 = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                            LocalF8 = -LocalD0 * Sin(Local9CK + LocalACD)
                                            If Local10A Then
                                                Local112 = 4
                                            Else
                                                Local112 = 1
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                        Else
                                            If Local110K = "Z" Then
                                                LocalF4 = LocalD0 * Cos(Local9CK)
                                                LocalF8 = LocalD0 * Sin(Local9CK)
                                                LocalFC = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                If Local10A Then
                                                    Local112 = 1
                                                Else
                                                    Local112 = 4
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalF4 = LocalD4 * Cos(Local9CK)
                                                LocalF8 = LocalD4 * Sin(Local9CK)
                                                LocalFC = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                If Local10A Then
                                                    Local112 = 2
                                                Else
                                                    Local112 = 3
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalF4 = LocalD4 * Cos(Local9CK + LocalACD)
                                                LocalF8 = LocalD4 * Sin(Local9CK + LocalACD)
                                                LocalFC = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                If Local10A Then
                                                    Local112 = 3
                                                Else
                                                    Local112 = 2
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalF4 = LocalD0 * Cos(Local9CK + LocalACD)
                                                LocalF8 = LocalD0 * Sin(Local9CK + LocalACD)
                                                LocalFC = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                If Local10A Then
                                                    Local112 = 4
                                                Else
                                                    Local112 = 1
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            End If
                                        End If
                                    End If
                                Else
                                    If LocalD0 = 0 And LocalD4 <> 0 Then
                                        LocalDE = LocalDE + 1
                                        Call undefs_Proc1((LocalDE))
                                        gundefs_4.F0(LocalDE).FD4 = Local8C
                                        gundefs_4.F0(LocalDE).FD8 = Local8C & "SIDE"
                                        gundefs_4.F0(LocalDE).F30 = 3
                                        If Local110K = "Y" Then
                                            LocalFC = LocalD0 * Cos(Local9CK)
                                            LocalF8 = gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74
                                            LocalF4 = LocalD0 * Sin(Local9CK)
                                            If Local10A Then
                                                Local112 = 3
                                            Else
                                                Local112 = 1
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            LocalFC = LocalD4 * Cos(Local9CK)
                                            LocalF8 = gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74
                                            LocalF4 = LocalD4 * Sin(Local9CK)
                                            If Local10A Then
                                                Local112 = 2
                                            Else
                                                Local112 = 2
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            LocalFC = LocalD4 * Cos(Local9CK + LocalACD)
                                            LocalF8 = gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74
                                            LocalF4 = LocalD4 * Sin(Local9CK + LocalACD)
                                            If Local10A Then
                                                Local112 = 1
                                            Else
                                                Local112 = 3
                                            End If
                                            Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                        Else
                                            If Local110K = "X" Then
                                                LocalFC = LocalD0 * Cos(Local9CK)
                                                LocalF4 = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                LocalF8 = -LocalD0 * Sin(Local9CK)
                                                If Local10A Then
                                                    Local112 = 1
                                                Else
                                                    Local112 = 3
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalFC = LocalD4 * Cos(Local9CK)
                                                LocalF4 = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                LocalF8 = -LocalD4 * Sin(Local9CK)
                                                If Local10A Then
                                                    Local112 = 2
                                                Else
                                                    Local112 = 2
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalFC = LocalD4 * Cos(Local9CK + LocalACD)
                                                LocalF4 = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                LocalF8 = -LocalD4 * Sin(Local9CK + LocalACD)
                                                If Local10A Then
                                                    Local112 = 3
                                                Else
                                                    Local112 = 1
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            Else
                                                If Local110K = "Z" Then
                                                    LocalF4 = LocalD0 * Cos(Local9CK)
                                                    LocalF8 = LocalD0 * Sin(Local9CK)
                                                    LocalFC = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                    If Local10A Then
                                                        Local112 = 1
                                                    Else
                                                        Local112 = 3
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                    LocalF4 = LocalD4 * Cos(Local9CK)
                                                    LocalF8 = LocalD4 * Sin(Local9CK)
                                                    LocalFC = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                    If Local10A Then
                                                        Local112 = 2
                                                    Else
                                                        Local112 = 2
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                    LocalF4 = LocalD4 * Cos(Local9CK + LocalACD)
                                                    LocalF8 = LocalD4 * Sin(Local9CK + LocalACD)
                                                    LocalFC = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                    If Local10A Then
                                                        Local112 = 3
                                                    Else
                                                        Local112 = 1
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                End If
                                            End If
                                        End If
                                    Else
                                        If LocalD0 <> 0 And LocalD4 = 0 Then
                                            LocalDE = LocalDE + 1
                                            Call undefs_Proc1((LocalDE))
                                            gundefs_4.F0(LocalDE).FD4 = Local8C
                                            gundefs_4.F0(LocalDE).FD8 = Local8C & "SIDE"
                                            gundefs_4.F0(LocalDE).F30 = 3
                                            If Local110K = "Y" Then
                                                LocalFC = LocalD0 * Cos(Local9CK)
                                                LocalF8 = gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74
                                                LocalF4 = LocalD0 * Sin(Local9CK)
                                                If Local10A Then
                                                    Local112 = 3
                                                Else
                                                    Local112 = 1
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalFC = LocalD4 * Cos(Local9CK)
                                                LocalF8 = gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74
                                                LocalF4 = LocalD4 * Sin(Local9CK)
                                                If Local10A Then
                                                    Local112 = 2
                                                Else
                                                    Local112 = 2
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                LocalFC = LocalD0 * Cos(Local9CK + LocalACD)
                                                LocalF8 = gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74
                                                LocalF4 = LocalD0 * Sin(Local9CK + LocalACD)
                                                If Local10A Then
                                                    Local112 = 1
                                                Else
                                                    Local112 = 3
                                                End If
                                                Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                            Else
                                                If Local110K = "X" Then
                                                    LocalFC = LocalD0 * Cos(Local9CK)
                                                    LocalF4 = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                    LocalF8 = -LocalD0 * Sin(Local9CK)
                                                    If Local10A Then
                                                        Local112 = 1
                                                    Else
                                                        Local112 = 3
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                    LocalFC = LocalD4 * Cos(Local9CK)
                                                    LocalF4 = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                    LocalF8 = -LocalD4 * Sin(Local9CK)
                                                    If Local10A Then
                                                        Local112 = 2
                                                    Else
                                                        Local112 = 2
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                    LocalFC = LocalD0 * Cos(Local9CK + LocalACD)
                                                    LocalF4 = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                    LocalF8 = -LocalD0 * Sin(Local9CK + LocalACD)
                                                    If Local10A Then
                                                        Local112 = 3
                                                    Else
                                                        Local112 = 1
                                                    End If
                                                    Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                Else
                                                    If Local110K = "Z" Then
                                                        LocalF4 = LocalD0 * Cos(Local9CK)
                                                        LocalF8 = LocalD0 * Sin(Local9CK)
                                                        LocalFC = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                        If Local10A Then
                                                            Local112 = 1
                                                        Else
                                                            Local112 = 3
                                                        End If
                                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                        LocalF4 = LocalD4 * Cos(Local9CK)
                                                        LocalF8 = LocalD4 * Sin(Local9CK)
                                                        LocalFC = -(gTWODEE_4(Local108).F8(Local104).F8 - gTWODEE_74)
                                                        If Local10A Then
                                                            Local112 = 2
                                                        Else
                                                            Local112 = 2
                                                        End If
                                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                        LocalF4 = LocalD0 * Cos(Local9CK + LocalACD)
                                                        LocalF8 = LocalD0 * Sin(Local9CK + LocalACD)
                                                        LocalFC = -(gTWODEE_4(Local108).F8(Local102).F8 - gTWODEE_74)
                                                        If Local10A Then
                                                            Local112 = 3
                                                        Else
                                                            Local112 = 1
                                                        End If
                                                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                                                    End If
                                                End If
                                            End If
                                        Else
                                            If LocalD0 = 0 And LocalD4 = 0 Then
                                            Else
                                                Call MsgBox("Something bad happend in Revolve2D", 0&)
                                                Exit Sub
                                            End If
                                        End If
                                    End If
                                End If
                                Local9CK = Local9CK + LocalACD
                            Next LocalDC
                        End If
                    End If
                Next LocalDA
                If LocalD6 < Local86 Then
                    LocalDE = LocalDE + 1
                    Call undefs_Proc1((LocalDE))
                    gundefs_4.F0(LocalDE).FD4 = Local8C
                    gundefs_4.F0(LocalDE).FD8 = Local8C & "END"
                    gundefs_4.F0(LocalDE).F30 = 3
                    For LocalDA = 1 To 3
                        If Local110K = "Y" Then
                            LocalFC = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(Local9CK)
                            LocalF8 = gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74
                            LocalF4 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(Local9CK)
                            If Local10A = -1 Then
                                Local112 = 4 - LocalDA
                            Else
                                Local112 = LocalDA
                            End If
                        Else
                            If Local110K = "X" Then
                                LocalFC = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(Local9CK)
                                LocalF4 = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74)
                                LocalF8 = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(Local9CK)
                                If Local10A = -1 Then
                                    Local112 = LocalDA
                                Else
                                    Local112 = 4 - LocalDA
                                End If
                            Else
                                If Local110K = "Z" Then
                                    LocalF4 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Cos(Local9CK)
                                    LocalF8 = (gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F4 - gTWODEE_72) * Sin(Local9CK)
                                    LocalFC = -(gTWODEE_4(Local108).F8(gTWODEE_4(Local108).F1D3A(LocalD8).F2(LocalDA)).F8 - gTWODEE_74)
                                    If Local10A = -1 Then
                                        Local112 = LocalDA
                                    Else
                                        Local112 = 4 - LocalDA
                                    End If
                                End If
                            End If
                        End If
                        Call undefs_Proc9(LocalDE, Local112, LocalF4, LocalF8, LocalFC)
                    Next LocalDA
                End If
            End If
        Next LocalD8
    Next Local108
    gundefs_4.FD7B4 = LocalDE
    Call undefs_Proc0(0)
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "Revolver", 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

