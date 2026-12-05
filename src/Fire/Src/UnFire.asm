;=============================================================================
; UnFire.asm: the fire texture's update loops (Pentium ordering).
;
; Part of a reconstruction of Fire.dll from Star Trek: Deep Space
; Nine - The Fallen (Unreal Engine 1, build 338). The procedures below were
; recovered from the shipped binary and assemble to its exact bytes.
;
; Each new pixel is looked up in a 1024-entry table indexed by the sum of
; four cells taken from the rows below it, which makes the flames rise and
; fade. The inner loops live in the data segment and are rewritten before
; every run: row offsets and the table address are written straight into
; the instructions, so the loops need no spare registers for them.
;
; Entry points, called from UnFractal.cpp:
;   CalcWrapFire  the bottom rows sample the top ones, so the fire tiles;
;   CalcSlowFire  samples one row less, so the flames rise more slowly.
;
; Build: jwasm -coff -Cp (the original used ML /c /coff /Cp /Cx).
;=============================================================================

.586
.MODEL FLAT, C

INCLUDE FireAsm.inc

.DATA
DataStart LABEL BYTE
ASSUME CS:_DATA		; the loops below run from this segment

; A copy of the top two rows, read in place of the rows below the bottom
; when the fire wraps (the largest texture is 256 wide, plus slack).
TopLines	DB 544 DUP (0)
; The arguments, and values the loops keep between rows.
FireBits	DD 0
FireTable	DD 0
RowBytes	DD 0
RowCount	DD 0
RowEnd	DD 0
BlockEnd	DD 0
WrapBlock	DD 0
SlowBlock	DD 0
FirstCell	DD 0

; Keep the code that gets rewritten off the cache lines of the variables.
		PADCODE 16
		nop
		PADCODE 16
		nop
		PADCODE 16
		nop
		PADCODE 16

;-----------------------------------------------------------------------------
; Wrapping fire. Each pixel becomes Table[ the sum of four cells from the
; next two rows ]. The last two rows read the saved top rows instead, so the
; texture tiles vertically.
;-----------------------------------------------------------------------------

WrapFire:
		mov     eax, [FireTable]
		mov     [WrapTable3], eax
		mov     [WrapTable1], eax
		mov     [WrapTable4], eax
		mov     [WrapTable5], eax
		mov     [WrapTable2], eax
		mov     [WrapTable6], eax
		call    SaveTopLines
		mov     eax, [RowBytes]
		call    AimLine1
		mov     eax, [RowBytes]
		add     eax, eax
		call    AimLine2
		mov     ebp, DWORD PTR [FireBits]
		mov     ebx, DWORD PTR [RowCount]
		sub     ebx, 2
		mov     eax, [RowBytes]
		mul     ebx
		mov     [WrapBlock], eax
		add     eax, ebp
		mov     [BlockEnd], eax
		call    WrapRows
		mov     eax, OFFSET TopLines
		sub     eax, DWORD PTR [FireBits]
		sub     eax, DWORD PTR [WrapBlock]
		call    AimLine2
		mov     eax, [RowBytes]
		add     DWORD PTR [BlockEnd], eax
		call    WrapRows
		mov     eax, OFFSET TopLines
		sub     eax, DWORD PTR [FireBits]
		sub     eax, DWORD PTR [WrapBlock]
		sub     eax, DWORD PTR [RowBytes]
		call    AimLine1
		mov     eax, [RowBytes]
		add     DWORD PTR [BlockEnd], eax
		call    WrapRows
		ret

; Copies the top two rows into TopLines.
SaveTopLines:
		mov     ecx, DWORD PTR [RowBytes]
		mov     esi, DWORD PTR [FireBits]
		mov     edi, OFFSET TopLines
		shr     ecx, 1
		rep     movs DWORD PTR es:[edi], DWORD PTR [esi]
		ret

; Points the loop's first-row cells at the row EAX bytes below the pixel.
AimLine1:
		mov     ecx, eax
		mov     [Line1Ofs2], eax
		inc     eax
		mov     [Line1Ofs3], eax
		mov     [Line1Ofs5], eax
		mov     ebx, eax
		add     ebx, 2
		mov     DWORD PTR [Line1Ofs7], ebx
		inc     eax
		mov     [Line1Ofs6], eax
		sub     eax, 2
		mov     [Line1Ofs4], eax
		mov     eax, ecx
		add     eax, DWORD PTR [RowBytes]
		dec     eax
		mov     [Line1Ofs1], eax
		mov     eax, ecx
		sub     eax, DWORD PTR [RowBytes]
		add     eax, 0
		mov     [Line1Ofs8], eax
		ret

; Points the loop's second-row cells at the row EAX bytes below the pixel.
AimLine2:
		mov     [Line2Ofs1], eax
		mov     [Line2Ofs3], eax
		mov     ebx, eax
		add     ebx, 2
		mov     DWORD PTR [Line2Ofs5], ebx
		inc     eax
		mov     [Line2Ofs4], eax
		sub     eax, 2
		mov     [Line2Ofs2], eax
		mov     [Line2Ofs6], eax
		ret
		PADCODE 4

; Updates rows from EBP up to BlockEnd. The left and right edges wrap.
WrapRows:
		mov     ecx, DWORD PTR [RowBytes]
		xor     ebx, ebx
		add     ecx, ebp
		xor     eax, eax
		mov     DWORD PTR [RowEnd], ecx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs2
		mov     esi, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs3
		mov     edi, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs1
		add     esi, eax
		add     edi, ebx
		mov     dl, BYTE PTR [esi+edi*1+PLACEHOLDER]
		PATCHPOINT WrapTable1
		jmp     SHORT WrapRows_2
		PADCODE 16
WrapRows_1:
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs4
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs2
		add     ecx, eax
		mov     esi, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs5
		mov     dh, BYTE PTR [ecx+ebx*1+PLACEHOLDER]
		PATCHPOINT WrapTable2
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs3
		add     esi, eax
		add     edi, ebx
		rol     edx, 10h
		nop
		mov     DWORD PTR [ebp-4], edx
		mov     dl, BYTE PTR [esi+edi*1+PLACEHOLDER]
		PATCHPOINT WrapTable3
WrapRows_2:
		mov     edi, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs6
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs4
		add     esi, eax
		mov     ecx, eax
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs7
		mov     dh, BYTE PTR [esi+ebx*1+PLACEHOLDER]
		PATCHPOINT WrapTable4
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs5
		add     ecx, eax
		add     edi, ebx
		shl     edx, 10h
		add     ebp, 4
		mov     esi, DWORD PTR [RowEnd]
		mov     dl, BYTE PTR [ecx+edi*1+PLACEHOLDER]
		PATCHPOINT WrapTable5
		mov     edi, eax
		cmp     ebp, esi
		jb      SHORT WrapRows_1
		mov     al, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line1Ofs8
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT Line2Ofs6
		add     ecx, eax
		mov     esi, DWORD PTR [BlockEnd]
		PADCODE 4
		mov     dh, BYTE PTR [ecx+ebx*1+PLACEHOLDER]
		PATCHPOINT WrapTable6
		ror     edx, 10h
		cmp     ebp, esi
		mov     DWORD PTR [ebp-4], edx
		jb      WrapRows
		ret
		PADCODE 4

;-----------------------------------------------------------------------------
; Slow fire: as above, but the four cells all come from the next row, so the
; flames climb one row per update instead of two.
;-----------------------------------------------------------------------------

SlowFire:
		mov     eax, [FireTable]
		mov     [SlowTable4], eax
		mov     [SlowTable2], eax
		mov     [SlowTable5], eax
		mov     [SlowTable6], eax
		mov     [SlowTable3], eax
		mov     [SlowTable7], eax
		call    SaveTopLine
		mov     eax, [RowBytes]
		dec     eax
		mov     [SlowTable1], eax
		mov     eax, [RowBytes]
		call    AimSlowLine
		mov     ebp, DWORD PTR [FireBits]
		mov     ebx, DWORD PTR [RowCount]
		sub     ebx, 1
		mov     eax, [RowBytes]
		mul     ebx
		mov     [SlowBlock], eax
		add     eax, ebp
		mov     [BlockEnd], eax
		call    SlowRows
		mov     eax, OFFSET TopLines
		sub     eax, DWORD PTR [FireBits]
		sub     eax, DWORD PTR [SlowBlock]
		call    AimSlowLine
		mov     eax, [RowBytes]
		add     DWORD PTR [BlockEnd], eax
		call    SlowRows
		ret

; Copies the top row into TopLines.
SaveTopLine:
		mov     ecx, DWORD PTR [RowBytes]
		mov     esi, DWORD PTR [FireBits]
		mov     edi, OFFSET TopLines
		shr     ecx, 2
		rep     movs DWORD PTR es:[edi], DWORD PTR [esi]
		ret

; Points the loop's cells at the row EAX bytes below the pixel.
AimSlowLine:
		mov     [SlowOfs1], eax
		mov     [SlowOfs3], eax
		mov     ebx, eax
		add     ebx, 2
		mov     DWORD PTR [SlowOfs5], ebx
		inc     eax
		mov     [SlowOfs4], eax
		sub     eax, 2
		mov     [SlowOfs2], eax
		mov     [SlowOfs6], eax
		ret
		PADCODE 16

; Updates rows from EBP up to BlockEnd. The left and right edges wrap.
SlowRows:
		mov     ecx, DWORD PTR [RowBytes]
		xor     ebx, ebx
		add     ecx, ebp
		xor     eax, eax
		mov     DWORD PTR [RowEnd], ecx
		mov     al, BYTE PTR [ebp+0]
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowTable1
		mov     [FirstCell], eax
		mov     esi, eax
		mov     al, BYTE PTR [ebp+1]
		mov     edi, ebx
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs1
		add     esi, eax
		add     edi, ebx
		mov     dl, BYTE PTR [esi+edi*1+PLACEHOLDER]
		PATCHPOINT SlowTable2
		jmp     SHORT SlowRows_2
		PADCODE 4
SlowRows_1:
		mov     al, BYTE PTR [ebp+0]
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs2
		add     ecx, eax
		mov     esi, eax
		mov     al, BYTE PTR [ebp+1]
		mov     dh, BYTE PTR [ecx+ebx*1+PLACEHOLDER]
		PATCHPOINT SlowTable3
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs3
		add     esi, eax
		add     edi, ebx
		ror     edx, 10h
		nop
		mov     DWORD PTR [ebp-4], edx
		mov     dl, BYTE PTR [esi+edi*1+PLACEHOLDER]
		PATCHPOINT SlowTable4
SlowRows_2:
		mov     edi, eax
		mov     al, BYTE PTR [ebp+2]
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs4
		add     esi, eax
		mov     ecx, eax
		mov     al, BYTE PTR [ebp+3]
		mov     dh, BYTE PTR [esi+ebx*1+PLACEHOLDER]
		PATCHPOINT SlowTable5
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs5
		add     ecx, eax
		add     edi, ebx
		shl     edx, 10h
		add     ebp, 4
		mov     esi, DWORD PTR [RowEnd]
		mov     dl, BYTE PTR [ecx+edi*1+PLACEHOLDER]
		PATCHPOINT SlowTable6
		mov     edi, eax
		cmp     ebp, esi
		jb      SHORT SlowRows_1
		mov     eax, [FirstCell]
		mov     bl, BYTE PTR [ebp+PLACEHOLDER]
		PATCHPOINT SlowOfs6
		add     ecx, eax
		mov     esi, DWORD PTR [BlockEnd]
		nop
		mov     dh, BYTE PTR [ecx+ebx*1+PLACEHOLDER]
		PATCHPOINT SlowTable7
		ror     edx, 10h
		cmp     ebp, esi
		mov     DWORD PTR [ebp-4], edx
		jb      SlowRows
		ret

;-----------------------------------------------------------------------------
; Entry points. They copy the arguments into the variables above and call the
; patched loops with every register free.
;-----------------------------------------------------------------------------

.CODE

; void CalcWrapFire( BYTE* Bits, BYTE* Table, DWORD XSize, DWORD YSize )
; FUNCTION: FIRE 0x1050E8A0
CalcWrapFire PROC Bits:DWORD, Table:DWORD, XSize:DWORD, YSize:DWORD
		mov     eax, Bits
		mov     ecx, Table
		mov     [FireBits], eax
		mov     [FireTable], ecx
		mov     eax, XSize
		mov     ecx, YSize
		mov     [RowBytes], eax
		mov     [RowCount], ecx
		push    ebx
		push    ebp
		push    esi
		push    edi
		call    WrapFire
		pop     edi
		pop     esi
		pop     ebp
		pop     ebx
		ret
CalcWrapFire ENDP

; void CalcSlowFire( BYTE* Bits, BYTE* Table, DWORD XSize, DWORD YSize )
; FUNCTION: FIRE 0x1050E8D4
CalcSlowFire PROC Bits:DWORD, Table:DWORD, XSize:DWORD, YSize:DWORD
		mov     eax, Bits
		mov     ecx, Table
		mov     [FireBits], eax
		mov     [FireTable], ecx
		mov     eax, XSize
		mov     ecx, YSize
		mov     [RowBytes], eax
		mov     [RowCount], ecx
		push    ebx
		push    ebp
		push    esi
		push    edi
		call    SlowFire
		pop     edi
		pop     esi
		pop     ebp
		pop     ebx
		ret
CalcSlowFire ENDP

END
