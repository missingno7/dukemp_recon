// Decoder of baseline JPEG images (0x12610-0x13fb7). File name and the names of everything that is not exported: ours.
// The two passes of the inverse DCT and the tables made by jpeg_init are the text of jidctint.c, jdmaster.c and jdcolor.c of the Independent JPEG
// Group's library, release 6a, changed to use the plain arrays of this file; the reading of the headers, the decoding of the scan and the colour
// conversion around them are not from that library (docs/sources.md). Functions still missing here: near/0x128d0, 0x12990, 0x12fa0, 0x13400,
// 0x139e0, 0x13ab0; the inverse DCT is among them. This software is based in part on the work of the Independent JPEG Group.
/*
  The authors make NO WARRANTY or representation, either express or implied,
  with respect to this software, its quality, accuracy, merchantability, or
  fitness for a particular purpose.  This software is provided "AS IS", and you,
  its user, assume the entire risk as to its quality and accuracy.

  This software is copyright (C) 1991-1996, Thomas G. Lane.
  All Rights Reserved except as specified below.

  Permission is hereby granted to use, copy, modify, and distribute this
  software (or portions thereof) for any purpose, without fee, subject to these
  conditions:
  (1) If any part of the source code for this software is distributed, then this
  README file must be included, with this copyright and no-warranty notice
  unaltered; and any additions, deletions, or changes to the original files
  must be clearly indicated in accompanying documentation.
  (2) If only executable code is distributed, then the accompanying
  documentation must state that "this software is based in part on the work of
  the Independent JPEG Group".
  (3) Permission for use of this software is granted only if the user accepts
  full responsibility for any undesirable consequences; the authors accept
  NO LIABILITY for damages of any kind.

  These conditions apply to any software derived from or based on the IJG code,
  not just to the unmodified library.  If you use our work, you ought to
  acknowledge us.

  Permission is NOT granted for the use of any IJG author's name or company name
  in advertising or publicity relating to this software or products derived from
  it.  This software may be referred to only as "the Independent JPEG Group's
  software".

  We specifically permit and encourage the use of this software as the basis of
  commercial products, provided that all warranty or liability claims are
  assumed by the product vendor.
*/
#define P3_API __declspec(dllexport)
#include <math.h>
#include <string.h>
#include "p3/p3_image.h"
#include "p3/if_mm.h"
#include "p3/p3_system.h"

typedef unsigned char JSAMPLE;  // INT32 comes from basetsd.h

#define MAXJSAMPLE 255
#define CENTERJSAMPLE 128
#define DCTSIZE 8
#define DCTSIZE2 64
#define RIGHT_SHIFT(x, shft) ((x) >> (shft))

struct jpeg_huff_t {  // size 0x111
	unsigned char bits[17];  // number of codes of each length, from 1
	unsigned char values[256];
};

struct jpeg_frame_t {  // size 0xad4
	int precision;
	int width;       // 0x4
	int height;      // 0x8
	int components;  // 0xc
	struct {
		int id;
		int h;
		int v;
		int quant;
	} comp[3];       // 0x10
	int h_max;       // 0x40
	int v_max;       // 0x44
	unsigned short quant[4][DCTSIZE2];  // 0x48
	jpeg_huff_t dc[4];                  // 0x248
	jpeg_huff_t ac[4];                  // 0x68c
	int restart;                        // 0xad0
};

struct jpeg_scan_t {  // size 0x44
	int components;
	int id[4];     // 0x4
	int dc[4];     // 0x14
	int ac[4];     // 0x24
	int start;     // 0x34
	int end;       // 0x38
	int high;      // 0x3c
	int low;       // 0x40
};

struct jpeg_comp_t {  // size 0x20
	int pred;               // last DC value
	unsigned short *dc;     // 0x4: length and value for every 16 bits
	unsigned short *ac;     // 0x8
	unsigned short *quant;  // 0xc
	int h;                  // 0x10
	int v;                  // 0x14
	int *coef;              // 0x18
	int *pixels;            // 0x1c
};

struct jpeg_block_t {  // size 0xc; one block of an MCU
	int comp;
	int x;
	int y;
};

static const unsigned char zigzag[DCTSIZE2] = {
	 0,  1,  8, 16,  9,  2,  3, 10,
	17, 24, 32, 25, 18, 11,  4,  5,
	12, 19, 26, 33, 40, 48, 41, 34,
	27, 20, 13,  6,  7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36,
	29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46,
	53, 60, 61, 54, 47, 55, 62, 63
};

static jpeg_frame_t frame;
static jpeg_scan_t scan;
static int *Cb_b_tab;
static jpeg_comp_t comp[4];
static int pos;  // in the file, while the headers are read
static INT32 *Cb_g_tab;
static int mcu_count;
static int mcus_per_row;
static int *Cr_r_tab;
static INT32 *Cr_g_tab;
static JSAMPLE *sample_range_limit;
static JSAMPLE *range_mem;

#define SCALEBITS	16	/* speediest right-shift on some machines */
#define ONE_HALF	((INT32) 1 << (SCALEBITS-1))
#define FIX(x)		((INT32) ((x) * (1L<<SCALEBITS) + 0.5))

void jpeg_init() {
	JSAMPLE *table;
	int i;
	INT32 x;

	range_mem = (JSAMPLE *)mem_sys_alloc(2048);
	memset(range_mem, 0, 2048);
	table = range_mem + (MAXJSAMPLE+1);	/* allow negative subscripts of simple table */
	sample_range_limit = table;
	/* Main part of "simple" table: limit[x] = x */
	for (i = 0; i < MAXJSAMPLE+1; i++)
		table[i] = (JSAMPLE) i;
	table += CENTERJSAMPLE;	/* Point to where post-IDCT table starts */
	/* End of simple table, rest of first half of post-IDCT table */
	for (i = CENTERJSAMPLE; i < 2*(MAXJSAMPLE+1); i++)
		table[i] = MAXJSAMPLE;
	/* Second half of post-IDCT table */
	memset(table + (2 * (MAXJSAMPLE+1)), 0, (2 * (MAXJSAMPLE+1) - CENTERJSAMPLE) * sizeof(JSAMPLE));
	memcpy(table + (4 * (MAXJSAMPLE+1) - CENTERJSAMPLE), sample_range_limit, CENTERJSAMPLE * sizeof(JSAMPLE));

	Cr_r_tab = (int *)mem_sys_alloc((MAXJSAMPLE+1) * sizeof(int));
	Cb_b_tab = (int *)mem_sys_alloc((MAXJSAMPLE+1) * sizeof(int));
	Cr_g_tab = (INT32 *)mem_sys_alloc((MAXJSAMPLE+1) * sizeof(INT32));
	Cb_g_tab = (INT32 *)mem_sys_alloc((MAXJSAMPLE+1) * sizeof(INT32));

	for (i = 0, x = -CENTERJSAMPLE; i <= MAXJSAMPLE; i++, x++) {
		/* i is the actual input pixel value, in the range 0..MAXJSAMPLE */
		/* The Cb or Cr value we are thinking of is x = i - CENTERJSAMPLE */
		/* Cr=>R value is nearest int to 1.40200 * x */
		Cr_r_tab[i] = (int) RIGHT_SHIFT(FIX(1.40200) * x + ONE_HALF, SCALEBITS);
		/* Cb=>B value is nearest int to 1.77200 * x */
		Cb_b_tab[i] = (int) RIGHT_SHIFT(FIX(1.77200) * x + ONE_HALF, SCALEBITS);
		/* Cr=>G value is scaled-up -0.71414 * x */
		Cr_g_tab[i] = (- FIX(0.71414)) * x;
		/* Cb=>G value is scaled-up -0.34414 * x */
		/* We also add in ONE_HALF so that need not do it in inner loop */
		Cb_g_tab[i] = (- FIX(0.34414)) * x + ONE_HALF;
	}

	pos = 0;
	memset(&frame, 0, sizeof(frame));
	memset(comp, 0, sizeof(comp));
	memset(&scan, 0, sizeof(scan));
}

void free_components() {
	for (int i = 0; i < 4; i++) {
		if (comp[i].dc)
			mem_sys_free(comp[i].dc);
		if (comp[i].ac)
			mem_sys_free(comp[i].ac);
		if (comp[i].coef)
			mem_sys_free(comp[i].coef);
		if (comp[i].pixels)
			mem_sys_free(comp[i].pixels);
	}
	memset(comp, 0, sizeof(comp));
}

void jpeg_free() {
	if (range_mem)
		mem_sys_free(range_mem);
	if (Cr_r_tab)
		mem_sys_free(Cr_r_tab);
	if (Cb_b_tab)
		mem_sys_free(Cb_b_tab);
	if (Cr_g_tab)
		mem_sys_free(Cr_g_tab);
	if (Cb_g_tab)
		mem_sys_free(Cb_g_tab);
	free_components();
}

inline int next_byte(const unsigned char *data, int &i) {
	return data[i++];
}

inline int get_word(const unsigned char *data) {
	return (data[0] << 8) + data[1];
}

inline int next_word(const unsigned char *data, int &i) {
	int n = (data[i] << 8) + data[i + 1];
	i += 2;
	return n;
}

bool read_quant(const unsigned char *data) {
	int i = 2;
	int length = get_word(data);

	while (i < length) {
		int id = next_byte(data, i);
		int precision = id >> 4;
		id &= 0xf;
		for (int k = 0; k < DCTSIZE2; k++) {
			int q;
			if (precision) {
				q = get_word(data + i);
				i += 2;
			} else {
				q = next_byte(data, i);
			}
			frame.quant[id][zigzag[k]] = q;
		}
	}
	if (i != length)
		return false;
	pos += length;
	return true;
}

bool read_scan(const unsigned char *data) {
	int i = 2;
	int length = get_word(data);

	scan.components = next_byte(data, i);
	if (scan.components < 1 || scan.components > 4)
		return false;
	for (int k = 0; k < scan.components; k++) {
		scan.id[k] = next_byte(data, i);
		int tables = next_byte(data, i);
		scan.dc[k] = (tables >> 4) & 0xf;
		scan.ac[k] = tables & 0xf;
	}
	scan.start = next_byte(data, i);
	scan.end = next_byte(data, i);
	int approx = next_byte(data, i);
	scan.high = (approx >> 4) & 0xf;
	scan.low = approx & 0xf;
	if (i != length)
		return false;
	pos += length;
	return true;
}

bool read_restart(const unsigned char *data) {
	int i = 2;
	int length = get_word(data);

	frame.restart = next_word(data, i);
	if (i != length)
		return false;
	pos += length;
	return true;
}

bool read_marker(const unsigned char *data, int *marker) {
	if (data[0] != 0xff)
		return false;
	*marker = data[1];
	return true;
}

bool read_huffman(const unsigned char *data);  // 0x128d0, not here yet
bool read_frame(const unsigned char *data);    // 0x12990, not here yet

bool read_segment(const unsigned char *data, int marker) {
	switch (marker) {
		case 0xc0:  // SOF0
			if (!read_frame(data))
				return false;
			break;
		case 0xc4:  // DHT
			if (!read_huffman(data))
				return false;
			break;
		case 0xd8:  // SOI
		case 0xd9:  // EOI
			break;
		case 0xda:  // SOS
			if (!read_scan(data))
				return false;
			break;
		case 0xdb:  // DQT
			if (!read_quant(data))
				return false;
			break;
		case 0xe0: case 0xe1: case 0xe2: case 0xe3: case 0xe4: case 0xe5: case 0xe6: case 0xe7:  // APPn
		case 0xe8: case 0xe9: case 0xea: case 0xeb: case 0xec: case 0xed: case 0xee: case 0xef:
			pos += get_word(data);
			return true;
		case 0xdd:  // DRI
			if (!read_restart(data))
				return false;
			break;
		default:
			return false;
	}
	return true;
}

bool detect_jpeg(const unsigned char *data) {
	if (data[0] == 0xff && data[1] == 0xd8 && data[2] == 0xff && data[3] == 0xe0 && !strcmp((const char *)data + 6, "JFIF"))
		return true;
	return false;
}

void get_jpeg_size(unsigned int *width, unsigned int *height) {
	*width = frame.width;
	*height = frame.height;
}

bool read_jpeg_header(const unsigned char *data, int size) {
	int next;

	pos = 0;
	memset(&frame, 0, sizeof(frame));
	memset(comp, 0, sizeof(comp));
	memset(&scan, 0, sizeof(scan));
	while (pos < size) {
		if (!read_marker(data + pos, &next))
			return false;
		pos += 2;
		int marker = next;
		if (!read_segment(data + pos, marker))
			return false;
		if (marker == 0xda)
			return true;
	}
	return false;
}

bool decode_scan(const unsigned char *data);
bool transform_blocks();
bool convert_colors(unsigned char *out);

bool decompress_jpeg(const unsigned char *data, int size, unsigned char *out) {
	if (!decode_scan(data + pos))
		goto failed;
	if (!transform_blocks())
		goto failed;
	if (!convert_colors(out))
		goto failed;
	free_components();
	return true;
failed:
	free_components();
	return false;
}

unsigned short *build_table(const unsigned char *bits, const unsigned char *values) {
	int sizes[256];
	int codes[256];
	unsigned short *table = (unsigned short *)mem_sys_alloc(0x10000 * sizeof(unsigned short));

	if (!table)
		return 0;
	memset(table, 0, 0x10000 * sizeof(unsigned short));
	int count = 0;
	int code = 0;
	for (int i = 0; i < 16; i++) {
		for (int k = 0; k < bits[i]; k++) {
			sizes[count] = i + 1;
			codes[count] = code;
			code++;
			count++;
		}
		code <<= 1;
	}
	for (int n = 0; n < count; n++) {
		int entry = values[n] | (sizes[n] << 8);
		int free_bits = 16 - sizes[n];
		int first = codes[n] << free_bits;
		for (i = 0; i < 1 << free_bits; i++)
			table[first | i] = entry;
	}
	return table;
}

void skip_bits(const unsigned char *data, int *offset, int *bit, int count) {
	*bit += count;
	while (*bit > 8) {
		*bit -= 8;
		if (data[*offset] == 0xff && data[*offset + 1] == 0)
			*offset += 2;
		else
			(*offset)++;
	}
}

unsigned short peek_bits(const unsigned char *data, int offset, int bit, int count) {
	unsigned int value;
	int k = 0;

	if (data[offset] == 0xff && data[offset + 1] == 0) {
		value = 0xff000000;
		k = 1;
	} else {
		value = data[offset] << 24;
	}
	if (data[offset + k + 1] == 0xff && data[offset + k + 2] == 0) {
		value += 0xff0000;
		k++;
	} else {
		value += data[offset + k + 1] << 16;
	}
	if (data[offset + k + 2] == 0xff && data[offset + k + 3] == 0) {
		value += 0xff00;
		k++;
	} else {
		value += data[offset + k + 2] << 8;
	}
	value += data[offset + k + 3];
	value <<= bit;
	return value >> (32 - count);
}
