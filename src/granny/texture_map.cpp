// granny.dll 0x296a0-0x29a90: the map from the numbers in a file to textures. File and function names are ours.
#include "granny/texture_map.h"

reference<texture> *texture_map::Find(uint32 Number)
{
	reference<texture> *Result = 0;
	tree::iterator Found = Tree.FindNode(Number);
	if (Found != Tree.End()) {
		Result = &Found->Pair.Value;
	}
	return Result;
}

bool texture_map::Add(uint32 Number, reference<texture> const &Texture)
{
	return Tree.Set(Number, Texture).Node ? true : false;
}

texture_map::texture_map() {}

texture_map::~texture_map() {}
