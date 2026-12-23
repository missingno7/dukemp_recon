// S3TC images to 32 bit pixels, unit 0x30060. All names are ours.
#ifndef GRANNY_S3_DECODER_H
#define GRANNY_S3_DECODER_H
#include "granny/granny_types.h"

// The blocks of 4 x 4 pixels as they are in the file.
struct s3_color_block {
	uint16 Color0;
	uint16 Color1;
	uint32 Bits;
};

struct s3_explicit_block {
	uint32 Alpha[2];
	s3_color_block Color;
};

struct s3_interpolated_block {
	uint8 Alpha0;
	uint8 Alpha1;
	uint8 AlphaBits[6];
	s3_color_block Color;
};

void DecodeS3tc1(void *To, s3_color_block const *Source, uint32 Width, uint32 Height);          // 0x30170
void DecodeS3tc3(void *To, s3_explicit_block const *Source, uint32 Width, uint32 Height);       // 0x304c0
void DecodeS3tc5(void *To, s3_interpolated_block const *Source, uint32 Width, uint32 Height);   // 0x308f0

#endif
