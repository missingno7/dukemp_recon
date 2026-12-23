// not matched: 22 of 2286 bytes. Behaviour: same instructions as the original, only operand orders of a dot product, a length and some addresses, and one other scratch register
// unit: src/duke_base/classes/decal_scaled_e.cpp
#include <stddef.h>
#include <malloc.h>
#include "p3/if_rend.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/game_types.h"
#include "game/gen/map_e.h"
#include "p3/p3_system.h"
#include <math.h>

static inline float clamp(float value, float low, float high)
{
	if (value < low)
		return low;
	if (value > high)
		return high;
	return value;
}

static inline bool without_decal(const decal_params_t *params, int material)
{
	for (int i = 0; params && i < params->no_decal_count; i++) {
		if (material == params->no_decal_materials[i])
			return true;
	}
	return false;
}

static inline unsigned long pack_color(unsigned long a, unsigned long r, unsigned long g, unsigned long b)
{
	return (((((a << 8) | r) << 8) | g) << 8) | b;
}

void decal_scaled_e::new_at(const colldesc_t *contact, void *data, bool permanent)
{
	const decal_params_t *params = (const decal_params_t *)data;
	decal_shard_t *shard;
	unsigned int i;
	unsigned long color = 0xffffffff;
	float scale = 1.0f;
	if (params) {
		float length = contact->field_38.dist(contact->field_44);
		float f;
		if (length > 0.0f)
			f = contact->local_pos.dist(contact->field_38) / length;
		else
			f = 1.0f;
		float g = 1.0f - f;
		float blue = (params->color_1 & 0xff) * g + (params->color_2 & 0xff) * f;
		float green = ((params->color_1 >> 8) & 0xff) * g + ((params->color_2 >> 8) & 0xff) * f;
		float red = ((params->color_1 >> 16) & 0xff) * g + ((params->color_2 >> 16) & 0xff) * f;
		unsigned long a = v_min((unsigned long)((params->color_1 >> 24) * g + (params->color_2 >> 24) * f), 255ul);
		unsigned long r = (unsigned long)red;
		r = r < 255 ? r : 255;
		unsigned long gr = (unsigned long)green;
		gr = gr < 255 ? gr : 255;
		unsigned long b = (unsigned long)blue;
		b = b < 255 ? b : 255;
		color = pack_color(a, r, gr, b);
		scale = params->width * g + params->height * f;
	}
	if (contact->entity->parent_type(0x100)) {
		map_e *map = (map_e *)contact->entity;
		float width, height, depth;
		width = scale * x_scale * 0.5f;
		height = scale * y_scale * 0.5f;
		depth = v_max(width, height);
		vec3_t pos;
		pos.subm(contact->local_pos, map->get_world_pos());
		vec3_t start, end;
		start.subm(pos, vec3_t(width * 2.0f, height * 2.0f, depth * 2.0f));
		end.addm(pos, vec3_t(width * 2.0f, height * 2.0f, depth * 2.0f));
		if (!map->find_boxes(start, end))
			return;
		shard = new_shard();
		shard->point_count = 0;
		shard->index_count = 0;
		float min_cos = -1.0f;
		float range = 1.0f;
		vec3_t up;
		if (params) {
			min_cos = (float)cos(params->field_14 * 0.01745329f);
			range = clamp(params->field_24, 0.0f, 1.0f);
			range *= range;
			if (min_cos > -1.0f) {
				up = params->up;
				up.normalize();
			}
		}
		int material;
		while (shard->point_count < max_points - 2) {
			if (!map->next_triangle(&shard->new_point(0), &shard->new_point(1), &shard->new_point(2), &material))
				break;
			axial_t axial;
			if (without_decal(params, material))
				continue;
			vec4_t plane;
			points_compute_equation(shard->new_point(0), shard->new_point(2), shard->new_point(1), &plane, 0.0f);
			vec3_t point;
			get_plane_normal_point(pos, plane, &point, 0);
			if (min_cos > -1.0f) {
				 vec3_t normal(plane);
 				normal.normalize();
				 if (V3_DOT(up, normal) < min_cos) 
					continue;
			}
			if (vec3_dist_squared(point, pos) > range * depth * depth )
				continue;
			axial.unify();
			axial.translate(point);
			vec3_t angles;
			cartes_2_ypr(&angles, plane);
			axial.rotate(angles);
			if (params) {
				vec3_t v;
				v.set(0.0f, 0.0f, params->rotation);
				axial.rotate(v);
			}
			clip_triangle(&axial, width, height, depth, shard);
		}
		if (params) {
			for (i = 0; i < shard->point_count; i++)
				shard->colors[i] = color;
		}
		if (!shard->point_count) {
			shards.remove_last();
			return;
		}
	} else {
		axial_t axial;
		shard = new_shard();
		vec3_t pos;
		pos.subm(contact->local_pos, ((object_e *)contact->entity)->get_world_pos());
		axial.translate(pos);
		vec3_t angles;
		cartes_2_ypr(&angles, contact->plane);
		axial.rotate(angles);
		if (params) {
			vec3_t v;
			v.set(0.0f, 0.0f, params->rotation);
			axial.rotate(v);
		}
		shard->point_count = 4;
		shard->points[0].set(scale * x_scale * -1.0f, scale * y_scale * -1.0f, 0.0f);
		shard->points[1].set(scale * x_scale * -1.0f, scale * y_scale, 0.0f);
		shard->points[2].set(scale * x_scale, scale * y_scale, 0.0f);
		shard->points[3].set(scale * x_scale, scale * y_scale * -1.0f, 0.0f);
		for (i = 0; i < shard->point_count; i++)
		{
			vec3_t *p = &shard->points[i];
			mult_point_matrix(p, p, &axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t)); 
		}
		shard->coords[0].set(0.0f, 0.0f);
		shard->coords[1].set(0.0f, 1.0f);
		shard->coords[2].set(1.0f, 1.0f);
		shard->coords[3].set(1.0f, 0.0f);
		shard->index_count = 0;
		for (i = 0; i < shard->point_count; i++) {
			shard->colors[i] = color;
			if (i < shard->point_count - 2) {
 				shard->indexes[i * 3 + 0] = 0;
				shard->indexes[i * 3 + 1] = i + 2;
				shard->indexes[i * 3 + 2] = i + 1;
				shard->index_count += 3; 
			}
		}
	}
	shard->permanent = permanent;
	shard->parent = (object_e *)contact->entity;
	shard->parent->refs++; 
	shard->radius = 0.0f;
	for (i = 0; i < shard->point_count; i++) {
 		shard->radius = v_max(shard->radius, (shard->points[i] - shard->points[0]).length()); 
	}
	die_time = -1.0f;
}
