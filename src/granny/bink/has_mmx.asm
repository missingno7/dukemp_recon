; granny.dll 0x4ff30: whether the processor has MMX. A separate assembler file of the original: evidence in tools/masm.py.
; The names are ours; the text at the end is the original's.

	.586
	.model	flat, c
	.code

has_mmx	proc	uses ebx esi edi ds es
	pushfd
	pop	eax
	mov	ebx, eax
	xor	eax, 200000h			; bit 21 of the flags can be changed: there is cpuid
	push	eax
	popfd
	pushfd
	pop	eax
	push	ebx
	popfd
	cmp	eax, ebx
	je	none
	mov	eax, 1
	cpuid
	test	edx, 800000h			; bit 23: MMX
	je	none
	mov	eax, 1
	ret
none:
	mov	eax, 0
	ret
has_mmx	endp

	db	13, 10, 13, 10, "Bink", 13, 10
	db	"Copyright (C) 1998-1999 RAD Game Tools, Inc.", 13, 10, 13, 10

	end
