// Collision object that is made of other ones (0x8220-0x9099). File name: ours.
#define P3_API __declspec(dllexport)
#define LIST_NO_CHECK
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "p3/p3_memory.h"
#include "p3/if_message.h"
#include "p3/if_tmr.h"
#include "heap.h"

struct cd_item_t {  // object to sort into the tree; names ours
	int unk_0;
	int object;     // 0x4
	vec3_t center;  // 0x8
	vec3_t lo;      // 0x14
	vec3_t hi;      // 0x20
};

struct cd_split_t {  // node of the tree while it is built; names ours
	cd_split_t *left;             // 0x0
	cd_split_t *right;            // 0x4
	vdatalist_t::node_t *first;   // 0x8  list nodes around the objects of a leaf
	vdatalist_t::node_t *last;    // 0xc
	int count;                    // 0x10
	vec3_t lo;                    // 0x14
	vec3_t hi;                    // 0x20
};

cd_multi_t::cd_multi_t(unsigned int limit)
{
	tree = NULL;
	object_count = 0;
	object_limit = limit;
	objects = (cd_object_t **)mem_sys_alloc(limit * sizeof(cd_object_t *));
	if (objects) {
		for (unsigned int i = 0; i < object_limit; i++)
			objects[i] = NULL;
	}
}

cd_multi_t::~cd_multi_t()
{
	free_tree();
	if (objects) {
		mem_sys_free(objects);
		objects = NULL;
	}
}

kdop_node_t *cd_multi_t::get_tree()
{
	return tree;
}

void cd_multi_t::get_trinfo(int index, cd_trinfo_t *info, bool global)
{
	if (global && parent) {
		parent->get_trinfo(index, info, global);
		return;
	}
	int object = (index >> 26) - 1;
	int triangle = index & 0xffffff;
	objects[object]->get_trinfo(triangle, info, false);
	info->index = index;
}

void cd_multi_t::rotate_tree(const quat_t &q)
{
	if (!(q[3] >= 0.9999999999)) {
		for (unsigned int i = 0; i < object_limit && objects[i]; i++)
			objects[i]->rotate_tree(q);
		unite_tree(tree);
	}
}

int cd_multi_t::check_plane(const vec4_t &plane)
{
	int count = 0, sum = 0;
	for (unsigned int i = 0; i < object_limit && objects[i]; i++) {
		count++;
		sum += objects[i]->check_plane(plane);
	}
	if (sum == count)
		return 1;
	return sum == -count ? -1 : 0;
}

void cd_multi_t::free_tree()
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
	if (objects) {
		for (unsigned int i = 0; i < object_count; i++) {
			delete objects[i];
			objects[i] = NULL;
		}
	}
}

void cd_multi_t::build_end()
{
	unsigned __int64 start = tmr_read();
	bmem_manager item_mm;
	bmem_manager node_mm;
	vdatalist_t items;
	vdatalist_t nodes;
	vec3_t lo(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	items.init_mm(sizeof(cd_item_t), 0x200, &item_mm);
	nodes.init_mm(sizeof(cd_split_t), 0x40, &node_mm);
	for (unsigned int i = 0; i < object_count; i++) {
		cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(items.append());
		item->object = i;
		kdop_node_t *node = objects[i]->get_tree();
		item->lo.set(node->min[0], node->min[1], node->min[2]);
		item->hi.set(node->max[0], node->max[1], node->max[2]);
		item->center.addm(item->lo, item->hi);
		item->center *= 0.5f;
		lo.minimum(item->lo);
		hi.maximum(item->hi);
	}
	cd_split_t *root = split(&nodes, &items, items.insert(), items.append(), object_count, lo, hi, 0);
	int count = 0;
	int size = measure(root, &count);
	char *memory = (char *)mem_sys_alloc(size);
	tree = make_tree(&items, root, &memory, memory + size);
	items.remove_all();
	nodes.remove_all();
	message("<cd_multi_t> build %d-dop %d objs: %d ms %d nodes %.1f kB", 10, object_count, (int)((tmr_read() - start) / 1000), count, size * (1.0f / 1024.0f));
}

// Divides the objects between first and last at their mean position, along the axis in which they vary most.
cd_split_t *cd_multi_t::split(vdatalist_t *nodes, vdatalist_t *items, vdatalist_t::node_t *first, vdatalist_t::node_t *last,
	int count, const vec3_t &lo, const vec3_t &hi, int depth)
{
	if (count <= 2) {
		cd_split_t *s = (cd_split_t *)vdatalist_t::get_data(nodes->append());
		s->left = s->right = NULL;
		s->first = first;
		s->last = last;
		s->lo = lo;
		s->hi = hi;
		s->count = count;
		return s;
	}
	vdatalist_t::node_t *n;
	int c = 0;
	vec3_t mean;
	mean.set(0.0f, 0.0f, 0.0f);
	for (n = first->next; n != last; n = n->next) {
		cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
		mean += item->center;
		c++;
	}
	mean /= (float)c;
	int axis;
	{
		vec3_t var;
		var.set(0.0f, 0.0f, 0.0f);
		for (n = first->next; n != last; n = n->next) {
			cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
			vec3_t d;
			d.subm(mean, item->center);
			d *= d;
			var += d;
		}
		var /= (float)c;
		axis = var[0] > var[1] ? (var[0] > var[2] ? 0 : 2) : (var[1] > var[2] ? 1 : 2);
	}
	int left_count = 0;
	vec3_t left_lo;
	left_lo.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t right_lo;
	right_lo.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t left_hi;
	left_hi.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vec3_t right_hi;
	right_hi.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vdatalist_t::node_t *middle = NULL;
	n = first->next;
	do {
		cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
		if (item->center[axis] <= mean[axis]) {
			left_lo.minimum(item->lo);
			left_hi.maximum(item->hi);
			vdatalist_t::node_t *moved = n;
			n = n->next;
			if (!middle)
				middle = moved;
			left_count++;
			items->tremove_pos(moved);
			items->tappend(first, moved);
		} else {
			right_lo.minimum(item->lo);
			right_hi.maximum(item->hi);
			n = n->next;
		}
	} while (n != last);
	middle = items->append(middle);
	cd_split_t *s = (cd_split_t *)vdatalist_t::get_data(nodes->append());
	s->left = split(nodes, items, first, middle, left_count, left_lo, left_hi, depth + 1);
	s->right = split(nodes, items, middle, last, count - left_count, right_lo, right_hi, depth + 1);
	s->last = s->first = NULL;
	s->lo = lo;
	s->hi = hi;
	s->count = count;
	return s;
}

// Counts the nodes that make_tree() creates, and returns their size in bytes.
int cd_multi_t::measure(const cd_split_t *s, int *nodes)
{
	if (!s->left) {
		if (s->count == 1)
			return 0;
		++*nodes;
		return sizeof(kdop_node_t);
	}
	++*nodes;
	return measure(s->left, nodes) + measure(s->right, nodes) + sizeof(kdop_node_t);
}

kdop_node_t *cd_multi_t::make_tree(vdatalist_t *items, const cd_split_t *s, char **memory, char *end)
{
	kdop_node_t *node = (kdop_node_t *)*memory;
	if (!s->left) {
		if (s->count == 1) {
			cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(items->get_next(s->first));
			return objects[item->object]->get_tree();
		}
		if (s->count == 2) {
			*memory += sizeof(kdop_node_t);
			node->left = NULL;
			node->right = NULL;
			vdatalist_t::node_t *n = items->get_next(s->first);
			cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
			node->left = objects[item->object]->get_tree();
			n = items->get_next(n);
			item = (cd_item_t *)vdatalist_t::get_data(n);
			node->right = objects[item->object]->get_tree();
			for (int i = 0; i < 5; i++) {
				node->min[i] = kdop_min(node->left->min[i], node->right->min[i]);
				node->max[i] = kdop_max(node->left->max[i], node->right->max[i]);
			}
		}
		if (!node->right) {
			kdop_leaf_t *leaf = (kdop_leaf_t *)*memory;
			*memory += 0x38;
			int i;
			KDOP_RESET(*leaf);
			leaf->left = NULL;
			leaf->right = NULL;
			kdop_list_t *list = &leaf->list;
			list->count = 0;
			node->right = leaf;
		}
	} else {
		*memory += sizeof(kdop_node_t);
		node->left = make_tree(items, s->left, memory, end);
		node->right = make_tree(items, s->right, memory, end);
		node->unite();
	}
	return node;
}

void cd_multi_t::build_begin()
{
	free_tree();
}

bool cd_multi_t::build_object(cd_object_t *object)
{
	if (object_count == object_limit) {
		message("<cd_mesh_t> build_object %p: limit (%d) overflow", object, object_limit);
		return false;
	}
	for (unsigned int i = 0; i < object_count; i++) {
		if (objects[i] == object) {
			message("<cd_mesh_t> build_object %p: is already there", object);
			return false;
		}
	}
	objects[object_count] = object;
	objects[object_count]->parent = this;
	object_count++;
	mark_tree(object->get_tree(), object_count << 26);
	return true;
}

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

// Computes the volumes above the trees of the objects again.
void cd_multi_t::unite_tree(kdop_node_t *node)
{
	if (node->left) {
		for (unsigned int i = 0; i < object_count; i++) {
			if (objects[i]->get_tree() == node)
				return;
		}
		unite_tree(node->left);
		unite_tree(node->right);
		node->unite();
	}
}
