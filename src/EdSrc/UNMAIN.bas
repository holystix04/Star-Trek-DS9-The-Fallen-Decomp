Attribute VB_Name = "UNMAIN"
Option Explicit

Global gUNMAIN_0 As UnrealEdApp
Global gUNMAIN_4 As String
Global Unused8 As Long
Global UnusedC As Integer
Global gUNMAIN_E As Integer
Global gUNMAIN_10 As Integer
Global gUNMAIN_12 As Integer
Global gUNMAIN_14 As Integer
Global Unused16 As Integer
Global gUNMAIN_18 As Integer
Global Unused1A As Integer
Global gUNMAIN_1C As Integer
Global Unused1E As Integer
Global gUNMAIN_20 As String
Global gUNMAIN_24 As String
Global gUNMAIN_28 As Integer
Global Unused2A As Integer
Global gUNMAIN_2C As String
Global gUNMAIN_30 As Integer
Global Unused32 As Integer
Global gUNMAIN_34(100) As Variant
Global gUNMAIN_4C As Integer
Global gUNMAIN_4E As Integer
Global gUNMAIN_50 As String
Global gUNMAIN_54 As Control
Global gUNMAIN_58 As Integer
Global gUNMAIN_5A As Integer
Global gUNMAIN_5C As Integer
Global gUNMAIN_5E As Integer
Global Unused60 As Long

Sub UNMAIN_Proc0()
    App.OleRequestPendingMsgText = "The Unreal Server is busy working on your request.  Click OK to continue."
    App.OleRequestPendingMsgTitle = "Server at work"
    App.OleServerBusyMsgText = "The Unreal Server is busy working on a task.  Click OK to continue."
    App.OleServerBusyMsgTitle = "Server at work"
    App.OleServerBusyRaiseError = 0
    App.OleRequestPendingTimeout = 4000&
    App.OleServerBusyTimeout = 4000&
End Sub

Sub UNMAIN_Proc1(ByVal Arg1 As String, Arg2 As Form)
    Dim Local8CJ As String
    Dim Local90P As String
    gUNMAIN_0.Tools.GetNames Arg1, Local8CJ, Local90P
    frmPopups.ToolbarDo.Caption = Local90P
    frmPopups.ToolbarProperties.Caption = Local8CJ
    frmPopups.ToolbarProperties.Visible = Local8CJ <> ""
    gUNMAIN_50 = Arg1
    gUNMAIN_5C = 0
    Arg2.PopupMenu frmPopups.Toolbar
    If gUNMAIN_5C = 1 Then
        frmMain.PopupMenu frmMain.SelectDialog
    End If
End Sub

Sub UNMAIN_Proc2(Arg1 As Integer)
    frmDialogs.ToolHelp.HelpContext = Arg1
    frmDialogs.ToolHelp.ShowHelp
End Sub

Sub UNMAIN_Proc3(Arg1 As Form)
    Set gUNMAIN_34(gUNMAIN_28) = Arg1
    gUNMAIN_28 = gUNMAIN_28 + 1
End Sub

Sub UNMAIN_Proc4(Arg1 As Variant)
    Dim Local86 As Integer
    Dim Local88 As Integer
    Dim Local8A As Integer
    Dim Local90 As Form
    For Local86 = 0 To gUNMAIN_28 - 1
        If gUNMAIN_34(Local86).Caption = Arg1.Caption Then
            Set gUNMAIN_34(Local86) = Nothing
            Local8A = 1
        Else
            Set Local90 = gUNMAIN_34(Local86)
            Set gUNMAIN_34(Local86) = Nothing
            Set gUNMAIN_34(Local88) = Local90
            Local88 = Local88 + 1
        End If
    Next Local86
    gUNMAIN_28 = Local88
    If Local8A = 0 Then
        Call MsgBox("RemoveMiscForm: Form not found", 0&)
    End If
End Sub

Sub UNMAIN_Proc5()
    Dim Local86 As Integer
    For Local86 = gUNMAIN_28 - 1 To 0 Step -1
        Debug.Print gUNMAIN_34(Local86).Tag & ""
        Unload gUNMAIN_34(Local86)
    Next Local86
    If gUNMAIN_28 <> 0 Then
        Call MsgBox("UnloadMiscForms: Failed RemoveMiscForm", 0&)
    End If
End Sub

Sub UNMAIN_Proc6()
    Dim Local86 As Integer
    For Local86 = 0 To gUNMAIN_28 - 1
        gUNMAIN_34(Local86).PreSave
    Next Local86
End Sub

Sub UNMAIN_Proc7()
    Dim Local86 As Integer
    For Local86 = 0 To gUNMAIN_28 - 1
        gUNMAIN_34(Local86).PostLoad
    Next Local86
End Sub

Sub UNMAIN_Proc8(Arg1 As Control)
    Dim Local88 As String
    If Arg1.filename <> "" Then
        Local88 = Arg1.filename
        Do While Local88 <> "" And Right(Local88, 1&) <> "\"
            Local88 = Left(Local88, Len(Local88) - 1&)
        Loop
        Arg1.InitDir = Local88
    End If
    Call ChDir(gUNMAIN_0.BaseDir)
End Sub

