/* granny.dll 0x47830-0x48c90: the entries of the blitters. Each one hands its picture and a table of routines to draw_picture (0x47880). All names are ours. */
#include <string.h>
#include "granny/bink/bink_blit.h"

void __stdcall blit_47830(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6fde8);
}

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

void __stdcall blit_48000(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags)
{
	draw_picture(to, x, y, pitch, from, from_x, from_y, width, height, full_width, full_height, flags, 0, &blit_table_6fe50);
}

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

