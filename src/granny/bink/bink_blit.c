/* granny.dll 0x47370-0x48c90: the blitters. The functions for single pixels (one row, or two rows that share their colours), the tables of routines for the six
   output formats, and the entries that hand a picture and a table to draw_picture (0x47880). All names are ours.
   A pixel is made from its luma and two colour differences, each shared by 2 x 2 pixels: clamp[] is the row of the clamping table for the luma, the values that
   the differences add are read once for the pair of rows. */
#include <string.h>
#include "granny/bink/bink_blit.h"

/* The state of the running call, shared with the assembler routines (comments: bink_blit.h) */
unsigned char *blit_to_first, *blit_to_second;
unsigned char *blit_from_first, *blit_from_second;
unsigned char *blit_from_138, *blit_from_13c;
unsigned char *blit_extra_first, *blit_extra_second;
int blit_add_low, blit_add_middle, blit_add_high;                /* 0x7b14c, 0x7b148, 0x7b150: what the colour differences add to the luma, "low" from blit_from_138 */
int blit_pitch;
unsigned int blit_align, blit_alignment, blit_align_mask, blit_no_tuning, blit_table_set;
unsigned int *blit_state;
void (__stdcall *blit_run_even)(unsigned int count);
void (__stdcall *blit_run_odd)(unsigned int count);
void (*blit_row)(unsigned int from_x, unsigned int width);
unsigned int (*blit_part)(unsigned int count, unsigned int from_x);

#define LOAD_DIFFERENCES() { \
	unsigned char const *second = blit_from_13c, *first = blit_from_138; \
	blit_add_low = blit_lookup[0][*first]; \
	blit_add_middle = blit_lookup[2][*first] + blit_lookup[1][*second]; \
	blit_add_high = blit_lookup[3][*second]; }

#define NEXT_COLUMN(x) \
	if ((++x & 1) == 0) { \
		blit_from_138++; \
		blit_from_13c++; \
	}

/* one pixel; the colours by their place in it, from the lowest byte */
#define PUT_32(to, from, low, middle, high) { \
	int const *clamp = blit_luma_clamp[*from++]; \
	*(unsigned int *)to = (((clamp[high] << 8) | clamp[middle]) << 8) | clamp[low]; }

#define PUT_32_EXTRA(to, from, extra, low, middle, high) { \
	int const *clamp = blit_luma_clamp[*from++]; \
	*(unsigned int *)to = (((((*extra << 8) | clamp[high]) << 8) | clamp[middle]) << 8) | clamp[low]; \
	extra++; }

#define PUT_24(to, from, low, middle, high) { \
	int const *clamp = blit_luma_clamp[*from++]; \
	to[0] = (unsigned char)clamp[low]; \
	to[1] = (unsigned char)clamp[middle]; \
	to[2] = (unsigned char)clamp[high]; }

#define PUT_GREY_24(to, from) { \
	unsigned short grey = (unsigned short)blit_grey_24[*from++]; \
	*(unsigned short *)to = grey; \
	to[2] = (unsigned char)grey; }

/* the bodies of the functions for colours: a row, and a part of two rows */
#define CONVERT_ROW(put, pixel_bytes) { \
	unsigned int column = from_x; \
	unsigned int left = width; \
	while (left--) { \
		LOAD_DIFFERENCES() \
		put \
		blit_to_first += pixel_bytes; \
		NEXT_COLUMN(column) \
	} }

#define CONVERT_PART(put_first, put_second, pixel_bytes) { \
	unsigned int column = from_x; \
	unsigned int left = count; \
	do { \
		LOAD_DIFFERENCES() \
		put_first \
		put_second \
		blit_to_first += pixel_bytes; \
		blit_to_second += pixel_bytes; \
		NEXT_COLUMN(column) \
	} while (--left); \
	return column; }

void grey32_row(unsigned int from_x, unsigned int width)                         /* 0x47370 */
{
	unsigned int left = width;

	while (left--) {
		*(unsigned int *)blit_to_first = blit_grey_24[*blit_from_first];
		blit_from_first++;
		blit_to_first += 4;
	}
}

unsigned int grey32_part(unsigned int count, unsigned int from_x)                /* 0x473c0 */
{
	unsigned int left = count;

	do {
		*(unsigned int *)blit_to_first = blit_grey_24[*blit_from_first];
		blit_from_first++;
		*(unsigned int *)blit_to_second = blit_grey_24[*blit_from_second];
		blit_from_second++;
		blit_to_first += 4;
		blit_to_second += 4;
	} while (--left);
	return from_x + count;
}

void bgr32_row(unsigned int from_x, unsigned int width)                          /* 0x47450 */
CONVERT_ROW(PUT_32(blit_to_first, blit_from_first, blit_add_low, blit_add_middle, blit_add_high), 4)

unsigned int bgr32_part(unsigned int count, unsigned int from_x)                 /* 0x47520 */
CONVERT_PART(PUT_32(blit_to_first, blit_from_first, blit_add_low, blit_add_middle, blit_add_high),
	PUT_32(blit_to_second, blit_from_second, blit_add_low, blit_add_middle, blit_add_high), 4)

void rgb32_row(unsigned int from_x, unsigned int width)                          /* 0x47640 */
CONVERT_ROW(PUT_32(blit_to_first, blit_from_first, blit_add_high, blit_add_middle, blit_add_low), 4)

unsigned int rgb32_part(unsigned int count, unsigned int from_x)                 /* 0x47710 */
CONVERT_PART(PUT_32(blit_to_first, blit_from_first, blit_add_high, blit_add_middle, blit_add_low),
	PUT_32(blit_to_second, blit_from_second, blit_add_high, blit_add_middle, blit_add_low), 4)

struct blit_table blit_table_6fde8 = {
	4,
	{ { 2, bgr32_even }, { 2, bgr32_odd }, { 2, grey32_run }, { 2, bgr32_even_mmx }, { 2, bgr32_odd_mmx }, { 3, grey32_run_mmx } },
	{ 0 }, { 0 },
	{ { bgr32_row, bgr32_part }, { grey32_row, grey32_part } }
};

void __stdcall blit_47830(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6fde8);
}

struct blit_table blit_table_6fe50 = {
	4,
	{ { 2, rgb32_even }, { 2, rgb32_odd }, { 2, grey32_run }, { 2, rgb32_even_mmx }, { 2, rgb32_odd_mmx }, { 3, grey32_run_mmx } },
	{ 0 }, { 0 },
	{ { rgb32_row, rgb32_part }, { grey32_row, grey32_part } }
};

void set_blit_routines(unsigned int flags, int *pitch, unsigned int width, unsigned int height, struct blit_table *table, int *skip)
{
	unsigned int alignment;

	blit_no_tuning = 0;
	blit_pitch = *pitch;
	if (flags & 0x10000) {
		if (blit_table_set != 1) {
			memcpy(blit_lookup[3], blit_lookup_source[0], 0x400);
			memcpy(blit_lookup[1], blit_lookup_source[2], 0x400);
			memcpy(blit_lookup[2], blit_lookup_source[1], 0x400);
			memcpy(blit_lookup[0], blit_lookup_source[3], 0x400);
			memcpy(blit_lookup[7], blit_lookup_source[4], 0x400);
			memcpy(blit_lookup[5], blit_lookup_source[6], 0x400);
			memcpy(blit_lookup[6], blit_lookup_source[5], 0x400);
			blit_table_set = 1;
			memcpy(blit_lookup[4], blit_lookup_source[7], 0x400);
		}
	} else if (blit_table_set != 0) {
		blit_table_set = 0;
		memcpy(blit_lookup, blit_lookup_source, sizeof(blit_lookup));
	}
	if (blit_has_mmx && !(flags & 0x40000)) {
		*skip = *pitch - table->pixel_bytes * width;
		if (flags & 0x20000) {
			blit_state = &table->state[3];
			blit_row = table->ends[1].row;
			blit_part = table->ends[1].part;
			blit_run_even = table->routine[5].run;
			blit_run_odd = table->routine[5].run;
			alignment = table->routine[5].alignment;
		} else {
			blit_state = &table->state[1];
			blit_row = table->ends[0].row;
			blit_part = table->ends[0].part;
			blit_run_even = table->routine[3].run;
			blit_run_odd = table->routine[4].run;
			alignment = table->routine[3].alignment > table->routine[4].alignment ? table->routine[3].alignment : table->routine[4].alignment;
		}
	} else {
		*skip = *pitch - table->pixel_bytes * width;
		if (flags & 0x20000) {
			blit_state = &table->state[2];
			blit_row = table->ends[1].row;
			blit_part = table->ends[1].part;
			blit_run_even = table->routine[2].run;
			blit_run_odd = table->routine[2].run;
			alignment = table->routine[2].alignment;
		} else {
			blit_state = &table->state[0];
			blit_row = table->ends[0].row;
			blit_part = table->ends[0].part;
			blit_run_even = table->routine[0].run;
			blit_run_odd = table->routine[1].run;
			alignment = table->routine[0].alignment > table->routine[1].alignment ? table->routine[0].alignment : table->routine[1].alignment;
		}
	}
	blit_align = 1 << alignment;
	blit_alignment = alignment;
	blit_align_mask = blit_align - 1;
}

/* 0x47880: draws the planes of a picture into the output with the routines of a blit_table. Near: 6 bytes, the operands of from_y * from_pitch (the original loads from_y first). */
void draw_picture(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags, unsigned char *mask,
	struct blit_table *table)
{
	unsigned int from_pitch, half_pitch;
	int from_skip, half_skip;
	unsigned int row, last_row, head, odd, count;
	unsigned int rest;
	int line_pitch = pitch;

	if ((flags & 0x70000000) == 0x60000000) {
		from_y >>= 1;
		height >>= 1;
		full_height >>= 1;
		pitch *= 2;
		from_pitch = full_width * 2;
	} else {
		from_pitch = full_width;
	}
	if (table->pixel_bytes == 2) {
		if (((unsigned int)to & 3) == 2) {
			x++;
			to = (void *)((unsigned int)to & ~3);
		}
	} else if (table->pixel_bytes == 3) {
		if ((((unsigned int)to + 1) & 3) == 0) {
			x++;
			to = (unsigned char *)to - 3;
		} else if ((((unsigned int)to - 2) & 3) == 0) {
			x += 2;
			to = (unsigned char *)to - 6;
		} else if ((((unsigned int)to - 1) & 3) == 0) {
			x += 3;
			to = (unsigned char *)to - 9;
		}
	}
	blit_to_first = (unsigned char *)to + table->pixel_bytes * x + y * line_pitch;
	if ((flags & 0x70000000) == 0x20000000 || (flags & 0x70000000) == 0x50000000) {
		pitch *= 2;
	}
	set_blit_routines(flags, &pitch, width, height, table, (int *)&full_width);
	blit_to_second = blit_to_first + pitch;
	blit_from_first = from + (from_y * from_pitch + from_x);
	blit_from_second = blit_from_first + from_pitch;
	blit_extra_first = mask + (from_y * from_pitch + from_x);
	blit_extra_second = blit_extra_first + from_pitch;
	half_pitch = from_pitch >> 1;
	from_skip = from_pitch - width;
	half_skip = half_pitch - (width >> 1);
	if ((width & 1) && (from_x & 1)) {
		half_skip--;
	}
	if (flags & 0x10000) {
		blit_from_138 = from + from_pitch * full_height;
		blit_from_13c = blit_from_138 + (full_height >> 1) * half_pitch;
	} else {
		blit_from_13c = from + from_pitch * full_height;
		blit_from_138 = blit_from_13c + (full_height >> 1) * half_pitch;
	}
	blit_from_138 += (from_x >> 1) + (from_y >> 1) * half_pitch;
	blit_from_13c += (from_x >> 1) + (from_y >> 1) * half_pitch;
	row = from_y;
	last_row = from_y + height - 1;
	if ((from_y & 1) && (int)row <= (int)last_row) {
		blit_row(from_x, width);
		blit_from_first += from_skip;
		blit_from_second = blit_from_first + from_pitch;
		blit_extra_first += from_skip;
		blit_extra_second = blit_extra_first + from_pitch;
		blit_from_138 += half_skip;
		blit_from_13c += half_skip;
		blit_to_first += (int)full_width;
		blit_to_second = blit_to_first + pitch;
		row++;
	}
	head = (4 - (x & 3)) & 3;
	if (head > width) {
		head = width;
	}
	odd = from_x & 1;
	if (odd > width) {
		odd = width;
	}
	count = *blit_state;
	if (count & 1) {
		if (count <= 0x2000) {
			*blit_state = count + height * 4;
		} else {
			*blit_state = 0x80;
		}
	} else if (!count) {
		*blit_state = 0x80;
	}
	for (; (int)row < (int)last_row; row += 2) {
		unsigned int source_x, left, lead;

		left = width;
		source_x = from_x;
		lead = choose_lead(head, odd);
		if (lead) {
			source_x = blit_part(lead, source_x);
			left -= lead;
		}
		rest = left;
		left = (~blit_align_mask >> 2) & (left >> 2);
		rest -= left << 2;
		if (left) {
			if (source_x & 1) {
				blit_run_odd(left);
			} else {
				blit_run_even(left);
			}
		}
		if (rest) {
			source_x += left * 4;
			blit_part(rest, source_x);
		}
		measure_lead();
		blit_from_first = blit_from_second + from_skip;
		blit_from_second = blit_from_first + from_pitch;
		blit_extra_first = blit_extra_second + from_skip;
		blit_extra_second = blit_extra_first + from_pitch;
		blit_from_138 += half_skip;
		blit_from_13c += half_skip;
		blit_to_first = blit_to_second + (int)full_width;
		blit_to_second = blit_to_first + pitch;
	}
	if ((int)row <= (int)last_row) {
		blit_row(from_x, width);
	}
	if (blit_has_mmx && !(flags & 0x40000)) {
		end_mmx();
	}
}

void __stdcall blit_48000(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6fe50);
}

void greya32_row(unsigned int from_x, unsigned int width)                        /* 0x48050 */
{
	unsigned int left = width;

	while (left--) {
		*(unsigned int *)blit_to_first = blit_grey_24[*blit_from_first] | (*blit_extra_first << 24);
		blit_extra_first++;
		blit_from_first++;
		blit_to_first += 4;
	}
}

unsigned int greya32_part(unsigned int count, unsigned int from_x)               /* 0x480b0 */
{
	unsigned int left = count;

	do {
		*(unsigned int *)blit_to_first = blit_grey_24[*blit_from_first] | (*blit_extra_first << 24);
		blit_extra_first++;
		blit_from_first++;
		*(unsigned int *)blit_to_second = blit_grey_24[*blit_from_second] | (*blit_extra_second << 24);
		blit_extra_second++;
		blit_from_second++;
		blit_to_first += 4;
		blit_to_second += 4;
	} while (--left);
	return from_x + count;
}

void bgra32_row(unsigned int from_x, unsigned int width)                         /* 0x48170 */
CONVERT_ROW(PUT_32_EXTRA(blit_to_first, blit_from_first, blit_extra_first, blit_add_low, blit_add_middle, blit_add_high), 4)

unsigned int bgra32_part(unsigned int count, unsigned int from_x)                /* 0x48260 */
CONVERT_PART(PUT_32_EXTRA(blit_to_first, blit_from_first, blit_extra_first, blit_add_low, blit_add_middle, blit_add_high),
	PUT_32_EXTRA(blit_to_second, blit_from_second, blit_extra_second, blit_add_low, blit_add_middle, blit_add_high), 4)

void rgba32_row(unsigned int from_x, unsigned int width)                         /* 0x483c0 */
CONVERT_ROW(PUT_32_EXTRA(blit_to_first, blit_from_first, blit_extra_first, blit_add_high, blit_add_middle, blit_add_low), 4)

unsigned int rgba32_part(unsigned int count, unsigned int from_x)                /* 0x484b0 */
CONVERT_PART(PUT_32_EXTRA(blit_to_first, blit_from_first, blit_extra_first, blit_add_high, blit_add_middle, blit_add_low),
	PUT_32_EXTRA(blit_to_second, blit_from_second, blit_extra_second, blit_add_high, blit_add_middle, blit_add_low), 4)

struct blit_table blit_table_6feb8 = {
	4,
	{ { 2, bgra32_even }, { 2, bgra32_odd }, { 2, grey32_run }, { 2, bgra32_even_mmx }, { 2, bgra32_odd_mmx }, { 3, grey32_run_mmx } },
	{ 0 }, { 0 },
	{ { bgra32_row, bgra32_part }, { greya32_row, greya32_part } }
};

struct blit_table blit_table_6ff20 = {
	4,
	{ { 2, rgba32_even }, { 2, rgba32_odd }, { 2, grey32_run }, { 2, rgba32_even_mmx }, { 2, rgba32_odd_mmx }, { 3, grey32_run_mmx } },
	{ 0 }, { 0 },
	{ { rgba32_row, rgba32_part }, { greya32_row, greya32_part } }
};

void __stdcall blit_48610(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, mask, &blit_table_6feb8);
}

void __stdcall blit_48670(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, mask, &blit_table_6ff20);
}

void grey24_row(unsigned int from_x, unsigned int width)                         /* 0x486d0 */
{
	unsigned int left = width;

	while (left--) {
		PUT_GREY_24(blit_to_first, blit_from_first)
		blit_to_first += 3;
	}
}

unsigned int grey24_part(unsigned int count, unsigned int from_x)                /* 0x48720 */
{
	unsigned int left = count;

	do {
		PUT_GREY_24(blit_to_first, blit_from_first)
		PUT_GREY_24(blit_to_second, blit_from_second)
		blit_to_first += 3;
		blit_to_second += 3;
	} while (--left);
	return from_x + count;
}

void bgr24_row(unsigned int from_x, unsigned int width)                          /* 0x487b0 */
CONVERT_ROW(PUT_24(blit_to_first, blit_from_first, blit_add_low, blit_add_middle, blit_add_high), 3)

unsigned int bgr24_part(unsigned int count, unsigned int from_x)                 /* 0x48890 */
CONVERT_PART(PUT_24(blit_to_first, blit_from_first, blit_add_low, blit_add_middle, blit_add_high),
	PUT_24(blit_to_second, blit_from_second, blit_add_low, blit_add_middle, blit_add_high), 3)

void rgb24_row(unsigned int from_x, unsigned int width)                          /* 0x489d0 */
CONVERT_ROW(PUT_24(blit_to_first, blit_from_first, blit_add_high, blit_add_middle, blit_add_low), 3)

unsigned int rgb24_part(unsigned int count, unsigned int from_x)                 /* 0x48ab0 */
CONVERT_PART(PUT_24(blit_to_first, blit_from_first, blit_add_high, blit_add_middle, blit_add_low),
	PUT_24(blit_to_second, blit_from_second, blit_add_high, blit_add_middle, blit_add_low), 3)

struct blit_table blit_table_6ff88 = {
	3,
	{ { 2, bgr24_even }, { 2, bgr24_odd }, { 2, grey24_run }, { 2, bgr24_even_mmx }, { 2, bgr24_odd_mmx }, { 3, grey24_run_mmx } },
	{ 0 }, { 0 },
	{ { bgr24_row, bgr24_part }, { grey24_row, grey24_part } }
};

void __stdcall blit_48bf0(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6ff88);
}

void __stdcall blit_48c40(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6fff0);
}
