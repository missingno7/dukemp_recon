// Collision object made of triangle meshes (0x6b60-0x821f). File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/p3_memory.h"
#include "p3/if_message.h"
#include "p3/if_tmr.h"
#include "heap.h"

struct cd_item_t {  // triangle to sort into the tree; names ours
	unsigned short mesh;  // 0x0
	int first;            // 0x4  first index
	vec3_t center;        // 0x8
	vec3_t lo;            // 0x14
	vec3_t hi;            // 0x20
};

struct cd_split_t {  // node of the tree while it is built; names ours
	cd_split_t *left;             // 0x0
	cd_split_t *right;            // 0x4
	vdatalist_t::node_t *first;   // 0x8  list nodes around the triangles of a leaf
	vdatalist_t::node_t *last;    // 0xc
	int count;                    // 0x10
	vec3_t lo;                    // 0x14
	vec3_t hi;                    // 0x20
};

cd_mesh_t::cd_mesh_t(float size, int triangles, unsigned int grow)
{
	tree = NULL;
	min_size = size;
	max_triangles = triangles;
	mesh_grow = grow;
	meshes = NULL;
	mesh_count = 0;
	mesh_limit = 0;
	build_begin(false);
}

cd_mesh_t::~cd_mesh_t()
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
	if (mesh_limit) {
		if (copy_points) {
			for (unsigned int i = 0; i < mesh_count; i++)
				mem_sys_free(meshes[i].points);
		}
		mem_sys_free(meshes);
		meshes = NULL;
		mesh_count = 0;
		mesh_limit = 0;
	}
}

kdop_node_t *cd_mesh_t::get_tree()
{
	return tree;
}

void cd_mesh_t::build_begin(bool copy)
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
	if (copy_points) {
		for (unsigned int i = 0; i < mesh_count; i++)
			mem_sys_free(meshes[i].points);
	}
	mesh_count = 0;
	built = false;
	copy_points = copy;
}

bool cd_mesh_t::build_mesh(vec3_t *points, unsigned int count, unsigned long *indices, unsigned int num_indices)
{
	if (built) {
		message("<cd_mesh_t> error: cannot build mesh, missing build_begin");
		return false;
	}
	if (mesh_count == 0xfff) {
		message("<cd_mesh_t> error: cannot build another mesh, mesh limit (0xfff) hit");
		return false;
	}
	if (mesh_limit == mesh_count) {
		cd_mesh_entry_t *more = (cd_mesh_entry_t *)mem_sys_alloc((mesh_limit + mesh_grow) * sizeof(cd_mesh_entry_t));
		if (!more) {
			message("<cd_mesh_t> error: cannot allocate enough memory for mesh");
			return false;
		}
		mesh_limit += mesh_grow;
		memcpy(more, meshes, mesh_count * sizeof(cd_mesh_entry_t));
		mem_sys_free(meshes);
		meshes = more;
	}
	meshes[mesh_count].source = points;
	meshes[mesh_count].count = count;
	meshes[mesh_count].indices = indices;
	meshes[mesh_count].num_indices = num_indices;
	if (copy_points) {
		unsigned int size = count * sizeof(vec3_t);
		meshes[mesh_count].points = (vec3_t *)mem_sys_alloc(size);
		mm_memcpy(meshes[mesh_count].points, meshes[mesh_count].source, size);
	} else
		meshes[mesh_count].points = meshes[mesh_count].source;
	mesh_count++;
	return true;
}

void cd_mesh_t::build_end()
{
	if (built)
		return;
	unsigned __int64 start = tmr_read();
	bmem_manager item_mm;
	bmem_manager node_mm;
	vdatalist_t items;
	vdatalist_t nodes;
	vec3_t lo(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	items.init_mm(sizeof(cd_item_t), 0x200, &item_mm);
	nodes.init_mm(sizeof(cd_split_t), 0x40, &node_mm);
	for (unsigned int i = 0; i < mesh_count; i++) {
		cd_mesh_entry_t *m = meshes;
		vec3_t *points = meshes[i].points;
		unsigned long *indices = m[i].indices;
		unsigned int num_indices = m[i].num_indices;
		for (unsigned int j = 0; j < num_indices; j += 3) {
			vdatalist_t::node_t *n = items.append();
			cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
			item->mesh = (unsigned short)i;
			item->first = j;
			vec3_t &center = item->center;
			center.addm(points[indices[0]], points[indices[1]]);
			center += points[indices[2]];
			center *= 1.0f / 3.0f;
			item->lo.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
			item->hi.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
			for (int k = 0; k < 3; k++) {
				item->lo.minimum(points[*indices]);
				item->hi.maximum(points[*indices]);
				indices++;
			}
			lo.minimum(item->lo);
			hi.maximum(item->hi);
		}
	}
	int count = items.get_count();
	cd_split_t *root = split(&nodes, &items, items.insert(), items.append(), count, lo, hi, 0, false);
	int node_count = 0;
	int min_depth = 0x7fffffff;
	int max_depth = -0x7fffffff;
	int total_depth = 0;
	int leaves = 0;
	int size = measure(root, &node_count);
	char *memory = (char *)mem_sys_alloc(size);
	tree = make_tree(&items, root, &memory, memory + size, 0, &min_depth, &max_depth, &total_depth, &leaves);
	items.remove_all();
	nodes.remove_all();
	message("<cd_mesh_t> build %d-dop %d trigs in %d ms [%d nodes %d leaves depth (%d->%d ~ %.1f) size %.1f kB]", 10, count, (int)((tmr_read() - start) / 1000),
		node_count, leaves, min_depth, max_depth, (float)total_depth / leaves, size * (1.0f / 1024.0f));
	built = true;
}

// Divides the triangles between first and last at their mean position, along the axis in which they vary most.
cd_split_t *cd_mesh_t::split(vdatalist_t *nodes, vdatalist_t *items, vdatalist_t::node_t *first, vdatalist_t::node_t *last,
	int count, const vec3_t &lo, const vec3_t &hi, int depth, bool leaf)
{
	vec3_t size(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]);
	if (leaf || (size[0] <= min_size && size[1] <= min_size && size[2] <= min_size) || count <= max_triangles) {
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
	vdatalist_t::node_t *middle = NULL;
	int left_count = 0;
	vec3_t left_lo;
	left_lo.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t right_lo;
	right_lo.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	vec3_t left_hi;
	left_hi.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vec3_t right_hi;
	right_hi.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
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
	if (left_count == 0 || left_count == count)
		return split(nodes, items, first, last, count, lo, hi, depth + 1, true);
	middle = items->append(middle);
	cd_split_t *s = (cd_split_t *)vdatalist_t::get_data(nodes->append());
	s->left = split(nodes, items, first, middle, left_count, left_lo, left_hi, depth + 1, false);
	s->right = split(nodes, items, middle, last, count - left_count, right_lo, right_hi, depth + 1, false);
	s->last = s->first = NULL;
	s->lo = lo;
	s->hi = hi;
	s->count = count;
	return s;
}

// Counts the nodes that make_tree() creates, and returns their size in bytes.
int cd_mesh_t::measure(const cd_split_t *s, int *nodes)
{
	++*nodes;
	if (!s->left)
		return s->count * sizeof(int) + 0x38;
	return measure(s->left, nodes) + measure(s->right, nodes) + sizeof(kdop_node_t);
}

void cd_mesh_t::get_trinfo(int index, cd_trinfo_t *info, bool global)
{
	if (global && parent) {
		parent->get_trinfo(index, info, global);
		return;
	}
	info->quad = false;
	int mesh = index >> 20;
	int first = index & 0xfffff;
	vec3_t *points = meshes[mesh].points;
	unsigned long *indices = meshes[mesh].indices;
	if (info->request & cd_trinfo_t::POINTS) {
		info->point[0] = &points[indices[first]];
		info->point[1] = &points[indices[first + 1]];
		info->point[2] = &points[indices[first + 2]];
	}
	if (info->request & cd_trinfo_t::MATERIAL)
		info->material = -1;
	if (info->request & cd_trinfo_t::PLANE)
		points_compute_equation(points[indices[first]], points[indices[first + 2]], points[indices[first + 1]], &info->plane, 0.0f);
	info->index = index;
}

int cd_mesh_t::check_plane(const vec4_t &plane)
{
	int left = 0, right = 0;
	for (unsigned int i = 0; i < mesh_count; i++) {
		for (unsigned int j = 0; j < meshes[i].count; j++) {
			if (left && right)
				break;
			if (point_right(meshes[i].points[j], plane, 0.0001f))
				right++;
			else if (point_left(meshes[i].points[j], plane, 0.0001f))
				left++;
			else
				return 0;
		}
	}
	if (!left)
		return 1;
	return right ? 0 : -1;
}

void cd_mesh_t::rotate_tree(const quat_t &q)
{
	unsigned int i;
	if (copy_points) {
		if (!(q[3] >= 0.9999999999)) {
			matrix_t m;
			q.get_matrix(&m);
			for (i = 0; i < mesh_count; i++)
				mult_point_matrix(meshes[i].points, meshes[i].source, &m, meshes[i].count, sizeof(vec3_t), sizeof(vec3_t));
		} else {
			for (i = 0; i < mesh_count; i++)
				mm_memcpy(meshes[i].points, meshes[i].source, meshes[i].count * sizeof(vec3_t));
		}
		recomp_tree(tree);
	} else
		message("WARNING: cd_mesh_t collision data rotation not supported");
}

// Writes a node of the built tree and its children to the memory of the mesh.
kdop_node_t *cd_mesh_t::make_tree(vdatalist_t *items, const cd_split_t *s, char **memory, char *end, int depth,
	int *min_depth, int *max_depth, int *total_depth, int *leaves)
{
	kdop_node_t *node = (kdop_node_t *)*memory;
	if (!s->left) {
		++*leaves;
		*total_depth += depth;
		*min_depth = *min_depth < depth ? *min_depth : depth;
		*max_depth = *max_depth > depth ? *max_depth : depth;
		*memory += s->count * sizeof(int) + 0x38;
		node->left = NULL;
		node->right = NULL;
		int i;
		KDOP_RESET(*node);
		kdop_leaf_t *leaf = (kdop_leaf_t *)node;
		kdop_list_t *list = &leaf->list;
		list->count = s->count;
		if (s->count) {
			vdatalist_t::node_t *n = items->get_next(s->first);
			cd_trinfo_t info;
			info.request = cd_trinfo_t::POINTS;
			unsigned int *index = list->index;
			do {
				cd_item_t *item = (cd_item_t *)vdatalist_t::get_data(n);
				int triangle = (item->mesh << 20) | item->first;
				*index++ = triangle;
				n = items->get_next(n);
				get_trinfo(triangle, &info, true);
				KDOP_ADD_POINT(*node, *info.point[0]);
				KDOP_ADD_POINT(*node, *info.point[1]);
				KDOP_ADD_POINT(*node, *info.point[2]);
			} while (n != s->last);
		}
		for (i = 0; i < 5; i++) {
			node->min[i] -= 1.0f;
			node->max[i] += 1.0f;
		}
	} else {
		*memory += sizeof(kdop_node_t);
		node->left = make_tree(items, s->left, memory, end, depth + 1, min_depth, max_depth, total_depth, leaves);
		node->right = make_tree(items, s->right, memory, end, depth + 1, min_depth, max_depth, total_depth, leaves);
		node->unite();
	}
	return node;
}
