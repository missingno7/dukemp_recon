// Collision box and octahedron (0x56a0-0x6b5f). File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "heap.h"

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
