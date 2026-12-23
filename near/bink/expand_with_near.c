/* NEAR MISS, complete bodies: expand_frame 0x436b0, init_bundle 0x44ba0, read_tree 0x44c70 (65 of 1152 bytes), merge_symbols 0x450f0 and read_block_types 0x45210 differ in register
   choice and scheduling; the other functions are strict in src/granny/bink/expand.c. */
/* granny.dll 0x435b0-0x454b0: the start of the video decompression of the Bink decoder: sizes of the buffers, one frame, and the reading of the bundles of values
   (a set of 16 symbols ordered by a code, then the values themselves). The planes themselves are expanded by 0x43830, which keeps a frame pointer and is not here:
   near/bink/expand_plane.c. All names are ours. */
#include <string.h>

struct bit_stream {                                              /* 0x10 bytes */
	unsigned int const *next;                                        /* 0x00 */
	unsigned int const *start;                                       /* 0x04 */
	unsigned int bits;                                               /* 0x08 */
	unsigned int count;                                              /* 0x0c, bits left in bits */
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

struct color_trees {                                             /* 0x184 bytes: a code for the high half of a colour byte, one for each value of the last high half */
	unsigned char symbols[16][16];                                   /* 0x000 */
	unsigned int code_bits[16];                                      /* 0x100 */
	unsigned char const *codes[16];                                  /* 0x140 */
	unsigned int last;                                               /* 0x180 */
};

unsigned char *expand_plane(unsigned char *to, unsigned char *old, unsigned int width, unsigned int height, unsigned int pitch, unsigned char *from, unsigned int key_frame,
	unsigned char *dirty, unsigned int plane, unsigned int *state, unsigned int open_flags);        /* 0x43830 */
unsigned int bundle_memory(unsigned int total, unsigned int width, unsigned int element_bits, unsigned int per_block);      /* 0x43670 */
void read_tree(struct bit_stream *stream, unsigned char const **codes, unsigned int *code_bits, unsigned char *symbols);    /* 0x44c70 */
void merge_symbols(struct bit_stream *stream, unsigned char *out, unsigned char *first, unsigned char *second, unsigned int count);      /* 0x450f0 */

static unsigned char const bit_lengths[129] = {
	0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4,
	5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	8,
};
static unsigned char const codes_0[16] = {
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
};
static unsigned char const codes_1[32] = {
	16, 65, 16, 82, 16, 83, 16, 84, 16, 85, 16, 86, 16, 87, 16, 88,
	16, 65, 16, 89, 16, 90, 16, 91, 16, 92, 16, 93, 16, 94, 16, 95,
};
static unsigned char const codes_2[32] = {
	32, 66, 33, 88, 32, 84, 33, 92, 32, 67, 33, 90, 32, 86, 33, 94,
	32, 66, 33, 89, 32, 85, 33, 93, 32, 67, 33, 91, 32, 87, 33, 95,
};
static unsigned char const codes_3[32] = {
	32, 67, 49, 88, 32, 69, 50, 92, 32, 68, 49, 90, 32, 86, 50, 94,
	32, 67, 49, 89, 32, 69, 50, 93, 32, 68, 49, 91, 32, 87, 50, 95,
};
static unsigned char const codes_4[32] = {
	48, 68, 50, 88, 49, 70, 51, 92, 48, 69, 50, 90, 49, 71, 51, 94,
	48, 68, 50, 89, 49, 70, 51, 93, 48, 69, 50, 91, 49, 71, 51, 95,
};
static unsigned char const codes_5[32] = {
	48, 70, 66, 74, 49, 72, 68, 92, 48, 71, 67, 75, 49, 73, 69, 94,
	48, 70, 66, 74, 49, 72, 68, 93, 48, 71, 67, 75, 49, 73, 69, 95,
};
static unsigned char const codes_6[32] = {
	32, 69, 65, 73, 32, 71, 67, 92, 32, 70, 66, 90, 32, 72, 68, 94,
	32, 69, 65, 73, 32, 71, 67, 93, 32, 70, 66, 91, 32, 72, 68, 95,
};
static unsigned char const codes_7[64] = {
	16, 49, 16, 83, 16, 50, 16, 104, 16, 49, 16, 85, 16, 50, 16, 108,
	16, 49, 16, 84, 16, 50, 16, 106, 16, 49, 16, 102, 16, 50, 16, 110,
	16, 49, 16, 83, 16, 50, 16, 105, 16, 49, 16, 85, 16, 50, 16, 109,
	16, 49, 16, 84, 16, 50, 16, 107, 16, 49, 16, 103, 16, 50, 16, 111,
};
static unsigned char const codes_8[64] = {
	16, 33, 16, 82, 16, 33, 16, 104, 16, 33, 16, 100, 16, 33, 16, 108,
	16, 33, 16, 83, 16, 33, 16, 106, 16, 33, 16, 102, 16, 33, 16, 110,
	16, 33, 16, 82, 16, 33, 16, 105, 16, 33, 16, 101, 16, 33, 16, 109,
	16, 33, 16, 83, 16, 33, 16, 107, 16, 33, 16, 103, 16, 33, 16, 111,
};
static unsigned char const codes_9[64] = {
	16, 49, 16, 84, 16, 66, 16, 104, 16, 49, 16, 86, 16, 67, 16, 108,
	16, 49, 16, 85, 16, 66, 16, 106, 16, 49, 16, 87, 16, 67, 16, 110,
	16, 49, 16, 84, 16, 66, 16, 105, 16, 49, 16, 86, 16, 67, 16, 109,
	16, 49, 16, 85, 16, 66, 16, 107, 16, 49, 16, 87, 16, 67, 16, 111,
};
static unsigned char const codes_10[64] = {
	32, 50, 33, 85, 32, 67, 33, 89, 32, 50, 33, 87, 32, 68, 33, 108,
	32, 50, 33, 86, 32, 67, 33, 106, 32, 50, 33, 88, 32, 68, 33, 110,
	32, 50, 33, 85, 32, 67, 33, 89, 32, 50, 33, 87, 32, 68, 33, 109,
	32, 50, 33, 86, 32, 67, 33, 107, 32, 50, 33, 88, 32, 68, 33, 111,
};
static unsigned char const codes_11[64] = {
	16, 65, 16, 85, 16, 67, 16, 89, 16, 66, 16, 87, 16, 68, 16, 108,
	16, 65, 16, 86, 16, 67, 16, 106, 16, 66, 16, 88, 16, 68, 16, 110,
	16, 65, 16, 85, 16, 67, 16, 89, 16, 66, 16, 87, 16, 68, 16, 109,
	16, 65, 16, 86, 16, 67, 16, 107, 16, 66, 16, 88, 16, 68, 16, 111,
};
static unsigned char const codes_12[64] = {
	32, 34, 33, 83, 32, 34, 33, 104, 32, 34, 33, 85, 32, 34, 33, 108,
	32, 34, 33, 84, 32, 34, 33, 106, 32, 34, 33, 102, 32, 34, 33, 110,
	32, 34, 33, 83, 32, 34, 33, 105, 32, 34, 33, 85, 32, 34, 33, 109,
	32, 34, 33, 84, 32, 34, 33, 107, 32, 34, 33, 103, 32, 34, 33, 111,
};
static unsigned char const codes_13[128] = {
	16, 49, 16, 51, 16, 50, 16, 100, 16, 49, 16, 51, 16, 50, 16, 120,
	16, 49, 16, 51, 16, 50, 16, 102, 16, 49, 16, 51, 16, 50, 16, 124,
	16, 49, 16, 51, 16, 50, 16, 101, 16, 49, 16, 51, 16, 50, 16, 122,
	16, 49, 16, 51, 16, 50, 16, 103, 16, 49, 16, 51, 16, 50, 16, 126,
	16, 49, 16, 51, 16, 50, 16, 100, 16, 49, 16, 51, 16, 50, 16, 121,
	16, 49, 16, 51, 16, 50, 16, 102, 16, 49, 16, 51, 16, 50, 16, 125,
	16, 49, 16, 51, 16, 50, 16, 101, 16, 49, 16, 51, 16, 50, 16, 123,
	16, 49, 16, 51, 16, 50, 16, 103, 16, 49, 16, 51, 16, 50, 16, 127,
};
static unsigned char const codes_14[128] = {
	16, 49, 16, 51, 16, 50, 16, 84, 16, 49, 16, 51, 16, 50, 16, 120,
	16, 49, 16, 51, 16, 50, 16, 101, 16, 49, 16, 51, 16, 50, 16, 124,
	16, 49, 16, 51, 16, 50, 16, 84, 16, 49, 16, 51, 16, 50, 16, 122,
	16, 49, 16, 51, 16, 50, 16, 118, 16, 49, 16, 51, 16, 50, 16, 126,
	16, 49, 16, 51, 16, 50, 16, 84, 16, 49, 16, 51, 16, 50, 16, 121,
	16, 49, 16, 51, 16, 50, 16, 101, 16, 49, 16, 51, 16, 50, 16, 125,
	16, 49, 16, 51, 16, 50, 16, 84, 16, 49, 16, 51, 16, 50, 16, 123,
	16, 49, 16, 51, 16, 50, 16, 119, 16, 49, 16, 51, 16, 50, 16, 127,
};
static unsigned char const codes_15[136] = {
	32, 50, 33, 52, 32, 51, 33, 101, 32, 50, 33, 52, 32, 51, 33, 105,
	32, 50, 33, 52, 32, 51, 33, 103, 32, 50, 33, 52, 32, 51, 33, 124,
	32, 50, 33, 52, 32, 51, 33, 102, 32, 50, 33, 52, 32, 51, 33, 122,
	32, 50, 33, 52, 32, 51, 33, 104, 32, 50, 33, 52, 32, 51, 33, 126,
	32, 50, 33, 52, 32, 51, 33, 101, 32, 50, 33, 52, 32, 51, 33, 105,
	32, 50, 33, 52, 32, 51, 33, 103, 32, 50, 33, 52, 32, 51, 33, 125,
	32, 50, 33, 52, 32, 51, 33, 102, 32, 50, 33, 52, 32, 51, 33, 123,
	32, 50, 33, 52, 32, 51, 33, 104, 32, 50, 33, 52, 32, 51, 33, 127,
};
static unsigned char const *code_tables[16] = {
	codes_0, codes_1, codes_2, codes_3, codes_4, codes_5, codes_6, codes_7, codes_8, codes_9, codes_10, codes_11, codes_12, codes_13, codes_14, codes_15};
static unsigned char const code_lengths[16] = {4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 7, 7, 7};
static unsigned char const run_lengths[4] = {4, 8, 12, 32};

void __stdcall expand_memory(unsigned int *sizes, unsigned int y_width)
{
	sizes[0] = bundle_memory(0x200, y_width, 4, 1);
	sizes[1] = bundle_memory(0x200, y_width >> 1, 4, 1);
	sizes[2] = bundle_memory(0x200, y_width, 8, 0x40);
	sizes[3] = bundle_memory(0x200, y_width, 8, 8);
	sizes[4] = bundle_memory(0x200, y_width, 5, 1);
	sizes[5] = bundle_memory(0x200, y_width, 5, 1);
	sizes[6] = bundle_memory(0x200, y_width, 0xb, 1);
	sizes[7] = bundle_memory(0x200, y_width, 0xb, 1);
	sizes[8] = bundle_memory(0x200, y_width, 4, 0x30);
}

unsigned int bundle_memory(unsigned int total, unsigned int width, unsigned int element_bits, unsigned int per_block)
{
	if (element_bits <= 8) {
		element_bits = 8;
	} else if (element_bits < 16) {
		element_bits = 16;
	}
	return ((((width >> 3) * element_bits * per_block) >> 3) + ((total * element_bits) >> 3) + 3) & ~3;
}

void __stdcall expand_frame(unsigned char *to_planes, unsigned char *old_planes, unsigned char *to_mask, unsigned char *old_mask, unsigned char *dirty,
	unsigned int width, unsigned int height, unsigned int y_width, unsigned int y_height, unsigned char *from, unsigned int key_frame,
	unsigned int *state, unsigned int open_flags, unsigned int video_flags)
{
	unsigned char *next;
	unsigned int size;

	if (video_flags & 0x100000) {
		if (open_flags & 0x100000) {
			expand_plane(to_mask, old_mask, (width + 7) & ~7, (height + 7) & ~7, y_width, from + 4, key_frame, dirty, 1, state, open_flags);
			from += *(unsigned int *)from;
		} else {
			from += *(unsigned int *)from;
		}
	}
	video_flags = open_flags & 0x8000;
	if (!video_flags) {
		from += 4;
	}
	next = expand_plane(to_planes, old_planes, (width + 7) & ~7, (height + 7) & ~7, y_width, from, key_frame, dirty, 1, state, open_flags);
	if (!video_flags) {
		next = from + *(unsigned int *)(from - 4) - 4;
	}
	if (!(open_flags & 0x20000)) {
		size = y_width * y_height;
		old_planes += size;
		to_planes += size;
		y_height >>= 1;
		width = (((width + 1) >> 1) + 7) & ~7;
		height = (((height + 1) >> 1) + 7) & ~7;
		y_width >>= 1;
		next = expand_plane(to_planes, old_planes, width, height, y_width, next, key_frame, dirty, 2, state, open_flags);
		size = y_width * y_height;
		expand_plane(to_planes + size, old_planes + size, width, height, y_width, next, key_frame, dirty, 2, state, open_flags);
	}
}

static __inline unsigned int bit_length(unsigned int value)
{
	if (value <= 0x80) {
		return bit_lengths[value];
	}
	if (value >= 0x800) {
		if (value >= 0x2000) {
			return value < 0x4000 ? 14 : 15;
		}
		return value < 0x1000 ? 12 : 13;
	}
	if (value >= 0x200) {
		return value < 0x400 ? 10 : 11;
	}
	return value < 0x100 ? 8 : 9;
}

void init_bundle(unsigned char *data, struct bundle *bundle, unsigned int total, unsigned int width, unsigned int element_bits, unsigned int per_block, int is_signed)
{
	unsigned int size;

	size = total + (width >> 3) * per_block;
	bundle->length_bits = bit_length(size - 1);
	bundle->read = 0;
	bundle->end = 0;
	bundle->element_bits = element_bits;
	if (is_signed) {
		bundle->sign_bit = 1 << (element_bits - 1);
		bundle->data = data;
	} else {
		bundle->sign_bit = 0;
		bundle->data = data;
	}
}

void open_bundle(struct bundle *bundle, struct bit_stream *stream)
{
	read_tree(stream, &bundle->codes, &bundle->code_bits, bundle->symbols);
}

#define GET_BITS(value, width)                                                  \
	if (stream_copy.count >= (width)) {                                     \
		value = stream_copy.bits & (0xffffffff >> (32 - (width)));      \
		stream_copy.bits >>= (width);                                   \
		stream_copy.count -= (width);                                   \
	} else {                                                                \
		word = *stream_copy.next;                                       \
		value = ((word << stream_copy.count) | stream_copy.bits) & (0xffffffff >> (32 - (width))); \
		stream_copy.bits = word >> ((width) - stream_copy.count);       \
		stream_copy.count += 32 - (width);                              \
		stream_copy.next++;                                             \
	}

#define GET_BIT(value)                                                          \
	if (stream_copy.count) {                                                \
		value = stream_copy.bits & 1;                                   \
		stream_copy.bits >>= 1;                                         \
		stream_copy.count--;                                            \
	} else {                                                                \
		word = *stream_copy.next++;                                     \
		stream_copy.bits = word >> 1;                                   \
		stream_copy.count = 31;                                         \
		value = word & 1;                                               \
	}

void read_tree(struct bit_stream *stream, unsigned char const **codes, unsigned int *code_bits, unsigned char *symbols)
{
	struct bit_stream stream_copy;
	unsigned int word, tree, bit, levels, mask, value, i, count;
	unsigned char pairs[16];
	unsigned char fours[16];
	unsigned char *to;

	stream_copy = *stream;
	GET_BITS(tree, 4);
	*codes = code_tables[tree];
	*code_bits = code_lengths[tree];
	if (tree == 0) {
		for (i = 0; i < 16; i++) {
			symbols[i] = (unsigned char)i;
		}
	} else {
		GET_BIT(bit);
		if (!bit) {
			GET_BITS(levels, 2);
			if (levels == 0) {
				for (i = 0; i < 16; i += 2) {
					GET_BIT(bit);
					if (bit) {
						symbols[i] = (unsigned char)(i + 1);
						symbols[i + 1] = (unsigned char)i;
					} else {
						symbols[i] = (unsigned char)i;
						symbols[i + 1] = (unsigned char)(i + 1);
					}
				}
			} else {
				for (i = 0; i < 16; i += 2) {
					GET_BIT(bit);
					if (bit) {
						pairs[i] = (unsigned char)(i + 1);
						pairs[i + 1] = (unsigned char)i;
					} else {
						pairs[i] = (unsigned char)i;
						pairs[i + 1] = (unsigned char)(i + 1);
					}
				}
				if (levels == 1) {
					merge_symbols(&stream_copy, symbols, pairs, pairs + 2, 2);
					merge_symbols(&stream_copy, symbols + 4, pairs + 4, pairs + 6, 2);
					merge_symbols(&stream_copy, symbols + 8, pairs + 8, pairs + 10, 2);
					merge_symbols(&stream_copy, symbols + 12, pairs + 12, pairs + 14, 2);
				} else {
					merge_symbols(&stream_copy, fours, pairs, pairs + 2, 2);
					merge_symbols(&stream_copy, fours + 4, pairs + 4, pairs + 6, 2);
					merge_symbols(&stream_copy, fours + 8, pairs + 8, pairs + 10, 2);
					merge_symbols(&stream_copy, fours + 12, pairs + 12, pairs + 14, 2);
					if (levels == 2) {
						merge_symbols(&stream_copy, symbols, fours, fours + 4, 4);
						merge_symbols(&stream_copy, symbols + 8, fours + 8, fours + 12, 4);
					} else {
						merge_symbols(&stream_copy, pairs, fours, fours + 4, 4);
						merge_symbols(&stream_copy, pairs + 8, fours + 8, fours + 12, 4);
						merge_symbols(&stream_copy, symbols, pairs, pairs + 8, 8);
					}
				}
			}
		} else {
			GET_BITS(levels, 3);
			mask = 0xffff;
			count = 0;
			do {
				GET_BITS(value, 4);
				mask &= ~(1 << value);
				symbols[count] = (unsigned char)value;
				count++;
			} while (count <= levels);
			to = symbols + levels;
			value = 0;
			do {
				if (mask & 1) {
					*++to = (unsigned char)value;
				}
				value++;
				mask >>= 1;
			} while (mask);
		}
	}
	*stream = stream_copy;
}

void merge_symbols(struct bit_stream *stream, unsigned char *out, unsigned char *first, unsigned char *second, unsigned int count)
{
	unsigned int word, bit, left;

	left = count;
	do {
		if (stream->count) {
			bit = stream->bits & 1;
			stream->bits >>= 1;
			stream->count--;
		} else {
			word = *stream->next++;
			stream->bits = word >> 1;
			stream->count = 31;
			bit = word & 1;
		}
		if (bit) {
			*out++ = *second++;
			left--;
		} else {
			*out++ = *first++;
			count--;
		}
	} while (count && left);
	if (count) {
		do {
			*out++ = *first++;
		} while (--count);
	} else {
		while (left) {
			*out++ = *second++;
			left--;
		}
	}
}

void read_color_trees(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors)
{
	int i;

	for (i = 0; i < 16; i++) {
		read_tree(stream, &colors->codes[i], &colors->code_bits[i], colors->symbols[i]);
	}
	read_tree(stream, &bundle->codes, &bundle->code_bits, bundle->symbols);
	colors->last = 0;
}

void read_block_types(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, count, bit, value, code, length;
	unsigned char *to;
	unsigned char symbol, last;
	unsigned int max_bits;
	unsigned char const *codes;

	if (bundle->read == bundle->end) {
		length = bundle->length_bits;
		stream_copy = *stream;
		GET_BITS(count, length);
		if (count) {
			to = bundle->data;
			bundle->read = to;
			bundle->end = to + count;
			GET_BIT(bit);
			if (!bit) {
				max_bits = (unsigned char)bundle->code_bits;
				codes = bundle->codes;
				last = 0;
				do {
					if (stream_copy.count >= max_bits) {
						code = codes[stream_copy.bits & (0xffffffff >> (32 - max_bits))];
						symbol = bundle->symbols[code & 0xf];
						length = code >> 4;
						stream_copy.bits >>= length;
						stream_copy.count -= length;
					} else {
						word = *stream_copy.next;
						code = codes[((word << stream_copy.count) | stream_copy.bits) & (0xffffffff >> (32 - max_bits))];
						symbol = bundle->symbols[code & 0xf];
						length = code >> 4;
						if (stream_copy.count >= length) {
							stream_copy.bits >>= length;
							stream_copy.count -= length;
						} else {
							stream_copy.bits = word >> (length - stream_copy.count);
							stream_copy.count += 32 - length;
							stream_copy.next++;
						}
					}
					if (symbol < 12) {
						*to++ = symbol;
						count--;
						last = symbol;
					} else {
						value = last;
						value |= value << 8;
						value |= value << 16;
						symbol = run_lengths[symbol - 12];
						count -= symbol;
						do {
							*(unsigned int *)to = value;
							to += 4;
							symbol -= 4;
						} while (symbol);
					}
				} while (count);
			} else {
				GET_BITS(symbol, 4);
				memset(to, symbol, count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}
