;=============================================================================
; UnWater.asm: the water texture's wave update.
;
; Part of a reconstruction of Fire.dll from Star Trek: Deep Space
; Nine - The Fallen (Unreal Engine 1, build 338). The procedures below were
; recovered from the shipped binary and assemble to its exact bytes.
;
; The height map is processed at half resolution, one field per call: the
; caller alternates the parity, and each field reads its neighbours from the
; field written last time. Every height sample produces a 2x2 block of
; output pixels through the wave and render tables.
; As in UnFire.asm, the loops are patched before use with the map, table and
; row addresses; the patching is skipped while the buffers stay the same.
;
; Entry point: CalcWaterASM, called from UnFractal.cpp.
;
; Build: jwasm -coff -Cp (the original used ML /c /coff /Cp /Cx).
;=============================================================================

.586
.MODEL FLAT, C

INCLUDE FireAsm.inc

.DATA
DataStart LABEL BYTE
ASSUME CS:_DATA		; the loops below run from this segment

; The arguments, the buffers each field's loops were last patched for, and
; the size of the sample block.
WaterBits	DD 0
HeightMap	DD 0
WaterTable	DD 0
WaveTable	DD 0
HalfWidth	DD 0
HalfHeight	DD 0
FieldBits	DD 0
EvenBits	DD 0
OddBits	DD 0
EvenHeights	DD 0
OddHeights	DD 0
FieldSize	DD 0

;-----------------------------------------------------------------------------
; Even field.
;-----------------------------------------------------------------------------

; Patches the even-field loops for the current buffers: table addresses
; (offset to the middle of each table) and height-map neighbour offsets.
AimEven:
		mov     eax, [FieldBits]
		mov     [EvenBits], eax
		mov     eax, [WaterBits]
		mov     [EvenHeights], eax
		mov     eax, [WaveTable]
		add     eax, 200h
		mov     [EvenOfs18], eax
		mov     [EvenOfs34], eax
		mov     [EvenOfs52], eax
		mov     [EvenOfs68], eax
		mov     [EvenOfs88], eax
		mov     [EvenOfs104], eax
		mov     [EvenOfs122], eax
		mov     [EvenOfs138], eax
		mov     eax, [WaterTable]
		add     eax, 200h
		mov     [EvenOfs9], eax
		mov     [EvenOfs13], eax
		mov     [EvenOfs15], eax
		mov     [EvenOfs17], eax
		mov     [EvenOfs25], eax
		mov     [EvenOfs29], eax
		mov     [EvenOfs31], eax
		mov     [EvenOfs33], eax
		mov     [EvenOfs43], eax
		mov     [EvenOfs47], eax
		mov     [EvenOfs49], eax
		mov     [EvenOfs51], eax
		mov     [EvenOfs59], eax
		mov     [EvenOfs63], eax
		mov     [EvenOfs65], eax
		mov     [EvenOfs67], eax
		mov     [EvenOfs79], eax
		mov     [EvenOfs83], eax
		mov     [EvenOfs85], eax
		mov     [EvenOfs87], eax
		mov     [EvenOfs95], eax
		mov     [EvenOfs99], eax
		mov     [EvenOfs101], eax
		mov     [EvenOfs103], eax
		mov     [EvenOfs113], eax
		mov     [EvenOfs117], eax
		mov     [EvenOfs119], eax
		mov     [EvenOfs121], eax
		mov     [EvenOfs129], eax
		mov     [EvenOfs133], eax
		mov     [EvenOfs135], eax
		mov     [EvenOfs137], eax
		mov     ecx, DWORD PTR [HeightMap]
		mov     eax, ecx
		mov     edx, DWORD PTR [HalfWidth]
		mov     [EvenOfs7], eax
		mov     [EvenOfs41], eax
		mov     [EvenOfs77], eax
		mov     [EvenOfs110], eax
		mov     [EvenOfs20], eax
		mov     [EvenOfs54], eax
		mov     [EvenOfs90], eax
		dec     eax
		mov     [EvenOfs73], eax
		mov     [EvenOfs36], eax
		mov     [EvenOfs70], eax
		mov     [EvenOfs106], eax
		mov     [EvenOfs140], eax
		mov     [EvenOfs23], eax
		mov     [EvenOfs57], eax
		mov     [EvenOfs93], eax
		mov     [EvenOfs126], eax
		dec     eax
		mov     [EvenOfs78], eax
		mov     [EvenOfs123], eax
		dec     eax
		mov     [EvenOfs74], eax
		mov     [EvenOfs94], eax
		mov     eax, ecx
		add     eax, DWORD PTR [FieldSize]
		dec     eax
		mov     [EvenOfs3], eax
		dec     eax
		mov     [EvenOfs8], eax
		dec     eax
		mov     [EvenOfs24], eax
		mov     [EvenOfs4], eax
		mov     eax, ecx
		add     eax, edx
		mov     [EvenOfs6], eax
		mov     [EvenOfs12], eax
		mov     [EvenOfs40], eax
		mov     [EvenOfs46], eax
		mov     [EvenOfs76], eax
		mov     [EvenOfs82], eax
		mov     [EvenOfs109], eax
		mov     [EvenOfs116], eax
		dec     eax
		mov     [EvenOfs22], eax
		mov     [EvenOfs28], eax
		mov     [EvenOfs56], eax
		mov     [EvenOfs62], eax
		mov     [EvenOfs92], eax
		mov     [EvenOfs98], eax
		mov     [EvenOfs127], eax
		mov     [EvenOfs132], eax
		dec     eax
		mov     [EvenOfs39], eax
		mov     [EvenOfs107], eax
		mov     [EvenOfs141], eax
		dec     eax
		mov     [EvenOfs55], eax
		mov     [EvenOfs124], eax
		mov     eax, ecx
		add     eax, edx
		add     eax, edx
		dec     eax
		mov     [EvenOfs1], eax
		mov     [EvenOfs71], eax
		dec     eax
		mov     [EvenOfs5], eax
		mov     [EvenOfs75], eax
		dec     eax
		mov     [EvenOfs2], eax
		mov     [EvenOfs72], eax
		mov     [EvenOfs21], eax
		mov     [EvenOfs91], eax
		mov     eax, ecx
		sub     eax, edx
		mov     [EvenOfs80], eax
		mov     [EvenOfs114], eax
		dec     eax
		mov     [EvenOfs96], eax
		mov     [EvenOfs130], eax
		dec     eax
		mov     [EvenOfs112], eax
		dec     eax
		mov     [EvenOfs128], eax
		add     eax, 3
		add     eax, DWORD PTR [FieldSize]
		mov     [EvenOfs10], eax
		mov     [EvenOfs44], eax
		dec     eax
		mov     [EvenOfs26], eax
		mov     [EvenOfs60], eax
		dec     eax
		mov     [EvenOfs42], eax
		dec     eax
		mov     [EvenOfs58], eax
		mov     ebx, DWORD PTR [WaterBits]
		mov     edx, DWORD PTR [HalfWidth]
		mov     ecx, DWORD PTR [FieldSize]
		add     edx, edx
		add     ecx, ecx
		mov     eax, ebx
		mov     [EvenOfs14], eax
		mov     [EvenOfs48], eax
		mov     [EvenOfs38], eax
		mov     [EvenOfs84], eax
		mov     [EvenOfs118], eax
		mov     [EvenOfs108], eax
		dec     eax
		mov     [EvenOfs45], eax
		mov     [EvenOfs86], eax
		mov     [EvenOfs115], eax
		dec     eax
		mov     [EvenOfs30], eax
		mov     [EvenOfs64], eax
		mov     [EvenOfs100], eax
		mov     [EvenOfs134], eax
		dec     eax
		mov     [EvenOfs27], eax
		mov     [EvenOfs61], eax
		mov     [EvenOfs97], eax
		mov     [EvenOfs131], eax
		add     eax, 2
		add     eax, edx
		mov     [EvenOfs11], eax
		mov     [EvenOfs81], eax
		mov     eax, ebx
		sub     eax, edx
		mov     [EvenOfs89], eax
		mov     [EvenOfs111], eax
		dec     eax
		mov     [EvenOfs120], eax
		dec     eax
		mov     [EvenOfs105], eax
		mov     [EvenOfs139], eax
		dec     eax
		mov     [EvenOfs102], eax
		mov     [EvenOfs136], eax
		dec     eax
		mov     [EvenOfs125], eax
		mov     eax, ebx
		sub     eax, edx
		add     eax, ecx
		mov     [EvenOfs19], eax
		mov     [EvenOfs53], eax
		mov     [EvenOfs37], eax
		dec     eax
		mov     [EvenOfs50], eax
		dec     eax
		mov     [EvenOfs35], eax
		mov     [EvenOfs69], eax
		dec     eax
		mov     [EvenOfs32], eax
		mov     [EvenOfs66], eax
		mov     eax, ebx
		add     eax, ecx
		dec     eax
		mov     [EvenOfs16], eax
		ret
		PADCODE 16

; Updates the even field, re-patching the loops if the buffers moved.
EvenField:
		mov     eax, [EvenBits]
		cmp     eax, DWORD PTR [FieldBits]
		jne     SHORT EvenField_1
		mov     eax, [EvenHeights]
		cmp     eax, DWORD PTR [WaterBits]
		je      SHORT EvenField_2
EvenField_1:
		call    AimEven
EvenField_2:
		mov     eax, [HalfWidth]
		mov     [EvenLimit1], eax
		mov     [EvenLimit2], eax
		xor     ebp, ebp
		xor     ebx, ebx
		xor     ecx, ecx
		call    EvenTopRow
		mov     eax, [FieldSize]
		sub     eax, DWORD PTR [HalfWidth]
		mov     [EvenLimit3], eax
		xor     ebx, ebx
		xor     ecx, ecx
		call    EvenRows
		ret

; The first row, whose upper neighbours come from the bottom of the map.
EvenTopRow:
		xor     eax, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs1
		mov     edx, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs2
		sub     eax, ebx
		mov     esi, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs3
		add     eax, ebx
		add     edx, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs4
		sub     eax, ebx
		sar     eax, 1
		mov     edi, eax
		xor     eax, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs5
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs6
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs7
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs8
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs9
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs10
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs11
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs12
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs13
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs14
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs15
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs16
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs17
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs18
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs19
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs20
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs21
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs22
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs23
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs24
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs25
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs26
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs27
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs28
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs29
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs30
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs31
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs32
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs33
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs34
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs35
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs36
		xor     ebx, ebx
		jmp     SHORT EvenTopRow_1
		PADCODE 16
EvenTopRow_1:
		mov     bl, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT EvenOfs37
		mov     al, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT EvenOfs38
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs39
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs40
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs41
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs42
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs43
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs44
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs45
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs46
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs47
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs48
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs49
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs50
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs51
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs52
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs53
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs54
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs55
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs56
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs57
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs58
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs59
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs60
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs61
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs62
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs63
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs64
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs65
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs66
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs67
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs68
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs69
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs70
		xor     ebx, ebx
		cmp     ebp, PLACEHOLDER
		PATCHPOINT EvenLimit1
		jb      EvenTopRow_1
		ret

; The remaining rows.
EvenRows:
		mov     eax, [HalfWidth]
		add     ebp, eax
		add     eax, eax
		add     DWORD PTR [EvenLimit2], eax
		xor     eax, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs71
		mov     edx, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs72
		sub     eax, ebx
		mov     esi, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs73
		add     eax, ebx
		add     edx, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs74
		sub     eax, ebx
		sar     eax, 1
		mov     edi, eax
		xor     eax, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs75
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs76
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs77
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs78
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs79
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs80
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs81
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs82
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs83
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs84
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs85
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs86
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs87
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs88
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs89
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs90
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs91
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs92
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs93
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs94
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs95
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs96
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs97
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs98
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs99
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs100
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs101
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs102
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs103
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs104
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs105
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs106
		xor     ebx, ebx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs107
		jmp     SHORT EvenRows_1
EvenRows_1:
		mov     al, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT EvenOfs108
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs109
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs110
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT EvenOfs111
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs112
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs113
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs114
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs115
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs116
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs117
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs118
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs119
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs120
		add     ebp, 2
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs121
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs122
		xor     edx, edx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs123
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs124
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs125
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs126
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs127
		sub     ecx, eax
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs128
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs129
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs130
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs131
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs132
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT EvenOfs133
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs134
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT EvenOfs135
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs136
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT EvenOfs137
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT EvenOfs138
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT EvenOfs139
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT EvenOfs140
		xor     ebx, ebx
		cmp     ebp, PLACEHOLDER
		PATCHPOINT EvenLimit2
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT EvenOfs141
		jb      EvenRows_1
		cmp     ebp, PLACEHOLDER
		PATCHPOINT EvenLimit3
		jb      EvenRows
		ret

;-----------------------------------------------------------------------------
; Odd field: the same as the even field, offset by one sample in each
; direction.
;-----------------------------------------------------------------------------

; Patches the odd-field loops for the current buffers.
AimOdd:
		mov     eax, [FieldBits]
		mov     [OddBits], eax
		mov     eax, [WaterBits]
		mov     [OddHeights], eax
		mov     eax, [WaveTable]
		add     eax, 200h
		mov     [OddOfs18], eax
		mov     [OddOfs34], eax
		mov     [OddOfs52], eax
		mov     [OddOfs68], eax
		mov     [OddOfs88], eax
		mov     [OddOfs104], eax
		mov     [OddOfs122], eax
		mov     [OddOfs138], eax
		mov     eax, [WaterTable]
		add     eax, 200h
		mov     [OddOfs9], eax
		mov     [OddOfs13], eax
		mov     [OddOfs15], eax
		mov     [OddOfs17], eax
		mov     [OddOfs25], eax
		mov     [OddOfs29], eax
		mov     [OddOfs31], eax
		mov     [OddOfs33], eax
		mov     [OddOfs43], eax
		mov     [OddOfs47], eax
		mov     [OddOfs49], eax
		mov     [OddOfs51], eax
		mov     [OddOfs59], eax
		mov     [OddOfs63], eax
		mov     [OddOfs65], eax
		mov     [OddOfs67], eax
		mov     [OddOfs79], eax
		mov     [OddOfs83], eax
		mov     [OddOfs85], eax
		mov     [OddOfs87], eax
		mov     [OddOfs95], eax
		mov     [OddOfs99], eax
		mov     [OddOfs101], eax
		mov     [OddOfs103], eax
		mov     [OddOfs113], eax
		mov     [OddOfs117], eax
		mov     [OddOfs119], eax
		mov     [OddOfs121], eax
		mov     [OddOfs129], eax
		mov     [OddOfs133], eax
		mov     [OddOfs135], eax
		mov     [OddOfs137], eax
		mov     ebx, DWORD PTR [HeightMap]
		mov     eax, ebx
		mov     edx, DWORD PTR [HalfWidth]
		mov     ecx, DWORD PTR [FieldSize]
		mov     [OddOfs3], eax
		mov     [OddOfs73], eax
		mov     [OddOfs54], eax
		mov     [OddOfs41], eax
		mov     [OddOfs110], eax
		dec     eax
		mov     [OddOfs23], eax
		mov     [OddOfs36], eax
		mov     [OddOfs70], eax
		mov     [OddOfs93], eax
		mov     [OddOfs106], eax
		mov     [OddOfs140], eax
		mov     [OddOfs57], eax
		mov     [OddOfs126], eax
		mov     [OddOfs8], eax
		mov     [OddOfs78], eax
		dec     eax
		mov     [OddOfs123], eax
		mov     [OddOfs4], eax
		mov     [OddOfs74], eax
		mov     [OddOfs24], eax
		mov     [OddOfs94], eax
		mov     eax, ebx
		add     eax, edx
		inc     eax
		mov     [OddOfs76], eax
		mov     [OddOfs82], eax
		mov     [OddOfs109], eax
		mov     [OddOfs116], eax
		dec     eax
		mov     [OddOfs7], eax
		mov     [OddOfs20], eax
		mov     [OddOfs77], eax
		mov     [OddOfs90], eax
		mov     [OddOfs92], eax
		mov     [OddOfs98], eax
		mov     [OddOfs127], eax
		mov     [OddOfs132], eax
		dec     eax
		mov     [OddOfs107], eax
		mov     [OddOfs141], eax
		dec     eax
		mov     [OddOfs124], eax
		mov     eax, ebx
		sub     eax, edx
		inc     eax
		mov     [OddOfs10], eax
		mov     [OddOfs80], eax
		mov     [OddOfs44], eax
		mov     [OddOfs114], eax
		dec     eax
		mov     [OddOfs26], eax
		mov     [OddOfs60], eax
		mov     [OddOfs96], eax
		mov     [OddOfs130], eax
		dec     eax
		mov     [OddOfs42], eax
		mov     [OddOfs112], eax
		dec     eax
		mov     [OddOfs58], eax
		mov     [OddOfs128], eax
		mov     eax, ebx
		add     eax, edx
		sub     eax, ecx
		inc     eax
		mov     [OddOfs6], eax
		mov     [OddOfs12], eax
		mov     [OddOfs40], eax
		mov     [OddOfs46], eax
		dec     eax
		mov     [OddOfs28], eax
		mov     [OddOfs22], eax
		mov     [OddOfs62], eax
		mov     [OddOfs56], eax
		dec     eax
		mov     [OddOfs39], eax
		dec     eax
		mov     [OddOfs55], eax
		mov     eax, ebx
		add     eax, edx
		add     eax, edx
		sub     eax, ecx
		mov     [OddOfs1], eax
		dec     eax
		mov     [OddOfs5], eax
		dec     eax
		mov     [OddOfs21], eax
		mov     [OddOfs2], eax
		mov     eax, ebx
		add     eax, edx
		add     eax, edx
		mov     [OddOfs71], eax
		dec     eax
		mov     [OddOfs75], eax
		dec     eax
		mov     [OddOfs91], eax
		mov     [OddOfs72], eax
		mov     ebx, DWORD PTR [WaterBits]
		mov     edx, DWORD PTR [HalfWidth]
		add     edx, edx
		mov     eax, ebx
		mov     [OddOfs86], eax
		mov     [OddOfs16], eax
		inc     eax
		mov     [OddOfs48], eax
		mov     [OddOfs118], eax
		mov     [OddOfs19], eax
		mov     [OddOfs89], eax
		dec     eax
		mov     [OddOfs45], eax
		mov     [OddOfs38], eax
		mov     [OddOfs115], eax
		mov     [OddOfs108], eax
		dec     eax
		mov     [OddOfs30], eax
		mov     [OddOfs64], eax
		mov     [OddOfs100], eax
		mov     [OddOfs134], eax
		dec     eax
		mov     [OddOfs27], eax
		mov     [OddOfs61], eax
		mov     [OddOfs97], eax
		mov     [OddOfs131], eax
		mov     eax, ebx
		add     eax, edx
		mov     [OddOfs11], eax
		mov     [OddOfs81], eax
		inc     eax
		mov     [OddOfs14], eax
		mov     [OddOfs84], eax
		mov     eax, ebx
		sub     eax, edx
		inc     eax
		mov     [OddOfs53], eax
		dec     eax
		mov     [OddOfs50], eax
		mov     [OddOfs37], eax
		mov     [OddOfs120], eax
		mov     [OddOfs111], eax
		dec     eax
		mov     [OddOfs35], eax
		mov     [OddOfs69], eax
		mov     [OddOfs105], eax
		mov     [OddOfs139], eax
		dec     eax
		mov     [OddOfs32], eax
		mov     [OddOfs66], eax
		mov     [OddOfs102], eax
		mov     [OddOfs136], eax
		dec     eax
		mov     [OddOfs125], eax
		mov     eax, ebx
		add     eax, edx
		add     eax, edx
		ret
		PADCODE 16

; Updates the odd field, re-patching the loops if the buffers moved.
OddField:
		mov     eax, [OddBits]
		cmp     eax, DWORD PTR [FieldBits]
		jne     SHORT OddField_1
		mov     eax, [OddHeights]
		cmp     eax, DWORD PTR [WaterBits]
		je      SHORT OddField_2
OddField_1:
		call    AimOdd
OddField_2:
		mov     ebp, 0FFFFFFFFh
		mov     DWORD PTR [OddLimit2], ebp
		mov     eax, [FieldSize]
		mov     ebx, DWORD PTR [HalfWidth]
		sub     eax, ebx
		sub     eax, ebx
		dec     eax
		mov     [OddLimit3], eax
		xor     ebx, ebx
		xor     ecx, ecx
		call    OddRows
		mov     ebx, DWORD PTR [HalfWidth]
		mov     eax, [OddLimit2]
		add     eax, ebx
		add     eax, ebx
		mov     [OddLimit1], eax
		add     ebp, ebx
		xor     ebx, ebx
		xor     ecx, ecx
		call    OddTopRow
		ret

; The first row, whose upper neighbours come from the bottom of the map.
OddTopRow:
		xor     eax, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs1
		mov     edx, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs2
		sub     eax, ebx
		mov     esi, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs3
		add     eax, ebx
		add     edx, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs4
		sub     eax, ebx
		sar     eax, 1
		mov     edi, eax
		xor     eax, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs5
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs6
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs7
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs8
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs9
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs10
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs11
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs12
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs13
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs14
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs15
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs16
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs17
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT OddOfs18
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs19
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs20
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs21
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs22
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs23
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs24
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs25
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs26
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs27
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs28
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs29
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs30
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs31
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs32
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs33
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT OddOfs34
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs35
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs36
		xor     ebx, ebx
		jmp     SHORT OddTopRow_1
		PADCODE 16
OddTopRow_1:
		mov     bl, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT OddOfs37
		mov     al, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT OddOfs38
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs39
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs40
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs41
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs42
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs43
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs44
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs45
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs46
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs47
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs48
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs49
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs50
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs51
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT OddOfs52
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs53
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs54
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs55
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs56
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs57
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs58
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs59
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs60
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs61
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs62
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs63
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs64
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs65
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs66
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs67
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT OddOfs68
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs69
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs70
		xor     ebx, ebx
		cmp     ebp, PLACEHOLDER
		PATCHPOINT OddLimit1
		jb      OddTopRow_1
		ret

; The remaining rows.
OddRows:
		mov     eax, [HalfWidth]
		add     ebp, eax
		add     eax, eax
		add     DWORD PTR [OddLimit2], eax
		xor     eax, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs71
		mov     edx, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs72
		sub     eax, ebx
		mov     esi, eax
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs73
		add     eax, ebx
		add     edx, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs74
		sub     eax, ebx
		sar     eax, 1
		mov     edi, eax
		xor     eax, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs75
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs76
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs77
		sub     ebx, ecx
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs78
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs79
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs80
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs81
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs82
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs83
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs84
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs85
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs86
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs87
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT OddOfs88
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs89
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs90
		add     ebp, 2
		xor     edx, edx
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs91
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs92
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs93
		sub     ebx, edx
		sub     ecx, eax
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs94
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs95
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs96
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs97
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs98
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs99
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs100
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs101
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs102
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs103
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT OddOfs104
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs105
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs106
		xor     ebx, ebx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs107
		jmp     SHORT OddRows_1
OddRows_1:
		mov     al, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT OddOfs108
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs109
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs110
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp*2+PLACEHOLDER]
		PATCHPOINT OddOfs111
		sub     edx, eax
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs112
		sub     edx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs113
		mov     esi, ebx
		sub     ebx, ecx
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs114
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs115
		add     ebx, ecx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs116
		add     ecx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs117
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs118
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs119
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs120
		add     ebp, 2
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs121
		mov     bl, BYTE PTR [ecx+edx*1+PLACEHOLDER]
		PATCHPOINT OddOfs122
		xor     edx, edx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs123
		xor     ebx, ebx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs124
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs125
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs126
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs127
		sub     ecx, eax
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs128
		sub     ecx, eax
		mov     al, BYTE PTR [ebx+esi*1+PLACEHOLDER]
		PATCHPOINT OddOfs129
		mov     esi, ebx
		sub     ebx, edx
		mov     dl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs130
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs131
		add     ebx, edx
		sar     ebx, 1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs132
		add     edx, eax
		mov     al, BYTE PTR [esi*2+PLACEHOLDER]
		PATCHPOINT OddOfs133
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs134
		mov     al, BYTE PTR [ebx+edi*1+PLACEHOLDER]
		PATCHPOINT OddOfs135
		mov     edi, ebx
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs136
		mov     al, BYTE PTR [ebx*2+PLACEHOLDER]
		PATCHPOINT OddOfs137
		mov     bl, BYTE PTR [edx+ecx*1+PLACEHOLDER]
		PATCHPOINT OddOfs138
		mov     BYTE PTR [ebp*2+PLACEHOLDER], al
		PATCHPOINT OddOfs139
		xor     ecx, ecx
		mov     BYTE PTR [ebp+PLACEHOLDER], bl
		PATCHPOINT OddOfs140
		xor     ebx, ebx
		cmp     ebp, PLACEHOLDER
		PATCHPOINT OddLimit2
		mov     cl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT OddOfs141
		jb      OddRows_1
		cmp     ebp, PLACEHOLDER
		PATCHPOINT OddLimit3
		jb      OddRows
		ret

;-----------------------------------------------------------------------------
; Entry point. It copies the arguments into the variables above and calls
; the patched loops for one field with every register free.
;-----------------------------------------------------------------------------

.CODE

; void CalcWaterASM( BYTE* Bits, BYTE* Heights, BYTE* Table, BYTE* Waves,
;                    DWORD XSize, DWORD YSize, DWORD Parity )
; FUNCTION: FIRE 0x1050E980
CalcWaterASM PROC Bits:DWORD, Heights:DWORD, Table:DWORD, Waves:DWORD, XSize:DWORD, YSize:DWORD, Parity:DWORD
		mov     eax, Bits
		mov     edx, Heights
		mov     [WaterBits], eax
		mov     [HeightMap], edx
		mov     eax, Table
		mov     ecx, Waves
		mov     [WaterTable], eax
		mov     [WaveTable], ecx
		mov     eax, XSize
		mov     edx, YSize
		shr     eax, 1
		shr     edx, 1
		mov     [HalfWidth], eax
		mov     [HalfHeight], edx
		mul     edx
		add     eax, eax		; two fields' worth of samples
		mov     [FieldSize], eax
		mov     eax, Bits
		mov     [FieldBits], eax
		push    ebx
		push    ebp
		push    esi
		push    edi
		test    BYTE PTR Parity, 1
		je      EvenFrame
		call    OddField
		jmp     FrameDone
EvenFrame:
		call    EvenField
FrameDone:
		pop     edi
		pop     esi
		pop     ebp
		pop     ebx
		ret
CalcWaterASM ENDP

END
