// The map from the numbers in a file to textures. All names are ours.
#ifndef GRANNY_TEXTURE_MAP_H
#define GRANNY_TEXTURE_MAP_H
#include "granny/counted.h"
#include "granny/splay_tree.h"
#include "granny/texture.h"

class texture_map {                                              // 12 bytes, from the numbers in the file to textures
public:
	typedef splay_tree<uint32, reference<texture> > tree;

	texture_map();                                               // 0x297f0
	~texture_map();                                              // 0x29810
	reference<texture> *Find(uint32 Number);                     // 0x29790
	bool Add(uint32 Number, reference<texture> const &Texture);  // 0x297d0

private:
	tree Tree;                                                   // 0x00
};

#endif
