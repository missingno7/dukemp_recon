/* granny.dll 0x43830: the expansion of one plane of a frame of the video decompression. All names are ours. */
#include <string.h>

#include "granny/bink/bink_expand.h"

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
void __stdcall read_coefficients(short *coefficients, struct bit_stream *stream);                              /* 0x48c90 */
void __stdcall add_residue(unsigned char *to, unsigned int pitch, struct bit_stream *stream, unsigned int masks, unsigned char *predicted);  /* 0x49ba0 */
void __stdcall put_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer);  /* 0x4a2a0 */
void __stdcall put_scaled_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer);  /* 0x4a2d0 */
void __stdcall add_block(unsigned char *to, unsigned int pitch, short *coefficients, unsigned int quantizer, unsigned char *predicted);  /* 0x4a770 */

/* 16 orders of the 64 pixels of a block. In the original 8 bytes of zero stand behind them, as behind codes_15 in expand.c; nothing reads them. */
static unsigned char const scan_patterns[1032] = {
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

/* The copies of 8 x 8 blocks are inline assembler, as in the original. */

/* 4 pixels from 2: every byte twice */
static __inline unsigned int double_pixels(unsigned short pair)
{
	unsigned int value;

	value = pair;
	return ((((value & 0xffffff00) << 8) | value) << 8) | (value & 0xff);
}

/* 64 pixels in the order of a scan pattern: runs of one colour or of single colours */
#define READ_PATTERN_BLOCK                                                      \
	i = 0;                                                                  \
	do {                                                                    \
		GET_BIT(value);                                                 \
		if (value) {                                                    \
			color = *colors.read++;                                 \
			count = *runs.read++ + 1;                               \
			while (count--) {                                       \
				block[scan[i++]] = color;                       \
			}                                                       \
		} else {                                                        \
			count = *runs.read++ + 1;                               \
			while (count--) {                                       \
				block[scan[i++]] = *colors.read++;              \
			}                                                       \
		}                                                               \
	} while (i < 63);                                                       \
	if (i == 63) {                                                          \
		block[scan[63]] = *colors.read++;                               \
	}

#define FILL_ROW(to, value)                                                     \
	((unsigned int *)(to))[0] = value;                                      \
	((unsigned int *)(to))[1] = value

#define FILL_WIDE_ROW(to, value)                                                \
	((unsigned int *)(to))[0] = value;                                      \
	((unsigned int *)(to))[1] = value;                                      \
	((unsigned int *)(to))[2] = value;                                      \
	((unsigned int *)(to))[3] = value

/* 8 pixels of two colours: a clear bit of the pattern takes the first */
#define PATTERN_ROW(to)                                                         \
	((unsigned int *)(to))[0] = (mask_second[pattern & 0xf] & second) | (mask_first[pattern & 0xf] & first); \
	((unsigned int *)(to))[1] = (mask_second[pattern >> 4] & second) | (mask_first[pattern >> 4] & first)

/* the same with doubled pixels, 4 pixels of two rows */
#define DOUBLE_PATTERN(k, two)                                                  \
	value = (double_mask_second[two] & second) | (double_mask_first[two] & first); \
	((unsigned int *)row)[k] = value;                                       \
	((unsigned int *)next_row)[k] = value

#define DOUBLE_PAIR(k)                                                          \
	value = double_pixels(pairs[k]);                                        \
	((unsigned int *)row)[k] = value;                                       \
	((unsigned int *)next_row)[k] = value

unsigned char *expand_plane(unsigned char *to, unsigned char *old, unsigned int width, unsigned int height, unsigned int pitch, unsigned char *from, unsigned int key_frame,
	unsigned char *dirty, unsigned int plane, unsigned int *state, unsigned int open_flags)
{
	struct bit_stream input;
	struct bundle block_types, sub_block_types, colors, patterns, x_motion, y_motion, intra_dc, inter_dc, runs;
	struct color_trees trees;
	unsigned char block[64];
	short coefficients[64];
	read_colors_function colors_reader;
	unsigned int dirty_step, column, y, left, row_advance;
	unsigned char *dest, *previous, *row_dirty;

	row_advance = pitch * 8 - width;
	dest = to;
	row_dirty = dirty;
	previous = old;
	column = 0;
	dirty_step = pitch / (16 / plane);
	input.count = 0;
	input.bits = 0;
	colors_reader = read_colors;
	input.start = (unsigned int const *)from;
	input.next = (unsigned int const *)from;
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
	open_bundle(&block_types, &input);
	open_bundle(&sub_block_types, &input);
	read_color_trees(&colors, &input, &trees);
	open_bundle(&patterns, &input);
	open_bundle(&x_motion, &input);
	open_bundle(&y_motion, &input);
	open_bundle(&runs, &input);

	for (y = 0; y < height; y += 8) {
		read_block_types(&block_types, &input);
		read_block_types(&sub_block_types, &input);
		colors_reader(&colors, &input, &trees);
		read_patterns(&patterns, &input);
		read_motion_values(&x_motion, &input);
		read_motion_values(&y_motion, &input);
		read_dc_values(&intra_dc, &input);
		read_dc_values(&inter_dc, &input);
		read_runs(&runs, &input);

		for (left = width; left; left -= 8) {
			switch (*block_types.read++) {
			case 0: {                                                /* unchanged */
				unsigned char *source;

				source = previous;
				__asm {
					push esi
					push edi
					push ebp
					push ebx
					mov esi, source
					mov edi, dest
					mov ebp, pitch
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					pop ebx
					pop ebp
					pop edi
					pop esi
				}
				break;
			}
			case 3: {                                                /* runs along a scan pattern */
				unsigned int value, count;
				int i;
				unsigned char const *scan;
				unsigned char color;

				GET_BITS(value, 4);
				scan = scan_patterns + value * 64;
				row_dirty[column >> 1] = 1;
				READ_PATTERN_BLOCK;
				__asm {
					push esi
					push edi
					push ebx
					mov edi, dest
					mov esi, pitch
					mov eax, dword ptr block[0]
					mov ebx, dword ptr block[4]
					mov ecx, dword ptr block[8]
					mov edx, dword ptr block[12]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + esi], ecx
					mov [edi + esi + 4], edx
					lea edi, [edi + esi * 2]
					mov eax, dword ptr block[16]
					mov ebx, dword ptr block[20]
					mov ecx, dword ptr block[24]
					mov edx, dword ptr block[28]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + esi], ecx
					mov [edi + esi + 4], edx
					lea edi, [edi + esi * 2]
					mov eax, dword ptr block[32]
					mov ebx, dword ptr block[36]
					mov ecx, dword ptr block[40]
					mov edx, dword ptr block[44]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + esi], ecx
					mov [edi + esi + 4], edx
					lea edi, [edi + esi * 2]
					mov eax, dword ptr block[48]
					mov ebx, dword ptr block[52]
					mov ecx, dword ptr block[56]
					mov edx, dword ptr block[60]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + esi], ecx
					mov [edi + esi + 4], edx
					pop ebx
					pop edi
					pop esi
				}
				break;
			}
			case 5: {                                                /* transformed */
				unsigned int value;

				row_dirty[column >> 1] = 1;
				coefficients[0] = *(short *)intra_dc.read;
				intra_dc.read += 2;
				read_coefficients(coefficients, &input);
				GET_BITS(value, 4);
				put_block(dest, pitch, coefficients, value);
				break;
			}
			case 4: {                                                /* moved, with a residue */
				unsigned int value;
				unsigned char *source;

				row_dirty[column >> 1] = 1;
				source = previous + (signed char)*y_motion.read * (int)pitch + (signed char)*x_motion.read;
				x_motion.read++;
				y_motion.read++;
				__asm {
					push esi
					push edi
					push ebx
					mov esi, source
					mov edi, pitch
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[0], eax
					mov dword ptr block[4], ebx
					mov dword ptr block[8], ecx
					mov dword ptr block[12], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[16], eax
					mov dword ptr block[20], ebx
					mov dword ptr block[24], ecx
					mov dword ptr block[28], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[32], eax
					mov dword ptr block[36], ebx
					mov dword ptr block[40], ecx
					mov dword ptr block[44], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					mov dword ptr block[48], eax
					mov dword ptr block[52], ebx
					mov dword ptr block[56], ecx
					mov dword ptr block[60], edx
					pop ebx
					pop edi
					pop esi
				}
				GET_BITS(value, 7);
				add_residue(dest, pitch, &input, value, block);
				break;
			}
			case 7: {                                                /* moved, with a transformed difference */
				unsigned int value;
				unsigned char *source;

				row_dirty[column >> 1] = 1;
				source = previous + (signed char)*y_motion.read * (int)pitch + (signed char)*x_motion.read;
				x_motion.read++;
				y_motion.read++;
				__asm {
					push esi
					push edi
					push ebx
					mov esi, source
					mov edi, pitch
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[0], eax
					mov dword ptr block[4], ebx
					mov dword ptr block[8], ecx
					mov dword ptr block[12], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[16], eax
					mov dword ptr block[20], ebx
					mov dword ptr block[24], ecx
					mov dword ptr block[28], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					lea esi, [esi + edi * 2]
					mov dword ptr block[32], eax
					mov dword ptr block[36], ebx
					mov dword ptr block[40], ecx
					mov dword ptr block[44], edx
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + edi]
					mov edx, [esi + edi + 4]
					mov dword ptr block[48], eax
					mov dword ptr block[52], ebx
					mov dword ptr block[56], ecx
					mov dword ptr block[60], edx
					pop ebx
					pop edi
					pop esi
				}
				coefficients[0] = *(short *)inter_dc.read;
				inter_dc.read += 2;
				read_coefficients(coefficients, &input);
				GET_BITS(value, 4);
				add_block(dest, pitch, coefficients, value, block);
				break;
			}
			case 6: {                                                /* one colour */
				unsigned int value;
				unsigned char *row, *next_row;

				value = *colors.read++;
				row_dirty[column >> 1] = 1;
				value |= value << 8;
				value |= value << 16;
				row = dest;
				next_row = row + pitch;
				FILL_ROW(row, value);
				row = next_row + pitch;
				FILL_ROW(next_row, value);
				next_row = row + pitch;
				FILL_ROW(row, value);
				row = next_row + pitch;
				FILL_ROW(next_row, value);
				next_row = row + pitch;
				FILL_ROW(row, value);
				row = next_row + pitch;
				FILL_ROW(next_row, value);
				next_row = row + pitch;
				FILL_ROW(row, value);
				FILL_ROW(next_row, value);
				break;
			}
			case 8: {                                                /* two colours, one bit for each pixel */
				unsigned int first, second, pattern;
				unsigned char *row, *next_row;

				first = *colors.read++;
				second = *colors.read++;
				row_dirty[column >> 1] = 1;
				first |= first << 8;
				first |= first << 16;
				second |= second << 8;
				second |= second << 16;
				row = dest;
				pattern = *patterns.read++;
				next_row = row + pitch;
				PATTERN_ROW(row);
				pattern = *patterns.read++;
				row = next_row + pitch;
				PATTERN_ROW(next_row);
				pattern = *patterns.read++;
				next_row = row + pitch;
				PATTERN_ROW(row);
				pattern = *patterns.read++;
				row = next_row + pitch;
				PATTERN_ROW(next_row);
				pattern = *patterns.read++;
				next_row = row + pitch;
				PATTERN_ROW(row);
				pattern = *patterns.read++;
				row = next_row + pitch;
				PATTERN_ROW(next_row);
				pattern = *patterns.read++;
				next_row = row + pitch;
				PATTERN_ROW(row);
				pattern = *patterns.read++;
				PATTERN_ROW(next_row);
				break;
			}
			case 2: {                                                /* moved */
				unsigned char *source;

				row_dirty[column >> 1] = 1;
				source = previous + (signed char)*y_motion.read * (int)pitch + (signed char)*x_motion.read;
				x_motion.read++;
				y_motion.read++;
				__asm {
					push esi
					push edi
					push ebp
					push ebx
					mov esi, source
					mov edi, dest
					mov ebp, pitch
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					lea esi, [esi + ebp * 2]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + ebp]
					mov edx, [esi + ebp + 4]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					pop ebx
					pop ebp
					pop edi
					pop esi
				}
				break;
			}
			case 9:                                                  /* 64 pixels as they are */
				row_dirty[column >> 1] = 1;
				__asm {
					push esi
					push edi
					push ebp
					push ebx
					mov esi, colors.read
					mov edi, dest
					mov ebp, pitch
					mov eax, [esi]
					mov ebx, [esi + 4]
					mov ecx, [esi + 8]
					mov edx, [esi + 12]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi + 16]
					mov ebx, [esi + 20]
					mov ecx, [esi + 24]
					mov edx, [esi + 28]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi + 32]
					mov ebx, [esi + 36]
					mov ecx, [esi + 40]
					mov edx, [esi + 44]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					lea edi, [edi + ebp * 2]
					mov eax, [esi + 48]
					mov ebx, [esi + 52]
					mov ecx, [esi + 56]
					mov edx, [esi + 60]
					mov [edi], eax
					mov [edi + 4], ebx
					mov [edi + ebp], ecx
					mov [edi + ebp + 4], edx
					pop ebx
					pop ebp
					pop edi
					pop esi
				}
				colors.read += 64;
				break;
			case 1:                                                  /* a block of 16 x 16; the row of blocks below it is already written */
				if (!(y & 8)) {
					switch (*sub_block_types.read++) {
					case 6: {
						unsigned int value;
						int i;
						unsigned char *row, *next_row;

						value = *colors.read++;
						value |= value << 8;
						value |= value << 16;
						row = dest;
						next_row = row + pitch;
						FILL_WIDE_ROW(row, value);
						for (i = 7; i; i--) {
							row = next_row + pitch;
							FILL_WIDE_ROW(next_row, value);
							next_row = row + pitch;
							FILL_WIDE_ROW(row, value);
						}
						FILL_WIDE_ROW(next_row, value);
						break;
					}
					case 8: {
						unsigned int value, second, first, pattern;
						int i;
						unsigned char *row, *next_row;

						first = *colors.read++;
						second = *colors.read++;
						first |= first << 8;
						second |= second << 8;
						first |= first << 16;
						second |= second << 16;
						row = dest;
						next_row = row + pitch;
						for (i = 8; i; i--) {
							pattern = *patterns.read++;
							DOUBLE_PATTERN(0, pattern & 3);
							DOUBLE_PATTERN(1, (pattern >> 2) & 3);
							DOUBLE_PATTERN(2, (pattern >> 4) & 3);
							DOUBLE_PATTERN(3, pattern >> 6);
							row = next_row + pitch;
							next_row = row + pitch;
						}
						break;
					}
					case 3: {
						unsigned int value, count;
						int i;
						unsigned char *row, *next_row;
						unsigned short *pairs;
						unsigned char const *scan;
						unsigned char color;

						GET_BITS(value, 4);
						scan = scan_patterns + value * 64;
						READ_PATTERN_BLOCK;
						row = dest;
						next_row = row + pitch;
						pairs = (unsigned short *)block;
						for (i = 8; i; i--) {
							DOUBLE_PAIR(0);
							DOUBLE_PAIR(1);
							DOUBLE_PAIR(2);
							DOUBLE_PAIR(3);
							pairs += 4;
							row = next_row + pitch;
							next_row = row + pitch;
						}
						break;
					}
					case 5: {
						unsigned int value;

						coefficients[0] = *(short *)intra_dc.read;
						intra_dc.read += 2;
						read_coefficients(coefficients, &input);
						GET_BITS(value, 4);
						put_scaled_block(dest, pitch, coefficients, value);
						break;
					}
					case 9: {
						unsigned int value;
						int i;
						unsigned char *row, *next_row;
						unsigned short *pairs;

						row = dest;
						for (i = 8; i; i--) {
							next_row = row + pitch;
							pairs = (unsigned short *)colors.read;
							DOUBLE_PAIR(0);
							DOUBLE_PAIR(1);
							DOUBLE_PAIR(2);
							DOUBLE_PAIR(3);
							colors.read += 8;
							row += pitch * 2;
						}
						break;
					}
					}
				}
				dest += 8;
				previous += 8;
				left -= 8;
				row_dirty[column >> 1] = 1;
				column += plane;
				row_dirty[column >> 1] = 1;
				break;
			}
			column += plane;
			dest += 8;
			previous += 8;
		}

		if (plane == 1) {
			if (y & 8) {
				row_dirty += dirty_step;
			}
		} else {
			row_dirty += dirty_step;
		}
		column = 0;
		dest += row_advance;
		previous += row_advance;
	}
	return (unsigned char *)input.next;
}
