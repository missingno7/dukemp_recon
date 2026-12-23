// PCX reader and writer. Names of the functions are exports; the static variables and the members of the header are named by us.
#define P3_API __declspec(dllexport)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "p3/p3_image.h"

struct pcx_header_t {
	unsigned char manufacturer;     // 0x0
	unsigned char version;          // 0x1
	unsigned char encoding;         // 0x2
	unsigned char bits_per_pixel;   // 0x3
	unsigned short xmin, ymin;      // 0x4
	unsigned short xmax, ymax;      // 0x8
	unsigned short hres, vres;      // 0xc
	unsigned char palette[48];      // 0x10
	unsigned char reserved;         // 0x40
	unsigned char color_planes;     // 0x41
	unsigned short bytes_per_line;  // 0x42
	unsigned short palette_type;    // 0x44
	unsigned char filler[58];       // 0x46
};

#define PCX_LINE 0x2000

static FILE *pcx_file;               // 0x4c08c
static unsigned char run_buffer[63]; // 0x4c090  63: the longest run of the format; an array of 64 bytes would stand at a multiple of 8
static unsigned int line_size = 0;       // 0x4c0d0
static unsigned char *source = 0;        // 0x4c0d4
static unsigned int run_size = 0;        // 0x4c0d8
static int first_byte = 0;               // 0x4c0dc
static pcx_header_t *header = 0;         // 0x4c0e0
static unsigned char last_byte = 0;      // 0x4c0e4
static unsigned int run_pos = 0;         // 0x4c0e8
static unsigned char run_count = 0;      // 0x4c0ec
static unsigned char *palette = 0;       // 0x4c0f0
static unsigned int pos = 0;             // 0x4c0f4  in the line that is read or written

void pcx_init_header(pcx_header_t *h, unsigned int width, unsigned int height, unsigned int bits)
{
	h->manufacturer = 10;
	h->version = 5;
	h->encoding = 1;
	h->bits_per_pixel = 8;
	h->xmin = 0;
	h->ymin = 0;
	h->hres = 0;
	h->vres = 0;
	h->xmax = width - 1;
	h->ymax = height - 1;
	h->reserved = 0;
	h->color_planes = 3;
	h->bytes_per_line = width;
	h->palette_type = 1;
	memset(h->filler, 0, sizeof(h->filler));
	memset(h->palette, 0, sizeof(h->palette));
}

// Finds a name for a new file.
void pcx_resolve_name(char *name)
{
	FILE *f = NULL;
	int i = 0;
	do {
		if (f)
			fclose(f);
		sprintf(name, "prism%03d.pcx", i++);
		if (i == 999)
			break;
		f = fopen(name, "rb");
	} while (f);
}

void encode_byte(unsigned char *buffer, unsigned char c)
{
	if (first_byte) {
		first_byte = 0;
		last_byte = c;
		run_count = 1;
		return;
	}
	if (c != last_byte) {
		if (run_count == 1) {
			if (last_byte >= 0xc0)
				buffer[pos++] = 0xc1;
			buffer[pos++] = last_byte;
		} else {
			buffer[pos++] = run_count | 0xc0;
			buffer[pos++] = last_byte;
		}
		last_byte = c;
		run_count = 1;
	} else {
		if (run_count == 63) {
			buffer[pos++] = 0xff;
			buffer[pos++] = last_byte;
			run_count = 0;
		}
		run_count++;
	}
}

void pcx_store_buffer(void *buffer)
{
	fwrite(buffer, 1, pos, pcx_file);
	pos = 0;
}

void pcx_end_row(unsigned char *buffer)
{
	first_byte = 1;
	if (run_count) {
		buffer[pos++] = run_count | 0xc0;
		buffer[pos++] = last_byte;
	}
	pcx_store_buffer(buffer);
}

void pcx_flush(unsigned char *buffer)
{
	*buffer = 12;
}

void pcx_encode_image(void *image, unsigned int width, unsigned int height)
{
	unsigned char buffer[PCX_LINE];
	unsigned char *p = (unsigned char *)image;
	if (!p)
		return;
	for (unsigned int y = 0; y < height; y++) {
		unsigned int x;
		for (x = 0; x < width; x++)
			encode_byte(buffer, p[(y * width + x) * 4 + 2]);
		pcx_end_row(buffer);
		for (x = 0; x < width; x++)
			encode_byte(buffer, p[(y * width + x) * 4 + 1]);
		pcx_end_row(buffer);
		for (x = 0; x < width; x++)
			encode_byte(buffer, p[(y * width + x) * 4]);
		pcx_end_row(buffer);
			}
	pcx_flush(buffer);
}

bool pcx_store_image(void *image, unsigned int width, unsigned int height, unsigned int bits)
{
	pcx_header_t h;
	char name[256];
	pcx_resolve_name(name);
	pcx_init_header(&h, width, height, bits);
	pcx_file = fopen(name, "wb");
	if (pcx_file) {
		fwrite(&h, 1, sizeof(h), pcx_file);
		last_byte = 0;
		run_count = 0;
		pos = 0;
		first_byte = 1;
		pcx_encode_image(image, width, height);
		fclose(pcx_file);
	}
	return false;
}

bool pcx_store_image(char *name, void *image, unsigned int width, unsigned int height, unsigned int bits)
{
	pcx_header_t h;
	pcx_init_header(&h, width, height, bits);
	pcx_file = fopen(name, "wb");
	if (!pcx_file)
		return false;
	fwrite(&h, 1, sizeof(h), pcx_file);
	last_byte = 0;
	run_count = 0;
	pos = 0;
	first_byte = 1;
	pcx_encode_image(image, width, height);
	fclose(pcx_file);
	return true;
}

unsigned int pcx_x_size(void *data)
{
	pcx_header_t *h = (pcx_header_t *)data;
	return h->xmax - h->xmin + 1;
}

unsigned int pcx_y_size(void *data)
{
	pcx_header_t *h = (pcx_header_t *)data;
	return h->ymax - h->ymin + 1;
}

unsigned int pcx_get_size(void *data)
{
	return pcx_x_size(data) * pcx_y_size(data);
}

void pcx_prepare_decoding(void *data, unsigned int size)
{
	header = (pcx_header_t *)data;
	source = (unsigned char *)data + sizeof(pcx_header_t);
	palette = (unsigned char *)data + size - 768;
	line_size = 0;
	pos = 0;
	run_pos = 0;
	run_size = 0;
}

void pcx_get_data(void *data, unsigned int size)
{
	unsigned int n = 0;
	while (size) {
		if (run_pos < run_size) {
			unsigned int count = __min(size, run_size - run_pos);
			memcpy((unsigned char *)data + n, run_buffer + run_pos, count);
			n += count;
			run_pos += count;
			size -= count;
		} else {
			unsigned char c = *source++;
			run_pos = 0;
			if ((c & 0xc0) == 0xc0) {
				unsigned char value = *source++;
				unsigned int count = c & 0x3f;
				memset(run_buffer, value, count);
				run_size = count;
			} else {
				run_buffer[0] = c;
				run_size = 1;
			}
		}
	}
}

unsigned int pcx_decode_line(void *line)
{
	unsigned int size = pcx_x_size(header);
	pcx_get_data(line, size);
	return size;
}

void store_palette(void *data)
{
	unsigned char *d = (unsigned char *)data;
	for (unsigned int i = 0; i < 256; i++) {
		*d++ = palette[i * 3];
		*d++ = palette[i * 3 + 1];
		*d++ = palette[i * 3 + 2];
		if (d[-3] == 255 && d[-2] == 0 && d[-1] == 255)
			*d++ = 0;
		else
			*d++ = 255;
	}
}

void pcx_decode256(void *data, unsigned int size)
{
	unsigned char line[PCX_LINE];
	unsigned char *d = (unsigned char *)data;
	while (size) {
		if (!line_size) {
			line_size = pcx_decode_line(line);
			pos = 0;
		}
		unsigned int count = line_size - pos;
		if (count >= size)
			count = size;
		memcpy(d, line + pos, count);
		pos += count;
		d += count;
		size -= count;
		if (pos == line_size) {
			pos = 0;
			line_size = 0;
		}
	}
}

void pcx_decode256(void *data)
{
	pcx_decode256(data, pcx_get_size(header));
}

void pcx_decode256_32(void *data, unsigned int size)
{
	unsigned char line[PCX_LINE];
	unsigned int *d = (unsigned int *)data;
	while (size) {
		if (!line_size) {
			line_size = pcx_decode_line(line);
			pos = 0;
		}
		unsigned int count = __min(line_size - pos, size);
		unsigned char *s = line + pos;
		for (unsigned int i = 0; i < count; i++) {
			unsigned char index = *s++;
			unsigned char *c = palette + index * 3;
			*d++ = ((((0xffffff00 | c[2]) << 8) | c[1]) << 8) | c[0];
		}
		pos += count;
		size -= count;
		if (pos == line_size) {
			pos = 0;
			line_size = 0;
		}
	}
}

void pcx_decode256_24(void *data, unsigned int size)
{
	unsigned char line[PCX_LINE];
	unsigned char *d = (unsigned char *)data;
	while (size) {
		if (!line_size) {
			line_size = pcx_decode_line(line);
			pos = 0;
		}
		unsigned int count = __min(line_size - pos, size);
		unsigned char *s = line + pos;
		for (unsigned int i = 0; i < count; i++) {
			unsigned char c = *s++;
			*d++ = palette[c * 3];
			*d++ = palette[c * 3 + 1];
			*d++ = palette[c * 3 + 2];
		}
		pos += count;
		size -= count;
		if (pos == line_size) {
			pos = 0;
			line_size = 0;
		}
	}
}

void pcx_decode256_32(void *data)
{
	pcx_decode256_32(data, pcx_get_size(header));
}

void pcx_decode256_24(void *data)
{
	pcx_decode256_24(data, pcx_get_size(header));
}

void pcx_decode24_32(void *data, unsigned int size)
{
	unsigned char red[PCX_LINE];
	unsigned char green[PCX_LINE];
	unsigned char blue[PCX_LINE];
	unsigned int *d = (unsigned int *)data;
	while (size) {
		if (!line_size) {
			line_size = pcx_decode_line(red);
			line_size = pcx_decode_line(green);
			line_size = pcx_decode_line(blue);
			pos = 0;
		}
		unsigned int count = __min(line_size - pos, size);
		unsigned char *r = red + pos;
		unsigned char *g = green + pos;
		unsigned char *b = blue + pos;
		for (unsigned int i = 0; i < count; i++)
			*d++ = (((*b++ << 8) | *g++) << 8) | *r++;
		pos += count;
		size -= count;
		if (pos == line_size) {
			pos = 0;
			line_size = 0;
		}
	}
}

void pcx_decode24_24(void *data, unsigned int size)
{
	unsigned char red[PCX_LINE];
	unsigned char green[PCX_LINE];
	unsigned char blue[PCX_LINE];
	unsigned char *d = (unsigned char *)data;
	while (size) {
		if (!line_size) {
			line_size = pcx_decode_line(red);
			line_size = pcx_decode_line(green);
			line_size = pcx_decode_line(blue);
			pos = 0;
		}
		unsigned int count = __min(line_size - pos, size);
		unsigned char *r = red + pos;
		unsigned char *g = green + pos;
		unsigned char *b = blue + pos;
		for (unsigned int i = 0; i < count; i++) {
			*d++ = *r++;
			*d++ = *g++;
			*d++ = *b++;
		}
		pos += count;
		size -= count;
		if (pos == line_size) {
			pos = 0;
			line_size = 0;
		}
	}
}

void pcx_decode24_32(void *data)
{
	pcx_decode24_32(data, pcx_get_size(header));
}

void pcx_decode24_24(void *data)
{
	pcx_decode24_24(data, pcx_get_size(header));
}

void pcx_decode(void *data, void *file, unsigned int size)
{
	pcx_prepare_decoding(file, size);
	switch (((pcx_header_t *)file)->color_planes) {
	case 1:
		pcx_decode256((unsigned char *)data + 1024);
		store_palette(data);
		break;
	}
}

void pcx_decode_amount(unsigned int *data, unsigned int size)
{
	switch (header->color_planes) {
	case 1:
		pcx_decode256(data, size);
		store_palette(data);
		break;
	}
}

void pcx_decode32(void *data, void *file, unsigned int size)
{
	pcx_prepare_decoding(file, size);
	pcx_header_t *h = (pcx_header_t *)file;
	if (h->bits_per_pixel == 8) {
		switch (h->color_planes) {
		case 1:
			pcx_decode256_32(data);
			break;
		case 3:
			pcx_decode24_32(data);
			break;
		}
	}
}

void pcx_decode_amount32(void *data, unsigned int size)
{
	if (header->bits_per_pixel == 8) {
		switch (header->color_planes) {
		case 1:
			pcx_decode256_32(data, size);
			break;
		case 3:
			pcx_decode24_32(data, size);
			break;
		}
	}
}

void pcx_decode24(void *data, void *file, unsigned int size)
{
	pcx_prepare_decoding(file, size);
	pcx_header_t *h = (pcx_header_t *)file;
	if (h->bits_per_pixel == 8) {
		switch (h->color_planes) {
		case 1:
			pcx_decode256_24(data);
			break;
		case 3:
			pcx_decode24_24(data);
			break;
		}
	}
}

void pcx_decode_amount24(unsigned int *data, unsigned int size)
{
	if (header->bits_per_pixel == 8) {
		switch (header->color_planes) {
		case 1:
			pcx_decode256_24(data, size);
			break;
		case 3:
			pcx_decode24_24(data, size);
			break;
		}
	}
}
