; Versions of the vector routines behind exported pointers; vector.cpp has the C++ ones. __fastcall: ecx and edx are the first two
; arguments. "rgh" results come straight from the table approximation of the processor, the others have one Newton-Raphson step.
%include "p3_simd.inc"

	extern	zero, half, one, one_and_half, three
	extern	high_halves, sign_high, sign_low

section .text

; st0 = x*x + y*y + z*z of the vector at edx
%macro length_squared_fpu 0
	fld	dword [edx + vec3.x]
	fmul	dword [edx + vec3.x]
	fld	dword [edx + vec3.y]
	fmul	dword [edx + vec3.y]
	fld	dword [edx + vec3.z]
	fmul	dword [edx + vec3.z]
	fxch	st2
	faddp	st1
	faddp	st1
%endmacro

; xmm7 = x*x + y*y + z*z, from the squares in xmm7. Changes xmm5 and xmm6.
%macro add_squares_sse 0
	movaps	xmm5, xmm7
	movhlps	xmm6, xmm7
	shufps	xmm5, xmm5, 1
	addss	xmm7, xmm5
	addss	xmm7, xmm6
%endmacro

; void vec3_mag(float *out, const vec3_t &v): length of v
fastproc vec3_mag_fpu, 8
	length_squared_fpu
	fsqrt
	fstp	dword [ecx]
	ret

	align	16
fastproc vec3_mag_3dnow, 8
	movq	mm7, [edx + vec3.x]
	movd	mm6, [edx + vec3.z]
	pfmul	mm7, mm7
	pfmul	mm6, mm6
	pfacc	mm7, mm7
	pfadd	mm6, mm7			; length squared
	pfrsqrt	mm7, mm6
	movq	mm5, mm7
	pfmul	mm7, mm7
	pfrsqit1 mm7, mm6
	pfrcpit2 mm7, mm5
	pfmul	mm6, mm7
	movd	[ecx], mm6
	femms
	ret

	align	16
; Reads 16 bytes of v. The root is computed as in sqrt_acc_sse.
fastproc vec3_mag_sse, 8
	movups	xmm7, [edx]
	mulps	xmm7, xmm7
	add_squares_sse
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
	movss	[ecx], xmm6
	ret

	align	16
; void vec3_mag_rgh(float *out, const vec3_t &v). The well-known integer estimate of the reciprocal root with one step:
; r = r * (1.5 - a / 2 * r * r), then a * r.
fastproc vec3_mag_rgh_fpu, 8
%define squared	[esp]
%define guess	[esp + 4]
	sub	esp, 8
	length_squared_fpu
	fst	dword squared
	fmul	dword [half]
	mov	eax, squared
	mov	edx, 0x5f3759df
	shr	eax, 1
	sub	edx, eax
	mov	guess, edx
	fld	dword guess
	fmul	dword guess
	fld	dword squared
	fmul	dword guess
	fxch	st2
	fmulp	st1
	fsubr	dword [one_and_half]
	fmulp	st1
	fstp	dword [ecx]
	add	esp, 8
	ret

	align	16
fastproc vec3_mag_rgh_3dnow, 8
	movq	mm7, [edx + vec3.x]
	movd	mm6, [edx + vec3.z]
	pfmul	mm7, mm7
	pfmul	mm6, mm6
	pfacc	mm7, mm7
	pfadd	mm6, mm7			; length squared
	pfrsqrt	mm7, mm6
	pfmul	mm6, mm7
	movd	[ecx], mm6
	femms
	ret

	align	16

fastproc vec3_mag_rgh_sse, 8
	movups	xmm7, [edx]
	mulps	xmm7, xmm7
	add_squares_sse
	comiss	xmm7, [zero]
	jz	.done
	rsqrtss	xmm4, xmm7
	mulss	xmm7, xmm4
.done:
	movss	[ecx], xmm7
	ret

	align	16
; void vec3_cross(vec3_t *r, const vec3_t &a, const vec3_t &b). sic: like the C++ version this is b x a.
fastproc vec3_cross_fpu, 12
	mov	eax, [esp + arg(1)]
	fld	dword [edx + vec3.y]
	fmul	dword [eax + vec3.z]
	fld	dword [edx + vec3.z]
	fmul	dword [eax + vec3.y]
	fld	dword [edx + vec3.x]
	fmul	dword [eax + vec3.z]
	fld	dword [edx + vec3.z]
	fmul	dword [eax + vec3.x]
	fld	dword [edx + vec3.x]
	fmul	dword [eax + vec3.y]
	fld	dword [edx + vec3.y]
	fmul	dword [eax + vec3.x]
	fxch	st4
	fsubrp	st5
	fxch	st1
	fsubp	st2
	fxch	st2
	fsubrp	st2
	fstp	dword [ecx + vec3.y]
	fstp	dword [ecx + vec3.z]
	fstp	dword [ecx + vec3.x]
	ret	4

	align	16
fastproc vec3_cross_3dnow, 12
	mov	eax, [esp + arg(1)]
	movd	mm0, [eax + vec3.y]
	movd	mm1, [eax + vec3.z]
	punpckldq mm0, [eax + vec3.x]		; b.y, b.x
	punpckldq mm2, mm1
	punpckldq mm1, [eax + vec3.y]		; b.z, b.y
	punpckhdq mm2, mm0			; b.z, b.x
	movq	mm7, [sign_low]
	movq	mm6, [sign_high]
	pxor	mm1, mm7
	movq	mm3, [edx + vec3.x]		; a.x, a.y
	pxor	mm0, mm7
	pfmul	mm0, mm3
	punpckldq mm3, [edx + vec3.z]		; a.x, a.z
	pfmul	mm1, [edx + vec3.y]
	pxor	mm2, mm6
	pfmul	mm2, mm3
	pfacc	mm0, mm0
	movd	[ecx + vec3.z], mm0
	pfacc	mm1, mm2
	movq	[ecx + vec3.x], mm1
	femms
	ret	4

	align	16
; pswapd and pfnacc save the sign changes.
fastproc vec3_cross_3dnowext, 12
	mov	eax, [esp + arg(1)]
	movq	mm7, [edx + vec3.x]		; a.x, a.y
	movq	mm3, [eax + vec3.x]		; b.x, b.y
	pswapd	mm6, mm7			; a.y, a.x
	pswapd	mm4, [edx + vec3.y]		; a.z, a.y
	pfmul	mm6, mm3
	punpckldq mm3, [eax + vec3.z]		; b.x, b.z
	pfnacc	mm6, mm6
	punpckldq mm7, mm4			; a.x, a.z
	pswapd	mm3, mm3			; b.z, b.x
	pfmul	mm4, [eax + vec3.y]
	pfmul	mm7, mm3
	movd	[ecx + vec3.z], mm6
	pfnacc	mm4, mm7
	movq	[ecx + vec3.x], mm4
	femms
	ret	4

	align	16
; All six products in two registers, then sorted into the two sides of the difference.
fastproc vec3_cross_sse, 12
	mov	eax, [esp + arg(1)]
	movups	xmm7, [eax]
	movups	xmm6, [edx]
	movaps	xmm5, xmm7
	movaps	xmm4, xmm6
	shufps	xmm5, xmm5, 0x18
	shufps	xmm4, xmm4, 0x42
	shufps	xmm7, xmm7, 0x06
	shufps	xmm6, xmm6, 0x09
	mulps	xmm5, xmm4
	mulps	xmm7, xmm6
	movaps	xmm4, xmm5
	movaps	xmm6, xmm7
	shufps	xmm7, xmm4, 0x80
	shufps	xmm5, xmm6, 0x17
	shufps	xmm7, xmm7, 0x39
	shufps	xmm5, xmm5, 0x06
	subps	xmm5, xmm7
	movlps	[ecx + vec3.x], xmm5
	movhlps	xmm5, xmm5
	movss	[ecx + vec3.z], xmm5
	ret	4

	align	16
; int vec3_cmp_mag(const vec3_t &a, const vec3_t &b): 0 = same length, 1 = a is longer, 2 = b is longer.
; st0 = a * a, st1 = b * b
%macro both_squares_fpu 0
	fld	dword [ecx + vec3.x]
	fmul	dword [ecx + vec3.x]
	fld	dword [ecx + vec3.y]
	fmul	dword [ecx + vec3.y]
	fld	dword [ecx + vec3.z]
	fmul	dword [ecx + vec3.z]
	fld	dword [edx + vec3.x]
	fmul	dword [edx + vec3.x]
	fld	dword [edx + vec3.y]
	fmul	dword [edx + vec3.y]
	fld	dword [edx + vec3.z]
	fmul	dword [edx + vec3.z]
	fxch	st5
	faddp	st4
	faddp	st1
	fxch	st1
	faddp	st2
	faddp	st2
%endmacro

fastproc vec3_cmp_mag_fpu, 8
	both_squares_fpu
	xor	eax, eax
	fcompp
	fstsw	ax
	sahf
	setnz	al
	setb	dh
	add	al, dh
	xor	ah, ah
	ret

	align	16
fastproc vec3_cmp_mag_cmov, 8
	both_squares_fpu
	xor	eax, eax
	fcomip	st1
	ffreep	st1
	setnz	al
	setb	dh
	add	al, dh
	ret

	align	16
fastproc vec3_cmp_mag_3dnow, 8
	movq	mm0, [ecx + vec3.x]
	movq	mm1, [edx + vec3.x]
	pfmul	mm0, mm0
	movd	mm2, [ecx + vec3.z]
	pfmul	mm1, mm1
	punpckldq mm2, [edx + vec3.z]
	pfmul	mm2, mm2
	pfacc	mm0, mm1
	pfadd	mm2, mm0			; a * a, b * b
	punpckldq mm0, mm2
	punpckldq mm1, mm2
	pfcmpge	mm0, mm2			; high half: a * a >= b * b
	pfcmpeq	mm1, mm2			; high half: a * a == b * b
	psrlq	mm0, 32
	movd	edx, mm0
	psrlq	mm1, 32
	cmp	edx, -1
	movd	edx, mm1
	femms
	setnz	al
	cmp	edx, -1
	setnz	ah
	add	al, ah
	and	eax, 15
	ret

	align	16
; With pswapd and pmovmskb both comparisons go into one mask.
fastproc vec3_cmp_mag_3dnowext, 8
	movq	mm0, [ecx + vec3.x]
	movq	mm1, [edx + vec3.x]
	pfmul	mm0, mm0
	movd	mm2, [ecx + vec3.z]
	pfmul	mm1, mm1
	punpckldq mm2, [edx + vec3.z]
	pfmul	mm2, mm2
	pfacc	mm0, mm1
	pfadd	mm2, mm0			; a * a, b * b
	punpckldq mm0, mm2
	pswapd	mm1, mm2
	pfcmpge	mm0, mm2
	pfcmpeq	mm1, mm2
	punpckhdq mm0, mm1
	pmovmskb eax, mm0			; bits 0-3: a * a >= b * b, bits 4-7: equal
	femms
	cmp	eax, 0xff
	setnz	dl
	and	eax, 15
	setz	al
	add	al, dl
	ret

	align	16
fastproc vec3_cmp_mag_sse, 8
	movups	xmm0, [ecx]
	movups	xmm1, [edx]
	mulps	xmm0, xmm0
	mulps	xmm1, xmm1
	movaps	xmm4, xmm0
	movaps	xmm5, xmm1
	movhlps	xmm2, xmm0
	movhlps	xmm3, xmm1
	shufps	xmm4, xmm4, 1
	shufps	xmm5, xmm5, 1
	addss	xmm0, xmm4
	addss	xmm1, xmm5
	addss	xmm2, xmm0
	addss	xmm3, xmm1
	xor	eax, eax
	comiss	xmm2, xmm3
	setnz	al
	setb	dh
	add	al, dh
	ret

	align	16
; int vec3_cmp(const vec3_t &a, const vec3_t &b): 0 = equal, 1 = different
fastproc vec3_cmp_fpu, 8
	save	ebx
	fld	dword [ecx + vec3.x]
	fld	dword [ecx + vec3.y]
	fld	dword [ecx + vec3.z]
	fxch	st2
	fcomp	dword [edx + vec3.x]
	fnstsw	ax
	and	ah, 0x40			; C3: equal
	setz	bl
	fcomp	dword [edx + vec3.y]
	fnstsw	ax
	and	ah, 0x40
	setz	bh
	fcomp	dword [edx + vec3.z]
	fnstsw	ax
	and	ah, 0x40
	setz	al
	or	bl, bh
	and	eax, 0xff
	or	al, bl
	restore	ebx
	ret

	align	16
; Needs fcomip, which came with cmov.
fastproc vec3_cmp_cmov, 8
	fld	dword [ecx + vec3.x]
	fld	dword [edx + vec3.x]
	fcomip	st1
	ffreep	st0
	setnz	al
	fld	dword [ecx + vec3.y]
	fld	dword [edx + vec3.y]
	fcomip	st1
	setnz	ah
	fld	dword [ecx + vec3.z]
	fld	dword [edx + vec3.z]
	or	ah, al
	fcomip	st1
	fucompp					; only removes y and z of a
	setnz	al
	or	al, ah
	and	eax, 0xff
	ret

	align	16

; Reads 16 bytes of each vector. psrlq moves the result for y to bit 0 and clears the rest, so the fourth float does not count.
fastproc vec3_cmp_3dnow, 8
	movq	mm0, [ecx]
	movq	mm1, [ecx + 8]
	pfcmpeq	mm0, [edx]
	pfcmpeq	mm1, [edx + 8]
	pand	mm1, mm0
	psrlq	mm0, 63				; y is equal
	pand	mm1, mm0
	movd	eax, mm1
	femms
	xor	eax, 1
	ret

	align	16
fastproc vec3_cmp_3dnow_mmxext, 8
	movq	mm1, [ecx + 8]
	movq	mm0, [ecx]
	pfcmpeq	mm1, [edx + 8]
	pfcmpeq	mm0, [edx]
	por	mm1, [high_halves]		; the fourth float does not count
	pand	mm1, mm0
	pmovmskb eax, mm1
	femms
	cmp	eax, 0xff
	setnz	al
	ret

	align	16
fastproc vec3_cmp_sse, 8
	movups	xmm7, [ecx]
	movups	xmm6, [edx]
	cmpeqps	xmm7, xmm6
	movmskps eax, xmm7
	and	eax, 7
	cmp	eax, 7
	setnz	al
	ret

	align	16
; void vec3_normalize_fast(vec3_t *r, const vec3_t &v): v / |v|. No version looks for length 0, the C++ one does.
fastproc vec3_normalize_fast_fpu, 8
	length_squared_fpu
	fsqrt
	fdivr	dword [one]
	fld	dword [edx + vec3.x]
	fmul	st1
	fld	dword [edx + vec3.y]
	fmul	st2
	fld	dword [edx + vec3.z]
	fmulp	st3
	fstp	dword [ecx + vec3.y]
	fstp	dword [ecx + vec3.x]
	fstp	dword [ecx + vec3.z]
	ret

	align	16
fastproc vec3_normalize_fast_3dnow, 8
	movq	mm0, [edx + vec3.x]
	movd	mm1, [edx + vec3.z]
	pfmul	mm0, mm0
	pfmul	mm1, mm1
	pfacc	mm0, mm0
	pfadd	mm0, mm1			; length squared
	pfrsqrt	mm2, mm0
	movq	mm1, mm2
	pfmul	mm2, mm2
	pfrsqit1 mm2, mm0
	pfrcpit2 mm2, mm1			; 1 / length
	movq	mm1, mm2
	pfmul	mm2, [edx + vec3.z]
	punpckldq mm1, mm1
	pfmul	mm1, [edx + vec3.x]
	movd	[ecx + vec3.z], mm2
	movq	[ecx + vec3.x], mm1
	femms
	ret

	align	16

fastproc vec3_normalize_fast_sse, 8
	movups	xmm7, [edx]
	movaps	xmm0, xmm7
	mulps	xmm7, xmm7
	add_squares_sse
	rsqrtss	xmm4, xmm7
	movss	xmm3, [three]
	mulss	xmm7, xmm4
	movss	xmm1, [half]
	mulss	xmm7, xmm4
	mulss	xmm1, xmm4
	subss	xmm3, xmm7
	mulss	xmm1, xmm3
	shufps	xmm1, xmm1, 0
	mulps	xmm0, xmm1
	movlps	[ecx + vec3.x], xmm0
	movhlps	xmm2, xmm0
	movss	[ecx + vec3.z], xmm2
	ret
