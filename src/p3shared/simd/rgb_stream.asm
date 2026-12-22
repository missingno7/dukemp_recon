; MMX versions of the colour stream functions in rgb_stream.cpp: d[i] = a[i] op b[i] for n colours of four bytes.
; __fastcall: ecx = d, edx = a; b (or the constant scale) and n are on the stack.
%include "p3_simd.inc"

section .data

no_alpha:	dd 0x00ffffff, 0x00ffffff

section .text

%macro stream_setup 0
	mov	eax, [esp + arg(1)]
	save	ebx
	mov	ebx, [esp + arg(2)]
%endmacro

; void rgb_stream_add(d, a, b, n): sums stop at 255. One colour first if d is not on a multiple of 8, then blocks of 16, pairs,
; and the last one.
fastproc rgb_stream_add_mmx, 16
	stream_setup
	test	ecx, 7
	jz	.blocks
	movd	mm0, [eax]
	paddusb	mm0, [edx]
	movd	[ecx], mm0
	dec	ebx
	add	edx, 4
	add	ecx, 4
	add	eax, 4
	align	16
.blocks:
	cmp	ebx, 16
	jb	.pairs
	movq	mm0, [edx]
	movq	mm1, [edx + 8]
	movq	mm2, [edx + 16]
	movq	mm3, [edx + 24]
	movq	mm4, [edx + 32]
	movq	mm5, [edx + 40]
	movq	mm6, [edx + 48]
	movq	mm7, [edx + 56]
	paddusb	mm0, [eax]
	paddusb	mm1, [eax + 8]
	paddusb	mm2, [eax + 16]
	paddusb	mm3, [eax + 24]
	paddusb	mm4, [eax + 32]
	paddusb	mm5, [eax + 40]
	paddusb	mm6, [eax + 48]
	paddusb	mm7, [eax + 56]
	movq	[ecx], mm0
	movq	[ecx + 8], mm1
	movq	[ecx + 16], mm2
	movq	[ecx + 24], mm3
	movq	[ecx + 32], mm4
	movq	[ecx + 40], mm5
	movq	[ecx + 48], mm6
	movq	[ecx + 56], mm7
	add	eax, 64
	add	edx, 64
	add	ecx, 64
	sub	ebx, 16
	jmp	short .blocks
	align	16
.pairs:
	cmp	ebx, 1
	jle	.last
	movq	mm0, [edx]
	paddusb	mm0, [eax]
	add	edx, 8
	movq	[ecx], mm0
	add	eax, 8
	add	ecx, 8
	sub	ebx, 2
	jmp	short .pairs
.last:						; flags of cmp ebx, 1
	jnz	.done
	movd	mm0, [edx]
	paddusb	mm0, [eax]
	movd	[ecx], mm0
.done:
	emms
	restore	ebx
	ret	8

; Four pairs of rgb_stream_add_noalpha, %1 = offset. mm7 = no_alpha
%macro add_noalpha_8 1
	movq	mm0, [eax + %1]
	movq	mm1, [eax + %1 + 8]
	pand	mm0, mm7
	pand	mm1, mm7
	movq	mm2, [eax + %1 + 16]
	movq	mm3, [eax + %1 + 24]
	pand	mm2, mm7
	pand	mm3, mm7
	paddusb	mm0, [edx + %1]
	paddusb	mm1, [edx + %1 + 8]
	paddusb	mm2, [edx + %1 + 16]
	paddusb	mm3, [edx + %1 + 24]
	movq	[ecx + %1], mm0
	movq	[ecx + %1 + 8], mm1
	movq	[ecx + %1 + 16], mm2
	movq	[ecx + %1 + 24], mm3
%endmacro

	align	16
; void rgb_stream_add_noalpha(d, a, b, n): the same, but the alpha of a stays.
fastproc rgb_stream_add_noalpha_mmx, 16
	stream_setup
	movq	mm7, [no_alpha]
	test	ecx, 7
	jz	.blocks
	movd	mm0, [eax]
	pand	mm0, mm7
	paddusb	mm0, [edx]
	movd	[ecx], mm0
	dec	ebx
	add	edx, 4
	add	ecx, 4
	add	eax, 4
	align	16
.blocks:
	cmp	ebx, 16
	jb	.pairs
	add_noalpha_8 0
	add_noalpha_8 32
	add	eax, 64
	add	edx, 64
	add	ecx, 64
	sub	ebx, 16
	jmp	.blocks
	align	16
.pairs:
	cmp	ebx, 1
	jle	.last
	movq	mm0, [eax]
	pand	mm0, mm7
	paddusb	mm0, [edx]
	add	edx, 8
	movq	[ecx], mm0
	add	eax, 8
	add	ecx, 8
	sub	ebx, 2
	jmp	short .pairs
.last:
	jnz	.done
	movd	mm0, [eax]
	pand	mm0, mm7
	paddusb	mm0, [edx]
	movd	[ecx], mm0
.done:
	emms
	restore	ebx
	ret	8

; The scale functions multiply bytes as fractions of 256. A byte is loaded into the high half of its word; the MMX versions
; shift both factors down for pmullw, the others take the high half of the product with pmulhuw. Blocks of 4, then the rest.

	align	16
; void rgb_stream_scale(d, a, b, n): a * b / 256
fastproc rgb_stream_scale_mmx, 16
	stream_setup
	shr	ebx, 2
	jz	.rest
.block:
	punpcklbw mm0, [edx]
	punpcklbw mm4, [eax]
	punpcklbw mm1, [edx + 4]
	punpcklbw mm5, [eax + 4]
	punpcklbw mm2, [edx + 8]
	punpcklbw mm6, [eax + 8]
	punpcklbw mm3, [edx + 12]
	punpcklbw mm7, [eax + 12]
	add	edx, 16
	add	eax, 16
	psrlw	mm0, 8
	psrlw	mm1, 8
	psrlw	mm2, 8
	psrlw	mm3, 8
	psrlw	mm4, 8
	psrlw	mm5, 8
	psrlw	mm6, 8
	psrlw	mm7, 8
	pmullw	mm0, mm4
	pmullw	mm1, mm5
	pmullw	mm2, mm6
	pmullw	mm3, mm7
	psrlw	mm0, 8
	psrlw	mm1, 8
	psrlw	mm2, 8
	psrlw	mm3, 8
	packuswb mm0, mm1
	packuswb mm2, mm3
	movq	[ecx], mm0
	movq	[ecx + 8], mm2
	add	ecx, 16
	dec	ebx
	jnz	short .block
.rest:
	mov	ebx, [esp + arg(2)]
	and	ebx, 3
	jz	.done
.colour:
	punpcklbw mm0, [edx]
	punpcklbw mm1, [eax]
	add	edx, 4
	add	eax, 4
	psrlw	mm0, 8
	psrlw	mm1, 8
	pmullw	mm0, mm1
	psrlw	mm0, 8
	packuswb mm0, mm0
	movd	[ecx], mm0
	add	ecx, 4
	dec	ebx
	jnz	short .colour
.done:
	emms
	restore	ebx
	ret	8

	align	16
fastproc rgb_stream_scale_mmxext, 16
	stream_setup
	shr	ebx, 2
	jz	.rest
.block:
	punpcklbw mm0, [edx]
	punpcklbw mm1, [eax]
	punpcklbw mm2, [edx + 4]
	punpcklbw mm3, [eax + 4]
	punpcklbw mm4, [edx + 8]
	punpcklbw mm5, [eax + 8]
	punpcklbw mm6, [edx + 12]
	punpcklbw mm7, [eax + 12]
	add	edx, 16
	add	eax, 16
	pmulhuw	mm0, mm1
	pmulhuw	mm2, mm3
	pmulhuw	mm4, mm5
	pmulhuw	mm6, mm7
	psrlw	mm0, 8
	psrlw	mm2, 8
	psrlw	mm4, 8
	psrlw	mm6, 8
	packuswb mm0, mm2
	packuswb mm4, mm6
	movq	[ecx], mm0
	movq	[ecx + 8], mm4
	add	ecx, 16
	dec	ebx
	jnz	short .block
.rest:
	mov	ebx, [esp + arg(2)]
	and	ebx, 3
	jz	.done
.colour:
	punpcklbw mm0, [edx]
	punpcklbw mm1, [eax]
	add	edx, 4
	add	eax, 4
	pmulhuw	mm0, mm1
	psrlw	mm0, 8
	packuswb mm0, mm0
	movd	[ecx], mm0
	add	ecx, 4
	dec	ebx
	jnz	short .colour
.done:
	emms
	restore	ebx
	ret	8

	align	16
; void rgb_stream_scale_const(d, a, scale, n): a * scale / 256, scale is a colour
fastproc rgb_stream_scale_const_mmx, 16
	stream_setup
	movd	mm7, eax
	punpcklbw mm7, mm7
	psrlw	mm7, 8
	shr	ebx, 2
	jz	.rest
.block:
	punpcklbw mm0, [edx]
	punpcklbw mm1, [edx + 4]
	punpcklbw mm2, [edx + 8]
	punpcklbw mm3, [edx + 12]
	psrlw	mm0, 8
	psrlw	mm1, 8
	psrlw	mm2, 8
	psrlw	mm3, 8
	add	edx, 16
	pmullw	mm0, mm7
	pmullw	mm1, mm7
	pmullw	mm2, mm7
	pmullw	mm3, mm7
	psrlw	mm0, 8
	psrlw	mm1, 8
	psrlw	mm2, 8
	psrlw	mm3, 8
	packuswb mm0, mm1
	packuswb mm2, mm3
	movq	[ecx], mm0
	movq	[ecx + 8], mm2
	add	ecx, 16
	dec	ebx
	jnz	short .block
.rest:
	mov	ebx, [esp + arg(2)]
	and	ebx, 3
	jz	.done
.colour:
	punpcklbw mm0, [edx]
	psrlw	mm0, 8
	add	edx, 4
	pmullw	mm0, mm7
	psrlw	mm0, 8
	packuswb mm0, mm0
	movd	[ecx], mm0
	add	ecx, 4
	dec	ebx
	jnz	short .colour
.done:
	emms
	restore	ebx
	ret	8

	align	16
fastproc rgb_stream_scale_const_mmxext, 16
	stream_setup
	movd	mm7, eax
	punpcklbw mm7, mm7
	shr	ebx, 2
	jz	.rest
.block:
	punpcklbw mm0, [edx]
	punpcklbw mm1, [edx + 4]
	punpcklbw mm2, [edx + 8]
	punpcklbw mm3, [edx + 12]
	pmulhuw	mm0, mm7
	pmulhuw	mm1, mm7
	pmulhuw	mm2, mm7
	pmulhuw	mm3, mm7
	add	edx, 16
	psrlw	mm0, 8
	psrlw	mm1, 8
	psrlw	mm2, 8
	psrlw	mm3, 8
	packuswb mm0, mm1
	packuswb mm2, mm3
	movq	[ecx], mm0
	movq	[ecx + 8], mm2
	add	ecx, 16
	dec	ebx
	jnz	short .block
.rest:
	mov	ebx, [esp + arg(2)]
	and	ebx, 3
	jz	.done
.colour:
	punpcklbw mm0, [edx]
	add	edx, 4
	pmulhuw	mm0, mm7
	psrlw	mm0, 8
	packuswb mm0, mm0
	movd	[ecx], mm0
	add	ecx, 4
	dec	ebx
	jnz	short .colour
.done:
	emms
	restore	ebx
	ret	8
