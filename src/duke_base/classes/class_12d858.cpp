// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12d858.h"
#include "game/gen/game_module_t.h"
#include "pmd/engine_inline.h"

void class_12d858::destroy()
{
	actor_model_e::destroy();
}

void class_12d858::vf_132()
{
}

void class_12d858::c_handler()
{
	field_b24 = server->loc_time;
	actor_mover_e::c_handler();
	sub_38f70();
}

void class_12d858::vf_134(const vec3_t &a1)
{
	apply_acceleration(a1);
	cartes_2_ypr(&mass.c_rotation, a1);
}

void class_12d858::apply_acceleration(const vec3_t &a1)
{
	actor_mover_e::apply_acceleration(a1);
	cartes_2_ypr(&mass.c_rotation, a1);
}

void class_12d858::vf_131(int a1, int a2)
{
}

// Geometry of a world item as this function reads it; names ours.
struct world_mesh_t {
	char unk_0[40];
	vec3_t center;	// 0x28
};

struct world_meshes_t {
	unsigned int count;	// 0x0
	world_mesh_t *meshes[1];	// 0x4
};

bool class_12d858::sub_39670(world_e *a1, vec3_t a2, float a3, float *a4, vec3_t *a5)
{
	if (a1 && (a1->type & 0x100) == 0x100) {
		*a4 = a3 + 1.0f;
		if (a1->unk_a24) {
			a1->mass.axial.inverse.mult_point(&a2);
			float radius = a3 + mass.bsphere.radius;
			if (a2.length_squared() > radius * radius)
				return true;
			c_item_t *item = (c_item_t *)a1->unk_a24;
			if (!item)
				return true;
			world_meshes_t *data = (world_meshes_t *)item->get_mem_fix();
			if (!data)
				return true;
			for (unsigned int i = 0; i < data->count; i++) {
				world_mesh_t *mesh = data->meshes[i];
				if (mesh) {
					float dist = mesh->center.dist(a2);
					if (dist < *a4)
						*a4 = dist;
				}
			}
			const bbox_t *box = &a1->mass.bbox;
			*a5 = (box->min + box->max) * 0.5f;
			a1->mass.axial.matrix.mult_point(a5);
			((c_item_t *)a1->unk_a24)->unfix(1);
		}
	}
	return true;
}
