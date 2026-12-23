/* granny.dll 0x47f00-0x47f4c: measuring which of two places in the output is faster for the blitters, with the time stamp of the processor.
   Inline assembly of the original (config/assembly.json has the evidence). measure_lead 0x47f50 is in
   near/bink/blit_assembly.c. All names are ours. */
#include "granny/bink/bink_blit.h"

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
