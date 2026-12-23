/* NEAR MISS, complete body: granny.dll 0x43830 (4,972 bytes), the expansion of one plane of a frame of the Bink video, read from the machine code. All names are ours.
   This is the plain C form (the 64-bit port needs it; expand_plane_asm.c has the original's inline assembler). It will not match as C: the original keeps a frame pointer and copies the blocks with inline assembler that uses ebp as the line step (0x43b07-0x43b89, 0x43cb9, 0x43e44,
   0x43f95, 0x4444c, 0x444ec), written here as copy_block() and copy_rows(). The order of the cases and of the local variables has not been tried. */
#include <string.h>

struct bit_stream {                                              /* 0x10 bytes */
	unsigned int const *next;                                        /* 0x00 */
	unsigned int const *start;                                       /* 0x04 */
	unsigned int bits;                                               /* 0x08 */
	unsigned int count;                                              /* 0x0c */
};

struct bundle {                                                  /* 0x30 bytes */
	unsigned char *read;                                             /* 0x00 */
	unsigned char *end;                                              /* 0x04 */
	unsigned int element_bits;                                       /* 0x08 */
	unsigned int sign_bit;                                           /* 0x0c */
	unsigned char symbols[16];                                       /* 0x10 */
	unsigned int code_bits;                                          /* 0x20 */
	unsigned char const *codes;                                      /* 0x24 */
	unsigned int length_bits;                                        /* 0x28 */
	unsigned char *data;                                             /* 0x2c */
};

struct color_trees {
	unsigned char symbols[16][16];
	unsigned int code_bits[16];
	unsigned char const *codes[16];
	unsigned int last;
};

typedef void (*read_colors_function)(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors);

void init_bundle(unsigned char *data, struct bundle *bundle, unsigned int total, unsigned int width, unsigned int element_bits, unsigned int per_block, int is_signed);  /* 0x44ba0 */
void open_bundle(struct bundle *bundle, struct bit_stream *stream);                                  /* 0x44c50 */
void read_color_trees(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors); /* 0x451b0 */
void read_block_types(struct bundle *bundle, struct bit_stream *stream);                             /* 0x45210 */
void read_colors(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors);      /* 0x454b0 */
void read_colors_old(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors);  /* 0x457a0 */
void read_runs(struct bundle *bundle, struct bit_stream *stream);                                    /* 0x45a80 */
void read_patterns(struct bundle *bundle, struct bit_stream *stream);                                /* 0x45c80 */
void read_motion_values(struct bundle *bundle, struct bit_stream *stream);                           /* 0x45e70 */
void read_dc_values(struct bundle *bundle, struct bit_stream *stream);                               /* 0x460d0 */
void read_coefficients(short *coefficients, struct bit_stream *stream);                              /* 0x48c90 */
void add_residue(unsigned char *to, unsigned int pitch, struct bit_stream *stream, unsigned int masks, unsigned char *predicted);  /* 0x49ba0 */
void put_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer);  /* 0x4a2a0 */
void put_scaled_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer);  /* 0x4a2d0 */
void add_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer, unsigned char *predicted);  /* 0x4a770 */

static unsigned char const scan_patterns[1024] = {
	0, 8, 16, 24, 32, 40, 48, 56, 57, 49, 41, 33, 25, 17, 9, 1,
	2, 10, 18, 26, 34, 42, 50, 58, 59, 51, 43, 35, 27, 19, 11, 3,
	4, 12, 20, 28, 36, 44, 52, 60, 61, 53, 45, 37, 29, 21, 13, 5,
	6, 14, 22, 30, 38, 46, 54, 62, 63, 55, 47, 39, 31, 23, 15, 7,
	59, 58, 57, 56, 48, 49, 50, 51, 43, 42, 41, 40, 32, 33, 34, 35,
	27, 26, 25, 24, 16, 17, 18, 19, 11, 10, 9, 8, 0, 1, 2, 3,
	4, 5, 6, 7, 15, 14, 13, 12, 20, 21, 22, 23, 31, 30, 29, 28,
	36, 37, 38, 39, 47, 46, 45, 44, 52, 53, 54, 55, 63, 62, 61, 60,
	25, 17, 18, 26, 27, 19, 11, 3, 2, 10, 9, 1, 0, 8, 16, 24,
	32, 40, 48, 56, 57, 49, 41, 42, 50, 58, 59, 51, 43, 35, 34, 33,
	29, 21, 22, 30, 31, 23, 15, 7, 6, 14, 13, 5, 4, 12, 20, 28,
	36, 44, 52, 60, 61, 53, 45, 46, 54, 62, 63, 55, 47, 39, 38, 37,
	3, 11, 2, 10, 1, 9, 0, 8, 16, 24, 17, 25, 18, 26, 19, 27,
	35, 43, 34, 42, 33, 41, 32, 40, 48, 56, 49, 57, 50, 58, 51, 59,
	60, 52, 61, 53, 62, 54, 63, 55, 47, 39, 46, 38, 45, 37, 44, 36,
	28, 20, 29, 21, 30, 22, 31, 23, 15, 7, 14, 6, 13, 5, 12, 4,
	24, 25, 16, 17, 8, 9, 0, 1, 2, 3, 10, 11, 18, 19, 26, 27,
	28, 29, 20, 21, 12, 13, 4, 5, 6, 7, 14, 15, 22, 23, 30, 31,
	39, 38, 47, 46, 55, 54, 63, 62, 61, 60, 53, 52, 45, 44, 37, 36,
	35, 34, 43, 42, 51, 50, 59, 58, 57, 56, 49, 48, 41, 40, 33, 32,
	0, 1, 2, 3, 8, 9, 10, 11, 16, 17, 18, 19, 24, 25, 26, 27,
	32, 33, 34, 35, 40, 41, 42, 43, 48, 49, 50, 51, 56, 57, 58, 59,
	4, 5, 6, 7, 12, 13, 14, 15, 20, 21, 22, 23, 28, 29, 30, 31,
	36, 37, 38, 39, 44, 45, 46, 47, 52, 53, 54, 55, 60, 61, 62, 63,
	6, 7, 15, 14, 13, 5, 12, 4, 3, 11, 2, 10, 9, 1, 0, 8,
	16, 24, 17, 25, 18, 26, 19, 27, 20, 28, 21, 29, 22, 30, 23, 31,
	39, 47, 38, 46, 37, 45, 36, 44, 35, 43, 34, 42, 33, 41, 32, 40,
	49, 48, 56, 57, 58, 50, 59, 51, 60, 52, 61, 53, 54, 55, 63, 62,
	0, 1, 2, 3, 4, 5, 6, 7, 15, 14, 13, 12, 11, 10, 9, 8,
	16, 17, 18, 19, 20, 21, 22, 23, 31, 30, 29, 28, 27, 26, 25, 24,
	32, 33, 34, 35, 36, 37, 38, 39, 47, 46, 45, 44, 43, 42, 41, 40,
	48, 49, 50, 51, 52, 53, 54, 55, 63, 62, 61, 60, 59, 58, 57, 56,
	0, 8, 9, 1, 2, 3, 11, 10, 18, 19, 27, 26, 25, 17, 16, 24,
	32, 40, 41, 33, 34, 35, 43, 42, 50, 49, 48, 56, 57, 58, 59, 51,
	52, 60, 61, 62, 63, 55, 54, 53, 45, 44, 36, 37, 38, 46, 47, 39,
	31, 23, 22, 30, 29, 28, 20, 21, 13, 12, 4, 5, 6, 14, 15, 7,
	24, 25, 16, 17, 8, 9, 0, 1, 2, 3, 10, 11, 18, 19, 26, 27,
	28, 29, 20, 21, 12, 13, 4, 5, 6, 7, 14, 15, 22, 23, 30, 31,
	38, 39, 46, 47, 54, 55, 62, 63, 60, 61, 52, 53, 44, 45, 36, 37,
	34, 35, 42, 43, 50, 51, 58, 59, 56, 57, 48, 49, 40, 41, 32, 33,
	0, 8, 1, 9, 2, 10, 3, 11, 19, 27, 18, 26, 17, 25, 16, 24,
	32, 40, 33, 41, 34, 42, 35, 43, 51, 59, 50, 58, 49, 57, 48, 56,
	60, 52, 61, 53, 62, 54, 63, 55, 47, 39, 46, 38, 45, 37, 44, 36,
	31, 23, 30, 22, 29, 21, 28, 20, 12, 4, 13, 5, 14, 6, 15, 7,
	0, 8, 16, 24, 25, 26, 27, 19, 11, 3, 2, 1, 9, 17, 18, 10,
	4, 12, 20, 28, 29, 30, 31, 23, 15, 7, 6, 5, 13, 21, 22, 14,
	36, 44, 52, 60, 61, 62, 63, 55, 47, 39, 38, 37, 45, 53, 54, 46,
	32, 40, 48, 56, 57, 58, 59, 51, 43, 35, 34, 33, 41, 49, 50, 42,
	0, 8, 9, 1, 2, 3, 11, 10, 19, 27, 26, 18, 17, 16, 24, 25,
	33, 32, 40, 41, 42, 34, 35, 43, 51, 59, 58, 50, 49, 57, 56, 48,
	52, 60, 61, 53, 54, 62, 63, 55, 47, 39, 38, 46, 45, 44, 36, 37,
	29, 28, 20, 21, 22, 30, 31, 23, 14, 15, 7, 6, 5, 13, 12, 4,
	24, 16, 8, 0, 1, 2, 3, 11, 19, 27, 26, 25, 17, 10, 9, 18,
	28, 20, 12, 4, 5, 6, 7, 15, 23, 31, 30, 29, 21, 14, 13, 22,
	60, 52, 44, 36, 37, 38, 39, 47, 55, 63, 62, 61, 53, 46, 45, 54,
	56, 48, 40, 32, 33, 34, 35, 43, 51, 59, 58, 57, 49, 42, 41, 50,
	0, 8, 9, 1, 2, 10, 18, 17, 16, 24, 25, 26, 27, 19, 11, 3,
	7, 6, 14, 15, 23, 22, 21, 13, 5, 4, 12, 20, 28, 29, 30, 31,
	63, 62, 54, 55, 47, 46, 45, 53, 61, 60, 52, 44, 36, 37, 38, 39,
	56, 48, 49, 57, 58, 50, 42, 41, 40, 32, 33, 34, 35, 43, 51, 59,
	0, 1, 8, 9, 16, 17, 24, 25, 32, 33, 40, 41, 48, 49, 56, 57,
	58, 59, 50, 51, 42, 43, 34, 35, 26, 27, 18, 19, 10, 11, 2, 3,
	4, 5, 12, 13, 20, 21, 28, 29, 36, 37, 44, 45, 52, 53, 60, 61,
	62, 63, 54, 55, 46, 47, 38, 39, 30, 31, 22, 23, 14, 15, 6, 7,
};
static unsigned int const mask_second[16] = {
	0x00000000, 0x000000ff, 0x0000ff00, 0x0000ffff,
	0x00ff0000, 0x00ff00ff, 0x00ffff00, 0x00ffffff,
	0xff000000, 0xff0000ff, 0xff00ff00, 0xff00ffff,
	0xffff0000, 0xffff00ff, 0xffffff00, 0xffffffff,
};
static unsigned int const mask_first[16] = {
	0xffffffff, 0xffffff00, 0xffff00ff, 0xffff0000,
	0xff00ffff, 0xff00ff00, 0xff0000ff, 0xff000000,
	0x00ffffff, 0x00ffff00, 0x00ff00ff, 0x00ff0000,
	0x0000ffff, 0x0000ff00, 0x000000ff, 0x00000000,
};
static unsigned int const double_mask_second[4] = {
	0x00000000, 0x0000ffff, 0xffff0000, 0xffffffff,
};
static unsigned int const double_mask_first[4] = {
	0xffffffff, 0xffff0000, 0x0000ffff, 0x00000000,
};

#define GET_BITS(value, width)                                                  \
	if (stream.count >= (width)) {                                          \
		value = stream.bits & (0xffffffff >> (32 - (width)));           \
		stream.bits >>= (width);                                        \
		stream.count -= (width);                                        \
	} else {                                                                \
		word = *stream.next;                                            \
		value = ((word << stream.count) | stream.bits) & (0xffffffff >> (32 - (width))); \
		stream.bits = word >> ((width) - stream.count);                 \
		stream.count += 32 - (width);                                   \
		stream.next++;                                                  \
	}

#define GET_BIT(value)                                                          \
	if (stream.count) {                                                     \
		value = stream.bits & 1;                                        \
		stream.bits >>= 1;                                              \
		stream.count--;                                                 \
	} else {                                                                \
		word = *stream.next++;                                          \
		stream.bits = word >> 1;                                        \
		stream.count = 31;                                              \
		value = word & 1;                                               \
	}

/* 8 rows of 8 bytes, two rows at a time: as the original, four dwords are loaded before the first of them is stored (it matters where source and target overlap) */
static __inline void copy_block(unsigned char *to, unsigned int to_step, unsigned char const *from, unsigned int from_step)
{
	unsigned int first, second, third, fourth;
	int pair;

	for (pair = 0; pair < 4; pair++) {
		first = ((unsigned int const *)from)[0];
		second = ((unsigned int const *)from)[1];
		third = ((unsigned int const *)(from + from_step))[0];
		fourth = ((unsigned int const *)(from + from_step))[1];
		from += from_step * 2;
		((unsigned int *)to)[0] = first;
		((unsigned int *)to)[1] = second;
		((unsigned int *)(to + to_step))[0] = third;
		((unsigned int *)(to + to_step))[1] = fourth;
		to += to_step * 2;
	}
}

/* the 8 pixels of a row from 4: every byte twice */
static __inline unsigned int double_pixels(unsigned short pair)
{
	unsigned int value;

	value = pair;
	return ((((value & 0xffffff00) << 8) | value) << 8) | (value & 0xff);
}

static __inline unsigned int spread_color(unsigned int color)
{
	color |= color << 8;
	color |= color << 16;
	return color;
}

/* one block of 64 bytes in the order of a scan pattern: runs of one colour or of single colours */
static __inline void read_pattern_block(unsigned char *block, struct bit_stream *stream_pointer, struct bundle *colors, struct bundle *runs)
{
	struct bit_stream stream;
	unsigned char const *scan;
	unsigned int word, value, bit, i, count;
	unsigned char color;

	stream = *stream_pointer;
	GET_BITS(value, 4);
	scan = scan_patterns + value * 64;
	i = 0;
	do {
		GET_BIT(bit);
		if (bit) {
			color = *colors->read++;
			count = *runs->read++ + 1;
			do {
				block[scan[i++]] = color;
			} while (--count);
		} else {
			count = *runs->read++ + 1;
			do {
				block[scan[i++]] = *colors->read++;
			} while (--count);
		}
	} while ((int)i < 63);
	if (i == 63) {
		block[scan[63]] = *colors->read++;
	}
	*stream_pointer = stream;
}

unsigned char *expand_plane(unsigned char *to, unsigned char *old, unsigned int width, unsigned int height, unsigned int pitch, unsigned char *from, unsigned int key_frame,
	unsigned char *dirty, unsigned int plane, unsigned int *state, unsigned int open_flags)
{
	struct bit_stream stream;
	struct bundle block_types, sub_block_types, colors, patterns, x_motion, y_motion, intra_dc, inter_dc, runs;
	struct color_trees trees;
	unsigned char block[64];
	short coefficients[64];
	read_colors_function colors_reader;
	unsigned int dirty_step, column, y, left, row_advance, word, value, i, first, second, pattern;
	unsigned char *source, *row, *next_row;

	row_advance = pitch * 8 - width;
	column = 0;
	stream.bits = 0;
	stream.count = 0;
	colors_reader = read_colors;
	dirty_step = pitch / (16 / plane);
	stream.next = (unsigned int const *)from;
	stream.start = (unsigned int const *)from;
	if (!(open_flags & 0x8000)) {
		colors_reader = read_colors_old;
	}
	init_bundle((unsigned char *)state[0], &block_types, 0x200, width, 4, 1, 0);
	init_bundle((unsigned char *)state[1], &sub_block_types, 0x200, width >> 1, 4, 1, 0);
	init_bundle((unsigned char *)state[2], &colors, 0x200, width, 8, 0x40, 0);
	init_bundle((unsigned char *)state[3], &patterns, 0x200, width, 8, 8, 0);
	init_bundle((unsigned char *)state[4], &x_motion, 0x200, width, 5, 1, 1);
	init_bundle((unsigned char *)state[5], &y_motion, 0x200, width, 5, 1, 1);
	init_bundle((unsigned char *)state[6], &intra_dc, 0x200, width, 0xb, 1, 0);
	init_bundle((unsigned char *)state[7], &inter_dc, 0x200, width, 0xb, 1, 1);
	init_bundle((unsigned char *)state[8], &runs, 0x200, width, 4, 0x30, 0);
	open_bundle(&block_types, &stream);
	open_bundle(&sub_block_types, &stream);
	read_color_trees(&colors, &stream, &trees);
	open_bundle(&patterns, &stream);
	open_bundle(&x_motion, &stream);
	open_bundle(&y_motion, &stream);
	open_bundle(&runs, &stream);

	for (y = 0; y < height; y += 8) {
		read_block_types(&block_types, &stream);
		read_block_types(&sub_block_types, &stream);
		colors_reader(&colors, &stream, &trees);
		read_patterns(&patterns, &stream);
		read_motion_values(&x_motion, &stream);
		read_motion_values(&y_motion, &stream);
		read_dc_values(&intra_dc, &stream);
		read_dc_values(&inter_dc, &stream);
		read_runs(&runs, &stream);

		for (left = width; left; left -= 8) {
			switch (*block_types.read++) {
			case 0:                                                  /* unchanged */
				copy_block(to, pitch, old, pitch);
				break;
			case 1:                                                  /* a block of 16 x 16; the row of blocks below it is already written */
				if (!(y & 8)) {
					switch (*sub_block_types.read++) {
					case 3:
						read_pattern_block(block, &stream, &colors, &runs);
						row = to;
						next_row = to + pitch;
						for (i = 0; i < 8; i++) {
							unsigned short *pairs = (unsigned short *)(block + i * 8);
							unsigned int k;

							for (k = 0; k < 4; k++) {
								value = double_pixels(pairs[k]);
								((unsigned int *)row)[k] = value;
								((unsigned int *)next_row)[k] = value;
							}
							row = next_row + pitch;
							next_row = row + pitch;
						}
						break;
					case 5:
						coefficients[0] = *(short *)intra_dc.read;
						intra_dc.read += 2;
						read_coefficients(coefficients, &stream);
						GET_BITS(value, 4);
						put_scaled_block(to, pitch, coefficients, value);
						break;
					case 6:
						value = spread_color(*colors.read++);
						row = to;
						for (i = 0; i < 16; i++) {
							((unsigned int *)row)[0] = value;
							((unsigned int *)row)[1] = value;
							((unsigned int *)row)[2] = value;
							((unsigned int *)row)[3] = value;
							row += pitch;
						}
						break;
					case 8:
						first = spread_color(colors.read[0]);
						second = spread_color(colors.read[1]);
						colors.read += 2;
						row = to;
						next_row = to + pitch;
						for (i = 0; i < 8; i++) {
							unsigned int k;

							pattern = *patterns.read++;
							for (k = 0; k < 4; k++) {
								unsigned int two = (pattern >> (k * 2)) & 3;

								value = (double_mask_first[two] & first) | (double_mask_second[two] & second);
								((unsigned int *)row)[k] = value;
								((unsigned int *)next_row)[k] = value;
							}
							row = next_row + pitch;
							next_row = row + pitch;
						}
						break;
					case 9:
						row = to;
						for (i = 0; i < 8; i++) {
							unsigned short *pairs = (unsigned short *)colors.read;
							unsigned int k;

							colors.read += 8;
							for (k = 0; k < 4; k++) {
								value = double_pixels(pairs[k]);
								((unsigned int *)row)[k] = value;
								((unsigned int *)(row + pitch))[k] = value;
							}
							row += pitch * 2;
						}
						break;
					}
				}
				to += 8;
				old += 8;
				left -= 8;
				dirty[column >> 1] = 1;
				column += plane;
				dirty[column >> 1] = 1;
				break;
			case 2:                                                  /* moved */
				dirty[column >> 1] = 1;
				source = old + (signed char)*y_motion.read++ * (int)pitch + (signed char)*x_motion.read++;
				copy_block(to, pitch, source, pitch);
				break;
			case 3:                                                  /* runs along a scan pattern */
				dirty[column >> 1] = 1;
				read_pattern_block(block, &stream, &colors, &runs);
				copy_block(to, pitch, block, 8);
				break;
			case 4:                                                  /* moved, with a residue */
				dirty[column >> 1] = 1;
				source = old + (signed char)*y_motion.read++ * (int)pitch + (signed char)*x_motion.read++;
				copy_block(block, 8, source, pitch);
				GET_BITS(value, 7);
				add_residue(to, pitch, &stream, value, block);
				break;
			case 5:                                                  /* transformed */
				dirty[column >> 1] = 1;
				coefficients[0] = *(short *)intra_dc.read;
				intra_dc.read += 2;
				read_coefficients(coefficients, &stream);
				GET_BITS(value, 4);
				put_block(to, pitch, coefficients, value);
				break;
			case 6:                                                  /* one colour */
				dirty[column >> 1] = 1;
				value = spread_color(*colors.read++);
				row = to;
				for (i = 0; i < 8; i++) {
					((unsigned int *)row)[0] = value;
					((unsigned int *)row)[1] = value;
					row += pitch;
				}
				break;
			case 7:                                                  /* moved, with a transformed difference */
				dirty[column >> 1] = 1;
				source = old + (signed char)*y_motion.read++ * (int)pitch + (signed char)*x_motion.read++;
				copy_block(block, 8, source, pitch);
				coefficients[0] = *(short *)inter_dc.read;
				inter_dc.read += 2;
				read_coefficients(coefficients, &stream);
				GET_BITS(value, 4);
				add_block(to, pitch, coefficients, value, block);
				break;
			case 8:                                                  /* two colours, one bit for each pixel */
				first = spread_color(colors.read[0]);
				second = spread_color(colors.read[1]);
				colors.read += 2;
				dirty[column >> 1] = 1;
				row = to;
				for (i = 0; i < 8; i++) {
					pattern = *patterns.read++;
					((unsigned int *)row)[0] = (mask_second[pattern & 0xf] & second) | (mask_first[pattern & 0xf] & first);
					((unsigned int *)row)[1] = (mask_second[pattern >> 4] & second) | (mask_first[pattern >> 4] & first);
					row += pitch;
				}
				break;
			case 9:                                                  /* 64 pixels as they are */
				dirty[column >> 1] = 1;
				copy_block(to, pitch, colors.read, 8);
				colors.read += 64;
				break;
			}
			to += 8;
			old += 8;
			column += plane;
		}

		if (plane != 1 || (y & 8)) {
			dirty += dirty_step;
		}
		to += row_advance;
		old += row_advance;
		column = 0;
	}
	return (unsigned char *)stream.next;
}
