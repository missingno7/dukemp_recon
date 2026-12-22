; MMX versions of the light map functions in map_patch.cpp. All add a patch of w * h texels at (x, y) to a map of map_w texels
; per row. Texels have four bytes; sums stop at 255.
%include "p3_simd.inc"

section .text

; Arguments behind a saved ebp. The map_scaled version has one more pointer, so its sizes are 4 bytes further on.
%define map		(8)
%define patch		(12)
%define scale_map	(16)
%define map_w(more)	(16 + (more))
%define w(more)		(24 + (more))
%define h(more)		(28 + (more))
%define x(more)		(32 + (more))
%define y(more)		(36 + (more))
%define scale		(40)

; void map_add_patch(map, patch, map_w, map_h, w, h, x, y): map += patch. Odd widths go texel by texel, even ones in pairs.
cdeclproc map_add_patch_mmx
	push	ebp
	mov	ebp, esp
	push	ebx
	push	edi
	mov	edx, [ebp + map_w(0)]
	mov	ecx, [ebp + y(0)]
	mov	eax, [ebp + map]
	mov	ebx, [ebp + x(0)]
	imul	ecx, edx
	mov	edi, [ebp + h(0)]
	sub	edx, [ebp + w(0)]
	add	ecx, ebx
	lea	edx, [edx * 4]			; bytes from the end of a row to the next one
	lea	ecx, [ecx * 4]
	add	eax, ecx			; first texel in the map
	mov	ebx, [ebp + patch]
	sub	ebx, eax			; ebx + eax: texel in the patch
	test	dword [ebp + w(0)], 1
	jz	.even_row

.odd_row:
	mov	ecx, [ebp + w(0)]
.texel:
	movd	mm0, [eax]
	paddusb	mm0, [ebx + eax]
	movd	[eax], mm0
	add	eax, 4
	dec	ecx
	jnz	short .texel
	add	eax, edx
	sub	ebx, edx
	dec	edi
	jnz	short .odd_row
	jmp	.done

.even_row:
	mov	ecx, [ebp + w(0)]
.pair:
	movq	mm0, [eax]
	paddusb	mm0, [ebx + eax]
	movq	[eax], mm0
	add	eax, 8
	sub	ecx, 2
	jnz	short .pair
	add	eax, edx
	sub	ebx, edx
	dec	edi
	jnz	short .even_row

.done:
	emms
	pop	edi
	pop	ebx
	pop	ebp
	ret

; void map_add_scaled_patch(map, patch, map_w, map_h, w, h, x, y, scale): map += patch * scale / 256
cdeclproc map_add_scaled_patch_mmx
	push	ebp
	mov	ebp, esp
	push	esi
	push	edi
	push	ebx
	pxor	mm0, mm0
	movd	mm1, [ebp + scale]
	punpcklbw mm1, mm1
	punpcklbw mm1, mm1
	punpcklbw mm1, mm0			; the scale in all four words
	pxor	mm3, mm3
	mov	eax, [ebp + map]
	mov	edx, [ebp + map_w(0)]
	mov	ebx, [ebp + x(0)]
	mov	ecx, [ebp + y(0)]
	imul	ecx, edx
	mov	esi, [ebp + w(0)]
	mov	edi, [ebp + h(0)]
	sub	edx, esi
	add	ecx, ebx
	lea	edx, [edx * 4]
	lea	ecx, [ecx * 4]
	add	eax, ecx
	mov	ebx, [ebp + patch]
	sub	ebx, eax
.row:
	mov	ecx, esi
.texel:
	movd	mm2, [ebx + eax]
	punpcklbw mm2, mm3
	pmullw	mm2, mm1
	psrlw	mm2, 8
	packuswb mm2, mm2
	paddusb	mm2, [eax]
	movd	[eax], mm2
	add	eax, 4
	dec	ecx
	jnz	short .texel
	add	eax, edx
	sub	ebx, edx
	dec	edi
	jnz	short .row
	emms
	pop	ebx
	pop	edi
	pop	esi
	pop	ebp
	ret

; Common start of the two versions below: eax = first texel in the map, ebx + eax = texel in the patch, ebp = scale map,
; esi = w, edi = h, [esp] = bytes from the end of a row to the next one.
%macro map_scaled_setup 0
	mov	eax, [ebp + map]
	mov	edx, [ebp + map_w(4)]
	mov	ebx, [ebp + x(4)]
	mov	ecx, [ebp + y(4)]
	imul	ecx, edx
	mov	esi, [ebp + w(4)]
	mov	edi, [ebp + h(4)]
	sub	edx, esi
	add	ecx, ebx
	lea	edx, [edx * 4]
	lea	ecx, [ecx * 4]
	mov	[esp], edx
	add	eax, ecx
	mov	ebx, [ebp + patch]
	mov	ebp, [ebp + scale_map]
	sub	ebx, eax
%endmacro

; void map_add_map_scaled_patch(map, patch, scale_map, map_w, map_h, w, h, x, y): map += patch * scale_map / 256, with one
; byte of scale_map for each texel. Texels with scale 0 are skipped.
cdeclproc map_add_map_scaled_patch_mmx
	push	ebp
	mov	ebp, esp
	push	esi
	push	edi
	push	ebx
	pxor	mm3, mm3
	sub	esp, 4
	map_scaled_setup
.row:
	mov	ecx, esi
.texel:
	movzx	edx, byte [ebp]
	and	edx, 0xff
	jz	.next
	movd	mm1, edx
	movd	mm2, [ebx + eax]
	punpcklbw mm1, mm1
	punpcklbw mm1, mm1
	punpcklbw mm1, mm3
	punpcklbw mm2, mm3
	pmullw	mm2, mm1
	psrlw	mm2, 8
	packuswb mm2, mm2
	paddusb	mm2, [eax]
	movd	[eax], mm2
.next:
	add	eax, 4
	inc	ebp
	dec	ecx
	jnz	short .texel
	add	eax, [esp]
	sub	ebx, [esp]
	dec	edi
	jnz	short .row
	emms
	add	esp, 4
	pop	ebx
	pop	edi
	pop	esi
	pop	ebp
	ret

; The same with pshufw and pmulhuw: the patch is taken as the high bytes of the words, so the product needs no shift.
cdeclproc map_add_map_scaled_patch_mmxext
	push	ebp
	mov	ebp, esp
	push	esi
	push	edi
	push	ebx
	sub	esp, 8
	map_scaled_setup
.row:
	mov	ecx, esi
.texel:
	movzx	edx, byte [ebp]
	test	edx, 0xff
	jz	.next
	pxor	mm2, mm2
	movd	mm3, edx
	pshufw	mm1, mm3, 0
	punpcklbw mm2, [ebx + eax]
	pmulhuw	mm2, mm1
	packuswb mm2, mm2
	paddusb	mm2, [eax]
	movd	[eax], mm2
.next:
	add	eax, 4
	inc	ebp
	dec	ecx
	jnz	short .texel
	add	eax, [esp]
	sub	ebx, [esp]
	dec	edi
	jnz	short .row
	emms
	add	esp, 8
	pop	ebx
	pop	edi
	pop	esi
	pop	ebp
	ret
