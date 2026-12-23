/* granny.dll 0x48c90-0x49660: the coefficients of a block of the video decompression, coded bit plane by bit plane. All names are ours.
   The list of places and its kinds are those of the difference (bink_residue.c), but a place is coded once, with all the bits below its highest. */
#include <string.h>
#include "granny/bink/bink_expand.h"

/* a value of the plane: `width` bits below the highest, then the sign */
#define VALUE(index)                                       \
	GET_BITS(value, width);                                \
	value |= mask;                                         \
	GET_BIT(bit);                                          \
	coeffs[(index)] = (short)(bit ? -(short)value : (short)value);

/* a value of the lowest plane is one, with its sign */
#define ONE(index)                                         \
	GET_BIT(bit);                                          \
	if (bit) {                                             \
		value = -1;                                        \
	} else {                                               \
		value = 1;                                         \
	}                                                      \
	coeffs[(index)] = value;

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
					*entry = (unsigned char)((code << 2) + 2);       \
					*list_end++ = (unsigned char)((code << 2) + 18); \
					*list_end++ = (unsigned char)((code << 2) + 34); \
					*list_end++ = (unsigned char)((code << 2) + 50); \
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
					*entry = 0;                                      \
					break;                                           \
				}                                                    \
			}                                                        \
		}                                                            \
		entry++;                                                     \
	}

/* Fills to[1] to to[63]; to[0] comes from the bundle of those values. The values are copied to their places two at a time */
void __stdcall read_coefficients(short *to, struct bit_stream *stream)
{
	struct bit_stream stream_copy;
	unsigned int word, bit, width;
	unsigned short value;
	unsigned char *list_start, *list_end, *entry;
	short coeffs[64];
	unsigned char list[132];
	unsigned char planes, code, left;
	short mask;

	stream_copy = *stream;
	coeffs[1] = 0;
	memset(&coeffs[2], 0, 62 * sizeof(short));
	GET_BITS(planes, 4);
	list_start = &list[68];
	list_end = &list[74];
	list[68] = (4 << 2) + 0;
	list[69] = (24 << 2) + 0;
	list[70] = (44 << 2) + 0;
	list[71] = (1 << 2) + 3;
	list[72] = (2 << 2) + 3;
	list[73] = (3 << 2) + 3;
	value = planes - 1;
	mask = (short)(1 << value);
	for (left = planes; left > 1; left--) {
		width = left - 1;
		PLANE(VALUE)
		mask >>= 1;
	}
	if (planes) {
		PLANE(ONE)
	}
	*stream = stream_copy;
	to[1] = coeffs[1];
	((int *)to)[1] = ((int *)coeffs)[2];
	((int *)to)[2] = ((int *)coeffs)[4];
	((int *)to)[3] = ((int *)coeffs)[6];
	((int *)to)[4] = ((int *)coeffs)[1];
	((int *)to)[5] = ((int *)coeffs)[3];
	((int *)to)[6] = ((int *)coeffs)[5];
	((int *)to)[7] = ((int *)coeffs)[7];
	((int *)to)[8] = ((int *)coeffs)[12];
	((int *)to)[9] = ((int *)coeffs)[22];
	((int *)to)[10] = ((int *)coeffs)[8];
	((int *)to)[11] = ((int *)coeffs)[10];
	((int *)to)[12] = ((int *)coeffs)[13];
	((int *)to)[13] = ((int *)coeffs)[23];
	((int *)to)[14] = ((int *)coeffs)[9];
	((int *)to)[15] = ((int *)coeffs)[11];
	((int *)to)[16] = ((int *)coeffs)[14];
	((int *)to)[17] = ((int *)coeffs)[16];
	((int *)to)[18] = ((int *)coeffs)[24];
	((int *)to)[19] = ((int *)coeffs)[26];
	((int *)to)[20] = ((int *)coeffs)[15];
	((int *)to)[21] = ((int *)coeffs)[17];
	((int *)to)[22] = ((int *)coeffs)[25];
	((int *)to)[23] = ((int *)coeffs)[27];
	((int *)to)[24] = ((int *)coeffs)[18];
	((int *)to)[25] = ((int *)coeffs)[20];
	((int *)to)[26] = ((int *)coeffs)[28];
	((int *)to)[27] = ((int *)coeffs)[30];
	((int *)to)[28] = ((int *)coeffs)[19];
	((int *)to)[29] = ((int *)coeffs)[21];
	((int *)to)[30] = ((int *)coeffs)[29];
	((int *)to)[31] = ((int *)coeffs)[31];
}
