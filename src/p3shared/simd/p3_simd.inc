; Shared definitions of the assembler versions of the p3shared routines (NASM syntax).
;
; The original files are not known by name. The machine code of p3shared.dll shows six object files made by NASM and one block
; of constants; docs/toolchain.md has the evidence. File names, routine names and labels are ours. Each routine is called after the
; exported pointer that p3d_init_cpu_trampoline puts it into, plus the processor feature it is chosen for
; (names as in get_cpuflag_caps: fpu, cmov, mmx, mmxext, 3dnow, 3dnowext, sse).
;
; Assemble with: nasm -f win32 -O1. Forward jumps are then long, which is what the original has; backward jumps say short.

; Element of a matrix_t: row, column. A point is a row vector, so row 3 is the translation.
%define M(row, col)	(16 * (row) + 4 * (col))

; 1.0 as an integer, for moves from the general registers
%define ONE		0x3f800000

struc vec3
.x	resd 1
.y	resd 1
.z	resd 1
endstruc

; __fastcall routine: name, bytes of arguments. The first two arguments are in ecx and edx, the others on the stack.
%macro fastproc 2
	global	@%1@%2
@%1@%2:
%assign saved 0
%endmacro

; __cdecl routine
%macro cdeclproc 1
	global	_%1
_%1:
%assign saved 0
%endmacro

; Offset from esp of the n-th argument on the stack, counted from 1. "save" keeps track of the pushed registers.
%define arg(n)	(saved + 4 * (n))

%macro save 1-*
%rep %0
	push	%1
%assign saved saved + 4
%rotate 1
%endrep
%endmacro

; Takes the same list as "save".
%macro restore 1-*
%rep %0
%rotate -1
	pop	%1
%endrep
%endmacro
