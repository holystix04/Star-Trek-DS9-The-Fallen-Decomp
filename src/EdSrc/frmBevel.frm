VERSION 5.00
Begin VB.Form frmBevel 
   Caption         =   "Bevel"
   Icon            =   "frmBevel.frx":0000
   LinkTopic       =   "Form1"
   ClientHeight    =   1935
   ClientLeft      =   6480
   ClientTop       =   6135
   ClientWidth     =   4080
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.TextBox txtCapHeight 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   2880
      Top             =   960
      Width           =   972
      Text            =   "16"
      TabIndex        =   8
   End
   Begin VB.CommandButton btnCancel 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   2880
      Top             =   1440
      Width           =   1095
      TabIndex        =   7
      Cancel          =   -1  'True
      Appearance      =   0
   End
   Begin VB.TextBox txtDepth 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   2880
      Top             =   600
      Width           =   972
      Text            =   "64"
      TabIndex        =   6
   End
   Begin VB.TextBox txtGroupName 
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00000000&
      Height          =   288
      Left            =   2880
      Top             =   240
      Width           =   972
      Text            =   "2DLoft"
      TabIndex        =   5
   End
   Begin VB.Frame Frame1 
      Caption         =   "Loft Plane"
      Height          =   1092
      Left            =   120
      Top             =   120
      Width           =   1212
      TabIndex        =   1
      Begin VB.OptionButton optLoftZ 
         Caption         =   "Z"
         Height          =   252
         Left            =   120
         Top             =   720
         Width           =   492
         TabIndex        =   4
         Value           =   -1  'True
      End
      Begin VB.OptionButton optLoftY 
         Caption         =   "Y"
         Height          =   252
         Left            =   120
         Top             =   480
         Width           =   372
         TabIndex        =   3
      End
      Begin VB.OptionButton optLoftX 
         Caption         =   "X"
         Height          =   252
         Left            =   120
         Top             =   240
         Width           =   372
         TabIndex        =   2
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
      Appearance      =   0
   End
   Begin VB.Label Label5 
      Caption         =   "Cap Height"
      Height          =   252
      Left            =   1800
      Top             =   960
      Width           =   972
      TabIndex        =   11
      Alignment       =   1
   End
   Begin VB.Label Label2 
      Caption         =   "Depth"
      Height          =   252
      Left            =   1560
      Top             =   600
      Width           =   1212
      TabIndex        =   10
      Alignment       =   1
   End
   Begin VB.Label Label1 
      Caption         =   " Group Name"
      Height          =   252
      Left            =   1560
      Top             =   240
      Width           =   1212
      TabIndex        =   9
      Alignment       =   1
   End
End
Attribute VB_Name = "frmBevel"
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
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Local90 As Single
    Dim Local94 As Single
    Dim Local98 As Single
    Dim Unused9C As Long
    Dim UnusedA0 As Long
    Dim LocalA4 As Single
    Dim LocalA6 As Integer
    Dim LocalA8 As Integer
    Dim LocalAA As Integer
    Dim LocalAC As Integer
    Dim LocalAE As Integer
    Dim LocalB0 As Integer
    Dim LocalB4 As String
    Dim LocalB6 As Integer
    Dim LocalBC As String
    Dim LocalBE As Integer
    Call undefs_Proc22("2dEditor")
    LocalB4 = frmBevel.txtGroupName.Text
    LocalB6 = Val(frmBevel.txtDepth.Text)
    LocalA6 = Val(frmBevel.txtCapHeight.Text)
    If frmBevel.optLoftX.Value = -1 Then
        LocalBC = "X"
    Else
        If frmBevel.optLoftY.Value = -1 Then
            LocalBC = "Y"
        Else
            If frmBevel.optLoftZ.Value = -1 Then
                LocalBC = "Z"
            End If
        End If
    End If
    Hide
    If LocalB6 = 0 Then
        Call MsgBox(" The Depth must not equal 0!", 0&)
        Exit Sub
    End If
    If LocalA6 = 0 Then
        Call MsgBox(" The Cap Length must not equal 0!", 0&)
        Exit Sub
    End If
    If gTWODEE_4E = 0 Then
        gTWODEE_4E = 1
    End If
    Local86 = 0
    LocalA4 = LocalA6 / LocalB6
    For LocalBE = 1 To gTWODEE_0
        For Local88 = 1 To gTWODEE_4(LocalBE).F4
            If gTWODEE_4(LocalBE).F1D3A(Local88).F0 Then
                Local86 = Local86 + 1
                Call undefs_Proc1((Local86))
                gundefs_4.F0(Local86).FD4 = LocalB4
                gundefs_4.F0(Local86).FD8 = LocalB4 & "TOP"
                gundefs_4.F0(Local86).F30 = 3
                For Local8A = 1 To 3
                    If LocalBC = "X" Then
                        Local98 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4
                        Local94 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8
                        Local90 = LocalB6 / 2
                        LocalA8 = 4 - Local8A
                    Else
                        If LocalBC = "Y" Then
                            Local90 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4
                            Local98 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8
                            Local94 = LocalB6 / 2
                            LocalA8 = 4 - Local8A
                        Else
                            If LocalBC = "Z" Then
                                Local90 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4
                                Local94 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8
                                Local98 = LocalB6 / 2
                                LocalA8 = Local8A
                            End If
                        End If
                    End If
                    Call undefs_Proc9(Local86, LocalA8, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                Next Local8A
                Local86 = Local86 + 1
                Call undefs_Proc1((Local86))
                gundefs_4.F0(Local86).FD4 = LocalB4
                gundefs_4.F0(Local86).FD8 = LocalB4 & "END"
                gundefs_4.F0(Local86).F30 = 3
                For Local8A = 1 To 3
                    If LocalBC = "X" Then
                        Local98 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4 * LocalA4
                        Local94 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8 * LocalA4
                        Local90 = -LocalB6 / 2 + LocalA6
                        LocalA8 = Local8A
                    Else
                        If LocalBC = "Y" Then
                            Local90 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4 * LocalA4
                            Local98 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8 * LocalA4
                            Local94 = -LocalB6 / 2 + LocalA6
                            LocalA8 = Local8A
                        Else
                            If LocalBC = "Z" Then
                                Local90 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F4 * LocalA4
                                Local94 = gTWODEE_4(LocalBE).F8(gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8A)).F8 * LocalA4
                                Local98 = -LocalB6 / 2 + LocalA6
                                LocalA8 = 4 - Local8A
                            End If
                        End If
                    End If
                    Call undefs_Proc9(Local86, LocalA8, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                Next Local8A
                For Local8A = 1 To 3
                    LocalB0 = gTWODEE_4(LocalBE).F1D3A(Local88).FA(Local8A)
                    If gTWODEE_4(LocalBE).F17B4(LocalB0).F8(2&) = 0 Then
                        If gTWODEE_4(LocalBE).F17B4(LocalB0).F0 = -1 Then
                            frmTwoDee.DrawSide LocalBE, LocalB0, 2
                            LocalAA = 0
                            LocalAC = 0
                            For Local8C = 1 To 3
                                If gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8C) = gTWODEE_4(LocalBE).F17B4(LocalB0).F2(1&) Or gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8C) = gTWODEE_4(LocalBE).F17B4(LocalB0).F2(2&) Then
                                    If LocalAA = 0 Then
                                        LocalAA = gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8C)
                                    Else
                                        LocalAC = gTWODEE_4(LocalBE).F1D3A(Local88).F2(Local8C)
                                        If Local8C = 3 And Local8A <> 2 Then
                                            LocalAE = LocalAA
                                            LocalAA = LocalAC
                                            LocalAC = LocalAE
                                        End If
                                    End If
                                End If
                            Next Local8C
                            Local86 = Local86 + 1
                            Call undefs_Proc1((Local86))
                            gundefs_4.F0(Local86).FD4 = LocalB4
                            gundefs_4.F0(Local86).FD8 = LocalB4 & "SIDE"
                            gundefs_4.F0(Local86).F30 = 4
                            If LocalBC = "X" Then
                                Local98 = gTWODEE_4(LocalBE).F8(LocalAA).F4
                                Local94 = gTWODEE_4(LocalBE).F8(LocalAA).F8
                                Local90 = LocalB6 / 2
                                Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalBE).F8(LocalAC).F4
                                Local94 = gTWODEE_4(LocalBE).F8(LocalAC).F8
                                Local90 = LocalB6 / 2
                                Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalBE).F8(LocalAC).F4 * LocalA4
                                Local94 = gTWODEE_4(LocalBE).F8(LocalAC).F8 * LocalA4
                                Local90 = -LocalB6 / 2 + LocalA6
                                Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Local98 = gTWODEE_4(LocalBE).F8(LocalAA).F4 * LocalA4
                                Local94 = gTWODEE_4(LocalBE).F8(LocalAA).F8 * LocalA4
                                Local90 = -LocalB6 / 2 + LocalA6
                                Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                            Else
                                If LocalBC = "Y" Then
                                    Local90 = gTWODEE_4(LocalBE).F8(LocalAA).F4
                                    Local98 = gTWODEE_4(LocalBE).F8(LocalAA).F8
                                    Local94 = LocalB6 / 2
                                    Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalBE).F8(LocalAC).F4
                                    Local98 = gTWODEE_4(LocalBE).F8(LocalAC).F8
                                    Local94 = LocalB6 / 2
                                    Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalBE).F8(LocalAC).F4 * LocalA4
                                    Local98 = gTWODEE_4(LocalBE).F8(LocalAC).F8 * LocalA4
                                    Local94 = -LocalB6 / 2 + LocalA6
                                    Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    Local90 = gTWODEE_4(LocalBE).F8(LocalAA).F4 * LocalA4
                                    Local98 = gTWODEE_4(LocalBE).F8(LocalAA).F8 * LocalA4
                                    Local94 = -LocalB6 / 2 + LocalA6
                                    Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                Else
                                    If LocalBC = "Z" Then
                                        Local90 = gTWODEE_4(LocalBE).F8(LocalAA).F4
                                        Local94 = gTWODEE_4(LocalBE).F8(LocalAA).F8
                                        Local98 = LocalB6 / 2
                                        Call undefs_Proc9(Local86, 4, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalBE).F8(LocalAC).F4
                                        Local94 = gTWODEE_4(LocalBE).F8(LocalAC).F8
                                        Local98 = LocalB6 / 2
                                        Call undefs_Proc9(Local86, 3, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalBE).F8(LocalAC).F4 * LocalA4
                                        Local94 = gTWODEE_4(LocalBE).F8(LocalAC).F8 * LocalA4
                                        Local98 = -LocalB6 / 2 + LocalA6
                                        Call undefs_Proc9(Local86, 2, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                        Local90 = gTWODEE_4(LocalBE).F8(LocalAA).F4 * LocalA4
                                        Local94 = gTWODEE_4(LocalBE).F8(LocalAA).F8 * LocalA4
                                        Local98 = -LocalB6 / 2 + LocalA6
                                        Call undefs_Proc9(Local86, 1, Local90 - gTWODEE_72, Local94 - gTWODEE_74, Local98)
                                    End If
                                End If
                            End If
                        End If
                    End If
                Next Local8A
            End If
        Next Local88
    Next LocalBE
    gundefs_4.FD7B4 = Local86
    Call undefs_Proc0(0)
End Sub

