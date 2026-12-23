/* granny.dll 0x435b0-0x454b0: the start of the video decompression of the Bink decoder: sizes of the buffers, one frame, and the reading of the bundles of values
   (a set of 16 symbols ordered by a code, then the values themselves). The rest is not strict yet: near/bink/expand_with_near.c, and near/bink/expand_plane.c
   for 0x43830. All names are ours. */

#include "granny/bink/bink_expand.h"

unsigned char *expand_plane(unsigned char *to, unsigned char *old, unsigned int width, unsigned int height, unsigned int pitch, unsigned char *from, unsigned int key_frame,
	unsigned char *dirty, unsigned int plane, unsigned int *state, unsigned int open_flags);        /* 0x43830 */
unsigned int bundle_memory(unsigned int total, unsigned int width, unsigned int element_bits, unsigned int per_block);      /* 0x43670 */
void read_tree(struct bit_stream *stream, unsigned char const **codes, unsigned int *code_bits, unsigned char *symbols);    /* 0x44c70 */
void merge_symbols(struct bit_stream *stream, unsigned char *out, unsigned char *first, unsigned char *second, unsigned int count);      /* 0x450f0 */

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

void open_bundle(struct bundle *bundle, struct bit_stream *stream)
{
	read_tree(stream, &bundle->codes, &bundle->code_bits, bundle->symbols);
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
