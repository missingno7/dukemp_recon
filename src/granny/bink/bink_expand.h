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

/* The readers copy the stream to a local stream_copy and have a local word. The next width bits, the lowest first: */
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

/* one symbol of a code (local code): the next max_bits bits select an entry, its low half is the index of the symbol, its high half the bits used */
#define GET_SYMBOL(symbol, codes, max_bits, symbols)                            \
	if (stream_copy.count >= (max_bits)) {                                  \
		code = (codes)[stream_copy.bits & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		code >>= 4;                                                     \
		stream_copy.bits >>= code;                                      \
		stream_copy.count -= code;                                      \
	} else {                                                                \
		word = *stream_copy.next;                                       \
		code = (codes)[((word << stream_copy.count) | stream_copy.bits) & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		code >>= 4;                                                     \
		if (stream_copy.count >= code) {                                \
			stream_copy.bits >>= code;                              \
			stream_copy.count -= code;                              \
		} else {                                                        \
			stream_copy.bits = word >> (code - stream_copy.count);  \
			stream_copy.count += 32 - code;                         \
			stream_copy.next++;                                     \
		}                                                               \
	}

#endif
