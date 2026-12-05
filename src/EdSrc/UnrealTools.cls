VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "UnrealTools"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Type Rec6
    F0 As String
    F4 As Object
    F8 As String
    FC As String
End Type

Public MaxToolRecords As Integer
Public NumToolRecords As Integer
Dim m38() As Rec6
Dim m3C As New ToolBroken
Dim m40 As New ToolBrush
Dim m44 As New ToolCmd
Dim m48 As New ToolMode
Dim m4C As New ToolToggle
Dim m50 As Object
Dim Unused54 As Long
Dim Unused58 As Long
Dim Unused5C As Long

Public Sub Register(Handler As Object, Tool As String, ActivateName As String, PropertiesName As String)
    If NumToolRecords < MaxToolRecords Then
        With m38(NumToolRecords)
        Set .F4 = Handler
        .F0 = UCase(Tool)
        .F8 = PropertiesName
        .FC = ActivateName
        End With
        NumToolRecords = NumToolRecords + 1
    End If
End Sub

Private Sub Class_Initialize()
    MaxToolRecords = 256
    NumToolRecords = 0
    ReDim m38(MaxToolRecords)
End Sub

Public Function InitTools(Ed As Object) As Variant
    Dim Local98 As Object
    m3C.InitTools Ed
    m40.InitTools Ed
    m44.InitTools Ed
    m48.InitTools Ed
    m4C.InitTools Ed
End Function

Public Function Handlers(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Tool = UCase(Tool)
    For Local8E = 0 To NumToolRecords - 1
        If m38(Local8E).F0 = Tool Then
            Set Handlers = m38(Local8E).F4
            GoTo L7C
        End If
    Next Local8E
    Set Handlers = m38(0&).F4
L7C:
End Function

Public Sub GetNames(ByVal Tool As String, PropertiesName As String, ActivateName As String)
    Dim Local8A As Integer
    Tool = UCase(Tool)
    For Local8A = 0 To NumToolRecords - 1
        If m38(Local8A).F0 = Tool Then
            PropertiesName = m38(Local8A).F8
            ActivateName = m38(Local8A).FC
            GoTo L87
        End If
    Next Local8A
    PropertiesName = ""
    ActivateName = ""
L87:
End Sub

Public Sub Highlight(Tool As String, Highlight As Boolean)
    Dim Local86 As Integer
    gUNMAIN_10 = gUNMAIN_10 + 1
    For Local86 = 0 To gUNMAIN_5E - 1
        If frmMain.ToolIcons(Local86).Tag = Tool Then
            frmMain.ToolIcons(Local86).Value = Highlight
        End If
    Next Local86
    gUNMAIN_10 = gUNMAIN_10 - 1
End Sub

Public Sub ForceNewPictures(ByVal Tool As String, Pic As Object, HiPic As Object)
    Dim Local8A As Integer
    gUNMAIN_10 = gUNMAIN_10 + 1
    For Local8A = 0 To gUNMAIN_5E - 1
        If frmMain.ToolIcons(Local8A).Tag = Tool Then
            frmMain.ToolIcons(Local8A).PictureUp = Pic
            frmMain.ToolIcons(Local8A).PictureDn = HiPic
        End If
    Next Local8A
    gUNMAIN_10 = gUNMAIN_10 - 1
End Sub

Public Sub GetPicture(ByVal Tool As String, PicDest As Object)
    Dim Local8CG As Object
    If Tool = "" Then
        Set PicDest.PictureUp = LoadPicture("")
        Set PicDest.PictureDn = LoadPicture("")
    Else
        Set Local8CG = gUNMAIN_0.Tools.Handlers(Tool).Pic(Tool)
        If Not Local8CG Is Nothing Then
            Set PicDest.PictureUp = Local8CG
        Else
            Set PicDest.PictureUp = Clipboard.GetData(8)
        End If
        Set Local8CG = gUNMAIN_0.Tools.Handlers(Tool).HiPic(Tool)
        If Not Local8CG Is Nothing Then
            Set PicDest.PictureDn = Local8CG
        Else
            Set PicDest.PictureDn = Clipboard.GetData(8)
        End If
    End If
End Sub

Private Sub Class_Terminate()
    Dim Local86 As Integer
    For Local86 = 0 To NumToolRecords
        Set m38(Local86).F4 = Nothing
    Next Local86
End Sub

Public Sub Click(Tool As String)
    Handlers(Tool).DoClick Tool, gUNMAIN_0
End Sub

