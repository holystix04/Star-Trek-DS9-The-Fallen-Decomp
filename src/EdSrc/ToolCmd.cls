VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ToolCmd"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Dim Unused34 As Long
Dim Unused38 As Long
Dim Unused3C As Long

Public Sub GetStatus(ByVal Tool As String, UnrealEdApp As Object, Status As String, Value As Boolean)
    Status = ""
    Value = 0
End Sub

Public Sub DoHelp(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8C As String
    Local8C = Tool
    If Local8C = "ACTOR SELECT INSIDE" Then
        Call UNMAIN_Proc2(130)
    Else
        If Local8C = "ACTOR SELECT INVERT" Then
            Call UNMAIN_Proc2(130)
        Else
            If Local8C = "ACTOR REPLACE BRUSH" Then
                Call UNMAIN_Proc2(130)
            Else
                If Local8C = "ACTOR REPLACE" Then
                    Call UNMAIN_Proc2(130)
                Else
                    If Local8C = "ACTOR HIDE SELECTED" Then
                        Call UNMAIN_Proc2(130)
                    Else
                        If Local8C = "ACTOR HIDE UNSELECTED" Then
                            Call UNMAIN_Proc2(130)
                        Else
                            If Local8C = "ACTOR UNHIDE ALL" Then
                                Call UNMAIN_Proc2(130)
                            Else
                                If Local8C = "ACTOR CLIP Z" Then
                                    Call UNMAIN_Proc2(130)
                                Else
                                    If Local8C = "ACTOR SELECT ALL" Then
                                        Call UNMAIN_Proc2(130)
                                    Else
                                        If Local8C = "POLY SELECT ALL" Then
                                            Call UNMAIN_Proc2(128)
                                        Else
                                            If Local8C = "SELECT ALL" Then
                                                Call UNMAIN_Proc2(402)
                                            Else
                                                If Local8C = "SELECT NONE" Then
                                                    Call UNMAIN_Proc2(402)
                                                Else
                                                    If Local8C = "TRANSACTION UNDO" Then
                                                        Call UNMAIN_Proc2(409)
                                                    Else
                                                        If Local8C = "TRANSACTION REDO" Then
                                                            Call UNMAIN_Proc2(409)
                                                        Else
                                                            If Local8C = "BRUSH ADD" Then
                                                                Call UNMAIN_Proc2(401)
                                                            Else
                                                                If Local8C = "BRUSH SUBTRACT" Then
                                                                    Call UNMAIN_Proc2(401)
                                                                Else
                                                                    If Local8C = "BRUSH FROM INTERSECTION" Then
                                                                        Call UNMAIN_Proc2(401)
                                                                    Else
                                                                        If Local8C = "BRUSH FROM DEINTERSECTION" Then
                                                                            Call UNMAIN_Proc2(401)
                                                                        Else
                                                                            If Local8C = "BRUSH ADD SPECIAL" Then
                                                                                Call UNMAIN_Proc2(316)
                                                                            Else
                                                                                If Local8C = "BRUSH ADDMOVER" Then
                                                                                    Call UNMAIN_Proc2(401)
                                                                                Else
                                                                                    If Local8C = "BRUSH FROM HULL" Then
                                                                                        Call UNMAIN_Proc2(401)
                                                                                    Else
                                                                                        If Local8C = "BRUSH FROM INTERIOR" Then
                                                                                            Call UNMAIN_Proc2(401)
                                                                                        Else
                                                                                            If Local8C = "BRUSH RESTORE" Then
                                                                                                Call UNMAIN_Proc2(401)
                                                                                            Else
                                                                                                If Local8C = "HELP" Then
                                                                                                    Call UNMAIN_Proc2(126)
                                                                                                Else
                                                                                                    If Local8C = "TOOLS" Then
                                                                                                        Call UNMAIN_Proc2(408)
                                                                                                    End If
                                                                                                End If
                                                                                            End If
                                                                                        End If
                                                                                    End If
                                                                                End If
                                                                            End If
                                                                        End If
                                                                    End If
                                                                End If
                                                            End If
                                                        End If
                                                    End If
                                                End If
                                            End If
                                        End If
                                    End If
                                End If
                            End If
                        End If
                    End If
                End If
            End If
        End If
    End If
End Sub

Public Sub DoProperties(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8C As String
    Local8C = Tool
    If Local8C = "POLY SELECT ALL" Then
        gUNMAIN_5C = 1
    Else
        If Local8C = "SELECT NONE" Then
            gUNMAIN_5C = 1
        Else
            If Local8C = "SELECT ALL" Then
                gUNMAIN_5C = 1
            Else
                If Local8C = "ACTOR SELECT ALL" Then
                    gUNMAIN_5C = 1
                End If
            End If
        End If
    End If
End Sub

Public Sub DoClick(ByVal Tool As String, UnrealEdApp As Object)
    gUNMAIN_0.Tools.Highlight Tool, -1
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "HELP" Then
        gUNMAIN_0.Tools.Handlers(gUNMAIN_0.MRUTool).DoHelp gUNMAIN_0.MRUTool, gUNMAIN_0
    Else
        If Local94F = "BRUSH ADD SPECIAL" Then
            frmAddSpecial.Show
            Dim LocalD8 As String
        Else
            If Local94F = "BRUSH ADDMOVER" Then
                gUNMAIN_0.ServerExec "BRUSH ADDMOVER CLASS=" & gUNMAIN_0.CurrentClass
            Else
                If Local94F = "ACTOR REPLACE" Then
                    gUNMAIN_0.ServerExec "ACTOR REPLACE CLASS=" & gUNMAIN_0.CurrentClass
                Else
                    gUNMAIN_0.ServerExec (Tool)
                End If
            End If
        End If
    End If
    LocalD8 = Tool
    If LocalD8 = "ACTOR SELECT INSIDE" Then
        gUNMAIN_0.StatusText "Select Inside"
    Else
        If LocalD8 = "ACTOR SELECT INVERT" Then
            gUNMAIN_0.StatusText "Invert Selection"
        Else
            If LocalD8 = "ACTOR REPLACE BRUSH" Then
                gUNMAIN_0.StatusText "Replace Selected Brushes"
            Else
                If LocalD8 = "ACTOR REPLACE" Then
                    gUNMAIN_0.StatusText "Replace Selected Actors"
                Else
                    If LocalD8 = "ACTOR HIDE SELECTED" Then
                        gUNMAIN_0.StatusText "Hide Selected Actors"
                    Else
                        If LocalD8 = "ACTOR HIDE UNSELECTED" Then
                            gUNMAIN_0.StatusText "Drawing Region: Selected Actors"
                        Else
                            If LocalD8 = "ACTOR UNHIDE ALL" Then
                                gUNMAIN_0.StatusText "Drawing Region: Off"
                            Else
                                If LocalD8 = "ACTOR CLIP Z" Then
                                    gUNMAIN_0.StatusText "Drawing Region: Clip Z"
                                Else
                                    If LocalD8 = "ACTOR SELECT ALL" Then
                                        gUNMAIN_0.StatusText "Select All Actors"
                                    Else
                                        If LocalD8 = "POLY SELECT ALL" Then
                                            gUNMAIN_0.StatusText "Select All Textures"
                                        Else
                                            If LocalD8 = "SELECT ALL" Then
                                                gUNMAIN_0.StatusText "Select All"
                                            Else
                                                If LocalD8 = "SELECT NONE" Then
                                                    gUNMAIN_0.StatusText "Select None"
                                                Else
                                                    If LocalD8 = "TRANSACTION UNDO" Then
                                                        gUNMAIN_0.StatusText "Undo"
                                                    Else
                                                        If LocalD8 = "TRANSACTION REDO" Then
                                                            gUNMAIN_0.StatusText "Redo"
                                                        Else
                                                            If LocalD8 = "BRUSH ADD" Then
                                                                gUNMAIN_0.StatusText "Add Brush To World"
                                                            Else
                                                                If LocalD8 = "BRUSH SUBTRACT" Then
                                                                    gUNMAIN_0.StatusText "Subtract Brush From World"
                                                                Else
                                                                    If LocalD8 = "BRUSH FROM INTERSECTION" Then
                                                                        gUNMAIN_0.StatusText "Intersect Brush With World"
                                                                    Else
                                                                        If LocalD8 = "BRUSH FROM DEINTERSECTION" Then
                                                                            gUNMAIN_0.StatusText "Deintersect Brush With World"
                                                                        Else
                                                                            If LocalD8 = "BRUSH FROM HULL" Then
                                                                                gUNMAIN_0.StatusText "Brush From Hull"
                                                                            Else
                                                                                If LocalD8 = "BRUSH FROM INTERIOR" Then
                                                                                    gUNMAIN_0.StatusText "Brush From Interior"
                                                                                Else
                                                                                    If LocalD8 = "BRUSH RESTORE" Then
                                                                                        gUNMAIN_0.StatusText "Restore Brush"
                                                                                    Else
                                                                                        If LocalD8 = "BRUSH ADDMOVER" Then
                                                                                            gUNMAIN_0.StatusText "Add Movable Brush"
                                                                                        End If
                                                                                    End If
                                                                                End If
                                                                            End If
                                                                        End If
                                                                    End If
                                                                End If
                                                            End If
                                                        End If
                                                    End If
                                                End If
                                            End If
                                        End If
                                    End If
                                End If
                            End If
                        End If
                    End If
                End If
            End If
        End If
    End If
    gUNMAIN_0.Tools.Highlight Tool, 0
End Sub

Public Property Get HiPic(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "ACTOR SELECT INSIDE" Then
        Local8E = 64
    Else
        If Local94F = "ACTOR SELECT INVERT" Then
            Local8E = 65
        Else
            If Local94F = "ACTOR REPLACE BRUSH" Then
                Local8E = 72
            Else
                If Local94F = "ACTOR REPLACE" Then
                    Local8E = 73
                Else
                    If Local94F = "ACTOR HIDE SELECTED" Then
                        Local8E = 74
                    Else
                        If Local94F = "ACTOR HIDE UNSELECTED" Then
                            Local8E = 66
                        Else
                            If Local94F = "ACTOR UNHIDE ALL" Then
                                Local8E = 67
                            Else
                                If Local94F = "ACTOR CLIP Z" Then
                                    Local8E = 68
                                Else
                                    If Local94F = "POLY SELECT ALL" Then
                                        Local8E = 8
                                    Else
                                        If Local94F = "ACTOR SELECT ALL" Then
                                            Local8E = 11
                                        Else
                                            If Local94F = "SELECT NONE" Then
                                                Local8E = 10
                                            Else
                                                If Local94F = "SELECT ALL" Then
                                                    Local8E = 11
                                                Else
                                                    If Local94F = "TRANSACTION UNDO" Then
                                                        Local8E = 38
                                                    Else
                                                        If Local94F = "TRANSACTION REDO" Then
                                                            Local8E = 39
                                                        Else
                                                            If Local94F = "BRUSH ADD" Then
                                                                Local8E = 40
                                                            Else
                                                                If Local94F = "BRUSH SUBTRACT" Then
                                                                    Local8E = 41
                                                                Else
                                                                    If Local94F = "BRUSH FROM INTERSECTION" Then
                                                                        Local8E = 42
                                                                    Else
                                                                        If Local94F = "BRUSH FROM DEINTERSECTION" Then
                                                                            Local8E = 43
                                                                        Else
                                                                            If Local94F = "BRUSH ADD SPECIAL" Then
                                                                                Local8E = 46
                                                                            Else
                                                                                If Local94F = "BRUSH FROM HULL" Then
                                                                                    Local8E = 46
                                                                                Else
                                                                                    If Local94F = "BRUSH FROM INTERIOR" Then
                                                                                        Local8E = 45
                                                                                    Else
                                                                                        If Local94F = "BRUSH RESTORE" Then
                                                                                            Local8E = 44
                                                                                        Else
                                                                                            If Local94F = "BRUSH ADDMOVER" Then
                                                                                                Local8E = 62
                                                                                            Else
                                                                                                If Local94F = "HELP" Then
                                                                                                    Local8E = 37
                                                                                                Else
                                                                                                    If Local94F = "TOOLS" Then
                                                                                                        Local8E = 22
                                                                                                    End If
                                                                                                End If
                                                                                            End If
                                                                                        End If
                                                                                    End If
                                                                                End If
                                                                            End If
                                                                        End If
                                                                    End If
                                                                End If
                                                            End If
                                                        End If
                                                    End If
                                                End If
                                            End If
                                        End If
                                    End If
                                End If
                            End If
                        End If
                    End If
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
    If Local94F = "ACTOR SELECT INSIDE" Then
        Local8E = 64
    Else
        If Local94F = "ACTOR SELECT INVERT" Then
            Local8E = 65
        Else
            If Local94F = "ACTOR REPLACE BRUSH" Then
                Local8E = 72
            Else
                If Local94F = "ACTOR REPLACE" Then
                    Local8E = 73
                Else
                    If Local94F = "ACTOR HIDE SELECTED" Then
                        Local8E = 74
                    Else
                        If Local94F = "ACTOR HIDE UNSELECTED" Then
                            Local8E = 66
                        Else
                            If Local94F = "ACTOR UNHIDE ALL" Then
                                Local8E = 67
                            Else
                                If Local94F = "ACTOR CLIP Z" Then
                                    Local8E = 68
                                Else
                                    If Local94F = "POLY SELECT ALL" Then
                                        Local8E = 8
                                    Else
                                        If Local94F = "ACTOR SELECT ALL" Then
                                            Local8E = 11
                                        Else
                                            If Local94F = "SELECT NONE" Then
                                                Local8E = 10
                                            Else
                                                If Local94F = "SELECT ALL" Then
                                                    Local8E = 11
                                                Else
                                                    If Local94F = "TRANSACTION UNDO" Then
                                                        Local8E = 38
                                                    Else
                                                        If Local94F = "TRANSACTION REDO" Then
                                                            Local8E = 39
                                                        Else
                                                            If Local94F = "BRUSH ADD" Then
                                                                Local8E = 40
                                                            Else
                                                                If Local94F = "BRUSH SUBTRACT" Then
                                                                    Local8E = 41
                                                                Else
                                                                    If Local94F = "BRUSH FROM INTERSECTION" Then
                                                                        Local8E = 42
                                                                    Else
                                                                        If Local94F = "BRUSH FROM DEINTERSECTION" Then
                                                                            Local8E = 43
                                                                        Else
                                                                            If Local94F = "BRUSH ADD SPECIAL" Then
                                                                                Local8E = 46
                                                                            Else
                                                                                If Local94F = "BRUSH FROM HULL" Then
                                                                                    Local8E = 46
                                                                                Else
                                                                                    If Local94F = "BRUSH FROM INTERIOR" Then
                                                                                        Local8E = 45
                                                                                    Else
                                                                                        If Local94F = "BRUSH RESTORE" Then
                                                                                            Local8E = 44
                                                                                        Else
                                                                                            If Local94F = "BRUSH ADDMOVER" Then
                                                                                                Local8E = 62
                                                                                            Else
                                                                                                If Local94F = "HELP" Then
                                                                                                    Local8E = 37
                                                                                                Else
                                                                                                    If Local94F = "TOOLS" Then
                                                                                                        Local8E = 22
                                                                                                    End If
                                                                                                End If
                                                                                            End If
                                                                                        End If
                                                                                    End If
                                                                                End If
                                                                            End If
                                                                        End If
                                                                    End If
                                                                End If
                                                            End If
                                                        End If
                                                    End If
                                                End If
                                            End If
                                        End If
                                    End If
                                End If
                            End If
                        End If
                    End If
                End If
            End If
        End If
    End If
    Set Pic = frmMain.Pics.GraphicCell(Local8E)
End Property

Public Sub InitTools(UnrealEdApp As UnrealEdApp)
    UnrealEdApp.Tools.Register Me, "ACTOR SELECT INSIDE", "Select actors inside brush", ""
    UnrealEdApp.Tools.Register Me, "ACTOR SELECT INVERT", "Invert actor selection state", ""
    UnrealEdApp.Tools.Register Me, "ACTOR REPLACE BRUSH", "Replace selected brushes", ""
    UnrealEdApp.Tools.Register Me, "ACTOR REPLACE", "Replace selected non-brush actors", ""
    UnrealEdApp.Tools.Register Me, "ACTOR HIDE SELECTED", "Hide Selected Actors", ""
    UnrealEdApp.Tools.Register Me, "ACTOR HIDE UNSELECTED", "Drawing Region: Selected Actors", ""
    UnrealEdApp.Tools.Register Me, "ACTOR UNHIDE ALL", "Drawing Region: Off", ""
    UnrealEdApp.Tools.Register Me, "ACTOR CLIP Z", "Drawing Region: Brush Z (Depth)", ""
    UnrealEdApp.Tools.Register Me, "ACTOR SELECT ALL", "Select all actors", ""
    UnrealEdApp.Tools.Register Me, "POLY SELECT ALL", "Select all polys", ""
    UnrealEdApp.Tools.Register Me, "SELECT ALL", "Select all", ""
    UnrealEdApp.Tools.Register Me, "SELECT NONE", "Select none", ""
    UnrealEdApp.Tools.Register Me, "TRANSACTION UNDO", "Undo last operation", ""
    UnrealEdApp.Tools.Register Me, "TRANSACTION REDO", "Redo operation", ""
    UnrealEdApp.Tools.Register Me, "BRUSH ADD", "Add brush to world", ""
    UnrealEdApp.Tools.Register Me, "BRUSH SUBTRACT", "Subtract brush from world", ""
    UnrealEdApp.Tools.Register Me, "BRUSH FROM INTERSECTION", "Brush intersection", ""
    UnrealEdApp.Tools.Register Me, "BRUSH FROM DEINTERSECTION", "Brush deintersection", ""
    UnrealEdApp.Tools.Register Me, "BRUSH ADD SPECIAL", "Add Special Brush", ""
    UnrealEdApp.Tools.Register Me, "BRUSH FROM HULL", "Brush hull", ""
    UnrealEdApp.Tools.Register Me, "BRUSH FROM INTERIOR", "Brush interior", ""
    UnrealEdApp.Tools.Register Me, "BRUSH RESTORE", "Restore brush", "Resize/move brush..."
    UnrealEdApp.Tools.Register Me, "BRUSH ADDMOVER", "Add movable brush", ""
    UnrealEdApp.Tools.Register Me, "HELP", "Get Help", ""
    UnrealEdApp.Tools.Register Me, "TOOLS", "Add-On Tools", ""
End Sub

