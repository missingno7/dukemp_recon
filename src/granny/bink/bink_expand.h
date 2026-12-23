/* The bit stream and the bundles of values of the video decompression (expand.c, bink_read.c). All names are ours. */
#ifndef BINK_EXPAND_H
#define BINK_EXPAND_H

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

/* The readers copy the stream to a local input. The next width bits, the lowest first: */
#define GET_BITS(value, width)                                                  \
	if (input.count >= (width)) {                                           \
		value = input.bits & (0xffffffff >> (32 - (width)));            \
		input.bits >>= (width);                                         \
		input.count -= (width);                                         \
	} else {                                                                \
		unsigned int word = *input.next;                                \
		value = ((word << input.count) | input.bits) & (0xffffffff >> (32 - (width))); \
		input.bits = word >> ((width) - input.count);                   \
		input.count += 32 - (width);                                    \
		input.next++;                                                   \
	}

#define GET_BIT(value)                                                          \
	if (input.count) {                                                      \
		value = input.bits & 1;                                         \
		input.bits >>= 1;                                               \
		input.count--;                                                  \
	} else {                                                                \
		unsigned int word = *input.next++;                              \
		input.bits = word >> 1;                                         \
		input.count = 31;                                               \
		value = word & 1;                                               \
	}

/* one symbol of a code: the next max_bits bits select an entry, its low half is the index of the symbol, its high half the bits used */
#define GET_SYMBOL(symbol, codes, max_bits, symbols)                            \
	if (input.count >= (max_bits)) {                                        \
		unsigned int code = (codes)[input.bits & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		code >>= 4;                                                     \
		input.bits >>= code;                                            \
		input.count -= code;                                            \
	} else {                                                                \
		unsigned int word = *input.next;                                \
		unsigned int code = (codes)[((word << input.count) | input.bits) & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		code >>= 4;                                                     \
		if (input.count >= code) {                                      \
			input.bits >>= code;                                    \
			input.count -= code;                                    \
		} else {                                                        \
			input.bits = word >> (code - input.count);              \
			input.count += 32 - code;                               \
			input.next++;                                           \
		}                                                               \
	}

#endif
