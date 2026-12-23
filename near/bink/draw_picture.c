/* granny.dll 0x47880 (1059 bytes): draws the planes of a picture into the output with the routines of a blit_table. NOT strict: 566 of 1056 bytes differ,
   register allocation and the stack slots of the locals. Complete: every statement read from the machine code of this DLL. */
#include <windows.h>
#include "granny/bink/bink_blit.h"

void draw_picture(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags, unsigned char *mask,
	struct blit_table *table)
{
	unsigned int from_pitch, half_pitch;
	int from_skip, half_skip;
	unsigned int row, last_row, head, odd, count, left, groups, rest, source_x, rows, offset;
	unsigned char *half_plane;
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
	blit_extra_first = from_y * from_pitch + from_x + mask;
	blit_from_first = from_y * from_pitch + from + from_x;
	blit_extra_second = blit_extra_first + from_pitch;
	blit_from_second = blit_from_first + from_pitch;
	half_pitch = from_pitch >> 1;
	from_skip = from_pitch - width;
	half_skip = half_pitch - (width >> 1);
	if ((width & 1) && (from_x & 1)) {
		half_skip--;
	}
	if (flags & 0x10000) {
		half_plane = from + from_pitch * full_height;
		blit_from_13c = half_plane + (full_height >> 1) * half_pitch;
	} else {
		blit_from_13c = from + from_pitch * full_height;
		half_plane = blit_from_13c + (full_height >> 1) * half_pitch;
	}
	offset = (from_y >> 1) * half_pitch + (from_x >> 1);
	blit_from_138 = half_plane + offset;
	blit_from_13c += offset;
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
	head = (0 - x) & 3;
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
	if ((int)row < (int)last_row) {
		rows = (last_row - row + 1) >> 1;
		row += rows * 2;
		do {
			source_x = from_x;
			count = choose_lead(head, odd);
			left = width;
			if (count) {
				source_x = blit_part(count, source_x);
				left -= count;
			}
			groups = (~blit_align_mask >> 2) & (left >> 2);
			rest = left - groups * 4;
			if (groups) {
				if (source_x & 1) {
					blit_run_odd(groups);
				} else {
					blit_run_even(groups);
				}
			}
			if (rest) {
				blit_part(rest, source_x + groups * 4);
			}
			measure_lead();
			blit_from_first = blit_from_second + from_skip;
			blit_from_second = blit_from_first + from_pitch;
			blit_extra_first = blit_extra_second + from_skip;
			blit_extra_second = blit_extra_first + from_pitch;
			blit_from_13c += half_skip;
			blit_from_138 += half_skip;
			blit_to_first = blit_to_second + (int)full_width;
			blit_to_second = blit_to_first + pitch;
		} while (--rows);
	}
	if ((int)row <= (int)last_row) {
		blit_row(from_x, width);
	}
	if (blit_has_mmx && !(flags & 0x40000)) {
		end_mmx();
	}
}
