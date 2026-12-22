; Versions of the scalar routines behind exported pointers: memset32b, memcpy32b (counts are dwords), division, reciprocal and
; square root. "acc" results have one Newton-Raphson step after the table approximation of the processor, "rgh" ones do not.
%include "p3_simd.inc"

	extern	zero, half, one, two, three

section .text

; void memset32b(void *to, int count, int value)
fastproc memset32b_fpu, 12
	mov	eax, [esp + arg(1)]
	save	edi, ecx
	mov	edi, ecx
	mov	ecx, edx
	cld
	rep stosd
	restore	edi, ecx
	ret	4

; %1 = movq or movntq. One dword first if the target is not on a multiple of 8, then 32 bytes at a time, then single dwords.
%macro memset_mmx 1
	mov	eax, [esp + arg(1)]
	movd	mm7, eax
	save	ecx, edi
	mov	edi, ecx
	and	ecx, 7
	punpckldq mm7, mm7
	jz	.aligned
	movd	[edi], mm7
	add	edi, 4
	dec	edx
.aligned:
	mov	ecx, edx
	movq	mm6, mm7
	shr	ecx, 3
	and	edx, 7
	cmp	ecx, 0
	jz	.blocks_done
.block:
	%1	[edi], mm7
	%1	[edi + 8], mm6
	%1	[edi + 16], mm7
	%1	[edi + 24], mm6
	add	edi, 32
	dec	ecx
	jnz	short .block
.blocks_done:
	emms
	cmp	edx, 0
	jnz	.rest
	restore	ecx, edi
	ret	4

	align	16
.rest:
	mov	eax, [esp + arg(1)]
.dword:
	mov	[edi], eax
	add	edi, 4
	dec	edx
	jnz	short .dword
	restore	ecx, edi
	ret	4
%endmacro

	align	16
fastproc memset32b_mmx, 12
	memset_mmx movq

	align	16
; As above, past the cache.
fastproc memset32b_mmxext, 12
	memset_mmx movntq

	align	16
; void memcpy32b(void *to, const void *from, int count)
fastproc memcpy32b_fpu, 12
	mov	eax, [esp + arg(1)]
	save	edi, esi, ecx
	mov	edi, ecx
	mov	esi, edx
	mov	ecx, eax
	cld
	rep movsd
	restore	edi, esi, ecx
	ret	4

; %1 = movq or movntq for writing
%macro memcpy_mmx 1
	mov	eax, [esp + arg(1)]
	save	ecx, edi, esi
	mov	edi, ecx
	mov	esi, edx
	mov	edx, eax
	and	ecx, 7
	jz	.aligned
	mov	eax, [esi]
	add	esi, 4
	mov	[edi], eax
	add	edi, 4
	dec	edx
.aligned:
	mov	ecx, edx
	and	edx, 7
	shr	ecx, 3
	cmp	ecx, 0
	jz	.blocks_done
.block:
	movq	mm4, [esi]
	movq	mm5, [esi + 8]
	movq	mm6, [esi + 16]
	movq	mm7, [esi + 24]
	%1	[edi], mm4
	%1	[edi + 8], mm5
	%1	[edi + 16], mm6
	%1	[edi + 24], mm7
	add	edi, 32
	add	esi, 32
	dec	ecx
	jnz	short .block
.blocks_done:
	emms
	cmp	edx, 0
	jnz	.dword
	restore	ecx, edi, esi
	ret	4

	align	16
.dword:
	mov	eax, [esi]
	add	esi, 4
	mov	[edi], eax
	add	edi, 4
	dec	edx
	jnz	short .dword
	restore	ecx, edi, esi
	ret	4
%endmacro

	align	16
fastproc memcpy32b_mmx, 12
	memcpy_mmx movq

	align	16
; As above, past the cache.
fastproc memcpy32b_mmxext, 12
	memcpy_mmx movntq

; Returns the low float of %1 in st0, as __cdecl wants it.
%macro return_mmx 1
	sub	esp, 4
	movd	[esp], %1
	femms
	fld	dword [esp]
	add	esp, 4
	ret
%endmacro

%macro return_sse 1
	sub	esp, 4
	movss	[esp], %1
	fld	dword [esp]
	add	esp, 4
	ret
%endmacro

	align	16
; float div_acc(float a, float b): a / b
cdeclproc div_acc_fpu
	fld	dword [esp + arg(1)]
	fdiv	dword [esp + arg(2)]
	ret

	align	16
cdeclproc div_acc_3dnow
	movd	mm0, [esp + arg(2)]
	pfrcp	mm1, mm0
	punpckldq mm0, mm0
	pfrcpit1 mm0, mm1
	movd	mm2, [esp + arg(1)]
	pfrcpit2 mm0, mm1
	pfmul	mm2, mm0
	return_mmx mm2

	align	16
; With r close to 1 / b the better value is 2 * r - b * r * r.
cdeclproc div_acc_sse
	movss	xmm0, [esp + arg(2)]
	rcpss	xmm1, [esp + arg(2)]
	movss	xmm2, [two]
	mulss	xmm0, xmm1
	mulss	xmm2, xmm1
	mulss	xmm0, xmm1
	subss	xmm2, xmm0
	mulss	xmm2, [esp + arg(1)]
	return_sse xmm2

	align	16
; float div_rgh(float a, float b): a / b
cdeclproc div_rgh_fpu
	fld	dword [esp + arg(2)]
	fdivr	dword [esp + arg(1)]
	ret

	align	16
cdeclproc div_rgh_3dnow
	pfrcp	mm0, [esp + arg(2)]
	pfmul	mm0, [esp + arg(1)]
	return_mmx mm0

	align	16
cdeclproc div_rgh_sse
	rcpss	xmm0, [esp + arg(2)]
	mulss	xmm0, [esp + arg(1)]
	return_sse xmm0

	align	16
; float recip_acc(float a): 1 / a
cdeclproc recip_acc_fpu
	fld	dword [one]
	fdiv	dword [esp + arg(1)]
	ret

	align	16
cdeclproc recip_acc_3dnow
	movd	mm0, [esp + arg(1)]
	pfrcp	mm1, mm0
	punpckldq mm0, mm0
	pfrcpit1 mm0, mm1
	pfrcpit2 mm0, mm1
	return_mmx mm0

	align	16
cdeclproc recip_acc_sse
	movss	xmm0, [esp + arg(1)]
	rcpss	xmm1, [esp + arg(1)]
	movss	xmm2, [two]
	mulss	xmm0, xmm1
	mulss	xmm2, xmm1
	mulss	xmm0, xmm1
	subss	xmm2, xmm0
	return_sse xmm2

	align	16
; float recip_rgh(float a): 1 / a
cdeclproc recip_rgh_fpu
	fld	dword [esp + arg(1)]
	fdivr	dword [one]
	ret

	align	16
cdeclproc recip_rgh_3dnow
	pfrcp	mm0, [esp + arg(1)]
	return_mmx mm0

	align	16
cdeclproc recip_rgh_sse
	rcpss	xmm0, [esp + arg(1)]
	return_sse xmm0

	align	16
; float sqrt_acc(float a)
cdeclproc sqrt_acc_fpu
	fld	dword [esp + arg(1)]
	fsqrt
	ret

	align	16
; a times the reciprocal root
cdeclproc sqrt_acc_3dnow
	movd	mm0, [esp + arg(1)]
	pfrsqrt	mm1, mm0
	movq	mm2, mm1
	pfmul	mm1, mm1
	pfrsqit1 mm1, mm0
	pfrcpit2 mm1, mm2
	pfmul	mm0, mm1
	return_mmx mm0

	align	16
; With r close to 1 / sqrt(a) the better value is r / 2 * (3 - a * r * r). 0 stays 0.
cdeclproc sqrt_acc_sse
	movss	xmm7, [esp + arg(1)]
	comiss	xmm7, [zero]
	movaps	xmm6, xmm7
	jz	.done
	rsqrtss	xmm4, xmm7
	movss	xmm0, [three]
	mulss	xmm7, xmm4
	movss	xmm1, [half]
	mulss	xmm7, xmm4
	mulss	xmm1, xmm4
	subss	xmm0, xmm7
	mulss	xmm1, xmm0
	mulss	xmm6, xmm1
.done:
	return_sse xmm6

	align	16
; float sqrt_rgh(float a)
cdeclproc sqrt_rgh_fpu
	fld	dword [esp + arg(1)]
	fsqrt
	ret

	align	16
cdeclproc sqrt_rgh_3dnow
	movd	mm0, [esp + arg(1)]
	pfrsqrt	mm1, mm0
	pfmul	mm0, mm1
	return_mmx mm0

	align	16
; sic: for 0 this returns whatever is in xmm3.
cdeclproc sqrt_rgh_sse
	movss	xmm4, [esp + arg(1)]
	comiss	xmm4, [zero]
	jz	.done
	rsqrtss	xmm3, xmm4
	mulss	xmm3, xmm4
.done:
	return_sse xmm3
