Attribute VB_Name = "undefs"
Option Explicit

Declare Function GetWindowLongA Lib "user32" Alias "GetWindowLongA" () As Long
Declare Function SetWindowWord Lib "user32" Alias "SetWindowWord" () As Long
Declare Function RedrawWindow Lib "user32" Alias "RedrawWindow" () As Long
Declare Function UpdateWindow Lib "user32" Alias "UpdateWindow" (ByVal p1 As Long) As Long
Declare Function GdiFlush Lib "gdi32" Alias "GdiFlush" () As Long
Declare Function InvalidateRect Lib "user32" Alias "InvalidateRect" (ByVal p1 As Long, ByVal p2 As Long, ByVal p3 As Long) As Long
Declare Function GetWindowRect Lib "user32" Alias "GetWindowRect" (ByVal p1 As Long, p2 As Long) As Long
Declare Function GetClientRect Lib "user32" Alias "GetClientRect" (ByVal p1 As Long, p2 As Long) As Long
Declare Function GetDesktopWindow Lib "user32" Alias "GetDesktopWindow" () As Long
Declare Function SetWindowLongA Lib "user32" Alias "SetWindowLongA" (ByVal p1 As Long, ByVal p2 As Long, ByVal p3 As Long) As Long
Declare Function SetParent Lib "user32" Alias "SetParent" (ByVal p1 As Long, ByVal p2 As Long) As Long
Declare Function SetWindowPos Lib "user32" Alias "SetWindowPos" (ByVal p1 As Long, ByVal p2 As Long, ByVal p3 As Long, ByVal p4 As Long, ByVal p5 As Long, ByVal p6 As Long, ByVal p7 As Long) As Long
Declare Function GetWindow Lib "user32" Alias "GetWindow" (ByVal p1 As Long, ByVal p2 As Long) As Long
Declare Function RegCloseKey Lib "advapi32.dll" Alias "RegCloseKey" (ByVal p1 As Long) As Long
Declare Function RegCreateKeyA Lib "advapi32.dll" Alias "RegCreateKeyA" (ByVal p1 As Long, ByVal p2 As String, p3 As Long) As Long
Declare Function RegDeleteKeyA Lib "advapi32.dll" Alias "RegDeleteKeyA" () As Long
Declare Function RegEnumKeyA Lib "advapi32.dll" Alias "RegEnumKeyA" () As Long
Declare Function RegEnumValueA Lib "advapi32.dll" Alias "RegEnumValueA" () As Long
Declare Function RegLoadKeyA Lib "advapi32.dll" Alias "RegLoadKeyA" () As Long
Declare Function RegOpenKeyA Lib "advapi32.dll" Alias "RegOpenKeyA" (ByVal p1 As Long, ByVal p2 As String, p3 As Long) As Long
Declare Function RegOpenKeyExA Lib "advapi32.dll" Alias "RegOpenKeyExA" () As Long
Declare Function RegQueryValueA Lib "advapi32.dll" Alias "RegQueryValueA" () As Long
Declare Function RegQueryValueExA Lib "advapi32.dll" Alias "RegQueryValueExA" (ByVal p1 As Long, ByVal p2 As String, ByVal p3 As Long, p4 As Long, ByVal p5 As String, p6 As Long) As Long
Declare Function RegReplaceKeyA Lib "advapi32.dll" Alias "RegReplaceKeyA" () As Long
Declare Function RegRestoreKeyA Lib "advapi32.dll" Alias "RegRestoreKeyA" () As Long
Declare Function RegSaveKeyA Lib "advapi32.dll" Alias "RegSaveKeyA" () As Long
Declare Function RegSetKeySecurity Lib "advapi32.dll" Alias "RegSetKeySecurity" () As Long
Declare Function RegSetValueA Lib "advapi32.dll" Alias "RegSetValueA" () As Long
Declare Function RegSetValueExA Lib "advapi32.dll" Alias "RegSetValueExA" (ByVal p1 As Long, ByVal p2 As String, ByVal p3 As Long, ByVal p4 As Long, ByVal p5 As String, ByVal p6 As Long) As Long
Declare Function RegUnLoadKeyA Lib "advapi32.dll" Alias "RegUnLoadKeyA" () As Long
Declare Function InitiateSystemShutdownA Lib "advapi32.dll" Alias "InitiateSystemShutdownA" () As Long
Declare Function AbortSystemShutdownA Lib "advapi32.dll" Alias "AbortSystemShutdownA" () As Long
Declare Function SendMessageA Lib "user32" Alias "SendMessageA" (ByVal p1 As Long, ByVal p2 As Long, ByVal p3 As Long, p4 As Long) As Long
Declare Function PostMessageA Lib "user32" Alias "PostMessageA" () As Long

Type Rec7
    F0 As Single
    F4 As Single
    F8 As Single
End Type

Type Rec3
    F0 As Rec7
    FC As Single
     Pad10 As Long
     Pad14 As Long
    F18 As Single
     Pad1C As Long
     Pad20 As Long
    F24 As Single
     Pad28 As Long
     Pad2C As Long
    F30 As Integer
     Pad32 As Integer
    F34(12) As Rec7
    FD0 As Long
    FD4 As String
    FD8 As String
End Type

Type Rec2
    F0(250) As Rec3
    FD7B4 As Integer
     PadD7B6 As Integer
    FD7B8 As String
    FD7BC As String
End Type

Global gundefs_0 As Integer
Global Unused2 As Integer
Global gundefs_4 As Rec2
Global UnusedD7C4 As Long
Global gundefs_D7C8 As Long
Global gundefs_D7CC As Long
Global gundefs_D7D0 As Long
Global gundefs_D7D4 As Long
Global gundefs_D7D8 As Long
Global gundefs_D7DC As Long
Global gundefs_D7E0 As Long
Global gundefs_D7E4 As Long
Global UnusedD7E8 As Long

Sub undefs_Proc0(Optional Arg1 As Boolean)
    Dim Local88 As String
    Dim Local8A As Integer
    Dim Local8C As Integer
    Dim Local90 As String
    Local90 = Chr(13&) + Chr(10&)
    If IsMissing(Arg1) Then
        Local88 = "BRUSH SET" & Local90 & Local90
    Else
        If Arg1 = 1 Then
            Local88 = "BRUSH MORE" & Local90 & Local90
        Else
            Local88 = "BRUSH SET" & Local90 & Local90
        End If
    End If
    Local88 = Local88 & "BEGIN POLYLIST" & Local90
    For Local8A = 1 To gundefs_4.FD7B4
        Local88 = Local88 & "BEGIN POLYGON"
        If gundefs_4.F0(Local8A).FD4 <> "" Then
            Local88 = Local88 & " GROUP=" & gundefs_4.F0(Local8A).FD4
            If gundefs_4.F0(Local8A).FD0 <> 0& Then
                Local88 = Local88 & " FLAGS=" & Trim(Str(gundefs_4.F0(Local8A).FD0)) & Local90
            End If
        End If
        If gundefs_4.F0(Local8A).FD8 <> "" Then
            Local88 = Local88 & " ITEM=" & gundefs_4.F0(Local8A).FD8
        End If
        Local88 = Local88 & Local90
        If gundefs_4.F0(Local8A).F0.F0 <> 32767 Then
            Local88 = Local88 & " ORIGIN " & undefs_Proc10(gundefs_4.F0(Local8A).F0) & Local90
        End If
        For Local8C = 1 To gundefs_4.F0(Local8A).F30
            Local88 = Local88 & " VERTEX " & undefs_Proc10(gundefs_4.F0(Local8A).F34(Local8C)) & Local90
        Next Local8C
        Local88 = Local88 & Local90
        Local88 = Local88 & "END POLYGON" & Local90
    Next Local8A
    Local88 = Local88 & "END POLYLIST" & Local90
    gUNMAIN_0.ServerExec Local88
End Sub

Sub undefs_Proc1(Arg1 As Integer)
    gundefs_4.F0(Arg1).F0.F0 = 32767
    gundefs_4.F0(Arg1).FC = 32767
    gundefs_4.F0(Arg1).F18 = 32767
    gundefs_4.F0(Arg1).F24 = 32767
    gundefs_4.F0(Arg1).F30 = 0
    gundefs_4.F0(Arg1).FD0 = 0&
    gundefs_4.F0(Arg1).FD4 = ""
    gundefs_4.F0(Arg1).FD8 = ""
End Sub

Function undefs_Proc2(Arg1 As Double, Arg2 As Double, Arg3 As Double) As Double
    If Arg1 < Arg2 Then
        undefs_Proc2 = Arg2
    Else
        If Arg1 > Arg3 Then
            undefs_Proc2 = Arg3
        Else
            undefs_Proc2 = Arg1
        End If
    End If
End Function

Sub undefs_Proc3(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As Integer, Arg8 As Integer, Arg9 As String, Arg10 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg9
    gundefs_4.F0(Arg1).FD8 = Arg10
    Local86 = Arg2
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4 + Arg7, Arg5, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4 + Arg7, Arg5 + Arg8, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5 + Arg8, Arg6)
End Sub

Sub undefs_Proc4(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As Integer, Arg8 As Integer, Arg9 As String, Arg10 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg9
    gundefs_4.F0(Arg1).FD8 = Arg10
    Local86 = Arg2
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4 + Arg7, Arg5, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4 + Arg7, Arg5, Arg6 + Arg8)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5, Arg6 + Arg8)
End Sub

Sub undefs_Proc5(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As Single, Arg8 As Single, Arg9 As String, Arg10 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg9
    gundefs_4.F0(Arg1).FD8 = Arg10
    Local86 = Arg2
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5 + Arg7, Arg6)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5 + Arg7, Arg6 + Arg8)
    Local86 = Local86 + Arg3
    Call undefs_Proc9(Arg1, Local86, Arg4, Arg5, Arg6 + Arg8)
End Sub

Sub undefs_Proc6(Arg1 As Integer, Arg2 As Single, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As String, Arg8 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg7
    gundefs_4.F0(Arg1).FD8 = Arg8
    Local86 = Arg2
    gundefs_4.F0(Arg1).F34(Local86).F0 = -Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = -Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = -Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = -Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
End Sub

Sub undefs_Proc7(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As String, Arg8 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg7
    gundefs_4.F0(Arg1).FD8 = Arg8
    Local86 = Arg2
    gundefs_4.F0(Arg1).F34(Local86).F0 = -Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = -Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = -Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = -Arg6
End Sub

Sub undefs_Proc8(Arg1 As Integer, Arg2 As Integer, Arg3 As Integer, Arg4 As Single, Arg5 As Single, Arg6 As Single, Arg7 As String, Arg8 As String)
    Dim Local86 As Integer
    Call undefs_Proc1((Arg1))
    gundefs_4.F0(Arg1).F30 = 4
    gundefs_4.F0(Arg1).FD4 = Arg7
    gundefs_4.F0(Arg1).FD8 = Arg8
    Local86 = Arg2
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = -Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = -Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = -Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = Arg6
    Local86 = Local86 + Arg3
    gundefs_4.F0(Arg1).F34(Local86).F0 = Arg4
    gundefs_4.F0(Arg1).F34(Local86).F4 = Arg5
    gundefs_4.F0(Arg1).F34(Local86).F8 = -Arg6
End Sub

Sub undefs_Proc9(Arg1 As Integer, Arg2 As Integer, Arg3 As Single, Arg4 As Single, Arg5 As Single)
    gundefs_4.F0(Arg1).F34(Arg2).F0 = Arg3
    gundefs_4.F0(Arg1).F34(Arg2).F4 = Arg4
    gundefs_4.F0(Arg1).F34(Arg2).F8 = Arg5
End Sub

Function undefs_Proc10(Arg1 As Rec7) As String
    undefs_Proc10 = "X=" & Str(Int(Arg1.F0 * 10000) / 10000) & " Y=" & Str(Int(Arg1.F4 * 10000) / 10000) & " Z=" & Str(Int(Arg1.F8 * 10000) / 10000)
End Function

Function undefs_Proc11(Arg1 As String) As String
    Dim Local8C As Long
    Dim Local90 As Long
    Dim Local94 As String
    Dim Local98 As String
    Local8C = InStr(1&, Arg1, Chr(0&), 0&)
    If Local8C = 0& Then
        Local98 = Arg1
        Arg1 = ""
    Else
        Local94 = Left(Arg1, Local8C - 1&)
        Arg1 = Trim(Mid(Arg1, Local8C + 1&))
        Local90 = InStr(1&, Arg1, Chr(0&), 0&)
        If Local90 = 0& Then
            Local98 = Local94 & "\" & Arg1
            Arg1 = ""
        Else
            Local98 = (Local94 & "\") + Trim(Left(Arg1, Local90 - 1&))
            Arg1 = Local94 + Trim(Mid(Arg1, Local90))
        End If
    End If
    undefs_Proc11 = Local98
End Function

Function undefs_Proc12(ByVal Arg1 As String) As String
    Do While InStr(1&, Arg1, "\", 0&) <> 0&
        Arg1 = Mid(Arg1, InStr(1&, Arg1, "\", 0&) + 1&)
    Loop
    If InStr(1&, Arg1, ".", 0&) <> 0& Then
        Arg1 = Left(Arg1, InStr(1&, Arg1, ".", 0&) - 1&)
    End If
    undefs_Proc12 = Arg1
End Function

Sub undefs_Proc13(Arg1 As String)
    Call RegOpenKeyA(-2147483647, "Software", gundefs_D7C8)
    Call RegCreateKeyA(gundefs_D7C8, "Epic MegaGames", gundefs_D7CC)
    Call RegCreateKeyA(gundefs_D7CC, Arg1, gundefs_D7D0)
    gundefs_D7D4 = 0&
    Call RegOpenKeyA(-2147483646, "Software", gundefs_D7D8)
    Call RegCreateKeyA(gundefs_D7D8, "Epic MegaGames", gundefs_D7DC)
    Call RegCreateKeyA(gundefs_D7DC, Arg1, gundefs_D7E0)
    gundefs_D7E4 = 0&
End Sub

Sub undefs_Proc14()
    Call undefs_Proc15("")
    Call undefs_Proc18("")
    Call RegCloseKey(gundefs_D7D0)
    Call RegCloseKey(gundefs_D7CC)
    Call RegCloseKey(gundefs_D7C8)
    Call RegCloseKey(gundefs_D7E0)
    Call RegCloseKey(gundefs_D7DC)
    Call RegCloseKey(gundefs_D7D8)
End Sub

Sub undefs_Proc15(Arg1 As String)
    If gundefs_D7D4 <> 0& Then
        Call RegCloseKey(gundefs_D7D4)
    End If
    If Arg1 = "" Then
        gundefs_D7D4 = 0&
    Else
        Call RegCreateKeyA(gundefs_D7D0, Arg1, gundefs_D7D4)
    End If
End Sub

Sub undefs_Proc16(Arg1 As String, Arg2 As String)
    Dim Local88 As Long
    Local88 = gundefs_D7D4
    If Local88 = 0& Then
        Local88 = gundefs_D7D0
    End If
    If Arg2 <> "" Then
        Call RegSetValueExA(Local88, Arg1, 0&, 1&, Arg2, Len(Arg2))
    Else
        Call RegSetValueExA(Local88, Arg1, 0&, 1&, " ", 1&)
    End If
End Sub

Function undefs_Proc17(Arg1 As String, Arg2 As String) As String
    Dim Local8C As Long
    Dim Local90 As Long
    If gundefs_0 Then
        undefs_Proc17 = Arg2
    Else
        Local8C = gundefs_D7D4
        If Local8C = 0& Then
            Local8C = gundefs_D7D0
        End If
        Local90 = 1024&
        undefs_Proc17 = Space(1024&)
        Call RegQueryValueExA(Local8C, Arg1, 0&, 1&, undefs_Proc17, Local90)
        undefs_Proc17 = Trim(undefs_Proc17)
        If undefs_Proc17 = "" Then
            undefs_Proc17 = Arg2
        Else
            undefs_Proc17 = Left(undefs_Proc17, Local90)
            If Len(undefs_Proc17) > 0& Then
                If Asc(Right(undefs_Proc17, 1&)) = 0 Then
                    undefs_Proc17 = Left(undefs_Proc17, Len(undefs_Proc17) - 1&)
                End If
            End If
        End If
    End If
End Function

Sub undefs_Proc18(Arg1 As String)
    If gundefs_D7E4 <> 0& Then
        Call RegCloseKey(gundefs_D7E4)
    End If
    If Arg1 = "" Then
        gundefs_D7E4 = 0&
    Else
        Call RegCreateKeyA(gundefs_D7E0, Arg1, gundefs_D7E4)
    End If
End Sub

Function undefs_Proc19(Arg1 As String, Arg2 As String) As Long
    undefs_Proc19 = gundefs_D7E4
    If undefs_Proc19 = 0& Then
        undefs_Proc19 = gundefs_D7E0
    End If
    Call RegSetValueExA(undefs_Proc19, Arg1, 0&, 1&, Arg2, Len(Arg2))
End Function

Function undefs_Proc20(Arg1 As String, Arg2 As String) As String
    Dim Local8C As Long
    Dim Local90 As Long
    If gundefs_0 Then
        undefs_Proc20 = Arg2
    Else
        Local8C = gundefs_D7E4
        If Local8C = 0& Then
            Local8C = gundefs_D7E0
        End If
        Local90 = 1024&
        undefs_Proc20 = Space(1024&)
        Call RegQueryValueExA(Local8C, Arg1, 0&, 1&, undefs_Proc20, Local90)
        undefs_Proc20 = Trim(undefs_Proc20)
        If undefs_Proc20 = "" Then
            undefs_Proc20 = Arg2
        Else
            undefs_Proc20 = Left(undefs_Proc20, Local90)
            If Len(undefs_Proc20) > 0& Then
                If Asc(Right(undefs_Proc20, 1&)) = 0 Then
                    undefs_Proc20 = Left(undefs_Proc20, Len(undefs_Proc20) - 1&)
                End If
            End If
        End If
    End If
End Function

Function undefs_Proc21(ByVal Arg1 As Integer) As String
    If Arg1 = 0 Then
        undefs_Proc21 = "off"
    Else
        undefs_Proc21 = "on"
    End If
End Function

Sub undefs_Proc22(Arg1 As String)
    gundefs_4.FD7B4 = 0
    gundefs_4.FD7B8 = Arg1
    gundefs_4.FD7BC = ""
End Sub

Sub undefs_Proc23(Arg1 As Long)
    Call SendMessageA(Arg1, 11&, 1&, 0&)
    Call InvalidateRect(Arg1, 0&, 0&)
    Call UpdateWindow(Arg1)
End Sub

Sub undefs_Proc24(Arg1 As Long)
    Call SendMessageA(Arg1, 11&, 0&, 0&)
End Sub

Sub undefs_Proc25()
    Dim Local88 As String
    Dim Local8C As String
    Dim Local90 As String
    Local90 = App.EXEName & ".EXE" & "," & ""
    Call undefs_Proc13("UnrealEd")
    Call undefs_Proc15("Addons")
    Local88 = ""
    Do While Local88 <> ""
        If InStr(1&, Local88, ",", 0&) Then
            Local8C = Left(Local88, InStr(1&, Local88, ",", 0&) - 1&)
            Local88 = Mid(Local88, InStr(1&, Local88, ",", 0&) + 1&)
        Else
            Local8C = Local88
            Local88 = ""
        End If
        Call undefs_Proc16(Local8C, Local90)
    Loop
    Call undefs_Proc14
End Sub

Function undefs_Proc26(Arg1 As String) As String
    If Arg1 <> "" Then
LB:
        undefs_Proc26 = Left(Arg1, 1&)
        Arg1 = Mid(Arg1, 2&)
        If undefs_Proc26 = " " Then
            GoTo LB
        End If
    Else
        undefs_Proc26 = ""
    End If
End Function

Function undefs_Proc27(Arg1 As String) As Integer
    If Arg1 >= "0" And Arg1 <= "9" Then
        undefs_Proc27 = Asc(Arg1) - Asc("0")
    Else
        If Arg1 >= "a" And Arg1 <= "f" Then
            undefs_Proc27 = 10 + Asc(Arg1) - Asc("a")
        Else
            If Arg1 >= "A" And Arg1 <= "F" Then
                undefs_Proc27 = 10 + Asc(Arg1) - Asc("A")
            End If
        End If
    End If
End Function

Function undefs_Proc28(Arg1 As String, Arg2 As Double, Arg3 As Integer) As Integer
    Dim Local8C As String
    Dim Local94 As Double
    Dim Local9C As Double
    Dim LocalA4 As Double
    Dim UnusedA8 As Long
    undefs_Proc28 = 0
    Local8C = undefs_Proc26(Arg1)
    If Local8C >= "0" And Local8C <= "9" Or Local8C = "." Then
        Local94 = 0#
        Do While Local8C >= "0" And Local8C <= "9"
            Local94 = Local94 * 10 + Val(Local8C)
            Local8C = undefs_Proc26(Arg1)
        Loop
        If Local8C = "." Then
            LocalA4 = 0.1
            Local8C = undefs_Proc26(Arg1)
            Do While Local8C >= "0" And Local8C <= "9"
                Local94 = Local94 + LocalA4 * Val(Local8C)
                LocalA4 = LocalA4 / 10
                Local8C = undefs_Proc26(Arg1)
            Loop
        End If
    Else
        If Local8C = "$" Then
            Local8C = undefs_Proc26(Arg1)
            Local94 = 0#
            Do While Local8C >= "0" And Local8C <= "9" Or Local8C >= "a" And Local8C <= "f" Or Local8C >= "A" And Local8C <= "F"
                Local94 = Local94 * 16 + undefs_Proc27(Local8C)
                Local8C = undefs_Proc26(Arg1)
            Loop
        Else
            If Local8C = "(" Then
                If undefs_Proc28(Arg1, Local94, 0) Then
                    If undefs_Proc26(Arg1) <> ")" Then
                        Arg1 = "Mismatched Parenthesis"
                        Exit Function
                    End If
                Else
                    Exit Function
                End If
                Local8C = undefs_Proc26(Arg1)
            Else
                If Local8C = "-" Then
                    If Not undefs_Proc28(Arg1, Local94, 1000) Then
                        Exit Function
                    End If
                    Local94 = -Local94
                    Local8C = undefs_Proc26(Arg1)
                Else
                    If Local8C = "+" Then
                        If Not undefs_Proc28(Arg1, Local94, 1000) Then
                            Exit Function
                        End If
                        Local8C = undefs_Proc26(Arg1)
                    Else
                        If Local8C = "@" Then
                            If Not undefs_Proc28(Arg1, Local94, 1000) Then
                                Exit Function
                            End If
                            If Local94 < 0 Then
                                Arg1 = "Can't take square root of negative number"
                                Exit Function
                            Else
                                Local94 = Sqr(Local94)
                            End If
                            Local8C = undefs_Proc26(Arg1)
                        Else
                            Arg1 = "No value recognized"
                        End If
                    End If
                End If
            End If
        End If
    End If
L26C:
    If Local8C = "" Then
        Arg2 = Local94
        undefs_Proc28 = -1
    Else
        If Local8C = ")" Then
            Arg1 = ")" & Arg1
            Arg2 = Local94
            undefs_Proc28 = -1
        Else
            If Local8C = "+" Then
                If Arg3 > 1 Then
                    Arg2 = Local94
                    Arg1 = Local8C & Arg1
                    undefs_Proc28 = -1
                Else
                    If undefs_Proc28(Arg1, Local9C, 2) Then
                        Local94 = Local94 + Local9C
                        Local8C = undefs_Proc26(Arg1)
                        GoTo L26C
                    End If
                End If
            Else
                If Local8C = "-" Then
                    If Arg3 > 1 Then
                        Arg2 = Local94
                        Arg1 = Local8C & Arg1
                        undefs_Proc28 = -1
                    Else
                        If undefs_Proc28(Arg1, Local9C, 2) Then
                            Local94 = Local94 - Local9C
                            Local8C = undefs_Proc26(Arg1)
                            GoTo L26C
                        End If
                    End If
                Else
                    If Local8C = "/" Then
                        If Arg3 > 2 Then
                            Arg2 = Local94
                            Arg1 = Local8C & Arg1
                            undefs_Proc28 = -1
                        Else
                            If undefs_Proc28(Arg1, Local9C, 3) Then
                                If Local9C = 0 Then
                                    Arg1 = "Division by zero isn't allowed"
                                Else
                                    Local94 = Local94 / Local9C
                                    Local8C = undefs_Proc26(Arg1)
                                    GoTo L26C
                                End If
                            End If
                        End If
                    Else
                        If Local8C = "%" Then
                            If Arg3 > 2 Then
                                Arg2 = Local94
                                Arg1 = Local8C & Arg1
                                undefs_Proc28 = -1
                            Else
                                If undefs_Proc28(Arg1, Local9C, 3) Then
                                    If Local9C = 0 Then
                                        Arg1 = "Modulo zero isn't allowed"
                                    Else
                                        Local94 = Local94 Mod Local9C
                                        Local8C = undefs_Proc26(Arg1)
                                        GoTo L26C
                                    End If
                                End If
                            End If
                        Else
                            If Local8C = "*" Then
                                If Arg3 > 3 Then
                                    Arg2 = Local94
                                    Arg1 = Local8C & Arg1
                                    undefs_Proc28 = -1
                                Else
                                    If undefs_Proc28(Arg1, Local9C, 4) Then
                                        Local94 = Local94 * Local9C
                                        Local8C = undefs_Proc26(Arg1)
                                        GoTo L26C
                                    End If
                                End If
                            Else
                                If Local8C = "^" Then
                                    If Arg3 > 4 Then
                                        Arg2 = Local94
                                        Arg1 = Local8C & Arg1
                                        undefs_Proc28 = -1
                                    Else
                                        If undefs_Proc28(Arg1, Local9C, 5) Then
                                            Local94 = Local94 ^ Local9C
                                            Local8C = undefs_Proc26(Arg1)
                                            GoTo L26C
                                        End If
                                    End If
                                Else
                                    If Local8C = "&" Then
                                        If Arg3 > 5 Then
                                            Arg2 = Local94
                                            Arg1 = Local8C & Arg1
                                            undefs_Proc28 = -1
                                        Else
                                            If undefs_Proc28(Arg1, Local9C, 6) Then
                                                Local94 = Int(Local94) And Int(Local9C)
                                                Local8C = undefs_Proc26(Arg1)
                                                GoTo L26C
                                            End If
                                        End If
                                    Else
                                        If Local8C = "|" Then
                                            If Arg3 > 5 Then
                                                Arg2 = Local94
                                                Arg1 = Local8C & Arg1
                                                undefs_Proc28 = -1
                                            Else
                                                If undefs_Proc28(Arg1, Local9C, 6) Then
                                                    Local94 = Int(Local94) Or Int(Local9C)
                                                    Local8C = undefs_Proc26(Arg1)
                                                    GoTo L26C
                                                End If
                                            End If
                                        Else
                                            Arg1 = "Unrecognized Operator"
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
End Function

Function undefs_Proc29(Arg1 As String, Arg2 As Double) As Integer
    Dim Local8C As String
    Local8C = Arg1
    undefs_Proc29 = undefs_Proc28(Arg1, Arg2, 0)
    If Not undefs_Proc29 Then
        Call MsgBox(Arg1, 0&, "Can't evaluate " & Chr(34&) & Local8C & Chr(34&))
    Else
        If Arg1 <> "" Then
            If undefs_Proc26(Arg1) = ")" Then
                Call MsgBox("Mismatched Parenthesis", 0&, "Can't evaluate " & Local8C)
            Else
                Call MsgBox(Arg1, 0&, "Can't evaluate " & Local8C)
            End If
        End If
    End If
End Function

Function undefs_Proc30(Arg1 As String, Arg2 As String, Arg3 As String) As Integer
    Dim Local8C As String
    If InStr(1&, Arg1, Arg2, 0&) > 0& Then
        undefs_Proc30 = -1
        Local8C = Mid(Arg1, InStr(1&, Arg1, Arg2, 0&) + Len(Arg2))
        If Left(Local8C, 1&) = Chr(34&) Then
            Local8C = Mid(Local8C, 2&)
            If InStr(1&, Local8C, Chr(34&), 0&) Then
                Arg3 = Trim(Left(Local8C, InStr(1&, Local8C, Chr(34&), 0&) - 1))
            Else
                Arg3 = Trim(Local8C)
            End If
        Else
            If InStr(1&, Local8C, " ", 0&) Then
                Arg3 = Trim(Left(Local8C, InStr(1&, Local8C, " ", 0&) - 1&))
            Else
                Arg3 = Trim(Local8C)
            End If
        End If
        If InStr(1&, Arg3, Chr(13&), 0&) Then
            Arg3 = Left(Arg3, InStr(1&, Arg3, Chr(13&), 0&) - 1)
        End If
    Else
        undefs_Proc30 = 0
    End If
End Function

Function undefs_Proc31(Arg1 As String) As String
    undefs_Proc31 = Chr(34&) & Arg1 & Chr(34&)
End Function

Function undefs_Proc32(Arg1 As String) As String
    Dim Local8A As Integer
    Dim Local8C As Integer
    Arg1 = Trim(Arg1)
    Local8A = InStr(1&, Arg1, " ", 0&)
    Local8C = InStr(1&, Arg1, Chr(9&), 0&)
    If Local8A = 0 Or Local8C <> 0 And Local8C < Local8A Then
        Local8A = Local8C
    End If
    If Local8A <> 0 Then
        undefs_Proc32 = Left(Arg1, Local8A - 1)
        Arg1 = Mid(Arg1, Local8A + 1)
    Else
        undefs_Proc32 = Arg1
        Arg1 = ""
    End If
End Function

Function undefs_Proc33(Arg1 As String) As String
    Dim Local8A As Integer
    Arg1 = Trim(Arg1)
    Local8A = InStr(1&, Arg1, ",", 0&)
    If Local8A <> 0 Then
        undefs_Proc33 = Left(Arg1, Local8A - 1)
        Arg1 = Mid(Arg1, Local8A + 1)
    Else
        undefs_Proc33 = Arg1
        Arg1 = ""
    End If
End Function

Function undefs_Proc34(Arg1 As String) As String
    Dim Local8A As Integer
    Local8A = InStr(1&, Arg1, Chr(13&), 0&)
    If Local8A <> 0 Then
        undefs_Proc34 = Left(Arg1, Local8A - 1)
        Arg1 = Mid(Arg1, Local8A + 2)
    Else
        undefs_Proc34 = Arg1
        Arg1 = ""
    End If
End Function

Sub undefs_Proc35(Arg1 As Object)
    Arg1.SelStart = 0
    Arg1.SelLength = Len(Arg1.Text)
End Sub

