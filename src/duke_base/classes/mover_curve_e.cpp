// Names: see the header.
#include "game/gen/mover_curve_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include <stddef.h>
#include "plugins/p3_inl.h"

static const float def_way_factor = 1.0f;
static const float def_speed = 1.4e-43f;
static const int def_loop_type = 0;
static const bool def_start_running = true;
static const bool def_stop_at_point = false;
static const char *enum_loop_type[] = { "loop", (const char *)0, "bounce", (const char *)1, "once", (const char *)2, 0 };
static vec3_t start_way_point(0.0f, 0.0f, 0.0f);
static vec3_t start_way_rot(0.0f, 0.0f, 0.0f);
static vec3_t start_way_curve(0.0f, 0.0f, 0.0f);

evalue_def_t mover_curve_e::evd_start_running = { class_145ea0::last_evalue_def(), "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(mover_curve_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_curve_e::evd_stop_at_point = { &mover_curve_e::evd_start_running, "stop_at_point", 0, &def_stop_at_point, ET_BOOL, 0x0, 1, -1, offsetof(mover_curve_e, stop_at_point), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_curve_e::evd_speed = { &mover_curve_e::evd_stop_at_point, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(mover_curve_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_curve_e::evd_loop_type = { &mover_curve_e::evd_speed, "loop_type", 0, &def_loop_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_curve_e, loop_type), -1, -1, 0, ME_INT, (void *)enum_loop_type };
evalue_def_t mover_curve_e::evd_way_point = { &mover_curve_e::evd_loop_type, "way_point", 0, &start_way_point, ET_POINT, 0xb82, sizeof(vec3_t), 8, offsetof(mover_curve_e, way_point), -1, offsetof(mover_curve_e, way_point_count), 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_rot = { &mover_curve_e::evd_way_point, "way_rot", 0, &start_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, offsetof(mover_curve_e, way_rot), -1, offsetof(mover_curve_e, way_rot_count), 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_curve = { &mover_curve_e::evd_way_rot, "way_curve", 0, &start_way_curve, ET_POINT, 0x922, sizeof(vec3_t), 8, offsetof(mover_curve_e, way_curve), -1, offsetof(mover_curve_e, way_curve_count), 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_factor = { &mover_curve_e::evd_way_curve, "way_factor", 0, &def_way_factor, ET_REAL, 0x102, 4, 8, offsetof(mover_curve_e, way_factor), -1, offsetof(mover_curve_e, way_factor_count), 0, ME_REAL, 0 };
evalue_def_t mover_curve_e::evd_way_path = { &mover_curve_e::evd_way_factor, "way_path", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor" };

void mover_curve_e::store_user_state(void *file)
{
}

void mover_curve_e::restore_user_state(void *file)
{
}

mover_curve_e::mover_curve_e()
{
	type |= 16777220;
	mass.physics = 1;
	way_point_count = 0;
	way_rot_count = 0;
	way_curve_count = 0;
	way_factor_count = 0;
	way_point = 0;
	way_rot = 0;
	way_curve = 0;
	way_factor = 0;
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
	field_cd8 = -1;
	field_cdc = -1;
	field_ce0 = true;
	mass.priority = 9999;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(0x100, 0, false);
	mass.coll_matcher.deny_superset(0x100, 0, false);
	mass.steady = 0;
}

mover_curve_e::~mover_curve_e()
{
}

void mover_curve_e::system()
{
	entity_t::system();
}

void mover_curve_e::init()
{
	if (way_point_count > 0)
		mass.r_position += way_point[0];
	object_e::init();
	sub_fd0f0();
	sub_fd330();
	if (start_running)
		active.receive(sid, uid, 1);
}

void mover_curve_e::destroy()
{
	map_e::destroy();
	if (field_cd4)
		mem_sys_free(field_cd4);
}

// The linker folded this copy with mover_e::draw (0xfbca0).
void mover_curve_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

void mover_curve_e::sub_fd0f0()
{
	field_cd4 = (float *)mem_sys_alloc((way_point_count - 1) * sizeof(float));
	for (unsigned int i = 0; i < way_point_count - 1; i++) {
		field_cd4[i] = 0.0f;
		vec3_t last;
		last = way_point[i];
		for (float t = 0.0f; t <= 1.0f; t += 0.05f) {
			vec3_t pos, tangent;
			vec3_t from;
			from = (way_curve[i] - way_point[i]) * way_factor[i];
			vec3_t to;
			to = way_curve[i + 1] - way_point[i + 1];
			smooth_curve(way_point[i], from, way_point[i + 1], to, t, &pos, &tangent);
			field_cd4[i] += (pos - last).length();
			last = pos;
		}
	}
}

void mover_curve_e::handler()
{
	map_e::handler();
	if (active.value) {
		sub_fd4e0();
	}
	if (active.changed) {
		running.send(sid, uid, active.value);
		active.reset();
	}
}

void mover_curve_e::clip_delta(vec3_t *delta)
{
	field_ce4 -= delta->length();
}

inline void mover_curve_e::wrap_point(int &index)
{
	if (index >= (int)way_point_count) {
		switch (loop_type) {
		case 0:
		case 2:
			index = 0;
			break;
		case 1:
			field_ce0 = !field_ce0;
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
			field_ce0 = !field_ce0;
			index = 1;
			break;
		}
	}
}

void mover_curve_e::sub_fd330()
{
	if (way_point_count >= 2) {
		field_cd8 += field_ce0 ? 1 : -1;
		wrap_point(field_cd8);
		field_cdc = field_cd8 + (field_ce0 ? 1 : -1);
		wrap_point(field_cdc);
		field_ce8 = field_ce4 = field_cd4[field_cd8];
		rot_from.set_ypr(way_rot[field_cd8]);
		rot_to.set_ypr(way_rot[field_cdc]);
	}
}

void mover_curve_e::sub_fd4e0()
{
	vec3_t move;
	if (field_ce4 < 0.1f) {
		if (stop_at_point)
			active.receive(sid, uid, 0);
		sub_fd330();
		if (loop_type == 2 && field_cdc == 0) {
			move = way_point[field_cdc] - way_point[field_cd8];
			mass.r_position += move;
			set_transforms_dirty();
			sub_fd330();
			active.receive(sid, uid, 0);
		}
		point_signal.send(sid, uid, 1);
		pos_signal.send(sid, uid, field_cd8);
	} else {
		float step = (float)server->loc_tdelta * speed;
		if (field_ce4 - step < 0.0f)
			step = field_ce4;
		float t = 1.0f - (field_ce4 - step) / field_ce8;
		vec3_t start;
		vec3_t from;
		from = (way_curve[field_cd8] - way_point[field_cd8]) * way_factor[field_cd8];
		start = from;
		vec3_t end;
		vec3_t to;
		to = way_curve[field_cdc] - way_point[field_cdc];
		end = to;
		vec3_t pos, tangent;
		smooth_curve(way_point[field_cd8], start, way_point[field_cdc], end, t, &pos, &tangent);
		pos -= get_world_pos();
		pos.normalize_fast();
		move = pos * step;
		set_delta(move);
		quat_t q;
		q.slerp(rot_from, rot_to, t);
		mass.c_rotation = q.get_ypr();
		set_transforms_dirty();
	}
}

void mover_curve_e::update_local_transforms()
{
	object_e::update_local_transforms();
	mass.axial.rotate(mass.c_rotation);
}

int mover_curve_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &)
{
	unsigned int n = 0;
	unsigned int count = 0;
	vec3_t from;
	vec3_t to;
	vec3_t tangent;
	if (!way_point_count)
		return 0;
	unsigned int i;
	for (i = 0; i < way_point_count - 1; i++) {
		from = (way_curve[i] - way_point[i]) * way_factor[i];
		to = way_curve[i + 1] - way_point[i + 1];
		for (unsigned int j = 0; j <= 32.0f; j++) {
			smooth_curve(way_point[i], from, way_point[i + 1], to, j * (1.0f / 32.0f), &points[n], &tangent);
			n++;
		}
	}
	V_ASSERT(n > 0);	// a check that was switched off stood here (the code behind it is aligned to 16); its condition is our guess
	commands[0].type = DTE_LINE_STRIP;
	commands[0].offset = 0;
	commands[0].count = n;
	commands[0].color = 0;
	count = 1;
	unsigned int offset = n;
	n = 0;
	if (state == DSE_SELECTED || state == DSE_GHOST) {
		for (i = 0; i < way_point_count; i++) {
			points[offset] = way_point[i];
			points[offset + 1] = (way_point[i] - way_curve[i]) * way_factor[i];
			points[offset + 1] += way_point[i];
			commands[count].type = DTE_LINE;
			commands[count].offset = offset;
			commands[count].count = 1;
			commands[count].color = 0;
			count++;
			offset += 2;
			points[offset] = way_rot[i];
			ypr_2_cartes(&points[offset], points[offset]);
			points[offset] *= 100.0f;
			points[offset] += way_point[i];
			float *radius = points[offset + 1].dp();
			radius[0] = 4.0f;
			radius[1] = 0.0f;
			radius[2] = 0.0f;
			commands[count].type = DTE_CIRCLE;
			commands[count].offset = offset;
			commands[count].count = 1;
			commands[count].color = 0;
			count++;
			offset += 2;
		}
	}
	if (loop_type == 0) {
		from = (way_curve[way_point_count - 1] - way_point[way_point_count - 1]) * way_factor[way_point_count - 1];
		to = way_curve[0] - way_point[0];
		for (i = 0; i <= 32.0f; i++) {
			smooth_curve(way_point[way_point_count - 1], from, way_point[0], to, i * (1.0f / 32.0f), &points[offset + n], &tangent);
			n++;
		}
		commands[count].type = DTE_LINE_STRIP;
		commands[count].offset = offset;
		commands[count].count = n;
		commands[count].color = 0xffa0a0a0;
		count++;
	}
	return count;
}

void mover_curve_e::edit_set_initial(evalue_def_t *def, int index)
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

unsigned int mover_curve_e::edit_camera_ctrl()
{
	if (!loop_type && way_point_count) {
		return (way_point_count + 1);
	} else {
		return way_point_count;
	}
}

bool mover_curve_e::edit_get_camera(vec3_t *position, vec3_t *rotation, float *fov, float time)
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
		break;
	}
	time -= from;
	vec3_t start;
	start = (way_curve[from] - way_point[from]) * way_factor[from];
	vec3_t end;
	end = way_curve[to] - way_point[to];
	vec3_t tangent;
	smooth_curve(way_point[from], start, way_point[to], end, time, position, &tangent);
	rot_from.set_ypr(way_rot[from]);
	rot_to.set_ypr(way_rot[to]);
	quat_t q;
	q.slerp(rot_from, rot_to, time);
	*rotation = q.get_ypr();
	*fov = 90.0f;
	return true;
}
