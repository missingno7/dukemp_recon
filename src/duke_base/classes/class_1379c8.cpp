// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/class_1379c8.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include <stddef.h>

static bool def_area_start_active = true;

evalue_def_t class_1379c8::evd_area_start_active = { &area_e::evd_resource, "area_start_active", 0, &def_area_start_active, ET_BOOL, 0x0, 1, -1, offsetof(class_1379c8, area_start_active), -1, -1, 0, ME_BOOL, 0 };

void class_1379c8::vf_111(actor_player_e *a1)
{
}

class_1379c8::class_1379c8()
{
	area_active.assign(PA_input);
	area_active.set_type(PT_logical);
	regp(&area_active, "area_active");
	area_start_active = def_area_start_active;
	s_role = NET_authority;
	c_role = NET_simulated;
}

class_1379c8::~class_1379c8()
{
}

void class_1379c8::pre_init()
{
	bbox_t box;
	vec3_t range[2];	// upper and lower corner
	area_e::pre_init();
	area_active.send(sid, uid, area_start_active);
	get_range(&range[1], &range[0]);
	box.set(range[1], range[0]);
	box.expand();
	mass.bound_radius = box.points[0].length();
	for (int i = 1; i < 8; i++) {
		float length = box.points[i].length();
		mass.bound_radius = V_MAX(mass.bound_radius, length);
	}
}

bool class_1379c8::vf_110(entity_t *a1)
{
	object_e *object = (object_e *)a1;
	int i = 0;
	bool result;
	const vec3_t &position = get_world_pos();
	const vec3_t &other = object->get_world_pos();
	float dz = other[2] - position[2];
	float dy = other[1] - position[1];
	float dx = other[0] - position[0];
	float radius = mass.bound_radius + object->mass.bsphere.radius;
	if (dx * dx + dy * dy + dz * dz - radius * radius > 0.0f) {
		return false;
	}
	if ((object->type & 2) && (object->type_user & 0x10)) {
		vec3_t point;
		result = inside(object->get_world_pos());
		while (!result && i < 4) {
			switch (i) {
			case 0:
				point = vec3_t(0.0f, object->mass.dimensions[1], object->mass.dimensions[2]);
				break;
			case 1:
				point = vec3_t(0.0f, -object->mass.dimensions[1], object->mass.dimensions[2]);
				break;
			case 2:
				point = vec3_t(0.0f, -object->mass.dimensions[1], -object->mass.dimensions[2]);
				break;
			case 3:
				point = vec3_t(0.0f, object->mass.dimensions[1], -object->mass.dimensions[2]);
				break;
			}
			object->mass.axial.matrix.mult_point(&point);
			result = inside(point);
			i++;
		}
	} else {
		result = inside(object->get_world_pos());
	}
	return result;
}

void class_1379c8::draw(const vec3_t &a1)
{
	if (rend_sphere_visible(get_world_pos(), mass.bound_radius) && game_module->sub_e6eb0()) {
		vec3_t min, max;
		vec3_t line[2];
		vec3_t loop[5];
		int i;
		update_transforms();
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		if (bsp_item) {
			get_range(&min, &max);
		}
		loop[0][0] = min[0];
		loop[0][2] = max[2];
		loop[1][0] = max[0];
		loop[1][2] = max[2];
		loop[2][0] = max[0];
		loop[2][2] = min[2];
		loop[3][0] = min[0];
		loop[3][2] = min[2];
		loop[4][0] = min[0];
		loop[4][2] = max[2];
		rend_set_projection_type((projection_mode_t)1);
		for (i = 0; i < 5; i++) {
			loop[i][1] = min[1];
		}
		rend_line_strip(0x808080, loop, 5);
		for (i = 0; i < 5; i++) {
			loop[i][1] = max[1];
		}
		rend_line_strip(0x808080, loop, 5);
		for (i = 0; i < 4; i++) {
			line[0] = loop[i];
			line[1] = loop[i];
			line[1][1] = min[1];
			rend_line_strip(0x808080, line, 2);
		}
		rend_pop();
	}
}

void class_1379c8::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &area_active.value, 4);
}

void class_1379c8::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &area_active.value, 4);
}
