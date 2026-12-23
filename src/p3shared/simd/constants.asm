; Constants shared by the assembler files. The original block lies behind the data of rgb_stream.asm. It is one section of a NASM
; object: its two gaps are filled with 0x90, which only NASM puts into data. Which file it belonged to is not known, and the last
; rows and several values are not used by any code. Names are ours.

	global	simd_constants, zero, half, one, one_and_half, two, three
	global	low_halves, high_halves, unit_low, sign_high, sign_low

section .data
	sectalign off			; PROVEN: the block begins at 0x4a6e4, so the NASM of the time left the section at 4 whatever align says

simd_constants:	dd 0, 0				; not used
	align	16
		dd 0, 0, 0, 0			; not used, also the next two rows
		dd 0, 0, 0, 0
		dd 0, 0, 0, 0
		dd 0x80000000			; not used
zero:		dd 0.0
half:		dd 0.5
one:		dd 1.0
one_and_half:	dd 1.5
two:		dd 2.0
three:		dd 3.0
		dd 12582912.0			; 1.5 * 2^23, not used
		dd 49152.0			; 1.5 * 2^15, not used
	align	16
low_halves:	dd -1, 0, -1, 0
high_halves:	dd 0, -1, 0, -1
unit_low:	dd 1.0, 0, 1.0, 0
sign_high:	dd 0, 0x80000000, 0, 0x80000000
sign_low:	dd 0x80000000, 0, 0x80000000, 0
; the rest is not used
		dd 0x00ff00ff, 0x00ff00ff, 0x00ff00ff, 0x00ff00ff
		dd 0xff00ff00, 0xff00ff00, 0xff00ff00, 0xff00ff00
		dd -1, 0, -1, 0
		dd 0, 0, 0, 0
	times 4	dd 0x80000000, 0, 0x80000000, 0
