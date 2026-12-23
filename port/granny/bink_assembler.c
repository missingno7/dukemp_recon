/* The assembler files and assembly blocks of the Bink decoder in portable C. src/granny/bink has everything that was C in the original; its declarations: bink_blit.h.

   0x4b1b0 to 0x4fe60 write groups of four pixels in two rows, unrolled. By the machine code a group gives what the C function for single pixels (.._part, src/granny/bink/bink_blit.c)
   gives for four of them, also in the pointers it leaves; so they are written with it. The versions with MMX are chosen only if has_mmx says yes. */
#include "granny/bink/bink_blit.h"

/* A processor without MMX and without the time stamp counter: the original has these ways too. The counter only chooses between two places to begin at; the picture is the same. */
int has_mmx(void) { return 0; }                                  /* 0x4ff30 */
void end_mmx(void) {}                                            /* 0x47cb0 */
void test_time_stamp(void) { blit_has_stamp = -1; }              /* 0x47300 */

unsigned int bgr32_part(unsigned int count, unsigned int from_x);
unsigned int rgb32_part(unsigned int count, unsigned int from_x);
unsigned int bgra32_part(unsigned int count, unsigned int from_x);
unsigned int rgba32_part(unsigned int count, unsigned int from_x);
unsigned int bgr24_part(unsigned int count, unsigned int from_x);
unsigned int grey32_part(unsigned int count, unsigned int from_x);

#define RUN(name, part, from_x) \
	void __stdcall name(unsigned int groups) { part(groups * 4, from_x); } \
	void __stdcall name##_mmx(unsigned int groups) { part(groups * 4, from_x); }

RUN(bgr32_even, bgr32_part, 0)                                   /* 0x4f840, 0x4f310 */
RUN(bgr32_odd, bgr32_part, 1)                                    /* 0x4fb60, 0x4f560 */
RUN(rgb32_even, rgb32_part, 0)                                   /* 0x4e9f0, 0x4e4c0 */
RUN(rgb32_odd, rgb32_part, 1)                                    /* 0x4ed10, 0x4e710 */
RUN(bgra32_even, bgra32_part, 0)                                 /* 0x4dc90, 0x4d6c0 */
RUN(bgra32_odd, bgra32_part, 1)                                  /* 0x4e050, 0x4d960 */
RUN(rgba32_even, rgba32_part, 0)                                 /* 0x4ce90, 0x4c8c0 */
RUN(rgba32_odd, rgba32_part, 1)                                  /* 0x4d250, 0x4cb60 */
RUN(bgr24_even, bgr24_part, 0)                                   /* 0x4c1b0, 0x4bb90 */
RUN(bgr24_odd, bgr24_part, 1)                                    /* 0x4c4f0, 0x4be50 */
RUN(rgb24_even, rgb24_part, 0)                                   /* 0x4b1b0, 0x4ab90 */
RUN(rgb24_odd, rgb24_part, 1)                                    /* 0x4b4f0, 0x4ae50 */
RUN(grey32_run, grey32_part, 0)                                  /* 0x4f230, 0x4f0e0: also for the formats with a further plane, as in the original */
RUN(grey24_run, grey24_part, 0)                                  /* 0x4ba69, 0x4b8c0 */
