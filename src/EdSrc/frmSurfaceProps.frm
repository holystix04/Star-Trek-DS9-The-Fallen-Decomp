VERSION 5.00
Object = "{BDC217C8-ED16-11CD-956C-0000C04E4C0A}#1.1#0"; "TABCTL32.OCX"
Begin VB.Form frmSurfaceProps 
   Caption         =   "Surface Properties"
   ForeColor       =   &H80000008&
   BorderStyle     =   3
   Icon            =   "frmSurfaceProps.frx":0000
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   124
   ClientHeight    =   2595
   ClientLeft      =   3840
   ClientTop       =   8865
   ClientWidth     =   6360
   BeginProperty Font 
      Name            =   "Arial"
      Size            =   8.25
      Charset         =   1
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton Help 
      Caption         =   "&Help"
      Height          =   375
      Left            =   5460
      Top             =   600
      Width           =   855
      TabIndex        =   23
      BeginProperty Font 
         Name            =   "Arial"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin VB.CommandButton ResetAll 
      Caption         =   "&Reset All"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   5460
      Top             =   120
      Width           =   855
      TabIndex        =   22
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin VB.CommandButton Close 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   375
      Left            =   5460
      Top             =   2160
      Width           =   855
      TabIndex        =   24
      Cancel          =   -1  'True
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   1
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Appearance      =   0
   End
   Begin TabDlg.SSTab PropsTab 
      Height          =   2415
      Left            =   60
      Top             =   120
      Width           =   5295
      TabIndex        =   4
      _ExtentX        =   9340
      _ExtentY        =   4260
      _Version        =   327681
      Style           =   1
      Tabs            =   6
      TabsPerRow      =   6
      TabHeight       =   494
      ShowFocusRect   =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   11.25
         Charset         =   0
         Weight          =   700
         Underline       =   0   'False
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      TabCaption(0)   =   "Effects"
      TabPicture(0)   =   "frmSurfaceProps.frx":030A
      Tab(0).ControlEnabled=   -1  'True
      Tab(0).Control(0)=   "PolyFlagsHolder"
      Tab(0).Control(0).Enabled=   0   'False
      Tab(0).ControlCount=   1
      TabCaption(1)   =   "Rotate "
      TabPicture(1)   =   "frmSurfaceProps.frx":0326
      Tab(1).ControlEnabled=   0   'False
      Tab(1).Control(0)=   "Frame6"
      Tab(1).Control(0).Enabled=   0   'False
      Tab(1).ControlCount=   1
      TabCaption(2)   =   "Pan "
      TabPicture(2)   =   "frmSurfaceProps.frx":0342
      Tab(2).ControlEnabled=   0   'False
      Tab(2).Control(0)=   "PanReset"
      Tab(2).Control(0).Enabled=   0   'False
      Tab(2).Control(1)=   "Frame3"
      Tab(2).Control(1).Enabled=   0   'False
      Tab(2).Control(2)=   "Frame4"
      Tab(2).Control(2).Enabled=   0   'False
      Tab(2).ControlCount=   3
      TabCaption(3)   =   "Align "
      TabPicture(3)   =   "frmSurfaceProps.frx":035E
      Tab(3).ControlEnabled=   0   'False
      Tab(3).Control(0)=   "Label3"
      Tab(3).Control(0).Enabled=   0   'False
      Tab(3).Control(1)=   "Label8"
      Tab(3).Control(1).Enabled=   0   'False
      Tab(3).Control(2)=   "Label7"
      Tab(3).Control(2).Enabled=   0   'False
      Tab(3).Control(3)=   "Label6"
      Tab(3).Control(3).Enabled=   0   'False
      Tab(3).Control(4)=   "Label5"
      Tab(3).Control(4).Enabled=   0   'False
      Tab(3).Control(5)=   "Label9"
      Tab(3).Control(5).Enabled=   0   'False
      Tab(3).Control(6)=   "ColumnTexels"
      Tab(3).Control(6).Enabled=   0   'False
      Tab(3).Control(7)=   "AlignWall"
      Tab(3).Control(7).Enabled=   0   'False
      Tab(3).Control(8)=   "Unalign"
      Tab(3).Control(8).Enabled=   0   'False
      Tab(3).Control(9)=   "WallColumn"
      Tab(3).Control(9).Enabled=   0   'False
      Tab(3).Control(10)=   "AlignGrade"
      Tab(3).Control(10).Enabled=   0   'False
      Tab(3).Control(11)=   "OneTile"
      Tab(3).Control(11).Enabled=   0   'False
      Tab(3).Control(12)=   "WallPan"
      Tab(3).Control(12).Enabled=   0   'False
      Tab(3).ControlCount=   13
      TabCaption(4)   =   "Scale"
      TabPicture(4)   =   "frmSurfaceProps.frx":037A
      Tab(4).ControlEnabled=   0   'False
      Tab(4).Control(0)=   "Frame5"
      Tab(4).Control(0).Enabled=   0   'False
      Tab(4).Control(1)=   "Frame2"
      Tab(4).Control(1).Enabled=   0   'False
      Tab(4).ControlCount=   2
      TabCaption(5)   =   "Editor"
      TabPicture(5)   =   "frmSurfaceProps.frx":0396
      Tab(5).ControlEnabled=   0   'False
      Tab(5).Control(0)=   "Frame7"
      Tab(5).Control(0).Enabled=   0   'False
      Tab(5).Control(1)=   "Frame1"
      Tab(5).Control(1).Enabled=   0   'False
      Tab(5).ControlCount=   2
      Begin VB.Frame Frame1 
         Caption         =   "Surface Stats"
         Height          =   795
         Left            =   -74880
         Top             =   1500
         Width           =   4995
         TabIndex        =   53
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.Label Label10 
            Index           =   2
            Caption         =   "Mesh size:"
            Height          =   255
            Left            =   120
            Top             =   480
            Width           =   915
            TabIndex        =   61
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label MeshSize 
            Caption         =   "###x###"
            Height          =   255
            Left            =   1140
            Top             =   480
            Width           =   735
            TabIndex        =   60
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label Label10 
            Index           =   1
            Caption         =   "Meshels:"
            Height          =   255
            Left            =   3180
            Top             =   240
            Width           =   1035
            TabIndex        =   59
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label SurfCache 
            Caption         =   "###"
            Height          =   255
            Left            =   4320
            Top             =   240
            Width           =   615
            TabIndex        =   58
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label Label12 
            Caption         =   "Dynamic lights: "
            Height          =   255
            Left            =   1560
            Top             =   240
            Width           =   1215
            TabIndex        =   57
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label DynamicLights 
            Caption         =   "###"
            Height          =   255
            Left            =   2820
            Top             =   240
            Width           =   435
            TabIndex        =   56
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label StaticLights 
            Caption         =   "###"
            Height          =   255
            Left            =   1140
            Top             =   240
            Width           =   435
            TabIndex        =   55
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label Label10 
            Index           =   0
            Caption         =   "Static lights: "
            Height          =   255
            Left            =   60
            Top             =   240
            Width           =   1035
            TabIndex        =   54
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.PictureBox PolyFlagsHolder 
         Height          =   1995
         Left            =   60
         Top             =   360
         Width           =   5175
         TabIndex        =   48
         BorderStyle     =   0
      End
      Begin VB.Frame Frame2 
         Caption         =   "Simple Scaling"
         Height          =   1215
         Left            =   -74760
         Top             =   600
         Width           =   1335
         TabIndex        =   45
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.ComboBox ScaleList 
            BackColor       =   &H00FFFFFF&
            Height          =   315
            Left            =   120
            Top             =   360
            Width           =   1095
            Text            =   "1.0"
            TabIndex        =   47
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton Command8 
            Caption         =   "&Apply"
            Height          =   255
            Left            =   120
            Top             =   720
            Width           =   1095
            TabIndex        =   46
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.Frame Frame5 
         Caption         =   "Custom Scaling"
         Height          =   1215
         Left            =   -73200
         Top             =   600
         Width           =   3255
         TabIndex        =   38
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.TextBox U 
            Height          =   315
            Left            =   1080
            Top             =   360
            Width           =   1095
            Text            =   "1.0"
            TabIndex        =   42
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.TextBox V 
            Height          =   315
            Left            =   1080
            Top             =   720
            Width           =   1095
            Text            =   "1.0"
            TabIndex        =   41
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton Command5 
            Caption         =   "&Apply"
            Height          =   255
            Left            =   2280
            Top             =   360
            Width           =   735
            TabIndex        =   40
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton Command7 
            Caption         =   "&Reset"
            Height          =   255
            Left            =   2280
            Top             =   720
            Width           =   735
            TabIndex        =   39
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label Label1 
            Caption         =   "Texture U:"
            Height          =   255
            Left            =   120
            Top             =   360
            Width           =   855
            TabIndex        =   44
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.Label Label4 
            Caption         =   "Texture V:"
            Height          =   255
            Left            =   120
            Top             =   720
            Width           =   855
            TabIndex        =   43
            Alignment       =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.CommandButton WallPan 
         Caption         =   "Wall Pan"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   1200
         Width           =   1215
         TabIndex        =   36
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.CommandButton OneTile 
         Caption         =   "One Tile"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   600
         Width           =   1215
         TabIndex        =   25
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.CommandButton AlignGrade 
         Caption         =   "Floor/Ceiling"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   375
         Width           =   1215
         TabIndex        =   27
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.CommandButton WallColumn 
         Caption         =   "Wall Column"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   1440
         Width           =   1215
         TabIndex        =   33
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.CommandButton Unalign 
         Caption         =   "Unalign"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   1800
         Width           =   1215
         TabIndex        =   28
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.CommandButton AlignWall 
         Caption         =   "Wall Direction"
         BackColor       =   &H80000005&
         Height          =   255
         Left            =   -74520
         Top             =   960
         Width           =   1215
         TabIndex        =   26
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Appearance      =   0
      End
      Begin VB.TextBox ColumnTexels 
         Height          =   285
         Left            =   -71235
         Top             =   1410
         Width           =   930
         Text            =   "256"
         TabIndex        =   35
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Frame Frame7 
         Caption         =   "Cutaway Zones"
         Height          =   975
         Left            =   -74880
         Top             =   420
         Width           =   2535
         Enabled         =   0   'False
         TabIndex        =   17
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CommandButton CutHideAll 
            Caption         =   "Hide All"
            Height          =   255
            Left            =   120
            Top             =   600
            Width           =   855
            TabIndex        =   19
            BeginProperty Font 
               Name            =   "Arial"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton CutHideSel 
            Caption         =   "Hide Selected"
            Height          =   255
            Left            =   1080
            Top             =   600
            Width           =   1335
            TabIndex        =   21
            BeginProperty Font 
               Name            =   "Arial"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton CutShowAll 
            Caption         =   "Show All"
            Height          =   255
            Left            =   120
            Top             =   360
            Width           =   855
            TabIndex        =   18
            BeginProperty Font 
               Name            =   "Arial"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton CutShowSel 
            Caption         =   "Show Selected"
            Height          =   255
            Left            =   1080
            Top             =   360
            Width           =   1335
            TabIndex        =   20
            BeginProperty Font 
               Name            =   "Arial"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.Frame Frame6 
         Caption         =   "Simple Rotation"
         Height          =   1095
         Left            =   -74400
         Top             =   600
         Width           =   4095
         TabIndex        =   16
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CommandButton RotMD 
            Caption         =   "Big Diagonal"
            Height          =   255
            Left            =   2280
            Top             =   720
            Width           =   1575
            TabIndex        =   52
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton RotD 
            Caption         =   "Small Diagonal"
            Height          =   255
            Left            =   2280
            Top             =   360
            Width           =   1575
            TabIndex        =   51
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton Rot45 
            Caption         =   "+45"
            Height          =   255
            Left            =   840
            Top             =   720
            Width           =   615
            TabIndex        =   50
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton RotM45 
            Caption         =   "-45"
            Height          =   255
            Left            =   840
            Top             =   360
            Width           =   615
            TabIndex        =   49
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton FlipV 
            Caption         =   "FlipV"
            Height          =   255
            Left            =   1560
            Top             =   720
            Width           =   615
            TabIndex        =   8
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton FlipU 
            Caption         =   "Flip U"
            Height          =   255
            Left            =   1560
            Top             =   360
            Width           =   615
            TabIndex        =   7
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton RotM90 
            Caption         =   "-90"
            Height          =   255
            Left            =   120
            Top             =   360
            Width           =   615
            TabIndex        =   5
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton Rot90 
            Caption         =   "+90"
            Height          =   255
            Left            =   120
            Top             =   720
            Width           =   615
            TabIndex        =   6
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.Frame Frame4 
         Caption         =   "Pan Amount"
         Height          =   1335
         Left            =   -72960
         Top             =   480
         Width           =   1335
         TabIndex        =   15
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.OptionButton Pan1 
            Caption         =   "1"
            Height          =   255
            Left            =   120
            Top             =   240
            Width           =   495
            TabIndex        =   9
            Value           =   -1  'True
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.OptionButton Pan4 
            Caption         =   "4"
            Height          =   255
            Left            =   120
            Top             =   480
            Width           =   495
            TabIndex        =   10
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.OptionButton Pan16 
            Caption         =   "16"
            Height          =   255
            Left            =   120
            Top             =   720
            Width           =   495
            TabIndex        =   11
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.OptionButton Pan64 
            Caption         =   "64"
            Height          =   255
            Left            =   120
            Top             =   960
            Width           =   495
            TabIndex        =   12
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   400
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.Frame Frame3 
         Caption         =   "Pan Buttons"
         Height          =   1335
         Left            =   -74400
         Top             =   480
         Width           =   1215
         TabIndex        =   14
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CommandButton PanVM 
            Height          =   255
            Left            =   480
            Top             =   360
            Width           =   255
            TabIndex        =   3
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   700
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton PanUM 
            Height          =   255
            Left            =   240
            Top             =   600
            Width           =   255
            TabIndex        =   2
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   700
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton PanU 
            Height          =   255
            Left            =   720
            Top             =   600
            Width           =   255
            TabIndex        =   1
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   700
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
         Begin VB.CommandButton PanV 
            Height          =   255
            Left            =   480
            Top             =   840
            Width           =   255
            TabIndex        =   0
            BeginProperty Font 
               Name            =   "MS Sans Serif"
               Size            =   8.25
               Charset         =   1
               Weight          =   700
               Underline       =   0   'False
               Italic          =   0   'False
               Strikethrough   =   0   'False
            EndProperty
         End
      End
      Begin VB.CommandButton PanReset 
         Caption         =   "Reset"
         Height          =   255
         Left            =   -71400
         Top             =   1560
         Width           =   1095
         TabIndex        =   13
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label9 
         Caption         =   "Align wall texture vertical panning"
         Height          =   255
         Left            =   -73200
         Top             =   1200
         Width           =   3015
         TabIndex        =   37
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label5 
         Caption         =   "Align wall columns. Texels:"
         Height          =   255
         Left            =   -73200
         Top             =   1440
         Width           =   2055
         TabIndex        =   34
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label6 
         Caption         =   "Reset to default unaligned state"
         Height          =   255
         Left            =   -73200
         Top             =   1800
         Width           =   3015
         TabIndex        =   32
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label7 
         Caption         =   "Align wall texture directions"
         Height          =   255
         Left            =   -73200
         Top             =   960
         Width           =   3015
         TabIndex        =   31
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label8 
         Caption         =   "Align floor, ceiling, and slope textures"
         Height          =   255
         Left            =   -73200
         Top             =   375
         Width           =   3015
         TabIndex        =   30
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
      Begin VB.Label Label3 
         Caption         =   "Stretch texture to tile it exactly once"
         Height          =   255
         Left            =   -73200
         Top             =   600
         Width           =   3015
         TabIndex        =   29
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
      End
   End
End
Attribute VB_Name = "frmSurfaceProps"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim Unused34 As Integer
Dim m36 As Integer
Dim m38 As Form
Dim m3C As String

Public Sub GetSelectedPolys()
    Dim Local88 As Long
    Dim Local8C As Long
    Dim Local8E As Integer
    Local88 = Val(gUNMAIN_0.ServerGetProp("Polys", "SelectedSetFlags"))
    Local8C = Val(gUNMAIN_0.ServerGetProp("Polys", "SelectedClearFlags"))
    Local8E = Val(gUNMAIN_0.ServerGetProp("Polys", "NumSelected"))
    m38.SetFlagBits Local88, Local8C
    Caption = "Surface properties (" & Trim(Str(Local8E)) & " selected)"
    StaticLights.Caption = gUNMAIN_0.ServerGetProp("Polys", "StaticLights")
    DynamicLights.Caption = gUNMAIN_0.ServerGetProp("Polys", "DynamicLights")
    SurfCache.Caption = gUNMAIN_0.ServerGetProp("Polys", "Meshels")
    MeshSize.Caption = gUNMAIN_0.ServerGetProp("Polys", "MeshSize")
    Local8E = Val(gUNMAIN_0.ServerGetProp("Polys", "NumSelected"))
    If Local8E = 0 Then
        PropsTab.Enabled = False
    Else
        PropsTab.Visible = False
        PropsTab.Enabled = True
        PropsTab.Visible = True
    End If
End Sub

Public Sub PolyFlagsUpdate(NewOnFlags As Long, NewOffFlags As Long)
    gUNMAIN_0.ServerExec "POLY SET SETFLAGS=" & Trim(Str(NewOnFlags)) & " CLEARFLAGS=" & Trim(Str(NewOffFlags))
End Sub

Private Sub frmSurfaceProps_Proc2()
    gUNMAIN_0.ServerExec "POLY TEXALIGN FLOOR"
End Sub

Private Sub AlignGrade_Click()
    gUNMAIN_0.ServerExec "POLY TEXALIGN FLOOR"
End Sub

Private Sub AlignWall_Click()
    gUNMAIN_0.ServerExec "POLY TEXALIGN WALLDIR"
End Sub

Private Sub Close_Click()
    Hide
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Unload m38
    Set m38 = Nothing
    gUNMAIN_0.EndOnTop Me
    gUNMAIN_30 = 0
End Sub

Private Sub ResetAll_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN RESET"
    gUNMAIN_0.ServerExec "POLY TEXSCALE"
    gUNMAIN_0.ServerExec "POLY TEXALIGN DEFAULT"
End Sub

Private Sub Help_Click()
    Call SendKeys("{F1}")
End Sub

Private Sub Rot45_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=" & m3C & " VV=" & m3C & " UV=" & m3C & " VU=-" & m3C
End Sub

Private Sub RotD_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=1 VV=1 UV=-1 VU=1"
End Sub

Private Sub RotM45_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=" & m3C & " VV=" & m3C & " UV=-" & m3C & " VU=" & m3C
End Sub

Private Sub RotMD_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=0.5 VV=0.5 UV=-0.5 VU=0.5"
End Sub

Private Sub WallColumn_Click()
    Dim Local8C As Double
    If Not undefs_Proc29((ColumnTexels.Text), Local8C) Then
        Exit Sub
    End If
    gUNMAIN_0.ServerExec "POLY TEXALIGN WALLCOLUMN TEXELS=" & Trim(Str(Int(Local8C)))
End Sub

Private Sub WallPan_Click()
    gUNMAIN_0.ServerExec "POLY TEXALIGN WALLPAN"
End Sub

Private Sub Command5_Click()
    Dim Local8C As Double
    Dim Local94 As Double
    If undefs_Proc29((U.Text), Local8C) Then
        If undefs_Proc29((V.Text), Local94) Then
            If Local8C <> 0 And Local94 <> 0 Then
                gUNMAIN_0.ServerExec "POLY TEXSCALE UU=" & Trim(Str(1# / Local8C)) & " VV=" & Trim(Str(1# / V.Text))
            End If
        End If
    End If
End Sub

Private Sub Command7_Click()
    U.Text = "1.0"
    V.Text = "1.0"
    gUNMAIN_0.ServerExec "POLY TEXSCALE UU=1 VV=1"
End Sub

Private Sub Command8_Click()
    ScaleList_Click
End Sub

Private Sub CutHideAll_Click()
    gUNMAIN_0.ServerExec "CUTAWAY HIDE ALL"
End Sub

Private Sub CutHideSel_Click()
    gUNMAIN_0.ServerExec "CUTAWAY HIDE SELECTED"
End Sub

Private Sub CutShowAll_Click()
    gUNMAIN_0.ServerExec "CUTAWAY SHOW ALL"
End Sub

Private Sub CutShowSel_Click()
    gUNMAIN_0.ServerExec "CUTAWAY SHOW SELECTED"
End Sub

Private Sub FlipU_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=-1 VV=1"
End Sub

Private Sub FlipV_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=1 VV=-1"
End Sub

Private Sub Form_Load()
    m36 = 1
    gUNMAIN_30 = 1
    gUNMAIN_0.SetOnTop Me, "SurfaceProperties", 2
    m3C = Trim(Str(1# / Sqr(2)))
    ScaleList.AddItem "0.0625"
    ScaleList.AddItem "0.125"
    ScaleList.AddItem "0.25"
    ScaleList.AddItem "0.5"
    ScaleList.AddItem "1.0"
    ScaleList.AddItem "2.0"
    ScaleList.AddItem "4.0"
    ScaleList.AddItem "8.0"
    ScaleList.AddItem "16.0"
    Set m38 = New frmPolyFlags
    m38.SetFormParent Me, PolyFlagsHolder
    m38.Show
    m36 = 0
    GetSelectedPolys
End Sub

Private Sub OneTile_Click()
    gUNMAIN_0.ServerExec "POLY TEXALIGN ONETILE"
End Sub

Private Sub PanReset_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN RESET"
End Sub

Private Function frmSurfaceProps_Proc27() As String
    If Pan1.Value Then
        frmSurfaceProps_Proc27 = "1"
    End If
    If Pan4.Value Then
        frmSurfaceProps_Proc27 = "4"
    End If
    If Pan16.Value Then
        frmSurfaceProps_Proc27 = "16"
    End If
    If Pan64.Value Then
        frmSurfaceProps_Proc27 = "64"
    End If
End Function

Private Sub PanU_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN U=" & frmSurfaceProps_Proc27
End Sub

Private Sub PanUM_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN U=-" & frmSurfaceProps_Proc27
End Sub

Private Sub PanV_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN V=" & frmSurfaceProps_Proc27
End Sub

Private Sub PanVM_Click()
    gUNMAIN_0.ServerExec "POLY TEXPAN V=-" & frmSurfaceProps_Proc27
End Sub

Private Sub Rot90_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=0 VV=0 UV=1 VU=-1"
End Sub

Private Sub RotM90_Click()
    gUNMAIN_0.ServerExec "POLY TEXMULT UU=0 VV=0 UV=-1 VU=1"
End Sub

Private Sub ScaleList_Click()
    Dim Local8C As Double
    If Not m36 Then
        If undefs_Proc29((ScaleList.Text), Local8C) Then
            If Local8C <> 0 Then
                Local8C = 1# / Local8C
                gUNMAIN_0.ServerExec "POLY TEXSCALE UU=" & Trim(Str(Local8C)) & " VV=" & Trim(Str(Local8C))
            End If
        End If
    End If
End Sub

Private Sub Unalign_Click()
    gUNMAIN_0.ServerExec "POLY TEXALIGN DEFAULT"
End Sub

