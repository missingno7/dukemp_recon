// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/mover_lin_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_speed = 1.4e-43f;
static const int def_loop_type = 0;
static const bool def_start_running = true;
static const bool def_stop_at_point = false;
static const char *enum_loop_type[] = { "loop", (const char *)0, "bounce", (const char *)1, "once", (const char *)2, 0 };
static vec3_t def_way_point(0.0f, 0.0f, 0.0f);
static vec3_t def_way_rot(0.0f, 0.0f, 0.0f);

evalue_def_t mover_lin_e::evd_start_running = { class_145ea0::last_evalue_def(), "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(mover_lin_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_lin_e::evd_stop_at_point = { &mover_lin_e::evd_start_running, "stop_at_point", 0, &def_stop_at_point, ET_BOOL, 0x0, 1, -1, offsetof(mover_lin_e, stop_at_point), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_lin_e::evd_speed = { &mover_lin_e::evd_stop_at_point, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(mover_lin_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_lin_e::evd_loop_type = { &mover_lin_e::evd_speed, "loop_type", 0, &def_loop_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_lin_e, loop_type), -1, -1, 0, ME_INT, (void *)enum_loop_type };
evalue_def_t mover_lin_e::evd_way_point = { &mover_lin_e::evd_loop_type, "way_point", 0, &def_way_point, ET_POINT, 0xb82, sizeof(vec3_t), 8, 0xb08, -1, 0xb10, 0, ME_POINT, 0 };
evalue_def_t mover_lin_e::evd_way_rot = { &mover_lin_e::evd_way_point, "way_rot", 0, &def_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xb0c, -1, 0xb14, 0, ME_POINT, 0 };
evalue_def_t mover_lin_e::evd_way_path = { &mover_lin_e::evd_way_rot, "way_path", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot" };

mover_lin_e::mover_lin_e()
{
	type |= 16777220;
	mass.physics = 1;
	way_point_count = 0;
	way_rot_count = 0;
	way_point = 0;
	way_rot = 0;
	regp(&active, "active");
	regp(&point_signal, "point_signal");
	regp(&pos_signal, "pos_signal");
	regp(&running, "running");
	active.assign(PA_input);
	point_signal.assign(PA_output);
	pos_signal.assign(PA_output);
	running.assign(PA_output);
	speed = 100.0f;
	start_running = true;
	stop_at_point = false;
	loop_type = 0;
	field_cc4 = -1;
	field_cc8 = -1;
	field_ccc = true;
	remaining = 0.0f;
	mass.priority = 9999;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(0x100, 0, false);
	mass.coll_matcher.deny_superset(0x100, 0, false);
	mass.steady = 0;
}

mover_lin_e::~mover_lin_e()
{
}

void mover_lin_e::handler()
{
	map_e::handler();
	if (active.value) {
		sub_fbf00();
	}
	if (active.changed) {
		running.send(sid, uid, active.value);
		active.reset();
	}
}

unsigned int mover_lin_e::edit_camera_ctrl()
{
	if (!loop_type && way_point_count) {
		return (way_point_count + 1);
	} else {
		return way_point_count;
	}
}

void mover_lin_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	vfs_write(a1, &field_cc4, 4);
	vfs_write(a1, &field_cc8, 4);
	vfs_write(a1, &remaining, 4);
	char v1 = field_ccc;
	vfs_write(a1, &v1, 1);
}

void mover_lin_e::update_local_transforms()
{
	object_e::update_local_transforms();
	mass.axial.rotate(mass.c_rotation);
}

void mover_lin_e::system()
{
	entity_t::system();
}

void mover_lin_e::restore_user_state(void *a1)
{
	vec3_t delta;
	entity_t::restore_user_state(a1);
	vfs_read(a1, &field_cc4, 4);
	vfs_read(a1, &field_cc8, 4);
	set_segment();
	float old = remaining;
	vfs_read(a1, &remaining, 4);
	delta = dir * (old - remaining);
	set_delta(delta);
	char v1;
	vfs_read(a1, &v1, 1);
	field_ccc = v1 != 0;
}
