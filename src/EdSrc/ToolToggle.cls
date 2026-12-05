VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ToolToggle"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer
Dim Unused36 As Integer
Dim Unused38 As Long
Dim Unused3C As Long
Dim Unused40 As Long

Public Sub GetStatus(ByVal Tool As String, UnrealEdApp As Object, Status As String, Value As Boolean)
    Dim Local8C As String
    Local8C = Tool
    If Local8C = "GRID" Then
        Value = gUNMAIN_0.GridMode
        Status = "Grid is " & undefs_Proc21(Value)
    Else
        If Local8C = "ROTGRID" Then
            Value = gUNMAIN_0.RotGridMode
            Status = "Rotation grid is " & undefs_Proc21(Value)
        Else
            If Local8C = "SPEED" Then
                If gUNMAIN_0.SpeedMode = 0 Then
                    Status = "Slow speed"
                Else
                    If gUNMAIN_0.SpeedMode = 1 Or gUNMAIN_0.SpeedMode = 3 Then
                        Status = "Medium speed"
                    Else
                        Status = "Fast speed"
                    End If
                End If
                Value = 0
            Else
                If Local8C = "SNAPVERTEX" Then
                    Value = gUNMAIN_0.SnapVertex
                    Status = "Vertex snapping is " & undefs_Proc21(Value)
                End If
            End If
        End If
    End If
    gUNMAIN_0.StatusText Status
End Sub

Public Sub DoHelp(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8C As String
    Local8C = Tool
    If Local8C = "GRID" Then
        Call UNMAIN_Proc2(111)
    Else
        If Local8C = "ROTGRID" Then
            Call UNMAIN_Proc2(112)
        Else
            If Local8C = "SNAPVERTEX" Then
                Call UNMAIN_Proc2(405)
            Else
                If Local8C = "SPEED" Then
                    Call UNMAIN_Proc2(315)
                End If
            End If
        End If
    End If
End Sub

Public Sub DoProperties(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8C As String
    Local8C = Tool
End Sub

Public Sub DoClick(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8A As Boolean
    Dim Local90J As String
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "GRID" Then
        If Not m34 Then
            m34 = -1
            gUNMAIN_0.GridMode = Not gUNMAIN_0.GridMode
            gUNMAIN_0.ServerExec "MODE GRID=" & undefs_Proc21(gUNMAIN_0.GridMode)
            gUNMAIN_0.SetGridSize 16, 16, 16
            gUNMAIN_0.SetGridMode -1
            m34 = 0
        End If
    Else
        If Local94F = "ROTGRID" Then
            gUNMAIN_0.RotGridMode = Not gUNMAIN_0.RotGridMode
            gUNMAIN_0.ServerExec "MODE ROTGRID=" & undefs_Proc21(gUNMAIN_0.RotGridMode)
        Else
            If Local94F = "SNAPVERTEX" Then
                gUNMAIN_0.SnapVertex = Not gUNMAIN_0.SnapVertex
                gUNMAIN_0.ServerExec "MODE SNAPVERTEX=" & undefs_Proc21(gUNMAIN_0.SnapVertex)
            Else
                If Local94F = "SPEED" Then
                    gUNMAIN_0.SpeedMode = gUNMAIN_0.SpeedMode + 1
                    If gUNMAIN_0.SpeedMode > 2 Then
                        gUNMAIN_0.SpeedMode = 0
                    End If
                    If gUNMAIN_0.SpeedMode = 0 Then
                        gUNMAIN_0.ServerExec "MODE SPEED=1"
                    Else
                        If gUNMAIN_0.SpeedMode = 1 Or gUNMAIN_0.SpeedMode = 3 Then
                            gUNMAIN_0.ServerExec "MODE SPEED=4"
                        Else
                            gUNMAIN_0.ServerExec "MODE SPEED=16"
                        End If
                    End If
                    gUNMAIN_0.Tools.ForceNewPictures "SPEED", frmMain.Pics.GraphicCell(29 + gUNMAIN_0.SpeedMode), frmMain.HiPics.GraphicCell(29 + gUNMAIN_0.SpeedMode)
                End If
            End If
        End If
    End If
    GetStatus Tool, UnrealEdApp, Local90J, Local8A
    gUNMAIN_0.Tools.Highlight Tool, Local8A
End Sub

Public Property Get HiPic(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "GRID" Then
        Local8E = 32
    Else
        If Local94F = "ROTGRID" Then
            Local8E = 35
        Else
            If Local94F = "SPEED" Then
                Local8E = 30
            Else
                If Local94F = "SNAPVERTEX" Then
                    Local8E = 26
                End If
            End If
        End If
    End If
    Set HiPic = frmMain.HiPics.GraphicCell(Local8E)
End Property

Public Property Get Pic(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "GRID" Then
        Local8E = 32
    Else
        If Local94F = "ROTGRID" Then
            Local8E = 35
        Else
            If Local94F = "SPEED" Then
                Local8E = 30
            Else
                If Local94F = "SNAPVERTEX" Then
                    Local8E = 26
                End If
            End If
        End If
    End If
    Set Pic = frmMain.Pics.GraphicCell(Local8E)
End Property

Public Sub InitTools(UnrealEdApp As UnrealEdApp)
    UnrealEdApp.Tools.Register Me, "GRID", "Toggle grid mode", "Grid Settings..."
    UnrealEdApp.Tools.Register Me, "ROTGRID", "Toggle rotation grid", "Rotation Grid Settings..."
    UnrealEdApp.Tools.Register Me, "SNAPVERTEX", "Toggle vertex snap", "Grid Settings..."
    UnrealEdApp.Tools.Register Me, "SPEED", "Camera speed", ""
End Sub

