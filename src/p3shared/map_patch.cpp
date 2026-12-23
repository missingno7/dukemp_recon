// Copies of light map patches. The faster versions of these functions may be put into the pointers at start.
#define P3_API __declspec(dllexport)
#include "p3/p3_image.h"
#include "p3/p3_system.h"

// The routines that p3d_init_cpu_trampoline chooses. Exported names; their .bss block (0x4b924) belongs to this file.
extern "C" {
P3_API void (*map_add_map_scaled_patch)(unsigned char *, const unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void (*map_add_patch)(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void (*map_add_scaled_patch)(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char);
}

// (x, y): position in the map; the patch has w * h texels of 4 bytes.
void default_map_add_patch(unsigned char *map, const unsigned char *s, unsigned int map_w, unsigned int map_h,
	unsigned int w, unsigned int h, unsigned int x, unsigned int y)
{
	unsigned int skip = (map_w - w) << 2;
	unsigned char *d = map + (y * map_w + x) * 4;
	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++, d += 4, s += 4) {
			d[0] = rgb_add_table[d[0] + (s[0] << 8)];
			d[1] = rgb_add_table[d[1] + (s[1] << 8)];
			d[2] = rgb_add_table[d[2] + (s[2] << 8)];
		}
		d += skip;
	}
}

void default_map_add_scaled_patch(unsigned char *map, const unsigned char *s, unsigned int map_w, unsigned int map_h,
	unsigned int w, unsigned int h, unsigned int x, unsigned int y, unsigned char scale)
{
	unsigned int row = scale << 8;
	unsigned int skip = (map_w - w) << 2;
	unsigned char *d = map + (y * map_w + x) * 4;
	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++, d += 4, s += 4) {
			d[0] = rgb_add_table[rgb_mul_table[s[0] | row] + (d[0] << 8)];
			d[1] = rgb_add_table[rgb_mul_table[s[1] | row] + (d[1] << 8)];
			d[2] = rgb_add_table[rgb_mul_table[s[2] | row] + (d[2] << 8)];
		}
		d += skip;
	}
}

void default_map_add_map_scaled_patch(unsigned char *map, const unsigned char *s, const unsigned char *scale, unsigned int map_w,
	unsigned int map_h, unsigned int w, unsigned int h, unsigned int x, unsigned int y)
{
	unsigned int skip = (map_w - w) << 2;
	unsigned char *d = map + (y * map_w + x) * 4;
	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++, d += 4, s += 4, scale++) {
			d[0] = rgb_add_table[rgb_mul_table[s[0] | (*scale << 8)] | (d[0] << 8)];
			d[1] = rgb_add_table[rgb_mul_table[s[1] | (*scale << 8)] | (d[1] << 8)];
			d[2] = rgb_add_table[rgb_mul_table[s[2] | (*scale << 8)] | (d[2] << 8)];
		}
		d += skip;
	}
}

// Texels of size bytes, each repeated xs * ys times.
void map_mov_patch(unsigned char *map, const unsigned char *s, unsigned int map_w, unsigned int map_h, unsigned int w, unsigned int h,
	unsigned int x, unsigned int y, unsigned int size, unsigned int xs, unsigned int ys)
{
	unsigned char *d = map + (y * map_w + x) * size;
	const unsigned char *p = NULL;
	unsigned int skip, i, j, k;
	if (xs == 1 && ys == 1) {
		skip = (map_w - w) * size;
		for (j = 0; j < h; j++) {
			d = (unsigned char *)v_mempcpy(d, s, w * size);
			d += skip;
			s += w * size;
		}
	} else {
		skip = (map_w - w * xs) * size;
		for (j = 0; j < h; j++) {
			for (k = 0; k < ys; k++) {
				p = s;
				for (i = 0; i < w; i++) {
					d = (unsigned char *)v_mempat(d, p, xs * size, size);
					p += size;
				}
				d += skip;
			}
			s = p;
		}
	}
}

// The original forgets to shift scale and looks up the first table row only.
void map_mov_scaled_patch(unsigned char *map, const unsigned char *s, unsigned int map_w, unsigned int map_h,
	unsigned int w, unsigned int h, unsigned int x, unsigned int y, unsigned char scale)
{
	unsigned int skip = (map_w - w) << 2;
	unsigned char *d = map + (y * map_w + x) * 4;
	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++, d += 4, s += 4) {
			d[0] = rgb_mul_table[s[0] | scale];
			d[1] = rgb_mul_table[s[1] | scale];
			d[2] = rgb_mul_table[s[2] | scale];
		}
		d += skip;
	}
}

// Reads a patch of w * h texels at (x, y), each repeated xs * ys times.
void map_extract_patch(unsigned char *d, const unsigned char *map, unsigned int map_w, unsigned int map_h, unsigned int w, unsigned int h,
	unsigned int x, unsigned int y, unsigned int xs, unsigned int ys)
{
	unsigned int pitch = map_w << 2;
	const unsigned char *s = map + (map_w * y + x) * 4;
	const unsigned char *p;
	unsigned int i, j, k;
	if (xs == 1 && ys == 1) {
		for (j = 0; j < h; j++) {
			d = (unsigned char *)v_mempcpy(d, s, w << 2);
			s += pitch;
		}
	} else {
		for (j = 0; j < h; j++) {
			for (k = 0; k < ys; k++) {
				p = s;
				for (i = 0; i < w; i++) {
					d = (unsigned char *)v_mempat(d, p, xs << 2, 4);
					p += 4;
				}
			}
			s += pitch;
		}
	}
}

void default_map_sub_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
{
}

void map_sub_scaled_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char)
{
}
