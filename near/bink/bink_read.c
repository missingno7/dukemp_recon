/* For the port only: src/granny/bink/bink_read.c before read_dc_values 0x460d0 got the inline assembler of the original for the filling with words; the same in C. Taken by port/drafts.json. */
/* granny.dll 0x454b0-0x46400: the readers of the other bundles of values of the video decompression (see expand.c). All names are ours. */
#include <string.h>
#include "granny/bink/bink_expand.h"

void read_colors(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors)
{
	struct bit_stream input;
	unsigned int bit, max_bits, last;
	unsigned char const *codes;
	unsigned char *to;
	unsigned char high, low, color;
	int value;
	int count;

	if (bundle->read == bundle->end) {
		input = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			bundle->read = bundle->data;
			bundle->end = bundle->data + count;
			max_bits = bundle->code_bits;
			to = bundle->data;
			codes = bundle->codes;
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
					value = -(color & 0x7f);
				} else {
					value = color & 0x7f;
				}
				*to++ = value + 0x80;
			} while (--count > 0);
			if (count < -22) {
				memset(bundle->read, *bundle->read, -21 - count);
			}
			colors->last = last;
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}

void read_colors_old(struct bundle *bundle, struct bit_stream *stream, struct color_trees *colors)
{
	struct bit_stream input;
	unsigned int bit, max_bits, last;
	unsigned char const *codes;
	unsigned char *to;
	unsigned char high, low;
	int count;

	if (bundle->read == bundle->end) {
		input = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			bundle->read = bundle->data;
			bundle->end = bundle->data + count;
			max_bits = bundle->code_bits;
			to = bundle->data;
			codes = bundle->codes;
			last = colors->last;
			GET_BIT(bit);
			if (bit) {
				count = -20 - count;
			}
			do {
				GET_SYMBOL(high, colors->codes[last], colors->code_bits[last], colors->symbols[last]);
				last = high;
				GET_SYMBOL(low, codes, max_bits, bundle->symbols);
				*to++ = (high << 4) | low;
			} while (--count > 0);
			if (count < -22) {
				memset(bundle->read, *bundle->read, -21 - count);
			}
			colors->last = last;
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}

void read_runs(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream input;
	unsigned int bit, max_bits, count, left, value;
	unsigned char const *codes;
	unsigned char *to;

	if (bundle->read == bundle->end) {
		input = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			bundle->read = bundle->data;
			to = bundle->data;
			bundle->end = bundle->data + count;
			GET_BIT(bit);
			if (!bit) {
				max_bits = bundle->code_bits;
				codes = bundle->codes;
				left = count;
				do {
					GET_SYMBOL(*to++, codes, max_bits, bundle->symbols);
				} while (--left);
			} else {
				GET_BITS(value, 4);
				memset(bundle->read, value, count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}

void read_patterns(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream input;
	unsigned int count, left;
	unsigned char const *codes;
	unsigned char *to;
	unsigned char low, high;

	if (bundle->read == bundle->end) {
		input = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			bundle->read = bundle->data;
			bundle->end = bundle->data + count;
			to = bundle->data;
			codes = bundle->codes;
			left = count;
			do {
				GET_SYMBOL(low, codes, bundle->code_bits, bundle->symbols);
				GET_SYMBOL(high, codes, bundle->code_bits, bundle->symbols);
				*to++ = (high << 4) | low;
			} while (--left);
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}

void read_motion_values(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream input;
	unsigned int bit, max_bits, count, left;
	unsigned char const *codes;
	signed char *to;
	signed char value;

	if (bundle->read == bundle->end) {
		input = *stream;
		GET_BITS(count, bundle->length_bits);
		if (count) {
			bundle->read = bundle->data;
			bundle->end = bundle->data + count;
			GET_BIT(bit);
			if (!bit) {
				max_bits = bundle->code_bits;
				to = (signed char *)bundle->data;
				codes = bundle->codes;
				left = count;
				do {
					GET_SYMBOL(value, codes, max_bits, bundle->symbols);
					if (value) {
						GET_BIT(bit);
						if (bit) {
							value = -value;
						}
					}
					*to++ = value;
				} while (--left);
			} else {
				GET_BITS(value, 4);
				if (value) {
					GET_BIT(bit);
					if (bit) {
						value = -value;
					}
				}
				memset(bundle->read, value, count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}

/* count words with one value; inline assembler in the original (cld, rep stosd, rep stosw) */
static __inline void fill_words(short *to, short value, unsigned int count)
{
	while (count--) {
		*to++ = value;
	}
}

/* 0x460d0: values of 16 bits, each the one before plus a difference; the differences come in runs of up to 8 with their own number of bits.
   Near: the original fills the words with inline assembler; with it the function is equal in all its 805 bytes, here fill_words does the same. */
void read_dc_values(struct bundle *bundle, struct bit_stream *stream)
{
	struct bit_stream input;
	unsigned int bit, width, count, run, left, words;
	short *to;
	short value, delta;

	if (bundle->read == bundle->end) {
		input = *stream;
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
						words = run * 2;
						fill_words(to, value, words);
						to += run;
					}
					count -= run;
				} while (count);
			}
		} else {
			bundle->read = bundle->data + 4;
			bundle->end = bundle->data;
		}
		*stream = input;
	}
}
