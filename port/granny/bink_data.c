/* What the Bink decoder of src/granny/bink declares and src/ does not define yet: its global variables, the tables of numbers, the questions to the processor.
   Names and layouts: src/granny/bink/bink_blit.h. */
#include "granny/bink/bink_blit.h"

unsigned char *blit_to_first, *blit_to_second, *blit_from_first, *blit_from_second, *blit_from_138, *blit_from_13c, *blit_extra_first, *blit_extra_second;
int blit_pitch;
unsigned int blit_align, blit_alignment, blit_align_mask, blit_no_tuning, blit_stamp, blit_table_set;
unsigned int *blit_state;
void (__stdcall *blit_run_even)(unsigned int count);
void (__stdcall *blit_run_odd)(unsigned int count);
void (*blit_row)(unsigned int from_x, unsigned int width);
unsigned int (*blit_part)(unsigned int count, unsigned int from_x);
int blit_has_mmx, blit_has_stamp, blit_tables_built;
unsigned int blit_type;
unsigned int blit_lookup_source[8][256], blit_lookup[8][256];
unsigned int blit_alpha_high_a[256], blit_low_high[256], blit_low_mask_high[256], blit_alpha_pair_a[256], blit_low_pair[256], blit_low_mask_pair[256];
unsigned int blit_alpha_b[256], blit_middle[256], blit_middle_mask[256], blit_alpha_c[256], blit_high[256], blit_high_mask[256];
unsigned int blit_alpha_a[256], blit_low[256], blit_low_mask[256], blit_luma_scaled[256], blit_grey[256], blit_grey_24[256];
unsigned int blit_alpha_high_c[256], blit_high_high[256], blit_high_mask_high[256], blit_alpha_pair_c[256], blit_high_pair[256], blit_high_mask_pair[256];
unsigned int blit_luma_row[256], blit_grey_pair[256], blit_alpha_high_b[256], blit_middle_high[256], blit_middle_mask_high[256];
unsigned int blit_alpha_pair_b[256], blit_middle_pair[256], blit_middle_mask_pair[256];
int blit_luma[256], blit_clamp[768];
int *blit_luma_clamp[256];
unsigned int blit_factor[3][2], blit_shift[6][2];

/* A processor without MMX and without the time stamp counter: the original has these ways too. The counter only chooses between two places to begin at; the picture is the same. */
int has_mmx(void) { return 0; }                                  /* 0x4ff30 */
void end_mmx(void) {}                                            /* 0x47cb0 */
void test_time_stamp(void) { blit_has_stamp = -1; }              /* 0x47300 */

/* The tables of the two transforms, 0x60fc8 and 0x62fc8: weight * scale of the row * scale of the column * step of the quantizer, in 1/4096, calculated as float and rounded.
   This formula gives all 2 x 16 x 64 numbers of granny.dll exactly (PROVEN by comparison). Scales: 1, then sqrt(2) * cos(k * pi / 16). */
#define S0 1.0
#define S1 1.3870398453221475
#define S2 1.3065629648763766
#define S3 1.1758756024193588
#define S4 1.0
#define S5 0.7856949583871022
#define S6 0.5411961001461971
#define S7 0.2758993792829431
#define V(weight, row, column, step) (int)((float)((weight) * 4096 * (row) * (column) step) + 0.5)
#define ROW(r, q, a, b, c, d, e, f, g, h) V(a, r, S0, q), V(b, r, S1, q), V(c, r, S2, q), V(d, r, S3, q), V(e, r, S4, q), V(f, r, S5, q), V(g, r, S6, q), V(h, r, S7, q)
#define PICTURE(q) { \
	ROW(S0, q, 16, 16, 16, 19, 16, 19, 22, 22), ROW(S1, q, 22, 22, 26, 24, 26, 22, 22, 27), ROW(S2, q, 27, 27, 26, 26, 26, 29, 29, 29), ROW(S3, q, 27, 27, 27, 26, 34, 34, 34, 29), \
	ROW(S4, q, 29, 29, 27, 27, 37, 34, 34, 32), ROW(S5, q, 32, 29, 29, 38, 37, 35, 35, 34), ROW(S6, q, 35, 40, 40, 40, 38, 38, 48, 48), ROW(S7, q, 46, 46, 58, 56, 56, 69, 69, 83) }
#define MOTION(q) { \
	ROW(S0, q, 16, 17, 17, 18, 18, 18, 19, 19), ROW(S1, q, 19, 19, 20, 20, 20, 20, 20, 21), ROW(S2, q, 21, 21, 21, 21, 21, 22, 22, 22), ROW(S3, q, 22, 22, 22, 22, 23, 23, 23, 23), \
	ROW(S4, q, 23, 23, 23, 23, 24, 24, 24, 25), ROW(S5, q, 24, 24, 24, 25, 26, 26, 26, 26), ROW(S6, q, 25, 27, 27, 27, 27, 27, 28, 28), ROW(S7, q, 28, 28, 30, 30, 30, 31, 31, 33) }
#define STEPS(T) { T(* 1), T(* 4 / 3), T(* 5 / 3), T(* 2), T(* 8 / 3), T(* 7 / 2), T(* 4), T(* 5), T(* 6), T(* 8), T(* 12), T(* 17), T(* 22), T(* 28), T(* 34), T(* 44) }
int const idct_tables[16][64] = STEPS(PICTURE);
int const idct_add_tables[16][64] = STEPS(MOTION);

/* The routines of the six tables 0x6fde8 to 0x6fff0, read from the machine code: 24 functions of the units 0x47370 to 0x48bf0 (one pixel, and one pixel in each of two rows, in turn)
   and 14 of assembler files (0x4b1b0 to 0x4fe00, groups of four pixels in two rows, unrolled). All convert in the same way; they differ in the place of the colours in a pixel and
   in the further plane. A group of four gives what the function for single pixels gives for four of them, also in the pointers it leaves. The routines with MMX have no entry:
   has_mmx says no. 0x7b14c, 0x7b148 and 0x7b150 (the differences of the last pair) are read by nothing else. */
typedef unsigned char byte;

#define PIXEL_FIRST_LOW(to, low, middle, high, extra) *(unsigned int *)(to) = (high) << 16 | (middle) << 8 | (low); (to) += 4;
#define PIXEL_WITH_EXTRA(to, low, middle, high, extra) *(unsigned int *)(to) = (unsigned int)*(extra)++ << 24 | (high) << 16 | (middle) << 8 | (low); (to) += 4;
#define PIXEL_24(to, low, middle, high, extra) (to)[0] = (byte)(low); (to)[1] = (byte)(middle); (to)[2] = (byte)(high); (to) += 3;

#define CONVERT(put, to, luma, extra, low, high) { \
	int const *clamp = blit_luma_clamp[*(luma)++]; \
	int from_138 = clamp[(int)blit_lookup[0][*blit_from_138]], from_13c = clamp[(int)blit_lookup[3][*blit_from_13c]]; \
	int middle = clamp[(int)(blit_lookup[2][*blit_from_138] + blit_lookup[1][*blit_from_13c])]; \
	put(to, low, middle, high, extra) }
#define NEXT_PAIR if (!(++from_x & 1)) { blit_from_138++; blit_from_13c++; }

#define COLOR(name, put, low, high) \
	static void name##_row(unsigned int from_x, unsigned int width) \
	{ \
		for (; width; width--) { \
			CONVERT(put, blit_to_first, blit_from_first, blit_extra_first, low, high) \
			NEXT_PAIR \
		} \
	} \
	static unsigned int name##_part(unsigned int count, unsigned int from_x) \
	{ \
		do { \
			CONVERT(put, blit_to_first, blit_from_first, blit_extra_first, low, high) \
			CONVERT(put, blit_to_second, blit_from_second, blit_extra_second, low, high) \
			NEXT_PAIR \
		} while (--count); \
		return from_x; \
	} \
	static void __stdcall name##_even(unsigned int groups) { name##_part(groups * 4, 0); } \
	static void __stdcall name##_odd(unsigned int groups) { name##_part(groups * 4, 1); }

#define GREY_PIXEL(put, to, luma, extra) { unsigned int grey = blit_grey_24[*(luma)++]; put(to, grey & 255, grey >> 8 & 255, grey >> 16, extra) }
#define GREY(name, put, put_run) \
	static void name##_row(unsigned int from_x, unsigned int width) \
	{ \
		for (; width; width--) GREY_PIXEL(put, blit_to_first, blit_from_first, blit_extra_first) \
	} \
	static unsigned int name##_part(unsigned int count, unsigned int from_x) \
	{ \
		unsigned int i; \
		for (i = count; i; i--) { \
			GREY_PIXEL(put, blit_to_first, blit_from_first, blit_extra_first) \
			GREY_PIXEL(put, blit_to_second, blit_from_second, blit_extra_second) \
		} \
		return from_x + count; \
	} \
	static void __stdcall name##_run(unsigned int groups) \
	{ \
		for (groups *= 4; groups; groups--) { \
			GREY_PIXEL(put_run, blit_to_first, blit_from_first, blit_extra_first) \
			GREY_PIXEL(put_run, blit_to_second, blit_from_second, blit_extra_second) \
		} \
	}

COLOR(bgr32, PIXEL_FIRST_LOW, from_138, from_13c)                /* 0x47450, 0x47520, 0x4f840, 0x4fb60 */
COLOR(rgb32, PIXEL_FIRST_LOW, from_13c, from_138)                /* 0x47640, 0x47710, 0x4e9f0, 0x4ed10 */
COLOR(bgra32, PIXEL_WITH_EXTRA, from_138, from_13c)              /* 0x48170, 0x48260, 0x4dc90, 0x4e050 */
COLOR(rgba32, PIXEL_WITH_EXTRA, from_13c, from_138)              /* 0x483c0, 0x484b0, 0x4ce90, 0x4d250 */
COLOR(bgr24, PIXEL_24, from_138, from_13c)                       /* 0x487b0, 0x48890, 0x4c1b0, 0x4c4f0 */
COLOR(rgb24, PIXEL_24, from_13c, from_138)                       /* 0x489d0, 0x48ab0, 0x4b1b0, 0x4b4f0 */
GREY(grey32, PIXEL_FIRST_LOW, PIXEL_FIRST_LOW)                   /* 0x47370, 0x473c0, 0x4f230 */
GREY(greya32, PIXEL_WITH_EXTRA, PIXEL_FIRST_LOW)                 /* 0x48050, 0x480b0, 0x4f230: the groups of four have no use for the further plane in the original either */
GREY(grey24, PIXEL_24, PIXEL_24)                                 /* 0x486d0, 0x48720, 0x4ba69 */

#define TABLE(bytes, color, grey) { bytes, { { 2, color##_even }, { 2, color##_odd }, { 2, grey##_run }, { 2, 0 }, { 2, 0 }, { 3, 0 } }, { 0 }, { 0 }, { { color##_row, color##_part }, { grey##_row, grey##_part } }, 0 }
struct blit_table blit_table_6fde8 = TABLE(4, bgr32, grey32);
struct blit_table blit_table_6fe50 = TABLE(4, rgb32, grey32);
struct blit_table blit_table_6feb8 = TABLE(4, bgra32, greya32);
struct blit_table blit_table_6ff20 = TABLE(4, rgba32, greya32);
struct blit_table blit_table_6ff88 = TABLE(3, bgr24, grey24);
struct blit_table blit_table_6fff0 = TABLE(3, rgb24, grey24);
