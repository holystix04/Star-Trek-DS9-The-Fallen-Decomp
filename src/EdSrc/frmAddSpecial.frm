VERSION 5.00
Begin VB.Form frmAddSpecial 
   Caption         =   "Add Special Brush"
   BorderStyle     =   3
   Icon            =   "frmAddSpecial.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   316
   ClientHeight    =   3285
   ClientLeft      =   4110
   ClientTop       =   4950
   ClientWidth     =   3210
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.ComboBox Settings 
      Style           =   2
      Height          =   315
      Left            =   1200
      Top             =   120
      Width           =   1935
      TabIndex        =   16
      Tag             =   "Predefined settings"
   End
   Begin VB.Frame Frame5 
      Caption         =   "Effects"
      Height          =   1335
      Left            =   120
      Top             =   1440
      Width           =   1455
      TabIndex        =   13
      Begin VB.CheckBox Invisible 
         Caption         =   "Invisible"
         Height          =   255
         Left            =   120
         Top             =   840
         Width           =   1215
         TabIndex        =   18
      End
      Begin VB.CheckBox ZonePortal 
         Caption         =   "Zone Portal"
         Height          =   255
         Left            =   120
         Top             =   600
         Width           =   1215
         TabIndex        =   17
      End
      Begin VB.CheckBox Transparent 
         Caption         =   "Transparent"
         Height          =   195
         Left            =   120
         Top             =   360
         Width           =   1215
         TabIndex        =   14
         Tag             =   "Textures are transparent"
      End
   End
   Begin VB.CommandButton Close 
      Caption         =   "&Close"
      Height          =   375
      Left            =   2280
      Top             =   2880
      Width           =   855
      TabIndex        =   11
      Tag             =   "Close this window"
   End
   Begin VB.CommandButton Help 
      Caption         =   "&Help"
      Height          =   375
      Left            =   1440
      Top             =   2880
      Width           =   735
      TabIndex        =   10
      Tag             =   "Help"
   End
   Begin VB.CommandButton Add 
      Caption         =   "&Add Special"
      Height          =   375
      Left            =   120
      Top             =   2880
      Width           =   1215
      TabIndex        =   9
      Default         =   -1  'True
      Tag             =   "Add this brush specially"
   End
   Begin VB.Frame Frame3 
      Caption         =   "Solidity"
      Height          =   1395
      Left            =   1680
      Top             =   1380
      Width           =   1455
      TabIndex        =   2
      Begin VB.OptionButton NonSolid 
         Caption         =   "Non-solid"
         Height          =   255
         Left            =   120
         Top             =   720
         Width           =   1215
         TabIndex        =   12
         Tag             =   "Brush has no effect on player movement"
      End
      Begin VB.OptionButton SemiSolid 
         Caption         =   "Semi-solid"
         Height          =   255
         Left            =   120
         Top             =   480
         Width           =   1215
         TabIndex        =   8
         Tag             =   "Brush is semi-solid"
      End
      Begin VB.OptionButton Solid 
         Caption         =   "Solid"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   1215
         TabIndex        =   7
         Value           =   -1  'True
         Tag             =   "Brush is solid"
      End
   End
   Begin VB.Frame Frame2 
      Caption         =   "Visibility"
      Height          =   855
      Left            =   1680
      Top             =   480
      Width           =   1455
      TabIndex        =   1
      Begin VB.OptionButton TwoSided 
         Caption         =   "2-Sided"
         Height          =   255
         Left            =   120
         Top             =   480
         Width           =   1095
         TabIndex        =   6
         Tag             =   "Textures are visible from both sides"
      End
      Begin VB.OptionButton OneSided 
         Caption         =   "1-Sided"
         Height          =   255
         Left            =   120
         Top             =   240
         Width           =   1095
         TabIndex        =   5
         Value           =   -1  'True
         Tag             =   "Textures are visible from front only"
      End
   End
   Begin VB.Frame Frame1 
      Caption         =   "Masking"
      Height          =   915
      Left            =   120
      Top             =   480
      Width           =   1455
      TabIndex        =   0
      Begin VB.OptionButton Masked 
         Caption         =   "Masked"
         Height          =   255
         Left            =   120
         Top             =   540
         Width           =   1215
         TabIndex        =   4
         Tag             =   "Textures are drawn with holes"
      End
      Begin VB.OptionButton Regular 
         Caption         =   "Regular"
         Height          =   255
         Left            =   120
         Top             =   300
         Width           =   1215
         TabIndex        =   3
         Value           =   -1  'True
         Tag             =   "Textures have no holes"
      End
   End
   Begin VB.Label Label1 
      Caption         =   "Predefined:"
      Height          =   255
      Left            =   120
      Top             =   120
      Width           =   975
      TabIndex        =   15
      Alignment       =   1
   End
End
Attribute VB_Name = "frmAddSpecial"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False

Private Sub Add_Click()
    Dim Local88 As Long
    Local88 = 0&
    If Masked.Value Then
        Local88 = Local88 + 2&
    End If
    If Transparent.Value Then
        Local88 = Local88 + 4&
    End If
    If Invisible.Value Then
        Local88 = Local88 + 1&
    End If
    If ZonePortal.Value Then
        Local88 = Local88 + 67108864
    End If
    If SemiSolid.Value Then
        Local88 = Local88 + 32&
    Else
        If NonSolid.Value Then
            Local88 = Local88 + 8&
        End If
    End If
    If TwoSided.Value Then
        Local88 = Local88 + 256&
    End If
    gUNMAIN_0.BeginSlowTask "Adding special brush to world"
    gUNMAIN_0.ServerExec "BRUSH ADD FLAGS=" & Trim(Str(Local88))
    gUNMAIN_0.EndSlowTask
End Sub

Private Sub Close_Click()
    Hide
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "AddSpecial", 0
    Settings.AddItem "Invisible collision hull"
    Settings.AddItem "Zone Portal"
    Settings.AddItem "Semisolid Pillar"
    Settings.AddItem "Transparent Window"
    Settings.AddItem "Masked Decoration"
    Settings.AddItem "Masked Wall"
    Settings.AddItem "Water"
    Settings.AddItem "Regular Brush"
    Settings.Text = "Regular Brush"
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Help_Click()
    Call SendKeys("{F1}")
End Sub

Private Sub Settings_Click()
    Local90$ = Settings.Text
    If Local90$ = "Regular Brush" Then
        Regular.Value = -1
        ZonePortal.Value = 0
        Transparent.Value = 0
        Invisible.Value = 0
        Solid.Value = -1
        OneSided.Value = -1
    Else
        If Local90$ = "Zone Portal" Then
            Regular.Value = -1
            ZonePortal.Value = 1
            Transparent.Value = 0
            Invisible.Value = 1
            NonSolid.Value = -1
            TwoSided.Value = -1
        Else
            If Local90$ = "Semisolid Pillar" Then
                Regular.Value = -1
                ZonePortal.Value = 0
                Transparent.Value = 0
                Invisible.Value = 0
                SemiSolid.Value = -1
                OneSided.Value = -1
            Else
                If Local90$ = "Transparent Window" Then
                    Regular.Value = -1
                    ZonePortal.Value = 0
                    Transparent.Value = 1
                    Invisible.Value = 0
                    NonSolid.Value = -1
                    OneSided.Value = -1
                Else
                    If Local90$ = "Masked Decoration" Then
                        Masked.Value = -1
                        ZonePortal.Value = 0
                        Transparent.Value = 0
                        Invisible.Value = 0
                        NonSolid.Value = -1
                        OneSided.Value = -1
                    Else
                        If Local90$ = "Masked Wall" Then
                            Masked.Value = -1
                            ZonePortal.Value = 0
                            Transparent.Value = 0
                            Invisible.Value = 0
                            SemiSolid.Value = -1
                            OneSided.Value = -1
                        Else
                            If Local90$ = "Water" Then
                                Regular.Value = -1
                                ZonePortal.Value = 1
                                Transparent.Value = 1
                                Invisible.Value = 0
                                NonSolid.Value = -1
                                TwoSided.Value = -1
                            Else
                                If Local90$ = "Invisible collision hull" Then
                                    Regular.Value = -1
                                    ZonePortal.Value = 0
                                    Transparent.Value = 0
                                    Invisible.Value = 1
                                    SemiSolid.Value = -1
                                    TwoSided.Value = 0
                                End If
                            End If
                        End If
                    End If
                End If
            End If
        End If
    End If
End Sub

