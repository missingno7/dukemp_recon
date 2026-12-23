// Names: see the header.
#include "game/gen/mover_lin_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include <stddef.h>

static const float def_speed = 1.4e-43f;
static const int def_loop_type = 0;
static const bool def_start_running = true;
static const bool def_stop_at_point = false;
static const char *enum_loop_type[] = { "loop", (const char *)0, "bounce", (const char *)1, "once", (const char *)2, 0 };
static vec3_t def_way_point_value(0.0f, 0.0f, 0.0f);
static vec3_t def_way_rot_value(0.0f, 0.0f, 0.0f);

evalue_def_t mover_lin_e::evd_start_running = { class_145ea0::last_evalue_def(), "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(mover_lin_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_lin_e::evd_stop_at_point = { &mover_lin_e::evd_start_running, "stop_at_point", 0, &def_stop_at_point, ET_BOOL, 0x0, 1, -1, offsetof(mover_lin_e, stop_at_point), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_lin_e::evd_speed = { &mover_lin_e::evd_stop_at_point, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(mover_lin_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_lin_e::evd_loop_type = { &mover_lin_e::evd_speed, "loop_type", 0, &def_loop_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_lin_e, loop_type), -1, -1, 0, ME_INT, (void *)enum_loop_type };
evalue_def_t mover_lin_e::evd_way_point = { &mover_lin_e::evd_loop_type, "way_point", 0, &def_way_point_value, ET_POINT, 0xb82, sizeof(vec3_t), 8, offsetof(mover_lin_e, way_point), -1, offsetof(mover_lin_e, way_point_count), 0, ME_POINT, 0 };
evalue_def_t mover_lin_e::evd_way_rot = { &mover_lin_e::evd_way_point, "way_rot", 0, &def_way_rot_value, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, offsetof(mover_lin_e, way_rot), -1, offsetof(mover_lin_e, way_rot_count), 0, ME_POINT, 0 };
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

void mover_lin_e::update_local_transforms()
{
	object_e::update_local_transforms();
	mass.axial.rotate(mass.c_rotation);
}

void mover_lin_e::system()
{
	entity_t::system();
}

void mover_lin_e::init()
{
	if (way_point_count > 0) {
		mass.r_position += way_point[0];
		mass.c_rotation = way_rot[0];
	}
	object_e::init();
	sub_fbce0();
	if (start_running)
		active.receive(sid, uid, 1);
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

void mover_lin_e::clip_delta(vec3_t *delta)
{
	remaining -= delta->length();
}

void mover_lin_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

inline void mover_lin_e::wrap_point(int &index)
{
	if (index >= (int)way_point_count) {
		switch (loop_type) {
		case 0:
		case 2:
			index = 0;
			break;
		case 1:
			field_ccc = !field_ccc;
			index = way_point_count - 2;
			break;
		}
	}
	if (index < 0) {
		switch (loop_type) {
		case 0:
		case 2:
			index = way_point_count - 1;
			break;
		case 1:
			field_ccc = !field_ccc;
			index = 1;
			break;
		}
	}
}

void mover_lin_e::sub_fbce0()
{
	if (way_point_count >= 2) {
		field_cc4 += field_ccc ? 1 : -1;
		wrap_point(field_cc4);
		field_cc8 = field_cc4 + (field_ccc ? 1 : -1);
		wrap_point(field_cc8);
		set_segment();
	}
}

void mover_lin_e::sub_fbf00()
{
	vec3_t move;
	if (remaining <= 0.01f) {
		if (stop_at_point)
			active.receive(sid, uid, 0);
		sub_fbce0();
		if (loop_type == 2 && field_cc8 == 0) {
			mass.r_position += dir * remaining;
			set_transforms_dirty();
			sub_fbce0();
			active.receive(sid, uid, 0);
		}
		point_signal.send(sid, uid, 1);
		pos_signal.send(sid, uid, field_cc4);
	} else {
		float step = (float)server->loc_tdelta * speed;
		if (remaining - step < 0.0f)
			step = remaining;
		move = dir * step;
		set_delta(move);
		quat_t q;
		q.slerp(rot_from, rot_to, 1.0f - remaining / distance);
		mass.c_rotation = q.get_ypr();
		set_transforms_dirty();
	}
}

// The way as a line strip; a looping mover also gets the line back to its first point.
int mover_lin_e::edit_draw(edit_draw_command_t *cmd, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	if (!way_point_count)
		return 0;
	unsigned int i;
	for (i = 0; i < way_point_count; i++)
		points[i] = way_point[i];
	do { } while (0);  // Assumption: a disabled check like those proven in p3builder.exe. Here only the code order shows it
	cmd[0].type = DTE_LINE_STRIP;
	cmd[0].offset = 0;
	cmd[0].count = way_point_count;
	cmd[0].color = 0;
	unsigned int last = way_point_count;
	int count = 1;
	bool closed = loop_type == 0;
	if (closed) {
		points[last] = way_point[last - 1];
		points[last + 1] = way_point[0];
		cmd[1].type = DTE_LINE;
		cmd[1].offset = last;
		cmd[1].count = 1;
		cmd[1].color = 0xffa0a0a0;
		count = 2;
	}
	return count;
}

void mover_lin_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (!stricmp(def->name, "way_point")) {
		if (way_point_count == 1) {
			way_point[index] = mass.r_position;
			way_point[index][0] += 32.0f;
		} else if (index > 0 && index < (int)way_point_count - 1) {
			way_point[index].lerp(way_point[index - 1], way_point[index + 1], 0.5f);
		} else if (way_point_count > 0 && index == 0) {
			way_point[0] = way_point[1];
			way_point[0][0] -= 32.0f;
		} else if (way_point_count > 2) {
			way_point[index].lerp(way_point[index - 2], way_point[index - 1], 2.0f);
		} else {
			way_point[index] = way_point[index - 1] + vec3_t(32.0f, 0.0f, 0.0f);
		}
	} else if (!stricmp(def->name, "way_rot")) {
		if (way_rot_count == 1)
			way_rot[index] = vec3_t(0.0f, 0.0f, 0.0f);
		else if (index == 0 && way_point_count > 1)
			way_rot[0] = way_rot[1];
		else
			way_rot[index] = way_rot[index - 1];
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

bool mover_lin_e::edit_get_camera(vec3_t *position, vec3_t *rotation, float *fov, float time)
{
	int from, to;
	switch (loop_type) {
	case 0:
		time *= way_point_count;
		from = (unsigned int)floor(time) % way_point_count;
		to = (unsigned int)ceil(time) % way_point_count;
		break;
	case 1:
	case 2:
		time *= way_point_count - 1;
		from = floor(time);
		to = ceil(time);
		break;
	default:
		from = to = 0;
		time = 0.0f;
		error("unknown loop_type");
		break;
	}
	time -= from;
	position->lerp(way_point[from], way_point[to], time);
	rot_from.set_ypr(way_rot[from]);
	rot_to.set_ypr(way_rot[to]);
	quat_t q;
	q.slerp(rot_from, rot_to, time);
	*rotation = q.get_ypr();
	*fov = 90.0f;
	return true;
}

void mover_lin_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	vfs_write(file, &field_cc4, 4);
	vfs_write(file, &field_cc8, 4);
	vfs_write(file, &remaining, 4);
	char value = field_ccc;
	vfs_write(file, &value, 1);
}

void mover_lin_e::restore_user_state(void *file)
{
	vec3_t delta;
	entity_t::restore_user_state(file);
	vfs_read(file, &field_cc4, 4);
	vfs_read(file, &field_cc8, 4);
	set_segment();
	float old = remaining;
	vfs_read(file, &remaining, 4);
	delta = dir * (old - remaining);
	set_delta(delta);
	char value;
	vfs_read(file, &value, 1);
	field_ccc = value != 0;
}
