VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Begin VB.Form frmParSolSpiralStair 
   Caption         =   "Build a Spiral Stair"
   ForeColor       =   &H00C0C0C0&
   BorderStyle     =   4
   Icon            =   "frmParSolSpiralStair.frx":0000
   LinkTopic       =   "Form4"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ControlBox      =   0   'False
   MDIChild        =   -1  'True
   ClipControls    =   0   'False
   HelpContextID   =   155
   ClientHeight    =   7470
   ClientLeft      =   6180
   ClientTop       =   1170
   ClientWidth     =   3015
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
   Begin VB.PictureBox Picture1 
      Height          =   7692
      Left            =   0
      Top             =   0
      Width           =   3012
      TabIndex        =   19
      Begin VB.CheckBox chkAlignSide 
         Caption         =   "Align to Side"
         Height          =   252
         Left            =   240
         Top             =   3240
         Width           =   1332
         TabIndex        =   18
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
      Begin VB.CommandButton Help 
         Caption         =   "&Help"
         BackColor       =   &H00C0C0C0&
         Height          =   375
         Left            =   1080
         Top             =   6960
         Width           =   855
         TabIndex        =   9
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
      End
      Begin VB.CommandButton Build 
         Caption         =   "&Build"
         Height          =   375
         Left            =   120
         Top             =   6960
         Width           =   855
         TabIndex        =   8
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
      End
      Begin VB.CommandButton Command2 
         Caption         =   "&Close"
         Height          =   375
         Left            =   2040
         Top             =   6960
         Width           =   855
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
      Begin VB.CommandButton CalcTotalHeight 
         Caption         =   "Calc"
         Height          =   255
         Left            =   48
         Top             =   5460
         Width           =   495
         TabIndex        =   24
         TabStop         =   0   'False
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
      Begin VB.TextBox txtGroup 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   5880
         Width           =   1455
         Text            =   "Spiral"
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
      Begin VB.TextBox txtStepThickness 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   4680
         Width           =   1455
         Text            =   "32"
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
      Begin VB.TextBox txtStepHeight 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   4440
         Width           =   1455
         Text            =   "16"
         TabIndex        =   3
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
      Begin VB.TextBox txtOuterWallRadius 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   4080
         Width           =   1455
         Text            =   "256"
         TabIndex        =   2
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
      Begin VB.TextBox txtOuterSRad 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   3840
         Width           =   1455
         Text            =   "256-16"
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
      End
      Begin VB.TextBox txtInnerSRad 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   3600
         Width           =   1455
         Text            =   "64"
         TabIndex        =   0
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
      Begin VB.TextBox txtNumSteps 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   5280
         Width           =   1455
         Text            =   "8"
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
      Begin VB.TextBox txtCycleNum 
         BackColor       =   &H00FFFFFF&
         ForeColor       =   &H00000000&
         Height          =   285
         Left            =   1560
         Top             =   5040
         Width           =   1455
         Text            =   "8"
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
      Begin VB.Frame Frame1 
         Caption         =   "Fill"
         Height          =   855
         Left            =   1815
         Top             =   390
         Width           =   1095
         TabIndex        =   23
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.CheckBox chkIntFill 
            Caption         =   "Interrior"
            Height          =   255
            Left            =   120
            Top             =   240
            Width           =   855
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
         Begin VB.CheckBox chkExtFill 
            Caption         =   "Exterior"
            Height          =   255
            Left            =   120
            Top             =   480
            Width           =   855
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
      End
      Begin VB.Frame Frame2 
         Caption         =   "Ceiling"
         Height          =   855
         Left            =   1815
         Top             =   2310
         Width           =   1095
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
         Begin VB.OptionButton optCeilingStepped 
            Caption         =   "Steps"
            Height          =   255
            Left            =   120
            Top             =   240
            Width           =   855
            TabIndex        =   16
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
         Begin VB.OptionButton optCeilingSloped 
            Caption         =   "Sloped"
            Height          =   255
            Left            =   120
            Top             =   480
            Width           =   855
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
         End
      End
      Begin VB.Frame Frame3 
         Caption         =   "Surface"
         Height          =   855
         Left            =   1815
         Top             =   1350
         Width           =   1095
         TabIndex        =   21
         BeginProperty Font 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   1
            Weight          =   400
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         Begin VB.OptionButton optSurfaceStepped 
            Caption         =   "Steps"
            Height          =   255
            Left            =   120
            Top             =   240
            Width           =   855
            TabIndex        =   14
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
         Begin VB.OptionButton optSurfaceSloped 
            Caption         =   "Sloped"
            Height          =   255
            Left            =   120
            Top             =   480
            Width           =   855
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
         End
      End
      Begin VB.CheckBox chkClockwise 
         Caption         =   "Clockwise"
         Height          =   372
         Left            =   1935
         Top             =   30
         Width           =   1212
         TabIndex        =   11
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
      Begin Threed.SSPanel SSPanel1 
         Height          =   3135
         Left            =   15
         Top             =   30
         Width           =   1695
         TabIndex        =   20
         _Version        =   65536
         _ExtentX        =   2990
         _ExtentY        =   5530
         _StockProps     =   15
         ForeColor       =   12632256
         BackColor       =   12632256
         BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
            Name            =   "MS Sans Serif"
            Size            =   8.25
            Charset         =   0
            Weight          =   700
            Underline       =   0   'False
            Italic          =   0   'False
            Strikethrough   =   0   'False
         EndProperty
         BevelInner      =   1
         Begin VB.Image Image4 
            Picture         =   "frmParSolSpiralStair.frx":0004
            Height          =   480
            Left            =   360
            Top             =   840
            Width           =   480
            Appearance      =   0
         End
         Begin VB.Image Image3 
            Height          =   384
            Left            =   840
            Top             =   960
            Width           =   384
            Appearance      =   0
         End
         Begin VB.Image Image2 
            Height          =   384
            Left            =   960
            Top             =   360
            Width           =   384
            Appearance      =   0
         End
         Begin VB.Image Image1 
            Height          =   384
            Left            =   360
            Top             =   240
            Width           =   384
            Appearance      =   0
         End
         Begin VB.Shape Shape1 
            BackColor       =   &H00C0C0C0&
            BorderColor     =   &H0000FFFF&
            Height          =   495
            Left            =   600
            Top             =   600
            Width           =   495
            Shape           =   3
            FillColor       =   &H0000FFFF&
            BackStyle       =   1
            FillStyle       =   5
         End
         Begin VB.Line Line7 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   840
            X2              =   1440
            Y2              =   840
         End
         Begin VB.Line Line54 
            BorderColor     =   &H0000FFFF&
            X1              =   840
            Y1              =   2520
            X2              =   600
            Y2              =   2640
         End
         Begin VB.Line Line53 
            BorderColor     =   &H0000FFFF&
            X1              =   840
            Y1              =   2160
            X2              =   1080
            Y2              =   2040
         End
         Begin VB.Line Line52 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2400
            X2              =   840
            Y2              =   2520
         End
         Begin VB.Line Line51 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2400
            X2              =   1080
            Y2              =   2280
         End
         Begin VB.Line Line50 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2280
            X2              =   840
            Y2              =   2160
         End
         Begin VB.Line Line49 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2760
            X2              =   1080
            Y2              =   3000
         End
         Begin VB.Line Line48 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2640
            X2              =   1080
            Y2              =   2760
         End
         Begin VB.Line Line47 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2400
            X2              =   1080
            Y2              =   2640
         End
         Begin VB.Line Line46 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2040
            X2              =   1080
            Y2              =   2280
         End
         Begin VB.Line Line45 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   1920
            X2              =   1080
            Y2              =   2040
         End
         Begin VB.Line Line44 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   1680
            X2              =   1080
            Y2              =   1920
         End
         Begin VB.Line Line43 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2760
            X2              =   1080
            Y2              =   2640
         End
         Begin VB.Line Line42 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2400
            X2              =   600
            Y2              =   2280
         End
         Begin VB.Line Line41 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2040
            X2              =   1080
            Y2              =   1920
         End
         Begin VB.Line Line40 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   3000
            X2              =   1560
            Y2              =   3000
         End
         Begin VB.Line Line39 
            BorderColor     =   &H0000FFFF&
            X1              =   120
            Y1              =   1680
            X2              =   240
            Y2              =   1680
         End
         Begin VB.Line Line38 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2760
            X2              =   1440
            Y2              =   3000
         End
         Begin VB.Line Line37 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2040
            X2              =   1440
            Y2              =   2280
         End
         Begin VB.Line Line36 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2400
            X2              =   240
            Y2              =   2640
         End
         Begin VB.Line Line35 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   1680
            X2              =   240
            Y2              =   1920
         End
         Begin VB.Line Line34 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2760
            X2              =   1080
            Y2              =   3000
         End
         Begin VB.Line Line33 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2040
            X2              =   1080
            Y2              =   2280
         End
         Begin VB.Line Line31 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2400
            X2              =   600
            Y2              =   2640
         End
         Begin VB.Line Line32 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2280
            X2              =   1440
            Y2              =   2520
         End
         Begin VB.Line Line30 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2280
            X2              =   1080
            Y2              =   2400
         End
         Begin VB.Line Line29 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2760
            X2              =   1440
            Y2              =   2760
         End
         Begin VB.Line Line28 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2760
            X2              =   1440
            Y2              =   2520
         End
         Begin VB.Line Line27 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   2280
            X2              =   1080
            Y2              =   2280
         End
         Begin VB.Line Line26 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2280
            X2              =   1080
            Y2              =   2760
         End
         Begin VB.Line Line25 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   3000
            X2              =   1440
            Y2              =   3000
         End
         Begin VB.Line Line24 
            BorderColor     =   &H0000FFFF&
            X1              =   1560
            Y1              =   3000
            X2              =   1560
            Y2              =   1680
         End
         Begin VB.Line Line23 
            BorderColor     =   &H0000FFFF&
            X1              =   1560
            Y1              =   1680
            X2              =   1440
            Y2              =   1680
         End
         Begin VB.Line Line22 
            BorderColor     =   &H0000FFFF&
            X1              =   1440
            Y1              =   1680
            X2              =   1440
            Y2              =   2040
         End
         Begin VB.Line Line21 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   2040
            X2              =   1440
            Y2              =   2040
         End
         Begin VB.Line Line20 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   1680
            X2              =   1080
            Y2              =   2040
         End
         Begin VB.Line Line19 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   3000
            X2              =   600
            Y2              =   3000
         End
         Begin VB.Line Line18 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2640
            X2              =   600
            Y2              =   3000
         End
         Begin VB.Line Line17 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   1680
            X2              =   600
            Y2              =   1680
         End
         Begin VB.Line Line16 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   1920
            X2              =   600
            Y2              =   1680
         End
         Begin VB.Line Line15 
            BorderColor     =   &H0000FFFF&
            X1              =   1080
            Y1              =   1680
            X2              =   600
            Y2              =   1680
         End
         Begin VB.Line Line14 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   1920
            X2              =   240
            Y2              =   2160
         End
         Begin VB.Line Line13 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   1920
            X2              =   600
            Y2              =   1920
         End
         Begin VB.Line Line12 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2160
            X2              =   240
            Y2              =   2400
         End
         Begin VB.Line Line11 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   1920
            X2              =   600
            Y2              =   2400
         End
         Begin VB.Line Line10 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2400
            X2              =   600
            Y2              =   2400
         End
         Begin VB.Line Line9 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   1920
            X2              =   600
            Y2              =   2040
         End
         Begin VB.Line Line6 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2640
            X2              =   240
            Y2              =   2880
         End
         Begin VB.Line Line5 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2640
            X2              =   600
            Y2              =   2760
         End
         Begin VB.Line Line4 
            BorderColor     =   &H0000FFFF&
            X1              =   600
            Y1              =   2640
            X2              =   240
            Y2              =   2640
         End
         Begin VB.Line Line3 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   2880
            X2              =   240
            Y2              =   3000
         End
         Begin VB.Line Line2 
            BorderColor     =   &H0000FFFF&
            X1              =   240
            Y1              =   3000
            X2              =   120
            Y2              =   3000
         End
         Begin VB.Line Line1 
            BorderColor     =   &H0000FFFF&
            X1              =   120
            Y1              =   1680
            X2              =   120
            Y2              =   3000
         End
         Begin VB.Line Line8 
            BorderColor     =   &H0000FFFF&
            X1              =   840
            Y1              =   240
            X2              =   840
            Y2              =   1440
         End
         Begin VB.Image Image7 
            Height          =   384
            Left            =   372
            Top             =   948
            Width           =   384
            Visible         =   0   'False
            Appearance      =   0
         End
         Begin VB.Image Image6 
            Height          =   384
            Left            =   960
            Top             =   840
            Width           =   384
            Visible         =   0   'False
            Appearance      =   0
         End
         Begin VB.Image Image5 
            Height          =   384
            Left            =   840
            Top             =   240
            Width           =   384
            Visible         =   0   'False
            Appearance      =   0
         End
         Begin VB.Image Image8 
            Height          =   384
            Left            =   240
            Top             =   360
            Width           =   384
            Visible         =   0   'False
            Appearance      =   0
         End
         Begin VB.Shape Shape2 
            BackColor       =   &H00C0C0C0&
            BorderColor     =   &H0000FFFF&
            Height          =   1455
            Left            =   240
            Top             =   120
            Width           =   1215
            Shape           =   3
            FillColor       =   &H00C0C0C0&
            FillStyle       =   0
         End
         Begin VB.Shape Shape3 
            BackColor       =   &H00808080&
            BorderColor     =   &H0000FFFF&
            Height          =   1695
            Left            =   120
            Top             =   0
            Width           =   1455
            Shape           =   3
            FillColor       =   &H0000C0C0&
            FillStyle       =   4
         End
      End
      Begin VB.Label txtTotalHeight 
         Caption         =   "--"
         Height          =   252
         Left            =   1560
         Top             =   5592
         Width           =   1212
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
      Begin VB.Label Label7 
         Caption         =   "Total Height"
         Height          =   252
         Left            =   480
         Top             =   5592
         Width           =   972
         TabIndex        =   35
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
      Begin VB.Label Trigger 
         Caption         =   "Trigger"
         BackColor       =   &H80000005&
         ForeColor       =   &H80000008&
         Height          =   252
         Left            =   2160
         Top             =   6600
         Width           =   612
         Visible         =   0   'False
         TabIndex        =   34
         Appearance      =   0
      End
      Begin VB.Label Label12 
         Caption         =   "Group Name"
         Height          =   252
         Left            =   480
         Top             =   5880
         Width           =   972
         TabIndex        =   33
         Alignment       =   1
         BackStyle       =   0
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
         Caption         =   "Step Thickness"
         Height          =   252
         Left            =   240
         Top             =   4680
         Width           =   1212
         TabIndex        =   32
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
         Caption         =   "Item Names are: Step, Rise, Ceiling, CenterPost, Inner, Outer,Top, Base, OuterInt."
         Height          =   612
         Left            =   120
         Top             =   6240
         Width           =   2652
         TabIndex        =   31
         BackStyle       =   0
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
         Caption         =   "Step Height"
         Height          =   252
         Left            =   600
         Top             =   4440
         Width           =   852
         TabIndex        =   30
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
         Caption         =   "Outer Wall Radius"
         Height          =   252
         Left            =   120
         Top             =   4080
         Width           =   1332
         TabIndex        =   29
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
         Caption         =   "Outer Stair Radius"
         Height          =   252
         Left            =   120
         Top             =   3840
         Width           =   1332
         TabIndex        =   28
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
         Caption         =   "Inner Stair Radius"
         Height          =   252
         Left            =   120
         Top             =   3600
         Width           =   1332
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
      Begin VB.Label Label2 
         Caption         =   "Total steps"
         Height          =   252
         Left            =   480
         Top             =   5280
         Width           =   972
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
      Begin VB.Label Label1 
         Caption         =   "Steps per full circle"
         Height          =   252
         Left            =   0
         Top             =   5040
         Width           =   1452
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
   End
End
Attribute VB_Name = "frmParSolSpiralStair"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Build_Click()
    Dim Local94F As Variant
    Dim LocalA4P As Variant
    Dim LocalB4 As Variant
    Dim LocalC4B As Variant
    Dim LocalC6 As Integer
    Dim LocalC8 As Integer
    Dim LocalCCC As String
    Dim LocalDCH As Variant
    Dim LocalEC As Variant
    Dim LocalFCF As Variant
    Dim Local10CK As Variant
    Dim Local11C As Variant
    Dim Local12CC As Variant
    Dim Local12E As Integer
    Dim Local138 As Double
    Dim Local13A As Integer
    Dim Local13C As Integer
    Dim Local14CH As Variant
    Dim Local150 As Single
    Dim Local154 As Single
    Dim Local158 As Single
    Dim Local15C As Single
    Dim Local160 As Single
    Dim Local164 As Single
    Dim Local166 As Integer
    Dim Local168 As Integer
    Dim Local16A As Integer
    Dim Local16C As Integer
    Dim Local17CG As Variant
    Dim Local18CN As Variant
    Dim Local19CL As Variant
    Dim Local1ACM As Variant
    Dim Local1AE As Integer
    Dim Local1B0 As Integer
    Dim Local1B2 As Integer
    Dim Local1B4 As Integer
    Dim Local1B6 As Integer
    Static Static0(1 To 4) As Integer
    Static Static18(1 To 3) As Integer
    Call undefs_Proc22("SpiralStair")
    If Not undefs_Proc29((txtOuterSRad.Text), Local138) Then
        Exit Sub
    End If
    Local94F = Int(Local138)
    If Not undefs_Proc29((txtInnerSRad.Text), Local138) Then
        Exit Sub
    End If
    LocalA4P = Int(Local138)
    If Not undefs_Proc29((txtStepHeight.Text), Local138) Then
        Exit Sub
    End If
    LocalB4 = Int(Local138)
    If Not undefs_Proc29((txtStepThickness.Text), Local138) Then
        Exit Sub
    End If
    LocalC4B = Int(Local138)
    If Not undefs_Proc29((txtOuterWallRadius.Text), Local138) Then
        Exit Sub
    End If
    Local1B4 = Int(Local138)
    If Not undefs_Proc29((txtNumSteps.Text), Local138) Then
        Exit Sub
    End If
    LocalC6 = Int(Local138)
    If Not undefs_Proc29((txtCycleNum.Text), Local138) Then
        Exit Sub
    End If
    LocalC8 = Int(Local138)
    CalcTotalHeight_Click
    If Not undefs_Proc29((txtTotalHeight.Caption), Local138) Then
        Exit Sub
    End If
    Local1B2 = Int(Local138)
    LocalCCC = UCase$(txtGroup.Text)
    Local17CG = optCeilingSloped.Value
    Local18CN = optCeilingStepped.Value
    Local19CL = optSurfaceSloped.Value
    Local1ACM = optSurfaceStepped.Value
    Local1AE = chkIntFill.Value
    Local1B0 = chkExtFill.Value
    Local13C = chkClockwise.Value
    MousePointer = 11
    If Local17CG And LocalC4B < LocalB4 Then
        Call MsgBox("Step Thickness must be Equal to or Greater than the Step Height for Sloped Ceiling.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If Local18CN And Local19CL Then
        Call MsgBox("You Cannot have a Sloped Step with a Stepped Ceiling.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If LocalA4P >= Local94F Then
        Call MsgBox("The InnerStair Radius must be Greater than the Outer Stair Radius.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If Local1B0 And Local94F >= Local1B4 Then
        Call MsgBox("The Outer Wall Radius must be Greater than the Outer Stair Radius.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If Local94F <= 0 Or LocalA4P <= 0 Or LocalC4B <= 0 Or LocalB4 <= 0 Or Local1B4 <= 0 Or LocalC6 <= 0 Then
        Call MsgBox("You must use Positive non-zero values.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If LocalC8 < 3 Then
        Call MsgBox("You must have at least 3 Steps per 360 degrees.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If Local17CG And LocalB4 > LocalC4B Then
        Call MsgBox("The Step Thickness must be Greater than the Step Height for Sloped Ceilings.", 0&)
        MousePointer = 0
        Exit Sub
    End If
    If LocalC8 * LocalB4 < 48 And LocalC6 >= LocalC8 Then
        Call MsgBox("Normal People will BUMP their heads on the steps above!", 0&)
    End If
    Local1B6 = 0
    Local12E = 0
    Local14CH = 4 * Atn(1)
    If Local13C = 1 Then
        LocalEC = 2 * Local14CH / LocalC8
    Else
        LocalEC = -2 * Local14CH / LocalC8
    End If
    Local10CK = LocalEC / 2
    LocalDCH = Local10CK
    Local11C = LocalEC / 2
    If Me.chkAlignSide.Value = 1 Then
        LocalA4P = 1 / (Cos(Local11C) / LocalA4P)
        Local94F = 1 / (Cos(Local11C) / Local94F)
        Local1B4 = 1 / (Cos(Local11C) / Local1B4)
    End If
    If Local13C = 1 Then
        Static0(1&) = 1
        Static0(2&) = 2
        Static0(3&) = 3
        Static0(4&) = 4
        Static18(1&) = 1
        Static18(2&) = 2
        Static18(3&) = 3
    Else
        Static0(1&) = 4
        Static0(2&) = 3
        Static0(3&) = 2
        Static0(4&) = 1
        Static18(1&) = 3
        Static18(2&) = 2
        Static18(3&) = 1
    End If
    Local150 = 0
    Local154 = 0
    Local158 = -(LocalC6 * LocalB4 / 2)
    If Local1ACM And Local18CN Then
        LocalDCH = Local10CK
        For Local12CC = 1 To LocalC6
            If Local12CC Mod LocalC8 <> 0 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Step"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = 4
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalFCF)
            Local154 = LocalA4P * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1ACM = True Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Step"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC Mod LocalC8 <> 0 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158 + LocalC4B)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
            Local150 = LocalA4P * Cos(LocalFCF)
            Local154 = LocalA4P * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158 + LocalC4B)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1ACM And Local18CN Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If Local12CC Mod LocalC8 <> 0 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            If Local12CC > 1 And LocalB4 < LocalC4B Then
                Local160 = Local158 + (LocalC4B - LocalB4)
            Else
                Local160 = Local158
            End If
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Rise"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = 4
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local160)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local160)
            If Local12CC < LocalC6 And LocalB4 < LocalC4B Then
                Local164 = Local158 + LocalB4
            Else
                Local164 = Local158 + LocalC4B
            End If
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Rise"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = 4
            Local150 = LocalA4P * Cos(LocalFCF)
            Local154 = LocalA4P * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalFCF)
            Local154 = LocalA4P * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local164)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local164)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local19CL = True And Local17CG = True Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If Local12CC = 1 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Rise"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            End If
            If Local12CC = LocalC6 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Rise"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
    End If
    If Local17CG = True And Local19CL = False Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If LocalC4B = LocalB4 Or Local12CC = 1 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Rise"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            End If
            If LocalC4B > LocalB4 And Local12CC > 1 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Rise"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158 + (LocalC4B - LocalB4))
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158 + (LocalC4B - LocalB4))
            End If
            If Local12CC = LocalC6 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Rise"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
    End If
    If Local17CG = True And Local19CL = False Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If Local12CC < LocalC6 And LocalB4 = LocalC4B And Local1B0 = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158 + LocalB4 - LocalC4B)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158 + LocalB4)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158 + LocalB4)
            End If
            If Local12CC < LocalC6 And LocalC4B > LocalB4 And Local1B0 = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalB4)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalB4 + (LocalC4B - LocalB4))
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local12CC = LocalC6 And Local1B0 = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local12CC < LocalC6 And LocalB4 = LocalC4B And Local1AE = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158 + LocalB4 - LocalC4B)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158 + LocalB4)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158 + LocalB4)
            End If
            If Local12CC < LocalC6 And LocalC4B > LocalB4 And Local1AE = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalB4)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalB4 + (LocalC4B - LocalB4))
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local12CC = LocalC6 And Local1AE = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
    End If
    If Local1ACM And Local18CN Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If Local12CC Mod LocalC8 <> 0 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            If Local1AE = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalFCF)
                Local154 = LocalA4P * Sin(LocalFCF)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalFCF)
                Local154 = LocalA4P * Sin(LocalFCF)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158 + LocalC4B)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local1B0 = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 4
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalFCF)
                Local154 = Local94F * Sin(LocalFCF)
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalFCF)
                Local154 = Local94F * Sin(LocalFCF)
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158 + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
            Local158 = Local158 + LocalB4
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local17CG = True Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Ceiling"
            gundefs_4.F0(Local12E).F30 = 3
            If Local12CC < LocalC6 Then
                Local15C = Local158 + LocalB4
            Else
                Local15C = Local158
            End If
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local15C)
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Ceiling"
            gundefs_4.F0(Local12E).F30 = 3
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
            Local158 = Local158 + LocalB4
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
    End If
    If Local19CL = True Then
        Local158 = -(LocalC6 * LocalB4 / 2) + LocalC4B
        LocalDCH = Local10CK
        For Local12CC = 1 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Step"
            gundefs_4.F0(Local12E).F30 = 3
            If Local12CC < LocalC6 Then
                Local15C = Local158 + LocalB4
            Else
                Local15C = Local158
            End If
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local15C)
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Step"
            gundefs_4.F0(Local12E).F30 = 3
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
            Local158 = Local158 + LocalB4
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
    End If
    If Local19CL = True And Local17CG = True Then
        LocalDCH = Local10CK
        Local158 = -(LocalC6 * LocalB4 / 2)
        For Local12CC = 1 To LocalC6
            If Local12CC < LocalC6 Then
                Local15C = Local158 + LocalB4
            Else
                Local15C = Local158
            End If
            If Local1AE = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local15C + LocalC4B)
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Inner"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C + LocalC4B)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158 + LocalC4B)
            End If
            If Local1B0 = 0 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local15C + LocalC4B)
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Outer"
                gundefs_4.FD7B4 = Local12E
                gundefs_4.F0(Local12E).F30 = 3
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local15C + LocalC4B)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158 + LocalC4B)
            End If
            LocalDCH = LocalDCH + LocalEC
            Local158 = Local158 + LocalB4
        Next Local12CC
    End If
    If Local1AE = 1 And Local18CN = True Then
        LocalDCH = Local10CK + LocalEC
        Local13A = 0
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "CenterPost"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "CenterPost"
            gundefs_4.F0(Local12E).F30 = 4
            Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
            If Local160 < -LocalC6 * LocalB4 / 2 Then
                Local160 = -LocalC6 * LocalB4 / 2
            End If
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1B0 = 1 And Local18CN = True Then
        LocalDCH = Local10CK + LocalEC
        Local13A = 0
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "OuterInt"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "OuterInt"
            gundefs_4.F0(Local12E).F30 = 4
            Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
            If Local160 < -LocalC6 * LocalB4 / 2 Then
                Local160 = -LocalC6 * LocalB4 / 2
            End If
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1AE = 1 And Local17CG = True And Local19CL = False Then
        LocalDCH = Local10CK
        Local13A = 0
        Local160 = -LocalC6 * LocalB4 / 2
        Local164 = -LocalC6 * LocalB4 / 2 + LocalB4
        Local12E = Local12E + 1
        Call undefs_Proc1((Local12E))
        gundefs_4.F0(Local12E).FD4 = LocalCCC
        gundefs_4.F0(Local12E).FD8 = "CenterPost"
        gundefs_4.F0(Local12E).F30 = 3
        Local150 = LocalA4P * Cos(LocalDCH)
        Local154 = LocalA4P * Sin(LocalDCH)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
        Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
        Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
        Local158 = Local164
        Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
        Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
        Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
        LocalDCH = LocalDCH + LocalEC
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "CenterPost"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            If Local12CC < LocalC6 Then
                Local158 = Local164 + LocalB4
            Else
                Local158 = Local164
            End If
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "CenterPost"
            gundefs_4.F0(Local12E).F30 = 4
            Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
            If Local160 < -LocalC6 * LocalB4 / 2 Then
                Local160 = -LocalC6 * LocalB4 / 2
            End If
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1AE = 1 And Local19CL And Local17CG Then
        LocalDCH = Local10CK
        Local13A = 0
        Local160 = -LocalC6 * LocalB4 / 2
        Local164 = -LocalC6 * LocalB4 / 2 + LocalB4
        Local12E = Local12E + 1
        Call undefs_Proc1((Local12E))
        gundefs_4.F0(Local12E).FD4 = LocalCCC
        gundefs_4.F0(Local12E).FD8 = "CenterPost"
        gundefs_4.F0(Local12E).F30 = 3
        Local150 = LocalA4P * Cos(LocalDCH)
        Local154 = LocalA4P * Sin(LocalDCH)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
        Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
        Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
        Local158 = Local164
        Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
        Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
        Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
        LocalDCH = LocalDCH + LocalEC
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "CenterPost"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH)
            Local154 = LocalA4P * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            If Local12CC < LocalC6 Then
                Local158 = Local164 + LocalB4
            Else
                Local158 = Local164
            End If
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
            Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
            If Local12CC <= LocalC8 Then
                Local158 = Local160
            Else
                Local158 = Local160 + LocalB4
            End If
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            If Local12CC < Local166 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "CenterPost"
                gundefs_4.F0(Local12E).F30 = 4
                Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
                Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
                If Local160 < -LocalC6 * LocalB4 / 2 Then
                    Local160 = -LocalC6 * LocalB4 / 2
                End If
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Local158 = Local160
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Local158 = Local160 + LocalB4
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            End If
            If Local12CC = Local166 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "CenterPost"
                gundefs_4.F0(Local12E).F30 = 3
                Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
                Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
                If Local160 < -LocalC6 * LocalB4 / 2 Then
                    Local160 = -LocalC6 * LocalB4 / 2
                End If
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Local158 = Local160
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
                Local150 = LocalA4P * Cos(LocalDCH + LocalEC)
                Local154 = LocalA4P * Sin(LocalDCH + LocalEC)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1B0 = 1 And Local17CG = True And Local19CL = False Then
        LocalDCH = Local10CK
        Local13A = 0
        Local160 = -LocalC6 * LocalB4 / 2
        Local164 = -LocalC6 * LocalB4 / 2 + LocalB4
        Local12E = Local12E + 1
        Call undefs_Proc1((Local12E))
        gundefs_4.F0(Local12E).FD4 = LocalCCC
        gundefs_4.F0(Local12E).FD8 = "OuterInt"
        gundefs_4.F0(Local12E).F30 = 3
        Local150 = Local94F * Cos(LocalDCH)
        Local154 = Local94F * Sin(LocalDCH)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
        Local150 = Local94F * Cos(LocalDCH + LocalEC)
        Local154 = Local94F * Sin(LocalDCH + LocalEC)
        Local158 = Local164
        Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
        Local150 = Local94F * Cos(LocalDCH + LocalEC)
        Local154 = Local94F * Sin(LocalDCH + LocalEC)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
        LocalDCH = LocalDCH + LocalEC
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "OuterInt"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            If Local12CC < LocalC6 Then
                Local158 = Local164 + LocalB4
            Else
                Local158 = Local164
            End If
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "OuterInt"
            gundefs_4.F0(Local12E).F30 = 4
            Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
            If Local160 < -LocalC6 * LocalB4 / 2 Then
                Local160 = -LocalC6 * LocalB4 / 2
            End If
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1B0 = 1 And Local19CL And Local17CG Then
        LocalDCH = Local10CK
        Local13A = 0
        Local160 = -LocalC6 * LocalB4 / 2
        Local164 = -LocalC6 * LocalB4 / 2 + LocalB4
        Local12E = Local12E + 1
        Call undefs_Proc1((Local12E))
        gundefs_4.F0(Local12E).FD4 = LocalCCC
        gundefs_4.F0(Local12E).FD8 = "OuterInt"
        gundefs_4.F0(Local12E).F30 = 3
        Local150 = Local94F * Cos(LocalDCH)
        Local154 = Local94F * Sin(LocalDCH)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
        Local150 = Local94F * Cos(LocalDCH + LocalEC)
        Local154 = Local94F * Sin(LocalDCH + LocalEC)
        Local158 = Local164
        Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
        Local150 = Local94F * Cos(LocalDCH + LocalEC)
        Local154 = Local94F * Sin(LocalDCH + LocalEC)
        Local158 = Local160
        Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
        LocalDCH = LocalDCH + LocalEC
        For Local12CC = 2 To LocalC6
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "OuterInt"
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC <= LocalC8 Then
                Local160 = -LocalC6 * LocalB4 / 2
            Else
                Local160 = -LocalC6 * LocalB4 / 2 + (Local12CC - LocalC8) * LocalB4 - (LocalB4 - LocalC4B)
            End If
            Local164 = -(LocalC6 * LocalB4 / 2) + LocalB4 * (Local12CC - 1)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local160
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Local158 = Local164
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            If Local12CC < LocalC6 Then
                Local158 = Local164 + LocalB4
            Else
                Local158 = Local164
            End If
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH + LocalEC)
            Local154 = Local94F * Sin(LocalDCH + LocalEC)
            If Local12CC <= LocalC8 Then
                Local158 = Local160
            Else
                Local158 = Local160 + LocalB4
            End If
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        Local166 = LocalC8 - 1
        For Local12CC = 1 To Local166
            If Local12CC < Local166 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "OuterInt"
                gundefs_4.F0(Local12E).F30 = 4
                Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
                Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
                If Local160 < -LocalC6 * LocalB4 / 2 Then
                    Local160 = -LocalC6 * LocalB4 / 2
                End If
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Local158 = Local160
                Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Local158 = Local160 + LocalB4
                Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            End If
            If Local12CC = Local166 Then
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "OuterInt"
                gundefs_4.F0(Local12E).F30 = 3
                Local164 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
                Local160 = Local164 - (Local166 - Local12CC + 1) * LocalB4
                If Local160 < -LocalC6 * LocalB4 / 2 Then
                    Local160 = -LocalC6 * LocalB4 / 2
                End If
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Local158 = Local160
                Call undefs_Proc9(Local12E, Static18(1&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH)
                Local154 = Local94F * Sin(LocalDCH)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static18(2&), Local150, Local154, Local158)
                Local150 = Local94F * Cos(LocalDCH + LocalEC)
                Local154 = Local94F * Sin(LocalDCH + LocalEC)
                Local158 = Local164
                Call undefs_Proc9(Local12E, Static18(3&), Local150, Local154, Local158)
            End If
            If Local12CC Mod LocalC8 <> 0 Then
                LocalDCH = LocalDCH + LocalEC
            Else
                LocalDCH = Local10CK
            End If
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1AE = 1 Then
        Local158 = -LocalC6 * LocalB4 / 2
        If LocalC8 > 12 Then
            LocalDCH = Local10CK
            Local168 = LocalC8
            Local16C = 6
            Do While Local168 > 0
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Base"
                gundefs_4.FD7B4 = Local12E
                If Local168 >= Local16C Then
                    Local16A = Local16C
                Else
                    Local16A = Local168 + 1
                End If
                If Local13C = 1 Then
                    Local13A = Local16A + 1
                Else
                    Local13A = 1
                End If
                gundefs_4.F0(Local12E).F30 = Local16A + 1
                For Local12CC = 1 To Local16A
                    Local150 = LocalA4P * Cos(LocalDCH)
                    Local154 = LocalA4P * Sin(LocalDCH)
                    Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
                    If Local13C = 1 Then
                        Local13A = Local13A - 1
                    Else
                        Local13A = Local13A + 1
                    End If
                    If Local12CC < Local16A Then
                        LocalDCH = LocalDCH + LocalEC
                    End If
                    If Local12CC < Local16A Then
                        Local168 = Local168 - 1
                    End If
                Next Local12CC
                Local150 = 0
                Local154 = 0
                Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
            Loop
            If Local12E > 100 Then
                gundefs_4.FD7B4 = Local12E
                If Local1B6 > 0 Then
                    Call undefs_Proc0(-1)
                Else
                    Call undefs_Proc0(0)
                End If
                Local1B6 = 1
                Local12E = 0
            End If
            Local158 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Local168 = LocalC8
            LocalDCH = Local10CK
            Local16C = 6
            Do While Local168 > 0
                Local12E = Local12E + 1
                Call undefs_Proc1((Local12E))
                gundefs_4.F0(Local12E).FD4 = LocalCCC
                gundefs_4.F0(Local12E).FD8 = "Top"
                gundefs_4.FD7B4 = Local12E
                If Local168 >= Local16C Then
                    Local16A = Local16C
                Else
                    Local16A = Local168 + 1
                End If
                If Local13C = 1 Then
                    Local13A = 1
                Else
                    Local13A = Local16A + 1
                End If
                gundefs_4.F0(Local12E).F30 = Local16A + 1
                For Local12CC = 1 To Local16A
                    Local150 = LocalA4P * Cos(LocalDCH)
                    Local154 = LocalA4P * Sin(LocalDCH)
                    Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
                    If Local13C = 1 Then
                        Local13A = Local13A + 1
                    Else
                        Local13A = Local13A - 1
                    End If
                    If Local12CC <> Local16A Then
                        LocalDCH = LocalDCH + LocalEC
                    End If
                    If Local12CC <> Local16A Then
                        Local168 = Local168 - 1
                    End If
                Next Local12CC
                Local150 = 0
                Local154 = 0
                Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
            Loop
            If Local12E > 100 Then
                gundefs_4.FD7B4 = Local12E
                If Local1B6 > 0 Then
                    Call undefs_Proc0(-1)
                Else
                    Call undefs_Proc0(0)
                End If
                Local1B6 = 1
                Local12E = 0
            End If
        End If
        If LocalC8 <= 12 Then
            Local158 = -LocalC6 * LocalB4 / 2
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Base"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = LocalC8
            If Local13C = 1 Then
                Local13A = LocalC8 + 1
            Else
                Local13A = 0
            End If
            LocalDCH = Local10CK
            For Local12CC = 1 To LocalC8
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                If Local13C = 1 Then
                    Local13A = Local13A - 1
                Else
                    Local13A = Local13A + 1
                End If
                Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
                If Local12CC < LocalC8 Then
                    LocalDCH = LocalDCH + LocalEC
                Else
                    LocalDCH = Local10CK
                End If
            Next Local12CC
            If Local12E > 100 Then
                gundefs_4.FD7B4 = Local12E
                If Local1B6 > 0 Then
                    Call undefs_Proc0(-1)
                Else
                    Call undefs_Proc0(0)
                End If
                Local1B6 = 1
                Local12E = 0
            End If
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Top"
            gundefs_4.FD7B4 = Local12E
            gundefs_4.F0(Local12E).F30 = LocalC8
            LocalDCH = Local10CK
            Local158 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            If Local13C = 1 Then
                Local13A = 0
            Else
                Local13A = LocalC8 + 1
            End If
            For Local12CC = 1 To LocalC8
                Local150 = LocalA4P * Cos(LocalDCH)
                Local154 = LocalA4P * Sin(LocalDCH)
                If Local13C = 1 Then
                    Local13A = Local13A + 1
                Else
                    Local13A = Local13A - 1
                End If
                Call undefs_Proc9(Local12E, Local13A, Local150, Local154, Local158)
                If Local12CC < LocalC8 Then
                    LocalDCH = LocalDCH + LocalEC
                Else
                    LocalDCH = Local10CK
                End If
            Next Local12CC
        End If
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1B0 = 1 Then
        LocalDCH = Local10CK
        Local13A = 0
        For Local12CC = 1 To LocalC8
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Outer"
            gundefs_4.FD7B4 = LocalC8
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC < LocalC8 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            Local150 = Local1B4 * Cos(LocalDCH)
            Local154 = Local1B4 * Sin(LocalDCH)
            Local158 = -LocalC6 * LocalB4 / 2
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local158 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local1B4 * Cos(LocalFCF)
            Local154 = Local1B4 * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local1B4 * Cos(LocalFCF)
            Local154 = Local1B4 * Sin(LocalFCF)
            Local158 = -LocalC6 * LocalB4 / 2
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    If Local1B0 = 1 Then
        LocalDCH = Local10CK
        Local13A = 0
        Local158 = -LocalC6 * LocalB4 / 2
        For Local12CC = 1 To LocalC8
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Base"
            gundefs_4.FD7B4 = LocalC8
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC < LocalC8 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            Local150 = Local1B4 * Cos(LocalDCH)
            Local154 = Local1B4 * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local1B4 * Cos(LocalFCF)
            Local154 = Local1B4 * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
        LocalDCH = Local10CK
        Local13A = 0
        Local158 = LocalC6 * LocalB4 / 2 - (LocalB4 - LocalC4B)
        For Local12CC = 1 To LocalC8
            Local12E = Local12E + 1
            Call undefs_Proc1((Local12E))
            gundefs_4.F0(Local12E).FD4 = LocalCCC
            gundefs_4.F0(Local12E).FD8 = "Top"
            gundefs_4.FD7B4 = LocalC8
            gundefs_4.F0(Local12E).F30 = 4
            If Local12CC < LocalC8 Then
                LocalFCF = LocalDCH + LocalEC
            Else
                LocalFCF = Local10CK
            End If
            Local150 = Local1B4 * Cos(LocalDCH)
            Local154 = Local1B4 * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(4&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalDCH)
            Local154 = Local94F * Sin(LocalDCH)
            Call undefs_Proc9(Local12E, Static0(3&), Local150, Local154, Local158)
            Local150 = Local94F * Cos(LocalFCF)
            Local154 = Local94F * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(2&), Local150, Local154, Local158)
            Local150 = Local1B4 * Cos(LocalFCF)
            Local154 = Local1B4 * Sin(LocalFCF)
            Call undefs_Proc9(Local12E, Static0(1&), Local150, Local154, Local158)
            LocalDCH = LocalDCH + LocalEC
        Next Local12CC
        If Local12E > 100 Then
            gundefs_4.FD7B4 = Local12E
            If Local1B6 > 0 Then
                Call undefs_Proc0(-1)
            Else
                Call undefs_Proc0(0)
            End If
            Local1B6 = 1
            Local12E = 0
        End If
    End If
    For Local12CC = 1 To Local12E
        For Local13A = 1 To gundefs_4.F0(Local12CC).F30
        Next Local13A
    Next Local12CC
    MousePointer = 0
    gundefs_4.FD7B4 = Local12E
    If Local1B6 > 0 Then
        Call undefs_Proc0(-1)
    Else
        Call undefs_Proc0(0)
    End If
    gUNMAIN_0.StatusText "Built a Spiral Stair"
End Sub

Private Sub CalcTotalHeight_Click()
    Dim Local88 As Single
    Dim Local8C As Single
    Dim Local90 As Single
    Dim Local98 As Double
    txtTotalHeight.Caption = "--"
    If Not undefs_Proc29((txtNumSteps.Text), Local98) Then
        Exit Sub
    End If
    Local88 = Local98
    If Not undefs_Proc29((txtStepHeight.Text), Local98) Then
        Exit Sub
    End If
    Local8C = Local98
    If Not undefs_Proc29((txtStepThickness.Text), Local98) Then
        Exit Sub
    End If
    Local90 = Local98
    txtTotalHeight.Caption = Str(Local88 * Local8C / 2 - (Local8C - Local90) + Local88 * Local8C / 2)
End Sub

Private Sub frmParSolSpiralStair_Proc2()
    ' (empty)
End Sub

Private Sub chkClockwise_Click()
    If chkClockwise.Value = 1 Then
        Image1.Visible = -1
        Image2.Visible = -1
        Image3.Visible = -1
        Image4.Visible = -1
        Image5.Visible = 0
        Image6.Visible = 0
        Image7.Visible = 0
        Image8.Visible = 0
    Else
        Image5.Visible = -1
        Image6.Visible = -1
        Image7.Visible = -1
        Image8.Visible = -1
        Image1.Visible = 0
        Image2.Visible = 0
        Image3.Visible = 0
        Image4.Visible = 0
    End If
End Sub

Private Sub chkExtFill_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub chkIntFill_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub Command2_Click()
    Hide
End Sub

Private Sub frmParSolSpiralStair_Proc7()
    Dim Local94F As Variant
    Dim LocalA4N As Variant
    Dim LocalA8 As Long
    Local94F = 8421504
    LocalA4N = 49344
    LocalA8 = 33023
    If chkIntFill.Value Then
        Shape1.FillStyle = 5
        Line15.Visible = -1
        Line19.Visible = -1
        Line18.Visible = -1
        Line11.Visible = -1
        Line26.Visible = -1
        Line20.Visible = -1
        Line16.Visible = 0
        Line31.Visible = 0
        Line33.Visible = 0
        Line34.Visible = 0
    Else
        Shape1.FillStyle = 1
        Line15.Visible = 0
        Line19.Visible = 0
        Line18.Visible = 0
        Line11.Visible = 0
        Line26.Visible = 0
        Line20.Visible = 0
        Line16.Visible = -1
        Line31.Visible = -1
        Line33.Visible = -1
        Line34.Visible = -1
    End If
    If chkExtFill.Value Then
        Shape3.FillStyle = 4
        Shape3.BorderStyle = 1
        Line35.Visible = 0
        Line36.Visible = 0
        Line37.Visible = 0
        Line38.Visible = 0
        Line39.Visible = -1
        Line40.Visible = -1
        Line1.Visible = -1
        Line2.Visible = -1
        Line23.Visible = -1
        Line24.Visible = -1
        Line14.Visible = -1
        Line12.Visible = -1
        Line6.Visible = -1
        Line3.Visible = -1
        Line22.Visible = -1
        Line32.Visible = -1
        Line28.Visible = -1
    Else
        Shape3.FillStyle = 1
        Shape3.BorderStyle = 0
        Line35.Visible = -1
        Line36.Visible = -1
        Line37.Visible = -1
        Line38.Visible = -1
        Line39.Visible = 0
        Line40.Visible = 0
        Line1.Visible = 0
        Line2.Visible = 0
        Line23.Visible = 0
        Line24.Visible = 0
        Line14.Visible = 0
        Line12.Visible = 0
        Line6.Visible = 0
        Line3.Visible = 0
        Line22.Visible = 0
        Line32.Visible = 0
        Line28.Visible = 0
    End If
    If optCeilingSloped.Value = -1 Then
        Line9.Visible = -1
        Line5.Visible = -1
        Line30.Visible = -1
    Else
        Line9.Visible = 0
        Line5.Visible = 0
        Line30.Visible = 0
    End If
    If optSurfaceSloped.Value = -1 Then
        Line41.Visible = -1
        Line42.Visible = -1
        Line43.Visible = -1
    Else
        Line41.Visible = 0
        Line42.Visible = 0
        Line43.Visible = 0
    End If
    If optCeilingSloped.Value = -1 And chkIntFill.Value = 0 Then
        Line46.Visible = -1
        Line49.Visible = -1
        Line52.Visible = -1
        Line45.Visible = -1
        Line51.Visible = -1
        Line48.Visible = -1
        If optSurfaceSloped.Value = 0 Then
            Line54.Visible = -1
        Else
            Line54.Visible = 0
        End If
    Else
        Line46.Visible = 0
        Line49.Visible = 0
        Line52.Visible = 0
        Line54.Visible = 0
        Line45.Visible = 0
        Line51.Visible = 0
        Line48.Visible = 0
    End If
    If optSurfaceSloped.Value = -1 And chkIntFill.Value = 0 Then
        Line44.Visible = -1
        Line45.Visible = -1
        Line47.Visible = -1
        Line48.Visible = -1
        Line50.Visible = -1
        Line51.Visible = -1
        If optCeilingSloped.Value = 0 Then
            Line53.Visible = -1
        Else
            Line53.Visible = 0
        End If
    Else
        Line44.Visible = 0
        Line45.Visible = 0
        Line47.Visible = 0
        Line48.Visible = 0
        Line50.Visible = 0
        Line51.Visible = 0
        Line53.Visible = 0
    End If
End Sub

Private Sub Form_Load()
    gUNMAIN_0.SetOnTop Me, "BuildSpiralStair", 0
    frmParSolSpiralStair_Proc7
    CalcTotalHeight_Click
End Sub

Private Sub Form_Unload(Cancel As Integer)
    gUNMAIN_0.EndOnTop Me
End Sub

Private Sub Help_Click()
    Call UNMAIN_Proc2(155)
End Sub

Private Sub optCeilingSloped_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub optCeilingStepped_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub optSurfaceSloped_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub optSurfaceStepped_Click()
    frmParSolSpiralStair_Proc7
End Sub

Private Sub Trigger_Change()
    Build_Click
End Sub

Private Sub txtInnerSRad_GotFocus()
    Call undefs_Proc35(txtInnerSRad)
End Sub

Private Sub txtOuterSRad_GotFocus()
    Call undefs_Proc35(txtOuterSRad)
End Sub

Private Sub txtOuterWallRadius_GotFocus()
    Call undefs_Proc35(txtOuterWallRadius)
End Sub

Private Sub txtStepHeight_GotFocus()
    Call undefs_Proc35(txtStepHeight)
End Sub

Private Sub txtStepThickness_GotFocus()
    Call undefs_Proc35(txtStepThickness)
End Sub

Private Sub txtCycleNum_GotFocus()
    Call undefs_Proc35(txtCycleNum)
End Sub

Private Sub txtNumSteps_GotFocus()
    Call undefs_Proc35(txtNumSteps)
End Sub

Private Sub txtGroup_GotFocus()
    Call undefs_Proc35(txtGroup)
End Sub

