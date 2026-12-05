Attribute VB_Name = "Browsers"
Option Explicit

Global gBrowsers_0 As Integer
Global Unused2 As Integer
Global gBrowsers_4 As String
Global gBrowsers_8 As String
Global gBrowsers_C As String
Global gBrowsers_10 As Integer
Global Unused12 As Integer
Global Unused14 As Long

Sub Browsers_Proc0()
    gBrowsers_4 = "Loading..." + Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&) + "*"
    gBrowsers_8 = Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&)
End Sub

Sub Browsers_Proc1(Arg1 As Control, Arg2 As String, Arg3 As Integer, Arg4 As Integer)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8C As String
    Dim Local90J As String
    If gBrowsers_10 Then
        Exit Sub
    Else
        If Left(Arg1.List(Arg3), 1&) = gBrowsers_4 Then
            Exit Sub
        End If
    End If
    If Arg4 Then
        Local8C = Arg1.FullPath(Arg3) + Arg1.PathSeparator
        Local88 = Len(Local8C)
        For Local86 = Arg1.ListCount - 1 To 0 Step -1
            If Left(Arg1.FullPath(Local86), Local88) = Local8C Then
                Arg1.RemoveItem Local86
            End If
        Next Local86
    Else
        Local90J = gBrowsers_4 + Arg1.FullPath(Arg3)
        For Local88 = 0 To Arg1.ListCount - 1
            If Arg1.List(Local88) = Local90J Then
                GoTo L170
            End If
        Next Local88
        GoTo L1CA
    End If
L170:
    Screen.MousePointer = 11
    gBrowsers_C = gBrowsers_4 & Arg1.FullPath(Arg3)
    gBrowsers_0 = Arg3
    Call Browsers_Proc3(Arg1, Arg2)
L1CA:
    Screen.MousePointer = 0
    gBrowsers_10 = 1
    Arg1.Expand(Arg3) = True
    gBrowsers_10 = 0
End Sub

Sub Browsers_Proc2(Arg1 As Control, Arg2 As String)
    Dim Local86 As Integer
    Dim Local8C As String
    Dim Local90 As String
    If gBrowsers_0 <> -1 And Trim(Arg2) <> "" Then
        Local8C = Arg2
        Local86 = InStr(1&, Local8C, "|", 0&)
        If Local86 <> 0 Then
            Local8C = Left(Local8C, Local86 - 1) + Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&) + Chr(9&) + Mid(Local8C, Local86 + 1)
        End If
        If gBrowsers_C <> "" Then
            For Local86 = 0 To Arg1.ListCount - 1
                If Arg1.List(Local86) = gBrowsers_C Then
                    Arg1.ListIndex = Local86
                    Arg1.List(Local86) = Local8C
                    gBrowsers_C = ""
                    GoTo L1C8
                End If
            Next Local86
        End If
        Arg1.ListIndex = gBrowsers_0
        Arg1.AddItem Local8C
L1C8:
        Local90 = Arg1.FullPath(gBrowsers_0) & Arg1.PathSeparator & Local8C
        For Local86 = 0 To Arg1.ListCount - 1
            If Arg1.FullPath(Local86) = Local90 Then
                Arg1.ListIndex = Local86
                GoTo L284
            End If
        Next Local86
        Call MsgBox("Lost new item", 0&)
L284:
        If Right(Arg2, 1&) = "C" Then
            Arg1.AddItem gBrowsers_4 & Arg1.FullPath(Arg1.ListIndex)
        End If
    Else
        gBrowsers_10 = gBrowsers_10 + 1
        Arg1.Expand(gBrowsers_0) = True
        Arg1.ListIndex = gBrowsers_0
        gBrowsers_10 = gBrowsers_10 - 1
    End If
End Sub

Sub Browsers_Proc3(Arg1 As Control, Arg2 As String)
    Do While Arg2 <> ""
        Call Browsers_Proc2(Arg1, (undefs_Proc33(Arg2)))
    Loop
End Sub

