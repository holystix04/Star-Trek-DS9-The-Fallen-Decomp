Attribute VB_Name = "TWODEE"
Option Explicit

Type Rec9
    F0 As Integer
     Pad2 As Integer
    F4 As Single
    F8 As Single
    FC As Integer
    FE As Integer
    F10(20) As Integer
     Pad3A As Integer
End Type

Type Rec10
    F0 As Integer
    F2(3) As Integer
    FA(3) As Integer
End Type

Type Rec11
    F0 As Integer
    F2(2) As Integer
    F8(2) As Integer
End Type

Type Rec8
    F0 As Integer
    F2 As Integer
    F4 As Integer
    F6 As Integer
    F8(100) As Rec9
    F17B4(100) As Rec11
    F1D3A(30) As Rec10
End Type

Global gTWODEE_0 As Integer
Global Unused2 As Integer
Global gTWODEE_4(40) As Rec8
Global gTWODEE_1C(40) As Rec8
Global gTWODEE_34(4000) As Integer
Global gTWODEE_4C As Integer
Global gTWODEE_4E As Integer
Global gTWODEE_50 As Integer
Global gTWODEE_52 As Integer
Global Unused54 As Long
Global gTWODEE_58(100) As Integer
Global Unused70 As Integer
Global gTWODEE_72 As Integer
Global gTWODEE_74 As Integer
Global Unused76 As Integer
Global gTWODEE_78 As Single
Global gTWODEE_7C As Integer
Global gTWODEE_7E As Integer
Global gTWODEE_80 As Integer
Global Unused82 As Integer
Global Unused84 As Long

