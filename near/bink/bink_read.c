/* granny.dll 0x454b0-0x46400: the readers of the other bundles of values of the video decompression (see src/granny/bink/expand.c). All names are ours.
   NOT strict: 0x454b0, 0x457a0, 0x45a80, 0x45c80, 0x45e70 differ in register choice and scheduling (their code is complete, read statement by statement
   from the machine code of this DLL). 0x460d0 holds inline assembly of the original (cld, rep stosd, rep stosw inside a function with a frame pointer,
   the count saved in bl; VC6 makes none of this), which has no entry in config/assembly.json yet; also complete. */
#include <string.h>
#include "granny/bink/bink_expand.h"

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

/* one symbol of a code: the next max_bits bits select an entry, its low half is the index of the symbol, its high half the bits used */
#define GET_SYMBOL(symbol, codes, max_bits, symbols)                            \
	if (stream_copy.count >= (max_bits)) {                                  \
		code = (codes)[stream_copy.bits & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		length = code >> 4;                                             \
		stream_copy.bits >>= length;                                    \
		stream_copy.count -= length;                                    \
	} else {                                                                \
		word = *stream_copy.next;                                       \
		code = (codes)[((word << stream_copy.count) | stream_copy.bits) & (0xffffffff >> (32 - (max_bits)))]; \
		symbol = (symbols)[code & 0xf];                                 \
		length = code >> 4;                                             \
		if (stream_copy.count >= length) {                              \
			stream_copy.bits >>= length;                            \
			stream_copy.count -= length;                            \
		} else {                                                        \
			stream_copy.bits = word >> (length - stream_copy.count); \
			stream_copy.count += 32 - length;                       \
			stream_copy.next++;                                     \
		}                                                               \
	}

void read_colors(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors)
{
	struct bit_stream stream_copy;
	unsigned int word, code, length, bit, last, max_bits;
	unsigned char const *codes;
	unsigned char *to, *start;
	unsigned char high, low, color;
	int count;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			start = bundle->data;
			bundle->read = start;
			to = start;
			bundle->end = bundle->data + count;
			codes = bundle->codes;
			max_bits = bundle->code_bits;
			last = colors->last;
			GET_BIT(bit);
			if (bit) {
				count = -20 - count;
			}
			do {
				GET_SYMBOL(high, colors->codes[last], colors->code_bits[last], colors->symbols[last]);
				last = high;
				GET_SYMBOL(low, codes, max_bits, bundle->symbols);
				color = (high << 4) | low;
				if (color & 0x80) {
					color = -(color & 0x7f);
				} else {
					color &= 0x7f;
				}
				color += 0x80;
				*to++ = color;
			} while (--count > 0);
			if (count < -22) {
				memset(start, *start, -21 - count);
			}
			colors->last = last;
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}

void read_colors_old(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors)
{
	struct bit_stream stream_copy;
	unsigned int word, code, length, bit, last, max_bits;
	unsigned char const *codes;
	unsigned char *to, *start;
	unsigned char high, low, color;
	int count;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			start = bundle->data;
			bundle->read = start;
			to = start;
			bundle->end = bundle->data + count;
			codes = bundle->codes;
			max_bits = bundle->code_bits;
			last = colors->last;
			GET_BIT(bit);
			if (bit) {
				count = -20 - count;
			}
			do {
				GET_SYMBOL(high, colors->codes[last], colors->code_bits[last], colors->symbols[last]);
				last = high;
				GET_SYMBOL(low, codes, max_bits, bundle->symbols);
				color = (high << 4) | low;
				*to++ = color;
			} while (--count > 0);
			if (count < -22) {
				memset(start, *start, -21 - count);
			}
			colors->last = last;
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}

void read_runs(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, code, length, bit, max_bits, count;
	unsigned char const *codes;
	unsigned char *to;
	unsigned int symbol;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			to = bundle->data;
			bundle->read = to;
			bundle->end = bundle->data + count;
			GET_BIT(bit);
			if (!bit) {
				max_bits = bundle->code_bits;
				codes = bundle->codes;
				do {
					GET_SYMBOL(symbol, codes, max_bits, bundle->symbols);
					*to++ = symbol;
				} while (--count);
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

void read_patterns(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, code, length, count;
	unsigned char const *codes;
	unsigned char *to;
	unsigned int low, high;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			to = bundle->data;
			bundle->read = to;
			bundle->end = bundle->data + count;
			codes = bundle->codes;
			do {
				GET_SYMBOL(low, codes, bundle->code_bits, bundle->symbols);
				GET_SYMBOL(high, codes, bundle->code_bits, bundle->symbols);
				*to++ = (high << 4) | low;
			} while (--count);
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}

void read_motion_values(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, code, length, bit, max_bits, count;
	unsigned char const *codes;
	signed char *to;
	signed char value;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			to = (signed char *)bundle->data;
			bundle->read = (unsigned char *)to;
			bundle->end = bundle->data + count;
			GET_BIT(bit);
			if (!bit) {
				max_bits = bundle->code_bits;
				codes = bundle->codes;
				do {
					GET_SYMBOL(value, codes, max_bits, bundle->symbols);
					if (value) {
						GET_BIT(bit);
						if (bit) {
							value = -value;
						}
					}
					*to++ = value;
				} while (--count);
			} else {
				GET_BITS(value, 4);
				if (value) {
					GET_BIT(bit);
					if (bit) {
						value = -value;
					}
				}
				memset(to, value, count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}

static __inline void fill_words(short *to, short value, unsigned int count)
{
	__asm {
		mov edi, to
		mov ax, value
		mov ecx, count
		shl eax, 16
		cld
		mov ax, value
		mov bl, cl
		shr ecx, 1
		rep stosd
		mov cl, bl
		and cl, 1
		rep stosw
	}
}

/* 0x460d0: values of 16 bits, each the one before plus a difference; the differences come in runs of up to 8 with their own number of bits */
void read_dc_values(struct bundle *bundle, struct bit_stream *stream)
{
	unsigned int left;
	unsigned int width;
	unsigned int run;
	unsigned int word;
	unsigned int bit;
	struct bit_stream stream_copy;
	short value;
	unsigned int count;
	short delta;
	short *to;

	if (bundle->read == bundle->end) {
		stream_copy = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			to = (short *)bundle->data;
			if (bundle->sign_bit) {
				GET_BITS(value, bundle->element_bits - 1);
				if (value) {
					GET_BIT(bit);
					if (bit) {
						value = -value;
					}
				}
			} else {
				GET_BITS(value, bundle->element_bits);
			}
			*to++ = value;
			bundle->read = bundle->data;
			bundle->end = bundle->data + count * 2;
			if (--count) {
				do {
					run = 8;
					if (count <= 8) {
						run = count;
					}
					GET_BITS(width, 4);
					if (width) {
						for (left = run; left; left--) {
							GET_BITS(delta, width);
							if (delta) {
								GET_BIT(bit);
								if (bit) {
									delta = -delta;
								}
							}
							value += delta;
							*to++ = value;
						}
					} else {
						/* run * 2 values are written although only run are counted: what follows is overwritten by the next run */
						fill_words(to, value, run * 2);
						to += run;
					}
					count -= run;
				} while (count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = stream_copy;
	}
}
