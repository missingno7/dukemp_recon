// The pixels of a texture as they stand in a file, and the object that brings them into the layout somebody wants. All names are ours.
#ifndef GRANNY_TEXTURE_IMAGE_H
#define GRANNY_TEXTURE_IMAGE_H
#include "granny/handlers.h"
#include "granny/image_layout.h"
#include "granny/owned_pointer.h"

struct texture_image {                                           // 0x6c bytes
	char unk_0[0x44];
	texture_data Data;                                           // 0x44
	owned_pointer<uint8> Pixels;                                 // 0x60
	char unk_64[8];
};

class image_loader {
public:
	uint32 GetDifference(image_layout const &From, image_layout const &To);                  // 0x284e0, 0: the same bits
	bool Load(texture_image const &Image, image_layout &Layout, owned_pointer<uint8> &Pixels);                // 0x28640

private:
	uint32 field_0;                                              // 0x00
	cas::texture_handler *Handler;                               // 0x04
	cas::texture_converter *Converter;                           // 0x08
};

#endif
