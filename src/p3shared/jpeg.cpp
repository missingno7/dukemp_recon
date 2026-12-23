// Decoder of baseline JPEG images (0x12610-0x13fb7). File name and the names of everything that is not exported: ours.
// The two passes of the inverse DCT and the tables made by jpeg_init are the text of jidctint.c, jdmaster.c and jdcolor.c of the Independent JPEG
// Group's library, release 6a, changed to use the plain arrays of this file; the reading of the headers, the decoding of the scan and the colour
// conversion around them are not from that library (docs/sources.md).
// This software is based in part on the work of the Independent JPEG Group.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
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
#include <windows.h>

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

static jpeg_frame_t jpeg_frame;
static jpeg_scan_t scan;
static int *Cb_b_tab = 0;
static jpeg_comp_t comp[4] = { 0 };
static int pos = 0;  // in the file, while the headers are read
static INT32 *Cb_g_tab = 0;
static int mcu_count = 0;
static int mcus_per_row = 0;
static int *Cr_r_tab = 0;
static INT32 *Cr_g_tab = 0;
static JSAMPLE *sample_range_limit = 0;
static JSAMPLE *range_mem = 0;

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
	memset(&jpeg_frame, 0, sizeof(jpeg_frame));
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
			jpeg_frame.quant[id][zigzag[k]] = q;
		}
	}
	if (i != length)
		return false;
	pos += length;
	return true;
}

bool read_huffman(const unsigned char *data) {
	int i = 2;
	int length = get_word(data);

	while (i < length) {
		int tables = next_byte(data, i);
		int id = tables & 0xf;
		int k;
		if (tables & 0xf0) {
			int count = 0;
			for (k = 0; k < 16; k++) {
				int n = next_byte(data, i);
				count += n;
				jpeg_frame.ac[id].bits[k] = n;
			}
			for (k = 0; k < count; k++)
				jpeg_frame.ac[id].values[k] = next_byte(data, i);
		} else {
			int count = 0;
			for (k = 0; k < 16; k++) {
				int n = next_byte(data, i);
				count += n;
				jpeg_frame.dc[id].bits[k] = n;
			}
			for (k = 0; k < count; k++)
				jpeg_frame.dc[id].values[k] = next_byte(data, i);
		}
	}
	if (i != length)
		return false;
	pos += length;
	return true;
}

// The frame header: only 8-bit images with three components are read.
bool read_frame(const unsigned char *data) {
	int i = 2;
	int length = get_word(data);

	jpeg_frame.precision = next_byte(data, i);
	jpeg_frame.height = (data[i] << 8) + data[i + 1];
	i += 2;
	jpeg_frame.width = (data[i] << 8) + data[i + 1];
	i += 2;
	jpeg_frame.components = data[i++];
	if (jpeg_frame.precision != 8)
		return false;
	if (jpeg_frame.components != 3)
		return false;
	for (int k = 0; k < jpeg_frame.components; k++) {
		jpeg_frame.comp[k].id = next_byte(data, i);
		int factors = next_byte(data, i);
		jpeg_frame.comp[k].h = (factors >> 4) & 0xf;
		jpeg_frame.comp[k].v = factors & 0xf;
		int h = jpeg_frame.comp[k].h;  // only h goes through a variable: the bytes compare v from memory
		if (h > jpeg_frame.h_max)
			jpeg_frame.h_max = h;
		if (jpeg_frame.comp[k].v > jpeg_frame.v_max)
			jpeg_frame.v_max = jpeg_frame.comp[k].v;
		jpeg_frame.comp[k].quant = next_byte(data, i);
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

	jpeg_frame.restart = next_word(data, i);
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
	*width = jpeg_frame.width;
	*height = jpeg_frame.height;
}

bool read_jpeg_header(const unsigned char *data, int size) {
	int next;

	pos = 0;
	memset(&jpeg_frame, 0, sizeof(jpeg_frame));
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

// The next code of a table (bits to skip in the high byte), and a value of count bits with its sign restored. Inline functions: written
// out in decode_scan the registers of offset and data change. Names ours.
inline int read_value(const unsigned char *data, int *offset, int *bit, int count) {
	int value = peek_bits(data, *offset, *bit, count);
	skip_bits(data, offset, bit, count);
	if (value < 1 << (count - 1))
		value += 1 - (1 << count);
	return value;
}

inline int read_code(const unsigned char *data, int *offset, int *bit, const unsigned short *table) {
	int entry = table[peek_bits(data, *offset, *bit, 16)];
	skip_bits(data, offset, bit, entry >> 8);
	return entry;
}

bool decode_scan(const unsigned char *data) {
	jpeg_block_t blocks[10];
	int offset = 0;
	int bit = 0;
	int block_count = 0;
	int i, j, k;

	mcus_per_row = (int)ceil(jpeg_frame.width / (jpeg_frame.h_max * 8));
	int mcu_rows = (int)ceil(jpeg_frame.height / (jpeg_frame.v_max * 8));
	mcu_count = mcus_per_row * mcu_rows;

	for (i = 0; i < scan.components; i++) {
		jpeg_comp_t *c = &comp[i];
		c->dc = build_table(jpeg_frame.dc[scan.dc[i]].bits, jpeg_frame.dc[scan.dc[i]].values);
		c->ac = build_table(jpeg_frame.ac[scan.ac[i]].bits, jpeg_frame.ac[scan.ac[i]].values);
		c->quant = jpeg_frame.quant[jpeg_frame.comp[i].quant];
		c->h = jpeg_frame.comp[i].h;
		c->v = jpeg_frame.comp[i].v;
		for (j = 0; j < jpeg_frame.comp[i].h * jpeg_frame.comp[i].v; j++) {
			blocks[block_count].comp = i;
			blocks[block_count].y = j / c->h;
			blocks[block_count].x = j % c->h;
			block_count++;
		}
		c->coef = (int *)mem_sys_alloc(c->h * c->v * mcu_count * DCTSIZE2 * sizeof(int));
		memset(c->coef, 0, c->h * c->v * mcu_count * DCTSIZE2 * sizeof(int));
		c->pred = 0;
	}

	int restart = jpeg_frame.restart;
	for (i = 0; i < mcu_count; i++) {
		int row = i / mcus_per_row;
		int column = i % mcus_per_row;
		if (restart == 0) {
			if (bit > 0) {
				offset++;
				bit = 0;
			}
			if (data[offset] == 0xff && data[offset + 1] >= 0xd0 && data[offset + 1] <= 0xd7) {
				offset += 2;
				for (j = 0; j < jpeg_frame.components; j++)
					comp[j].pred = 0;
			}
			restart = jpeg_frame.restart;
		}
		for (j = 0; j < block_count; j++) {
			jpeg_comp_t *c = &comp[blocks[j].comp];
			unsigned short *ac = c->ac;
			int *coef = c->coef + (((row * mcus_per_row + column) * c->v + blocks[j].y) * c->h + blocks[j].x) * DCTSIZE2;
			int entry = read_code(data, &offset, &bit, c->dc);
			entry &= 0xff;
			if (entry) {
				c->pred += read_value(data, &offset, &bit, entry);
			}
			coef[0] = c->pred;

			for (k = 1; k < DCTSIZE2; k++) {
				entry = read_code(data, &offset, &bit, ac);
				unsigned char run = (entry >> 4) & 0xf;
				unsigned char size = entry & 0xf;
				if (size == 0) {
					if (run != 15)
						break;
					k += 15;
				} else {
					k += run;
					coef[zigzag[k]] = read_value(data, &offset, &bit, size);
				}
			}
		}
		restart--;
	}

	if (bit > 0)
		offset++;
	if (data[offset] != 0xff || data[offset + 1] != 0xd9)
		return false;
	return true;
}

#define CONST_BITS  13
#define PASS1_BITS  2
#define RANGE_MASK  (MAXJSAMPLE * 4 + 3) /* 2 bits wider than legal samples */

#define FIX_0_298631336  ((INT32)  2446)	/* FIX(0.298631336) */
#define FIX_0_390180644  ((INT32)  3196)	/* FIX(0.390180644) */
#define FIX_0_541196100  ((INT32)  4433)	/* FIX(0.541196100) */
#define FIX_0_765366865  ((INT32)  6270)	/* FIX(0.765366865) */
#define FIX_0_899976223  ((INT32)  7373)	/* FIX(0.899976223) */
#define FIX_1_175875602  ((INT32)  9633)	/* FIX(1.175875602) */
#define FIX_1_501321110  ((INT32)  12299)	/* FIX(1.501321110) */
#define FIX_1_847759065  ((INT32)  15137)	/* FIX(1.847759065) */
#define FIX_1_961570560  ((INT32)  16069)	/* FIX(1.961570560) */
#define FIX_2_053119869  ((INT32)  16819)	/* FIX(2.053119869) */
#define FIX_2_562915447  ((INT32)  20995)	/* FIX(2.562915447) */
#define FIX_3_072711026  ((INT32)  25172)	/* FIX(3.072711026) */

#define ONE	((INT32) 1)
#define DESCALE(x,n)  RIGHT_SHIFT((x) + (ONE << ((n)-1)), n)
#define MULTIPLY(var,const)  ((var) * (const))
#define DEQUANTIZE(coef,quantval)  (((INT32) (coef)) * (quantval))

bool transform_blocks() {
	for (int i = 0; i < scan.components; i++) {
		jpeg_comp_t *c = comp + i;
		c->pixels = (int *)mem_sys_alloc(c->h * c->v * mcu_count * DCTSIZE2 * sizeof(int));
		for (int j = 0; j < c->h * c->v * mcu_count; j++) {
			int *out = c->pixels + j * DCTSIZE2;
			INT32 tmp0, tmp1, tmp2, tmp3;
			INT32 tmp10, tmp11, tmp12, tmp13;
			INT32 z1, z2, z3, z4, z5;
			int *inptr;
			unsigned short *quantptr;
			int *wsptr;
			int *outptr;
			JSAMPLE *range_limit = sample_range_limit + CENTERJSAMPLE;
			int ctr;
			int workspace[DCTSIZE2];	/* buffers data between passes */

		  /* Pass 1: process columns from input, store into work array. */
		  /* Note results are scaled up by sqrt(8) compared to a true IDCT; */
		  /* furthermore, we scale the results by 2**PASS1_BITS. */

		  inptr = c->coef + j * DCTSIZE2;
		  quantptr = c->quant;
		  wsptr = workspace;
		  for (ctr = DCTSIZE; ctr > 0; ctr--) {
		    /* Due to quantization, we will usually find that many of the input
		     * coefficients are zero, especially the AC terms.  We can exploit this
		     * by short-circuiting the IDCT calculation for any column in which all
		     * the AC terms are zero.  In that case each output is equal to the
		     * DC coefficient (with scale factor as needed).
		     * With typical images and quantization tables, half or more of the
		     * column DCT calculations can be simplified this way.
		     */

		    if ((inptr[DCTSIZE*1] | inptr[DCTSIZE*2] | inptr[DCTSIZE*3] |
			 inptr[DCTSIZE*4] | inptr[DCTSIZE*5] | inptr[DCTSIZE*6] |
			 inptr[DCTSIZE*7]) == 0) {
		      /* AC terms all zero */
		      int dcval = inptr[DCTSIZE*0] * (quantptr[DCTSIZE*0] << PASS1_BITS);

		      wsptr[DCTSIZE*0] = dcval;
		      wsptr[DCTSIZE*1] = dcval;
		      wsptr[DCTSIZE*2] = dcval;
		      wsptr[DCTSIZE*3] = dcval;
		      wsptr[DCTSIZE*4] = dcval;
		      wsptr[DCTSIZE*5] = dcval;
		      wsptr[DCTSIZE*6] = dcval;
		      wsptr[DCTSIZE*7] = dcval;

		      inptr++;			/* advance pointers to next column */
		      quantptr++;
		      wsptr++;
		      continue;
		    }

		    /* Even part: reverse the even part of the forward DCT. */
		    /* The rotator is sqrt(2)*c(-6). */

		    z2 = DEQUANTIZE(inptr[DCTSIZE*2], quantptr[DCTSIZE*2]);
		    z3 = DEQUANTIZE(inptr[DCTSIZE*6], quantptr[DCTSIZE*6]);

		    z1 = MULTIPLY(z2 + z3, FIX_0_541196100);
		    tmp2 = z1 + MULTIPLY(z3, - FIX_1_847759065);
		    tmp3 = z1 + MULTIPLY(z2, FIX_0_765366865);

		    z2 = DEQUANTIZE(inptr[DCTSIZE*0], quantptr[DCTSIZE*0]);
		    z3 = DEQUANTIZE(inptr[DCTSIZE*4], quantptr[DCTSIZE*4]);

		    tmp0 = (z2 + z3) << CONST_BITS;
		    tmp1 = (z2 - z3) << CONST_BITS;

		    tmp10 = tmp0 + tmp3;
		    tmp13 = tmp0 - tmp3;
		    tmp11 = tmp1 + tmp2;
		    tmp12 = tmp1 - tmp2;

		    /* Odd part per figure 8; the matrix is unitary and hence its
		     * transpose is its inverse.  i0..i3 are y7,y5,y3,y1 respectively.
		     */

		    tmp0 = DEQUANTIZE(inptr[DCTSIZE*7], quantptr[DCTSIZE*7]);
		    tmp1 = DEQUANTIZE(inptr[DCTSIZE*5], quantptr[DCTSIZE*5]);
		    tmp2 = DEQUANTIZE(inptr[DCTSIZE*3], quantptr[DCTSIZE*3]);
		    tmp3 = DEQUANTIZE(inptr[DCTSIZE*1], quantptr[DCTSIZE*1]);

		    z1 = tmp0 + tmp3;
		    z2 = tmp1 + tmp2;
		    z3 = tmp0 + tmp2;
		    z4 = tmp1 + tmp3;
		    z5 = MULTIPLY(z3 + z4, FIX_1_175875602); /* sqrt(2) * c3 */

		    tmp0 = MULTIPLY(tmp0, FIX_0_298631336); /* sqrt(2) * (-c1+c3+c5-c7) */
		    tmp1 = MULTIPLY(tmp1, FIX_2_053119869); /* sqrt(2) * ( c1+c3-c5+c7) */
		    tmp2 = MULTIPLY(tmp2, FIX_3_072711026); /* sqrt(2) * ( c1+c3+c5-c7) */
		    tmp3 = MULTIPLY(tmp3, FIX_1_501321110); /* sqrt(2) * ( c1+c3-c5-c7) */
		    z1 = MULTIPLY(z1, - FIX_0_899976223); /* sqrt(2) * (c7-c3) */
		    z2 = MULTIPLY(z2, - FIX_2_562915447); /* sqrt(2) * (-c1-c3) */
		    z3 = MULTIPLY(z3, - FIX_1_961570560); /* sqrt(2) * (-c3-c5) */
		    z4 = MULTIPLY(z4, - FIX_0_390180644); /* sqrt(2) * (c5-c3) */

		    z3 += z5;
		    z4 += z5;

		    tmp0 += z1 + z3;
		    tmp1 += z2 + z4;
		    tmp2 += z2 + z3;
		    tmp3 += z1 + z4;

		    /* Final output stage: inputs are tmp10..tmp13, tmp0..tmp3 */

		    wsptr[DCTSIZE*0] = (int) DESCALE(tmp10 + tmp3, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*7] = (int) DESCALE(tmp10 - tmp3, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*1] = (int) DESCALE(tmp11 + tmp2, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*6] = (int) DESCALE(tmp11 - tmp2, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*2] = (int) DESCALE(tmp12 + tmp1, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*5] = (int) DESCALE(tmp12 - tmp1, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*3] = (int) DESCALE(tmp13 + tmp0, CONST_BITS-PASS1_BITS);
		    wsptr[DCTSIZE*4] = (int) DESCALE(tmp13 - tmp0, CONST_BITS-PASS1_BITS);

		    inptr++;			/* advance pointers to next column */
		    quantptr++;
		    wsptr++;
		  }

		  /* Pass 2: process rows from work array, store into output array. */
		  /* Note that we must descale the results by a factor of 8 == 2**3, */
		  /* and also undo the PASS1_BITS scaling. */

		  wsptr = workspace;
		  for (ctr = 0; ctr < DCTSIZE; ctr++) {
		    outptr = out + ctr * DCTSIZE;
		    /* Rows of zeroes can be exploited in the same way as we did with columns.
		     * However, the column calculation has created many nonzero AC terms, so
		     * the simplification applies less often (typically 5% to 10% of the time).
		     * On machines with very fast multiplication, it's possible that the
		     * test takes more time than it's worth.  In that case this section
		     * may be commented out.
		     */

		    if ((wsptr[1] | wsptr[2] | wsptr[3] | wsptr[4] | wsptr[5] | wsptr[6] |
			 wsptr[7]) == 0) {
		      /* AC terms all zero */
		      int dcval = range_limit[(int) DESCALE((INT32) wsptr[0], PASS1_BITS+3)
						  & RANGE_MASK];

		      outptr[0] = dcval;
		      outptr[1] = dcval;
		      outptr[2] = dcval;
		      outptr[3] = dcval;
		      outptr[4] = dcval;
		      outptr[5] = dcval;
		      outptr[6] = dcval;
		      outptr[7] = dcval;

		      wsptr += DCTSIZE;		/* advance pointer to next row */
		      continue;
		    }

		    /* Even part: reverse the even part of the forward DCT. */
		    /* The rotator is sqrt(2)*c(-6). */

		    z2 = (INT32) wsptr[2];
		    z3 = (INT32) wsptr[6];

		    z1 = MULTIPLY(z2 + z3, FIX_0_541196100);
		    tmp2 = z1 + MULTIPLY(z3, - FIX_1_847759065);
		    tmp3 = z1 + MULTIPLY(z2, FIX_0_765366865);

		    tmp0 = ((INT32) wsptr[0] + (INT32) wsptr[4]) << CONST_BITS;
		    tmp1 = ((INT32) wsptr[0] - (INT32) wsptr[4]) << CONST_BITS;

		    tmp10 = tmp0 + tmp3;
		    tmp13 = tmp0 - tmp3;
		    tmp11 = tmp1 + tmp2;
		    tmp12 = tmp1 - tmp2;

		    /* Odd part per figure 8; the matrix is unitary and hence its
		     * transpose is its inverse.  i0..i3 are y7,y5,y3,y1 respectively.
		     */

		    tmp0 = (INT32) wsptr[7];
		    tmp1 = (INT32) wsptr[5];
		    tmp2 = (INT32) wsptr[3];
		    tmp3 = (INT32) wsptr[1];

		    z1 = tmp0 + tmp3;
		    z2 = tmp1 + tmp2;
		    z3 = tmp0 + tmp2;
		    z4 = tmp1 + tmp3;
		    z5 = MULTIPLY(z3 + z4, FIX_1_175875602); /* sqrt(2) * c3 */

		    tmp0 = MULTIPLY(tmp0, FIX_0_298631336); /* sqrt(2) * (-c1+c3+c5-c7) */
		    tmp1 = MULTIPLY(tmp1, FIX_2_053119869); /* sqrt(2) * ( c1+c3-c5+c7) */
		    tmp2 = MULTIPLY(tmp2, FIX_3_072711026); /* sqrt(2) * ( c1+c3+c5-c7) */
		    tmp3 = MULTIPLY(tmp3, FIX_1_501321110); /* sqrt(2) * ( c1+c3-c5-c7) */
		    z1 = MULTIPLY(z1, - FIX_0_899976223); /* sqrt(2) * (c7-c3) */
		    z2 = MULTIPLY(z2, - FIX_2_562915447); /* sqrt(2) * (-c1-c3) */
		    z3 = MULTIPLY(z3, - FIX_1_961570560); /* sqrt(2) * (-c3-c5) */
		    z4 = MULTIPLY(z4, - FIX_0_390180644); /* sqrt(2) * (c5-c3) */

		    z3 += z5;
		    z4 += z5;

		    tmp0 += z1 + z3;
		    tmp1 += z2 + z4;
		    tmp2 += z2 + z3;
		    tmp3 += z1 + z4;

		    /* Final output stage: inputs are tmp10..tmp13, tmp0..tmp3 */

		    outptr[0] = range_limit[(int) DESCALE(tmp10 + tmp3,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[7] = range_limit[(int) DESCALE(tmp10 - tmp3,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[1] = range_limit[(int) DESCALE(tmp11 + tmp2,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[6] = range_limit[(int) DESCALE(tmp11 - tmp2,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[2] = range_limit[(int) DESCALE(tmp12 + tmp1,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[5] = range_limit[(int) DESCALE(tmp12 - tmp1,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[3] = range_limit[(int) DESCALE(tmp13 + tmp0,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];
		    outptr[4] = range_limit[(int) DESCALE(tmp13 - tmp0,
							  CONST_BITS+PASS1_BITS+3)
					    & RANGE_MASK];

		    wsptr += DCTSIZE;		/* advance pointer to next row */
		  }
		}
	}
	return true;
}

// A block of a colour plane at half resolution, enlarged to 16 x 16; the values between are the mean of their neighbours.
void enlarge_block(const int *in, unsigned char *out) {
	int x, y, k;

	for (y = 0; y < 8; y++) {
		unsigned char *to = out + y * 32;
		k = y << 3;
		for (x = 0; x < 8; x++) {
			*to = in[k + x];
			to += 2;
		}
	}
	for (y = 0; y < 16; y += 2) {
		for (x = 1; x < 16; x += 2) {
			k = y * 16 + x;
			if (x == 15)
				out[k] = out[k - 1];
			else
				out[k] = (out[k - 1] + out[k + 1]) >> 1;
		}
	}
	for (x = 0; x < 16; x++) {
		for (y = 1; y < 16; y += 2) {
			k = y * 16 + x;
			if (y == 15)
				out[k] = out[k - 16];
			else
				out[k] = (out[(y - 1) * 16 + x] + out[(y + 1) * 16 + x]) >> 1;
		}
	}
}

bool convert_colors(unsigned char *out) {
	int blocks = comp[0].h * comp[0].v;

	for (int i = 0; i < mcu_count; i++) {
		unsigned char cb_large[256];
		unsigned char cr_large[256];
		int *lum = comp[0].pixels + i * blocks * DCTSIZE2;
		int *cb = comp[1].pixels + i * DCTSIZE2;
		int *cr = comp[2].pixels + i * DCTSIZE2;
		if (blocks != 1) {
			enlarge_block(cb, cb_large);
			enlarge_block(cr, cr_large);
		}
		int row = i / mcus_per_row;
		int column = i % mcus_per_row;
		int width = jpeg_frame.width;
		int x0 = column * jpeg_frame.h_max * 8;
		int y0 = row * jpeg_frame.v_max * 8;
		int x, y, l, b, r;

		for (y = 0; y < 8; y++) {
			for (x = 0; x < 8; x++) {
				int k = ((y0 + y) * width + x0 + x) * 3;
				l = lum[y * 8 + x];
				if (blocks == 1) {
					int m = y * 8 + x;
					b = cb[m];
					r = cr[m];
				} else {
					int m = y * 16 + x;
					b = cb_large[m];
					r = cr_large[m];
				}
				out[k] = sample_range_limit[l + Cr_r_tab[r]];
				out[k + 1] = sample_range_limit[l + ((Cb_g_tab[b] + Cr_g_tab[r]) >> SCALEBITS)];
				out[k + 2] = sample_range_limit[l + Cb_b_tab[b]];
			}
		}
		if (blocks != 1) {
			lum = comp[0].pixels + (i * 4 + 1) * DCTSIZE2;
			x0 = column * 16 + 8;
			y0 = row * 16;
			for (y = 0; y < 8; y++) {
				for (x = 0; x < 8; x++) {
					int k = ((y0 + y) * width + x0 + x) * 3;
					int m = y * 16 + x + 8;
					l = lum[y * 8 + x];
					b = cb_large[m];
					r = cr_large[m];
					out[k] = sample_range_limit[l + Cr_r_tab[r]];
					out[k + 1] = sample_range_limit[l + ((Cb_g_tab[b] + Cr_g_tab[r]) >> SCALEBITS)];
					out[k + 2] = sample_range_limit[l + Cb_b_tab[b]];
				}
			}

			lum = comp[0].pixels + (i * 4 + 2) * DCTSIZE2;
			x0 = column * 16;
			y0 = row * 16 + 8;
			for (y = 0; y < 8; y++) {
				for (x = 0; x < 8; x++) {
					int k = ((y0 + y) * width + x0 + x) * 3;
					int m = (y + 8) * 16 + x;
					l = lum[y * 8 + x];
					b = cb_large[m];
					r = cr_large[m];
					out[k] = sample_range_limit[l + Cr_r_tab[r]];
					out[k + 1] = sample_range_limit[l + ((Cb_g_tab[b] + Cr_g_tab[r]) >> SCALEBITS)];
					out[k + 2] = sample_range_limit[l + Cb_b_tab[b]];
				}
			}

			lum = comp[0].pixels + (i * 4 + 3) * DCTSIZE2;
			x0 = column * 16 + 8;
			y0 = row * 16 + 8;
			for (y = 0; y < 8; y++) {
				for (x = 0; x < 8; x++) {
					int k = ((y0 + y) * width + x0 + x) * 3;
					int m = (y + 8) * 16 + x + 8;
					l = lum[y * 8 + x];
					b = cb_large[m];
					r = cr_large[m];
					out[k] = sample_range_limit[l + Cr_r_tab[r]];
					out[k + 1] = sample_range_limit[l + ((Cb_g_tab[b] + Cr_g_tab[r]) >> SCALEBITS)];
					out[k + 2] = sample_range_limit[l + Cb_b_tab[b]];
				}
			}
		}
	}
	return true;
}
