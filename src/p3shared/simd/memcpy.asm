; Versions of mm_memcpy: void *mm_memcpy(void *to, const void *from, unsigned int size), returns to.
;
; All have the same plan: align the target, copy blocks of 64 bytes, then up to 15 dwords, then up to 3 bytes. The single
; moves are a run of movsb or movsd that is entered in the middle by a computed jump.
%include "p3_simd.inc"

section .text

%define to	[esp + arg(1)]
%define from	[esp + arg(2)]
%define size	[esp + arg(3)]

%macro copy_setup 0
	save	esi, edi
	mov	ecx, size
	mov	esi, from
	mov	edi, to
%endmacro

; Moves to the next multiple of %1 of the target, then falls into .blocks.
%macro align_target 1
	mov	eax, %1
	sub	eax, edi
	and	eax, %1 - 1
	sub	size, eax
	neg	eax
	add	eax, .blocks
	jmp	eax
	align	4
	times %1 movsb
%endmacro

; Start of the MMX versions. Sizes from 32 to 64 KB are copied without aligning the target.
%macro copy_start_mmx 0
	copy_setup
	cld
	cmp	ecx, 64
	jb	.dwords
	cmp	ecx, 0x8000
	jbe	.align
	cmp	ecx, 0x10000
	jbe	.blocks
.align:
	align_target 8
.blocks:
	mov	ecx, size
	shr	ecx, 6
	jz	.rest
%endmacro

%macro copy_block_mmx 0
	movq	mm0, [esi]
	movq	mm1, [esi + 8]
	movq	[edi], mm0
	movq	[edi + 8], mm1
	movq	mm2, [esi + 16]
	movq	mm3, [esi + 24]
	movq	[edi + 16], mm2
	movq	[edi + 24], mm3
	movq	mm0, [esi + 32]
	movq	mm1, [esi + 40]
	movq	[edi + 32], mm0
	movq	[edi + 40], mm1
	movq	mm2, [esi + 48]
	movq	mm3, [esi + 56]
	movq	[edi + 48], mm2
	movq	[edi + 56], mm3
	add	esi, 64
	add	edi, 64
	dec	ecx
%endmacro

; ecx = size: jumps to the last (size / 4) % 16 of the movsd in front of .bytes.
%macro jump_to_dwords 0
	shr	ecx, 2
	and	ecx, 15
	neg	ecx
	add	ecx, .bytes
	jmp	ecx
	align	4
%endmacro

%macro copy_bytes 0
	mov	ecx, size
	and	ecx, 3
	jz	.done
	rep movsb
%endmacro

%macro copy_return 0
	mov	eax, to
	restore	esi, edi
	ret
%endmacro

; With prefetchnta. From 64 KB on the blocks go past the cache.
cdeclproc mm_memcpy_mmxext
	copy_start_mmx
	cmp	ecx, 0x10000 / 64
	jae	.stream
	align	4
.block:
	prefetchnta [esi + 0x238]
	copy_block_mmx
	jnz	short .block
.rest:
	mov	ecx, size
.dwords:
	jump_to_dwords

.stream:
	prefetchnta [esi + 0x238]
	movq	mm0, [esi]
	add	edi, 64
	movq	mm1, [esi + 8]
	add	esi, 64
	movq	mm2, [esi - 48]
	movntq	[edi - 64], mm0
	movq	mm0, [esi - 40]
	movntq	[edi - 56], mm1
	movq	mm1, [esi - 32]
	movntq	[edi - 48], mm2
	movq	mm2, [esi - 24]
	movntq	[edi - 40], mm0
	movq	mm0, [esi - 16]
	movntq	[edi - 32], mm1
	movq	mm1, [esi - 8]
	movntq	[edi - 24], mm2
	movntq	[edi - 16], mm0
	dec	ecx
	movntq	[edi - 8], mm1
	jnz	short .stream
	mov	ecx, size
	jump_to_dwords

	times 16 movsd
.bytes:
	copy_bytes
.done:
	emms
	copy_return

	align	16
; With the prefetch instruction of 3DNow!.
cdeclproc mm_memcpy_3dnow
	copy_start_mmx
	align	4
.block:
	prefetch [esi + 0x238]
	copy_block_mmx
	jnz	short .block
.rest:
	mov	ecx, size
.dwords:
	jump_to_dwords
	times 16 movsd
.bytes:
	copy_bytes
.done:
	femms
	copy_return

; Plain MMX. The original has no alignment here.
cdeclproc mm_memcpy_mmx
	copy_start_mmx
	align	4
.block:
	copy_block_mmx
	jnz	short .block
.rest:
	mov	ecx, size
.dwords:
	jump_to_dwords
	times 16 movsd
.bytes:
	copy_bytes
.done:
	emms
	copy_return

; One block of 64 bytes, written past the cache. %1 = movaps or movups for reading.
%macro copy_block_sse 1
	prefetchnta [esi + 0x140]
	%1	xmm0, [esi]
	%1	xmm1, [esi + 16]
	%1	xmm2, [esi + 32]
	%1	xmm3, [esi + 48]
	movntps	[edi], xmm0
	movntps	[edi + 16], xmm1
	movntps	[edi + 32], xmm2
	movntps	[edi + 48], xmm3
	add	esi, 64
	add	edi, 64
	dec	ecx
%endmacro

; SSE: the target is always aligned; one loop for aligned and one for unaligned sources.
cdeclproc mm_memcpy_sse
	copy_setup
	prefetchnta [esi]
	prefetchnta [esi + 0x40]
	prefetchnta [esi + 0x80]
	prefetchnta [esi + 0xc0]
	prefetchnta [esi + 0x100]
	cld
	cmp	ecx, 64
	jb	.dwords
	align_target 16
.blocks:
	mov	ecx, size
	shr	ecx, 6
	jz	.rest
	test	esi, 15
	jz	.aligned
	align	4
.unaligned:
	copy_block_sse movups
	jnz	short .unaligned
	sfence
	mov	ecx, size
	jump_to_dwords

.aligned:
	copy_block_sse movaps
	jnz	short .aligned
	sfence
.rest:
	mov	ecx, size
.dwords:
	jump_to_dwords
	times 16 movsd
.bytes:
	copy_bytes
.done:
	copy_return
