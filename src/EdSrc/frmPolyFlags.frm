VERSION 5.00
Begin VB.Form frmPolyFlags 
   Caption         =   "frmPolyFlags"
   BorderStyle     =   0
   Icon            =   "frmPolyFlags.frx":0000
   LinkTopic       =   "Form2"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   1995
   ClientLeft      =   3135
   ClientTop       =   4500
   ClientWidth     =   5715
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CheckBox PolyFlag 
      Index           =   28
      Caption         =   "Bright Corners"
      Height          =   255
      Left            =   1080
      Top             =   1440
      Width           =   1635
      TabIndex        =   29
      Tag             =   "&H80000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   27
      Caption         =   "Modulated"
      Height          =   255
      Left            =   2760
      Top             =   480
      Width           =   1275
      TabIndex        =   28
      Tag             =   "&H40"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   26
      Caption         =   "Mirror"
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   60
      Top             =   960
      Width           =   975
      TabIndex        =   27
      Tag             =   "&H8000000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   25
      Caption         =   "Gouraud"
      Height          =   255
      Left            =   1080
      Top             =   0
      Width           =   1635
      TabIndex        =   26
      Tag             =   "&H200000"
   End
   Begin VB.CommandButton ClearAll 
      Caption         =   "&Clear All"
      Height          =   255
      Left            =   4065
      Top             =   1710
      Width           =   810
      TabIndex        =   15
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   19
      Caption         =   "Dirty Shadows"
      Height          =   255
      Left            =   1080
      Top             =   1200
      Width           =   1635
      TabIndex        =   19
      Tag             =   "&h40000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   24
      Caption         =   "Lo Shadow Detail"
      Height          =   255
      Left            =   1080
      Top             =   960
      Width           =   1635
      TabIndex        =   25
      Tag             =   "&h8000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   23
      Caption         =   "Hurt"
      Height          =   255
      Left            =   960
      Top             =   2580
      Width           =   915
      TabIndex        =   24
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   22
      Caption         =   "Special Lit"
      Height          =   255
      Left            =   1080
      Top             =   240
      Width           =   1635
      TabIndex        =   23
      Tag             =   "&H100000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   21
      Caption         =   "Nonsolid"
      ForeColor       =   &H00404040&
      Height          =   255
      Left            =   0
      Top             =   1680
      Width           =   1095
      Enabled         =   0   'False
      TabIndex        =   22
      Tag             =   "&H8"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   20
      Caption         =   "Semisolid"
      ForeColor       =   &H00404040&
      Height          =   255
      Left            =   0
      Top             =   1440
      Width           =   1035
      Enabled         =   0   'False
      TabIndex        =   21
      Tag             =   "&H20"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   18
      Caption         =   "Portal"
      ForeColor       =   &H00000000&
      Height          =   255
      Left            =   60
      Top             =   720
      Width           =   975
      TabIndex        =   20
      Tag             =   "&H4000000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   17
      Caption         =   "No Look"
      Height          =   255
      Left            =   960
      Top             =   2340
      Width           =   1035
      TabIndex        =   18
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   16
      Caption         =   "Hi Shadow Detail"
      Height          =   255
      Left            =   1080
      Top             =   720
      Width           =   1635
      TabIndex        =   17
      Tag             =   "&H800000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   15
      Caption         =   "Unlit"
      Height          =   255
      Left            =   1080
      Top             =   480
      Width           =   1635
      TabIndex        =   16
      Tag             =   "&H400000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   14
      Caption         =   "Ledge Block"
      Height          =   255
      Left            =   960
      Top             =   2100
      Width           =   1275
      TabIndex        =   14
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   13
      Caption         =   "V-Pan"
      Height          =   255
      Left            =   4080
      Top             =   240
      Width           =   975
      TabIndex        =   13
      Tag             =   "&H400"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   12
      Caption         =   "U-Pan"
      Height          =   255
      Left            =   4080
      Top             =   0
      Width           =   915
      TabIndex        =   12
      Tag             =   "&H200"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   11
      Caption         =   "Unused 2"
      Height          =   255
      Left            =   2520
      Top             =   2340
      Width           =   1575
      TabIndex        =   3
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   10
      Caption         =   "No Smooth"
      Height          =   255
      Left            =   2760
      Top             =   0
      Width           =   1275
      TabIndex        =   11
      Tag             =   "&H800"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   9
      Caption         =   "Invisible"
      Height          =   255
      Left            =   60
      Top             =   240
      Width           =   975
      TabIndex        =   10
      Tag             =   "&H1"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   8
      Caption         =   "Unused 3"
      Height          =   255
      Left            =   2520
      Top             =   2580
      Width           =   1995
      TabIndex        =   2
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   7
      Caption         =   "Translucent"
      Height          =   255
      Left            =   2760
      Top             =   240
      Width           =   1275
      TabIndex        =   9
      Tag             =   "&H4"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   6
      Caption         =   "Masked"
      Height          =   255
      Left            =   60
      Top             =   0
      Width           =   975
      TabIndex        =   1
      Tag             =   "&H2"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   5
      Caption         =   "2-Sided"
      Height          =   255
      Left            =   60
      Top             =   480
      Width           =   975
      TabIndex        =   8
      Tag             =   "&H100"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   4
      Caption         =   "Small Wavy"
      Height          =   255
      Left            =   2760
      Top             =   960
      Width           =   1275
      TabIndex        =   7
      Tag             =   "&H2000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   3
      Caption         =   "Big Wavy"
      Height          =   255
      Left            =   2760
      Top             =   720
      Width           =   1275
      TabIndex        =   6
      Tag             =   "&H1000"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   2
      Caption         =   "Unused 1"
      Height          =   255
      Left            =   2520
      Top             =   2100
      Width           =   1635
      TabIndex        =   5
      Tag             =   "0"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   1
      Caption         =   "Fake Backdrop"
      Height          =   255
      Left            =   2760
      Top             =   1200
      Width           =   1635
      TabIndex        =   4
      Tag             =   "&H80"
   End
   Begin VB.CheckBox PolyFlag 
      Index           =   0
      Caption         =   "Environment map"
      Height          =   255
      Left            =   2760
      Top             =   1440
      Width           =   1635
      TabIndex        =   0
      Tag             =   "&H10"
   End
End
Attribute VB_Name = "frmPolyFlags"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public HolderForm As Form
Dim m38 As Integer

Public Sub SetFormParent(ParentForm As Form, ParentControl As Control)
    Dim Local88 As Long
    Dim Local8C As Long
    Dim Local90 As Long
    Dim Local94 As Long
    Call SetParent(Me.hwnd, ParentControl.hwnd)
    Call GetClientRect(ParentControl.hwnd, Local94)
    Call SetWindowPos(Me.hwnd, 0&, 0&, 0&, Local8C - Local94, Local88 - Local90, 0&)
    Set HolderForm = ParentForm
End Sub

Public Sub SetFlagBits(FlagsOn As Long, FlagsOff As Long)
    Dim Local86 As Integer
    Dim Local8C As Long
    m38 = 1
    For Local86 = 0 To 28
        Local8C = PolyFlag(Local86).Tag
        If (FlagsOn And Local8C) = (FlagsOff And Local8C) Then
            PolyFlag(Local86).Value = 2
        Else
            If (FlagsOn And Local8C) <> 0& Then
                PolyFlag(Local86).Value = 1
            Else
                PolyFlag(Local86).Value = 0
            End If
        End If
    Next Local86
    m38 = 0
End Sub

Private Sub ClearAll_Click()
    Dim Local86 As Integer
    m38 = 1
    For Local86 = 0 To 28
        PolyFlag(Local86).Value = 0
    Next Local86
    m38 = 0
    frmPolyFlags_Proc3
End Sub

Private Sub frmPolyFlags_Proc3()
    Dim Local88 As Long
    Dim Local8C As Long
    Dim Local8E As Integer
    For Local8E = 0 To 28
        If PolyFlag(Local8E).Value = 1 Then
            Local88 = Local88 + CLng(PolyFlag(Local8E).Tag)
        Else
            If PolyFlag(Local8E).Value = 0 Then
                Local8C = Local8C + CLng(PolyFlag(Local8E).Tag)
            End If
        End If
    Next Local8E
    HolderForm.PolyFlagsUpdate Local88, Local8C
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Set HolderForm = Nothing
End Sub

Private Sub PolyFlag_Click(index As Integer)
    If m38 = 0 Then
        frmPolyFlags_Proc3
    End If
End Sub

