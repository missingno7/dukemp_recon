// PNG reader and writer for images of 8 bits per channel. The static functions, structures and members are named by us.
// No library code: only inflate (inflate.cpp) comes from zlib.
#define P3_API __declspec(dllexport)
#include <string.h>
#include <stdlib.h>
#include "p3/p3_image.h"
#include "p3/p3_checksum.h"
#include "p3/p3_zlib.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"

#define PNG_COLOR_RGB 2
#define PNG_COLOR_PALETTE 3
#define PNG_COLOR_RGBA 6

#define Z_BUF_ERROR (-11)

static unsigned char png_signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };

struct png_ihdr_t {
	unsigned long width;        // 0x0
	unsigned long height;       // 0x4
	unsigned char bit_depth;    // 0x8
	unsigned char color_type;   // 0x9
	unsigned char compression;  // 0xa
	unsigned char filter;       // 0xb
	unsigned char interlace;    // 0xc
};

static inline unsigned int get_long(const unsigned char *p)
{
	return (((((p[0] << 8) + p[1]) << 8) + p[2]) << 8) + p[3];
}

static inline unsigned long big_long(unsigned long x)
{
	return (((x & 0xff0000) | (x >> 16)) >> 8) | (((x << 16) | (x & 0xff00)) << 8);
}

static int unfilter(unsigned char *dest, const unsigned char *src, unsigned int width, unsigned int height, unsigned int bytes);

// Reads the header. The code shows that the length of the first chunk is tested twice and then read again; the test for a negative length
// is ours: the compiler drops the second test, and only the register of the first one tells that it was there.
int png_init_conv_struct(png_conv_struct_t *cs, void *data, unsigned int size)
{
	const void *start = data;
	if (size < 8 + 8 + 13)
		return -1;
	if (memcmp(data, png_signature, 8))
		return -1;
	data = (unsigned char *)data + 8;
	int length = get_long((unsigned char *)data);
	if (length != 13 || length < 0)
		return -1;
	length = get_long((unsigned char *)data);
	size -= length + 12;
	data = (unsigned char *)data + 4;
	if (memcmp(data, "IHDR", 4))
		return -1;
	data = (unsigned char *)data + 4;
	const unsigned char *header = (const unsigned char *)data;
	data = (unsigned char *)data + 13 + 4;
	cs->width = get_long(header);
	cs->height = get_long(header + 4);
	cs->bit_depth = header[8];
	cs->color_type = header[9];
	if (cs->bit_depth != 8 && cs->color_type != PNG_COLOR_PALETTE) {
		error("<png> supports only bit_depth 8");
		return -1;
	}
	if (cs->color_type != PNG_COLOR_RGB && cs->color_type != PNG_COLOR_RGBA && cs->color_type != PNG_COLOR_PALETTE) {
		error("<png> supports only RGB (2), Paletted (3) and RGBA (6)");
		return -1;
	}
	if (cs->color_type == PNG_COLOR_RGB) {
		if (cs->bit_depth != 8)
			return -1;
		cs->in_bytes = 3;
		cs->out_bytes = 3;
		cs->type = RGB;
	} else if (cs->color_type == PNG_COLOR_RGBA) {
		if (cs->bit_depth != 8)
			return -1;
		cs->out_bytes = 4;
		cs->in_bytes = 4;
		cs->type = RGBA;
	} else if (cs->color_type == PNG_COLOR_PALETTE) {
		bool transparent = false;
		unsigned int left = size;
		const unsigned char *chunk = (const unsigned char *)data;
		while (left >= 4) {
			unsigned int length = get_long(chunk);
			left -= length + 12;
			if (!memcmp(chunk + 4, "tRNS", 4)) {
				transparent = true;
				break;
			}
			if (!memcmp(chunk + 4, "IEND", 4))
				break;
			chunk += length + 12;
		}
		if (transparent) {
			cs->out_bytes = 4;
			cs->in_bytes = 1;
			cs->type = RGBA;
		} else {
			cs->in_bytes = 1;
			cs->out_bytes = 3;
			cs->type = RGB;
		}
	} else {
		return -1;
	}
	cs->row_size = cs->width * cs->out_bytes;
	cs->image_size = cs->height * cs->row_size;
	cs->temp_size = (cs->width * cs->in_bytes + 1) * cs->height;
	if (header[10] != 0)
		return -1;
	if (header[11] != 0)
		return -1;
	if (header[12] != 0)
		return -1;
	cs->header_size = (unsigned char *)data - (unsigned char *)start;
	return 0;
}

int png_decompress(png_conv_struct_t *cs, void *dest, void *temp, void *data, long size)
{
	z_inflate_state_t z;
	unsigned long check;
	const unsigned char *palette = NULL;
	const char *trans = NULL;
	int trans_count = -1;
	int palette_count = -1;
	z_inflate_zlib_init(&z);
	data = (unsigned char *)data + cs->header_size;
	z.next_out = (unsigned char *)temp;
	z.window = (unsigned char *)temp;
	size -= cs->header_size;
	z.avail_out = cs->temp_size;
	while (size >= 4) {
		unsigned int length = get_long((unsigned char *)data);
		if (size < length + 12)
			goto failed;
		size -= length + 12;
		if (!memcmp((unsigned char *)data + 4, "IEND", 4)) {
			if (length || size)
				goto failed;
			break;
		}
		if (!memcmp((unsigned char *)data + 4, "IDAT", 4)) {
			z.next_in = (unsigned char *)data + 8;
			z.avail_in = length;
			int result = z_inflate(&z, &check);
			if (result != 0 && result != Z_BUF_ERROR)
				goto failed;
		} else if (!memcmp((unsigned char *)data + 4, "tRNS", 4)) {
			trans = (const char *)data + 8;
			trans_count = length;
		} else if (!memcmp((unsigned char *)data + 4, "PLTE", 4)) {
			palette = (const unsigned char *)data + 8;
			if (length % 3) {
				error("<png> palette size not multiple of 3");
				goto failed;
			}
			palette_count = length / 3;
		}
		data = (unsigned char *)data + length + 12;
	}
	if (size)
		goto failed;
	if (z.avail_out)
		goto failed;
	if (cs->color_type != PNG_COLOR_PALETTE) {
		if (unfilter((unsigned char *)dest, (unsigned char *)temp, cs->width, cs->height, cs->out_bytes) < 0)
			goto failed;
	} else {
		if (palette_count < 0) {
			error("<png> palette not present for type 3");
			goto failed;
		}
		if (unfilter((unsigned char *)temp, (unsigned char *)temp, cs->width, cs->height, cs->in_bytes) < 0)
			goto failed;
		unsigned char *d = (unsigned char *)dest;
		unsigned char *s = (unsigned char *)temp;
		unsigned char *end = s + cs->width * cs->in_bytes * cs->height;
		for (; s < end; s++) {
			if (*s >= palette_count) {
				error("<png> pixel out of palette");
				goto failed;
			}
			const unsigned char *color = palette + *s * 3;
			*(short *)d = *(const short *)color;
			d[2] = color[2];
			d += 3;
			if (trans) {
				*d = *s < trans_count ? trans[*s] : 255;
				d += 1;
			}
		}
	}
	z_inflate_destroy(&z);
	return 0;
failed:
	z_inflate_destroy(&z);
	return -1;
}

static unsigned char paeth(unsigned char a, unsigned char b, unsigned char c);

// Takes back the filters of the rows. dest and src may be the same memory.
static int unfilter(unsigned char *dest, const unsigned char *src, unsigned int width, unsigned int height, unsigned int bytes)
{
	unsigned int row = width * bytes;
	for (unsigned int y = 0; y < height; y++) {
		switch (*src) {
		case 0:
			src++;
			memmove(dest, src, row);
			dest += row;
			src += row;
			break;
		case 1: {
			src++;
			for (unsigned int i = 0; i < bytes; i++)
				*dest++ = *src++;
			for (; i < row; i++) {
				*dest = *(dest - bytes) + *src;
				dest++;
				src++;
			}
			break;
		}
		case 2:
			src++;
			if (y == 0) {
				memmove(dest, src, row);
				src += row;
				dest += row;
			} else {
				for (unsigned int i = 0; i < row; i++) {
					*dest = *(dest - row) + *src;
					dest++;
					src++;
				}
			}
			break;
		case 3:
			src++;
			if (y == 0) {
				for (unsigned int i = 0; i < bytes; i++)
					*dest++ = *src++;
				for (; i < row; i++) {
					*dest = *(dest - bytes) / 2 + *src;
					dest++;
					src++;
				}
			} else {
				for (unsigned int i = 0; i < bytes; i++) {
					*dest = *(dest - row) / 2 + *src;
					dest++;
					src++;
				}
				for (; i < row; i++) {
					*dest = (*(dest - bytes) + *(dest - row)) / 2 + *src;
					dest++;
					src++;
				}
			}
			break;
		case 4:
			src++;
			if (y == 0) {
				for (unsigned int i = 0; i < bytes; i++)
					*dest++ = *src++;
				for (; i < row; i++) {
					*dest = paeth(*(dest - bytes), 0, *(dest - bytes)) + *src;
					dest++;
					src++;
				}
			} else {
				for (unsigned int i = 0; i < bytes; i++) {
					*dest = paeth(0, *(dest - row), 0) + *src;
					dest++;
					src++;
				}
				for (; i < row; i++) {
					*dest = paeth(*(dest - bytes), *(dest - row), *(dest - row - bytes)) + *src;
					dest++;
					src++;
				}
			}
			break;
		default:
			error("unknown/unsupported filter used on scanline");
			return -1;
		}
	}
	return 0;
}

// The one of left, above and upper left that is nearest to a + b - c.
static unsigned char paeth(unsigned char a, unsigned char b, unsigned char c)
{
	int p = a + b - c;
	int pa = abs(p - a);
	int pb = abs(p - b);
	int pc = abs(p - c);
	if (pa <= pb && pa <= pc)
		return a;
	if (pb <= pc)
		return b;
	return c;
}

typedef long (*png_write_t)(void *file, const void *data, unsigned int size);

static long write_chunk(png_write_t write, void *file, const char *type, const void *data, unsigned int size);

// Writes the image without compression, in stored blocks.
int png_compress(png_conv_struct_t *cs, png_write_t write, void *file, const void *image)
{
	png_ihdr_t header;
	unsigned long crc;
	unsigned long adler;
	long n;
	cs->in_bytes = cs->out_bytes = 3;
	cs->color_type = PNG_COLOR_RGB;
	header.width = big_long(cs->width);
	header.height = big_long(cs->height);
	header.bit_depth = 8;
	header.color_type = PNG_COLOR_RGB;
	header.compression = 0;
	header.filter = 0;
	header.interlace = 0;
	n = write(file, png_signature, 8);
	if (n != 8)
		return n < 0 ? n : -1;
	n = write_chunk(write, file, "IHDR", &header, 13);
	if (n < 0)
		return n;
	unsigned char zlib_header[2];
	zlib_header[0] = 0x78;
	zlib_header[1] = 1;
	n = write_chunk(write, file, "IDAT", zlib_header, 2);
	if (n < 0)
		return n;
	adler32_reset(&adler);
	for (unsigned int y = 0; y < cs->height; ) {
		unsigned char filter = 0;
		unsigned int rows = 0x3ffb / cs->width / cs->out_bytes;
		unsigned int end = y + rows;
		if (end > cs->height) {
			end = cs->height;
			rows = cs->height - y;
		}
		unsigned short block[2];
		block[0] = (cs->width * cs->out_bytes + 1) * rows;
		block[1] = ~block[0];
		unsigned long length = big_long(block[0] + 5);
		unsigned char last = end == cs->height;
		crc32_reset(&crc);
		n = write(file, &length, 4);
		if (n != 4)
			return n < 0 ? n : -1;
		crc32_add(&crc, "IDAT", 4);
		n = write(file, "IDAT", 4);
		if (n != 4)
			return n < 0 ? n : -1;
		crc32_add(&crc, &last, 1);
		n = write(file, &last, 1);
		if (n != 1)
			return n < 0 ? n : -1;
		crc32_add(&crc, block, 4);
		n = write(file, block, 4);
		if (n != 4)
			return n < 0 ? n : -1;
		for (; y < end; y++) {
			crc32_add(&crc, &filter, 1);
			adler32_add(&adler, &filter, 1);
			n = write(file, &filter, 1);
			if (n != 1)
				return n < 0 ? n : -1;
			crc32_add(&crc, (const char *)image + cs->width * cs->out_bytes * y, cs->width * cs->out_bytes);
			adler32_add(&adler, (const char *)image + cs->width * cs->out_bytes * y, cs->width * cs->out_bytes);
			n = write(file, (const char *)image + cs->width * cs->out_bytes * y, cs->width * cs->out_bytes);
			if (n != cs->width * cs->out_bytes)
				return n < 0 ? n : -1;
		}
		crc = big_long(crc32_finish(crc));
		n = write(file, &crc, 4);
		if (n != 4)
			return n < 0 ? n : -1;
	}
	adler = big_long(adler32_finish(adler));
	n = write_chunk(write, file, "IDAT", &adler, 4);
	if (n < 0)
		return n;
	n = write_chunk(write, file, "IEND", NULL, 0);
	return n < 0 ? n : 0;
}

static long write_chunk(png_write_t write, void *file, const char *type, const void *data, unsigned int size)
{
	unsigned long length = big_long(size);
	unsigned long crc;
	long n;
	crc32_reset(&crc);
	n = write(file, &length, 4);
	if (n != 4)
		return n < 0 ? n : -1;
	crc32_add(&crc, type, 4);
	n = write(file, type, 4);
	if (n != 4)
		return n < 0 ? n : -1;
	crc32_add(&crc, data, size);
	n = write(file, data, size);
	if (n != size)
		return n < 0 ? n : -1;
	crc = big_long(crc32_finish(crc));
	n = write(file, &crc, 4);
	if (n != 4)
		return n < 0 ? n : -1;
	return 0;
}
