// Size and pixel format of an image, and the data of a texture section. All names are ours.
#ifndef GRANNY_IMAGE_LAYOUT_H
#define GRANNY_IMAGE_LAYOUT_H
#include "granny/granny_types.h"

struct texture_data {
	char const *Name;                                            // 0x00
	char const *FileName;                                        // 0x04
	char const *Description;                                     // 0x08
	uint32 Kind;                                                 // 0x0c, 0, 1, 6: raw; 8, 9, 10: S3TC with one, three, five in the name
	uint32 Width;                                                // 0x10
	uint32 Height;                                               // 0x14
	uint32 Size;                                                 // 0x18, of the pixels in the file
};

struct image_layout {                                            // 0x38 bytes
	uint32 Width;                                                // 0x00
	uint32 Height;                                               // 0x04
	uint32 Stride;                                               // 0x08, bytes from line to line
	uint32 Size;                                                 // 0x0c
	uint32 Kind;                                                 // 0x10, 0: plain pixels, 2, 3, 4: S3TC
	uint32 PixelSize;                                            // 0x14, bytes
	int32 Shift[4];                                              // 0x18, lowest bit of each channel
	uint32 Bits[4];                                              // 0x28, number of bits of each channel
};

bool IsSameLayout(image_layout const &A, image_layout const &B);  // 0x28150
void SetLayout(image_layout &Layout, int32 const *Bits, uint32 const *Order);                       // 0x281d0, Order[0] is the channel in the lowest bits
void SetLayout0123(image_layout &Layout, int32 Bits0, int32 Bits1, int32 Bits2, int32 Bits3);       // 0x28210
void SetLayout2103(image_layout &Layout, int32 Bits0, int32 Bits1, int32 Bits2, int32 Bits3);       // 0x28270

#endif
