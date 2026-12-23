/* granny.dll 0x49660-0x49ee0: the difference that is left after the motion of a block, coded bit plane by bit plane. All names are ours.
   NOT strict: register choice differs (with -Ow, which the profile `bink` lacks, 0x49ba0 differs only in that). Both bodies are complete, read
   statement by statement from the machine code of this DLL. */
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

/* a value that has just become other than zero: its place is noted, the next bit is its sign. The count of bits read ends the block */
#define FOUND(index)                                    \
	found[found_count++] = (index);                     \
	GET_BIT(bit);                                       \
	block[(index)] = (signed char)(bit ? -mask : mask); \
	if (done++ == limit) {                              \
		goto out;                                       \
	}

/* one of four neighbouring places: it is found now, or goes to the front of the list to be looked at in the planes to come */
#define ONE_OF_FOUR(index)                              \
	GET_BIT(bit);                                       \
	if (bit) {                                          \
		*--list_start = (unsigned char)(((index) << 2) + 3); \
	} else {                                            \
		FOUND(index);                                   \
	}

/* 0x49660: the list holds (place << 2) | kind; kind 0 and 2 are groups of four places, 1 a group of three such groups, 3 one place */
void read_residue(signed char *block, struct bit_stream *stream, unsigned int limit)
{
	struct bit_stream stream_copy;
	unsigned int word, bit, done;
	int found_count, i;
	unsigned char *list_start, *list_end, *entry;
	unsigned char found[68];
	unsigned char list[128];
	unsigned char planes, code;
	signed char mask;

	stream_copy = *stream;
	done = 0;
	memset(block, 0, 64);
	GET_BITS(planes, 3);
	planes++;
	list_start = &list[64];
	list_end = &list[68];
	found_count = 0;
	mask = (signed char)(1 << (planes - 1));
	list[64] = (4 << 2) + 0;
	list[65] = (24 << 2) + 0;
	list[66] = (44 << 2) + 0;
	list[67] = (0 << 2) + 2;
	for (; planes; planes--) {
		for (i = 0; i < found_count; i++) {
			GET_BIT(bit);
			if (bit) {
				signed char *value = &block[found[i]];
				*value += (signed char)(*value < 0 ? -mask : mask);
				if (done++ == limit) {
					goto out;
				}
			}
		}
		for (entry = list_start; entry < list_end; ) {
			code = *entry;
			if (code) {
				GET_BIT(bit);
				if (bit) {
					switch (code & 3) {
					case 0:
						code >>= 2;
						*entry = (unsigned char)((code << 2) + 17);
						goto four;
					case 1:
						code >>= 2;
						code <<= 2;
						*entry = (unsigned char)(code + 2);
						*list_end++ = (unsigned char)(code + 18);
						*list_end++ = (unsigned char)(code + 34);
						*list_end++ = (unsigned char)(code + 50);
						continue;
					case 2:
						code >>= 2;
						*entry++ = 0;
					four:
						ONE_OF_FOUR(code);
						code++;
						ONE_OF_FOUR(code);
						code++;
						ONE_OF_FOUR(code);
						code++;
						ONE_OF_FOUR(code);
						continue;
					case 3:
						code >>= 2;
						FOUND(code);
						*entry++ = 0;
						continue;
					}
				}
			}
			entry++;
		}
		mask >>= 1;
	}
out:
	*stream = stream_copy;
}

/* 0x49ba0: adds the difference to the block of the picture before, both as they lie in memory: the values of a block are read in another order */
void __stdcall add_residue(unsigned char *to, int pitch, struct bit_stream *stream, unsigned int limit, unsigned char const *predicted)
{
	signed char block[64];

	read_residue(block, stream, limit);
	to[0] = (unsigned char)(predicted[0] + block[0]);
	to[1] = (unsigned char)(predicted[1] + block[1]);
	to[2] = (unsigned char)(predicted[2] + block[4]);
	to[3] = (unsigned char)(predicted[3] + block[5]);
	to[4] = (unsigned char)(predicted[4] + block[8]);
	to[5] = (unsigned char)(predicted[5] + block[9]);
	to[6] = (unsigned char)(predicted[6] + block[12]);
	to[7] = (unsigned char)(predicted[7] + block[13]);
	to += pitch;
	to[0] = (unsigned char)(predicted[8] + block[2]);
	to[1] = (unsigned char)(predicted[9] + block[3]);
	to[2] = (unsigned char)(predicted[10] + block[6]);
	to[3] = (unsigned char)(predicted[11] + block[7]);
	to[4] = (unsigned char)(predicted[12] + block[10]);
	to[5] = (unsigned char)(predicted[13] + block[11]);
	to[6] = (unsigned char)(predicted[14] + block[14]);
	to[7] = (unsigned char)(predicted[15] + block[15]);
	to += pitch;
	to[0] = (unsigned char)(predicted[16] + block[24]);
	to[1] = (unsigned char)(predicted[17] + block[25]);
	to[2] = (unsigned char)(predicted[18] + block[44]);
	to[3] = (unsigned char)(predicted[19] + block[45]);
	to[4] = (unsigned char)(predicted[20] + block[16]);
	to[5] = (unsigned char)(predicted[21] + block[17]);
	to[6] = (unsigned char)(predicted[22] + block[20]);
	to[7] = (unsigned char)(predicted[23] + block[21]);
	to += pitch;
	to[0] = (unsigned char)(predicted[24] + block[26]);
	to[1] = (unsigned char)(predicted[25] + block[27]);
	to[2] = (unsigned char)(predicted[26] + block[46]);
	to[3] = (unsigned char)(predicted[27] + block[47]);
	to[4] = (unsigned char)(predicted[28] + block[18]);
	to[5] = (unsigned char)(predicted[29] + block[19]);
	to[6] = (unsigned char)(predicted[30] + block[22]);
	to[7] = (unsigned char)(predicted[31] + block[23]);
	to += pitch;
	to[0] = (unsigned char)(predicted[32] + block[28]);
	to[1] = (unsigned char)(predicted[33] + block[29]);
	to[2] = (unsigned char)(predicted[34] + block[32]);
	to[3] = (unsigned char)(predicted[35] + block[33]);
	to[4] = (unsigned char)(predicted[36] + block[48]);
	to[5] = (unsigned char)(predicted[37] + block[49]);
	to[6] = (unsigned char)(predicted[38] + block[52]);
	to[7] = (unsigned char)(predicted[39] + block[53]);
	to += pitch;
	to[0] = (unsigned char)(predicted[40] + block[30]);
	to[1] = (unsigned char)(predicted[41] + block[31]);
	to[2] = (unsigned char)(predicted[42] + block[34]);
	to[3] = (unsigned char)(predicted[43] + block[35]);
	to[4] = (unsigned char)(predicted[44] + block[50]);
	to[5] = (unsigned char)(predicted[45] + block[51]);
	to[6] = (unsigned char)(predicted[46] + block[54]);
	to[7] = (unsigned char)(predicted[47] + block[55]);
	to += pitch;
	to[0] = (unsigned char)(predicted[48] + block[36]);
	to[1] = (unsigned char)(predicted[49] + block[37]);
	to[2] = (unsigned char)(predicted[50] + block[40]);
	to[3] = (unsigned char)(predicted[51] + block[41]);
	to[4] = (unsigned char)(predicted[52] + block[56]);
	to[5] = (unsigned char)(predicted[53] + block[57]);
	to[6] = (unsigned char)(predicted[54] + block[60]);
	to[7] = (unsigned char)(predicted[55] + block[61]);
	to += pitch;
	to[0] = (unsigned char)(predicted[56] + block[38]);
	to[1] = (unsigned char)(predicted[57] + block[39]);
	to[2] = (unsigned char)(predicted[58] + block[42]);
	to[3] = (unsigned char)(predicted[59] + block[43]);
	to[4] = (unsigned char)(predicted[60] + block[58]);
	to[5] = (unsigned char)(predicted[61] + block[59]);
	to[6] = (unsigned char)(predicted[62] + block[62]);
	to[7] = (unsigned char)(predicted[63] + block[63]);
}
