VERSION 5.00
Begin VB.Form frmResults 
   Caption         =   "Results Window"
   BorderStyle     =   5
   Icon            =   "frmResults.frx":0000
   LinkTopic       =   "Form2"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   ClientHeight    =   2160
   ClientLeft      =   3735
   ClientTop       =   7635
   ClientWidth     =   8190
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.ListBox Results 
      BackColor       =   &H00000000&
      ForeColor       =   &H0000FFFF&
      Height          =   1860
      Left            =   0
      Top             =   0
      Width           =   8175
      TabIndex        =   0
      BeginProperty Font 
         Name            =   "Courier New"
         Size            =   9
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      IntegralHeight  =   0   'False
   End
End
Attribute VB_Name = "frmResults"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Public Sub UpdateResults()
    Dim Local88 As String
    Dim Local8C As String
    Local88 = gUNMAIN_0.ServerGetProp("Text", "Results")
    Results.Clear
    Local8C = undefs_Proc34(Local88)
    Do While Local8C <> "" Or Local88 <> ""
        Results.AddItem Local8C
        Local8C = undefs_Proc34(Local88)
    Loop
    If Results.ListCount > 1 Then
        Results.ListIndex = Results.ListCount - 2
    End If
    Show
End Sub

Public Sub GoToNext()
    If Not Visible Then
        UpdateResults
    End If
    If Results.ListCount > 0 Then
        If Results.ListIndex + 1 < Results.ListCount Then
            Results.ListIndex = Results.ListIndex + 1
        Else
            Results.ListIndex = 0
        End If
        Results_DblClick
    End If
End Sub

Public Sub UpdateStatus(S As String)
    Results.Clear
    Results.AddItem S
    Show
End Sub

Private Sub Results_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode = 115& Then
        GoToNext
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "CompileResults", 2
    Left = 0
    Width = frmMain.ScaleWidth
    Top = frmMain.ScaleHeight - Height
End Sub

Private Sub Form_Resize()
    Results.Width = ScaleWidth
    Results.Height = ScaleHeight
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Public Sub Results_DblClick()
    ' (empty)
End Sub

