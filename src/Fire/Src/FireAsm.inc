;-----------------------------------------------------------------------------
; Helpers.
;-----------------------------------------------------------------------------

; Pads with the filler the original assembler used for ALIGN in code:
; CS-prefixed MOV EAX,EAX in threes, then MOV EAX,EAX, then NOP. JWasm fills
; 32-bit code differently, so the padding is spelled out here.
PADCODE MACRO boundary
	LOCAL count
	count = (boundary - (($ - DataStart) MOD boundary)) MOD boundary
	WHILE count GE 3
		DB 2Eh, 8Bh, 0C0h
		count = count - 3
	ENDM
	IF count EQ 2
		DB 8Bh, 0C0h
	ELSEIF count EQ 1
		DB 90h
	ENDIF
ENDM

; The routines below rewrite their own displacements and immediates before
; each run. An instruction to be patched is assembled with a placeholder big
; enough to force a 32-bit field; PATCHPOINT then steps back over that field,
; names it, and stores zero there, which is what the image holds.
PLACEHOLDER EQU 7FFFFFF0h

PATCHPOINT MACRO name
		ORG $-4
name	DD 0
ENDM

; The original assembler closed a procedure that has a stack frame with
; LEAVE; JWasm pops EBP alone when there are no locals. The entry points
; take C arguments only, so the epilogue is LEAVE and a plain RET.
LEAVEFRAME MACRO procname, flags, argbytes, localbytes, reglist, userparms
	leave
	ret
ENDM
OPTION EPILOGUE:LEAVEFRAME
