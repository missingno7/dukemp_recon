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

#endif
