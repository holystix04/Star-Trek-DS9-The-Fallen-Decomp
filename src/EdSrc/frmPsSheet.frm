VERSION 5.00
Begin VB.Form frmPsSheet 
   Caption         =   "Build a Sheet"
   ForeColor       =   &H80000008&
   BorderStyle     =   4
   Icon            =   "frmPsSheet.frx":0000
   LinkTopic       =   "Form8"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   330
   ClientHeight    =   3915
   ClientLeft      =   7515
   ClientTop       =   2895
   ClientWidth     =   2280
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
   Begin VB.OptionButton SheetFloor 
      Caption         =   "Floor/Ceiling"
      Height          =   255
      Left            =   240
      Top             =   360
      Width           =   1335
      TabIndex        =   6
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
   Begin VB.OptionButton SheetXWall 
      Caption         =   "X-Wall"
      Height          =   255
      Left            =   240
      Top             =   600
      Width           =   1095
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
   Begin VB.OptionButton SheetYWall 
      Caption         =   "Y-Wall"
      Height          =   255
      Left            =   240
      Top             =   840
      Width           =   1095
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
   Begin VB.TextBox SheetU 
      BackColor       =   &H00FFFFFF&
      Height          =   285
      Left            =   480
      Top             =   1425
      Width           =   1095
      Text            =   "128"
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
   Begin VB.TextBox SheetV 
      BackColor       =   &H00FFFFFF&
      Height          =   285
      Left            =   480
      Top             =   1665
      Width           =   1095
      Text            =   "128"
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
   Begin VB.TextBox SheetGroup 
      BackColor       =   &H00FFFFFF&
      Height          =   285
      Left            =   720
      Top             =   2040
      Width           =   855
      Text            =   "Sheet"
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
   Begin VB.CommandButton SheetBuild 
      Caption         =   "&Build"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   120
      Top             =   3480
      Width           =   615
      TabIndex        =   3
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
   Begin VB.CommandButton Command3 
      Caption         =   "&Close"
      BackColor       =   &H00C0C0C0&
      Height          =   375
      Left            =   1560
      Top             =   3480
      Width           =   615
      TabIndex        =   5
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
      Top             =   3480
      Width           =   615
      TabIndex        =   4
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
   Begin VB.Label Label1 
      Caption         =   "This brush builder should only be used with the 'Add Special' dialog, not the regular add and subtract functions."
      Height          =   975
      Left            =   120
      Top             =   2400
      Width           =   2055
      TabIndex        =   15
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
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   255
      Left            =   1560
      Top             =   120
      Width           =   615
      Visible         =   0   'False
      TabIndex        =   14
      Appearance      =   0
   End
   Begin VB.Label Label2 
      Caption         =   "Orientation:"
      Height          =   255
      Left            =   120
      Top             =   120
      Width           =   975
      TabIndex        =   13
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
      Caption         =   "Size:"
      Height          =   255
      Left            =   120
      Top             =   1200
      Width           =   855
      TabIndex        =   12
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
      Caption         =   "U:"
      Height          =   255
      Left            =   240
      Top             =   1455
      Width           =   255
      TabIndex        =   11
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
      Caption         =   "V:"
      Height          =   255
      Left            =   240
      Top             =   1695
      Width           =   255
      TabIndex        =   10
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
      Caption         =   "Group:"
      Height          =   255
      Left            =   120
      Top             =   2040
      Width           =   615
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
End
Attribute VB_Name = "frmPsSheet"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Command1_Click()
    Call UNMAIN_Proc2(330)
End Sub

Private Sub Command3_Click()
    Me.Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "SheetBrush", 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Trigger_Change()
    SheetBuild_Click
End Sub

Private Sub SheetBuild_Click()
    Dim Local88 As Single
    Dim Local8C As Single
    Dim Local94 As Double
    Call undefs_Proc22("Sheet")
    If Not undefs_Proc29((SheetU.Text), Local94) Then
        Exit Sub
    End If
    Local88 = Local94 / 2
    If Not undefs_Proc29((SheetV.Text), Local94) Then
        Exit Sub
    End If
    Local8C = Local94 / 2
    If Local88 < 1 Or Local8C < 1 Then
        Exit Sub
    End If
    gundefs_4.FD7B4 = 1
    If SheetFloor.Value Then
        Call undefs_Proc6(1, (1), 1, Local88, Local8C, (0), (SheetGroup.Text), "Sheet")
    Else
        If SheetXWall.Value Then
            Call undefs_Proc8(1, 1, 1, (0), Local88, Local8C, (SheetGroup.Text), "Sheet")
        Else
            If SheetYWall.Value Then
                Call undefs_Proc7(1, 1, 1, Local88, (0), Local8C, (SheetGroup.Text), "Sheet")
            End If
        End If
    End If
    gundefs_4.F0(1&).FD0 = 8&
    Call undefs_Proc0(0)
    gUNMAIN_0.StatusText "Built a Sheet"
End Sub

Private Sub SheetU_GotFocus()
    Call undefs_Proc35(SheetU)
End Sub

Private Sub SheetV_GotFocus()
    Call undefs_Proc35(SheetV)
End Sub

Private Sub SheetGroup_GotFocus()
    Call undefs_Proc35(SheetGroup)
End Sub

