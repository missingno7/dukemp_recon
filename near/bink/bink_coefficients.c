/* granny.dll 0x48c90-0x49660: the coefficients of a block of the video decompression, coded bit plane by bit plane. All names are ours.
   The list of places and its kinds are those of the difference (bink_residue.c), but a place is coded once, with all the bits below its highest.
   NOT strict; the body is complete, read statement by statement from the machine code of this DLL. */
#include <string.h>
#include "../../src/granny/bink/bink_expand.h"

/* the next count bits of the stream, the lowest first */
#define GET_BITS(value, n)                                                                     \
	if (stream_copy.count >= (unsigned int)(n)) {                                              \
		value = stream_copy.bits & (0xffffffff >> (32 - (n)));                                 \
		stream_copy.bits >>= (n);                                                              \
		stream_copy.count -= (n);                                                              \
	} else {                                                                                   \
		word = *stream_copy.next++;                                                            \
		value = ((word << stream_copy.count) | stream_copy.bits) & (0xffffffff >> (32 - (n))); \
		stream_copy.bits = word >> ((n) - stream_copy.count);                                  \
		stream_copy.count += 32 - (n);                                                         \
	}

#define GET_BIT(value)                              \
	if (stream_copy.count) {                        \
		value = stream_copy.bits & 1;               \
		stream_copy.bits >>= 1;                     \
		stream_copy.count--;                        \
	} else {                                        \
		word = *stream_copy.next++;                 \
		stream_copy.bits = word >> 1;               \
		value = word & 1;                           \
		stream_copy.count = 31;                     \
	}

/* a value of the plane: `width` bits below the highest, then the sign */
#define VALUE(index)                                       \
	GET_BITS(value, width);                                \
	value |= mask;                                         \
	GET_BIT(bit);                                          \
	coeffs[(index)] = (short)(bit ? -(short)value : value);

/* a value of the lowest plane is one, with its sign */
#define ONE(index)                                         \
	GET_BIT(bit);                                          \
	coeffs[(index)] = (short)(bit ? -1 : 1);

#define ONE_OF_FOUR(index, FOUND)                           \
	GET_BIT(bit);                                           \
	if (bit) {                                              \
		*--list_start = (unsigned char)(((index) << 2) + 3);    \
	} else {                                                \
		FOUND(index)                                        \
	}

#define PLANE(FOUND)                                                 \
	for (entry = list_start; entry < list_end; ) {                   \
		code = *entry;                                               \
		if (code) {                                                  \
			GET_BIT(bit);                                            \
			if (bit) {                                               \
				switch (code & 3) {                                  \
				case 0:                                              \
					code >>= 2;                                      \
					*entry = (unsigned char)((code << 2) + 17);      \
					goto FOUND##_four;                               \
				case 1:                                              \
					code >>= 2;                                      \
					code <<= 2;                                      \
					*entry = (unsigned char)(code + 2);              \
					*list_end++ = (unsigned char)(code + 18);        \
					*list_end++ = (unsigned char)(code + 34);        \
					*list_end++ = (unsigned char)(code + 50);        \
					continue;                                        \
				case 2:                                              \
					code >>= 2;                                      \
					*entry++ = 0;                                    \
				FOUND##_four:                                        \
					ONE_OF_FOUR(code, FOUND);                        \
					code++;                                          \
					ONE_OF_FOUR(code, FOUND);                        \
					code++;                                          \
					ONE_OF_FOUR(code, FOUND);                        \
					code++;                                          \
					ONE_OF_FOUR(code, FOUND);                        \
					continue;                                        \
				case 3:                                              \
					code >>= 2;                                      \
					FOUND(code)                                      \
					*entry++ = 0;                                    \
					continue;                                        \
				}                                                    \
			}                                                        \
		}                                                            \
		entry++;                                                     \
	}

/* 0x48c90: fills to[1] to to[63]; to[0] comes from the bundle of those values */
void __stdcall read_coefficients(short *to, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, bit, value, width;
	unsigned char *list_start, *list_end, *entry;
	short coeffs[64];
	unsigned char list[128];
	unsigned char planes, code;
	short mask;
	unsigned int n;

	stream_copy = *stream;
	coeffs[1] = 0;
	memset(&coeffs[2], 0, 62 * sizeof(short));
	GET_BITS(planes, 4);
	list_start = &list[64];
	list_end = &list[70];
	list[64] = (4 << 2) + 0;
	list[65] = (24 << 2) + 0;
	list[66] = (44 << 2) + 0;
	list[67] = (1 << 2) + 3;
	list[68] = (2 << 2) + 3;
	list[69] = (3 << 2) + 3;
	mask = (short)(1 << (planes - 1));
	for (n = planes; n > 1; n--) {
		width = n - 1;
		PLANE(VALUE)
		mask >>= 1;
	}
	if (planes) {
		PLANE(ONE)
	}
	*stream = stream_copy;
	to[1] = coeffs[1];
	to[2] = coeffs[4];
	to[3] = coeffs[5];
	to[4] = coeffs[8];
	to[5] = coeffs[9];
	to[6] = coeffs[12];
	to[7] = coeffs[13];
	to[8] = coeffs[2];
	to[9] = coeffs[3];
	to[10] = coeffs[6];
	to[11] = coeffs[7];
	to[12] = coeffs[10];
	to[13] = coeffs[11];
	to[14] = coeffs[14];
	to[15] = coeffs[15];
	to[16] = coeffs[24];
	to[17] = coeffs[25];
	to[18] = coeffs[44];
	to[19] = coeffs[45];
	to[20] = coeffs[16];
	to[21] = coeffs[17];
	to[22] = coeffs[20];
	to[23] = coeffs[21];
	to[24] = coeffs[26];
	to[25] = coeffs[27];
	to[26] = coeffs[46];
	to[27] = coeffs[47];
	to[28] = coeffs[18];
	to[29] = coeffs[19];
	to[30] = coeffs[22];
	to[31] = coeffs[23];
	to[32] = coeffs[28];
	to[33] = coeffs[29];
	to[34] = coeffs[32];
	to[35] = coeffs[33];
	to[36] = coeffs[48];
	to[37] = coeffs[49];
	to[38] = coeffs[52];
	to[39] = coeffs[53];
	to[40] = coeffs[30];
	to[41] = coeffs[31];
	to[42] = coeffs[34];
	to[43] = coeffs[35];
	to[44] = coeffs[50];
	to[45] = coeffs[51];
	to[46] = coeffs[54];
	to[47] = coeffs[55];
	to[48] = coeffs[36];
	to[49] = coeffs[37];
	to[50] = coeffs[40];
	to[51] = coeffs[41];
	to[52] = coeffs[56];
	to[53] = coeffs[57];
	to[54] = coeffs[60];
	to[55] = coeffs[61];
	to[56] = coeffs[38];
	to[57] = coeffs[39];
	to[58] = coeffs[42];
	to[59] = coeffs[43];
	to[60] = coeffs[58];
	to[61] = coeffs[59];
	to[62] = coeffs[62];
	to[63] = coeffs[63];
}
