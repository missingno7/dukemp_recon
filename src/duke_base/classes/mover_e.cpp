// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/mover_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

class class_178ab0 { public: static evalue_def_t evd_start_running; static evalue_def_t *last_evalue_def() { return &evd_start_running; } };
static const float def_way_factor = 1.0f;
static const float def_way_pause = 0.0f;
static const int def_way_speed = -1;
static const int def_way_loop = -1;
static const bool def_way_loop_on = false;
static const float def_way_ramp_time = -1.0f;
static const float def_active_ramp_time = 0.0f;
static const int def_speed = 100;
static const int def_movement = 0;
static const int def_path_type = 0;
static const int def_start_direction = 0;
static const bool def_way_stop_only = false;
static const char *enum_movement[] = { "loop", (const char *)0, "bounce", (const char *)1, "teleport", (const char *)2, 0 };
static const char *enum_path_type[] = { "linear", (const char *)0, "bezier curve", (const char *)1, 0 };
static const char *enum_start_direction[] = { "ascending", (const char *)0, "descending", (const char *)1, 0 };
static vec3_t def_way_point(0.0f, 0.0f, 0.0f);
static vec3_t def_way_curve(0.0f, 0.0f, 0.0f);
static vec3_t def_way_rot(0.0f, 0.0f, 0.0f);

evalue_def_t mover_e::evd_way_stop_only = { &class_178ab0::evd_start_running, "way_stop_only", 0, &def_way_stop_only, ET_BOOL, 0x0, 1, -1, offsetof(mover_e, way_stop_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_speed = { &mover_e::evd_way_stop_only, "speed", 0, &def_speed, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_e, speed), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_active_ramp_time = { &mover_e::evd_speed, "active_ramp_time", 0, &def_active_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(mover_e, active_ramp_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_point = { &mover_e::evd_active_ramp_time, "way_point", 0, &def_way_point, ET_POINT, 0x382, sizeof(vec3_t), 8, 0xb08, -1, 0xb2c, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_rot = { &mover_e::evd_way_point, "way_rot", 0, &def_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xb0c, -1, 0xb30, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_curve = { &mover_e::evd_way_rot, "way_curve", 0, &def_way_curve, ET_POINT, 0x122, sizeof(vec3_t), 8, 0xb10, -1, 0xb34, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_factor = { &mover_e::evd_way_curve, "way_factor", 0, &def_way_factor, ET_REAL, 0x2, 4, 8, 0xb14, -1, 0xb38, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_pause = { &mover_e::evd_way_factor, "way_pause", 0, &def_way_pause, ET_REAL, 0x2, 4, 8, 0xb18, -1, 0xb3c, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_speed = { &mover_e::evd_way_pause, "way_speed", 0, &def_way_speed, ET_INT, 0x2, sizeof(int), 8, 0xb1c, -1, 0xb40, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop = { &mover_e::evd_way_speed, "way_loop", 0, &def_way_loop, ET_INT, 0x2, sizeof(int), 8, 0xb20, -1, 0xb44, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop_on = { &mover_e::evd_way_loop, "way_loop_on", 0, &def_way_loop_on, ET_BOOL, 0x2, 1, 8, 0xb24, -1, 0xb48, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_way_ramp_time = { &mover_e::evd_way_loop_on, "way_ramp_time", 0, &def_way_ramp_time, ET_REAL, 0x2, 4, 8, 0xb28, -1, 0xb4c, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_movement = { &mover_e::evd_way_ramp_time, "movement", 0, &def_movement, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, movement), -1, -1, 0, ME_INT, (void *)enum_movement };
evalue_def_t mover_e::evd_path_type = { &mover_e::evd_movement, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, path_type), -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t mover_e::evd_start_direction = { &mover_e::evd_path_type, "start_direction", 0, &def_start_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, start_direction), -1, -1, 0, ME_INT, (void *)enum_start_direction };
evalue_def_t mover_e::evd_path_struct = { &mover_e::evd_start_direction, "path_struct", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor way_pause way_speed way_loop way_loop_on way_ramp_time" };

void mover_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

mover_e::~mover_e()
{
	mem_sys_free(way_point);
	mem_sys_free(way_rot);
	mem_sys_free(way_curve);
	mem_sys_free(way_factor);
	mem_sys_free(way_pause);
	mem_sys_free(way_speed);
	mem_sys_free(way_loop);
	mem_sys_free(way_loop_on);
	mem_sys_free(way_ramp_time);
}

void mover_e::vf_118(int a1)
{
	if (way_stop_only && !active.value) {
		field_e7c = 0;
		running.send(sid, uid, 0);
	}
}

void mover_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	vfs_write(a1, &mass.r_position, 12);
	vfs_write(a1, &mass.c_rotation, 12);
	vfs_write(a1, &field_e4c, 4);
	vfs_write(a1, &field_e50, 4);
	vfs_write(a1, &field_e54, 4);
	vfs_write(a1, &field_e58, 1);
	vfs_write(a1, &field_e5c, 4);
	vfs_write(a1, &field_e64, 12);
	vfs_write(a1, &field_e70, 12);
	vfs_write(a1, &field_e7c, 4);
	vfs_write(a1, &field_e80, 4);
	vfs_write(a1, &field_e90, 12);
	vfs_write(a1, &field_e60, 4);
	vfs_write(a1, &run_to.value, 4);
	vfs_write(a1, &active.value, 4);
	vfs_write(a1, &loop_toggle.value, 4);
	vfs_write(a1, &reverse.value, 4);
	vfs_write(a1, &point_signal.value, 4);
	vfs_write(a1, &pos_signal.value, 4);
	vfs_write(a1, &running.value, 4);
}

void mover_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	vfs_read(a1, &mass.r_position, 12);
	vfs_read(a1, &mass.c_rotation, 12);
	vfs_read(a1, &field_e4c, 4);
	vfs_read(a1, &field_e50, 4);
	vfs_read(a1, &field_e54, 4);
	vfs_read(a1, &field_e58, 1);
	vfs_read(a1, &field_e5c, 4);
	vfs_read(a1, &field_e64, 12);
	vfs_read(a1, &field_e70, 12);
	vfs_read(a1, &field_e7c, 4);
	vfs_read(a1, &field_e80, 4);
	vfs_read(a1, &field_e90, 12);
	vfs_read(a1, &field_e60, 4);
	vfs_read(a1, &run_to.value, 4);
	vfs_read(a1, &active.value, 4);
	vfs_read(a1, &loop_toggle.value, 4);
	vfs_read(a1, &reverse.value, 4);
	vfs_read(a1, &point_signal.value, 4);
	vfs_read(a1, &pos_signal.value, 4);
	vfs_read(a1, &running.value, 4);
	if (!active.value) {
		pos_signal.send(sid, uid, field_e4c);
	}
	set_transforms_dirty();
}

void mover_e::system()
{
	entity_t::system();
}
