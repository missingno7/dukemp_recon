// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/warn_light_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_speed = 90.0f;
static const bool def_clockwise = true;
static const bool def_start_on = true;
static const int def_cone_type = 1;
static const int def_rot_axis = 1;
static const char *enum_cone_type[] = { "single cone", (const char *)0, "dual cone", (const char *)1, 0 };
static const char *enum_rot_axis[] = { "X", (const char *)0, "Y", (const char *)1, "Z", (const char *)2, 0 };

evalue_def_t warn_light_e::evd_speed = { &light_e::evd_separate_map, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(warn_light_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t warn_light_e::evd_clockwise = { &warn_light_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, clockwise), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_start_on = { &warn_light_e::evd_clockwise, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_cone_type = { &warn_light_e::evd_start_on, "cone_type", 0, &def_cone_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, cone_type), -1, -1, 0, ME_INT, (void *)enum_cone_type };
evalue_def_t warn_light_e::evd_rot_axis = { &warn_light_e::evd_cone_type, "rot_axis", 0, &def_rot_axis, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, rot_axis), -1, -1, 0, ME_INT, (void *)enum_rot_axis };

warn_light_e::warn_light_e()
{
	speed = def_speed;
	clockwise = true;
	mass.separate_map = 1;
	field_a94 = 0;
	start_on = true;
	regp(&activate, "activate");
	activate.assign(PA_input);
	cone_type = 1;
	rot_axis = 1;
}

warn_light_e::~warn_light_e()
{
}

void warn_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 0);
		}
	}
}

void warn_light_e::system()
{
	entity_t::system();
}

void warn_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
}

void warn_light_e::handler()
{
	float delta = server->loc_tdelta;
	light_e::handler();
	if (activate.value) {
		if (clockwise)
			field_a94 += delta * speed;
		else
			field_a94 -= delta * speed;
		float angle = fmod(field_a94, 360.0);
		field_a94 = angle;
		change++;
		switch (rot_axis) {
		case 0: {
			quat_t q;
			q.set(vec3_t(1.0f, 0.0f, 0.0f), angle);
			direction = q.get_cartes();
			break;
		}
		case 1: {
			quat_t q;
			q.set(vec3_t(0.0f, 1.0f, 0.0f), angle);
			direction = q.get_cartes();
			break;
		}
		case 2: {
			quat_t q;
			q.set(vec3_t(0.0f, 0.0f, 1.0f), angle);
			matrix_t m;
			vec3_t v(1.0f, 0.0f, 0.0f);
			q.get_matrix(&m);
			mult_vector_matrixf(&direction, &v, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			break;
		}
		}
		mass.axial.matrix.mult_vector(&direction);
	}
}

void warn_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
	vfs_write(a1, &field_a94, 4);
	vfs_write(a1, &direction[0], 4);
	vfs_write(a1, &direction[1], 4);
	vfs_write(a1, &direction[2], 4);
}

void warn_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
	vfs_read(a1, &field_a94, 4);
	vfs_read(a1, &direction[0], 4);
	vfs_read(a1, &direction[1], 4);
	vfs_read(a1, &direction[2], 4);
}

void scale_vector(vec3_t &out, const vec3_t &v, float s)
{
	out[0] = s * v[0];
	out[1] = s * v[1];
	out[2] = s * v[2];
}
