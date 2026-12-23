/* granny.dll: test_time_stamp and end_mmx, inline assembly of the original (rdtsc, emms). Drafts, complete: the layout of filter and handler of
   0x47300 differs (49 bytes); end_mmx is equal, but nothing proves its place yet. */
#include <windows.h>
#include "granny/bink/bink_blit.h"

void test_time_stamp(void)                                       /* 0x47300, with the filter 0x47344 and handler 0x4734a */
{
	blit_has_stamp = -1;
	__try {
		__asm rdtsc
		blit_has_stamp = 1;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		blit_has_stamp = -1;
	}
}

void end_mmx(void)                                               /* 0x47cb0 */
{
	__asm emms
}

/* All 167 bytes equal. Not in src: tools/asmlist.py takes the rdtsc of approved assembly in p3shared and prism3d for code of the compiler.
   Entry: {"file": "src/granny/bink/bink_blit_assembly.c", "function": "measure_lead", "blocks": [{"size": 2, "sites": ["granny:0x47f61"]}, {"size": 6, "sites": ["granny:0x47f68"]}], "level": "STRONG", "evidence": "rdtsc; mov ecx, address of a variable; mov edx, eax; sub eax, [ecx]; mov [ecx], eax. VC6 has no intrinsic for rdtsc; the copy in edx is never read, and the variable is read again from memory right behind."} */
void measure_lead(void)                                          /* 0x47f50 */
{
	unsigned int state = *blit_state;
	unsigned int count;

	if (state & 4) {
		__asm {
			rdtsc
			mov ecx, offset blit_stamp
			mov edx, eax
			sub eax, [ecx]
			mov [ecx], eax
		}
		if (state & 2) {
			count = (state >> 3) & 31;
			if (blit_stamp < state >> 8) {
				if (!count) {
					*blit_state = 3;
				} else {
					*blit_state = (count * 8 - 1) & 0xf8;
				}
			} else if (count == 31) {
				*blit_state = 1;
			} else {
				*blit_state = (count * 8 + 8) & 0xf8;
			}
		} else {
			*blit_state = (blit_stamp << 8) | (state & 0xfd) | 2;
		}
	}
}
