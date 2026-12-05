VERSION 5.00
Object = "{3B7C8863-D78F-101B-B9B5-04021C009402}#1.1#0"; "RICHTX32.OCX"
Begin VB.Form frmScriptEd 
   Caption         =   "Class Script Editor"
   Icon            =   "frmScriptEd.frx":0000
   LinkTopic       =   "Form1"
   MDIChild        =   -1  'True
   ClientHeight    =   6300
   ClientLeft      =   3570
   ClientTop       =   6435
   ClientWidth     =   7935
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CheckBox ErrorClose 
      Caption         =   "Error:"
      Height          =   255
      Left            =   120
      Top             =   20
      Width           =   735
      Visible         =   0   'False
      TabIndex        =   2
      TabStop         =   0   'False
   End
   Begin VB.TextBox ErrorBox 
      BackColor       =   &H000000FF&
      ForeColor       =   &H00000000&
      Height          =   285
      Left            =   840
      Top             =   0
      Width           =   7095
      Visible         =   0   'False
      Text            =   "Error"
      TabIndex        =   1
      TabStop         =   0   'False
      Locked          =   -1  'True
      BeginProperty Font 
         Name            =   "Courier New"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin RichTextLib.RichTextBox EditBox 
      Height          =   5775
      Left            =   0
      Top             =   240
      Width           =   7935
      TabIndex        =   0
      _ExtentX        =   13996
      _ExtentY        =   10186
      _Version        =   327681
      BackColor       =   4194304
      BorderStyle     =   1
      Enabled         =   -1  'True
      HideSelection   =   -1  'True
      MultiLine       =   -1  'True
      ReadOnly        =   0   'False
      ScrollBars      =   2
      MousePointer    =   0
      DisableNoScroll =   0   'False
      MaxLength       =   0
      BulletIndent    =   0
      Appearance      =   1
      RightMargin     =   26085.17
      AutoVerbMenu    =   -1  'True
      OLEDragMode     =   1
      OLEDropMode     =   2
      TextRTF         =   $"frmScriptEd.frx":030A
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Courier New"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
End
Attribute VB_Name = "frmScriptEd"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer
Dim Unused36 As Integer
Dim m38 As Long
Dim m3C As Long
Dim m40 As Long
Dim m44 As Integer
Dim m46 As Integer
Dim m48 As Integer
Dim Unused4A As Integer
Dim m4C(20) As String
Dim m64(20) As Long
Dim m7C(20) As Long
Dim m94(20) As Long

Public Sub SetTop(DestTop As Long)
    Dim Local88 As Long
    Local88 = SendMessageA(EditBox.hwnd, 206&, 0&, 0&)
    Do While Local88 > DestTop
        Call SendMessageA(EditBox.hwnd, 181&, 0&, 0&)
        Local88 = Local88 - 1&
    Loop
    Do While Local88 < DestTop
        Call SendMessageA(EditBox.hwnd, 181&, 1&, 0&)
        Local88 = Local88 + 1&
    Loop
End Sub

Public Sub LoadAll()
    Call undefs_Proc24((EditBox.hwnd))
    If Visible Then
        EditBox.SetFocus
    End If
    EditBox.TextRTF = gUNMAIN_0.ServerGetProp("RTF", (Caption))
    EditBox.SelStart = gUNMAIN_0.ServerGetProp("SCRIPTPOS", (Caption))
    Call SendMessageA(EditBox.hwnd, 183&, 0&, 0&)
    SetTop (gUNMAIN_0.ServerGetProp("SCRIPTTOP", (Caption)))
    Call undefs_Proc23((EditBox.hwnd))
    EditBox.Refresh
    DoResize
End Sub

Public Sub PreSave()
    frmScriptEd_Proc11
    gUNMAIN_0.ServerSetProp "SCRIPT", (Caption), (EditBox.Text)
    gUNMAIN_0.ServerSetProp "SCRIPTPOS", (Caption), (Str(EditBox.SelStart))
    gUNMAIN_0.ServerSetProp "SCRIPTTOP", (Caption), (Str(SendMessageA(EditBox.hwnd, 206&, 0&, 0&)))
End Sub

Public Sub GotoText(Start As Long, Length As Long)
    Show
    EditBox.SetFocus
    EditBox.SelStart = Start
    EditBox.SelLength = Length
    Call SendMessageA(EditBox.hwnd, 183&, 0&, 0&)
End Sub

Private Sub frmScriptEd_Proc4(Arg1 As Boolean, Arg2 As Boolean)
    frmMain.EditFind.Visible = Arg1
    frmMain.EditFindNext.Visible = Arg1
    frmMain.EditDivider2.Visible = Arg1
End Sub

Private Sub EditBox_Change()
    m46 = -1
End Sub

Private Sub ErrorClose_Click()
    If Not m48 Then
        ErrorBox.Text = ""
        DoResize
    End If
End Sub

Private Sub Form_Activate()
    Set frmMain.ScriptForm = Me
    frmMain.hwndScript = hwnd
    frmScriptEd_Proc4 -1, Not EditBox.Locked
End Sub

Private Sub Form_Deactivate()
    If frmMain.hwndScript = Me.hwnd Then
        Set frmMain.ScriptForm = Nothing
        frmMain.hwndScript = 0&
        frmScriptEd_Proc4 0, 0
    End If
End Sub

Public Sub ScriptEditDefaults_Click()
    gUNMAIN_0.ServerExec "HOOK CLASSPROPERTIES CLASS=" & Caption
End Sub

Private Sub frmScriptEd_Proc10(Arg1 As Long)
    m64(Arg1) = EditBox.SelStart
    m94(Arg1) = EditBox.SelLength
    m7C(Arg1) = SendMessageA(EditBox.hwnd, 206&, 0&, 0&)
    m4C(Arg1) = EditBox.TextRTF
End Sub

Private Sub frmScriptEd_Proc11()
    m3C = (m40 + 1&) Mod 20&
    frmScriptEd_Proc10 (m3C)
    If m3C = m38 Then
        m38 = (m38 + 1&) Mod 20&
    End If
    m40 = m3C
    m46 = 0
End Sub

Private Sub frmScriptEd_Proc12(Arg1 As Long, Arg2 As Long)
    Dim Local88 As Long
    Local88 = (Arg1 + Arg2 + 20&) Mod 20&
    Call undefs_Proc24((EditBox.hwnd))
    EditBox.TextRTF = m4C(Arg1)
    EditBox.SetFocus
    EditBox.SelStart = m64(Local88)
    EditBox.SelLength = m94(Local88)
    Call SendMessageA(EditBox.hwnd, 183&, 0&, 0&)
    SetTop (m7C(Arg1))
    Call undefs_Proc23((EditBox.hwnd))
    EditBox.Refresh
End Sub

Public Sub EditUndo_Click()
    If m40 <> m38 And Not EditBox.Locked Then
        If m46 Then
            frmScriptEd_Proc11
        End If
        m40 = (m40 + 20& - 1&) Mod 20&
        frmScriptEd_Proc12 m40, 0&
    End If
    m46 = 0
End Sub

Public Sub EditRedo_Click()
    If m40 <> m3C And Not EditBox.Locked And Not m46 Then
        m40 = (m40 + 1&) Mod 20&
        frmScriptEd_Proc12 m40, 0&
    End If
    m46 = 0
End Sub

Private Sub Editbox_KeyPress(KeyAscii As Integer)
    Dim Local88K As String
    Dim Local8C As String
    Dim Local8E As Integer
    Dim LocalA0C As Variant
    Dim UnusedA4 As Long
    LocalA0C = EditBox.Text
    If KeyAscii = 9 And EditBox.SelLength > 0& Then
        frmScriptEd_Proc11
        Call undefs_Proc24((EditBox.hwnd))
        KeyAscii = 0
        LocalA0C = EditBox.SelStart
        If m34 Then
            Local8C = EditBox.SelText
            If Left(Local8C, 1&) = Chr(9&) Then
                Local8C = Mid(Local8C, 2&)
            End If
            For Local8E = 1 To Len(Local8C)
                If Mid(Local8C, Local8E, 2) = Chr(10&) + Chr(9&) Then
                    Local8C = Left(Local8C, Local8E) + Mid(Local8C, Local8E + 2)
                End If
            Next Local8E
        Else
            Local8C = Chr(9&) + EditBox.SelText
            For Local8E = 1 To Len(Local8C)
                If Mid(Local8C, Local8E, 1) = Chr(10&) Then
                    Local8C = Left(Local8C, Local8E) + Chr(9&) + Mid(Local8C, Local8E + 1)
                    Local8E = Local8E + 1
                End If
            Next Local8E
        End If
        EditBox.SelText = Local8C
        EditBox.SelStart = LocalA0C
        EditBox.SelLength = Len(Local8C)
        Call undefs_Proc23((EditBox.hwnd))
        EditBox.Refresh
    End If
End Sub

Private Sub Editbox_KeyDown(KeyCode As Integer, Shift As Integer)
    Dim Local88K As String
    Dim Local8C As Long
    Dim Local90 As Long
    Dim Local94F As String
    If KeyCode = 13 And Not EditBox.Locked Then
        Local90 = EditBox.SelStart
        Local88K = Left(EditBox.Text, Local90)
        Local8C = Len(Local88K) + 2&
        Do While Local8C > 1&
            If Mid(Local88K, Local8C - 1&, 1) = Chr(10&) Then
                Local94F = ""
                Do While Mid(Local88K, Local8C, 1) = Chr(9&) Or Mid(Local88K, Local8C, 1) = " "
                    Local94F = Local94F + Mid(Local88K, Local8C, 1)
                    Local8C = Local8C + 1&
                Loop
                Exit Do
            End If
            Local8C = Local8C - 1&
        Loop
        frmScriptEd_Proc11
        EditBox.SelText = Chr(13&) & Chr(10&) & Local94F
        EditBox.SelLength = 0&
        KeyCode = 0
    Else
        If m46 And (KeyCode = 38 Or KeyCode = 40 Or KeyCode = 40 Or KeyCode = 33 Or KeyCode = 34 Or KeyCode = 36 Or KeyCode = 35) Then
            frmScriptEd_Proc11
        Else
            If KeyCode = 46 Then
                frmScriptEd_Proc11
            Else
                If KeyCode = 86 And (Shift And 2&) Then
                    EditPaste_Click
                    KeyCode = 0
                Else
                    If KeyCode = 90 And (Shift And 2&) Then
                        EditUndo_Click
                        KeyCode = 0
                    End If
                End If
            End If
        End If
    End If
    If (Shift And 1&) <> 0& Then
        m34 = -1
    Else
        m34 = 0
    End If
End Sub

Private Sub Editbox_KeyUp(KeyCode As Integer, Shift As Integer)
    m34 = 0
End Sub

Public Sub EditCopy_Click()
    Clipboard.Clear
    Clipboard.SetText EditBox.SelText
End Sub

Public Sub EditCut_Click()
    frmScriptEd_Proc11
    Clipboard.Clear
    Clipboard.SetText EditBox.SelText
    EditBox.SelText = ""
End Sub

Public Sub EditPaste_Click()
    frmScriptEd_Proc11
    EditBox.SelText = Clipboard.GetText
End Sub

Public Sub EditFind_Click()
    frmScriptFind.ScriptName.Caption = Caption
    frmScriptFind.LineNum.Text = Str(1& + EditBox.GetLineFromChar(1& + EditBox.SelStart))
    frmScriptFind.DoReplace.Enabled = Not EditBox.Locked
    frmScriptFind.DoReplaceAll.Enabled = Not EditBox.Locked
    frmScriptFind.Show 1
    EditFindNext_Click
End Sub

Public Sub EditFindNext_Click()
    Dim Local88L As String
    Dim Local8C As String
    Dim Local90J As String
    Dim Local94 As Long
    Dim Local98 As Long
    Dim Local9C As Long
    Dim LocalA0 As Long
    Dim LocalA4 As Long
    Dim LocalA8 As Long
    Dim LocalAC As Long
    If gUNMAIN_14 = 4 Then
        Local98 = CLng(frmScriptFind.LineNum.Text) - 1&
        Local94 = Len(EditBox.Text)
        LocalA0 = Local94
        Local9C = 0&
        Do While LocalA0 > 0&
            If Local9C < 1& Then
                Local9C = 1&
            End If
            If Local9C >= Local94 Then
                Local9C = Local94
            End If
            LocalA4 = EditBox.GetLineFromChar(Local9C)
            If LocalA4 < Local98 Then
                Local9C = Local9C + LocalA0
            Else
                If LocalA4 > Local98 Then
                    Local9C = Local9C - LocalA0
                Else
                    GoTo L106
                End If
            End If
            LocalA0 = LocalA0 / 2
        Loop
        If LocalA0 = 0& Then
            Exit Sub
        End If
L106:
        GotoText Local9C, 0&
        Call SendKeys("{END}+{HOME}")
        Exit Sub
    End If
    Local88L = frmScriptFind.FindText.Text
    Local8C = frmScriptFind.ReplaceText.Text
    If Trim(Local88L) = "" Then
        Exit Sub
    End If
    LocalA8 = IIf(frmScriptFind.CaseSensitive.Value, 0, 1)
    If LocalA8 = 1& Then
        Local88L = UCase(Local88L)
    End If
    If gUNMAIN_14 = 1 Then
L1FB:
        Local9C = InStr(EditBox.SelStart + EditBox.SelLength + 1&, EditBox.Text, Local88L, LocalA8)
        If Local9C > 0& Then
            GotoText Local9C - 1&, (Len(Local88L))
        Else
            GotoText (Len(EditBox.Text)), 0&
        End If
        If gUNMAIN_14 = 3 Then
            GoTo L2D0
        End If
    Else
        If gUNMAIN_14 = 2 Then
L2D0:
            Local90J = Mid(EditBox.Text, EditBox.SelStart + 1&, Len(Local88L))
            If LocalA8 = 1& Then
                Local90J = UCase(Local90J)
            End If
            If Local90J = Local88L Then
                LocalAC = EditBox.SelStart
                EditBox.Text = Left(EditBox.Text, EditBox.SelStart) & Local8C & Mid(EditBox.Text, EditBox.SelStart + Len(Local88L) + 1&)
                GotoText LocalAC + Len(Local8C), 0&
                GoTo L1FB
            Else
                If gUNMAIN_14 <> 3 Then
                    GoTo L1FB
                End If
            End If
            GotoText (Len(EditBox.Text)), 0&
        Else
            If gUNMAIN_14 = 3 Then
                GoTo L1FB
            End If
        End If
    End If
End Sub

Private Sub Form_Load()
    Dim Local86 As Integer
    Dim Local8C As Long
    Dim Unused90 As Long
    Me.Left = (gUNMAIN_4E + 140) * Screen.TwipsPerPixelX
    gUNMAIN_4E = (gUNMAIN_4E + 32) Mod 300
    Me.Top = (gUNMAIN_4C + 140) * Screen.TwipsPerPixelY
    gUNMAIN_4C = (gUNMAIN_4C + 32) Mod 200
    gUNMAIN_0.SetOnTop Me, "ClassScriptEditor" & Str(gUNMAIN_28), 0
    Local8C = 16&
    Call SendMessageA(EditBox.hwnd, 203&, 1&, Local8C)
    EditBox.SelStart = 0&
    EditBox.SelLength = Len(EditBox.Text)
    EditBox.SelColor = 65280
    EditBox.SelTabCount = 16
    For Local86 = 0 To 15
        EditBox.SelTabs(Local86) = 420 * Local86
    Next Local86
    DoResize
End Sub

Private Sub Form_Resize()
    If m44 = 0 Then
        m44 = -1
        If WindowState <> 1 Then
            DoResize
        Else
            Show
            SetFocus
        End If
        m44 = 0
    End If
End Sub

Public Sub DoResize()
    Dim Local86 As Integer
    m48 = -1
    If WindowState = 1 Then
        Exit Sub
    End If
    If Width < 320 * Screen.TwipsPerPixelX Then
        Width = 320 * Screen.TwipsPerPixelX
        Local86 = -1
    End If
    If Height < 240 * Screen.TwipsPerPixelY Then
        Height = 240 * Screen.TwipsPerPixelY
        Local86 = -1
    End If
    If Local86 Then
    Else
        EditBox.Width = ScaleWidth
        ErrorBox.Width = ScaleWidth - ErrorBox.Left
        If ErrorBox.Text = "" Then
            EditBox.Top = 0
            EditBox.Height = ScaleHeight - EditBox.Top
            ErrorBox.Visible = 0
            ErrorClose.Visible = 0
            ErrorClose.Value = 1
        Else
            EditBox.Top = ErrorBox.Top + ErrorBox.Height
            EditBox.Height = ScaleHeight - EditBox.Top
            ErrorBox.Visible = -1
            ErrorClose.Visible = -1
            ErrorClose.Value = 1
        End If
    End If
    m48 = 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    PreSave
    Form_Deactivate
    gUNMAIN_0.EndOnTop Me
    Call UNMAIN_Proc4(Me)
End Sub

Public Sub ResetUndo()
    m64(m3C) = EditBox.SelStart
    m4C(m3C) = EditBox.TextRTF
End Sub

Public Sub PostLoad()
    Call undefs_Proc24((EditBox.hwnd))
    GotoText 0&, (Len(EditBox.Text))
    EditBox.TextRTF = gUNMAIN_0.ServerGetProp("RTF", (Caption))
    GotoText 0&, 0&
    Call undefs_Proc23((EditBox.hwnd))
    EditBox.Refresh
    ResetUndo
End Sub

