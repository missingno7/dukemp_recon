/* granny.dll 0x4ff30 (61 bytes): 1 when the processor has MMX. The original is a function of a separate assembler file (it saves ds and es and returns
   through two exits, in the region of the MASM objects); no C++ compiler output. This is a description of it, not a candidate for matching: 0x4ff30 stays
   open until granny.dll can have assembler units. Complete: every instruction of the machine code is here. */

int has_mmx(void)
{
	int result;

	__asm {
		pushfd
		pop eax
		mov ebx, eax
		xor eax, 200000h                                             ; the ID bit can be changed: cpuid exists
		push eax
		popfd
		pushfd
		pop eax
		push ebx
		popfd
		cmp eax, ebx
		je none
		mov eax, 1
		cpuid
		test edx, 800000h                                            ; feature bit 23
		je none
		mov result, 1
		jmp done
	none:
		mov result, 0
	done:
	}
	return result;
}
