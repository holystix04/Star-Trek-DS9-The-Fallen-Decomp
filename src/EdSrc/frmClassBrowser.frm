VERSION 5.00
Object = "{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}#1.0#0"; "MSOUTL32.OCX"
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmClassBrowser 
   Caption         =   "Class Browser"
   BorderStyle     =   0
   Icon            =   "frmClassBrowser.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   HelpContextID   =   329
   ClientHeight    =   6450
   ClientLeft      =   4770
   ClientTop       =   2130
   ClientWidth     =   2475
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CheckBox ActorsOnly 
      Caption         =   "Only show Actor classes"
      Height          =   255
      Left            =   180
      Top             =   60
      Width           =   2295
      TabIndex        =   8
      Value           =   1
   End
   Begin VB.PictureBox ClassHolder 
      BackColor       =   &H00C0C0C0&
      Height          =   5010
      Left            =   0
      Top             =   360
      Width           =   2430
      TabIndex        =   0
      Begin MSOutl.Outline Classes 
         Height          =   3135
         Left            =   0
         Top             =   0
         Width           =   2415
         TabIndex        =   1
         _Version        =   65536
         _ExtentX        =   4260
         _ExtentY        =   5530
         _StockProps     =   77
         ForeColor       =   -2147483640
         BackColor       =   12632256
         BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   0
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         BorderStyle     =   0
         Style           =   2
         PicturePlus     =   "frmClassBrowser.frx":030A
         PictureMinus    =   "frmClassBrowser.frx":0404
      End
   End
   Begin Threed.SSPanel ClassPanel 
      Height          =   1155
      Left            =   0
      Top             =   5400
      Width           =   2475
      TabIndex        =   2
      _Version        =   65536
      _ExtentX        =   4366
      _ExtentY        =   2037
      _StockProps     =   15
      ForeColor       =   -2147483630
      BackColor       =   -2147483633
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Begin VB.CommandButton Delete 
         Caption         =   "Delete"
         Height          =   255
         Left            =   1500
         Top             =   780
         Width           =   900
         TabIndex        =   10
      End
      Begin VB.CommandButton SaveClass 
         Caption         =   "&Save"
         Height          =   255
         Left            =   780
         Top             =   780
         Width           =   735
         TabIndex        =   3
         Tag             =   "Save actor classes"
      End
      Begin VB.CommandButton LoadClass 
         Caption         =   "&Load"
         Height          =   255
         Left            =   0
         Top             =   780
         Width           =   795
         TabIndex        =   4
         Tag             =   "Load actor classes"
      End
      Begin VB.CommandButton ExportAll 
         Caption         =   "Export All"
         Height          =   255
         Left            =   1500
         Top             =   540
         Width           =   900
         TabIndex        =   12
         Tag             =   "Save actor classes"
      End
      Begin VB.CommandButton Export 
         Caption         =   "Export"
         Height          =   255
         Left            =   780
         Top             =   540
         Width           =   720
         TabIndex        =   9
         Tag             =   "Save actor classes"
      End
      Begin VB.CommandButton NewClass 
         Caption         =   "&New..."
         Height          =   255
         Left            =   0
         Top             =   540
         Width           =   795
         TabIndex        =   5
         Tag             =   "Creates a new actor class"
      End
      Begin VB.CommandButton EditDefActor 
         Caption         =   "&Defaults"
         Height          =   255
         Left            =   1200
         Top             =   300
         Width           =   1200
         TabIndex        =   6
         Tag             =   "Edit this class's default actor"
      End
      Begin VB.CommandButton EditScript 
         Caption         =   "&Edit Code"
         Height          =   255
         Left            =   0
         Top             =   300
         Width           =   1215
         TabIndex        =   7
         Tag             =   "Edit this class's script"
      End
      Begin VB.Label ClassDescr 
         Caption         =   "This class is scripted"
         Height          =   255
         Left            =   60
         Top             =   60
         Width           =   2355
         TabIndex        =   11
         Alignment       =   2
      End
   End
End
Attribute VB_Name = "frmClassBrowser"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As String

Private Sub ActorsOnly_Click()
    frmClassBrowser_Proc21
    Classes.Expand(0) = True
End Sub

Private Sub Export_Click()
    Dim Unused88 As Long
    If MsgBox("This option will export all modified classes to text .uc files which can later be rebuilt. Do you want to do this?", 4&, "Export classes to *.uc files") = 6& Then
        Call UNMAIN_Proc6
        gUNMAIN_0.ServerExec "CLASS SPEW"
    End If
End Sub

Private Sub ExportAll_Click()
    Dim Unused88 As Long
    If MsgBox("This option will export all classes to text .uc files which can later be rebuilt. Do you want to do this?", 4&, "Export classes to *.uc files") = 6& Then
        Call UNMAIN_Proc6
        gUNMAIN_0.ServerExec "CLASS SPEW ALL"
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "ClassBrowser", 1
    ClassPanel.Top = Height - ClassPanel.Height
    ClassHolder.Height = Height - ClassPanel.Height - ClassHolder.Top
    Classes.Height = ClassHolder.Height
    frmClassBrowser_Proc21
    Classes.Expand(0) = True
End Sub

Public Sub BrowserShow()
    Show
End Sub

Public Sub BrowserRefresh()
    ' (empty)
End Sub

Public Sub BrowserHide()
    ' (empty)
End Sub

Public Function GetCurrent() As String
    Dim Local8C As String
    Local8C = Classes.List(Classes.ListIndex)
    If InStr(1&, Local8C, Chr(9&), 0&) Then
        Local8C = Left(Local8C, InStr(1&, Local8C, Chr(9&), 0&) - 1)
    End If
    If Left(Local8C, 1&) = "*" Then
        Local8C = Mid(Local8C, 2&)
    End If
    GetCurrent = Trim(Local8C)
End Function

Public Function GetCurrentPackage() As String
    Dim Local8C As String
    Local8C = GetCurrent
    GetCurrentPackage = gUNMAIN_0.ServerGetProp("Class", "Package Class=" & Local8C)
End Function

Public Sub EditDefActor_Click()
    gUNMAIN_0.ServerExec "HOOK CLASSPROPERTIES CLASS=" & GetCurrent
End Sub

Public Sub LaunchScriptEd(ClassName As String, NewText As String, Cursor As Long, ErrorLine As Long, ErrorText As String)
    Dim Local88M As frmScriptEd
    Dim Local8C As String
    Dim Local90J As String
    Dim Local92 As Boolean
    Dim Local98D As String
    Dim Local9C As Long
    Dim LocalA0 As Long
    Local8C = gUNMAIN_0.ServerGetProp("CLASS", "PACKAGE CLASS=" & ClassName)
    Local90J = Local8C & "." & ClassName
    If gUNMAIN_0.ServerGetProp("SCRIPTPOS", ClassName) <> "" Then
        For Local9C = 0& To gUNMAIN_28 - 1
            If gUNMAIN_34(Local9C).Caption = Local90J Then
                Set Local88M = gUNMAIN_34(Local9C)
                GoTo L15C
            End If
        Next Local9C
        Set Local88M = New frmScriptEd
        Call UNMAIN_Proc3(Local88M)
        Local88M.Caption = Local90J
        If NewText <> "" Then
            gUNMAIN_0.ServerSetProp "SCRIPT", ClassName, NewText
            gUNMAIN_0.ServerSetProp "SCRIPTPOS", ClassName, (Str(Cursor))
        End If
        Local88M.LoadAll
        Local88M.ResetUndo
L15C:
        Local92 = -1
        Local88M.EditBox.Locked = Not Local92
        If ErrorLine <> 0& Then
            Local9C = 1&
            LocalA0 = 1&
            Local98D = Local88M.EditBox.Text
            Do While Local9C < ErrorLine
                LocalA0 = 1 + InStr(LocalA0, Local98D, Chr(10&), 0&)
                If LocalA0 = 1& Then
                    ErrorLine = 0&
                    GoTo L2A3
                End If
                Local9C = Local9C + 1&
            Loop
            Local9C = InStr(LocalA0 + 1&, Local98D, Chr(13&), 0&)
            If Local9C <> 0& Then
                Local9C = Local9C - LocalA0
            End If
            Local88M.ErrorBox.Text = ErrorText
            Call Beep
        Else
            Local88M.ErrorBox.Text = ""
        End If
L2A3:
        Local88M.Show
        Local88M.SetFocus
        Local88M.DoResize
        If ErrorLine <> 0& Then
            Local88M.GotoText LocalA0 - 1&, Local9C
        End If
    End If
End Sub

Private Sub Classes_DblClick()
    EditScript_Click
End Sub

Public Sub Delete_Click()
    Dim Local88K As String
    Dim Local8C As String
    Local8C = GetCurrent
    gUNMAIN_0.ServerExec "SETCURRENTCLASS Class=Light"
    Local88K = gUNMAIN_0.ServerGetProp("Obj", "Delete Class=Class Object=" & Local8C)
    If Local88K = "" Then
        frmClassBrowser_Proc21
    Else
        Call MsgBox(Local88K, 0&, "Can't delete class")
    End If
End Sub

Private Sub Classes_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = 2 Then
        frmPopups2.ClassEditScript.Caption = "&Edit " & GetCurrent & " Script"
        If ClassIsEditable Then
            frmPopups2.cbDelete.Visible = -1
        Else
            frmPopups2.cbDelete.Visible = 0
        End If
        frmPopups2.ClassEditActor.Caption = "Default " & GetCurrent & " &Properties..."
        frmPopups2.ClassCreateNew.Caption = "Create new class below " & GetCurrent
        PopupMenu frmPopups2.ClassBrowser
    End If
End Sub

Private Sub frmClassBrowser_Proc14()
    If Height <> 6765 Then
        Height = 6765
    Else
        Height = 7935
    End If
End Sub

Public Sub EditScript_Click()
    If GetCurrent <> "" Then
        LaunchScriptEd (GetCurrent), "", 0&, 0&, ""
    End If
End Sub

Private Sub Classes_Click()
    Dim Local88 As String
    Local88 = GetCurrent
    If Local88 <> "" Then
        gUNMAIN_0.CurrentClass = Local88
        gUNMAIN_0.ServerExec "SETCURRENTCLASS CLASS=" & gUNMAIN_0.CurrentClass
    End If
    SetActorCaption
End Sub

Private Sub Classes_Expand(ListIndex As Integer)
    Dim Local88 As String
    Dim Local8C As String
    Local88 = Classes.List(ListIndex)
    Local8C = undefs_Proc32(Local88)
    If Left(Local8C, 1&) = "*" Then
        Local8C = Mid(Local8C, 2&)
    End If
    Call Browsers_Proc1(Classes, (gUNMAIN_0.ServerGetProp("Class", "Query PARENT=" & Local8C)), ListIndex, 0)
End Sub

Public Sub LoadClass_Click()
    Dim Local88L As String
    Dim Local8C As String
    Dim Local90 As String
    Dim Local94J As String
    Dim Local98F As String
    Dim Local9A As Integer
    On Error GoTo L30D
    gUNMAIN_0.ServerDisable
    frmDialogs.ClassLoad.filename = ""
    frmDialogs.ClassSave.InitDir = gUNMAIN_0.BaseDir
    frmDialogs.ClassLoad.ShowOpen
    Call UNMAIN_Proc8(frmDialogs.ClassLoad)
    If frmDialogs.ClassLoad.filename <> "" Then
        gUNMAIN_0.BeginSlowTask "Loading and compiling classes"
        Screen.MousePointer = 11
        Local88L = Trim(frmDialogs.ClassLoad.filename)
        Do While Local88L <> ""
            Local8C = undefs_Proc11(Local88L)
            Local94J = ""
            Local9A = InStr(1&, Local8C, "\Classes", 0&)
            If Local9A > 0 Then
                Local90 = Left(Local8C, Local9A - 1)
                Do While InStr(1&, Local90, "\", 0&) > 0&
                    Local90 = Mid(Local90, InStr(1&, Local90, "\", 0&) + 1&)
                Loop
                If Local90 <> "" Then
                    Local94J = " PACKAGE=" & Local90
                End If
                Local98F = Mid(Local8C, Local9A + 9)
                If InStr(1&, Local98F, ".", 0&) > 0& Then
                    Local98F = Left(Local98F, InStr(1&, Local98F, ".", 0&) - 1&)
                End If
                If Local98F <> "" Then
                    Local98F = " NAME=" & Local98F
                End If
            End If
            gUNMAIN_0.ServerExec "CLASS LOAD FILE=" & undefs_Proc31(Local8C) & Local94J & Local98F
        Loop
        frmMain.ScriptMakeChanged_Click
        frmClassBrowser_Proc21
        Classes.Expand(0) = True
        Call UNMAIN_Proc7
        Screen.MousePointer = 0
        gUNMAIN_0.EndSlowTask
    End If
L30D:
    gUNMAIN_0.ServerEnable
End Sub

Public Sub MakeSubclass(ParentClass As String, Browser As Boolean)
    Dim Local88 As String
    frmNewClass.ParentClassName.Caption = ParentClass
    frmNewClass.NewClassName.Text = "My" & ParentClass
    frmNewClass.NewPackageName.Text = "MyLevel"
    gUNMAIN_0.ServerDisable
    frmNewClass.Show 1
    gUNMAIN_0.ServerEnable
    If gUNMAIN_12 = 1 Then
        If Val(gUNMAIN_0.ServerGetProp("CLASS", "EXISTS NAME=" & undefs_Proc31(gUNMAIN_20))) = 1 Then
            If MsgBox("An actor class named " & gUNMAIN_20 & " already exists.  Do you want to replace it?  Replacing an " & "existing class causes all of its child classes to be copied " & "over to the new class.", 4&, "Class already exists") = 7& Then
                gUNMAIN_12 = 0
                Exit Sub
            End If
        End If
        gUNMAIN_0.ServerExec "CLASS NEW NAME=" & gUNMAIN_20 & " PACKAGE=" & gUNMAIN_24 & " PARENT=" & ParentClass
        If Browser Then
            Call Browsers_Proc1(Classes, (gUNMAIN_0.ServerGetProp("Class", "Query Parent=" & GetCurrent)), (frmClassBrowser.Classes.ListIndex), -1)
        End If
        gUNMAIN_0.CurrentClass = gUNMAIN_20
        gUNMAIN_0.ServerExec "SETCURRENTCLASS CLASS=" & gUNMAIN_0.CurrentClass
        SetCurrent
        Local88 = "//=============================================================================" & Chr(13&) & Chr(10&) & "// " & gUNMAIN_20 & "." & Chr(13&) & Chr(10&) & "//=============================================================================" & Chr(13&) & Chr(10&) & "class " & gUNMAIN_20 & " expands " & ParentClass & ";" & Chr(13&) & Chr(10&) & Chr(13&) & Chr(10&)
        LaunchScriptEd gUNMAIN_20, Local88, (Len(Local88)), 0&, ""
    End If
End Sub

Public Sub NewClass_Click()
    If Classes.ListIndex >= 0 Then
        MakeSubclass (GetCurrent), -1
    End If
End Sub

Private Sub frmClassBrowser_Proc21()
    Dim Unused88 As Long
    Dim Local8C As String
    Call Browsers_Proc0
    If ActorsOnly.Value = 1 Then
        Local8C = "Actor"
    Else
        Local8C = "Object"
    End If
    gBrowsers_0 = -1
    Classes.Clear
    Classes.AddItem "*" & Local8C
    Classes.ListIndex = 0
    gBrowsers_0 = Classes.ListIndex
    Call Browsers_Proc3(Classes, (gUNMAIN_0.ServerGetProp("Class", "Query Parent=" & Local8C)))
    SetCurrent
End Sub

Public Sub SetCurrent()
    Dim Local86 As Integer
    Dim Local88 As Integer
    Local86 = Len(gUNMAIN_0.CurrentClass)
    For Local88 = 0 To Classes.ListCount - 1
        If Mid(Classes.List(Local88), 1&, Local86) = gUNMAIN_0.CurrentClass Then
            Classes.ListIndex = Local88
        Else
            If Mid(Classes.List(Local88), 2&, Local86) = gUNMAIN_0.CurrentClass Then
                Classes.ListIndex = Local88
            End If
        End If
    Next Local88
    SetActorCaption
End Sub

Public Function ClassIsEditable() As Boolean
    If Classes.ListIndex < 0 Then
        ClassIsEditable = 0
    Else
        If Left(Classes.List(Classes.ListIndex), 1&) <> "*" Then
            ClassIsEditable = -1
        Else
            ClassIsEditable = -1
        End If
    End If
End Function

Public Sub SetActorCaption()
    Dim Local88 As String
    Local88 = gUNMAIN_0.ServerGetProp("CLASS", "PACKAGE CLASS=" & GetCurrent) & "." & GetCurrent
    If ClassIsEditable Then
        EditScript.Enabled = -1
        ClassDescr.Caption = Local88 & " (scripted)"
    Else
        EditScript.Enabled = 0
        ClassDescr.Caption = Local88 & " (built-in)"
    End If
End Sub

Public Sub SaveClass_Click()
    Dim Local88 As String
    Dim Local8C As String
    Local88 = GetCurrent
    If Local88 <> "" Then
        frmSaveClass.Caption = "Save class package to *.u file"
        frmSaveClass.ClassName.Caption = Local88
        gUNMAIN_0.ServerDisable
        frmSaveClass.Show 1
        gUNMAIN_0.ServerEnable
        If gUNMAIN_E Then
            Exit Sub
        End If
        Call UNMAIN_Proc6
        gUNMAIN_0.ServerExec "OBJ SAVEPACKAGE" & " PACKAGE=" & gUNMAIN_20 & " FILE=" & undefs_Proc31(gUNMAIN_20 & ".u")
    End If
End Sub

Public Sub ProcessResults()
    Dim Local88K As String
    Dim Local8C As String
    Dim Local90 As Long
    Dim Local94 As Long
    Dim Local98B As String
    Local88K = gUNMAIN_0.ServerGetProp("Text", "Results")
    If Left(Local88K, 9&) = "Error in " And InStr(1&, Local88K, ":", 0&) > 0& Then
        Local98B = Mid(Local88K, InStr(1&, Local88K, ":", 0&) + 1&)
        If InStr(1&, Local98B, Chr(13&), 0&) Then
            Local98B = Left(Local98B, InStr(1&, Local98B, Chr(13&), 0&) - 1)
        End If
        Local88K = Mid(Local88K, 10&)
        Local90 = InStr(1&, Local88K, ", Line ", 0&)
        If Local90 <> 0& Then
            Local94 = Val(Mid(Local88K, Local90 + 7&))
            Local88K = Left(Local88K, Local90 - 1&)
            LaunchScriptEd Local88K, "", 0&, Local94, Local98B
        End If
    Else
        gUNMAIN_0.StatusText Local88K
        If Not frmMain.ScriptForm Is Nothing Then
            frmMain.ScriptForm.ErrorBox.Text = ""
            frmMain.ScriptForm.LoadAll
        End If
    End If
End Sub

