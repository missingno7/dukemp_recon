; Versions of the matrix routines behind exported pointers; matrix.cpp has the C++ ones. Points are row vectors: p' = p * M.
; __fastcall: ecx = result, edx = first operand, the rest on the stack.
%include "p3_simd.inc"

	extern	one, two, low_halves, unit_low

section .data

; Sign bit of one half of an MMX register
sign_of_high:	dd	0, 0x80000000
sign_of_low:	dd	0x80000000, 0

section .text

; void unit_matrix(matrix_t *m)
fastproc unit_matrix_fpu, 4
	xor	edx, edx
	mov	eax, ONE
	mov	[ecx + M(0,1)], edx
	mov	[ecx + M(0,0)], eax
	mov	[ecx + M(0,2)], edx
	mov	[ecx + M(0,3)], edx
	mov	[ecx + M(1,0)], edx
	mov	[ecx + M(1,1)], eax
	mov	[ecx + M(1,2)], edx
	mov	[ecx + M(1,3)], edx
	mov	[ecx + M(2,0)], edx
	mov	[ecx + M(2,1)], edx
	mov	[ecx + M(2,2)], eax
	mov	[ecx + M(2,3)], edx
	mov	[ecx + M(3,0)], edx
	mov	[ecx + M(3,1)], edx
	mov	[ecx + M(3,2)], edx
	mov	[ecx + M(3,3)], eax
	ret

	align	16
fastproc unit_matrix_mmx, 4
	movq	mm2, [unit_low]			; 1, 0
	pxor	mm0, mm0
	movq	[ecx + M(1,2)], mm0
	pxor	mm1, mm1
	movq	[ecx + M(0,2)], mm0
	movq	mm3, mm2
	movq	[ecx + M(2,0)], mm1
	psllq	mm3, 32
	movq	[ecx + M(2,2)], mm2
	movq	[ecx + M(3,0)], mm0
	movq	[ecx + M(3,2)], mm3
	movq	[ecx + M(0,0)], mm2
	movq	[ecx + M(1,0)], mm3
	emms
	ret

	align	16
; void translate_matrix(matrix_t *m, const vec3_t &v): unit matrix with v in row 3
fastproc translate_matrix_fpu, 8
	push	edi
	push	ecx
	push	esi
	mov	edi, ecx
	mov	esi, ecx
	mov	ecx, 16
	xor	eax, eax
	rep stosd
	mov	eax, ONE
	mov	ecx, [edx + vec3.x]
	mov	edi, [edx + vec3.z]
	mov	edx, [edx + vec3.y]
	mov	[esi + M(3,3)], eax
	mov	[esi + M(2,2)], eax
	mov	[esi + M(1,1)], eax
	mov	[esi + M(0,0)], eax
	mov	[esi + M(3,0)], ecx
	mov	[esi + M(3,1)], edx
	mov	[esi + M(3,2)], edi
	pop	esi
	pop	ecx
	pop	edi
	ret

	align	16
fastproc translate_matrix_mmx, 8
	movq	mm5, [edx + vec3.x]
	pxor	mm7, mm7
	movq	mm4, [unit_low]
	pxor	mm6, mm6
	movd	mm2, [edx + vec3.z]
	pxor	mm3, mm3
	movq	[ecx + M(0,0)], mm4
	movq	[ecx + M(0,2)], mm7
	punpckldq mm2, mm4
	movq	[ecx + M(1,2)], mm6
	punpckldq mm3, mm4
	movq	[ecx + M(2,0)], mm7
	movq	[ecx + M(2,2)], mm4
	movq	[ecx + M(3,0)], mm5
	movq	[ecx + M(3,2)], mm2
	movq	[ecx + M(1,0)], mm3
	emms
	ret

	align	16
; void scale_matrix(matrix_t *m, const vec3_t &v): v in the diagonal
fastproc scale_matrix_fpu, 8
	push	edi
	push	ebx
	mov	ebx, edx
	mov	edi, ecx
	mov	edx, ecx
	mov	ecx, 16
	xor	eax, eax
	rep stosd
	mov	eax, ONE
	mov	ecx, [ebx + vec3.x]
	mov	[edx + M(3,3)], eax
	mov	[edx + M(2,2)], eax		; sic, stored again below
	mov	eax, [ebx + vec3.y]
	mov	edi, [ebx + vec3.z]
	mov	[edx + M(0,0)], ecx
	mov	[edx + M(1,1)], eax
	mov	[edx + M(2,2)], edi
	pop	ebx
	pop	edi
	ret

	align	16
fastproc scale_matrix_mmx, 8
	movq	mm6, [edx + vec3.x]
	pxor	mm7, mm7
	movd	mm5, [edx + vec3.z]
	pxor	mm4, mm4
	punpckldq mm4, [unit_low]
	movq	mm3, mm6
	movq	[ecx + M(0,2)], mm7
	punpckldq mm5, mm7
	movq	[ecx + M(3,2)], mm4
	pxor	mm2, mm2
	movq	[ecx + M(2,2)], mm5
	punpckldq mm6, mm7
	movq	[ecx + M(1,2)], mm7
	punpckhdq mm2, mm3
	movq	[ecx + M(2,0)], mm7
	movq	[ecx + M(3,0)], mm7
	movq	[ecx + M(0,0)], mm6
	movq	[ecx + M(1,0)], mm2
	emms
	ret

	align	16
; void transpose_matrix(matrix_t *m), in place
fastproc transpose_matrix_fpu, 4
	mov	edx, [ecx + M(0,1)]
	mov	eax, [ecx + M(1,0)]
	mov	[ecx + M(0,1)], eax
	mov	[ecx + M(1,0)], edx
	mov	edx, [ecx + M(2,0)]
	mov	eax, [ecx + M(0,2)]
	mov	[ecx + M(2,0)], eax
	mov	[ecx + M(0,2)], edx
	mov	edx, [ecx + M(2,1)]
	mov	eax, [ecx + M(1,2)]
	mov	[ecx + M(2,1)], eax
	mov	[ecx + M(1,2)], edx
	mov	eax, [ecx + M(3,0)]
	mov	edx, [ecx + M(0,3)]
	mov	[ecx + M(3,0)], edx
	mov	[ecx + M(0,3)], eax
	mov	eax, [ecx + M(3,1)]
	mov	edx, [ecx + M(1,3)]
	mov	[ecx + M(3,1)], edx
	mov	[ecx + M(1,3)], eax
	mov	eax, [ecx + M(3,2)]
	mov	edx, [ecx + M(2,3)]
	mov	[ecx + M(3,2)], edx
	mov	[ecx + M(2,3)], eax
	ret

	align	16
; Transposed copy of the matrix at edx to ecx, only used by the two 3DNow! inverses. Changes eax.
%macro transpose_row 1
	mov	eax, [edx + M(%1,0)]
	mov	ebp, [edx + M(%1,1)]
	mov	[ecx + M(0,%1)], eax
	mov	[ecx + M(1,%1)], ebp
	mov	eax, [edx + M(%1,2)]
	mov	ebp, [edx + M(%1,3)]
	mov	[ecx + M(2,%1)], eax
	mov	[ecx + M(3,%1)], ebp
%endmacro

transpose_copy:
	push	ebp
	transpose_row 0
	transpose_row 1
	transpose_row 2
	transpose_row 3
	pop	ebp
	ret

	align	16
; void mult_matrix_matrix_lo(matrix_t *r, const matrix_t &a, const matrix_t &b): r = a * b, row by row from the last one.
; r may be a. The last element of a row is finished at the start of the next turn; the compares only touch the cache.
%define row(i)	edx	+ ebx * 4 + 4 * (i)
%define out(i)	ecx	+ ebx * 4 + 4 * (i)

; Element %1 of the row; st0 to st3 are the four elements of the row of a.
%macro mult_lo_element 1
	fld	dword [eax + M(0,%1)]
	fmul	st1
	fld	dword [eax + M(1,%1)]
	fmul	st3
	fld	dword [eax + M(2,%1)]
	fmul	st5
	fld	dword [eax + M(3,%1)]
	fmul	st7
	faddp	st3
	faddp	st1
	faddp	st1
	fstp	dword [out(%1)]
%endmacro

fastproc mult_matrix_matrix_lo_fpu, 12
	mov	eax, [esp + arg(1)]
	save	ebx
	mov	ebx, 12
	jmp	short .row
.finish:
	fld	dword [eax + M(1,3)]
	fmulp	st2
	cmp	ecx, [row(2)]
	fld	dword [eax + M(2,3)]
	fmulp	st3
	cmp	ecx, [row(0)]
	fld	dword [eax + M(3,3)]
	fmulp	st4
	faddp	st3
	faddp	st1
	faddp	st1
	fstp	dword [out(4 + 3)]
.row:
	fld	dword [row(3)]
	fld	dword [row(2)]
	fld	dword [row(1)]
	fld	dword [row(0)]
	mult_lo_element 0
	mult_lo_element 1
	mult_lo_element 2
	sub	ebx, 4
	fmul	dword [eax + M(0,3)]
	jae	.finish
	fld	dword [eax + M(1,3)]
	fmulp	st2
	fld	dword [eax + M(2,3)]
	fmulp	st3
	fld	dword [eax + M(3,3)]
	fmulp	st4
	faddp	st3
	faddp	st1
	faddp	st1
	fstp	dword [out(4 + 3)]
	restore	ebx
	ret	4

%macro prefetch_operands 0
	prefetch [edx]
	prefetch [edx + 32]
	prefetch [eax]
	prefetch [eax + 32]
	prefetchw [ecx]
	prefetchw [ecx + 32]
%endmacro

; Rows 3 to 0 of a (edx) times b (eax), written to the matrix at %1. ebx = 48 at the start.
%macro mult_rows_3dnow 1
.row:
	movd	mm0, [edx + ebx]
	movd	mm1, [edx + ebx + 4]
	punpckldq mm0, mm0
	punpckldq mm1, mm1
	movq	mm4, mm0
	movq	mm5, mm1
	pfmul	mm0, [eax + M(0,0)]
	pfmul	mm1, [eax + M(1,0)]
	movd	mm2, [edx + ebx + 8]
	pfadd	mm0, mm1
	movd	mm3, [edx + ebx + 12]
	punpckldq mm2, mm2
	punpckldq mm3, mm3
	sub	ebx, 16
	movq	mm6, mm2
	movq	mm7, mm3
	pfmul	mm2, [eax + M(2,0)]
	pfmul	mm3, [eax + M(3,0)]
	pfmul	mm4, [eax + M(0,2)]
	pfadd	mm2, mm3
	pfmul	mm5, [eax + M(1,2)]
	pfadd	mm0, mm2
	pfmul	mm6, [eax + M(2,2)]
	movq	[%1 + ebx + 16], mm0
	pfmul	mm7, [eax + M(3,2)]
	pfadd	mm4, mm5
	pfadd	mm6, mm7
	pfadd	mm4, mm6
	movq	[%1 + ebx + 24], mm4
	jae	short .row
%endmacro

	align	16
fastproc mult_matrix_matrix_lo_3dnow, 12
	mov	eax, [esp + arg(1)]
	save	ebx
	mov	ebx, M(3,0)
	prefetch_operands
	align	16
	mult_rows_3dnow ecx
	restore	ebx
	femms
	ret	4

	align	16
; void mult_matrix_matrix_ro(matrix_t *r, const matrix_t &a, const matrix_t &b): the same product, but r may be b, so it goes
; column by column from the last one.
%define column(i)	eax	+ ebx * 4 + 16 * (i)
%define out(i)		ecx	+ ebx * 4 + 16 * (i)

; Element %1 of the column; st0 to st3 are the four elements of the column of b.
%macro mult_ro_element 1
	fld	dword [edx + M(%1,0)]
	fmul	st1
	fld	dword [edx + M(%1,1)]
	fmul	st3
	fld	dword [edx + M(%1,2)]
	fmul	st5
	fld	dword [edx + M(%1,3)]
	fmul	st7
	faddp	st3
	faddp	st1
	faddp	st1
	fstp	dword [out(%1)]
%endmacro

fastproc mult_matrix_matrix_ro_fpu, 12
	mov	eax, [esp + arg(1)]
	save	ebx
	mov	ebx, 3
	jmp	short .column
.finish:
	fld	dword [edx + M(3,1)]
	fmulp	st2
	cmp	ecx, [column(3)]
	fld	dword [edx + M(3,2)]
	fmulp	st3
	cmp	ecx, [column(2)]
	fld	dword [edx + M(3,3)]
	fmulp	st4
	cmp	ecx, [column(1)]
	faddp	st3
	faddp	st1
	faddp	st1
	cmp	ecx, [column(0)]
	fstp	dword [out(3) + 4]
.column:
	fld	dword [column(3)]
	fld	dword [column(2)]
	fld	dword [column(1)]
	fld	dword [column(0)]
	mult_ro_element 0
	mult_ro_element 1
	mult_ro_element 2
	sub	ebx, 1
	fmul	dword [edx + M(3,0)]
	jae	.finish
	fld	dword [edx + M(3,1)]
	fmulp	st2
	fld	dword [edx + M(3,2)]
	fmulp	st3
	fld	dword [edx + M(3,3)]
	fmulp	st4
	faddp	st3
	faddp	st1
	faddp	st1
	fstp	dword [out(3) + 4]
	restore	ebx
	ret	4

	align	16
; This one goes row by row into an aligned matrix on the stack and copies that to r.
fastproc mult_matrix_matrix_ro_3dnow, 12
	mov	eax, [esp + arg(1)]
	save	ebx, ebp
	mov	ebx, M(3,0)
	prefetch_operands
	mov	ebp, esp
	sub	esp, 64
	and	esp, -16
	align	16
	mult_rows_3dnow esp
	movq	mm0, [esp + M(0,0)]
	movq	mm1, [esp + M(0,2)]
	movq	mm2, [esp + M(1,0)]
	movq	mm3, [esp + M(1,2)]
	movq	mm4, [esp + M(2,0)]
	movq	mm5, [esp + M(2,2)]
	movq	mm6, [esp + M(3,0)]
	movq	mm7, [esp + M(3,2)]
	movq	[ecx + M(0,0)], mm0
	movq	[ecx + M(0,2)], mm1
	movq	[ecx + M(1,0)], mm2
	movq	[ecx + M(1,2)], mm3
	movq	[ecx + M(2,0)], mm4
	movq	[ecx + M(2,2)], mm5
	movq	[ecx + M(3,0)], mm6
	movq	[ecx + M(3,2)], mm7
	mov	esp, ebp
	restore	ebx, ebp
	femms
	ret	4

	align	16
; void mult_matrix_matrix_no(matrix_t *r, const matrix_t &a, const matrix_t &b): r = a * b, r is neither a nor b.
; Row %1. The additions of one element run between the products of the next.
%macro mult_no_row_fpu 1
%assign col 0
%rep 4
	fld	dword [eax + M(0,col)]
	fmul	dword [edx + M(%1,0)]
%if col > 0
	fxch	st1
	faddp	st2
%endif
	fld	dword [eax + M(1,col)]
	fmul	dword [edx + M(%1,1)]
%if col > 0
	fxch	st2
	faddp	st3
%endif
	fld	dword [eax + M(2,col)]
	fmul	dword [edx + M(%1,2)]
	fld	dword [eax + M(3,col)]
	fmul	dword [edx + M(%1,3)]
	fxch	st3
	faddp	st2
%assign col col + 1
%endrep
	fxch	st5
	fstp	dword [ecx + M(%1,0)]
	faddp	st4
	fxch	st2
	fstp	dword [ecx + M(%1,1)]
	fxch	st1
	faddp	st2
	fstp	dword [ecx + M(%1,2)]
	fstp	dword [ecx + M(%1,3)]
%endmacro

fastproc mult_matrix_matrix_no_fpu, 12
	mov	eax, [esp + arg(1)]
	mult_no_row_fpu 0
	mult_no_row_fpu 1
	mult_no_row_fpu 2
	mult_no_row_fpu 3
	ret	4

; Row %1: mm0 = elements 0 and 1, mm1 = elements 2 and 3
%macro mult_no_row_3dnow 1
	movd	mm0, [edx + M(%1,0)]
	punpckldq mm0, mm0
	movd	mm2, [edx + M(%1,1)]
	movq	mm1, mm0
	pfmul	mm0, [eax + M(0,0)]
	punpckldq mm2, mm2
	pfmul	mm1, [eax + M(0,2)]
	movq	mm3, mm2
	pfmul	mm2, [eax + M(1,0)]
	movd	mm4, [edx + M(%1,2)]
	pfadd	mm0, mm2
	pfmul	mm3, [eax + M(1,2)]
	punpckldq mm4, mm4
	movd	mm6, [edx + M(%1,3)]
	movq	mm5, mm4
	pfmul	mm4, [eax + M(2,0)]
	pfadd	mm1, mm3
	pfmul	mm5, [eax + M(2,2)]
	pfadd	mm0, mm4
	punpckldq mm6, mm6
	pfadd	mm1, mm5
	movq	mm7, mm6
	pfmul	mm6, [eax + M(3,0)]
	pfmul	mm7, [eax + M(3,2)]
	pfadd	mm0, mm6
	movq	[ecx + M(%1,0)], mm0
	pfadd	mm1, mm7
	movq	[ecx + M(%1,2)], mm1
%endmacro

	align	16
fastproc mult_matrix_matrix_no_3dnow, 12
	mov	eax, [esp + arg(1)]
	prefetch [edx]
	prefetch [eax]
	prefetch [eax + 32]
	prefetchw [ecx]
	mult_no_row_3dnow 0
	prefetch [edx + 32]
	prefetchw [ecx + 32]
	mult_no_row_3dnow 1
	mult_no_row_3dnow 2
	mult_no_row_3dnow 3
	femms
	ret	4

	align	16
; Each row of r is the sum of the rows of b (xmm1, xmm3, xmm4, xmm5) times one element of a.
fastproc mult_matrix_matrix_no_sse, 12
	mov	eax, [esp + arg(1)]
	prefetcht0 [edx + M(0,0)]
	prefetcht0 [edx + M(2,0)]
	movups	xmm3, [eax + M(1,0)]

	; row 0
	movss	xmm0, [edx + M(0,0)]
	movups	xmm1, [eax + M(0,0)]
	shufps	xmm0, xmm0, 0
	movss	xmm2, [edx + M(0,1)]
	mulps	xmm0, xmm1
	shufps	xmm2, xmm2, 0
	movss	xmm7, [edx + M(0,2)]
	mulps	xmm2, xmm3
	shufps	xmm7, xmm7, 0
	addps	xmm0, xmm2
	movups	xmm4, [eax + M(2,0)]
	movss	xmm2, [edx + M(0,3)]
	mulps	xmm7, xmm4
	shufps	xmm2, xmm2, 0
	addps	xmm0, xmm7
	movups	xmm5, [eax + M(3,0)]

	; row 1
	movss	xmm6, [edx + M(1,0)]
	mulps	xmm2, xmm5
	movss	xmm7, [edx + M(1,1)]
	shufps	xmm6, xmm6, 0
	addps	xmm0, xmm2
	shufps	xmm7, xmm7, 0
	movups	[ecx + M(0,0)], xmm0
	mulps	xmm7, xmm3
	movss	xmm0, [edx + M(1,2)]
	mulps	xmm6, xmm1
	shufps	xmm0, xmm0, 0
	addps	xmm6, xmm7
	mulps	xmm0, xmm4

	; row 2, with the end of row 1
	movss	xmm2, [edx + M(2,1)]
	addps	xmm6, xmm0
	movss	xmm0, [edx + M(1,3)]
	movss	xmm7, [edx + M(2,0)]
	shufps	xmm0, xmm0, 0
	shufps	xmm7, xmm7, 0
	mulps	xmm0, xmm5
	mulps	xmm7, xmm1
	addps	xmm6, xmm0
	shufps	xmm2, xmm2, 0
	movups	[ecx + M(1,0)], xmm6
	mulps	xmm2, xmm3
	movss	xmm6, [edx + M(2,2)]
	addps	xmm7, xmm2
	shufps	xmm6, xmm6, 0
	movss	xmm2, [edx + M(2,3)]
	mulps	xmm6, xmm4
	shufps	xmm2, xmm2, 0
	addps	xmm7, xmm6
	mulps	xmm2, xmm5

	; row 3, with the end of row 2
	movss	xmm0, [edx + M(3,1)]
	addps	xmm7, xmm2
	shufps	xmm0, xmm0, 0
	movups	[ecx + M(2,0)], xmm7
	movss	xmm2, [edx + M(3,0)]
	mulps	xmm0, xmm3
	shufps	xmm2, xmm2, 0
	movss	xmm6, [edx + M(3,2)]
	mulps	xmm2, xmm1
	shufps	xmm6, xmm6, 0
	addps	xmm2, xmm0
	mulps	xmm6, xmm4
	movss	xmm7, [edx + M(3,3)]
	shufps	xmm7, xmm7, 0
	addps	xmm2, xmm6
	mulps	xmm7, xmm5
	addps	xmm2, xmm7
	movups	[ecx + M(3,0)], xmm2
	ret	4

	align	16
; void mult_sparse_matrix_matrix_no(matrix_t *r, const matrix_t &a, const matrix_t &b): the same for matrices with the
; last column 0 0 0 1.
; %1 = row, %2 = fcompp or fucompp, which only pop two values; the original uses both. Row 3 adds the translation of b.
%macro mult_sparse_row_fpu 2
	fld	dword [edx + M(%1,2)]
	fld	dword [edx + M(%1,1)]
	fld	dword [edx + M(%1,0)]
	fld	dword [eax + M(0,0)]
	fmul	st1
	fld	dword [eax + M(1,0)]
	fmul	st3
	fld	dword [eax + M(2,0)]
	fmul	st5
	fxch	st2
	faddp	st1
%if %1 == 0
	mov	dword [ecx + M(0,3)], 0
	mov	dword [ecx + M(1,3)], 0
%endif
	faddp	st1
	fld	dword [eax + M(0,1)]
	fmul	st2
	fld	dword [eax + M(1,1)]
	fmul	st4
	fld	dword [eax + M(2,1)]
	fmul	st6
	fxch	st2
	faddp	st1
	faddp	st1
	fld	dword [eax + M(0,2)]
	fmul	st3
	fld	dword [eax + M(1,2)]
	fmul	st5
	fld	dword [eax + M(2,2)]
	fxch	st7
	fmulp	st7
	faddp	st1
%if %1 == 0
	mov	dword [ecx + M(2,3)], 0
	mov	dword [ecx + M(3,3)], ONE
%endif
	faddp	st5
%if %1 == 3
	fadd	dword [eax + M(3,1)]
	fxch	st1
	fadd	dword [eax + M(3,0)]
	fxch	st4
	fadd	dword [eax + M(3,2)]
	fxch	st1
	fstp	dword [ecx + M(3,1)]
	fstp	dword [ecx + M(3,2)]
	%2
	fstp	dword [ecx + M(3,0)]
%else
	fstp	dword [ecx + M(%1,1)]
	fstp	dword [ecx + M(%1,0)]
	%2
	fstp	dword [ecx + M(%1,2)]
%endif
%endmacro

fastproc mult_sparse_matrix_matrix_no_fpu, 12
	mov	eax, [esp + arg(1)]
	mult_sparse_row_fpu 0, fcompp
	mult_sparse_row_fpu 1, fucompp
	mult_sparse_row_fpu 2, fcompp
	mult_sparse_row_fpu 3, fucompp
	ret	4

	align	16
; b is turned by hand: mm5 = first column, mm6 = second, mm7 = third (two elements each), [esp] = b(2,0), b(2,1).
fastproc mult_sparse_matrix_matrix_no_3dnow, 12
	mov	eax, [esp + arg(1)]
	sub	esp, 8
	prefetch [eax + M(0,0)]
	prefetch [eax + M(2,0)]
	prefetch [edx + M(0,0)]
	prefetchw [ecx + M(0,0)]

	; columns of b, and row 0
	movq	mm0, [eax + M(0,0)]
	movd	mm3, [edx + M(0,2)]
	punpckhdq mm1, mm0
	punpckldq mm0, [eax + M(1,0)]
	movd	mm2, [eax + M(0,2)]
	punpckldq mm3, mm3
	punpckhdq mm1, [eax + M(1,0)]
	movd	mm4, [eax + M(2,0)]
	punpckldq mm2, [eax + M(1,2)]
	punpckldq mm4, [eax + M(2,1)]
	movq	mm5, mm0
	pfmul	mm0, [edx + M(0,0)]
	movq	mm6, mm1
	pfmul	mm1, [edx + M(0,0)]
	movq	mm7, mm2
	movq	[esp], mm4
	pfmul	mm4, mm3
	pfmul	mm2, [edx + M(0,0)]
	pfacc	mm0, mm1
	pfmul	mm3, [eax + M(2,2)]
	pfadd	mm0, mm4
	movq	[ecx + M(0,0)], mm0
	pfacc	mm2, mm2
	movq	mm4, [esp]
	pfadd	mm2, mm3
	pand	mm2, [low_halves]

	; row 1
	movq	mm0, mm5
	movq	[ecx + M(0,2)], mm2
	prefetch [edx + M(2,0)]
	movq	mm1, mm6
	pfmul	mm0, [edx + M(1,0)]
	movq	mm2, mm7
	movd	mm3, [edx + M(1,2)]
	pfmul	mm1, [edx + M(1,0)]
	punpckldq mm3, mm3
	pfmul	mm2, [edx + M(1,0)]
	pfacc	mm0, mm1
	pfmul	mm4, mm3
	pfacc	mm2, mm2
	pfmul	mm3, [eax + M(2,2)]
	pfadd	mm0, mm4
	movq	[ecx + M(1,0)], mm0
	pfadd	mm2, mm3
	pand	mm2, [low_halves]
	movq	[ecx + M(1,2)], mm2
	prefetchw [ecx + M(2,0)]

	; row 2
	movq	mm4, [esp]
	movq	mm0, mm5
	pfmul	mm0, [edx + M(2,0)]
	movq	mm1, mm6
	movd	mm3, [edx + M(2,2)]
	movq	mm2, mm7
	pfmul	mm1, [edx + M(2,0)]
	punpckldq mm3, mm3
	pfmul	mm2, [edx + M(2,0)]
	pfacc	mm0, mm1
	movq	mm1, [low_halves]
	pfmul	mm4, mm3
	pfmul	mm6, [edx + M(3,0)]
	pfacc	mm2, mm2
	pfmul	mm3, [eax + M(2,2)]
	pfadd	mm0, mm4
	movq	[ecx + M(2,0)], mm0
	pfadd	mm2, mm3
	pfmul	mm5, [edx + M(3,0)]
	pand	mm2, mm1
	movq	[ecx + M(2,2)], mm2

	; row 3 with the translation; mm5 and mm6 are not needed again
	movd	mm3, [edx + M(3,2)]
	movq	mm4, [esp]
	punpckldq mm3, mm3
	pfmul	mm7, [edx + M(3,0)]
	pfacc	mm5, mm6
	movq	mm0, [eax + M(3,0)]
	pfmul	mm4, mm3
	pfacc	mm7, mm7
	pfadd	mm5, mm4
	pfmul	mm3, [eax + M(2,2)]
	pfadd	mm5, mm0
	pfadd	mm7, mm3
	movq	[ecx + M(3,0)], mm5
	pfadd	mm7, [eax + M(3,2)]
	punpckldq mm7, [one]
	movq	[ecx + M(3,2)], mm7
	femms
	add	esp, 8
	ret	4

	align	16
; As mult_matrix_matrix_no_sse without the products of the last column of a.
fastproc mult_sparse_matrix_matrix_no_sse, 12
	mov	eax, [esp + arg(1)]
	movups	xmm3, [eax + M(1,0)]
	prefetcht0 [edx + M(0,0)]
	prefetcht0 [edx + M(2,0)]

	; row 0
	movss	xmm0, [edx + M(0,0)]
	movups	xmm1, [eax + M(0,0)]
	shufps	xmm0, xmm0, 0
	movss	xmm2, [edx + M(0,1)]
	mulps	xmm0, xmm1
	shufps	xmm2, xmm2, 0
	movss	xmm7, [edx + M(0,2)]
	mulps	xmm2, xmm3
	shufps	xmm7, xmm7, 0
	addps	xmm0, xmm2
	movups	xmm4, [eax + M(2,0)]
	mulps	xmm7, xmm4
	movups	xmm5, [eax + M(3,0)]
	addps	xmm0, xmm7

	; row 1
	movss	xmm6, [edx + M(1,0)]
	movss	xmm7, [edx + M(1,1)]
	shufps	xmm6, xmm6, 0
	shufps	xmm7, xmm7, 0
	movups	[ecx + M(0,0)], xmm0
	mulps	xmm7, xmm3
	movss	xmm0, [edx + M(1,2)]
	mulps	xmm6, xmm1
	shufps	xmm0, xmm0, 0
	addps	xmm6, xmm7
	mulps	xmm0, xmm4

	; row 2, with the end of row 1
	movss	xmm2, [edx + M(2,1)]
	addps	xmm6, xmm0
	movss	xmm7, [edx + M(2,0)]
	shufps	xmm2, xmm2, 0
	shufps	xmm7, xmm7, 0
	movups	[ecx + M(1,0)], xmm6
	mulps	xmm7, xmm1
	mulps	xmm2, xmm3
	movss	xmm6, [edx + M(2,2)]
	addps	xmm7, xmm2
	shufps	xmm6, xmm6, 0

	; row 3, with the end of row 2
	movss	xmm0, [edx + M(3,1)]
	mulps	xmm6, xmm4
	shufps	xmm0, xmm0, 0
	addps	xmm7, xmm6
	movss	xmm2, [edx + M(3,0)]
	movups	[ecx + M(2,0)], xmm7
	mulps	xmm3, xmm0
	shufps	xmm2, xmm2, 0
	movss	xmm6, [edx + M(3,2)]
	mulps	xmm1, xmm2
	shufps	xmm6, xmm6, 0
	addps	xmm1, xmm3
	mulps	xmm4, xmm6
	addps	xmm4, xmm1
	addps	xmm5, xmm4
	movups	[ecx + M(3,0)], xmm5
	ret	4

	align	16
; The routines for arrays of vectors and points: void f(vec3_t *out, const vec3_t *in, const matrix_t *m, int count,
; int out_size, int in_size). out may be in. The sizes are the distances between elements in bytes.
;   mult_vector_matrix, mult_vector_matrixf	without	translation
;   mult_point_matrix				with	translation, divided by w
;   mult_point_matrixf				with	translation, w is taken as 1
%macro array_start 0
	mov	eax, [esp + arg(1)]
	save	ebx, edi, esi
	mov	ebx, [esp + arg(2)]
	mov	edi, [esp + arg(3)]
	mov	esi, [esp + arg(4)]
	cmp	ebx, 0
	jle	.done
%endmacro

; Sets the flags for the loop.
%macro array_next 0
	add	ecx, edi
	add	edx, esi
	dec	ebx
%endmacro

; Leaves x, z, y of the result in st1, st2, st0. %1 = 1: with translation
%macro transform_fpu 1
%assign col 0
%rep 3
	fld	dword [edx + vec3.x]
	fmul	dword [eax + M(0,col)]
	fld	dword [edx + vec3.y]
	fmul	dword [eax + M(1,col)]
	fld	dword [edx + vec3.z]
	fmul	dword [eax + M(2,col)]
	fxch	st2
	faddp	st1
	fxch	st1
%if %1
	fadd	dword [eax + M(3,col)]
%endif
%assign col col + 1
%endrep
	fxch	st5
	faddp	st4
	fxch	st2
	faddp	st1
	fxch	st1
	faddp	st3
%endmacro

%macro store_vector_fpu 0
	fstp	dword [ecx + vec3.y]
	fstp	dword [ecx + vec3.x]
	fstp	dword [ecx + vec3.z]
%endmacro

fastproc mult_vector_matrix_fpu, 24
	array_start
.next:
	transform_fpu 0
	store_vector_fpu
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	ret	16

	align	16
fastproc mult_vector_matrix_3dnow, 24
	array_start
.next:
	movd	mm0, [edx + vec3.x]
	movd	mm2, [edx + vec3.y]
	punpckldq mm0, mm0
	movd	mm4, [edx + vec3.z]
	punpckldq mm2, mm2
	punpckldq mm4, mm4
	movq	mm1, mm0
	pfmul	mm0, [eax + M(0,0)]
	movq	mm3, mm2
	pfmul	mm2, [eax + M(1,0)]
	movq	mm5, mm4
	pfmul	mm4, [eax + M(2,0)]
	pfadd	mm0, mm2
	pfmul	mm1, [eax + M(0,2)]
	pfmul	mm3, [eax + M(1,2)]
	pfadd	mm0, mm4
	pfmul	mm5, [eax + M(2,2)]
	pfadd	mm1, mm3
	movq	[ecx + vec3.x], mm0
	pfadd	mm1, mm5
	movd	[ecx + vec3.z], mm1
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	femms
	ret	16

; xmm0 = result. %1 = 1: with translation
%macro transform_sse 1
	movss	xmm4, [edx + vec3.x]
	movss	xmm5, [edx + vec3.y]
	shufps	xmm4, xmm4, 0
	movss	xmm6, [edx + vec3.z]
	shufps	xmm5, xmm5, 0
	movups	xmm0, [eax + M(0,0)]
	shufps	xmm6, xmm6, 0
	movups	xmm1, [eax + M(1,0)]
	mulps	xmm0, xmm4
	movups	xmm2, [eax + M(2,0)]
	mulps	xmm1, xmm5
%if %1
	movups	xmm3, [eax + M(3,0)]
%endif
	mulps	xmm2, xmm6
	addps	xmm0, xmm1
%if %1
	addps	xmm2, xmm3
%endif
	addps	xmm0, xmm2
%endmacro

; Changes xmm0. %1 = the vector
%macro store_vector_sse 1
	movlps	[ecx + vec3.x], %1
	movhlps	xmm0, %1
	movss	[ecx + vec3.z], xmm0
%endmacro

	align	16
fastproc mult_vector_matrix_sse, 24
	array_start
.next:
	transform_sse 0
	store_vector_sse xmm0
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	ret	16

	align	16
fastproc mult_point_matrix_fpu, 24
	array_start
.next:
	transform_fpu 1
	fld	dword [eax + M(0,3)]
	fmul	dword [edx + vec3.x]
	fld	dword [eax + M(1,3)]
	fmul	dword [edx + vec3.y]
	fld	dword [eax + M(2,3)]
	fmul	dword [edx + vec3.z]
	fxch	st2
	fadd	dword [eax + M(3,3)]
	fxch	st2
	faddp	st1
	faddp	st1
	fdivr	dword [one]			; 1 / w
	fmul	to st1
	fmul	to st2
	fmulp	st3
	store_vector_fpu
	array_next
	jnz	.next
.done:
	restore	ebx, edi, esi
	ret	16

; mm0 = x, y, mm1 + mm5 = z, w; the last addition is left to the caller.
%macro transform_point_3dnow 0
	movd	mm0, [edx + vec3.x]
	movd	mm2, [edx + vec3.y]
	punpckldq mm0, mm0
	movd	mm4, [edx + vec3.z]
	punpckldq mm2, mm2
	movq	mm7, [eax + M(3,0)]
	punpckldq mm4, mm4
	movq	mm1, mm0
	pfmul	mm0, [eax + M(0,0)]
	movq	mm3, mm2
	pfmul	mm2, [eax + M(1,0)]
	movq	mm5, mm4
	pfmul	mm4, [eax + M(2,0)]
	pfadd	mm0, mm2
	pfmul	mm1, [eax + M(0,2)]
	pfadd	mm4, mm7
	pfmul	mm3, [eax + M(1,2)]
	pfadd	mm0, mm4
	pfmul	mm5, [eax + M(2,2)]
	pfadd	mm1, mm3
	pfadd	mm5, [eax + M(3,2)]
%endmacro

	align	16
; sic: the second step uses pfrsqit1, which belongs to the square root, where the division wants pfrcpit1.
fastproc mult_point_matrix_3dnow, 24
	array_start
.next:
	transform_point_3dnow
	pfadd	mm1, mm5
	movq	mm5, mm1
	punpckhdq mm1, mm1
	pfrcp	mm7, mm1
	pfrsqit1 mm1, mm7
	pfrcpit2 mm1, mm7
	pfmul	mm0, mm1
	pfmul	mm5, mm1
	movq	[ecx + vec3.x], mm0
	movd	[ecx + vec3.z], mm5
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	femms
	ret	16

	align	16
fastproc mult_point_matrix_sse, 24
	array_start
.next:
	transform_sse 1
	movaps	xmm1, xmm0
	shufps	xmm0, xmm0, 0xff		; w
	rcpss	xmm2, xmm0			; r is close to 1 / w, better: 2 * r - w * r * r
	movss	xmm3, [two]
	mulss	xmm0, xmm2
	mulss	xmm3, xmm2
	mulss	xmm0, xmm2
	subss	xmm3, xmm0
	shufps	xmm3, xmm3, 0
	mulps	xmm1, xmm3
	store_vector_sse xmm1
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	ret	16

	align	16
fastproc mult_point_matrixf_fpu, 24
	array_start
.next:
	transform_fpu 1
	store_vector_fpu
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	ret	16

	align	16
fastproc mult_point_matrixf_3dnow, 24
	array_start
.next:
	transform_point_3dnow
	movq	[ecx + vec3.x], mm0
	pfadd	mm1, mm5
	movd	[ecx + vec3.z], mm1
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	femms
	ret	16

	align	16
fastproc mult_point_matrixf_sse, 24
	array_start
.next:
	transform_sse 1
	store_vector_sse xmm0
	array_next
	jnz	short .next
.done:
	restore	ebx, edi, esi
	ret	16

	align	16
; bool matrix_get_inverse(matrix_t *r, const matrix_t &m): r = 1 / m by Cramer's rule: transpose, products of pairs of
; elements, cofactors, one division by the determinant. sic: no version looks for a determinant of 0, and al is not set.
;
; SSE: the algorithm published by Intel in application note AP-928, with other registers and stack places.
; xmm0, xmm1, xmm3, xmm2 = columns 0 to 3 of m, columns 1 and 3 with their halves exchanged. A product of two columns serves six
; cofactors; the sums that do not fit into registers wait on the stack.
%define spill1	0x10
%define spill2	0x20
%define spill3	0x30
fastproc matrix_get_inverse_sse, 8
	mov	eax, esp
	and	esp, -16
	sub	esp, 0x40

	; transpose
	movlps	xmm2, [edx + M(0,0)]
	movhps	xmm2, [edx + M(1,0)]
	movlps	xmm1, [edx + M(2,0)]
	movhps	xmm1, [edx + M(3,0)]
	movaps	xmm0, xmm2
	shufps	xmm0, xmm1, 0x88
	shufps	xmm1, xmm2, 0xdd
	movlps	xmm2, [edx + M(0,2)]
	movaps	xmm4, xmm2
	movhps	xmm4, [edx + M(1,2)]
	movlps	xmm2, [edx + M(2,2)]
	movhps	xmm2, [edx + M(3,2)]
	movaps	xmm3, xmm4
	shufps	xmm3, xmm2, 0x88
	shufps	xmm2, xmm4, 0xdd

	; products of columns 2 and 3
	movaps	xmm4, xmm3
	mulps	xmm4, xmm2
	shufps	xmm4, xmm4, 0xb1
	movaps	xmm5, xmm1
	mulps	xmm5, xmm4
	movaps	xmm6, xmm0
	mulps	xmm6, xmm4
	shufps	xmm4, xmm4, 0x4e
	movaps	xmm7, xmm1
	mulps	xmm7, xmm4
	subps	xmm7, xmm5
	movaps	xmm5, xmm0
	mulps	xmm5, xmm4
	movaps	xmm4, xmm5
	subps	xmm4, xmm6
	movaps	[esp + spill1], xmm4

	; products of columns 1 and 2
	movaps	xmm4, xmm1
	mulps	xmm4, xmm3
	shufps	xmm4, xmm4, 0xb1
	movaps	xmm5, xmm2
	mulps	xmm5, xmm4
	addps	xmm5, xmm7
	movaps	xmm6, xmm0
	mulps	xmm6, xmm4
	shufps	xmm4, xmm4, 0x4e
	movaps	xmm7, xmm2
	mulps	xmm7, xmm4
	subps	xmm5, xmm7
	movaps	xmm7, xmm5
	movaps	xmm5, xmm0
	mulps	xmm5, xmm4
	subps	xmm5, xmm6

	; products of columns 1 and 3
	movaps	xmm4, xmm1
	shufps	xmm4, xmm1, 0x4e
	mulps	xmm4, xmm2
	shufps	xmm4, xmm4, 0xb1
	shufps	xmm3, xmm3, 0x4e
	movaps	xmm6, xmm3
	mulps	xmm6, xmm4
	addps	xmm6, xmm7
	movaps	xmm7, xmm0
	mulps	xmm7, xmm4
	movaps	[esp + spill2], xmm7
	shufps	xmm4, xmm4, 0x4e
	movaps	xmm7, xmm3
	mulps	xmm7, xmm4
	subps	xmm6, xmm7
	movaps	[esp + spill3], xmm6
	movaps	xmm6, xmm0
	mulps	xmm6, xmm4
	subps	xmm6, [esp + spill2]

	; products of columns 0 and 1
	movaps	xmm4, xmm0
	mulps	xmm4, xmm1
	shufps	xmm4, xmm4, 0xb1
	movaps	xmm7, xmm6
	shufps	xmm7, xmm6, 0x4e
	movaps	xmm6, xmm7
	movaps	xmm7, xmm2
	mulps	xmm7, xmm4
	addps	xmm7, xmm6
	movaps	xmm6, xmm5
	shufps	xmm6, xmm5, 0x4e
	movaps	xmm5, xmm3
	mulps	xmm5, xmm4
	subps	xmm5, xmm6
	shufps	xmm4, xmm4, 0x4e
	movaps	xmm6, xmm2
	mulps	xmm6, xmm4
	subps	xmm6, xmm7
	movaps	xmm7, xmm3
	mulps	xmm7, xmm4
	subps	xmm5, xmm7
	movaps	[esp + spill2], xmm5

	; products of columns 0 and 3
	movaps	xmm4, xmm0
	mulps	xmm4, xmm2
	shufps	xmm4, xmm4, 0xb1
	movaps	xmm5, xmm3
	mulps	xmm5, xmm4
	movaps	xmm7, xmm5
	movaps	xmm5, [esp + spill1]
	shufps	xmm5, [esp + spill1], 0x4e
	subps	xmm5, xmm7
	movaps	[esp + spill1], xmm5
	movaps	xmm5, xmm1
	mulps	xmm5, xmm4
	movaps	xmm7, xmm5
	shufps	xmm4, xmm4, 0x4e
	addps	xmm7, xmm6
	movaps	xmm5, xmm3
	mulps	xmm5, xmm4
	addps	xmm5, [esp + spill1]
	movaps	xmm6, xmm1
	mulps	xmm6, xmm4

	; products of columns 0 and 2
	movaps	xmm4, xmm0
	mulps	xmm4, xmm3
	movaps	xmm3, xmm4
	shufps	xmm3, xmm4, 0xb1
	movaps	xmm4, xmm2
	mulps	xmm4, xmm3
	addps	xmm4, xmm5
	movaps	xmm5, xmm1
	mulps	xmm5, xmm3
	shufps	xmm3, xmm3, 0x4e
	mulps	xmm2, xmm3
	subps	xmm4, xmm2
	mulps	xmm1, xmm3

	; determinant: column 0 times its cofactors
	movaps	xmm3, [esp + spill3]
	mulps	xmm0, xmm3
	movaps	xmm2, xmm0
	shufps	xmm2, xmm0, 0x4e
	addps	xmm2, xmm0
	movaps	xmm0, xmm2
	shufps	xmm0, xmm2, 0xb1
	addss	xmm0, xmm2
	movaps	[esp + spill1], xmm0

	; reciprocal with one step: 2 * r - det * r * r
	rcpss	xmm2, xmm0
	subps	xmm7, xmm6
	movaps	xmm6, xmm5
	movaps	xmm5, [esp + spill2]
	subps	xmm5, xmm6
	movss	[esp + spill1], xmm2
	movaps	xmm2, [esp + spill1]
	addps	xmm1, xmm5
	movaps	xmm5, xmm2
	mulss	xmm5, xmm2
	mulss	xmm0, xmm5
	movaps	xmm5, xmm0
	movaps	xmm0, xmm2
	addss	xmm0, xmm2
	subss	xmm0, xmm5
	shufps	xmm0, xmm0, 0

	; cofactors times 1 / det
	movaps	xmm2, xmm0
	mulps	xmm2, xmm3
	movlps	[ecx + M(0,0)], xmm2
	movhps	[ecx + M(0,2)], xmm2
	movaps	xmm2, xmm0
	mulps	xmm2, xmm4
	movlps	[ecx + M(1,0)], xmm2
	movhps	[ecx + M(1,2)], xmm2
	movaps	xmm2, xmm0
	mulps	xmm2, xmm7
	movlps	[ecx + M(2,0)], xmm2
	movhps	[ecx + M(2,2)], xmm2
	mulps	xmm0, xmm1
	movlps	[ecx + M(3,0)], xmm0
	movhps	[ecx + M(3,2)], xmm0
	mov	esp, eax
	ret

	align	16
; 3DNow! versions. Stack: the transposed matrix, then six pairs of products of m.
%define pair(i)	(64 + 8 * (i))
%define FRAME	112

%macro inverse_start 0
	prefetchw [ecx]
	prefetchw [ecx + 32]
	prefetch [edx]
	prefetch [edx + 32]
	mov	eax, esp
	sub	esp, FRAME
	and	esp, -16
%endmacro

%macro transpose_to_stack 0
	push	eax
	push	ecx
	lea	ecx, [esp + 8]
	call	transpose_copy
	pop	ecx
	pop	eax
%endmacro

; r holds the cofactors and the stack the transposed matrix: divides r by the determinant.
%macro divide_by_determinant 0
	movq	mm0, [ecx + M(0,0)]
	movq	mm1, [ecx + M(0,2)]
	movq	mm6, [esp + M(0,0)]
	movq	mm7, [esp + M(0,2)]
	pfmul	mm6, mm0
	movq	mm2, [ecx + M(2,0)]
	pfmul	mm7, mm1
	movq	mm3, [ecx + M(2,2)]
	pfadd	mm7, mm6
	pfacc	mm7, mm7
	pfrcp	mm6, mm7
	movq	mm4, [ecx + M(3,0)]
	pfrcpit1 mm7, mm6
	movq	mm5, [ecx + M(3,2)]
	pfrcpit2 mm7, mm6
	pfmul	mm0, mm7
	pfmul	mm1, mm7
	movq	[ecx + M(0,0)], mm0
	movq	[ecx + M(0,2)], mm1
	movq	mm0, [ecx + M(1,0)]
	movq	mm1, [ecx + M(1,2)]
	pfmul	mm0, mm7
	pfmul	mm1, mm7
	pfmul	mm2, mm7
	pfmul	mm3, mm7
	pfmul	mm4, mm7
	pfmul	mm5, mm7
	movq	[ecx + M(1,0)], mm0
	movq	[ecx + M(1,2)], mm1
	movq	[ecx + M(2,0)], mm2
	movq	[ecx + M(2,2)], mm3
	movq	[ecx + M(3,0)], mm4
	movq	[ecx + M(3,2)], mm5
	femms
%endmacro

fastproc matrix_get_inverse_3dnowext, 8
	inverse_start
	; pairs of products, columns 2 and 3
	movq	mm0, [edx + M(2,2)]
	pswapd	mm1, [edx + M(3,2)]
	movq	mm2, [edx + M(1,2)]
	pfmul	mm0, mm1
	pfmul	mm2, mm1
	pfnacc	mm0, mm2
	movq	[esp + pair(0)], mm0
	movq	mm0, [edx + M(1,2)]
	movq	mm2, [edx + M(0,2)]
	pswapd	mm1, [edx + M(2,2)]
	pswapd	mm3, [edx + M(3,2)]
	pfmul	mm0, mm1
	pfmul	mm2, mm3
	pfnacc	mm0, mm2
	movq	[esp + pair(1)], mm0
	movq	mm0, [edx + M(0,2)]
	pswapd	mm1, [edx + M(2,2)]
	pswapd	mm3, [edx + M(1,2)]
	pfmul	mm1, mm0
	pfmul	mm3, mm0
	pfnacc	mm1, mm3
	movq	[esp + pair(2)], mm1

	; the same, columns 0 and 1
	movq	mm0, [edx + M(2,0)]
	movq	mm2, [edx + M(1,0)]
	pswapd	mm1, [edx + M(3,0)]
	pfmul	mm0, mm1
	pfmul	mm2, mm1
	pfnacc	mm0, mm2
	movq	[esp + pair(3)], mm0
	movq	mm0, [edx + M(1,0)]
	movq	mm2, [edx + M(0,0)]
	pswapd	mm1, [edx + M(2,0)]
	pswapd	mm3, [edx + M(3,0)]
	pfmul	mm0, mm1
	pfmul	mm2, mm3
	pfnacc	mm0, mm2
	movq	[esp + pair(4)], mm0
	movq	mm0, [edx + M(0,0)]
	pswapd	mm1, [edx + M(2,0)]
	pswapd	mm3, [edx + M(1,0)]
	pfmul	mm1, mm0
	pfmul	mm3, mm0
	pfnacc	mm1, mm3
	movq	[esp + pair(5)], mm1
	transpose_to_stack
	; row 0 of the cofactors
	movq	mm3, [esp + M(1,0)]
	movq	mm4, [esp + M(1,2)]
	movq	mm5, [esp + pair(0)]
	movq	mm6, [esp + pair(1)]
	movq	mm7, [esp + pair(2)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm4
	punpckhdq mm2, mm2
	movq	mm1, mm0
	punpckldq mm2, mm7
	punpckldq mm0, mm4
	pfmul	mm2, mm4
	pfmul	mm0, mm5
	pfnacc	mm2, mm2
	pfnacc	mm0, mm0
	punpckldq mm1, mm1
	pfmul	mm1, mm6
	pfadd	mm0, mm1
	movq	mm1, mm3
	pfmul	mm1, mm5
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(0,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pfnacc	mm0, mm0
	pswapd	mm2, mm2
	movq	mm1, mm7
	pfnacc	mm2, mm2
	pfmul	mm1, mm4
	pfadd	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(0,2)], mm0

	; row 1
	movq	mm3, [esp + M(0,0)]
	movq	mm4, [esp + M(0,2)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm4
	punpckldq mm2, mm7
	pfmul	mm0, mm5
	pfmul	mm2, mm4
	pswapd	mm0, mm0
	pswapd	mm2, mm2
	pfnacc	mm0, mm0
	pfnacc	mm2, mm2
	movq	mm1, mm4
	punpckhdq mm1, mm1
	pfmul	mm1, mm6
	pfsub	mm0, mm1
	movq	mm1, mm3
	pfmul	mm1, mm5
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(1,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pswapd	mm0, mm0
	pfnacc	mm2, mm2
	pfnacc	mm0, mm0
	movq	mm1, mm7
	pfmul	mm1, mm4
	pfsub	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(1,2)], mm0

	; row 2
	movq	mm3, [esp + M(3,0)]
	movq	mm4, [esp + M(3,2)]
	movq	mm5, [esp + pair(3)]
	movq	mm6, [esp + pair(4)]
	movq	mm7, [esp + pair(5)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm4
	punpckldq mm2, mm7
	pfmul	mm0, mm5
	pfmul	mm2, mm4
	pfnacc	mm0, mm0
	pfnacc	mm2, mm2
	movq	mm1, mm4
	punpckhdq mm1, mm1
	pfmul	mm1, mm6
	pfadd	mm0, mm1
	movq	mm1, mm5
	pfmul	mm1, mm3
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(2,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pfnacc	mm0, mm0
	pswapd	mm2, mm2
	movq	mm1, mm4
	pfnacc	mm2, mm2
	pfmul	mm1, mm7
	pfadd	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(2,2)], mm0

	; row 3
	movq	mm3, [esp + M(2,0)]
	movq	mm4, [esp + M(2,2)]
	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm4
	pfmul	mm2, mm4
	pfnacc	mm0, mm0
	pswapd	mm2, mm2
	movq	mm1, mm3
	pfnacc	mm2, mm2
	punpckhdq mm1, mm1
	pfmul	mm1, mm5
	pfsub	mm0, mm1
	movq	mm1, mm5
	pfmul	mm1, mm3
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(3,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pswapd	mm0, mm0
	pfnacc	mm2, mm2
	pfnacc	mm0, mm0
	movq	mm1, mm7
	pfmul	mm1, mm4
	punpckhdq mm7, mm7
	pfsub	mm0, mm1
	pfmul	mm7, mm4
	punpckhdq mm0, mm0
	pfadd	mm2, mm7
	punpckldq mm0, mm2
	movq	[ecx + M(3,2)], mm0
	divide_by_determinant
	mov	esp, eax
	ret

; The same without pswapd and pfnacc: %1 = the two halves of %3 exchanged, %2 = copy of %3
%macro load_swapped 3
	movq	%2, %3
	movq	%1, %2
	punpckhdq %1, %1
	punpckldq %1, %2
%endmacro

	align	16
fastproc matrix_get_inverse_3dnow, 8
	inverse_start
	movq	mm7, [sign_of_high]
	; pairs of products, columns 2 and 3
	movq	mm0, [edx + M(2,2)]
	load_swapped mm1, mm4, [edx + M(3,2)]
	movq	mm2, [edx + M(1,2)]
	pfmul	mm0, mm1
	pfmul	mm2, mm1
	pxor	mm0, mm7
	pxor	mm2, mm7
	pfacc	mm0, mm2
	movq	[esp + pair(0)], mm0
	movq	mm0, [edx + M(1,2)]
	movq	mm2, [edx + M(0,2)]
	load_swapped mm1, mm4, [edx + M(2,2)]
	load_swapped mm3, mm4, [edx + M(3,2)]
	pfmul	mm0, mm1
	pfmul	mm2, mm3
	pxor	mm0, mm7
	pxor	mm2, mm7
	pfacc	mm0, mm2
	movq	[esp + pair(1)], mm0
	movq	mm0, [edx + M(0,2)]
	load_swapped mm1, mm4, [edx + M(2,2)]
	load_swapped mm3, mm4, [edx + M(1,2)]
	pfmul	mm1, mm0
	pfmul	mm3, mm0
	pxor	mm1, mm7
	pxor	mm3, mm7
	pfacc	mm1, mm3
	movq	[esp + pair(2)], mm1

	; the same, columns 0 and 1
	movq	mm0, [edx + M(2,0)]
	movq	mm2, [edx + M(1,0)]
	load_swapped mm1, mm4, [edx + M(3,0)]
	pfmul	mm0, mm1
	pfmul	mm2, mm1
	pxor	mm0, mm7
	pxor	mm2, mm7
	pfacc	mm0, mm2
	movq	[esp + pair(3)], mm0
	movq	mm0, [edx + M(1,0)]
	movq	mm2, [edx + M(0,0)]
	load_swapped mm1, mm4, [edx + M(2,0)]
	load_swapped mm3, mm4, [edx + M(3,0)]
	pfmul	mm0, mm1
	pfmul	mm2, mm3
	pxor	mm0, mm7
	pxor	mm2, mm7
	pfacc	mm0, mm2
	movq	[esp + pair(4)], mm0
	movq	mm0, [edx + M(0,0)]
	movq	mm1, mm4
	punpckhdq mm1, mm1
	punpckldq mm1, mm4
	load_swapped mm3, mm4, [edx + M(1,0)]
	pfmul	mm1, mm0
	pfmul	mm3, mm0
	pxor	mm1, mm7
	pxor	mm3, mm7
	pfacc	mm1, mm3
	movq	[esp + pair(5)], mm1
	transpose_to_stack
	; row 0 of the cofactors
	movq	mm3, [esp + M(1,0)]
	movq	mm4, [esp + M(1,2)]
	movq	mm5, [esp + pair(0)]
	movq	mm6, [esp + pair(1)]
	movq	mm7, [esp + pair(2)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm4
	punpckhdq mm2, mm2
	movq	mm1, mm0
	punpckldq mm2, mm7
	punpckldq mm0, mm4
	pfmul	mm2, mm4
	pfmul	mm0, mm5
	pxor	mm2, [sign_of_high]
	pxor	mm0, [sign_of_high]
	pfacc	mm2, mm2
	pfacc	mm0, mm0
	punpckldq mm1, mm1
	pfmul	mm1, mm6
	pfadd	mm0, mm1
	movq	mm1, mm3
	pfmul	mm1, mm5
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(0,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pxor	mm0, [sign_of_high]
	pfacc	mm0, mm0
	pxor	mm2, [sign_of_low]
	movq	mm1, mm7
	pfacc	mm2, mm2
	pfmul	mm1, mm4
	pfadd	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(0,2)], mm0

	; row 1
	movq	mm3, [esp + M(0,0)]
	movq	mm4, [esp + M(0,2)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm4
	punpckldq mm2, mm7
	pfmul	mm0, mm5
	pfmul	mm2, mm4
	pxor	mm0, [sign_of_low]
	pxor	mm2, [sign_of_low]
	pfacc	mm0, mm0
	pfacc	mm2, mm2
	movq	mm1, mm4
	punpckhdq mm1, mm1
	pfmul	mm1, mm6
	pfsub	mm0, mm1
	movq	mm1, mm3
	pfmul	mm1, mm5
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(1,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pxor	mm0, [sign_of_low]
	pxor	mm2, [sign_of_high]
	pfacc	mm0, mm0
	pfacc	mm2, mm2
	movq	mm1, mm7
	pfmul	mm1, mm4
	pfsub	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(1,2)], mm0

	; row 2
	movq	mm3, [esp + M(3,0)]
	movq	mm4, [esp + M(3,2)]
	movq	mm5, [esp + pair(3)]
	movq	mm6, [esp + pair(4)]
	movq	mm7, [esp + pair(5)]
	movq	mm0, mm3
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm4
	punpckldq mm2, mm7
	pfmul	mm0, mm5
	pfmul	mm2, mm4
	pxor	mm0, [sign_of_high]
	pxor	mm2, [sign_of_high]
	pfacc	mm0, mm0
	pfacc	mm2, mm2
	movq	mm1, mm4
	punpckhdq mm1, mm1
	pfmul	mm1, mm6
	pfadd	mm0, mm1
	movq	mm1, mm5
	pfmul	mm1, mm3
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(2,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pxor	mm0, [sign_of_high]
	pxor	mm2, [sign_of_low]
	pfacc	mm0, mm0
	movq	mm1, mm4
	pfacc	mm2, mm2
	pfmul	mm1, mm7
	pfadd	mm0, mm1
	punpckhdq mm0, mm0
	movq	mm1, mm7
	punpckhdq mm1, mm1
	pfmul	mm1, mm4
	pfsub	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(2,2)], mm0

	; row 3
	movq	mm3, [esp + M(2,0)]
	movq	mm4, [esp + M(2,2)]
	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm0
	punpckhdq mm2, mm2
	punpckldq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm4
	pfmul	mm2, mm4
	pxor	mm0, [sign_of_high]
	pxor	mm2, [sign_of_low]
	pfacc	mm0, mm0
	movq	mm1, mm3
	pfacc	mm2, mm2
	punpckhdq mm1, mm1
	pfmul	mm1, mm5
	pfsub	mm0, mm1
	movq	mm1, mm5
	pfmul	mm1, mm3
	pfadd	mm2, mm1
	punpckldq mm0, mm2
	movq	[ecx + M(3,0)], mm0

	movq	mm0, mm5
	movq	mm2, mm6
	punpckhdq mm0, mm6
	punpckldq mm2, mm7
	pfmul	mm0, mm3
	pfmul	mm2, mm3
	pxor	mm0, [sign_of_low]
	pxor	mm2, [sign_of_high]
	pfacc	mm0, mm0
	pfacc	mm2, mm2
	movq	mm1, mm7
	pfmul	mm1, mm4
	punpckhdq mm7, mm7
	pfsub	mm0, mm1
	pfmul	mm7, mm4
	punpckhdq mm0, mm0
	pfadd	mm2, mm7
	punpckldq mm0, mm2
	movq	[ecx + M(3,2)], mm0
	divide_by_determinant
	mov	esp, eax
	ret
