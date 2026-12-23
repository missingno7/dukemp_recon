// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/decal_e_1469e8.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_e.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include <math.h>

// Makes the normal of a plane a unit vector and scales the distance with it.
static void normalize_plane(vec4_t *plane)
{
	float l = vec3_dot(*plane, *plane);
	if (l != 0.0f) {
		l = 1.0f / (float)sqrt(l);
		(*plane)[0] *= l;
		(*plane)[1] *= l;
		(*plane)[2] *= l;
		(*plane)[3] *= l;
	}
}

static inline void normalize_plane(vec4_t *result, const vec4_t &plane)
{
	*result = plane;
	normalize_plane(result);
}

void decal_e_1469e8::new_at(const colldesc_t *contact, void *data, bool permanent)
{
	const decal_wrap_params_t *params = (const decal_wrap_params_t *)data;
	decal_shard_t *shard;
	if (contact->entity->parent_type(0x100)) {
		map_e *map = (map_e *)contact->entity;
		float width, height, depth;
		if (params) {
			width = x_scale * params->width * 0.5f;
			height = y_scale * params->height * 0.5f;
		} else {
			width = x_scale * 0.5f;
			height = y_scale * 0.5f;
		}
		if (width > height)
			depth = width;
		else
			depth = height;
		vec3_t start, end;
		start.subm(contact->local_pos, vec3_t(width * 2.0f, height * 2.0f, depth * 2.0f));
		end.addm(contact->local_pos, vec3_t(width * 2.0f, height * 2.0f, depth * 2.0f));
		if (!map->find_boxes(start, end))
			return;
		axial_t axial;
		vec4_t normal;
		normalize_plane(&normal, contact->plane);
		shard = new_shard();
		shard->point_count = 0;
		shard->index_count = 0;
		axial.unify();
		axial.translate(contact->local_pos);
		vec3_t angles;
		cartes_2_ypr(&angles, normal);
		axial.rotate(angles);
		if (params) {
			axial.rotate(vec3_t(0.0f, 0.0f, params->rotation));
			axial.scale(vec3_t(params->scale_x, params->scale_y, 1.0f));
		}
		while (shard->point_count < max_points - 2) {
			int material;
			vec4_t plane;
			if (!map->next_triangle(&shard->new_point(0), &shard->new_point(1), &shard->new_point(2), &material))
				break;
			points_compute_normal(shard->new_point(0), shard->new_point(2), shard->new_point(1), &plane);
			normalize_plane(&plane);
			plane -= normal;
			if (plane.length_squared() < 0.1f)
				clip_triangle(&axial, width, height, depth, shard);
		}
		if (!shard->point_count) {
			shards.remove_last();
			return;
		}
	} else {
		axial_t axial;
		vec3_t angles;
		cartes_2_ypr(&angles, contact->plane);
		axial.translate(contact->local_pos);
		axial.rotate(angles);
		if (params) {
			axial.rotate(vec3_t(0.0f, 0.0f, params->rotation));
			axial.scale(vec3_t(params->scale_x, params->scale_y, 1.0f));
		}
		shard = new_shard();
		shard->point_count = 4;
		shard->points[0].set(x_scale * -1.0f, y_scale * -1.0f, 0.0f);
		shard->points[1].set(x_scale * -1.0f, y_scale, 0.0f);
		shard->points[2].set(x_scale, y_scale, 0.0f);
		shard->points[3].set(x_scale, y_scale * -1.0f, 0.0f);
		for (unsigned int i = 0; i < shard->point_count; i++)
		{
			vec3_t *p = &shard->points[i];
			mult_point_matrix(p, p, &axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		}
		shard->coords[0].set(0.0f, 0.0f);
		shard->coords[1].set(0.0f, 1.0f);
		shard->coords[2].set(1.0f, 1.0f);
		shard->coords[3].set(1.0f, 0.0f);
		shard->index_count = 0;
		for (unsigned int j = 0; j < shard->point_count; j++) {
			shard->colors[j] = 0xffffffff;
			if (j < shard->point_count - 2) {
				shard->indexes[j * 3] = 0;
				shard->indexes[j * 3 + 1] = (unsigned short)(j + 2);
				shard->indexes[j * 3 + 2] = (unsigned short)(j + 1);
				shard->index_count += 3;
			}
		}
	}
	shard->permanent = permanent;
	shard->parent = (object_e *)contact->entity;
	shard->parent->refs++;
	shard->radius = 0.0f;
	shard->parent->update_transforms();
	for (unsigned int i = 0; i < shard->point_count; i++) {
		mult_point_matrix(&shard->points[i], &shard->points[i], &shard->parent->mass.axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		shard->radius = v_max(shard->radius, (shard->points[i] - shard->points[0]).length());
	}
	die_time = -1.0f;
}
