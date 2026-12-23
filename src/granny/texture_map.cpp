// granny.dll 0x296a0-0x29a90: the map from the numbers in a file to textures. File and function names are ours.
#include "granny/texture_store.h"

reference<texture> *texture_map::Find(uint32 Number)
{
	tree::node *Result = 0;
	if (Tree.Root && Tree.Root->Splay(Number, Tree.Root, Tree.Compare) == 0) {
		Result = Tree.Root;
	}
	return Result ? &Result->Value : 0;
}

bool texture_map::Add(uint32 Number, reference<texture> const &Texture)
{
	return Set(Number, Texture).Node ? true : false;
}

texture_map::texture_map() {}

texture_map::~texture_map() {}

splay_iterator<uint32, reference<texture> > texture_map::Set(uint32 const &Number, reference<texture> const &Texture)
{
	if (Tree.Root) {
		tree::node *Nearest = 0;
		switch (Tree.Root->Find(Number, Nearest, Tree.Compare)) {
			case 1:
				Nearest->Right = new tree::node(Nearest, Number, Texture);
				++Tree.Count;
				break;
			case 0:
				Nearest->Value = Texture;
				break;
			case -1:
				Nearest->Left = new tree::node(Nearest, Number, Texture);
				++Tree.Count;
				break;
		}
	} else {
		Tree.Root = new tree::node(0, Number, Texture);
		++Tree.Count;
	}
	Tree.Root->Splay(Number, Tree.Root, Tree.Compare);
	return Tree.Root;
}
