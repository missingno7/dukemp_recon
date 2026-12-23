// Where textures go that are read from a file, and the way back to their pixels in a layout somebody wants. All names are ours.
#ifndef GRANNY_TEXTURE_STORE_H
#define GRANNY_TEXTURE_STORE_H
#include "granny/counted.h"
#include "granny/granny_file.h"
#include "granny/handlers.h"
#include "granny/texture_map.h"
#include "granny/texture.h"

struct texture_store {                                           // 12 bytes
	uint32 GetDifference(image_layout const &From, image_layout const &To);                   // 0x284e0, 0: the same bits
	bool Load(texture const &Image, image_layout &Layout, owned_pointer<uint8> &Pixels);      // 0x28640
	bool Read(section const &Section, texture_map &Textures);    // 0x28850
	bool Read(granny_file &File, texture_map &Textures);         // 0x28b90
	texture_store(collection<texture> *NewTextures, cas::texture_handler *NewHandler, cas::texture_converter *NewConverter);     // 0x28fe0

	collection<texture> *Textures;                               // 0x00
	cas::texture_handler *Handler;                               // 0x04
	cas::texture_converter *Converter;                           // 0x08
};

#endif
