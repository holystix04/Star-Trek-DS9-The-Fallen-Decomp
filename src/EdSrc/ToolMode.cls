VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ToolMode"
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
    If Local8C = "CAMERAMOVE" Then
        Call UNMAIN_Proc2(301)
    Else
        If Local8C = "CAMERAZOOM" Then
            Call UNMAIN_Proc2(302)
        Else
            If Local8C = "BRUSHROTATE" Then
                Call UNMAIN_Proc2(305)
            Else
                If Local8C = "BRUSHSHEER" Then
                    Call UNMAIN_Proc2(306)
                Else
                    If Local8C = "BRUSHSCALE" Then
                        Call UNMAIN_Proc2(307)
                    Else
                        If Local8C = "BRUSHSNAP" Then
                            Call UNMAIN_Proc2(331)
                        Else
                            If Local8C = "BRUSHSTRETCH" Then
                                Call UNMAIN_Proc2(308)
                            Else
                                If Local8C = "TEXTUREPAN" Then
                                    Call UNMAIN_Proc2(311)
                                Else
                                    If Local8C = "TEXTURESET" Then
                                        Call UNMAIN_Proc2(312)
                                    Else
                                        If Local8C = "TEXTUREROTATE" Then
                                            Call UNMAIN_Proc2(313)
                                        Else
                                            If Local8C = "TEXTURESCALE" Then
                                                Call UNMAIN_Proc2(314)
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
    If Local8C = "TEXTUREPAN" Then
        frmSurfaceProps.Show
    Else
        If Local8C = "TEXTURESET" Then
            frmSurfaceProps.Show
        Else
            If Local8C = "TEXTUREROTATE" Then
                frmSurfaceProps.Show
            Else
                If Local8C = "TEXTURESCALE" Then
                    frmSurfaceProps.Show
                End If
            End If
        End If
    End If
End Sub

Public Sub DoClick(ByVal Tool As String, UnrealEdApp As Object)
    Dim Local8A As Integer
    gUNMAIN_0.Tools.Highlight (gUNMAIN_0.ToolMode), 0
    Dim LocalA0B As String
    Dim LocalA4O As String
    LocalA0B = Tool
    gUNMAIN_0.ServerExec "MODE " & Tool
    gUNMAIN_0.ToolMode = "MODE:" & Tool
    gUNMAIN_0.ToolMode = Tool
    gUNMAIN_0.Tools.Highlight (gUNMAIN_0.ToolMode), -1
    LocalA4O = Tool
    If LocalA4O = "CAMERAMOVE" Then
        Local8A = 0
    Else
        If LocalA4O = "CAMERAZOOM" Then
            Local8A = 1
        Else
            If LocalA4O = "BRUSHROTATE" Then
                Local8A = 2
            Else
                If LocalA4O = "BRUSHSHEER" Then
                    Local8A = 4
                Else
                    If LocalA4O = "BRUSHSCALE" Then
                        Local8A = 3
                    Else
                        If LocalA4O = "BRUSHSTRETCH" Then
                            Local8A = 5
                        Else
                            If LocalA4O = "BRUSHSNAP" Then
                                Local8A = 6
                            Else
                                If LocalA4O = "TEXTUREPAN" Then
                                    Local8A = 10
                                Else
                                    If LocalA4O = "TEXTURESET" Then
                                        Local8A = 10
                                    Else
                                        If LocalA4O = "TEXTUREROTATE" Then
                                            Local8A = 11
                                        Else
                                            If LocalA4O = "TEXTURESCALE" Then
                                                Local8A = 10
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

Public Property Get HiPic(ByVal Tool As String) As Object
    Dim Local8E As Integer
    Dim Local94F As String
    Local94F = Tool
    If Local94F = "CAMERAMOVE" Then
        Local8E = 0
    Else
        If Local94F = "CAMERAZOOM" Then
            Local8E = 1
        Else
            If Local94F = "BRUSHROTATE" Then
                Local8E = 4
            Else
                If Local94F = "BRUSHSHEER" Then
                    Local8E = 5
                Else
                    If Local94F = "BRUSHSCALE" Then
                        Local8E = 6
                    Else
                        If Local94F = "BRUSHSTRETCH" Then
                            Local8E = 7
                        Else
                            If Local94F = "BRUSHSNAP" Then
                                Local8E = 27
                            Else
                                If Local94F = "TEXTUREPAN" Then
                                    Local8E = 16
                                Else
                                    If Local94F = "TEXTURESET" Then
                                        Local8E = 17
                                    Else
                                        If Local94F = "TEXTUREROTATE" Then
                                            Local8E = 18
                                        Else
                                            If Local94F = "TEXTURESCALE" Then
                                                Local8E = 19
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
    If Local94F = "CAMERAMOVE" Then
        Local8E = 0
    Else
        If Local94F = "CAMERAZOOM" Then
            Local8E = 1
        Else
            If Local94F = "BRUSHROTATE" Then
                Local8E = 4
            Else
                If Local94F = "BRUSHSHEER" Then
                    Local8E = 5
                Else
                    If Local94F = "BRUSHSCALE" Then
                        Local8E = 6
                    Else
                        If Local94F = "BRUSHSTRETCH" Then
                            Local8E = 7
                        Else
                            If Local94F = "BRUSHSNAP" Then
                                Local8E = 27
                            Else
                                If Local94F = "TEXTUREPAN" Then
                                    Local8E = 16
                                Else
                                    If Local94F = "TEXTURESET" Then
                                        Local8E = 17
                                    Else
                                        If Local94F = "TEXTUREROTATE" Then
                                            Local8E = 18
                                        Else
                                            If Local94F = "TEXTURESCALE" Then
                                                Local8E = 19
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
    UnrealEdApp.Tools.Register Me, "CAMERAMOVE", "Move camera", ""
    UnrealEdApp.Tools.Register Me, "CAMERAZOOM", "Zoom camera", ""
    UnrealEdApp.Tools.Register Me, "BRUSHROTATE", "Rotate brush", "Resize/move brush..."
    UnrealEdApp.Tools.Register Me, "BRUSHSHEER", "Sheer brush", "Resize/move brush..."
    UnrealEdApp.Tools.Register Me, "BRUSHSCALE", "Scale brush", "Resize/move brush..."
    UnrealEdApp.Tools.Register Me, "BRUSHSTRETCH", "Stretch brush", "Resize/move brush..."
    UnrealEdApp.Tools.Register Me, "TEXTUREPAN", "Pan textures", "Surface properties..."
    UnrealEdApp.Tools.Register Me, "TEXTURESET", "Set textures", "Surface properties..."
    UnrealEdApp.Tools.Register Me, "TEXTUREROTATE", "Rotate textures", "Surface properties..."
    UnrealEdApp.Tools.Register Me, "TEXTURESCALE", "Scale textures", "Surface properties..."
    UnrealEdApp.Tools.Register Me, "BRUSHSNAP", "SnapScale Brush", "Brush properties..."
End Sub

