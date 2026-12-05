VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.1#0"; "COMDLG32.OCX"
Begin VB.Form frmDialogs 
   Caption         =   "Common dialogs used throughout"
   ForeColor       =   &H80000008&
   Enabled         =   0   'False
   AutoRedraw      =   -1  'True
   BorderStyle     =   0
   Icon            =   "frmDialogs.frx":0000
   LinkTopic       =   "Form1"
   ClientHeight    =   6855
   ClientLeft      =   2340
   ClientTop       =   7830
   ClientWidth     =   10275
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
   Begin MSComDlg.CommonDialog MusicLoadDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "uax"
      DialogTitle     =   "Load Music"
      Filter          =   "Music resources (*.umx)|*.umx|All Files (*.*)|*.*"
      Flags           =   524800
      MaxFileSize     =   5000
      Left            =   5340
      Top             =   4320
   End
   Begin MSComDlg.CommonDialog MusicSaveDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "uax"
      DialogTitle     =   "Save Music"
      Filter          =   "Unreal music (*.umx)|*.umx|All Files (*.*)|*.*"
      Flags           =   33280
      MaxFileSize     =   5000
      Left            =   360
      Top             =   3360
   End
   Begin MSComDlg.CommonDialog MusicExportDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ufx"
      DialogTitle     =   "Export A Song"
      Filter          =   "Song (*.s3m)|*.s3m"
      Flags           =   2097152
      Left            =   8160
      Top             =   4500
   End
   Begin MSComDlg.CommonDialog MusicImportDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ufx"
      DialogTitle     =   "Import music"
      Filter          =   "Digital music files (*.mod;*.s3m;*.stm;*.it;*.xm;*.far;*.669)|*.mod;*.s3m;*.stm;*.it;*.xm;*.far;*.669|Amiga Modules (*.mod)|*.mod|ScreamTracker 3 (*.s3m)|*.s3m|ScreamTracker 2 (*.stm)|*.stm|Impulse Tracker (*.it)|*.it|Fasttracker 2 (*.xm)|*.xm|Farandole (*.far)|*.far|ComposD (*.669)|*.pcx|All files (*.*)|*.*"
      Flags           =   2097664
      MaxFileSize     =   5000
      Left            =   360
      Top             =   4320
   End
   Begin MSComDlg.CommonDialog SoundLoadDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "uax"
      DialogTitle     =   "Load Sound Package"
      Filter          =   "Unreal sound packages (*.uax)|*.uax|All Files (*.*)|*.*"
      Flags           =   524800
      MaxFileSize     =   5000
      Left            =   6000
      Top             =   3300
   End
   Begin MSComDlg.CommonDialog SoundSaveDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "uax"
      DialogTitle     =   "Save Sound Package"
      Filter          =   "Unreal sound package (*.uax)|*.uax"
      Flags           =   33280
      MaxFileSize     =   5000
      Left            =   4140
      Top             =   3300
   End
   Begin MSComDlg.CommonDialog SoundExportDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ufx"
      DialogTitle     =   "Export A Sound"
      Filter          =   "Wave file (*.wav)|*.wav"
      Flags           =   2097152
      Left            =   1560
      Top             =   3360
   End
   Begin MSComDlg.CommonDialog SoundImportDlg 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ufx"
      DialogTitle     =   "Import sound"
      Filter          =   "Wave files (*.wav)|*.wav|All Files (*.*)|*.*"
      Flags           =   2097664
      MaxFileSize     =   5000
      Left            =   1560
      Top             =   4320
   End
   Begin MSComDlg.CommonDialog TwoDeeTexture 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "bmp"
      DialogTitle     =   "Load Texture in Background"
      Filter          =   "BMP files (*.bmp)|*.bmp|All Files (*.*)|*.*"
      Left            =   2820
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog TwoDeeOpen 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "u2d"
      DialogTitle     =   "Open 2D Shape"
      Filter          =   "2D Shapes (*.u2d)|*.u2d|All Files (*.*)|*.*"
      Flags           =   2097152
      Left            =   420
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog TwoDeeSave 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "u2d"
      DialogTitle     =   "Save 2D Shape"
      Filter          =   "2D Shapes (*.u2d)|*.u2d|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   1620
      Top             =   2040
   End
   Begin MSComDlg.CommonDialog ClassLoad 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ucx"
      DialogTitle     =   "Load Actor Class File"
      Filter          =   "UnrealScript Classes (*.u;*.uc)|*.u;*.uc|All Files (*.*)|*.*"
      Flags           =   524800
      Left            =   3600
      Top             =   120
   End
   Begin MSComDlg.CommonDialog ClassSave 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "ucx"
      DialogTitle     =   "Save Actor Class File"
      Filter          =   "Unreal Actor Class (*.u)|*.u|Actor class text file (*.uc)|*.uc|C++ header (*.h)|*.h"
      Flags           =   2097154
      Left            =   4560
      Top             =   120
   End
   Begin MSComDlg.CommonDialog ExportTex 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "pcx"
      DialogTitle     =   "Export A Texture"
      Filter          =   "Standard PCX file (*.pcx)|*.pcx"
      Flags           =   2097154
      Left            =   8820
      Top             =   120
   End
   Begin MSComDlg.CommonDialog AddFile 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "unr"
      DialogTitle     =   "Load an UnrealEd file at startup"
      Flags           =   2129920
      Left            =   4440
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog ToolHelp 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      HelpCommand     =   1
      HelpContext     =   105
      HelpFile        =   "help\unrealed.hlp"
      Left            =   9360
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog RelNotes 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      HelpCommand     =   1
      HelpContext     =   105
      HelpFile        =   "help\unrealed.hlp"
      Left            =   6300
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog About 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      HelpCommand     =   1
      HelpContext     =   104
      HelpFile        =   "help\unrealed.hlp"
      Left            =   8460
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog HelpContents 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      HelpCommand     =   11
      HelpFile        =   "help\unrealed.hlp"
      Left            =   7500
      Top             =   2100
   End
   Begin MSComDlg.CommonDialog ImportMap 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "t3d"
      DialogTitle     =   "Import Map"
      Filter          =   "Unreal Text (*.t3d)|*.t3d|All Files (*.*)|*.*"
      Flags           =   2097152
      Left            =   2400
      Top             =   1140
   End
   Begin MSComDlg.CommonDialog ExportMap 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "t3d"
      DialogTitle     =   "Export Map"
      Filter          =   "Unreal Text (*.t3d)|*.t3d|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   1440
      Top             =   1140
   End
   Begin MSComDlg.CommonDialog TexFamLoad 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "utx"
      DialogTitle     =   "Load Texture Package"
      Filter          =   "Unreal Textures (*.utx)|*.utx|All Files (*.*)|*.*"
      Flags           =   524800
      MaxFileSize     =   5000
      Left            =   5520
      Top             =   120
   End
   Begin MSComDlg.CommonDialog TexFamSave 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "utx"
      DialogTitle     =   "Save Texture Package"
      Filter          =   "Unreal Textures (*.utx)|*.utx|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   6600
      Top             =   120
   End
   Begin MSComDlg.CommonDialog TexImport 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "pcx"
      DialogTitle     =   "Import A Texture"
      Filter          =   "All graphics files (*.pcx,*.bmp)|*.pcx;*.bmp|PCX files (*.pcx)|*.pcx|BMP files (*.bmp)|*.bmp|All files (*.*)|*.*"
      Flags           =   2097664
      MaxFileSize     =   5000
      Left            =   7740
      Top             =   120
   End
   Begin MSComDlg.CommonDialog BrushSave 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "u3d"
      DialogTitle     =   "Save Brush"
      Filter          =   "3D Solids (*.u3d)|*.u3d|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   8220
      Top             =   1200
   End
   Begin MSComDlg.CommonDialog BrushOpen 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "u3d"
      DialogTitle     =   "Open Brush"
      Filter          =   "3D Solids (*.u3d)|*.u3d|All Files (*.*)|*.*"
      Flags           =   655360
      Left            =   120
      Top             =   1200
   End
   Begin MSComDlg.CommonDialog ExportBrush 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "t3d"
      DialogTitle     =   "Export A Brush"
      Filter          =   "Unreal Text (*.t3d)|*.t3d|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   240
      Top             =   180
   End
   Begin MSComDlg.CommonDialog ImportBrush 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "t3d"
      DialogTitle     =   "Import A Brush"
      Filter          =   "Importable (*.t3d; *.dxf; *.asc)|*.t3d;*.dxf;*.asc|All Files (*.*)|*.*"
      Flags           =   2097152
      Left            =   1440
      Top             =   120
   End
   Begin MSComDlg.CommonDialog MapSaveAs 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "unr"
      DialogTitle     =   "Save Map As"
      Filter          =   "Unreal Maps (*.unr)|*.unr|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   7020
      Top             =   1200
   End
   Begin MSComDlg.CommonDialog MapOpen 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "unr"
      DialogTitle     =   "Open Map File"
      Filter          =   "Unreal Maps (*.unr)|*.unr|All Files (*.*)|*.*"
      Flags           =   2129920
      Left            =   5880
      Top             =   1200
   End
   Begin MSComDlg.CommonDialog FHmapOpen 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "pcx"
      DialogTitle     =   "Open Terra Height Map"
      Filter          =   "PCX Files (*.pcx)|*.pcx|All Files (*.*)|*.*"
      Flags           =   2097152
      Left            =   2640
      Top             =   5640
   End
   Begin MSComDlg.CommonDialog FloorSave 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "tra"
      DialogTitle     =   "Open Terra File"
      Filter          =   "Terra Files (*.tra)|*.tra|All Files (*.*)|*.*"
      Flags           =   2097154
      Left            =   1560
      Top             =   5640
   End
   Begin MSComDlg.CommonDialog FloorOpen 
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   327681
      CancelError     =   -1  'True
      DefaultExt      =   "tra"
      DialogTitle     =   "Open Terra File"
      Filter          =   "Terra Files (*.tra)|*.tra|All Files (*.*)|*.*"
      Flags           =   2097152
      Left            =   360
      Top             =   5640
   End
   Begin VB.Label Label23 
      Caption         =   "FloorOpen"
      Height          =   255
      Left            =   120
      Top             =   6240
      Width           =   1095
      TabIndex        =   32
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
   Begin VB.Label Label18 
      Caption         =   "FloorSave"
      Height          =   255
      Left            =   1320
      Top             =   6240
      Width           =   1095
      TabIndex        =   31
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
   Begin VB.Label Label17 
      Caption         =   "FHmapOpen"
      Height          =   255
      Left            =   2400
      Top             =   6240
      Width           =   1095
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
   Begin VB.Label Label33 
      Caption         =   "MusicLoadDlg"
      Height          =   315
      Left            =   5040
      Top             =   4860
      Width           =   1155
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
   Begin VB.Label Label32 
      Caption         =   "MusicSaveDlg"
      Height          =   315
      Left            =   0
      Top             =   3840
      Width           =   1155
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
   Begin VB.Label Label31 
      Caption         =   "MusicExportDlg"
      Height          =   375
      Left            =   7860
      Top             =   5040
      Width           =   1335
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
   End
   Begin VB.Label Label25 
      Caption         =   "MusicImportDlg"
      Height          =   315
      Left            =   0
      Top             =   4920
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
   End
   Begin VB.Label Label30 
      Caption         =   "SoundLoadDlg"
      Height          =   315
      Left            =   5400
      Top             =   3840
      Width           =   1755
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
   End
   Begin VB.Label Label29 
      Caption         =   "SoundSaveDlg"
      Height          =   315
      Left            =   3660
      Top             =   3840
      Width           =   1575
      TabIndex        =   24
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
      Caption         =   "SoundExportDlg"
      Height          =   375
      Left            =   1200
      Top             =   3840
      Width           =   1335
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
   End
   Begin VB.Label Label8 
      Caption         =   "SoundImportDlg"
      Height          =   315
      Left            =   1320
      Top             =   4920
      Width           =   1275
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
   End
   Begin VB.Label Label2 
      Caption         =   "TwoDeeTexture"
      Height          =   255
      Left            =   2580
      Top             =   2640
      Width           =   1335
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
   End
   Begin VB.Label Label28 
      Caption         =   "ClassLoad"
      Height          =   255
      Left            =   3360
      Top             =   720
      Width           =   855
      TabIndex        =   20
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
   Begin VB.Label Label27 
      Caption         =   "ClassSave"
      Height          =   255
      Left            =   4320
      Top             =   720
      Width           =   855
      TabIndex        =   19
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
      Caption         =   "ExportTex"
      Height          =   255
      Left            =   8700
      Top             =   720
      Width           =   1095
      TabIndex        =   18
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
      Caption         =   "AddFile"
      Height          =   255
      Left            =   4440
      Top             =   2640
      Width           =   735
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
   Begin VB.Label Label22 
      Caption         =   "ToolHelp"
      Height          =   255
      Left            =   9240
      Top             =   2700
      Width           =   855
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
   End
   Begin VB.Label Label21 
      Caption         =   "RelNotes"
      Height          =   255
      Left            =   6300
      Top             =   2700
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
   Begin VB.Label Label20 
      Caption         =   "About"
      Height          =   255
      Left            =   8460
      Top             =   2700
      Width           =   615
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
   End
   Begin VB.Label Label19 
      Caption         =   "HelpContents"
      Height          =   255
      Left            =   7260
      Top             =   2700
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
   Begin VB.Label Label16 
      Caption         =   "ImportMap"
      Height          =   255
      Left            =   2280
      Top             =   1740
      Width           =   975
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
   Begin VB.Label Label15 
      Caption         =   "ExportMap"
      Height          =   255
      Left            =   1200
      Top             =   1740
      Width           =   975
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
   Begin VB.Label Label14 
      Caption         =   "TexFamLoad"
      Height          =   255
      Left            =   5280
      Top             =   720
      Width           =   1035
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
   Begin VB.Label Label13 
      Caption         =   "TexFamSave"
      Height          =   255
      Left            =   6420
      Top             =   720
      Width           =   1095
      TabIndex        =   9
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
      Caption         =   "TexImport"
      Height          =   255
      Left            =   7620
      Top             =   720
      Width           =   975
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
   Begin VB.Label Label11 
      Caption         =   "TwoDeeSave"
      Height          =   255
      Left            =   1440
      Top             =   2640
      Width           =   1095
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
   Begin VB.Label Label10 
      Caption         =   "TwoDeeOpen"
      Height          =   255
      Left            =   180
      Top             =   2640
      Width           =   1155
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
   Begin VB.Label Label7 
      Caption         =   "BrushSave"
      Height          =   255
      Left            =   8220
      Top             =   1740
      Width           =   915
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
   Begin VB.Label Label6 
      Caption         =   "BrushOpen"
      Height          =   255
      Left            =   120
      Top             =   1740
      Width           =   975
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
   Begin VB.Label Label5 
      Caption         =   "ExportBrush"
      Height          =   255
      Left            =   120
      Top             =   840
      Width           =   975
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
   Begin VB.Label Label4 
      Caption         =   "ImportBrush"
      Height          =   255
      Left            =   1260
      Top             =   720
      Width           =   975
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
   Begin VB.Label Label3 
      Caption         =   "MapSaveAs"
      Height          =   255
      Left            =   6900
      Top             =   1740
      Width           =   1215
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
   Begin VB.Label Label1 
      Caption         =   "MapOpen"
      Height          =   255
      Left            =   5760
      Top             =   1740
      Width           =   975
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
End
Attribute VB_Name = "frmDialogs"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit


Private Sub Form_Load()
    Dim Local88 As Long
    Dim Local8C As Long
    Dim Local90 As Long
    Dim Local94 As Long
    Local88 = 2129926
    Local8C = 2641920
    Local90 = 2642432
    Local94 = 0&
    ExportBrush.Flags = Local88
    ClassSave.Flags = Local88
    TexFamSave.Flags = Local88
    ExportTex.Flags = Local88
    BrushOpen.Flags = Local88
    ExportMap.Flags = Local88
    MapSaveAs.Flags = Local88
    BrushSave.Flags = Local88
    TwoDeeSave.Flags = Local88
    MusicSaveDlg.Flags = Local88
    SoundExportDlg.Flags = Local88
    SoundSaveDlg.Flags = Local88
    MusicExportDlg.Flags = Local88
    FloorSave.Flags = Local88
    ClassLoad.Flags = Local8C
    ImportBrush.Flags = Local8C
    ImportMap.Flags = Local8C
    MapOpen.Flags = Local8C
    TwoDeeOpen.Flags = Local8C
    TwoDeeTexture.Flags = Local8C
    AddFile.Flags = Local8C
    FloorOpen.Flags = Local8C
    FHmapOpen.Flags = Local8C
    MusicLoadDlg.Flags = Local90
    MusicImportDlg.Flags = Local90
    TexFamLoad.Flags = Local90
    TexImport.Flags = Local90
    SoundLoadDlg.Flags = Local90
    SoundImportDlg.Flags = Local90
    RelNotes.Flags = Local94
    HelpContents.Flags = Local94
    About.Flags = Local94
    ToolHelp.Flags = Local94
End Sub

