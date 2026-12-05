VERSION 5.00
Object = "{BDC217C8-ED16-11CD-956C-0000C04E4C0A}#1.1#0"; "TABCTL32.OCX"
Object = "{6B7E6392-850A-101B-AFC0-4210102A8DA7}#1.2#0"; "COMCTL32.OCX"
Begin VB.Form frmRebuilder 
   Caption         =   "Rebuilder"
   ForeColor       =   &H00808080&
   BorderStyle     =   3
   Icon            =   "frmRebuilder.frx":0000
   LinkTopic       =   "Form4"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   MDIChild        =   -1  'True
   HelpContextID   =   118
   ClientHeight    =   5145
   ClientLeft      =   8835
   ClientTop       =   3345
   ClientWidth     =   3855
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   1
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ShowInTaskbar   =   0   'False
   PaletteMode     =   1
   Begin VB.CommandButton Command2 
      Caption         =   "&Close"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   2820
      Top             =   4860
      Width           =   975
      TabIndex        =   82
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
   Begin VB.CommandButton UpdStats 
      Caption         =   "Stats"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   1920
      Top             =   4860
      Width           =   855
      TabIndex        =   1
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
   Begin VB.CommandButton Go 
      Caption         =   "&Rebuild Geometry"
      BackColor       =   &H80000005&
      Height          =   255
      Left            =   60
      Top             =   4860
      Width           =   1815
      TabIndex        =   0
      Default         =   -1  'True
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
   Begin TabDlg.SSTab Tab1 
      Height          =   4815
      Left            =   60
      Top             =   0
      Width           =   3735
      TabIndex        =   2
      _ExtentX        =   6588
      _ExtentY        =   8493
      _Version        =   327681
      Style           =   1
      TabHeight       =   564
      ShowFocusRect   =   0   'False
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      TabCaption(0)   =   "Geometry  "
      TabPicture(0)   =   "frmRebuilder.frx":030A
      Tab(0).ControlEnabled=   -1  'True
      Tab(0).Control(0)=   "AutoBSP"
      Tab(0).Control(0).Enabled=   0   'False
      Tab(0).Control(1)=   "Frame8"
      Tab(0).Control(1).Enabled=   0   'False
      Tab(0).ControlCount=   2
      TabCaption(1)   =   "BSP  "
      TabPicture(1)   =   "frmRebuilder.frx":0326
      Tab(1).ControlEnabled=   0   'False
      Tab(1).Control(0)=   "AutoLights"
      Tab(1).Control(0).Enabled=   0   'False
      Tab(1).Control(1)=   "Frame3"
      Tab(1).Control(1).Enabled=   0   'False
      Tab(1).Control(2)=   "Frame1"
      Tab(1).Control(2).Enabled=   0   'False
      Tab(1).Control(3)=   "Frame4"
      Tab(1).Control(3).Enabled=   0   'False
      Tab(1).ControlCount=   4
      TabCaption(2)   =   "Lighting  "
      TabPicture(2)   =   "frmRebuilder.frx":0342
      Tab(2).ControlEnabled=   0   'False
      Tab(2).Control(0)=   "Frame6"
      Tab(2).Control(0).Enabled=   0   'False
      Tab(2).Control(1)=   "Frame5"
      Tab(2).Control(1).Enabled=   0   'False
      Tab(2).Control(2)=   "Command1"
      Tab(2).Control(2).Enabled=   0   'False
      Tab(2).ControlCount=   3
      Begin VB.CommandButton Command1 
         Caption         =   "Paths Define"
         Height          =   375
         Left            =   -73920
         Top             =   4140
         Width           =   1395
         TabIndex        =   83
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
      Begin VB.CheckBox AutoLights 
         Caption         =   "&Auto Lighting"
         Height          =   255
         Left            =   -74880
         Top             =   4440
         Width           =   1335
         TabIndex        =   70
         Value           =   1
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
      Begin VB.Frame Frame3 
         Caption         =   "BSP Rebuild options"
         Height          =   975
         Left            =   -74880
         Top             =   3420
         Width           =   3495
         TabIndex        =   64
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CheckBox BuildZones 
            Caption         =   "Build Visibility Zones"
            Height          =   255
            Left            =   180
            Top             =   600
            Width           =   1875
            TabIndex        =   71
            Value           =   1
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
         Begin VB.CheckBox OptGeom 
            Caption         =   "&Optimize Geometry"
            Height          =   255
            Left            =   180
            Top             =   360
            Width           =   1815
            TabIndex        =   65
            Value           =   1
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
      Begin VB.Frame Frame1 
         Caption         =   "Optimization"
         Height          =   1215
         Left            =   -74880
         Top             =   2160
         Width           =   3495
         TabIndex        =   60
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.OptionButton Lame 
            Caption         =   "&Lame"
            Height          =   255
            Left            =   240
            Top             =   360
            Width           =   855
            TabIndex        =   63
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
         Begin VB.OptionButton Good 
            Caption         =   "&Good"
            Height          =   255
            Left            =   1200
            Top             =   360
            Width           =   975
            TabIndex        =   62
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
         Begin VB.OptionButton Optimal 
            Caption         =   "&Optimal"
            Height          =   255
            Left            =   2160
            Top             =   360
            Width           =   975
            TabIndex        =   61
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
         Begin ComctlLib.Slider Balance 
            Height          =   255
            Left            =   120
            Top             =   600
            Width           =   3255
            TabIndex        =   69
            _ExtentX        =   5741
            _ExtentY        =   450
            _Version        =   327682
            Max             =   100
            SelStart        =   15
            TickFrequency   =   5
            Value           =   15
         End
         Begin VB.Label BalanceValue 
            Caption         =   "15"
            Height          =   255
            Left            =   1440
            Top             =   900
            Width           =   495
            TabIndex        =   68
            Alignment       =   2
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
         Begin VB.Label Label2 
            Caption         =   "Balance Tree"
            Height          =   255
            Left            =   2040
            Top             =   900
            Width           =   1215
            TabIndex        =   67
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
         Begin VB.Label Label1 
            Caption         =   "Minimize cuts"
            Height          =   255
            Left            =   240
            Top             =   900
            Width           =   1215
            TabIndex        =   66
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
         Caption         =   "BSP Stats"
         Height          =   1695
         Left            =   -74880
         Top             =   420
         Width           =   3495
         TabIndex        =   34
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.Label Label3 
            Caption         =   "Polys"
            Height          =   255
            Left            =   240
            Top             =   345
            Width           =   615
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
         Begin VB.Label Label4 
            Caption         =   "Nodes"
            Height          =   255
            Left            =   240
            Top             =   585
            Width           =   615
            TabIndex        =   58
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
         Begin VB.Label Label5 
            Caption         =   "Ratio"
            Height          =   255
            Left            =   240
            Top             =   840
            Width           =   615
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
         Begin VB.Label Label6 
            Caption         =   "Leaves"
            Height          =   255
            Left            =   1680
            Top             =   1320
            Width           =   615
            TabIndex        =   56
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
         Begin VB.Label Label7 
            Caption         =   "Branches"
            Height          =   255
            Left            =   1320
            Top             =   360
            Width           =   975
            TabIndex        =   55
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
         Begin VB.Label Label8 
            Caption         =   "Fronts"
            Height          =   255
            Left            =   1560
            Top             =   840
            Width           =   735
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
         Begin VB.Label Label9 
            Caption         =   "Backs"
            Height          =   255
            Left            =   1560
            Top             =   1080
            Width           =   735
            TabIndex        =   53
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
         Begin VB.Label Label10 
            Caption         =   "Coplanars"
            Height          =   255
            Left            =   1560
            Top             =   600
            Width           =   735
            TabIndex        =   52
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
         Begin VB.Label Label12 
            Caption         =   "Avg Dep"
            Height          =   255
            Left            =   120
            Top             =   1320
            Width           =   735
            TabIndex        =   51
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
         Begin VB.Label Label13 
            Caption         =   "Max Dep"
            Height          =   255
            Left            =   120
            Top             =   1080
            Width           =   735
            TabIndex        =   50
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
         Begin VB.Label EdPolys 
            Caption         =   "?"
            Height          =   255
            Left            =   960
            Top             =   360
            Width           =   495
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
         Begin VB.Label Leaves 
            Caption         =   "?"
            Height          =   255
            Left            =   2400
            Top             =   1320
            Width           =   495
            TabIndex        =   48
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
         Begin VB.Label Backs 
            Caption         =   "?"
            Height          =   255
            Left            =   2375
            Top             =   1080
            Width           =   495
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
         Begin VB.Label Fronts 
            Caption         =   "?"
            Height          =   255
            Left            =   2375
            Top             =   840
            Width           =   495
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
         Begin VB.Label Coplanars 
            Caption         =   "?"
            Height          =   255
            Left            =   2375
            Top             =   600
            Width           =   495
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
         End
         Begin VB.Label Branches 
            Caption         =   "?"
            Height          =   255
            Left            =   2375
            Top             =   360
            Width           =   495
            TabIndex        =   44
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
         Begin VB.Label AvgDepth 
            Caption         =   "?"
            Height          =   255
            Left            =   960
            Top             =   1320
            Width           =   495
            TabIndex        =   43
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
         Begin VB.Label MaxDepth 
            Caption         =   "?"
            Height          =   255
            Left            =   960
            Top             =   1080
            Width           =   495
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
         Begin VB.Label Ratio 
            Caption         =   "?"
            Height          =   255
            Left            =   960
            Top             =   840
            Width           =   495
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
         Begin VB.Label Nodes 
            Caption         =   "?"
            Height          =   255
            Left            =   960
            Top             =   600
            Width           =   495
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
         Begin VB.Label pBranches 
            Caption         =   "?"
            Height          =   255
            Left            =   2880
            Top             =   360
            Width           =   495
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
         Begin VB.Label pLeaves 
            Caption         =   "?"
            Height          =   255
            Left            =   2880
            Top             =   1320
            Width           =   495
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
         End
         Begin VB.Label pBacks 
            Caption         =   "?"
            Height          =   255
            Left            =   2880
            Top             =   1080
            Width           =   495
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
         Begin VB.Label pFronts 
            Caption         =   "?"
            Height          =   255
            Left            =   2880
            Top             =   840
            Width           =   495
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
         End
         Begin VB.Label pCoplanars 
            Caption         =   "?"
            Height          =   255
            Left            =   2880
            Top             =   600
            Width           =   495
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
      End
      Begin VB.Frame Frame8 
         Caption         =   "Map Geometry Stats"
         Height          =   3675
         Left            =   120
         Top             =   480
         Width           =   3495
         TabIndex        =   21
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.Label Label28 
            Caption         =   "Sides"
            Height          =   195
            Left            =   240
            Top             =   2520
            Width           =   975
            TabIndex        =   81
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
         Begin VB.Label MapSides 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   2520
            Width           =   1215
            TabIndex        =   80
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
         Begin VB.Label MapPoints 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   2040
            Width           =   1215
            TabIndex        =   79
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
         Begin VB.Label MapVectors 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   2280
            Width           =   1215
            TabIndex        =   78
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
         Begin VB.Label MapBounds 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   2760
            Width           =   1215
            TabIndex        =   77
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
         Begin VB.Label MapZones 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   3000
            Width           =   1215
            TabIndex        =   76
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
         Begin VB.Label Label31 
            Caption         =   "Vectors"
            Height          =   195
            Left            =   240
            Top             =   2280
            Width           =   975
            TabIndex        =   75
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
         Begin VB.Label Label30 
            Caption         =   "Bounds"
            Height          =   195
            Left            =   240
            Top             =   2760
            Width           =   975
            TabIndex        =   74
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
         Begin VB.Label Label29 
            Caption         =   "Zones"
            Height          =   195
            Left            =   240
            Top             =   3000
            Width           =   975
            TabIndex        =   73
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
         Begin VB.Label Label26 
            Caption         =   "Points"
            Height          =   195
            Left            =   240
            Top             =   2040
            Width           =   975
            TabIndex        =   72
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
         Begin VB.Label MapTotalPolys 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   1560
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
         End
         Begin VB.Label MapAvgPolys 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   1320
            Width           =   1215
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
         Begin VB.Label MapSpecial 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   1080
            Width           =   1215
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
         Begin VB.Label MapSubtract 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   840
            Width           =   1215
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
         Begin VB.Label MapAdd 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   600
            Width           =   1215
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
         Begin VB.Label MapBrushes 
            Caption         =   "?"
            Height          =   255
            Left            =   1320
            Top             =   360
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
         End
         Begin VB.Label Label18 
            Caption         =   "Special"
            Height          =   255
            Left            =   480
            Top             =   1080
            Width           =   735
            TabIndex        =   27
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
         Begin VB.Label Label19 
            Caption         =   "Average Polys"
            Height          =   255
            Left            =   120
            Top             =   1320
            Width           =   1095
            TabIndex        =   26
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
         Begin VB.Label Label20 
            Caption         =   "Subtract"
            Height          =   255
            Left            =   240
            Top             =   840
            Width           =   975
            TabIndex        =   25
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
         Begin VB.Label Label21 
            Caption         =   "Add"
            Height          =   255
            Left            =   120
            Top             =   600
            Width           =   1095
            TabIndex        =   24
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
         Begin VB.Label Label22 
            Caption         =   "Brushes"
            Height          =   255
            Left            =   480
            Top             =   360
            Width           =   735
            TabIndex        =   23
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
         Begin VB.Label Label23 
            Caption         =   "Total Polys"
            Height          =   255
            Left            =   120
            Top             =   1560
            Width           =   1095
            TabIndex        =   22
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
      Begin VB.CheckBox AutoBSP 
         Caption         =   "&Auto BSP"
         Height          =   255
         Left            =   120
         Top             =   4440
         Width           =   1575
         TabIndex        =   20
         Value           =   1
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
      Begin VB.Frame Frame5 
         Caption         =   "Lighting Stats"
         Height          =   2175
         Left            =   -74880
         Top             =   480
         Width           =   3375
         TabIndex        =   5
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.Label Label17 
            Caption         =   "Avg Size"
            Height          =   255
            Left            =   660
            Top             =   1080
            Width           =   735
            TabIndex        =   19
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
         Begin VB.Label Label16 
            Caption         =   "Max Size"
            Height          =   255
            Left            =   660
            Top             =   1320
            Width           =   735
            TabIndex        =   18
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
         Begin VB.Label Label15 
            Caption         =   "Texel coverage"
            Height          =   255
            Left            =   180
            Top             =   1560
            Width           =   1215
            TabIndex        =   17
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
         Begin VB.Label Label14 
            Caption         =   "Mesh Points"
            Height          =   255
            Left            =   300
            Top             =   840
            Width           =   1095
            TabIndex        =   16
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
         Begin VB.Label Label11 
            Caption         =   "Meshes"
            Height          =   255
            Left            =   660
            Top             =   600
            Width           =   735
            TabIndex        =   15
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
         Begin VB.Label LightMeshes 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   600
            Width           =   975
            TabIndex        =   14
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "Meshes"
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
         Begin VB.Label LightMeshPts 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   840
            Width           =   975
            TabIndex        =   13
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "MeshPts"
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
         Begin VB.Label LightAvgSize 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   1080
            Width           =   975
            TabIndex        =   12
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "AvgSize"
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
         Begin VB.Label LightMaxSize 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   1320
            Width           =   975
            TabIndex        =   11
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "MaxSize"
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
         Begin VB.Label LightCacheSize 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   1560
            Width           =   975
            TabIndex        =   10
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "CacheSize"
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
         Begin VB.Label Label24 
            Caption         =   "Lights"
            Height          =   255
            Left            =   420
            Top             =   360
            Width           =   975
            TabIndex        =   9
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
         Begin VB.Label Label25 
            Caption         =   "Square Meters"
            Height          =   255
            Left            =   300
            Top             =   1800
            Width           =   1095
            TabIndex        =   8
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
         Begin VB.Label LightMeters 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   1800
            Width           =   975
            TabIndex        =   7
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "Meters"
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
         Begin VB.Label LightCount 
            Caption         =   "?"
            Height          =   255
            Left            =   1500
            Top             =   360
            Width           =   975
            TabIndex        =   6
            LinkTopic       =   "UNREALSV|LIGHT"
            LinkItem        =   "Count"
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
      Begin VB.Frame Frame6 
         Caption         =   "Raytracing Options"
         Height          =   1095
         Left            =   -74880
         Top             =   2760
         Width           =   3375
         TabIndex        =   3
         BeginProperty Font 
            Name            =   "Arial"
            Size            =   12
            Charset         =   1
            Weight          =   700
            Underline       =   0   'False
            Italic          =   -1  'True
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CheckBox LightSel 
            Caption         =   "Apply selected lights and lights in selected zone descriptors only."
            Height          =   375
            Left            =   240
            Top             =   420
            Width           =   2775
            TabIndex        =   4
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
End
Attribute VB_Name = "frmRebuilder"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Dim m34 As Integer

Private Sub Backs_Change()
    pBacks.Caption = frmRebuilder_Proc17(Caption)
End Sub

Private Sub Balance_Change()
    BalanceValue.Caption = Trim(Str(Balance.Value))
End Sub

Private Sub Branches_Change()
    pBranches.Caption = frmRebuilder_Proc17(Caption)
End Sub

Private Sub Command1_Click()
    gUNMAIN_0.ServerExec "PATHS DEFINE"
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub UpdStats_Click()
    Select Case Tab1.Tab
    Case 0
        frmRebuilder_Proc15
    Case 1
        frmRebuilder_Proc14
    Case 2
        frmRebuilder_Proc16
    End Select
End Sub

Private Sub Coplanars_Change()
    pCoplanars.Caption = frmRebuilder_Proc17(Caption)
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "Rebuilder", 2
    frmRebuilder_Proc15
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Fronts_Change()
    pFronts.Caption = frmRebuilder_Proc17(Caption)
End Sub

Private Sub Go_Click()
    Select Case Tab1.Tab
    Case 0
        frmRebuilder_Proc12
    Case 1
        frmRebuilder_Proc11
    Case 2
        frmRebuilder_Proc13
    End Select
    Call Beep
End Sub

Private Sub frmRebuilder_Proc11()
    Dim Local88 As String
    Local88 = "BSP REBUILD"
    If Lame.Value Then
        Local88 = Local88 & " LAME"
    Else
        If Good.Value Then
            Local88 = Local88 & " GOOD"
        Else
            If Optimal.Value Then
                Local88 = Local88 & " OPTIMAL"
            End If
        End If
    End If
    Local88 = Local88 & " BALANCE=" & Trim(Str(Balance.Value))
    If BuildZones.Value Then
        Local88 = Local88 & " ZONES"
    End If
    If OptGeom.Value Then
        Local88 = Local88 & " OPTGEOM"
    End If
    gUNMAIN_0.BeginSlowTask "Rebuilding BSP"
    gUNMAIN_0.ServerExec Local88
    gUNMAIN_0.EndSlowTask
    If Tab1.Tab = 1 Then
        frmRebuilder_Proc19 1
    End If
    If AutoLights.Value Then
        frmRebuilder_Proc13
    End If
End Sub

Private Sub frmRebuilder_Proc12()
    Dim Unused88 As Long
    gUNMAIN_0.BeginSlowTask "Rebuilding Map"
    gUNMAIN_0.ServerExec "MAP REBUILD"
    gUNMAIN_0.EndSlowTask
    If Tab1.Tab = 0 Then
        frmRebuilder_Proc19 0
    End If
    If AutoBSP Then
        frmRebuilder_Proc11
    End If
End Sub

Private Sub frmRebuilder_Proc13()
    Dim Local88 As String
    Local88 = "LIGHT APPLY"
    Local88 = Local88 & " SELECTED=" & undefs_Proc21(LightSel.Value)
    gUNMAIN_0.BeginSlowTask "Illuminating world"
    gUNMAIN_0.ServerExec Local88
    gUNMAIN_0.EndSlowTask
    If Tab1.Tab = 2 Then
        frmRebuilder_Proc19 2
    End If
End Sub

Private Sub frmRebuilder_Proc14()
    EdPolys.Caption = gUNMAIN_0.ServerGetProp("BSP", "Polys")
    Nodes.Caption = gUNMAIN_0.ServerGetProp("BSP", "Nodes")
    MaxDepth.Caption = gUNMAIN_0.ServerGetProp("BSP", "MaxDepth")
    AvgDepth.Caption = gUNMAIN_0.ServerGetProp("BSP", "AvgDepth")
    Branches.Caption = gUNMAIN_0.ServerGetProp("BSP", "Branches")
    Coplanars.Caption = gUNMAIN_0.ServerGetProp("BSP", "Coplanars")
    Fronts.Caption = gUNMAIN_0.ServerGetProp("BSP", "Fronts")
    Backs.Caption = gUNMAIN_0.ServerGetProp("BSP", "Backs")
    Leaves.Caption = gUNMAIN_0.ServerGetProp("BSP", "Leaves")
    pLeaves.Caption = frmRebuilder_Proc17(Leaves.Caption)
    pBacks.Caption = frmRebuilder_Proc17(Backs.Caption)
    pFronts.Caption = frmRebuilder_Proc17(Fronts.Caption)
    pCoplanars.Caption = frmRebuilder_Proc17(Coplanars.Caption)
    pBranches.Caption = frmRebuilder_Proc17(Branches.Caption)
    If Val(EdPolys.Caption) = 0 Then
        Ratio.Caption = "0"
    Else
        Ratio.Caption = Trim(Str(Int(100 * Val(Nodes.Caption) / Val(EdPolys.Caption)) / 100))
    End If
End Sub

Private Sub frmRebuilder_Proc15()
    MapBrushes.Caption = gUNMAIN_0.ServerGetProp("Map", "Brushes")
    MapAdd.Caption = gUNMAIN_0.ServerGetProp("Map", "Add")
    MapSubtract.Caption = gUNMAIN_0.ServerGetProp("Map", "Subtract")
    MapSpecial.Caption = gUNMAIN_0.ServerGetProp("Map", "Special")
    MapAvgPolys.Caption = gUNMAIN_0.ServerGetProp("Map", "AvgPolys")
    MapTotalPolys.Caption = gUNMAIN_0.ServerGetProp("Map", "TotalPolys")
    MapPoints.Caption = gUNMAIN_0.ServerGetProp("Map", "Points")
    MapVectors.Caption = gUNMAIN_0.ServerGetProp("Map", "Vectors")
    MapSides.Caption = gUNMAIN_0.ServerGetProp("Map", "Sides")
    MapBounds.Caption = gUNMAIN_0.ServerGetProp("Map", "Bounds")
    MapZones.Caption = gUNMAIN_0.ServerGetProp("Map", "Zones")
End Sub

Private Sub frmRebuilder_Proc16()
    LightCount.Caption = gUNMAIN_0.ServerGetProp("Light", "Count")
    LightMeshes.Caption = gUNMAIN_0.ServerGetProp("Light", "Meshes")
    LightMeshPts.Caption = gUNMAIN_0.ServerGetProp("Light", "MeshPts")
    LightCacheSize.Caption = gUNMAIN_0.ServerGetProp("Light", "CacheSize")
    LightAvgSize.Caption = gUNMAIN_0.ServerGetProp("Light", "AvgSize")
    LightMaxSize.Caption = gUNMAIN_0.ServerGetProp("Light", "MaxSize")
    LightMeters.Caption = gUNMAIN_0.ServerGetProp("Light", "Meters")
End Sub

Private Function frmRebuilder_Proc17(ByVal Arg1 As String) As String
    If Val(Nodes.Caption) = 0 Then
        frmRebuilder_Proc17 = "(0%)"
    Else
        frmRebuilder_Proc17 = "(" & Trim(Str(Int(100 * Val(Arg1) / Val(Nodes.Caption)))) & "%)"
    End If
End Function

Private Sub frmRebuilder_Proc18(Arg1 As Integer)
    Select Case Arg1
    Case 0
        Go.Caption = "&Rebuild Geometry"
    Case 1
        Go.Caption = "&Rebuild BSP"
    Case 2
        Go.Caption = "&Apply Lights"
    End Select
End Sub

Private Sub frmRebuilder_Proc19(Arg1 As Integer)
    If m34 = 0 Then
        m34 = 1
        Select Case Arg1
        Case 0
            frmRebuilder_Proc15
        Case 1
            frmRebuilder_Proc14
        Case 2
            frmRebuilder_Proc16
        End Select
        If Tab1.Tab <> Arg1 Then
            Tab1.Tab = Arg1
        End If
        frmRebuilder_Proc18 (Arg1)
        m34 = 0
    End If
End Sub

Private Sub Tab1_Click(PreviousTab As Integer)
    frmRebuilder_Proc19 (Tab1.Tab)
End Sub

