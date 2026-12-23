/* granny.dll 0x46c30 (1736 bytes): fills the lookup tables of the blitters once and those of an output format on each change. NOT strict (1744 bytes;
   the compiler turns the stores of constants of the second loop into rep stos, the original keeps them in the loop). Complete: every statement read from
   the machine code of this DLL. */
#include <windows.h>
#include <string.h>
#include "granny/bink/bink_blit.h"

void __stdcall blit_46c30(unsigned int type)
{
	int i, value, v;
	unsigned int low_bits, middle_bits, high_bits, middle_shift, high_shift, low_drop, middle_drop, high_drop;
	unsigned int low_mask, middle_mask, high_mask, low_mask_pair, middle_mask_pair, high_mask_pair, entry;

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
			blit_lookup[5][i] = (blit_lookup[1][i] & 0xffff) + ((blit_lookup[1][i] & 0xffff) << 16);
			blit_lookup[6][i] = (blit_lookup[2][i] & 0xffff) + ((blit_lookup[2][i] & 0xffff) << 16);
			blit_lookup[7][i] = (blit_lookup[3][i] & 0xffff) + ((blit_lookup[3][i] & 0xffff) << 16);
			blit_lookup[4][i] = (blit_lookup[0][i] & 0xffff) + ((blit_lookup[0][i] & 0xffff) << 16);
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
	case 7:
		blit_factor[1][0] = 0x12a112a1;
		blit_factor[1][1] = 0x12a112a1;
		blit_factor[2][0] = 0x7ff07ff0;
		blit_factor[2][1] = 0x7ff07ff0;
		low_bits = 4;
		middle_bits = 4;
		high_bits = 4;
		middle_shift = 4;
		high_shift = 8;
		blit_factor[0][0] = 0x01110111;
		blit_factor[0][1] = 0x01110111;
		break;
	case 8:
	case 9:
		blit_factor[1][0] = 0x25422542;
		blit_factor[1][1] = 0x25422542;
		blit_factor[2][0] = 0x7fe07fe0;
		blit_factor[2][1] = 0x7fe07fe0;
		low_bits = 5;
		middle_bits = 5;
		high_bits = 5;
		middle_shift = 5;
		high_shift = 10;
		blit_factor[0][0] = 0x04210421;
		blit_factor[0][1] = 0x04210421;
		break;
	case 10:
		blit_factor[1][0] = 0x25422542;
		blit_factor[1][1] = 0x25422542;
		blit_factor[2][0] = 0x7fe07fe0;
		blit_factor[2][1] = 0x7fe07fe0;
		low_bits = 5;
		middle_bits = 6;
		high_bits = 5;
		middle_shift = 5;
		high_shift = 11;
		blit_factor[0][0] = 0x08410841;
		blit_factor[0][1] = 0x08410841;
		break;
	case 11:
		blit_factor[1][0] = 0x25422542;
		blit_factor[1][1] = 0x25422542;
		blit_factor[2][0] = 0x7fe07fe0;
		blit_factor[2][1] = 0x7fe07fe0;
		low_bits = 6;
		middle_bits = 5;
		high_bits = 5;
		middle_shift = 6;
		high_shift = 11;
		blit_factor[0][0] = 0x08420842;
		blit_factor[0][1] = 0x08420842;
		break;
	case 12:
		blit_factor[1][0] = 0x12a112a1;
		blit_factor[1][1] = 0x12a112a1;
		blit_factor[2][0] = 0x7ff07ff0;
		blit_factor[2][1] = 0x7ff07ff0;
		low_bits = 6;
		middle_bits = 6;
		high_bits = 4;
		middle_shift = 6;
		high_shift = 12;
		blit_factor[0][0] = 0x11041104;
		blit_factor[0][1] = 0x11041104;
		break;
	default:
		low_bits = 0;
		middle_bits = 0;
		high_bits = 0;
		middle_shift = 0;
		high_shift = 0;
		break;
	}
	low_drop = 8 - low_bits;
	middle_drop = 8 - middle_bits;
	high_drop = 8 - high_bits;
	blit_shift[2][0] = high_shift;
	blit_shift[3][0] = low_drop;
	blit_shift[5][0] = high_drop;
	blit_shift[1][0] = middle_shift;
	blit_shift[0][0] = 0;
	blit_shift[0][1] = 0;
	blit_shift[1][1] = 0;
	blit_shift[2][1] = 0;
	blit_shift[3][1] = 0;
	blit_shift[4][0] = middle_drop;
	blit_shift[4][1] = 0;
	blit_shift[5][1] = 0;
	low_mask = (1 << low_bits) - 1;
	low_mask_pair = low_mask + (low_mask << 16);
	middle_mask = ((1 << middle_bits) - 1) << middle_shift;
	high_mask = ((1 << high_bits) - 1) << high_shift;
	middle_mask_pair = middle_mask + (middle_mask << 16);
	high_mask_pair = high_mask + (high_mask << 16);
	for (i = 0; i < 256; i++) {
		v = (i - 16) * 255;
		if (v <= 0) {
			blit_grey[i] = 0;
			blit_grey_pair[i] = 0;
			blit_grey_24[i] = 0;
		} else if (v >= 219 * 255) {
			blit_grey_24[i] = 0xffffff;
			entry = ((255 >> high_drop) << high_shift) | ((255 >> middle_drop) << middle_shift) | (255 >> low_drop);
			blit_grey[i] = entry;
			blit_grey_pair[i] = entry + (entry << 16);
		} else {
			value = v / 219;
			entry = ((value >> high_drop) << high_shift) | ((value >> middle_drop) << middle_shift) | (value >> low_drop);
			blit_grey[i] = entry;
			blit_grey_pair[i] = entry + (entry << 16);
			blit_grey_24[i] = (((value << 8) | value) << 8) | value;
		}
		blit_alpha_a[i] = 0;
		blit_alpha_b[i] = 0;
		blit_low[i] = i >> low_drop;
		blit_low_mask[i] = low_mask;
		blit_alpha_c[i] = 0;
		blit_alpha_pair_a[i] = 0;
		blit_middle[i] = (i >> middle_drop) << middle_shift;
		blit_middle_mask[i] = middle_mask;
		blit_luma_row[i] = (i & ~15) << 8;
		blit_low_pair[i] = blit_low[i] + (blit_low[i] << 16);
		blit_low_mask_pair[i] = low_mask_pair;
		blit_alpha_pair_b[i] = 0;
		blit_alpha_pair_c[i] = 0;
		blit_high[i] = (i >> high_drop) << high_shift;
		blit_high_pair[i] = blit_high[i] + (blit_high[i] << 16);
		blit_high_mask_pair[i] = high_mask_pair;
		blit_middle_pair[i] = blit_middle[i] + (blit_middle[i] << 16);
		blit_middle_mask_pair[i] = middle_mask_pair;
		blit_alpha_high_a[i] = blit_alpha_a[i] << 16;
		blit_low_high[i] = blit_low[i] << 16;
		blit_low_mask_high[i] = low_mask << 16;
		blit_alpha_high_b[i] = blit_alpha_b[i] << 16;
		blit_high_mask[i] = high_mask;
		blit_middle_high[i] = blit_middle[i] << 16;
		blit_middle_mask_high[i] = middle_mask << 16;
		blit_alpha_high_c[i] = blit_alpha_c[i] << 16;
		blit_high_high[i] = blit_high[i] << 16;
		blit_high_mask_high[i] = high_mask << 16;
	}
}
