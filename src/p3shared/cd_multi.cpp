// Collision object that is made of other ones (0x8ee0-0x9099). Only one function so far. File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "heap.h"

// Puts the number of the object into all triangle indices of its tree.
void cd_multi_t::mark_tree(kdop_node_t *node, unsigned int object)
{
	if (node->left) {
		mark_tree(node->left, object);
		mark_tree(node->right, object);
	} else {
		for (unsigned int i = 0; i < ((kdop_leaf_t *)node)->list.count; i++)
			((kdop_leaf_t *)node)->list.index[i] |= object;
	}
}
