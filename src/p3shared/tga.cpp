// Targa reader and writer. The static functions and the members of the header are named by us.
#define P3_API __declspec(dllexport)
#include <string.h>
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "p3/if_vfs.h"

#define HIBYTE(w) ((unsigned char)(((unsigned short)(w) >> 8) & 0xff))

struct tga_header_t {
	unsigned char id_length;     // 0x0
	unsigned char map_type;      // 0x1
	unsigned char type;          // 0x2
	unsigned char map_first[2];  // 0x3
	unsigned char map_length[2]; // 0x5
	unsigned char map_bits;      // 0x7
	unsigned char x_origin[2];   // 0x8
	unsigned char y_origin[2];   // 0xa
	unsigned char width[2];      // 0xc
	unsigned char height[2];     // 0xe
	unsigned char bits;          // 0x10
	unsigned char descriptor;    // 0x11
};

#define TGA_WORD(b) (unsigned short)(((unsigned short)(b)[1] << 8) + (unsigned short)(b)[0])

hbmp_type tga_type(void *data)
{
	tga_header_t *h = (tga_header_t *)data;
	switch (h->bits) {
	case 8:
		return h->map_bits == 24 ? BGR : BGRA;
	case 24:
		return BGR;
	case 32:
		return BGRA;
	}
	return NOBITMAP;
}

static int decode_rle32(void *dest, const void *data, int count);
static int decode_raw32(void *dest, const void *data, int count);
static int decode_rle24(void *dest, const void *data, int count);
static int decode_raw24(void *dest, const void *data, int count);
static int decode_rle_map(void *dest, const void *data, int count, const void *colors, unsigned int size);
static int decode_raw_map(void *dest, const void *data, int count, const void *colors, unsigned int size);

int tga_decompress(void *dest, void *data)
{
	tga_header_t *h = (tga_header_t *)data;
	unsigned char *s = (unsigned char *)data + sizeof(tga_header_t) + h->id_length;
	unsigned char *d = (unsigned char *)dest;
	unsigned short width = TGA_WORD(h->width);
	unsigned short height = TGA_WORD(h->height);
	int count = width * height;
	unsigned int size;
	switch (h->type) {
	case 1:
		size = h->map_bits >> 3;
		decode_raw_map(d, s + TGA_WORD(h->map_length) * size, count, s, size);
		break;
	case 2:
		switch (h->bits) {
		case 32:
			decode_raw32(d, s, count);
			break;
		case 24:
			decode_raw24(d, s, count);
			break;
		}
		break;
	case 9:
		size = h->map_bits >> 3;
		decode_rle_map(d, s + TGA_WORD(h->map_length) * size, count, s, size);
		break;
	case 10:
		switch (h->bits) {
		case 32:
			decode_rle32(d, s, count);
			break;
		case 24:
			decode_rle24(d, s, count);
			break;
		}
		break;
	}
	return 0;
}

static int decode_rle32(void *dest, const void *data, int count)
{
	const unsigned char *s = (const unsigned char *)data;
	unsigned char *d = (unsigned char *)dest;
	int left = count;
	while (left > 0) {
		int c = *s++;
		int n = (c & 0x7f) + 1;
		left -= n;
		if (c & 0x80) {
			d = (unsigned char *)v_mempat(d, s, n * 4, 4);
			s += 4;
		} else {
			memcpy(d, s, n * 4);
			s += n * 4;
			d += n * 4;
		}
	}
	return 0;
}

static int decode_raw32(void *dest, const void *data, int count)
{
	memcpy(dest, data, count * 4);
	return 0;
}

static int decode_rle24(void *dest, const void *data, int count)
{
	const unsigned char *s = (const unsigned char *)data;
	unsigned char *d = (unsigned char *)dest;
	int left = count;
	while (left > 0) {
		int c = *s++;
		int n = (c & 0x7f) + 1;
		left -= n;
		if (c & 0x80) {
			d = (unsigned char *)v_mempat(d, s, n * 3, 3);
			s += 3;
		} else {
			memcpy(d, s, n * 3);
			s += n * 3;
			d += n * 3;
		}
	}
	return 0;
}

static int decode_raw24(void *dest, const void *data, int count)
{
	memcpy(dest, data, count * 3);
	return 0;
}

static int decode_rle_map(void *dest, const void *data, int count, const void *colors, unsigned int size)
{
	const unsigned char *s = (const unsigned char *)data;
	unsigned char *d = (unsigned char *)dest;
	const unsigned char *map = (const unsigned char *)colors;
	while (count > 0) {
		int c = *s++;
		int n = (c & 0x7f) + 1;
		count -= n;
		if (c & 0x80) {
			d = (unsigned char *)v_mempat(d, map + *s++ * size, n * size, size);
		} else {
			for (int i = n; i; i--) {
				memcpy(d, map + *s++ * size, size);
				d += size;
			}
		}
	}
	return 0;
}

static int decode_raw_map(void *dest, const void *data, int count, const void *colors, unsigned int size)
{
	const unsigned char *s = (const unsigned char *)data;
	unsigned char *d = (unsigned char *)dest;
	const unsigned char *map = (const unsigned char *)colors;
	for (int i = count; i; i--) {
		memcpy(d, map + *s++ * size, size);
		d += size;
	}
	return 0;
}

// An inline function, not a pair of assignments: only so width and height are read and stored in the original order. Name ours.
inline void put_word(unsigned char *p, int value)
{
	p[0] = value;
	p[1] = HIBYTE(value);
}

// Exchanges red and blue in the image of the caller.
inline void swap(unsigned char &a, unsigned char &b)
{
	unsigned char c = a;
	a = b;
	b = c;
}

int tga_compress(void *dest, void *image, int width, int height, hbmp_type type)
{
	tga_header_t *h = (tga_header_t *)dest;
	unsigned char *s = (unsigned char *)image;
	int x, y;

	memset(dest, 0, sizeof(tga_header_t));
	h->type = 2;
	put_word(h->width, width);
	put_word(h->height, height);
	unsigned char *d = (unsigned char *)dest + sizeof(tga_header_t);

	switch (type) {
	case RGB:
		h->bits = 24;
		for (y = 0; y < height; y++) {
			for (x = 0; x < width; x++) {
				int i = y * width + x;
				int di = i * 3;
				int si = i * 4;
				d[di] = s[si + 2];
				d[di + 1] = s[si + 1];
				d[di + 2] = s[si];
			}
		}
		break;
	case RGBA:
		h->bits = 32;
		for (y = 0; y < height; y++) {
			for (x = 0; x < width; x++) {
				int si = (y * width + x) * 4;
				int di = (y * width + x) * 4;
				d[di] = s[si + 2];
				d[di + 1] = s[si + 1];
				d[di + 2] = s[si];
				d[di + 3] = s[si + 3];
			}
		}
		break;
	default:
		return 0;
	}
	hbmp_flip(type, width, height, d);
	return 0;
}

unsigned int tga_x_size(void *data)
{
	tga_header_t *h = (tga_header_t *)data;
	return TGA_WORD(h->width);
}

unsigned int tga_y_size(void *data)
{
	tga_header_t *h = (tga_header_t *)data;
	return TGA_WORD(h->height);
}

int tga_write(void *file, void *image, int width, int height, hbmp_type type)
{
	tga_header_t h;
	memset(&h, 0, sizeof(h));
	h.type = 2;
	put_word(h.width, width);
	put_word(h.height, height);
	switch (type) {
	case RGB:
		h.bits = 24;
		break;
	case RGBA:
		h.bits = 32;
		break;
	default:
		return 0;
	}
	vfs_write(file, &h, sizeof(h));
	unsigned char *p = (unsigned char *)image;
	for (int i = 0; i < width * height; i++) {
		swap(p[2], p[0]);
		p += h.bits >> 3;
	}
	vfs_write(file, image, (h.bits >> 3) * width * height);
	return 0;
}
