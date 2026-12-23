/* Inline assembly of the original (config/assembly.json has the evidence). Names ours. */
#ifndef BINK_ASSEMBLY_H
#define BINK_ASSEMBLY_H

#include "granny/lock_counter.h"

static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
{
	__asm {
		mov eax, value
		mov ecx, multiplier
		mul ecx
		mov ecx, divisor
		div ecx
	}
}

static __inline void wait_for_lock(long *counter)
{
	if (*counter != 1) {
		do {
			Sleep(1);
		} while (*counter != 1);
	}
}

#endif
