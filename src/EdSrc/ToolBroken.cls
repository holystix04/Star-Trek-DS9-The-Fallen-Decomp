VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ToolBroken"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Dim Unused34 As Long
Dim Unused38 As Long
Dim Unused3C As Long

Public Sub GetStatus(ByVal Tool As String, UnrealEdApp As Object, Status As String, Value As Boolean)
    Value = 0
    Status = "Out Of Order"
End Sub

Public Sub DoHelp(ByVal Tool As String, UnrealEdApp As Object)
    Call UNMAIN_Proc2(400)
End Sub

Public Sub DoProperties(ByVal Tool As String, UnrealEdApp As Object)
    ' (empty)
End Sub

Public Sub DoClick(ByVal Tool As String, UnrealEdApp As Object)
    Call MsgBox("This tool is broken", 0&, "Tool problem")
End Sub

Public Property Get HiPic(ByVal Tool As String) As Object
    Set HiPic = frmMain.Pics.GraphicCell(63)
End Property

Public Property Get Pic(ByVal Tool As String) As Object
    Set Pic = frmMain.Pics.GraphicCell(63)
End Property

Public Sub InitTools(UnrealEdApp As UnrealEdApp)
    UnrealEdApp.Tools.Register Me, "BROKEN", "Out of order", ""
End Sub

