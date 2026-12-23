/* granny.dll 0x47f00-0x47ff6: measuring which of two places in the output is faster for the blitters, with the time stamp of the processor.
   Inline assembly of the original (config/assembly.json has the evidence). All names are ours. */
#include "granny/bink/bink_blit.h"

unsigned int blit_stamp;
int blit_has_stamp;

void end_mmx(void)                                               /* 0x47cb0 */
{
	__asm emms
}

unsigned int choose_lead(unsigned int head, unsigned int odd)    /* 0x47f00 */
{
	unsigned int state = *blit_state;

	if (!blit_no_tuning && head != odd) {
		if (blit_has_stamp != 1) {
			return head;
		}
		if (!(state & 1)) {
			*blit_state = state | 4;
			__asm {
				mov ecx, offset blit_stamp
				rdtsc
				mov [ecx], eax
			}
		}
	}
	return state & 2 ? odd : head;
}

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
