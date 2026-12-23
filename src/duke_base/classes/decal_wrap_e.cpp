// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/decal_wrap_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <malloc.h>
#include "p3/if_rend.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"

static float def_x_scale = 1.0f;
static float def_alpha = 1.0f;
static uint def_max_points = 72;
static uint def_wrap_type = 1;
static vec4_t def_color(255.0f, 255.0f, 255.0f, 0.0f);
static float def_angle = 0.0f;

evalue_def_t decal_wrap_e::evd_shader = { &decal_e::evd_type_class, "shader", 0, "", ET_SHADER, 0x0, 64, -1, offsetof(decal_wrap_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_wrap_e::evd_x_scale = { &decal_wrap_e::evd_shader, "x_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, x_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_y_scale = { &decal_wrap_e::evd_x_scale, "y_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, y_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_color = { &decal_wrap_e::evd_y_scale, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(decal_wrap_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_wrap_e::evd_alpha = { &decal_wrap_e::evd_color, "alpha", 0, &def_alpha, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, alpha), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_angle = { &decal_wrap_e::evd_alpha, "angle", 0, &def_angle, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, angle), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_max_points = { &decal_wrap_e::evd_angle, "max_points", 0, &def_max_points, ET_U32, 0x0, 4, -1, offsetof(decal_wrap_e, max_points), -1, -1, 0, ME_U32, 0 };
evalue_def_t decal_wrap_e::evd_wrap_type = { &decal_wrap_e::evd_max_points, "wrap_type", 0, &def_wrap_type, ET_U32, 0x0, 4, -1, offsetof(decal_wrap_e, wrap_type), -1, -1, 0, ME_U32, 0 };

decal_wrap_e::decal_wrap_e()
{
	shader[0] = 0;
	max_points = def_max_points;
	wrap_type = def_wrap_type;
	compute_shard_size();
	x_scale = 1.0f;
	y_scale = 1.0f;
	color.set(255.0f, 255.0f, 255.0f);
	angle = 0;
	alpha = 1.0f;
	shader_item = 0;
}

void decal_wrap_e::destroy()
{
	if (shader_item) {
		ci_dec_refs(shader_item);
		shader_item = 0;
	}
	while (shards.get_count()) {
		((decal_shard_t *)vdatalist_t::get_data(shards.get_first()))->parent->refs--;
		shards.remove_first();
	}
	decal_e::destroy();
}

void decal_wrap_e::init()
{
	compute_shard_size();
	shards.init_mm(shard_size, 16, &shard_mm);
	decal_e::init();
	if (shader[0])
		shader_item = mm_precache(shader);
}

void decal_wrap_e::compute_shard_size()
{
	shard_size = ((max_points * 30) + 36);
}

decal_shard_t *decal_wrap_e::new_shard()
{
	decal_shard_t *shard = (decal_shard_t *)vdatalist_t::get_data(shards.append());
	if (shard) {
		shard->points = (vec3_t *)(shard + 1);
		shard->coords = (vec2_t *)(shard->points + max_points);
		shard->colors = (unsigned long *)(shard->coords + max_points);
		shard->indexes = (unsigned short *)(shard->colors + max_points);
	}
	return shard;
}

void decal_wrap_e::draw(const vec3_t &)
{
	for (vdatalist_t::node_t *node = shards.get_first(); node; node = shards.get_next(node)) {
		decal_shard_t *shard = (decal_shard_t *)vdatalist_t::get_data(node);
		vec3_t pos = shard->parent->get_world_pos();
		vec3_t center;
		center.addm(pos, shard->points[0]);
		if (rend_sphere_visible(center, shard->radius)) {
			rend_push();
			rend_translate(pos);
			rend_cache_render(0x8045, 1, 0, -1.0f, (g_type)0, shader_item, shard->point_count, shard->index_count, &shard->points, &shard->colors, &shard->coords, 0, 0, shard->indexes, shard->points, shard->radius, 0);
			rend_pop();
		}
	}
}

// Side of the plane x[axis] = distance on which the point lies: 1, -1 or 0.
inline int plane_side(const vec3_t &p, int axis, float distance, bool negative)
{
	int side = 0;
	if (p[axis] > distance)
		side = 1;
	if (p[axis] < distance)
		side = -1;
	if (negative)
		side = -side;
	return side;
}

inline void plane_intersect(const vec3_t &a, const vec3_t &b, int axis, float distance, vec3_t *result)
{
	vec3_t d;
	if (a[axis] > b[axis]) {
		d.subm(a, b);
		distance = (distance - b[axis]) / (a[axis] - b[axis]);
		result->scaled_addm(b, d, distance);
	} else {
		d.subm(b, a);
		distance = (distance - a[axis]) / (b[axis] - a[axis]);
		result->scaled_addm(a, d, distance);
	}
}

// Cuts the polygon with the plane x[axis] = distance and returns the number of the points that are left.
inline int clip_polygon(int axis, float distance, bool negative, int count, vec3_t *points, int max_count)
{
	if (!count)
		return 0;
	vec3_t *buffer = (vec3_t *)_alloca((count + 1) * sizeof(vec3_t));
	vec3_t *out = buffer;
	int out_count = 0;
	int i = 0;
	vec3_t *p = points;
	int side = plane_side(*p, axis, distance, negative);
	do {
		i = (i + 1) % count;
		vec3_t *next = &points[i];
		int next_side = plane_side(*next, axis, distance, negative);
		if (side >= 0 && next_side >= 0) {
			*out++ = *p;
			out_count++;
		} else if (side * next_side < 0) {
			vec3_t cut;
			plane_intersect(*p, *next, axis, distance, &cut);
			if (side > 0) {
				*out++ = *p;
				out_count++;
			}
			*out++ = cut;
			out_count++;
		} else if (side == 0) {
			*out++ = *p;
			out_count++;
		}
		p = next;
		side = next_side;
	} while (i);
	if (out_count > 2 && out_count + 1 <= max_count) {
		for (i = 0; i < out_count; i++)
			points[i] = buffer[i];
		return out_count;
	}
	return 0;
}

void decal_wrap_e::clip_triangle(axial_t *axial, float width, float height, float depth, decal_shard_t *shard)
{
	int i;
	for (i = 0; i < 3; i++)
		mult_point_matrix(&shard->points[shard->point_count + i], &shard->points[shard->point_count + i], &axial->inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
	int max_count = max_points - shard->point_count;
	int count = clip_polygon(0, -width, false, 3, &shard->points[shard->point_count], max_count);
	count = clip_polygon(0, width, true, count, &shard->points[shard->point_count], max_count);
	count = clip_polygon(1, -height, false, count, &shard->points[shard->point_count], max_count);
	count = clip_polygon(1, height, true, count, &shard->points[shard->point_count], max_count);
	count = clip_polygon(2, -depth, false, count, &shard->points[shard->point_count], max_count);
	count = clip_polygon(2, depth, true, count, &shard->points[shard->point_count], max_count);
	for (i = 0; i < count; i++) {
		vec3_t *p = &shard->points[shard->point_count + i];
		shard->coords[shard->point_count + i].set(((*p)[0] / width + 1.0f) * 0.5f, ((*p)[1] / height + 1.0f) * 0.5f);
		shard->colors[shard->point_count + i] = 0xffffffff;
		if (i < count - 2) {
			shard->indexes[shard->index_count++] = shard->point_count;
			shard->indexes[shard->index_count++] = shard->point_count + i + 1;
			shard->indexes[shard->index_count++] = shard->point_count + i + 2;
		}
	}
	for (i = 0; i < count; i++)
		mult_point_matrix(&shard->points[shard->point_count + i], &shard->points[shard->point_count + i], &axial->matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	shard->point_count += count;
}

bool decal_wrap_e::remove(int count)
{
	vdatalist_t::node_t *kept = 0;
	vdatalist_t::node_t *node;
	while ((node = shards.get_first()) != 0 && kept != node && count) {
		decal_shard_t *shard = (decal_shard_t *)vdatalist_t::get_data(node);
		count--;
		if (shard->permanent) {
			if (!kept)
				kept = node;
			shards.move_to_end(node);
			count++;
		} else {
			shard->parent->refs--;
			shards.remove_first();
		}
	}
	if (count)
		return false;
	if (!shards.get_count())
		die();
	return true;
}

int decal_wrap_e::remove_from(tmatcher_t *matcher)
{
	vdatalist_t::node_t *dead = 0;
	int removed = 0;
	object_e *parent;
	for (vdatalist_t::node_t *node = shards.get_first(); node; node = shards.get_next(node)) {
		if (dead) {
			parent->refs--;
			shards.remove_pos(dead);
			dead = 0;
		}
		decal_shard_t *shard = (decal_shard_t *)vdatalist_t::get_data(node);
		if (!shard->permanent && matcher->validate(shard->parent)) {
			parent = shard->parent;
			removed++;
			dead = node;
		}
	}
	if (dead) {
		parent->refs--;
		shards.remove_pos(dead);
	}
	if (!shards.get_count())
		die();
	return removed;
}

void decal_wrap_e::die()
{
	decal_e::die();
	while (shards.get_count()) {
		((decal_shard_t *)vdatalist_t::get_data(shards.get_first()))->parent->refs--;
		shards.remove_first();
	}
}

void decal_wrap_e::store_user_state(void *file)
{
	vfs_write(file, script, sizeof(script));
	int value = shards.get_count();
	vfs_write(file, &value, 4);
	for (vdatalist_t::node_t *node = shards.get_first(); node; node = shards.get_next(node)) {
		value = ((decal_shard_t *)vdatalist_t::get_data(node))->parent->tid;
		vfs_write(file, &value, 4);
		vfs_write(file, vdatalist_t::get_data(node), shard_size);
	}
}

void decal_wrap_e::restore_user_state(void *file)
{
	int count;
	vfs_read(file, script, sizeof(script));
	vfs_read(file, &count, 4);
	while (count--) {
		int id;
		decal_shard_t *shard = new_shard();
		vfs_read(file, &id, 4);
		vfs_read(file, shard, shard_size);
		entity_t *entity;
		entity_t *parent = 0;
		spawn_search("s=%d?t=%d", sid, 1);
		do {
			entity = spawn_search_get();
			if (!entity)
				break;
			parent = entity->tid == id ? entity : 0;
		} while (!parent);
		spawn_search_stop();
		if (!parent) {
			message("cannot find parent for shard");
			shards.remove_last();
		} else {
			shard->parent = (object_e *)parent;
			parent->refs++;
			shard->points = (vec3_t *)(shard + 1);
			shard->coords = (vec2_t *)(shard->points + max_points);
			shard->colors = (unsigned long *)(shard->coords + max_points);
			shard->indexes = (unsigned short *)(shard->colors + max_points);
		}
	}
	decal_register(server, this, shards.get_count());
}
