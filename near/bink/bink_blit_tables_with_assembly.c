/* granny.dll 0x46c30: the lookup tables of the blitters. The first part is made once, the second on each change of the output format. All names are ours. */
#include <windows.h>
#include <string.h>
#include "granny/bink/bink_blit.h"

int blit_has_mmx, blit_tables_built;
unsigned int blit_type = (unsigned int)-1;
unsigned int blit_lookup_source[8][256], blit_lookup[8][256];
int blit_luma[256], blit_clamp[768];
int *blit_luma_clamp[256];
unsigned int blit_luma_scaled[256], blit_luma_row[256];
unsigned int blit_grey[256], blit_grey_pair[256], blit_grey_24[256];
unsigned int blit_clamp_low[768], blit_clamp_middle[768], blit_clamp_high[768];
unsigned int blit_clamp_low_pair[768], blit_clamp_middle_pair[768], blit_clamp_high_pair[768];
unsigned int blit_clamp_low_shifted[768], blit_clamp_middle_shifted[768], blit_clamp_high_shifted[768];
unsigned __int64 blit_shift[6];
/* The start values are those of the format 5-5-5. They stand between the constants of the MMX routines, so the original defined them in an assembler file. */
unsigned __int64 blit_factor[4] = { 0x0421042104210421, 0x4a854a854a854a85, 0x7f007f007f007f00, 0x8080808080808080 };

/* The table of the format 0x6fff0; its functions are in bink_blit.c. It stands here because the comparison of bink_blit.c cannot explain the 76 bytes behind it:
   0x70054 holds 64 numbers that nothing refers to, then 12 bytes of filler up to the assembler constants at 0x700a0. */
struct blit_table blit_table_6fff0 = {
	3,
	{ { 2, rgb24_even }, { 2, rgb24_odd }, { 2, grey24_run }, { 2, rgb24_even_mmx }, { 2, rgb24_odd_mmx }, { 3, grey24_run_mmx } },
	{ 0 }, { 0 },
	{ { rgb24_row, rgb24_part }, { grey24_row, grey24_part } }
};

/* a colour of 8 bits, its greatest value, and all three colours in a pixel of 16 bits */
#define COLOR_FIELD(value, bits, shift) (((value) >> (8 - (bits))) << (shift))
#define COLOR_MASK(bits, shift) (((1 << (bits)) - 1) << (shift))
#define COLOR_PIXEL(value) (COLOR_FIELD(value, high_bits, high_shift) | COLOR_FIELD(value, middle_bits, middle_shift) | COLOR_FIELD(value, low_bits, low_shift))
/* the same value for two pixels */
#define PAIR(value) ((value) + ((value) << 16))

/* A clamping table for one colour of a 16 bit format, index 256 + value: 256 times 0, the values, 256 times the greatest */
#define FILL_CLAMP(table, i, bits, shift) \
	table[i] = 0; \
	table[256 + i] = COLOR_FIELD(i, bits, shift); \
	table[512 + i] = COLOR_MASK(bits, shift);

#define FILL_CLAMP_PAIR(table, i, bits, shift) \
	table[i] = 0; \
	table[256 + i] = PAIR(COLOR_FIELD(i, bits, shift)); \
	table[512 + i] = PAIR(COLOR_MASK(bits, shift));

#define FILL_CLAMP_SHIFTED(table, from, i) \
	table[i] = from[i] << 16; \
	table[256 + i] = from[256 + i] << 16; \
	table[512 + i] = from[512 + i] << 16;

void __stdcall blit_46c30(unsigned int type)
{
	int i, value;
	unsigned int low_bits, middle_bits, high_bits, low_shift, middle_shift, high_shift;
	unsigned int pixel, grey;

	if (!blit_has_stamp) {
		test_time_stamp();
	}
	if (!blit_tables_built) {
		for (i = 0; i < 256; i++) {
			if (i <= 16) {
				value = 0;
			} else if (i >= 235) {
				value = 219;
			} else {
				value = i - 16;
			}
			blit_luma[i] = value * 38154 / 32768;
			blit_luma_scaled[i] = blit_luma[i] * 4;
			blit_lookup[1][i] = (i - 128) * -26639 / 32768;
			blit_lookup[2][i] = (i - 128) * -12837 / 32768;
			blit_lookup[3][i] = (i - 128) * 52299 / 32768;
			blit_lookup[0][i] = (i - 128) * 66101 / 32768;
			blit_lookup[5][i] = PAIR(blit_lookup[1][i] & 0xffff);
			blit_lookup[6][i] = PAIR(blit_lookup[2][i] & 0xffff);
			blit_lookup[7][i] = PAIR(blit_lookup[3][i] & 0xffff);
			blit_lookup[4][i] = PAIR(blit_lookup[0][i] & 0xffff);
		}
		for (i = 0; i < 256; i++) {
			blit_clamp[i] = 0;
			blit_clamp[256 + i] = i;
			blit_clamp[512 + i] = 255;
			blit_luma_clamp[i] = &blit_clamp[256 + blit_luma[i]];
		}
		memcpy(blit_lookup_source, blit_lookup, sizeof(blit_lookup_source));
		blit_tables_built = 1;
	}
	blit_has_mmx = has_mmx();
	if (blit_type == type || type == (unsigned int)-1) {
		return;
	}
	blit_type = type;
	switch (type) {
	case 10:                                                         /* 5-6-5 */
		low_bits = 5;
		low_shift = 0;
		middle_bits = 6;
		middle_shift = 5;
		high_bits = 5;
		high_shift = 11;
		blit_factor[1] = 0x2542254225422542;
		blit_factor[2] = 0x7fe07fe07fe07fe0;
		blit_factor[0] = 0x0841084108410841;
		break;
	case 8:                                                          /* 5-5-5 */
	case 9:
		low_bits = 5;
		low_shift = 0;
		middle_bits = 5;
		middle_shift = 5;
		high_bits = 5;
		high_shift = 10;
		blit_factor[1] = 0x2542254225422542;
		blit_factor[2] = 0x7fe07fe07fe07fe0;
		blit_factor[0] = 0x0421042104210421;
		break;
	case 7:                                                          /* 4-4-4 */
		low_bits = 4;
		low_shift = 0;
		middle_bits = 4;
		middle_shift = 4;
		high_bits = 4;
		high_shift = 8;
		blit_factor[1] = 0x12a112a112a112a1;
		blit_factor[2] = 0x7ff07ff07ff07ff0;
		blit_factor[0] = 0x0111011101110111;
		break;
	case 12:                                                         /* 4-6-6 */
		low_bits = 6;
		low_shift = 0;
		middle_bits = 6;
		middle_shift = 6;
		high_bits = 4;
		high_shift = 12;
		blit_factor[1] = 0x12a112a112a112a1;
		blit_factor[2] = 0x7ff07ff07ff07ff0;
		blit_factor[0] = 0x1104110411041104;
		break;
	case 11:                                                         /* 5-5-6 */
		low_bits = 6;
		low_shift = 0;
		middle_bits = 5;
		middle_shift = 6;
		high_bits = 5;
		high_shift = 11;
		blit_factor[1] = 0x2542254225422542;
		blit_factor[2] = 0x7fe07fe07fe07fe0;
		blit_factor[0] = 0x0842084208420842;
		break;
	default:
		low_bits = 0;
		low_shift = 0;
		middle_bits = 0;
		middle_shift = 0;
		high_bits = 0;
		high_shift = 0;
		break;
	}
	blit_shift[0] = low_shift;
	blit_shift[1] = middle_shift;
	blit_shift[2] = high_shift;
	blit_shift[3] = 8 - low_bits;
	blit_shift[4] = 8 - middle_bits;
	blit_shift[5] = 8 - high_bits;
	for (i = 0; i < 256; i++) {
		value = (i - 16) * 255;
		if (value <= 0) {
			blit_grey[i] = 0;
			blit_grey_pair[i] = 0;
			blit_grey_24[i] = 0;
		} else if (value >= 219 * 255) {
			blit_grey_24[i] = 0xffffff;
			pixel = COLOR_PIXEL(255);
			blit_grey[i] = pixel;
			blit_grey_pair[i] = pixel | (pixel << 16);
		} else {
			grey = value / 219;
			pixel = COLOR_PIXEL(grey);
			blit_grey[i] = pixel;
			blit_grey_pair[i] = pixel | (pixel << 16);
			blit_grey_24[i] = (((grey << 8) | grey) << 8) | grey;
		}
		FILL_CLAMP(blit_clamp_low, i, low_bits, low_shift)
		FILL_CLAMP(blit_clamp_middle, i, middle_bits, middle_shift)
		FILL_CLAMP(blit_clamp_high, i, high_bits, high_shift)
		blit_luma_row[i] = (i & ~15) << 8;
		FILL_CLAMP_PAIR(blit_clamp_low_pair, i, low_bits, low_shift)
		FILL_CLAMP_PAIR(blit_clamp_middle_pair, i, middle_bits, middle_shift)
		FILL_CLAMP_PAIR(blit_clamp_high_pair, i, high_bits, high_shift)
		FILL_CLAMP_SHIFTED(blit_clamp_low_shifted, blit_clamp_low, i)
		FILL_CLAMP_SHIFTED(blit_clamp_middle_shifted, blit_clamp_middle, i)
		FILL_CLAMP_SHIFTED(blit_clamp_high_shifted, blit_clamp_high, i)
	}
}

/* 0x47300, with the filter 0x47344 and the handler 0x4734a: whether the processor has a time stamp counter; without one rdtsc faults */
void test_time_stamp(void)
{
	blit_has_stamp = -1;
	__try {
		__asm rdtsc
		blit_has_stamp = 1;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		blit_has_stamp = -1;
	}
}
