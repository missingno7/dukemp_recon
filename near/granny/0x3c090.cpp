// granny 0x3c090 (FindAndSplay) 177 of 381 bytes, 0x3bdd0 (Splay) 129 of 327, 0x3bf20 (tree::Find: return Root->Splay(Key, Root, Compare)) 107 of 330: about 12 compiles and a grid of sizes. All three are EQUAL when each rotation is 14 to 24 units bigger for the inline budget (81 in our text) and Find 0 to 60 bigger (141); which text of the original is that much longer is not known (tried: SetLeft/SetRight helpers, accessors, Child[2]). In src/granny/splay_tree.h. Find 0x31bd0, RotateLeft 0x31c20, RotateRight 0x3c210, TakePlaceOfParent 0x3c250, GetFirst 0x3c070 and compare 0xeba0 are equal with that text as soon as a unit needs them.
#include "granny/granny_types.h"
#include "granny/splay_tree.h"

template <class K, class V> inline int splay_node<K, V>::FindAndSplay(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare)
{
	if (!Nearest) {
		Nearest = this;
	}
	int Result = Nearest->Find(Wanted, Nearest, Compare);
	while (Nearest->Parent) {
		splay_node *Parent = Nearest->Parent;
		splay_node *Grandparent = Parent->Parent;
		if (Grandparent) {
			side Side = NoSide;
			if (Grandparent->Parent) {
				Side = Grandparent->Parent->Left == Grandparent ? LeftSide : RightSide;
			}
			if (Grandparent->Left == Parent) {
				if (Parent->Left == Nearest) {
					Nearest->RotateRight(LeftSide);
					Nearest->RotateRight(Side);
				} else {
					Nearest->RotateLeft(LeftSide);
					Nearest->RotateRight(Side);
				}
			} else {
				if (Parent->Left == Nearest) {
					Nearest->RotateRight(RightSide);
					Nearest->RotateLeft(Side);
				} else {
					Nearest->RotateLeft(RightSide);
					Nearest->RotateLeft(Side);
				}
			}
		} else {
			if (Parent->Left == Nearest) {
				Nearest->RotateRight(NoSide);
			} else {
				Nearest->RotateLeft(NoSide);
			}
		}
	}
	return Result;
}
