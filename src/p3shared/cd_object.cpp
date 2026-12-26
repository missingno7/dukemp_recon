// Collision objects over k-dop trees (0x3490-0x9099): queries, box and octahedron, triangle meshes, objects made of other ones. File name: ours.
// One unit: `operator-` of the vectors (0x5e10) stands behind functions of cd_box_t although cd_object_t calls it, and the lists of
// cd_multi_t::build_end have no unwind states, so their destructor was compiled before it (docs/linking.md).
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/if_rend.h"
#include "p3/p3_memory.h"
#include "p3/if_message.h"
#include "p3/if_tmr.h"
#include "heap.h"

// Collision object: queries over its k-dop tree (0x3420-0x569a).

static unsigned int tree_color_count = 6;
static unsigned long tree_colors[6] = { 0xff00008f, 0xff008f00, 0xff8f0000, 0xff8f8f00, 0xff008f8f, 0xff8f008f };
static unsigned int tree_color;  // index of the next one

// Draws the volumes of one level of the tree and the triangles below them.
static void draw_kdop_node(cd_object_t *object, kdop_node_t *node, unsigned long unused, unsigned long color, int depth, int level, bool box)
{
	vec3_t center;
	center.addm(vec3_t(node->min[0], node->min[1], node->min[2]), vec3_t(node->max[0], node->max[1], node->max[2]));
	center *= 0.5f;
	if (!rend_sphere_visible(center, vec3_dist(center, vec3_t(node->min[0], node->min[1], node->min[2]))))
		return;
	if (box && depth == level) {
		vec3_t p[8];
		vec3_t lo(node->min[0], node->min[1], node->min[2]);
		vec3_t hi(node->max[0], node->max[1], node->max[2]);
		p[0].set(lo[0], lo[1], hi[2]);
		p[1].set(hi[0], lo[1], hi[2]);
		p[2].set(hi[0], lo[1], lo[2]);
		p[3].set(lo[0], lo[1], lo[2]);
		p[4].set(lo[0], hi[1], hi[2]);
		p[5].set(hi[0], hi[1], hi[2]);
		p[6].set(hi[0], hi[1], lo[2]);
		p[7].set(lo[0], hi[1], lo[2]);
		rend_line_plain(color, p[0], p[1]);
		rend_line_plain(color, p[1], p[2]);
		rend_line_plain(color, p[2], p[3]);
		rend_line_plain(color, p[3], p[0]);
		rend_line_plain(color, p[4], p[5]);
		rend_line_plain(color, p[5], p[6]);
		rend_line_plain(color, p[6], p[7]);
		rend_line_plain(color, p[7], p[4]);
		rend_line_plain(color, p[0], p[4]);
		rend_line_plain(color, p[1], p[5]);
		rend_line_plain(color, p[3], p[7]);
		rend_line_plain(color, p[2], p[6]);
	}
	if (!node->left) {
		kdop_leaf_t *leaf = (kdop_leaf_t *)node;
		cd_trinfo_t info, other;
		info.request = cd_trinfo_t::POINTS | cd_trinfo_t::PLANE;
		other.request = cd_trinfo_t::POINTS;
		for (unsigned int i = 0; i < leaf->list.count; i++) {
			vec3_t middle, end;
			object->get_trinfo(leaf->list.index[i], &info, true);
			if (info.quad) {
				i++;
				object->get_trinfo(leaf->list.index[i], &other, true);
				rend_line_plain(color, *info.point[0], *info.point[1]);
				rend_line_plain(color, *info.point[1], *info.point[2]);
				rend_line_plain(color, *info.point[2], *other.point[2]);
				rend_line_plain(color, *other.point[2], *info.point[0]);
				middle.addm(*info.point[0], *info.point[1]);
				middle += *info.point[2];
				middle += *other.point[2];
				middle *= 0.25f;
			} else {
				rend_line_plain(color, *info.point[0], *info.point[1]);
				rend_line_plain(color, *info.point[1], *info.point[2]);
				rend_line_plain(color, *info.point[2], *info.point[0]);
				middle.addm(*info.point[0], *info.point[1]);
				middle += *info.point[2];
				middle *= 1.0f / 3.0f;
			}
			end.scaled_addm(middle, info.plane, 20.0f);
			rend_line_plain(color, middle, end);
		}
	} else {
		unsigned long left_color, right_color;
		if (depth != level - 1) {
			left_color = right_color = color;
		} else {
			left_color = tree_colors[tree_color];
			tree_color = (tree_color + 1) % tree_color_count;
			right_color = tree_colors[tree_color];
			tree_color = (tree_color + 1) % tree_color_count;
		}
		if (depth == 0) {
			draw_kdop_node(object, node->left, unused, left_color, 1, level, box);
			draw_kdop_node(object, node->right, unused, right_color, 1, level, box);
		} else {
			draw_kdop_node(object, node->left, unused, left_color, depth + 1, level, box);
			draw_kdop_node(object, node->right, unused, right_color, depth + 1, level, box);
		}
	}
}

void draw_kdop_tree(cd_object_t *object, kdop_node_t *node, int level, bool box)
{
	rend_set_projection_type((projection_mode_t)1);
	tree_color = 0;
	draw_kdop_node(object, node, 0xff0000ff, tree_colors[0], 0, level, box);
}

bool bad_kdop_tree(cd_object_t *object, kdop_node_t *node)
{
	bool bad = false;
	if (!node->left) {
		kdop_leaf_t *leaf = (kdop_leaf_t *)node;
		for (unsigned int i = 0; i < leaf->list.count && !bad; i++) {
			cd_trinfo_t info;
			info.request = cd_trinfo_t::POINTS;
			object->get_trinfo(leaf->list.index[i], &info, true);
			for (unsigned int j = 0; j < 3 && !bad; j++)
				bad |= node->excludes(*info.point[j]);
		}
	} else {
		bad |= node->excludes(*node->left);
		bad |= node->excludes(*node->right);
		if (!bad) {
			bad |= bad_kdop_tree(object, node->left);
			bad |= bad_kdop_tree(object, node->right);
		}
	}
	return bad;
}

// Collects all leaves.
bool cd_object_t::find_all(kdop_node_t *node)
{
	if (node->left) {
		bool l = find_all(node->left);
		bool r = find_all(node->right);
		return l || r;
	}
	((kdop_leaf_t *)node)->list.next = hits;
	hits = (kdop_leaf_t *)node;
	return true;
}

bool cd_object_t::query_all(kdop_node_t *node)
{
	hit_index = 0;
	hits = NULL;
	return get_tree() ? find_all(node ? node : get_tree()) : 0;
}

// Goes on to the leaf of the next triangle.
inline bool cd_object_t::next_leaf()
{
	while (hit_index >= (int)hits->list.count) {
		hits = hits->list.next;
		if (!hits)
			return false;
		hit_index = 0;
	}
	return true;
}

bool cd_object_t::all_report(cd_trinfo_t *info, int *index)
{
	if (!hits)
		return false;
	if (!next_leaf())
		return false;
	unsigned int *list = hits->list.index;
	get_trinfo(list[hit_index], info, true);
	if (index)
		*index = list[hit_index];
	hit_index++;
	return true;
}

// Collects the leaves that touch the volume of the query.
bool cd_object_t::find_kdop(kdop_node_t *node)
{
	if (!query.separated(*node)) {
		if (node->left) {
			bool l = find_kdop(node->left);
			bool r = find_kdop(node->right);
			return l || r;
		}
		((kdop_leaf_t *)node)->list.next = hits;
		hits = (kdop_leaf_t *)node;
		return true;
	}
	return false;
}

bool cd_object_t::query_box(const vec3_t &a, const vec3_t &b, kdop_node_t *node)
{
	hit_index = 0;
	hits = NULL;
	vec3_t lo, hi;
	lo = a;
	lo.minimum(b);
	hi = a;
	hi.maximum(b);
	KDOP_SET_BOX(query, lo, hi);
	return get_tree() ? find_kdop(node ? node : get_tree()) : 0;
}

bool cd_object_t::query_kdop(const kdop_node_t &volume, kdop_node_t *node)
{
	hit_index = 0;
	hits = NULL;
	query = volume;
	return get_tree() ? find_kdop(node ? node : get_tree()) : 0;
}

bool cd_object_t::kdop_report(cd_trinfo_t *info, int *index)
{
	if (!hits)
		return false;
	unsigned int *list;
	for (;;) {
		if (!next_leaf())
			return false;
		list = hits->list.index;
		info->request |= cd_trinfo_t::POINTS;
		get_trinfo(list[hit_index], info, true);
		if (hits->list.count <= 1)
			break;
		kdop_node_t volume;
		int i;
		KDOP_RESET(volume);
		KDOP_ADD_POINT(volume, *info->point[0]);
		KDOP_ADD_POINT(volume, *info->point[1]);
		KDOP_ADD_POINT(volume, *info->point[2]);
		if (!volume.separated(query))
			break;
		hit_index++;
	}
	if (index)
		*index = list[hit_index];
	hit_index++;
	return true;
}

// Does the line cross one of the two sides of the box that are perpendicular to this axis?
bool cd_object_t::ray_hits_side(const kdop_node_t *node, int axis, int u, int v)
{
	vec3_t lo, hi;
	lo = vec3_t(node->min[0], node->min[1], node->min[2]);
	hi = vec3_t(node->max[0], node->max[1], node->max[2]);
	if ((ray_from[axis] < hi[axis]) != (ray_to[axis] < hi[axis])) {
		float t = (hi[axis] - ray_from[axis]) * ray_inverse[axis];
		float c = t * ray_delta[u] + ray_from[u];
		if (c <= hi[u] && c >= lo[u]) {
			c = t * ray_delta[v] + ray_from[v];
			if (c <= hi[v] && c >= lo[v])
				return true;
		}
	}
	if ((ray_from[axis] < lo[axis]) != (ray_to[axis] < lo[axis])) {
		float t = (lo[axis] - ray_from[axis]) * ray_inverse[axis];
		float c = t * ray_delta[u] + ray_from[u];
		if (c <= hi[u] && c >= lo[u]) {
			c = t * ray_delta[v] + ray_from[v];
			if (c <= hi[v] && c >= lo[v])
				return true;
		}
	}
	return false;
}

bool cd_object_t::ray_hits(const kdop_node_t *node)
{
	if (!query.separated(*node)) {
		bool inside = node->contains(ray_from) || node->contains(ray_to);
		if (inside)
			return true;
		return ray_hits_side(node, 0, 2, 1) || ray_hits_side(node, 2, 0, 1) || ray_hits_side(node, 1, 0, 2);
	}
	return false;
}

// Collects the leaves that the line meets.
bool cd_object_t::find_ray(kdop_node_t *node)
{
	if (!ray_hits(node))
		return false;
	if (node->left) {
		bool l = find_ray(node->left);
		bool r = find_ray(node->right);
		return l || r;
	}
	((kdop_leaf_t *)node)->list.next = hits;
	hits = (kdop_leaf_t *)node;
	return true;
}

bool cd_object_t::query_ray(const vec3_t &from, const vec3_t &to, kdop_node_t *node)
{
	hit_index = 0;
	hits = NULL;
	ray_from = from;
	ray_to = to;
	ray_delta.subm(ray_to, ray_from);
	for (int i = 0; i < 3; i++) {
		if (fabs(ray_delta[i]) > 0.00001f)
			ray_inverse[i] = 1.0f / ray_delta[i];
		else
			ray_inverse[i] = 0.0f;
	}
	KDOP_RESET(query);
	KDOP_ADD_POINT(query, from);
	KDOP_ADD_POINT(query, to);
	return get_tree() ? find_ray(node ? node : get_tree()) : 0;
}

// Intersection of the line with a triangle after Moeller and Trumbore.
bool cd_object_t::ray_triangle(const vec3_t &a, const vec3_t &b, const vec3_t &c, float *t)
{
	vec3_t dir = ray_delta;
	vec3_t from = ray_from;
	vec3_t e1, e2, p, q, s;
	e1 = b - a;
	e2 = c - a;
	vec3_cross(&p, dir, e2);
	float det = vec3_dot(e1, p);
	float u, v;
	if (det > 0.000001f) {
		s = from - a;
		u = vec3_dot(s, p);
		if (u < 0.0f || u > det)
			return false;
		vec3_cross(&q, s, e1);
		v = vec3_dot(dir, q);
		if (v < 0.0f || u + v > det)
			return false;
	} else if (det < -0.000001f) {
		s = from - a;
		u = vec3_dot(s, p);
		if (u > 0.0f || u < det)
			return false;
		vec3_cross(&q, s, e1);
		v = vec3_dot(dir, q);
		if (v > 0.0f || u + v < det)
			return false;
	} else
		return false;
	float r = vec3_dot(e2, q) * (1.0f / det);
	*t = r;
	if (r < 0.0f || r > 1.0f)
		return false;
	return true;
}

bool cd_object_t::ray_report(cd_trinfo_t *info, float *t, int *index)
{
	if (!hits)
		return false;
	unsigned int *list;
	for (;;) {
		if (!next_leaf())
			return false;
		list = hits->list.index;
		info->request |= cd_trinfo_t::POINTS;
		get_trinfo(list[hit_index], info, true);
		if (ray_triangle(*info->point[0], *info->point[1], *info->point[2], t))
			break;
		hit_index++;
	}
	if (index)
		*index = list[hit_index];
	hit_index++;
	return true;
}

// Computes the volumes of the tree again, for example after its triangles were moved.
void cd_object_t::recomp_tree(kdop_node_t *node)
{
	int i;
	if (!node) {
		recomp_tree(get_tree());
		return;
	}
	if (!node->left) {
		cd_trinfo_t info;
		info.request = cd_trinfo_t::POINTS;
		kdop_leaf_t *leaf = (kdop_leaf_t *)node;
		kdop_list_t *list = &leaf->list;
		KDOP_RESET(*leaf);
		for (i = 0; i < list->count; i++) {
			get_trinfo(list->index[i], &info, true);
			KDOP_ADD_POINT(*leaf, *info.point[0]);
			KDOP_ADD_POINT(*leaf, *info.point[1]);
			KDOP_ADD_POINT(*leaf, *info.point[2]);
		}
	} else {
		recomp_tree(node->left);
		recomp_tree(node->right);
		node->unite();
	}
}

// Collision box and octahedron (0x56a0-0x6b5f).

// corners of the triangles, two for each side
static int box_triangles[12][3] = {
	{ 2, 6, 5 }, { 2, 5, 1 }, { 4, 7, 3 }, { 4, 3, 0 }, { 4, 5, 6 }, { 4, 6, 7 },
	{ 3, 2, 1 }, { 3, 1, 0 }, { 0, 1, 5 }, { 0, 5, 4 }, { 6, 2, 3 }, { 6, 3, 7 }
};
static int box_planes[12] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5 };
static int octahedron_triangles[8][3] = {
	{ 0, 1, 2 }, { 0, 2, 3 }, { 0, 3, 4 }, { 0, 4, 1 }, { 5, 2, 1 }, { 5, 3, 2 }, { 5, 4, 3 }, { 5, 1, 4 }
};

cd_box_t::cd_box_t()
{
	tree = NULL;
	set_shape(vec3_t(-0.5f, -0.5f, -0.5f), vec3_t(0.5f, 0.5f, 0.5f), -1, NULL);
}

cd_box_t::cd_box_t(const vec3_t &a, const vec3_t &b, int mat, quat_t *q)
{
	tree = NULL;
	set_shape(a, b, mat, q);
}

cd_box_t::~cd_box_t()
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
}

void cd_box_t::rotate_tree(const quat_t &q)
{
	int i;
	points[0].set(lo[0], lo[1], hi[2]);
	points[1].set(hi[0], lo[1], hi[2]);
	points[2].set(hi[0], lo[1], lo[2]);
	points[3].set(lo[0], lo[1], lo[2]);
	points[4].set(lo[0], hi[1], hi[2]);
	points[5].set(hi[0], hi[1], hi[2]);
	points[6].set(hi[0], hi[1], lo[2]);
	points[7].set(lo[0], hi[1], lo[2]);
	planes[0].set(1.0f, 0.0f, 0.0f, hi[0]);
	planes[1].set(-1.0f, 0.0f, 0.0f, -lo[0]);
	planes[2].set(0.0f, 1.0f, 0.0f, hi[1]);
	planes[3].set(0.0f, -1.0f, 0.0f, -lo[1]);
	planes[4].set(0.0f, 0.0f, 1.0f, hi[2]);
	planes[5].set(0.0f, 0.0f, -1.0f, -lo[2]);
	KDOP_RESET(*tree);
	if (!(q[3] >= 0.9999999999)) {
		matrix_t m;
		q.get_matrix(&m);
		for (i = 0; i < 8; i++) {
			mult_point_matrix(&points[i], &points[i], &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			KDOP_ADD_POINT(*tree, points[i]);
		}
		for (i = 0; i < 6; i++)
			transform_plane(&planes[i], m);
	} else {
		vec3_t a, b;
		a = lo;
		a.minimum(hi);
		b = lo;
		b.maximum(hi);
		KDOP_SET_BOX(*tree, a, b);
	}
	for (i = 0; i < 5; i++) {
		tree->min[i] -= 1.0f;
		tree->max[i] += 1.0f;
	}
}

void cd_box_t::set_shape(const vec3_t &a, const vec3_t &b, int mat, quat_t *q)
{
	lo = a;
	lo.minimum(b);
	hi = a;
	hi.maximum(b);
	material = mat;
	if (!tree) {
		tree = (kdop_leaf_t *)mem_sys_alloc(sizeof(kdop_leaf_t) + 11 * sizeof(int));
		tree->left = NULL;
		tree->right = NULL;
		kdop_list_t *list = &tree->list;
		list->count = 12;
		for (int i = 0; i < 12; i++)
			list->index[i] = i;
	}
	quat_t none(vec3_t(0.0f, 1.0f, 0.0f), 0.0f);
	rotate_tree(q ? *q : none);
}

void cd_box_t::get_trinfo(int index, cd_trinfo_t *info, bool global)
{
	if (global && parent) {
		parent->get_trinfo(index, info, global);
		return;
	}
	info->quad = !(index & 1);
	if (info->request & cd_trinfo_t::POINTS) {
		info->point[0] = &points[box_triangles[index][0]];
		info->point[1] = &points[box_triangles[index][1]];
		info->point[2] = &points[box_triangles[index][2]];
	}
	if (info->request & cd_trinfo_t::MATERIAL)
		info->material = material;
	if (info->request & cd_trinfo_t::PLANE)
		info->plane = planes[box_planes[index]];
	info->index = index;
}

int cd_box_t::check_plane(const vec4_t &plane)
{
	int left = 0, right = 0;
	for (int i = 0; i < 8; i++) {
		if (left && right)
			break;
		if (point_right(points[i], plane, 0.0001f))
			right++;
		else if (point_left(points[i], plane, 0.0001f))
			left++;
		else
			return 0;
	}
	if (!left)
		return 1;
	return right ? 0 : -1;
}

cd_8hedr_t::cd_8hedr_t()
{
	tree = NULL;
	set_shape(vec3_t(-0.5f, -0.5f, -0.5f), vec3_t(0.5f, 0.5f, 0.5f), -1, NULL);
}

cd_8hedr_t::cd_8hedr_t(const vec3_t &a, const vec3_t &b, int mat, quat_t *q)
{
	tree = NULL;
	set_shape(a, b, mat, q);
}

cd_8hedr_t::~cd_8hedr_t()
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
}

void cd_8hedr_t::rotate_tree(const quat_t &q)
{
	int i;
	vec3_t c;
	// the parentheses count for the order of the instructions; lo + hi gives other bytes
	c[0] = (lo[0] + hi[0]);
	c[1] = (lo[1] + hi[1]);
	c[2] = (lo[2] + hi[2]);
	c *= 0.5f;
	points[0].set(c[0], lo[1], c[2]);
	points[1].set(lo[0], c[1], lo[2]);
	points[2].set(hi[0], c[1], lo[2]);
	points[3].set(hi[0], c[1], hi[2]);
	points[4].set(lo[0], c[1], hi[2]);
	points[5].set(c[0], hi[1], c[2]);
	for (i = 0; i < 8; i++) {
		int *t = octahedron_triangles[i];
		points_compute_equation(points[t[0]], points[t[2]], points[t[1]], &planes[i], 0.0f);
	}
	KDOP_RESET(*tree);
	if (!(q[3] >= 0.9999999999)) {
		matrix_t m;
		q.get_matrix(&m);
		for (i = 0; i < 6; i++) {
			mult_point_matrix(&points[i], &points[i], &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			KDOP_ADD_POINT(*tree, points[i]);
		}
		for (i = 0; i < 8; i++)
			transform_plane(&planes[i], m);
	} else {
		vec3_t a, b;
		V_ASSERT(1);  // a check that is compiled out; its condition is unknown
		a = lo;
		a.minimum(hi);
		b = lo;
		b.maximum(hi);
		KDOP_SET_BOX(*tree, a, b);
	}
	for (i = 0; i < 5; i++) {
		tree->min[i] -= 1.0f;
		tree->max[i] += 1.0f;
	}
}

void cd_8hedr_t::set_shape(const vec3_t &a, const vec3_t &b, int mat, quat_t *q)
{
	lo = a;
	lo.minimum(b);
	hi = a;
	hi.maximum(b);
	material = mat;
	if (!tree) {
		tree = (kdop_leaf_t *)mem_sys_alloc(sizeof(kdop_leaf_t) + 7 * sizeof(int));
		tree->left = NULL;
		tree->right = NULL;
		kdop_list_t *list = &tree->list;
		list->count = 8;
		for (int i = 0; i < 8; i++)
			list->index[i] = i;
	}
	quat_t none(vec3_t(0.0f, 1.0f, 0.0f), 0.0f);
	rotate_tree(q ? *q : none);
}

void cd_8hedr_t::get_trinfo(int index, cd_trinfo_t *info, bool global)
{
	if (global && parent) {
		parent->get_trinfo(index, info, global);
		return;
	}
	info->quad = false;
	if (info->request & cd_trinfo_t::POINTS) {
		info->point[0] = &points[octahedron_triangles[index][0]];
		info->point[1] = &points[octahedron_triangles[index][1]];
		info->point[2] = &points[octahedron_triangles[index][2]];
	}
	if (info->request & cd_trinfo_t::MATERIAL)
		info->material = material;
	if (info->request & cd_trinfo_t::PLANE)
		info->plane = planes[index];
	info->index = index;
}

int cd_8hedr_t::check_plane(const vec4_t &plane)
{
	int left = 0, right = 0;
	for (int i = 0; i < 6; i++) {
		if (left && right)
			break;
		if (point_right(points[i], plane, 0.0001f))
			right++;
		else if (point_left(points[i], plane, 0.0001f))
			left++;
		else
			return 0;
	}
	if (!left)
		return 1;
	return right ? 0 : -1;
}

kdop_node_t *cd_box_t::get_tree()
{
	return tree;
}

kdop_node_t *cd_8hedr_t::get_tree()
{
	return tree;
}

// Collision object made of triangle meshes (0x6b60-0x821f).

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
	vec3_t left_hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vec3_t right_hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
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
		return s->count * sizeof(int) + sizeof(kdop_leaf_t) - sizeof(int);
	return measure(s->left, nodes) + measure(s->right, nodes) + sizeof(kdop_node_t);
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
		*memory += s->count * sizeof(int) + sizeof(kdop_leaf_t) - sizeof(int);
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

// Collision object that is made of other ones (0x8220-0x9099).

struct cd_object_item_t {  // object to sort into the tree; names ours
	int unk_0;
	int object;     // 0x4
	vec3_t center;  // 0x8
	vec3_t lo;      // 0x14
	vec3_t hi;      // 0x20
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
	items.init_mm(sizeof(cd_object_item_t), 0x200, &item_mm);
	nodes.init_mm(sizeof(cd_split_t), 0x40, &node_mm);
	for (unsigned int i = 0; i < object_count; i++) {
		cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(items.append());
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
		cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(n);
		mean += item->center;
		c++;
	}
	mean /= (float)c;
	int axis;
	{
		vec3_t var;
		var.set(0.0f, 0.0f, 0.0f);
		for (n = first->next; n != last; n = n->next) {
			cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(n);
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
	vec3_t left_hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vec3_t right_hi(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	vdatalist_t::node_t *middle = NULL;
	n = first->next;
	do {
		cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(n);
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
			cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(items->get_next(s->first));
			return objects[item->object]->get_tree();
		}
		if (s->count == 2) {
			*memory += sizeof(kdop_node_t);
			node->left = NULL;
			node->right = NULL;
			vdatalist_t::node_t *n = items->get_next(s->first);
			cd_object_item_t *item = (cd_object_item_t *)vdatalist_t::get_data(n);
			node->left = objects[item->object]->get_tree();
			n = items->get_next(n);
			item = (cd_object_item_t *)vdatalist_t::get_data(n);
			node->right = objects[item->object]->get_tree();
			for (int i = 0; i < 5; i++) {
				node->min[i] = kdop_min(node->left->min[i], node->right->min[i]);
				node->max[i] = kdop_max(node->left->max[i], node->right->max[i]);
			}
		}
		if (!node->right) {
			kdop_leaf_t *leaf = (kdop_leaf_t *)*memory;
			*memory += sizeof(kdop_leaf_t) - sizeof(int);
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
