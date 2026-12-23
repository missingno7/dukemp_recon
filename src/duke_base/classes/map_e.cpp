// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "game/gen/map_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"

map_e::map_e()
{
	stamp = 0;
	cdata = (cdata_t *)mem_sys_alloc(sizeof(cdata_t));
	cdata->count = 0;
	cdata->next = 0;
	unk_adc = 0;
	unk_ad8 = 0;
	packets = 0;
	mass.priority = 9999;
}

const char *map_e::get_classname()
{
	return "map";
}

map_e::~map_e()
{
	mem_sys_free(cdata);
}

void map_e::destroy()
{
	if (mesh_item) {
		ci_unlock(mesh_item);
		ci_dec_refs(mesh_item);
	}
	if (visible_item) {
		ci_unlock(visible_item);
		ci_dec_refs(visible_item);
	}
	if (box_item) {
		if (ci_get_mem_nofail(box_item))
			ci_unlock(box_item);
		ci_dec_refs(box_item);
	}
}

void map_e::pre_init()
{
	char path[256];

	v_snprintf(path, sizeof(path), "%s/%s", this->path, "mesh.gdt");
	mesh_item = mm_get_resource_fld(path, this, create_mesh_table);
	if (mesh_item) {
		if (!ci_get_mem_nofail(mesh_item)) {
			ci_dec_refs(mesh_item);
			mesh_item = 0;
			server->signal((proc_signal_t)1);
			return;
		}
		ci_lock(mesh_item);
		mesh_item->name_hash++;
	}
	v_snprintf(path, sizeof(path), "%s/%s", this->path, "vtree.bsp");
	visible_item = mm_get_resource_fld(path, this, create_visible_tree);
	if (visible_item) {
		if (!ci_get_mem_nofail(visible_item)) {
			ci_dec_refs(visible_item);
			visible_item = 0;
			server->signal((proc_signal_t)1);
			return;
		}
		ci_lock(visible_item);
		visible_item->name_hash++;
	}
	v_snprintf(path, sizeof(path), "%s/%s", this->path, "aabb.bsp");
	box_item = mm_get_resource_fld(path, this, create_box_tree);
	if (box_item && ci_get_mem_nofail(box_item))
		ci_lock(box_item);
	server->world = this;
	object_e::pre_init();
}

void map_e::vf_103(mesh_t *mesh, rpacket_t *packet)
{
}

void map_e::client_init()
{
	char path[256];

	v_snprintf(path, sizeof(path), "%s/%s", this->path, "lightmap");
	lightmap_item = mm_get_resource_fld(path, this, create_lightmap);
	if (lightmap_item) {
		if (!ci_get_mem_nofail(lightmap_item)) {
			ci_dec_refs(lightmap_item);
			lightmap_item = 0;
			server->signal((proc_signal_t)1);
			return;
		}
		ci_lock(lightmap_item);
		lightmap_item->name_hash++;
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_nofail(mesh_item);
	ci_inc_refs(mesh_item);
	packets = (rpacket_t **)mem_sys_alloc(table->count * sizeof(rpacket_t *));
	for (unsigned int i = 0; i < table->count; i++) {
		mesh_t *mesh = table->meshes[i];
		packets[i] = rend_alloc_packet();
		rpacket_t *packet = packets[i];
		if (mesh->copy_lmap)
			packet->desc = &map_mesh_lmap_desc;
		else if ((unsigned int)mesh->lmap->user_p > 1)
			packet->desc = &map_mesh_light_desc;
		else
			packet->desc = &map_mesh_desc;
		packet->driver = &map_packet_driver;
		packet->flags = 0x19;
		vf_103(mesh, packet);
		packet->set_item(mesh_item);
		packet->user[0] = (void *)i;
	}
}

void map_e::client_destroy()
{
	if (lightmap_item) {
		ci_unlock(lightmap_item);
		ci_dec_refs(lightmap_item);
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_nofail(mesh_item);
	for (unsigned int i = 0; i < table->count; i++)
		packets[i]->dec_refs();
	mem_sys_free(packets);
	packets = 0;
	ci_dec_refs(mesh_item);
}

// True if a light of the lightmap has changed since it was added the last time.
inline bool lights_changed(hbmp_t *bitmap)
{
	for (; bitmap; bitmap = bitmap->next) {
		if (bitmap->l.ctrl && bitmap->l.ctrl->change > bitmap->l.stamp)
			return true;
	}
	return false;
}

// Draws one mesh; its lightmap is mixed again when one of its lights has changed.
void map_e::vf_105(unsigned int index, mesh_t *mesh, c_item_t *shader_item)
{
	if (mesh->planar) {
		vec3_t camera;
		shader_t *shader = (shader_t *)ci_get_mem_nofail(shader_item);
		if (!shader->pass_count)
			return;
		if (shader->pass_table->flags & 0x18) {
			rend_get_camera(&camera);
			if (point_left(camera, mesh->plane))
				return;
		}
		if (shader->pass_table->flags & 0x14) {
			rend_get_camera(&camera);
			if (point_right(camera, mesh->plane))
				return;
		}
	}
	if (mesh->index_count) {
		r_proto_t *proto = rend_alloc_proto(1);
		proto->set_packet(packets[index]);
		proto->set_shader(shader_item);
		proto->type = (g_type)0;
		if (mesh->lmap) {
			if (mesh->copy_lmap) {
				proto->set_lmap(mesh->lmap);
			} else {
				hbmp_t *bitmap = (hbmp_t *)ci_get_mem_nofail(mesh->lmap);
				if (lights_changed(bitmap->next)) {
					unsigned char *dest = (unsigned char *)mesh->colors;
					unsigned char *source = (unsigned char *)bitmap->surface;
					for (unsigned int i = mesh->vertex_count; i != 0; i--) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						dest += 4;
						source += 4;
					}
					for (bitmap = bitmap->next; bitmap; bitmap = bitmap->next) {
						light_e *light = bitmap->l.ctrl;
						if (light) {
							unsigned long scale = light->mass.scale;
							if (scale < 0xffff) {
								if (scale > 0)
									rgb_stream_scaled_add_noalpha(mesh->colors, mesh->colors, (unsigned long *)bitmap->surface, (unsigned char)(scale >> 8), bitmap->x_size * bitmap->y_size);
							} else
								rgb_stream_add_noalpha(mesh->colors, mesh->colors, (unsigned long *)bitmap->surface, bitmap->x_size * bitmap->y_size);
							bitmap->l.stamp = light->change;
						} else
							rgb_stream_add_noalpha(mesh->colors, mesh->colors, (unsigned long *)bitmap->surface, bitmap->x_size * bitmap->y_size);
					}
				}
			}
		}
		rend_queue_proto(proto);
	}
}

// Draws the meshes of a sector tree that can be seen, each mesh once per frame.
void map_e::vf_104(sector_node_t *node)
{
	if (!rend_sphere_visible(node->center, node->radius))
		return;
	if (node->back || node->front) {
		vf_104(node->back);
		vf_104(node->front);
		return;
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_val(mesh_item);
	unsigned short *index = node->list.indexes;
	for (int i = node->list.count; i != 0; i--, index++) {
		mesh_t *mesh = table->meshes[*index];
		if (mesh->stamp != stamp) {
			mesh->stamp = stamp;
			if (mesh->max_dist) {
				if (rend_sphere_visible_dist(mesh->center, mesh->radius, mesh->max_dist))
					vf_105(*index, mesh, mesh->shader);
			} else if (rend_sphere_visible(mesh->center, mesh->radius))
				vf_105(*index, mesh, mesh->shader);
		}
	}
}

void map_e::vf_106(const vec3_t &pos)
{
	stamp++;
	if (!mesh_item) {
		error("no geometry present!");
		return;
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_fix(mesh_item);
	if (lightmap_item)
		ci_fix(lightmap_item);
	visible_tree_t *tree;
	if (!visible_item || !(tree = (visible_tree_t *)ci_get_mem_fix(visible_item))) {
		for (unsigned int i = 0; i < table->count; i++) {
			mesh_t *mesh = table->meshes[i];
			if (mesh->always && mesh->stamp != stamp) {
				mesh->stamp = stamp;
				if (mesh->max_dist) {
					if (rend_sphere_visible_dist(mesh->center, mesh->radius, mesh->max_dist))
						vf_105(i, mesh, mesh->shader);
				} else if (rend_sphere_visible(mesh->center, mesh->radius))
					vf_105(i, mesh, mesh->shader);
			}
		}
	} else {
		visible_node_t *node = tree->root;
		while (node->back)
			node = point_right(pos, *(const vec4_t *)node->plane) ? node->front : node->back;
		unsigned short *index = node->list.indexes;
		for (unsigned int i = node->list.count; i > 0; i--)
			vf_104(tree->sectors[*index++]->tree);
		ci_unfix(visible_item);
	}
	if (lightmap_item)
		ci_unfix(lightmap_item);
	ci_unfix(mesh_item);
}

void map_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	vf_106(pos);
	rend_pop();
}

cdata_t *map_e::link_clist(const vec3_t &a1, const vec3_t &a2, const vec3_t &a3)
{
	return cdata;
}

bool map_e::clip_vector(object_e *object, cdata_t *planes, const vec3_t &from, const vec3_t &to, const vec3_t &box, vec3_t *pos, vec4_t *plane, void **clist)
{
	vec3_t start, end, size;
	start = from;
	end = to;
	size = box;
	float offset = object ? -object->mass.dimensions_yred : 0.0f;
	if (object)
		size[1] -= (float)fabs(object->mass.dimensions_yred);
	start[1] += offset;
	end[1] += offset;
	bool hit = vf_107(object, start, end, size, pos, plane, &planes->material_idx);
	(*pos)[1] -= offset;
	return hit;
}

int clip_polygon(const vec4_t &plane, vec3_t *points, int count, int max_count);

// One side of the moving box: four corners and the direction it looks to. The macro is inferred from its trace, six empty loops
// in the inline budget of the function; its name is ours.
#define ADD_SIDE(a, b, c, d, x, y, z) do { \
		sides[side_count][0] = corners[a]; \
		sides[side_count][1] = corners[b]; \
		sides[side_count][2] = corners[c]; \
		sides[side_count][3] = corners[d]; \
		normals[side_count].set(x, y, z); \
		side_count++; \
	} while (0)

bool map_e::vf_107(object_e *object, const vec3_t &start, const vec3_t &end, const vec3_t &size, vec3_t *pos, vec4_t *plane, unsigned short *material)
{
	vec3_t min, max, t;
	min.subm(start, size);
	t.subm(end, size);
	min.lower(t);
	max.addm(end, size);
	t.addm(start, size);
	max.raise(t);
	if (find_boxes(min, max)) {
		float best_side = 2.0f;
		int side_count = 0;
		vec3_t delta;
		delta.subm(end, start);
		vec3_t dir;
		dir = delta;
		dir.normalize();
		vec3_t triangle[3];
		vec3_t corners[8];
		corners[0].mulm(size, vec3_t(-1.0f, -1.0f, 1.0f));
		corners[1].mulm(size, vec3_t(1.0f, -1.0f, 1.0f));
		corners[2].mulm(size, vec3_t(1.0f, -1.0f, -1.0f));
		corners[3].mulm(size, vec3_t(-1.0f, -1.0f, -1.0f));
		corners[4].mulm(size, vec3_t(-1.0f, 1.0f, 1.0f));
		corners[5].mulm(size, vec3_t(1.0f, 1.0f, 1.0f));
		corners[6].mulm(size, vec3_t(1.0f, 1.0f, -1.0f));
		corners[7].mulm(size, vec3_t(-1.0f, 1.0f, -1.0f));

		// the sides of the box that lead
		vec3_t sides[3][4];
		vec3_t normals[6];
		if (delta[0] > 0.0f) {
			ADD_SIDE(2, 1, 5, 6, 1.0f, 0.0f, 0.0f);
		} else if (delta[0] < 0.0f) {
			ADD_SIDE(4, 0, 3, 7, -1.0f, 0.0f, 0.0f);
		}
		if (delta[1] > 0.0f) {
			ADD_SIDE(4, 7, 6, 5, 0.0f, 1.0f, 0.0f);
		} else if (delta[1] < 0.0f) {
			ADD_SIDE(3, 0, 1, 2, 0.0f, -1.0f, 0.0f);
		}
		if (delta[2] > 0.0f) {
			ADD_SIDE(0, 4, 5, 1, 0.0f, 0.0f, 1.0f);
		} else if (delta[2] < 0.0f) {
			ADD_SIDE(6, 7, 3, 2, 0.0f, 0.0f, -1.0f);
		}

		bool hit = false;
		vec4_t planes[3][6];
		int i, j;
		for (i = 0; i < side_count; i++) {
			points_compute_equation(sides[i][0], sides[i][1], sides[i][2], &planes[i][0], 0.0f);
			compute_equation(sides[i][0] + delta, sides[i][2] - sides[i][0], sides[i][1] - sides[i][0], &planes[i][1], 0.0f);
			for (j = 0; j < 4; j++)
				points_compute_equation(sides[i][j], sides[i][j] + delta, sides[i][(j + 1) % 4], &planes[i][j + 2], 0.0f);
		}

		vec3_t best_move;
		vec4_t triangle_plane, best_plane;
		int triangle_material;
		while (next_triangle(&triangle[0], &triangle[1], &triangle[2], &triangle_material)) {
			triangle[0] -= start;
			triangle[1] -= start;
			triangle[2] -= start;
			points_compute_equation(triangle[0], triangle[2], triangle[1], &triangle_plane, 0.0f);
			for (i = 0; i < side_count; i++) {
				if (vec3_dot(triangle_plane, delta) > 0.0f)
					continue;
				vec3_t polygon[16];
				polygon[0] = triangle[0];
				polygon[1] = triangle[1];
				polygon[2] = triangle[2];
				int count = 3;
				for (j = 0; count && j < 6; j++)
					count = clip_polygon(planes[i][j], polygon, count, 16);
				if (!count)
					continue;
				vec3_t move = delta;
				float best = vec3_length_squared(delta);
				for (j = 0; j < count; j++) {
					vec3_t far_point, v;
					far_point.scaled_subm(polygon[j], delta, 2.0f);
					if (compute_limited_plane_intersection(polygon[j], far_point, planes[i][0], &v, 0.0f)) {
						float dist = vec3_dist_squared(v, polygon[j]);
						if (dist < best) {
							move.subm(polygon[j], v);
							best = dist;
						}
					}
				}
				if (!hit || vec3_length_squared(move) <= vec3_length_squared(best_move)) {
					best_move = move;
					*material = triangle_material;
					hit = true;
				}
				if (vec3_length_squared(move) <= vec3_length_squared(best_move) + 0.01f) {
					vec3_t normal;
					normal = triangle_plane;
					vec3_normalize_fast(&normal, normal);
					float side = vec3_dot(dir, normal);
					if (side <= best_side) {
						best_plane = triangle_plane;
						best_side = side;
					}
				}
			}
		}
		if (hit) {
			pos->addm(start, best_move);
			if (plane)
				*plane = best_plane;
		}
		return hit;
	}
	return false;
}

int clip_polygon(const vec4_t &plane, vec3_t *points, int count, int max_count)
{
	int i = 0;
	if (!count)
		return 0;
	vec3_t *clipped = (vec3_t *)_alloca(count * 2 * sizeof(vec3_t));
	vec3_t *dest = clipped;
	int clipped_count = 0;
	vec3_t *point = points;
	int side = point_side(*point, plane);
	do {
		i = (i + 1) % count;
		vec3_t *next = &points[i];
		int next_side = point_side(*next, plane);
		if (side >= 0 && next_side >= 0) {
			*dest = *point;
			clipped_count++;
			dest++;
		} else if (side * next_side < 0) {
			vec3_t v;
			if (!compute_limited_plane_intersection(*point, *next, plane, &v, 0.01f))
				v = *next;
			if (side > 0) {
				*dest = *point;
				clipped_count++;
				dest++;
			}
			*dest = v;
			clipped_count++;
			dest++;
		} else if (i == 1 && side == 0) {
			*dest = *point;
			clipped_count++;
			dest++;
		}
		point = next;
		side = next_side;
	} while (i);
	if (clipped_count + 1 > max_count)
		return count;
	V_ASSERT(clipped_count <= count * 2);  // condition ours
	memcpy(points, clipped, clipped_count * sizeof(vec3_t));
	return clipped_count;
}

bool map_e::clip_point(object_e *object, cdata_t *cdata, const vec3_t &pos, const vec3_t &size)
{
	return true;
}

int map_e::refl_planes(object_e *object, cdata_t *cdata, const vec3_t &position, const vec3_t &dir, const vec3_t &box, vec4_t *planes, int max_count)
{
	vec3_t center, size;
	center = position;
	size = box;
	float offset = object ? -object->mass.dimensions_yred : 0.0f;
	if (object)
		size[1] -= (float)fabs(object->mass.dimensions_yred);
	center[1] += offset;
	int count = 0;
	vec3_t min, max;
	min.subm(center, size);
	max.addm(center, size);
	if (find_boxes(min, max)) {
		vec3_t points[3];
		vec4_t plane;
		int material;
		while (next_triangle(&points[0], &points[1], &points[2], &material)) {
			bool found = false;
			points_compute_equation(points[0], points[2], points[1], &plane, 0.0f);
			for (int i = 0; !found && i < count; i++)
				found = vec3_dist_squared(planes[i], plane) == 0.0f && planes[i][3] == plane[3];
			if (!found && vec3_dot(plane, dir) <= 0.0f) {
				if (count >= max_count)
					return -1;
				planes[count++] = plane;
			}
		}
	}
	return count;
}

bool map_e::ray_test(const vec3_t &from, const vec3_t &to)
{
	vec3_t pos, start, end;
	pos = get_world_pos();
	start.subm(from, pos);
	end.subm(to, pos);
	if (find_ray_boxes(start, end)) {
		vec3_t points[3];
		float t;
		int material;
		if (next_ray_triangle(&points[0], &points[1], &points[2], &t, &material))
			return true;
	}
	return false;
}

bool map_e::ray_collide(const vec3_t &from, const vec3_t &to, vec3_t *hit, vec4_t *hit_plane, void **clist, int *hit_material)
{
	vec3_t pos = get_world_pos();
	vec3_t start, end;
	start.subm(from, pos);
	end.subm(to, pos);
	if (find_ray_boxes(start, end)) {
		vec3_t points[3];
		vec4_t plane;
		float t;
		float best = 2.0f;
		int material;
		int best_material = -1;
		while (next_ray_triangle(&points[0], &points[1], &points[2], &t, &material)) {
			if (t < best) {
				best = t;
				best_material = material;
				points_compute_equation(points[0], points[2], points[1], &plane, 0.0f);
			}
		}
		if (best <= 1.0f) {
			hit->scaled_addm(start, end - start, best);
			*hit += pos;
			if (hit_plane)
				translate_plane(hit_plane, plane, pos);
			if (hit_material)
				*hit_material = best_material;
			return true;
		}
	}
	return false;
}

void map_e::get_triangle(unsigned int id, const vec3_t **a, const vec3_t **b, const vec3_t **c, int *material)
{
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_val(mesh_item);
	mesh_t *mesh = table->meshes[id >> 16];
	unsigned int index = id & 0xffff;
	*a = &mesh->vertices[mesh->indexes[index]];
	*b = &mesh->vertices[mesh->indexes[index + 1]];
	*c = &mesh->vertices[mesh->indexes[index + 2]];
	*material = mesh->material;
}

bool map_e::find_boxes(const vec3_t &start, const vec3_t &end)
{
	box_index = 0;
	boxes = 0;
	search_min = start;
	search_min.lower(end);
	search_max = start;
	search_max.raise(end);
	if (box_item) {
		box_node_t *root = (box_node_t *)ci_get_mem_nofail(box_item);
		if (root)
			return find_boxes(root);
	}
	return false;
}

bool map_e::next_triangle(vec3_t *a, vec3_t *b, vec3_t *c, int *material)
{
	const vec3_t *points[3];
	if (!boxes)
		return false;
	for (;;) {
		if (box_index >= boxes->count) {
			boxes = boxes->next;
			if (!boxes)
				return false;
			box_index = 0;
		}
		get_triangle(boxes->triangles[box_index], &points[0], &points[1], &points[2], material);
		vec3_t min, max;
		min = max = *points[0];
		min.lower(*points[1]).lower(*points[2]);
		max.raise(*points[1]).raise(*points[2]);
		if (min[0] > search_max[0] || min[1] > search_max[1] || min[2] > search_max[2]
			|| max[0] < search_min[0] || max[1] < search_min[1] || max[2] < search_min[2]) {
			box_index++;
			continue;
		}
		*a = *points[0];
		*b = *points[1];
		*c = *points[2];
		box_index++;
		return true;
	}
}

bool map_e::find_boxes(box_node_t *node)
{
	if (node->min[0] > search_max[0] || node->min[1] > search_max[1] || node->min[2] > search_max[2]
		|| node->max[0] < search_min[0] || node->max[1] < search_min[1] || node->max[2] < search_min[2])
		return false;
	if (node->front) {
		bool front = find_boxes(node->front);
		bool back = find_boxes(node->back);
		return front || back;
	}
	node->next = boxes;
	boxes = node;
	return true;
}

bool map_e::ray_hits_side(const box_node_t *node, int axis, int u, int v)
{
	float t, p;
	if ((ray_start[axis] < node->max[axis]) != (ray_end[axis] < node->max[axis])) {
		t = (node->max[axis] - ray_start[axis]) * ray_scale[axis];
		p = ray_dir[u] * t + ray_start[u];
		if (p <= node->max[u] && p >= node->min[u]) {
			p = ray_dir[v] * t + ray_start[v];
			if (p <= node->max[v] && p >= node->min[v])
				return true;
		}
	}
	if ((ray_start[axis] < node->min[axis]) != (ray_end[axis] < node->min[axis])) {
		t = (node->min[axis] - ray_start[axis]) * ray_scale[axis];
		p = ray_dir[u] * t + ray_start[u];
		if (p <= node->max[u] && p >= node->min[u]) {
			p = ray_dir[v] * t + ray_start[v];
			if (p <= node->max[v] && p >= node->min[v])
				return true;
		}
	}
	return false;
}

bool map_e::ray_hits_box(const box_node_t *node)
{
	if (search_min[0] > node->max[0] || search_min[2] > node->max[2] || search_min[1] > node->max[1]
		|| search_max[0] < node->min[0] || search_max[2] < node->min[2] || search_max[1] < node->min[1])
		return false;
	if (ray_start[0] >= node->min[0] && ray_start[2] >= node->min[2] && ray_start[1] >= node->min[1]
		&& ray_start[0] <= node->max[0] && ray_start[2] <= node->max[2] && ray_start[1] <= node->max[1])
		return true;
	if (ray_end[0] >= node->min[0] && ray_end[2] >= node->min[2] && ray_end[1] >= node->min[1]
		&& ray_end[0] <= node->max[0] && ray_end[2] <= node->max[2] && ray_end[1] <= node->max[1])
		return true;
	return ray_hits_side(node, 0, 2, 1) || ray_hits_side(node, 2, 0, 1) || ray_hits_side(node, 1, 0, 2);
}

bool map_e::find_ray_boxes(box_node_t *node)
{
	if (!ray_hits_box(node))
		return false;
	if (node->front) {
		bool front = find_ray_boxes(node->front);
		bool back = find_ray_boxes(node->back);
		return front || back;
	}
	node->next = boxes;
	boxes = node;
	return true;
}

bool map_e::find_ray_boxes(const vec3_t &start, const vec3_t &end)
{
	box_index = 0;
	boxes = 0;
	ray_start = start;
	ray_end = end;
	ray_dir = end - start;
	for (int i = 0; i < 3; i++) {
		if (fabs(ray_dir[i]) > 0.00001f)
			ray_scale[i] = 1.0f / ray_dir[i];
		else
			ray_scale[i] = 0.0f;
	}
	search_min = start;
	search_min.lower(end);
	search_max = start;
	search_max.raise(end);
	if (box_item) {
		box_node_t *root = (box_node_t *)ci_get_mem_nofail(box_item);
		if (root)
			return find_ray_boxes(root);
	}
	return false;
}

// the names are ours
inline bool ray_hits_triangle(vec3_t start, vec3_t dir, const vec3_t &a, const vec3_t &b, const vec3_t &c, float *t)
{
	float u, v;
	vec3_t edge1, edge2, p, q, s;
	edge1 = b - a;
	edge2 = c - a;
	vec3_cross(&p, dir, edge2);
	float det = vec3_dot(edge1, p);
	if (det > 0.000001f) {
		s = start - a;
		u = vec3_dot(s, p);
		if (u < 0.0f || u > det)
			return false;
		vec3_cross(&q, s, edge1);
		v = vec3_dot(dir, q);
		if (v < 0.0f || u + v > det)
			return false;
	} else if (det < -0.000001f) {
		s = start - a;
		u = vec3_dot(s, p);
		if (u > 0.0f || u < det)
			return false;
		vec3_cross(&q, s, edge1);
		v = vec3_dot(dir, q);
		if (v > 0.0f || u + v < det)
			return false;
	} else
		return false;
	*t = vec3_dot(edge2, q) * (1.0f / det);
	if (*t < 0.0f || *t > 1.0f)
		return false;
	return true;
}

bool map_e::next_ray_triangle(vec3_t *a, vec3_t *b, vec3_t *c, float *t, int *material)
{
	const vec3_t *points[3];
	if (!boxes)
		return false;
	for (;;) {
		if (box_index >= boxes->count) {
			boxes = boxes->next;
			if (!boxes)
				return false;
			box_index = 0;
		}
		get_triangle(boxes->triangles[box_index], &points[0], &points[1], &points[2], material);
		if (ray_hits_triangle(ray_start, ray_dir, *points[0], *points[1], *points[2], t)) {
			*a = *points[0];
			*b = *points[1];
			*c = *points[2];
			box_index++;
			return true;
		}
		box_index++;
	}
}

bool map_e::visible(void *a1, unsigned int a2, const vec3_t *const a3)
{
	return true;
}

bool map_e::visible(const vec3_t &a1, unsigned int a2, const vec3_t *const a3)
{
	return true;
}

void map_e::vis_insert(object_e *object)
{
	refs++;
	object->inside_vis = true;
	if (visible_item) {
		visible_tree_t *tree = (visible_tree_t *)ci_get_mem_val(visible_item);
		if (tree) {
			const vec3_t *points;
			unsigned int count = object->vis_samplepoints(&points);
			if (count) {
				object->update_transforms();
				ci_fix(visible_item);
				for (unsigned int i = count; i != 0; i--) {
					vec3_t pos;
					mult_point_matrixf(&pos, points++, &object->mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
					visible_node_t *node = tree->root;
					while (node->back)
						node = point_right(pos, *(const vec4_t *)node->plane) ? node->front : node->back;
					sector_t *sector = tree->sectors[node->list.indexes[0]];
					if (!object->vis_sectors.find_ptr_try(sector, 0)) {
						object->vis_sectors.insert(sector);
						sector->objects.insert(object);
					}
				}
				ci_unfix(visible_item);
			}
		}
	}
}

void map_e::vis_remove(object_e *object)
{
	vptrlist_t::node_t *node = object->vis_sectors.get_first();
	while (node) {
		vptrlist_t::node_t *next = node->next;
		object->vis_sectors.remove_pos(node);
		sector_t *sector = (sector_t *)node->ptr;
		sector->objects.remove_pos(sector->objects.find_ptr(object, 0));
		node = next;
	}
	object->inside_vis = false;
	refs--;
}

void map_e::vis_draw(const vec3_t &pos)
{
	stamp++;
	if (visible_item) {
		visible_tree_t *tree = (visible_tree_t *)ci_get_mem_val(visible_item);
		if (tree) {
			ci_fix(visible_item);
			visible_node_t *node = tree->root;
			while (node->back)
				node = point_right(pos, *(const vec4_t *)node->plane) ? node->front : node->back;
			int i = node->list.count;
			while (i--) {
				sector_t *sector = tree->sectors[node->list.indexes[i]];
				for (vptrlist_t::node_t *p = sector->objects.get_first(); p; p = p->next) {
					object_e *object = (object_e *)p->ptr;
					if (object->vis_frame != stamp) {
						object->draw(pos);
						object->vis_frame = stamp;
					}
				}
			}
			ci_unfix(visible_item);
		}
	}
}

void map_e::net_recv_update(bool a1)
{
}

void map_e::unlink_clist(cdata_t *a1)
{
}

void map_e::net_send_update()
{
}

void map_e::handler()
{
	world_e::handler();
}
