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
