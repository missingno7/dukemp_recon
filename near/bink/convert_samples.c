#include <math.h>

/* granny.dll 0x434d0 in plain C, for builds without 32-bit assembly (the matched form with the assembler is in src/granny/bink/sound_decompress.c). The result is rounded to the nearest integer, ties to even
   (the rounding mode of the start of a program); written here without the assembler. */
static int round_to_nearest(double value)
{
	double whole;

	if (!(value >= -2147483648.5 && value < 2147483647.5)) {          /* what fistp stores for a value that does not fit, and for a NaN */
		return -2147483647 - 1;
	}
	whole = floor(value + 0.5);
	if (whole - value == 0.5 && ((int)whole & 1)) {
		whole -= 1.0;
	}
	return (int)whole;
}

static short clip_sample(int value)
{
	if (value > 0x7fff) {
		return 0x7fff;
	}
	if (value < -0x8000) {
		return -0x8000;
	}
	return (short)value;
}

void convert_samples(short *to, float *from, float scale, unsigned int count)
{
	unsigned int pairs;
	int first, second;

	pairs = count >> 1;
	do {
		first = round_to_nearest((double)from[0] * scale);
		second = round_to_nearest((double)from[1] * scale);
		from += 2;
		to[0] = clip_sample(first);
		to[1] = clip_sample(second);
		to += 2;
	} while (--pairs);
}
