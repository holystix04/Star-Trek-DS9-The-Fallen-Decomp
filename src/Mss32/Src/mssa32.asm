;=============================================================================
; mssa32.asm: the software mixer's inner loops and the IMA ADPCM decoders.
;
; Part of a reconstruction of the Miles Sound System 6.0d DLL
; (Mss32.dll) shipped with Star Trek: Deep Space Nine - The Fallen. The
; routines below were recovered from the shipped binary and assemble to its
; exact bytes.
;
; MIXER_merge adds one sample's data into the 32-bit mix buffer. The work is
; done by one of 128 loops, chosen by the operation flags (M_* in mssint.h):
; the upper four bits (source stereo, volume scaling, resampling, swapped
; channels) pick one of 16 procedures, and the lower three (destination
; stereo, 16-bit source, filtering) one of 8 cases inside it. All 128 loops
; come from the two macros MIX_PLAIN and MIX_FILTER.
;
; The ADPCM decoders turn IMA ADPCM blocks into 16-bit (or 8-bit) PCM with
; two precomputed tables: the signed step for every (step index, nibble)
; pair, and the step index that follows it.
;
; Build: jwasm -coff -Cp
;=============================================================================

.686
.MMX
.MODEL FLAT

; Mixer operation flags, as in mssint.h.
M_DEST_STEREO	EQU 01h
M_SRC_16	EQU 02h
M_FILTER	EQU 04h
M_SRC_STEREO	EQU 08h
M_VOL_SCALING	EQU 10h
M_RESAMPLE	EQU 20h
M_ORDER		EQU 40h

; Fixed point: rates and positions are 16.16, and mixed samples sit in the
; buffer 11 bits up, which leaves headroom for many voices.
ONE		EQU 10000h
MIX_SHIFT	EQU 11

PUBLIC _MSS_detect_MMX
PUBLIC _MIXER_startup
PUBLIC _MIXER_shutdown
PUBLIC _MIXER_flush
PUBLIC _MIXER_merge
PUBLIC _MIXER_copy
PUBLIC _DecodeADPCM_MONO
PUBLIC _DecodeADPCM_STEREO
PUBLIC _DecodeADPCM_MONO_8

;=============================================================================
; Data
;=============================================================================

.DATA

; The state of the current MIXER_merge call, shared with the mix loops.
step_fract	DD 0		; fractional source step per output frame, in the top 16 bits
step_whole_1	DD 0		; whole source step + 1 frame, in bytes (when the fraction carries)
step_whole	DD 0		; whole source step, in bytes
mix_op		DD 0		; the operation flags
vol_left	DD 0		; left (or mono) volume
vol_right	DD 0		; right volume
src_end		DD 0		; end of the source data
dest_end	DD 0		; end of the mix buffer
mix_rate	DD 0		; playback ratio, 16.16
prev_left	DD 0		; the last left (or mono) sample, carried between calls
prev_right	DD 0		; the last right sample
mix_spare	DD 0		; saved and restored with the rest, but never used

; Reciprocals for averaging: recip[n] = 65536 / n (and recip[0] = 65536).
recip		DD ONE
cnt = 1
REPT 255
		DD ONE / cnt
cnt = cnt + 1
ENDM

; adpcm_delta[index * 16 + nibble]: what the nibble adds to the predicted
; sample at that step index. Bit 3 of the nibble is the sign, bits 2-0
; select step, step/2 and step/4 on top of step/8. One row:
DELTA_ROW MACRO stp
	nib = 0
	REPT 16
		dlt = stp SHR 3
		IF nib AND 4
			dlt = dlt + stp
		ENDIF
		IF nib AND 2
			dlt = dlt + (stp SHR 1)
		ENDIF
		IF nib AND 1
			dlt = dlt + (stp SHR 2)
		ENDIF
		IF nib AND 8
			dlt = -dlt
		ENDIF
		DW dlt AND 0FFFFh
		nib = nib + 1
	ENDM
ENDM

; The rows, for the 89 IMA ADPCM step sizes (in three lists: JWasm limits
; the tokens on a line).
adpcm_delta	LABEL WORD
FOR stp, <7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118>
	DELTA_ROW stp
ENDM
FOR stp, <130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066>
	DELTA_ROW stp
ENDM
FOR stp, <2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767>
	DELTA_ROW stp
ENDM

; adpcm_next[index * 16 + nibble]: the step index after that nibble. Small
; nibbles step down one, large ones up by 2, 4, 6 or 8; clamped to 0-88.
adpcm_next	LABEL BYTE
idx = 0
REPT 89
nib = 0
REPT 16
IF (nib AND 7) LT 4
nxt = idx - 1
ELSE
nxt = idx + (nib AND 3) * 2 + 2
ENDIF
IF nxt LT 0
nxt = 0
ENDIF
IF nxt GT 88
nxt = 88
ENDIF
		DB nxt
nib = nib + 1
ENDM
idx = idx + 1
ENDM

;=============================================================================
; The mix loops
;
; On entry (from MIXER_merge): esi = source, edi = mix buffer, ecx = end of
; the mix buffer, edx = source position fraction (16.16, the fraction in the
; top 16 bits while resampling). On exit esi, edi and edx are the new
; positions; the filtered cases leave the averaging fraction in ecx.
;=============================================================================

.CODE

; Mixing a frame: scale by the volume (or just shift up), then add.
SCALE_MONO MACRO ops, r
	IF ops AND M_VOL_SCALING
		imul	r, [vol_left]
	ELSE
		shl	r, MIX_SHIFT
	ENDIF
ENDM

SCALE_STEREO MACRO ops, l, r
	IF ops AND M_VOL_SCALING
		imul	l, [vol_left]
		imul	r, [vol_right]
	ELSE
		shl	l, MIX_SHIFT
		shl	r, MIX_SHIFT
	ENDIF
ENDM

ADD_STEREO MACRO ops, l, r
	IF ops AND M_ORDER
		add	[edi], r
		add	[edi+4], l
	ELSE
		add	[edi], l
		add	[edi+4], r
	ENDIF
ENDM

; Sizes of one source and one destination frame, in bytes.
FRAME_SIZES MACRO ops
	src_frame = 1
	IF ops AND M_SRC_STEREO
		src_frame = src_frame * 2
	ENDIF
	IF ops AND M_SRC_16
		src_frame = src_frame * 2
	ENDIF
	IF ops AND M_DEST_STEREO
		dest_frame = 8
	ELSE
		dest_frame = 4
	ENDIF
ENDM

; Step the source by the whole step plus the fraction's carry. Byte frames
; add the carry with adc; larger frames pick step_whole_1 instead (eax is -1
; when the fraction carried).
NEXT_RESAMPLED MACRO
	add	edx, [step_fract]
	IF src_frame EQ 1
		lea	edi, [edi+dest_frame]
		adc	esi, [step_whole]
	ELSE
		sbb	eax, eax
		lea	edi, [edi+dest_frame]
		add	esi, [step_whole+eax*4]
	ENDIF
ENDM

NEXT_FRAME MACRO
	IF src_frame EQ 1
		inc	esi
	ELSE
		add	esi, src_frame
	ENDIF
ENDM

;-----------------------------------------------------------------------------
; MIX_PLAIN: one source frame per output frame, stepping through the source
; at the playback rate (or one frame at a time without M_RESAMPLE). 8-bit
; samples are unsigned; they become signed 16-bit by going through ah.
;-----------------------------------------------------------------------------

MIX_PLAIN MACRO ops, last, done
	LOCAL top
	FRAME_SIZES ops
top:
	IF (ops AND M_SRC_16) EQ 0
		IF ops AND M_SRC_STEREO
			xor	eax, eax
			xor	ebx, ebx
			mov	ah, [esi]
			mov	bh, [esi+1]
			xor	eax, 8000h
			xor	ebx, 8000h
			IF ops AND M_DEST_STEREO
				movsx	eax, ax
				movsx	ebx, bx
				SCALE_STEREO ops, eax, ebx
				ADD_STEREO ops, eax, ebx
			ELSE
				movsx	ebx, bx
				movsx	eax, ax
				SCALE_STEREO ops, eax, ebx
				add	ebx, eax
				add	[edi], ebx
			ENDIF
		ELSE
			xor	eax, eax
			mov	ah, [esi]
			xor	eax, 8000h
			movsx	ebx, ax
			IF ops AND M_DEST_STEREO
				mov	eax, ebx
				SCALE_STEREO ops, eax, ebx
				ADD_STEREO ops, eax, ebx
			ELSE
				SCALE_MONO ops, ebx
				add	[edi], ebx
			ENDIF
		ENDIF
	ELSE
		movsx	eax, WORD PTR [esi]
		IF ops AND M_SRC_STEREO
			movsx	ebx, WORD PTR [esi+2]
			SCALE_STEREO ops, eax, ebx
			IF ops AND M_DEST_STEREO
				ADD_STEREO ops, eax, ebx
			ELSE
				add	eax, ebx
				add	[edi], eax
			ENDIF
		ELSE
			IF ops AND M_DEST_STEREO
				mov	ebx, eax
				SCALE_STEREO ops, eax, ebx
				ADD_STEREO ops, eax, ebx
			ELSE
				SCALE_MONO ops, eax
				add	[edi], eax
			ENDIF
		ENDIF
	ENDIF
	IF ops AND M_RESAMPLE
		NEXT_RESAMPLED
	ELSE
		lea	edi, [edi+dest_frame]
		NEXT_FRAME
	ENDIF
	cmp	edi, ecx
	jae	done
	cmp	esi, [src_end]
	jb	top
	IF last EQ 0
		jmp	done
	ENDIF
ENDM

;-----------------------------------------------------------------------------
; MIX_FILTER: the same with a simple filter, whatever M_RESAMPLE says.
; Played faster than 1:1, every output frame is the average of the source
; frames it covers (ecx counts the rate's fraction, ebx the frames summed in
; edx and ebp). Played at 1:1 or slower, output frames are interpolated
; linearly between the previous and the current source frame. Either way
; the last frame is kept in prev_left/prev_right for the next call.
;-----------------------------------------------------------------------------

; Load a source frame (8-bit: unsigned to signed) for interpolation.
LOAD_INTERP MACRO ops
	IF ops AND M_SRC_16
		movsx	eax, WORD PTR [esi]
		IF ops AND M_SRC_STEREO
			movsx	ebx, WORD PTR [esi+2]
		ENDIF
	ELSEIF ops AND M_SRC_STEREO
		xor	eax, eax
		xor	ebx, ebx
		mov	ah, [esi]
		mov	bh, [esi+1]
		xor	eax, 8000h
		xor	ebx, 8000h
		movsx	eax, ax
		movsx	ebx, bx
	ELSE
		xor	eax, eax
		mov	ah, [esi]
		xor	eax, 8000h
		cwde
	ENDIF
ENDM

MIX_FILTER MACRO ops, last, done
	LOCAL average, gather, interpolate
	FRAME_SIZES ops
	cmp	[mix_rate], ONE
	jle	interpolate

	; Averaging: start the sums with the current frame.
	mov	ecx, edx
	IF ops AND M_SRC_16
		movsx	edx, WORD PTR [esi]
		IF ops AND M_SRC_STEREO
			movsx	ebp, WORD PTR [esi+2]
		ENDIF
	ELSE
		xor	eax, eax
		mov	ah, [esi]
		xor	eax, 8000h
		movsx	edx, ax
		IF ops AND M_SRC_STEREO
			mov	ah, [esi+1]
			xor	eax, 8000h
			movsx	ebp, ax
		ENDIF
	ENDIF
	mov	ebx, 1
average:
	cmp	edi, [dest_end]
	jae	done
	mov	eax, edx
	imul	[recip+ebx*4]
	shrd	eax, edx, 16
	mov	[prev_left], eax
	IF ops AND M_SRC_STEREO
		mov	eax, ebp
		imul	[recip+ebx*4]
		shrd	eax, edx, 16
		mov	[prev_right], eax
		mov	edx, eax
		mov	eax, [prev_left]
		SCALE_STEREO ops, eax, edx
		IF ops AND M_DEST_STEREO
			ADD_STEREO ops, eax, edx
		ELSE
			add	eax, edx
			add	[edi], eax
		ENDIF
	ELSEIF ops AND M_DEST_STEREO
		mov	edx, eax
		SCALE_STEREO ops, eax, edx
		ADD_STEREO ops, eax, edx
	ELSE
		SCALE_MONO ops, eax
		add	[edi], eax
	ENDIF
	add	ecx, [mix_rate]
	xor	edx, edx
	IF (ops AND (M_SRC_STEREO OR M_SRC_16 OR M_DEST_STEREO)) EQ (M_SRC_STEREO OR M_SRC_16 OR M_DEST_STEREO)
		xor	ebp, ebp
		xor	ebx, ebx
	ELSE
		xor	ebx, ebx
		IF ops AND M_SRC_STEREO
			xor	ebp, ebp
		ENDIF
	ENDIF
	lea	edi, [edi+dest_frame]
gather:
	cmp	ecx, ONE
	jl	average
	sub	ecx, ONE
	NEXT_FRAME
	cmp	esi, [src_end]
	jae	done
	IF ops AND M_SRC_16
		movsx	eax, WORD PTR [esi]
		add	edx, eax
		IF ops AND M_SRC_STEREO
			movsx	eax, WORD PTR [esi+2]
			add	ebp, eax
		ENDIF
	ELSE
		xor	eax, eax
		mov	ah, [esi]
		xor	eax, 8000h
		cwde
		add	edx, eax
		IF ops AND M_SRC_STEREO
			; The stereo-to-stereo loop sums the left byte into the right
			; channel too; kept as shipped.
			IF ops AND M_DEST_STEREO
				mov	ah, [esi]
			ELSE
				mov	ah, [esi+1]
			ENDIF
			xor	eax, 8000h
			cwde
			add	ebp, eax
		ENDIF
	ENDIF
	inc	ebx
	jmp	gather

	; Interpolation: weight the previous frame by 1 - fraction and the
	; current one by the fraction (the top 16 bits of edx).
interpolate:
	LOAD_INTERP ops
	mov	ecx, [prev_left]
	IF ops AND M_SRC_STEREO
		mov	ebp, [prev_right]
	ENDIF
	mov	[prev_left], eax
	IF ops AND M_SRC_STEREO
		mov	[prev_right], ebx
	ENDIF
	mov	eax, edx
	mov	ebx, 0FFFFh
	shr	eax, 16
	sub	ebx, eax
	IF ops AND M_SRC_STEREO
		push	eax
		push	ebx
	ENDIF
	imul	ebx, ecx
	imul	eax, [prev_left]
	sar	ebx, 16
	sar	eax, 16
	add	eax, ebx
	IF ops AND M_SRC_STEREO
		pop	ebx
		pop	ecx
		imul	ebx, ebp
		imul	ecx, [prev_right]
		sar	ebx, 16
		sar	ecx, 16
		add	ebx, ecx
		SCALE_STEREO ops, eax, ebx
		IF ops AND M_DEST_STEREO
			ADD_STEREO ops, eax, ebx
		ELSE
			add	eax, ebx
			add	[edi], eax
		ENDIF
	ELSEIF ops AND M_DEST_STEREO
		mov	ebx, eax
		SCALE_STEREO ops, eax, ebx
		ADD_STEREO ops, eax, ebx
	ELSE
		SCALE_MONO ops, eax
		add	[edi], eax
	ENDIF
	NEXT_RESAMPLED
	cmp	edi, [dest_end]
	jae	done
	cmp	esi, [src_end]
	jb	interpolate
	IF last EQ 0
		jmp	done
	ENDIF
ENDM

;-----------------------------------------------------------------------------
; One mix procedure: the upper flags are fixed, the lower three pick a case.
;-----------------------------------------------------------------------------

MIX_PROC MACRO proc_no
	LOCAL c0, c1, c2, c3, c4, c5, c6, c7, done
	ops = proc_no SHL 3	; the procedure's flags; the case adds the low three
mix_proc_&proc_no:
	push	ebp
	mov	ebx, [mix_op]
	and	ebx, M_DEST_STEREO OR M_SRC_16 OR M_FILTER
	jmp	DWORD PTR cs:[mix_cases_&proc_no+ebx*4]
mix_cases_&proc_no	DD c0, c1, c2, c3, c4, c5, c6, c7
c0:	MIX_PLAIN %(ops), 0, done
c1:	MIX_PLAIN %(ops OR M_DEST_STEREO), 0, done
c2:	MIX_PLAIN %(ops OR M_SRC_16), 0, done
c3:	MIX_PLAIN %(ops OR M_SRC_16 OR M_DEST_STEREO), 0, done
c4:	MIX_FILTER %(ops OR M_FILTER), 0, done
c5:	MIX_FILTER %(ops OR M_FILTER OR M_DEST_STEREO), 0, done
c6:	MIX_FILTER %(ops OR M_FILTER OR M_SRC_16), 0, done
c7:	MIX_FILTER %(ops OR M_FILTER OR M_SRC_16 OR M_DEST_STEREO), 1, done
done:
	pop	ebp
	ret
ENDM

; The procedures, by operation flags >> 3.
mix_procs	DD mix_proc_0, mix_proc_1, mix_proc_2, mix_proc_3
		DD mix_proc_4, mix_proc_5, mix_proc_6, mix_proc_7
		DD mix_proc_8, mix_proc_9, mix_proc_10, mix_proc_11
		DD mix_proc_12, mix_proc_13, mix_proc_14, mix_proc_15

proc_no = 0
REPT 16
	MIX_PROC %proc_no
proc_no = proc_no + 1
ENDM

;=============================================================================
; The mixer provider's entry points (registered with RIB in mssdll.c). They
; are stdcall, but exported under their bare names.
;=============================================================================

; Saves the registers every entry point keeps, segment registers included.
SAVE_REGS MACRO
	push	ebx
	push	esi
	push	edi
	push	ds
	push	es
ENDM

RESTORE_REGS MACRO
	pop	es
	pop	ds
	pop	edi
	pop	esi
	pop	ebx
ENDM

;-----------------------------------------------------------------------------
; U32 MSS_detect_MMX(void): 1 when the CPU has MMX. CPUID exists only when
; bit 21 of EFLAGS (ID) can be flipped.
;-----------------------------------------------------------------------------

_MSS_detect_MMX:
	SAVE_REGS
	pushfd
	pop	eax
	mov	ebx, eax
	xor	eax, 200000h
	push	eax
	popfd
	pushfd
	pop	eax
	push	ebx
	popfd
	cmp	eax, ebx
	je	no_mmx
	mov	eax, 1
	cpuid
	test	edx, 800000h
	je	no_mmx
	mov	eax, 1
	RESTORE_REGS
	ret
no_mmx:
	mov	eax, 0
	RESTORE_REGS
	ret

;-----------------------------------------------------------------------------
; MIXER_startup, MIXER_shutdown: nothing to set up or free.
;-----------------------------------------------------------------------------

_MIXER_startup:
	SAVE_REGS
	mov	eax, 0
	RESTORE_REGS
	ret

_MIXER_shutdown:
	SAVE_REGS
	mov	eax, 0
	RESTORE_REGS
	ret

;-----------------------------------------------------------------------------
; void MIXER_flush(S32* dest, S32 len, S32* reverb, S32 reverb_level, U32 MMX)
; Clears the mix buffer (len bytes) or, with a reverb level, fills it with
; the reverb buffer scaled by reverb_level / 128.
;-----------------------------------------------------------------------------

fl_dest		EQU <DWORD PTR [ebp+8]>
fl_len		EQU <DWORD PTR [ebp+12]>
fl_reverb	EQU <DWORD PTR [ebp+16]>
fl_level	EQU <DWORD PTR [ebp+20]>

_MIXER_flush:
	push	ebp
	mov	ebp, esp
	SAVE_REGS
	cld
	push	ds
	pop	es
	mov	edi, fl_dest
	mov	ecx, fl_len
	cmp	fl_level, 0
	jne	flush_reverb
	mov	eax, 0
	push	ecx
	and	ecx, 3
	rep stosb
	pop	ecx
	shr	ecx, 2
	rep stosd
	RESTORE_REGS
	leave
	ret	20
flush_reverb:
	shr	ecx, 2
	mov	esi, fl_reverb
flush_loop:
	mov	eax, [esi]
	imul	fl_level
	shrd	eax, edx, 7
	mov	[edi], eax
	add	esi, 4
	add	edi, 4
	dec	ecx
	jne	flush_loop
	RESTORE_REGS
	leave
	ret	20

;-----------------------------------------------------------------------------
; void MIXER_merge(const void** src, U32* src_fract, const void* src_end,
;                  S32** dest, void* dest_end, S32* left_val, S32* right_val,
;                  S32 playback_ratio, S32 scale_left, S32 scale_right,
;                  U32 operation, U32 MMX)
; Mixes from *src into *dest until either end, then writes back both
; positions, the fraction and the last frame. The shared state is saved and
; restored around the call, so a mix loop can be reentered.
;-----------------------------------------------------------------------------

mg_src		EQU <DWORD PTR [ebp+8]>
mg_fract	EQU <DWORD PTR [ebp+12]>
mg_src_end	EQU <DWORD PTR [ebp+16]>
mg_dest		EQU <DWORD PTR [ebp+20]>
mg_dest_end	EQU <DWORD PTR [ebp+24]>
mg_left_val	EQU <DWORD PTR [ebp+28]>
mg_right_val	EQU <DWORD PTR [ebp+32]>
mg_ratio	EQU <DWORD PTR [ebp+36]>
mg_scale_left	EQU <DWORD PTR [ebp+40]>
mg_scale_right	EQU <DWORD PTR [ebp+44]>
mg_op		EQU <DWORD PTR [ebp+48]>

_MIXER_merge:
	push	ebp
	mov	ebp, esp
	SAVE_REGS
	; The third saved value starts one byte into step_whole_1 (so step_whole
	; itself is not saved); kept as shipped.
	push	[step_fract]
	push	[step_whole_1]
	push	DWORD PTR [step_whole_1+1]
	push	[mix_op]
	push	[vol_left]
	push	[vol_right]
	push	[src_end]
	push	[dest_end]
	push	[mix_rate]
	push	[prev_left]
	push	[prev_right]
	push	[mix_spare]

	; Split the ratio: fraction to the top of step_fract, whole frames
	; to bytes.
	mov	eax, mg_ratio
	mov	ebx, eax
	shr	ebx, 16
	shl	eax, 16
	mov	[step_fract], eax
	mov	eax, ebx
	inc	ebx
	test	mg_op, M_SRC_STEREO
	je	@F
	shl	eax, 1
	shl	ebx, 1
@@:
	test	mg_op, M_SRC_16
	je	@F
	shl	eax, 1
	shl	ebx, 1
@@:
	mov	[step_whole_1], ebx
	mov	[step_whole], eax

	; Averaging keeps the fraction as it is; the other loops want it in
	; the top 16 bits, where it carries into the source pointer.
	mov	ebx, mg_fract
	mov	edx, [ebx]
	test	mg_op, M_FILTER
	je	merge_shift
	cmp	mg_ratio, ONE
	jg	merge_fract_ok
merge_shift:
	shl	edx, 16
merge_fract_ok:
	mov	ebx, mg_left_val
	mov	eax, [ebx]
	mov	[prev_left], eax
	mov	ebx, mg_right_val
	mov	eax, [ebx]
	mov	[prev_right], eax

	mov	ebx, mg_src
	mov	esi, [ebx]
	cmp	esi, mg_src_end
	mov	edi, 0
	jae	merge_done
	mov	ebx, mg_dest
	mov	edi, [ebx]
	mov	ecx, mg_dest_end
	cmp	edi, ecx
	jae	merge_done
	mov	eax, mg_scale_left
	mov	ebx, mg_scale_right
	mov	[vol_left], eax
	mov	[vol_right], ebx
	mov	eax, mg_src_end
	mov	ebx, mg_dest_end
	mov	[src_end], eax
	mov	[dest_end], ebx
	mov	eax, mg_ratio
	mov	[mix_rate], eax
	mov	eax, mg_op
	mov	[mix_op], eax
	shr	eax, 3
	call	DWORD PTR cs:[mix_procs+eax*4]

merge_done:
	test	mg_op, M_FILTER
	je	merge_unshift
	cmp	mg_ratio, ONE
	jle	merge_unshift
	mov	edx, ecx
	jmp	merge_store
merge_unshift:
	shr	edx, 16
merge_store:
	mov	ebx, mg_src
	mov	[ebx], esi
	mov	ebx, mg_dest
	mov	[ebx], edi
	mov	ebx, mg_fract
	mov	[ebx], edx
	mov	eax, [prev_left]
	mov	ebx, mg_left_val
	mov	[ebx], eax
	mov	eax, [prev_right]
	mov	ebx, mg_right_val
	mov	[ebx], eax

	pop	[mix_spare]
	pop	[prev_right]
	pop	[prev_left]
	pop	[mix_rate]
	pop	[dest_end]
	pop	[src_end]
	pop	[vol_right]
	pop	[vol_left]
	pop	[mix_op]
	pop	DWORD PTR [step_whole_1+1]
	pop	[step_whole_1]
	pop	[step_fract]
	RESTORE_REGS
	leave
	ret	48

;-----------------------------------------------------------------------------
; void MIXER_copy(const S32* src, S32 src_len, void* dest, U32 operation,
;                 U32 MMX)
; Converts the mix buffer (src_len bytes) to the output format: 16-bit
; (operation bit 0) or 8-bit unsigned, clipped. With MMX, blocks of four
; samples go through the saturating packs first.
;-----------------------------------------------------------------------------

cp_src		EQU <DWORD PTR [ebp+8]>
cp_len		EQU <DWORD PTR [ebp+12]>
cp_dest		EQU <DWORD PTR [ebp+16]>
cp_op		EQU <DWORD PTR [ebp+20]>
cp_mmx		EQU <DWORD PTR [ebp+24]>

_MIXER_copy:
	push	ebp
	mov	ebp, esp
	SAVE_REGS
	mov	esi, cp_src
	mov	edi, cp_dest
	mov	ecx, cp_len
	cmp	ecx, 0
	je	copy_done
	add	ecx, esi
	cmp	cp_mmx, 0
	je	copy_tail
	mov	eax, cp_len
	shr	eax, 4
	je	copy_tail
	test	cp_op, 1
	je	copy_mmx_8

copy_mmx_16:
	movq	mm0, [esi]
	psrad	mm0, MIX_SHIFT
	movq	mm1, [esi+8]
	psrad	mm1, MIX_SHIFT
	packssdw mm0, mm1
	movq	[edi], mm0
	add	edi, 8
	add	esi, 16
	dec	eax
	jne	copy_mmx_16
	emms
	jmp	copy_tail

copy_mmx_8:
	mov	ebx, 80808080h		; flips signed bytes to unsigned
	movd	mm2, ebx
copy_mmx_8_loop:
	movq	mm0, [esi]
	psrad	mm0, MIX_SHIFT
	movq	mm1, [esi+8]
	psrad	mm1, MIX_SHIFT
	packssdw mm0, mm1
	psraw	mm0, 8
	packsswb mm0, mm0
	pxor	mm0, mm2
	movd	[edi], mm0
	add	edi, 4
	add	esi, 16
	dec	eax
	jne	copy_mmx_8_loop
	emms

	; What MMX left (or everything), one sample at a time.
copy_tail:
	cmp	esi, ecx
	jae	copy_done
	test	cp_op, 1
	je	copy_8

copy_16:
	mov	eax, [esi]
	add	edi, 2
	sar	eax, MIX_SHIFT
	add	esi, 4
	cmp	eax, 32767
	jg	copy_16_high
	cmp	eax, -32768
	jl	copy_16_low
	mov	[edi-2], ax
	cmp	esi, ecx
	jb	copy_16
	jmp	copy_done
copy_16_high:
	mov	WORD PTR [edi-2], 32767
	cmp	esi, ecx
	jb	copy_16
	jmp	copy_done
copy_16_low:
	mov	WORD PTR [edi-2], 8000h
	cmp	esi, ecx
	jb	copy_16
	jmp	copy_done

copy_8:
	mov	eax, [esi]
	inc	edi
	sar	eax, MIX_SHIFT
	add	esi, 4
	cmp	eax, 32767
	jg	copy_8_high
	cmp	eax, -32768
	jl	copy_8_low
	xor	eax, 8000h
	mov	[edi-1], ah
	cmp	esi, ecx
	jb	copy_8
	jmp	copy_done
copy_8_high:
	mov	BYTE PTR [edi-1], 255
	cmp	esi, ecx
	jb	copy_8
	jmp	copy_done
copy_8_low:
	mov	BYTE PTR [edi-1], 0
	cmp	esi, ecx
	jb	copy_8
	jmp	copy_done

copy_done:
	RESTORE_REGS
	leave
	ret	20

;=============================================================================
; IMA ADPCM decoding
;
; void DecodeADPCM_xxx(void** out, const void** in, U32 out_len, U32 in_len,
;                      ADPCMDATA* adpcm)
; Decodes from *in until out_len bytes are written or in_len bytes are read,
; and advances both pointers. Every block starts with a header (the first
; sample and the step index, per channel); then each dword holds eight
; nibbles. A call can stop in the middle of a dword: the state to resume
; from is kept in the ADPCMDATA. cdecl; all registers are kept.
;
; In the loops: eax = current sample, edx = step index * 256 + the nibble's
; low bits (shifted by 4 to index the tables), ecx = the dword of nibbles,
; ebx = source, edi = output, ebp = the ADPCMDATA.
;=============================================================================

; The ADPCMDATA fields (mssint.h), from ebp.
ad_blocksize	EQU <DWORD PTR [ebp+0]>
ad_extra	EQU <BYTE PTR [ebp+4]>	; nibbles left in the current dword
ad_blockleft	EQU <DWORD PTR [ebp+8]>
ad_step		EQU <DWORD PTR [ebp+12]>
ad_savesrc	EQU <DWORD PTR [ebp+16]>
ad_sample	EQU <DWORD PTR [ebp+20]>
ad_destend	EQU <DWORD PTR [ebp+24]>
ad_srcend	EQU <DWORD PTR [ebp+28]>
ad_samplesL	EQU <DWORD PTR [ebp+32]>
ad_samplesR	EQU <DWORD PTR [ebp+36]>

; The arguments, from ebp = esp after the six pushes.
dc_out		EQU <DWORD PTR [ebp+28]>
dc_in		EQU <DWORD PTR [ebp+32]>
dc_out_len	EQU <DWORD PTR [ebp+36]>
dc_in_len	EQU <DWORD PTR [ebp+40]>
dc_adpcm	EQU <DWORD PTR [ebp+44]>

; Common entry: load the pointers, compute both ends into the ADPCMDATA,
; and resume where the last call stopped (in a dword, or in a block).
DECODE_ENTER MACRO in_dword, in_block
	push	ebx
	push	ecx
	push	edx
	push	esi
	push	edi
	push	ebp
	mov	ebp, esp
	mov	edi, dc_out
	mov	ebx, dc_in
	mov	edi, [edi]
	mov	ebx, [ebx]
	mov	esi, edi
	mov	ecx, ebx
	add	esi, dc_out_len
	add	ecx, dc_in_len
	mov	ebp, dc_adpcm
	mov	ad_destend, esi
	mov	ad_srcend, ecx
	cmp	ad_extra, 0
	ja	in_dword
	cmp	ad_blockleft, 0
	ja	in_block
ENDM

; Common exit: write back both pointers.
DECODE_LEAVE MACRO
	mov	ebp, esp
	mov	esi, dc_out
	mov	ecx, dc_in
	mov	[esi], edi
	mov	[ecx], ebx
	pop	ebp
	pop	edi
	pop	esi
	pop	edx
	pop	ecx
	pop	ebx
	ret
ENDM

; Decode the nibble in dl's top half (and cl's low half): look up the step
; for (index, nibble), set the next index into dh, add to ax with clipping.
; Leaves the clipped sample in ax; jumps to clip_low for negative overflow.
DECODE_NIBBLE MACRO stored, clip_low
	LOCAL negative, no_clip
	shr	edx, 4
	test	cl, 8
	mov	si, [adpcm_delta+edx*2]
	mov	dh, [adpcm_next+edx]
	jne	negative
	add	si, ax
	mov	dl, cl
	cmp	si, ax
	jge	no_clip
	mov	ax, 32767
	jmp	stored
negative:
	add	si, ax
	mov	dl, cl
	cmp	si, ax
	jg	clip_low
no_clip:
	mov	ax, si
ENDM

;-----------------------------------------------------------------------------
; Mono, to 16-bit (or, with to_8, to 8-bit unsigned) samples.
;-----------------------------------------------------------------------------

DECODE_MONO MACRO to_8
	LOCAL block, next_dword, load_dword, nibble, stored, out_of_src
	LOCAL out_of_dest, dest_full, leave_, clip_low, resume_block, resume_dword
	DECODE_ENTER resume_dword, resume_block

	; A block header: the first sample and the step index.
block:
	mov	edx, [ebx]
	mov	eax, edx
	mov	esi, ad_blocksize
	IF to_8
		add	dh, 128
		add	ebx, 4
		mov	[edi], dh
		sub	esi, 4
		inc	edi
		shr	edx, 8
	ELSE
		mov	[edi], dx
		add	ebx, 4
		shr	edx, 8
		sub	esi, 4
		add	edi, 2
	ENDIF
	mov	ad_blockleft, esi
	and	edx, 0FFFFh
next_dword:
	cmp	ebx, ad_srcend
	jae	out_of_src
load_dword:
	mov	ecx, [ebx]
	mov	dl, cl
	add	ebx, 4
	mov	ad_extra, 8
	shl	dl, 4
	sub	ad_blockleft, 4
nibble:
	cmp	edi, ad_destend
	jae	out_of_dest
	DECODE_NIBBLE stored, clip_low
stored:
	IF to_8
		add	ah, 128
		shr	ecx, 4
		mov	[edi], ah
		inc	edi
		sub	ah, 128
	ELSE
		shr	ecx, 4
		mov	[edi], ax
		add	edi, 2
	ENDIF
	dec	ad_extra
	jne	nibble
	cmp	edi, ad_destend
	jae	dest_full
	cmp	ad_blockleft, 0
	jne	next_dword
	cmp	ebx, ad_srcend
	jb	block
out_of_src:
	mov	ad_extra, 0
	mov	ad_step, edx
	jmp	leave_
out_of_dest:
	mov	ad_samplesL, ecx
dest_full:
	mov	ad_sample, eax
	mov	ad_step, edx
leave_:
	DECODE_LEAVE
clip_low:
	mov	ax, 8000h
	jmp	stored
resume_block:
	mov	edx, ad_step
	mov	eax, ad_sample
	jmp	load_dword
resume_dword:
	mov	ecx, ad_samplesL
	mov	eax, ad_sample
	mov	edx, ad_step
	jmp	nibble
ENDM

_DecodeADPCM_MONO:
	DECODE_MONO 0

;-----------------------------------------------------------------------------
; Stereo, to 16-bit samples. The channels alternate by dword (eight nibbles
; each). Both run side by side, the right one in the other halves of eax and
; edx (rotated in and out), its nibbles in bl.
;-----------------------------------------------------------------------------

_DecodeADPCM_STEREO:
	DECODE_ENTER st_resume_dword, st_resume_block

st_block:
	mov	eax, [ebx]
	mov	esi, ad_blocksize
	ror	eax, 16
	sub	esi, 8
	mov	edx, [ebx+4]
	mov	ad_blockleft, esi
	xchg	dx, ax
	ror	eax, 16
	add	ebx, 8
	shl	edx, 8
	mov	[edi], eax
	add	edi, 4
st_next_dwords:
	cmp	ebx, ad_srcend
	jae	st_out_of_src
st_load_dwords:
	mov	ecx, [ebx]
	add	ebx, 8
	mov	dl, cl
	mov	ad_savesrc, ebx
	shl	dl, 4
	mov	ebx, [ebx-4]
	sub	ad_blockleft, 8
	ror	edx, 16
	mov	ad_extra, 8
	mov	dl, bl
	shl	dl, 4
	ror	edx, 20
st_nibble:
	cmp	edi, ad_destend
	jae	st_out_of_dest

	; Left channel.
	mov	esi, 0FFFh
	and	esi, edx
	mov	dl, cl
	mov	dh, [adpcm_next+esi]
	test	cl, 8
	mov	si, [adpcm_delta+esi*2]
	jne	st_left_negative
	add	si, ax
	cmp	si, ax
	jge	st_left_ok
	mov	ax, 32767
	jmp	st_left_done
st_left_negative:
	add	si, ax
	cmp	si, ax
	jg	st_left_clip
st_left_ok:
	mov	ax, si
st_left_done:

	; Right channel.
	ror	edx, 16
	mov	esi, 0FFFh
	ror	eax, 16
	and	esi, edx
	mov	dl, bl
	mov	dh, [adpcm_next+esi]
	test	bl, 8
	mov	si, [adpcm_delta+esi*2]
	jne	st_right_negative
	add	si, ax
	cmp	si, ax
	jge	st_right_ok
	mov	ax, 32767
	jmp	st_right_done
st_right_negative:
	add	si, ax
	cmp	si, ax
	jg	st_right_clip
st_right_ok:
	mov	ax, si
st_right_done:
	ror	edx, 20
	ror	eax, 16
	shr	ecx, 4
	mov	[edi], eax
	shr	ebx, 4
	add	edi, 4
	dec	ad_extra
	jne	st_nibble
	mov	ebx, ad_savesrc
	cmp	edi, ad_destend
	jae	st_dest_full
	shl	edx, 4
	cmp	ad_blockleft, 0
	jne	st_next_dwords
	cmp	ebx, ad_srcend
	jb	st_block
st_out_of_src:
	mov	ad_extra, 0
	mov	ad_step, edx
	jmp	st_leave
st_out_of_dest:
	mov	ad_samplesL, ecx
	mov	ad_samplesR, ebx
	mov	ebx, ad_savesrc
st_dest_full:
	mov	ad_sample, eax
	mov	ad_step, edx
st_leave:
	DECODE_LEAVE
st_left_clip:
	mov	ax, 8000h
	jmp	st_left_done
st_right_clip:
	mov	ax, 8000h
	jmp	st_right_done
st_resume_block:
	mov	edx, ad_step
	shl	edx, 4
	mov	eax, ad_sample
	jmp	st_load_dwords
st_resume_dword:
	mov	ecx, ad_samplesL
	mov	ad_savesrc, ebx
	mov	ebx, ad_samplesR
	mov	eax, ad_sample
	mov	edx, ad_step
	jmp	st_nibble

;-----------------------------------------------------------------------------
; Mono, to 8-bit unsigned samples.
;-----------------------------------------------------------------------------

_DecodeADPCM_MONO_8:
	DECODE_MONO 1

		DB 13,10,13,10,"Miles Sound System",13,10
		DB "Copyright (C) 1991-98 RAD Game Tools, Inc.",13,10,13,10

END
