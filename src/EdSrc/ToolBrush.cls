VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ToolBrush"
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
    Status = ""
    Value = 0
End Sub

Public Sub DoHelp(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8C As String
    Local8C = Tool
    If Local8C = "CUBE" Then
        Call UNMAIN_Proc2(153)
    Else
        If Local8C = "SPHERE" Then
            Call UNMAIN_Proc2(154)
        Else
            If Local8C = "CYLINDER" Then
                Call UNMAIN_Proc2(156)
            Else
                If Local8C = "CONE" Then
                    Call UNMAIN_Proc2(150)
                Else
                    If Local8C = "STAIR" Then
                        Call UNMAIN_Proc2(152)
                    Else
                        If Local8C = "SPIRAL" Then
                            Call UNMAIN_Proc2(155)
                        Else
                            If Local8C = "LANDSCAPE" Then
                                Call UNMAIN_Proc2(300)
                            Else
                                If Local8C = "2DEDITOR" Then
                                    Call UNMAIN_Proc2(127)
                                Else
                                    If Local8C = "CURVEDSTAIR" Then
                                        Call UNMAIN_Proc2(151)
                                    Else
                                        If Local8C = "SHEET" Then
                                            Call UNMAIN_Proc2(330)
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
    If Local8C = "CUBE" Then
        frmParSolCube.Show
    Else
        If Local8C = "SPHERE" Then
            frmParSolSphere.Show
        Else
            If Local8C = "CYLINDER" Then
                frmParSolTube.Show
            Else
                If Local8C = "CONE" Then
                    frmParSolCone.Show
                Else
                    If Local8C = "STAIR" Then
                        frmParSolLinearStair.Show
                    Else
                        If Local8C = "SPIRAL" Then
                            frmParSolSpiralStair.Show
                        Else
                            If Local8C = "LANDSCAPE" Then
                                frmParSolHeightMap.Show
                            Else
                                If Local8C = "2DEDITOR" Then
                                    frmTwoDee.Show
                                Else
                                    If Local8C = "CURVEDSTAIR" Then
                                        frmParSolCurvedStair.Show
                                    Else
                                        If Local8C = "SHEET" Then
                                            frmPsSheet.Show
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

Public Sub DoClick(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8CG As String
    gUNMAIN_0.Tools.Highlight Tool, -1
    Dim Local98B As String
    Local98B = Tool
    If Local98B = "CUBE" Then
        frmParSolCube.Trigger.Caption = m34
    Else
        If Local98B = "SPHERE" Then
            frmParSolSphere.Trigger.Caption = m34
        Else
            If Local98B = "CYLINDER" Then
                frmParSolTube.Trigger.Caption = m34
            Else
                If Local98B = "CONE" Then
                    frmParSolCone.Trigger.Caption = m34
                Else
                    If Local98B = "STAIR" Then
                        frmParSolLinearStair.Trigger.Caption = m34
                    Else
                        If Local98B = "SPIRAL" Then
                            frmParSolSpiralStair.Trigger.Caption = m34
                        Else
                            If Local98B = "LANDSCAPE" Then
                                frmParSolHeightMap.Trigger.Caption = m34
                            Else
                                If Local98B = "CURVEDSTAIR" Then
                                    frmParSolCurvedStair.Trigger.Caption = m34
                                Else
                                    If Local98B = "SHEET" Then
                                        frmPsSheet.Trigger.Caption = m34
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
    m34 = m34 + 1
End Sub

Public Property Get HiPic(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "CUBE" Then
        Local8E = 49
    Else
        If Local94F = "SPHERE" Then
            Local8E = 50
        Else
            If Local94F = "CYLINDER" Then
                Local8E = 51
            Else
                If Local94F = "CONE" Then
                    Local8E = 52
                Else
                    If Local94F = "STAIR" Then
                        Local8E = 53
                    Else
                        If Local94F = "SPIRAL" Then
                            Local8E = 54
                        Else
                            If Local94F = "LANDSCAPE" Then
                                Local8E = 55
                            Else
                                If Local94F = "2DEDITOR" Then
                                    Local8E = 55
                                Else
                                    If Local94F = "CURVEDSTAIR" Then
                                        Local8E = 56
                                    Else
                                        If Local94F = "SHEET" Then
                                            Local8E = 60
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
    If Local94F = "CUBE" Then
        Local8E = 49
    Else
        If Local94F = "SPHERE" Then
            Local8E = 50
        Else
            If Local94F = "CYLINDER" Then
                Local8E = 51
            Else
                If Local94F = "CONE" Then
                    Local8E = 52
                Else
                    If Local94F = "STAIR" Then
                        Local8E = 53
                    Else
                        If Local94F = "SPIRAL" Then
                            Local8E = 54
                        Else
                            If Local94F = "LANDSCAPE" Then
                                Local8E = 55
                            Else
                                If Local94F = "2DEDITOR" Then
                                    Local8E = 55
                                Else
                                    If Local94F = "CURVEDSTAIR" Then
                                        Local8E = 56
                                    Else
                                        If Local94F = "SHEET" Then
                                            Local8E = 60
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

Public Sub InitTools(UnrealEdApp As Object)
    UnrealEdApp.Tools.Register Me, "CUBE", "Build a cube", "Cube Properties..."
    UnrealEdApp.Tools.Register Me, "SPHERE", "Build a sphere", "Sphere Properties..."
    UnrealEdApp.Tools.Register Me, "CYLINDER", "Build a cylinder", "Cylinder Properties..."
    UnrealEdApp.Tools.Register Me, "CONE", "Build a cone", "Cone Properties..."
    UnrealEdApp.Tools.Register Me, "STAIR", "Build a stair", "Stair Properties..."
    UnrealEdApp.Tools.Register Me, "SPIRAL", "Build a spiral stair", "Spiral Stair Properties..."
    UnrealEdApp.Tools.Register Me, "LANDSCAPE", "Build landscape", "Landscape properties..."
    UnrealEdApp.Tools.Register Me, "2DEDITOR", "2D Shape Editor", ""
    UnrealEdApp.Tools.Register Me, "CURVEDSTAIR", "Build a curved stair", "Curved Stair Properties..."
    UnrealEdApp.Tools.Register Me, "SHEET", "Build a sheet", "Sheet Properties..."
End Sub

