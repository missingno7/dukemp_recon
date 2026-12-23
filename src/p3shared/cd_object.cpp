// Collision object: queries over its k-dop tree (0x3420-0x569a). File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/if_rend.h"
#include "heap.h"

bool cd_object_t::box_report(cd_trinfo_t *info, int *index)
{
	return kdop_report(info, index);
}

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
