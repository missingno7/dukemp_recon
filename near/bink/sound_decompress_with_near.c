/* NEAR MISS of decompress_block 0x430d0: 6 of 960 bytes differ, one load of the loop counter and the store of quants[i] after the call of pow are in the other order.
   The rest of this unit is in src/granny/bink/sound_decompress.c.
   granny.dll 0x42ec0-0x435b0: the audio decompression of the Bink decoder (coefficients of a transform in bit fields, then the transform of fft.c). All names are ours.
   The conversion of the result to 16-bit samples, 0x434d0, keeps a frame pointer and rounds with fistp (inline assembler of the original) and is not written here. */
#include <math.h>
#include <string.h>
#include "granny/bink/bink_internal.h"

struct bit_reader {
	unsigned int const *next;
	unsigned int bits;
	unsigned int left;
	unsigned int word;
};

struct sound_decompressor {                                      /* 0x2688 bytes, then the two buffers */
	unsigned int size;                                               /* 0x00, coefficients of one block */
	float scale;                                                     /* 0x04 */
	unsigned int overlap;                                            /* 0x08 */
	float *work_buffer;                                              /* 0x0c */
	short *samples;                                                  /* 0x10 */
	int first;                                                       /* 0x14 */
	unsigned int band_count;                                         /* 0x18 */
	unsigned int band_limits[26];                                    /* 0x1c */
	int ip[256];                                                     /* 0x84 */
	float w[2048];                                                   /* 0x484 */
	short last[256];                                                 /* 0x2484 */
	int field_2684;                                                  /* 0x2684 */
};

void real_transform(int n, int direction, float *a, int *ip, float *w);                              /* 0x3e810 */
void convert_samples(short *to, float *from, float scale, unsigned int count);                       /* 0x434d0 */

static unsigned int band_frequencies[25] = {0, 100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150, 3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500};
static unsigned char run_lengths[16] = {2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64};
static double powers_of_two[24] = {
	1.0 / 8388608, 1.0 / 4194304, 1.0 / 2097152, 1.0 / 1048576, 1.0 / 524288, 1.0 / 262144, 1.0 / 131072, 1.0 / 65536,
	1.0 / 32768, 1.0 / 16384, 1.0 / 8192, 1.0 / 4096, 1.0 / 2048, 1.0 / 1024, 1.0 / 512, 1.0 / 256,
	1.0 / 128, 1.0 / 64, 1.0 / 32, 1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 1.0};

float unpack_float(unsigned int bits);
unsigned int decompress_block(unsigned int size, float scale, int *ip, float *w, short *to, unsigned int const *from, unsigned int band_count, unsigned int const *band_limits);

void *__stdcall sound_decompress_open(unsigned int frequency, unsigned int channels, int flags)
{
	struct sound_decompressor *d;
	unsigned int half_rate, i, size, half;

	half_rate = (frequency * channels + 1) >> 1;
	d = (struct sound_decompressor *)rad_allocate((((~flags & 1) * 2) | 1) * 0x2000 + sizeof(struct sound_decompressor));
	if (d == 0) {
		return 0;
	}
	memset(d, 0, sizeof(struct sound_decompressor));
	d->samples = (short *)(d + 1);
	d->work_buffer = (float *)((char *)d->samples + 0x2000);
	d->field_2684 = 0x3000;
	if (frequency >= 44100) {
		d->size = 0x800;
	} else {
		d->size = (frequency < 22050) ? 0x200 : 0x400;
	}
	size = d->size * channels;
	d->scale = 2.0f / (float)sqrt(size);
	half = size >> 1;
	d->overlap = size >> 4;
	d->size = size;
	for (i = 0; i < 25; i++) {
		if (band_frequencies[i] >= half_rate) {
			break;
		}
		d->band_limits[i] = band_frequencies[i] * half / half_rate;
	}
	d->band_count = i;
	d->band_limits[i] = half;
	d->ip[0] = 0;
	d->first = 1;
	return d;
}

void __stdcall sound_decompress(void *decompressor, unsigned char **out, unsigned int *out_size, unsigned char *from, unsigned char **from_next)
{
	struct sound_decompressor *d = (struct sound_decompressor *)decompressor;
	unsigned int used, i, overlap;
	short *samples;

	used = decompress_block(d->size, d->scale, d->ip, d->w, d->samples, (unsigned int const *)from, d->band_count, d->band_limits);
	if (d->first) {
		d->first = 0;
	} else {
		overlap = d->overlap;
		if (overlap > 0) {
			samples = d->samples;
			for (i = 0; i < overlap; i++) {
				samples[i] = (short)((d->last[i] * (overlap - i) + samples[i] * i) / overlap);
			}
		}
	}
	memcpy(d->last, d->samples + (d->size - d->overlap), d->overlap * 2);
	if (out_size) {
		*out_size = d->size * 2 - d->overlap * 2;
	}
	if (out) {
		*out = (unsigned char *)d->samples;
	}
	if (from_next) {
		*from_next = from + used;
	}
}

void __stdcall sound_decompress_close(void *decompressor)
{
	rad_release(decompressor);
}

#define GET_BITS(value, count)                                                  \
	if (reader.left >= (count)) {                                             \
		value = reader.bits & (0xffffffff >> (32 - (count)));                  \
		reader.bits >>= (count);                                               \
		reader.left -= (count);                                           \
	} else {                                                                \
		next = *reader.next;                                               \
		value = ((next << reader.left) | reader.bits) & (0xffffffff >> (32 - (count))); \
		reader.bits = next >> ((count) - reader.left);                           \
		reader.left += 32 - (count);                                      \
		reader.next++;                                                    \
	}

#define GET_BIT(value)                                                          \
	if (reader.left) {                                                        \
		value = reader.bits & 1;                                               \
		reader.bits >>= 1;                                                   \
		reader.left--;                                                    \
	} else {                                                                \
		next = *reader.next++;                                            \
		reader.bits = next >> 1;                                               \
		reader.left = 31;                                                 \
		value = next & 1;                                               \
	}

unsigned int decompress_block(unsigned int size, float scale, int *ip, float *w, short *to, unsigned int const *from, unsigned int band_count, unsigned int const *band_limits)
{
	struct bit_reader reader;
	unsigned int next, i, k, end, width, value;
	float quants[25];
	short values[4096];
	float coefficients[4096];
	float *out;
	short *in;

	reader.next = from;
	reader.bits = 0;
	reader.left = 0;
	GET_BITS(value, 29);
	coefficients[0] = unpack_float(value);
	GET_BITS(value, 29);
	coefficients[1] = unpack_float(value);

	for (i = 0; i < band_count; i++) {
		GET_BITS(value, 8);
		quants[i] = (float)pow(10.0, (int)value * 0.0664f);
	}

	i = 2;
	while (i < size) {
		GET_BIT(value);
		if (value) {
			GET_BITS(value, 4);
			end = i + run_lengths[value] * 8;
		} else {
			end = i + 8;
		}
		if (end > size) {
			end = size;
		}
		GET_BITS(width, 4);
		if (width == 0) {
			memset(values + i, 0, (end - i) * 2);
			i = end;
		} else {
			while (i < end) {
				GET_BITS(values[i], width);
				if (values[i]) {
					GET_BIT(value);
					if (value) {
						values[i] = -values[i];
					}
				}
				i++;
			}
		}
	}

	in = values + 2;
	out = coefficients + 2;
	for (i = 0; i < band_count; i++) {
		for (k = band_limits[i]; k < band_limits[i + 1]; k++) {
			if (k) {
				*out++ = *in++ * quants[i];
				*out++ = *in++ * quants[i];
			}
		}
	}

	real_transform(size, -1, coefficients, ip, w);
	convert_samples(to, coefficients, scale, size);
	return (unsigned int)((char *)reader.next - (char *)from) * 8 / 8;
}

float unpack_float(unsigned int bits)
{
	float value;

	value = (float)((bits & ~0x10000000) >> 5);
	value = (float)(value * powers_of_two[bits & 31]);
	if (bits & 0x10000000) {
		value = -value;
	}
	return value;
}

/* NEAR MISS, complete body: 0x434d0 (inline assembler of the original: frame pointer, fistp, the whole loop by hand). The result is rounded to the nearest integer, ties to even
   (the rounding mode of the start of a program); written here without the assembler. */
static int round_to_nearest(double value)
{
	double whole;

	whole = floor(value + 0.5);
	if (whole - value == 0.5 && ((int)whole & 1)) {
		whole -= 1.0;
	}
	return (int)whole;
}

static short clip_sample(int value)
{
	if (value > 0x7fff) {
		return 0x7fff;
	}
	if (value < -0x8000) {
		return -0x8000;
	}
	return (short)value;
}

void convert_samples(short *to, float *from, float scale, unsigned int count)
{
	unsigned int pairs;
	int first, second;

	pairs = count >> 1;
	do {
		first = round_to_nearest((double)from[0] * scale);
		second = round_to_nearest((double)from[1] * scale);
		from += 2;
		to[0] = clip_sample(first);
		to[1] = clip_sample(second);
		to += 2;
	} while (--pairs);
}
