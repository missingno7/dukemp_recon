// Names: see the header.
#include "game/gen/mover_e.h"
#include "game/gen/game_module_t.h"
#include "game/map_resources.h"
#include "p3/p3_asm.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

static vec3_t start_rotation(0.0f, 0.0f, 0.0f);
static vec3_t start_way_point(0.0f, 0.0f, 0.0f);
static vec3_t start_way_rot(0.0f, 0.0f, 0.0f);
static vec3_t start_way_curve(0.0f, 0.0f, 0.0f);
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
static const int def_orientation = 0;
static const int def_start_direction = 0;
static const int def_start_point = 0;
static const bool def_no_push = false;
static const bool def_start_running = true;
static const bool def_way_stop_only = false;
static const char *enum_movement[] = { "loop", (const char *)0, "bounce", (const char *)1, "teleport", (const char *)2, 0 };
static const char *enum_path_type[] = { "linear", (const char *)0, "bezier curve", (const char *)1, 0 };
static const char *enum_orientation[] = { "ignore", (const char *)0, "use way_rot", (const char *)1, "align to path", (const char *)2, 0 };
static const char *enum_start_direction[] = { "ascending", (const char *)0, "descending", (const char *)1, 0 };

evalue_def_t mover_e::evd_start_point = { class_145ea0::last_evalue_def(), "start_point", 0, &def_start_point, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_e, start_point), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_orientation = { &mover_e::evd_start_point, "orientation", 0, &def_orientation, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, orientation), -1, -1, 0, ME_INT, (void *)enum_orientation };
evalue_def_t mover_e::evd_rotation = { &mover_e::evd_orientation, "rotation", 0, &start_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(mover_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_no_push = { &mover_e::evd_rotation, "no_push", 0, &def_no_push, ET_BOOL, 0x0, 1, -1, offsetof(mover_e, no_push), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_start_running = { &mover_e::evd_no_push, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(mover_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_way_stop_only = { &mover_e::evd_start_running, "way_stop_only", 0, &def_way_stop_only, ET_BOOL, 0x0, 1, -1, offsetof(mover_e, way_stop_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_speed = { &mover_e::evd_way_stop_only, "speed", 0, &def_speed, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_e, speed), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_active_ramp_time = { &mover_e::evd_speed, "active_ramp_time", 0, &def_active_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(mover_e, active_ramp_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_point = { &mover_e::evd_active_ramp_time, "way_point", 0, &start_way_point, ET_POINT, 0x382, sizeof(vec3_t), 8, offsetof(mover_e, way_point), -1, offsetof(mover_e, way_point_count), 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_rot = { &mover_e::evd_way_point, "way_rot", 0, &start_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, offsetof(mover_e, way_rot), -1, offsetof(mover_e, way_rot_count), 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_curve = { &mover_e::evd_way_rot, "way_curve", 0, &start_way_curve, ET_POINT, 0x122, sizeof(vec3_t), 8, offsetof(mover_e, way_curve), -1, offsetof(mover_e, way_curve_count), 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_factor = { &mover_e::evd_way_curve, "way_factor", 0, &def_way_factor, ET_REAL, 0x2, 4, 8, offsetof(mover_e, way_factor), -1, offsetof(mover_e, way_factor_count), 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_pause = { &mover_e::evd_way_factor, "way_pause", 0, &def_way_pause, ET_REAL, 0x2, 4, 8, offsetof(mover_e, way_pause), -1, offsetof(mover_e, way_pause_count), 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_speed = { &mover_e::evd_way_pause, "way_speed", 0, &def_way_speed, ET_INT, 0x2, sizeof(int), 8, offsetof(mover_e, way_speed), -1, offsetof(mover_e, way_speed_count), 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop = { &mover_e::evd_way_speed, "way_loop", 0, &def_way_loop, ET_INT, 0x2, sizeof(int), 8, offsetof(mover_e, way_loop), -1, offsetof(mover_e, way_loop_count), 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop_on = { &mover_e::evd_way_loop, "way_loop_on", 0, &def_way_loop_on, ET_BOOL, 0x2, 1, 8, offsetof(mover_e, way_loop_on), -1, offsetof(mover_e, way_loop_on_count), 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_way_ramp_time = { &mover_e::evd_way_loop_on, "way_ramp_time", 0, &def_way_ramp_time, ET_REAL, 0x2, 4, 8, offsetof(mover_e, way_ramp_time), -1, offsetof(mover_e, way_ramp_time_count), 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_movement = { &mover_e::evd_way_ramp_time, "movement", 0, &def_movement, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, movement), -1, -1, 0, ME_INT, (void *)enum_movement };
evalue_def_t mover_e::evd_path_type = { &mover_e::evd_movement, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, path_type), -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t mover_e::evd_start_direction = { &mover_e::evd_path_type, "start_direction", 0, &def_start_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_e, start_direction), -1, -1, 0, ME_INT, (void *)enum_start_direction };
evalue_def_t mover_e::evd_path_struct = { &mover_e::evd_start_direction, "path_struct", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor way_pause way_speed way_loop way_loop_on way_ramp_time" };

void mover_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

mover_e::mover_e()
{
	type |= 0x1000004;
	mass.physics = true;
	way_point_count = 0;
	way_rot_count = 0;
	way_curve_count = 0;
	way_factor_count = 0;
	way_pause_count = 0;
	way_speed_count = 0;
	way_loop_count = 0;
	way_loop_on_count = 0;
	way_ramp_time_count = 0;
	way_point = 0;
	way_rot = 0;
	way_curve = 0;
	way_factor = 0;
	way_pause = 0;
	way_speed = 0;
	way_loop = 0;
	way_loop_on = 0;
	way_ramp_time = 0;
	regp(&active, "active");
	regp(&run_to, "run_to");
	regp(&loop_toggle, "loop_toggle");
	regp(&reverse, "reverse");
	regp(&point_signal, "point_signal");
	regp(&pos_signal, "pos_signal");
	regp(&running, "running");
	active.assign(PA_input);
	run_to.assign(PA_input);
	loop_toggle.assign(PA_input);
	reverse.assign(PA_input);
	point_signal.assign(PA_output);
	pos_signal.assign(PA_output);
	running.assign(PA_output);
	speed = def_speed;
	active_ramp_time = def_active_ramp_time;
	start_direction = def_start_direction;
	start_point = 0;
	start_running = true;
	no_push = false;
	way_stop_only = def_way_stop_only;
	movement = def_movement;
	path_type = def_path_type;
	orientation = 0;
	ascending = true;
	cur_point = 0;
	target_point = -1;
	next_point = 0;
	run_level = 1;
	move_time = 0.0f;
	pause_start = 0.0f;
	way_rotation.set(0.0f, 0.0f, 0.0f);
	way_position.set(0.0f, 0.0f, 0.0f);
	ramp = 0.0f;
	last_ramp = 0.0f;
	lengths = 0;
	total_length = 0.0f;
	path = this;
	mass.priority = 9999;
	velocity.set(0.0f, 0.0f, 0.0f);
	jumped = false;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(0x100, 0, false);
	mass.coll_matcher.deny_superset(0x100, 0, false);
	mass.steady = false;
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

void mover_e::pre_init()
{
	class_145ea0::pre_init();
	int i, j;
	if (speed <= 0)
		speed = 1;
	for (i = 0; i < (int)way_speed_count; i++) {
		if (way_speed[i] <= 0)
			way_speed[i] = 1;
	}
	if (no_push) {
		mass.coll_matcher.reset_rules(false);
		mass.stop_matcher.reset_rules(false);
	} else {
		mass.coll_matcher.reset_rules(true);
		mass.coll_matcher.deny_any(0x100, 0, false);
		mass.stop_matcher.reset_rules(true);
		mass.stop_matcher.deny_any(0x100, 0, false);
	}
	way_position = mass.r_position;
	if (orientation)
		way_rotation = mass.c_rotation;
	start_point = v_clamp<int>(start_point, 0, path->way_point_count - 1);
	ascending = start_direction == 0;
	if (path->way_point_count > 1) {
		next_point = cur_point = start_point;
		vf_117(&cur_point, &next_point, ascending ? 1 : -1);
	}
	if (path->way_point_count > 1) {
		way_position = path->way_point[cur_point];
		if (orientation == 2) {
			if (path_type == 1)
				way_rotation = path->way_curve[cur_point] - path->way_point[cur_point];
			else
				way_rotation = path->way_point[next_point] - path->way_point[cur_point];
			way_rotation.normalize();
			cartes_2_ypr(&way_rotation, way_rotation);
		} else if (orientation == 1)
			way_rotation = path->way_rot[cur_point];
	}
	mass.r_position = way_position;
	if (orientation)
		mass.c_rotation = way_rotation;
	set_transforms_dirty();
	if (start_running) {
		active.receive(sid, uid, 1);
		start_running = false;
	}
	mem_sys_free(lengths);
	lengths = (float *)mem_sys_alloc(way_point_count * way_point_count * sizeof(float));
	for (int from = 0; from < (int)way_point_count; from++) {
		for (j = 0; j < (int)way_point_count; j++)
			lengths[from * way_point_count + j] = vf_114(from, j);
	}
	total_length = 0.0f;
	for (i = 0; i < (int)(way_point_count - 1); i++)
		total_length += lengths[i * way_point_count + i + 1];
}

void mover_e::post_init()
{
	object_e::post_init();
	if (!active.value)
		pos_signal.send(sid, uid, cur_point);
	if (box_item) {
		const box_node_t *box = (const box_node_t *)ci_get_mem_nofail(box_item);
		if (box) {
			for (int i = 0; i < 3; i++)
				mass.dimensions[i] = v_max(fabs(box->min[i]), fabs(box->max[i]));
			compute_bbox();
			compute_bsphere();
		}
	}
}

void mover_e::pre_destroy()
{
	object_e::pre_destroy();
	mem_sys_free(lengths);
	lengths = 0;
}

// The linker folded this copy with mover_lin_e::draw (0xfbca0).
void mover_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

void mover_e::handler()
{
	map_e::handler();
	vf_108();
	if (!active.value && pause_start > 0.0f) {
		if (get_time() - pause_start >= path->way_pause[cur_point]) {
			active.receive(sid, uid, 1);
			pause_start = 0.0f;
		}
	}
	if (vf_110())
		pos_signal.send(sid, uid, cur_point);
	vf_109();
}

void mover_e::vf_118(int point)
{
	if (way_stop_only && !active.value) {
		ramp = 0.0f;
		running.send(sid, uid, 0);
	}
}

float mover_e::vf_120(int point)
{
	float time = active_ramp_time;
	if (point >= 0 && point < (int)way_ramp_time_count && way_ramp_time[point] >= 0.0f)
		time = way_ramp_time[point];
	return time;
}

void mover_e::vf_108()
{
	if (loop_toggle.changed) {
		if (loop_toggle.value < way_loop_on_count)
			way_loop_on[loop_toggle.value] ^= true;
		loop_toggle.reset();
		loop_toggle.value = 0;
	}
	if (run_to.changed) {
		run_to.reset();
		if (run_to.value != cur_point || active.value) {
			active.receive(sid, uid, 1);
			target_point = run_to.value;
			if (target_point != next_point && (ascending && target_point <= cur_point || !ascending && target_point >= cur_point)) {
				move_time = vf_113(cur_point, next_point, vf_115(cur_point, next_point)) - move_time;
				int point = cur_point;
				cur_point = next_point;
				next_point = point;
				ascending = !ascending;
			}
		}
	}
	if (reverse.changed) {
		if (reverse.value)
			vf_119();
		reverse.reset();
		reverse.value = 0;
	}
}

void mover_e::vf_109()
{
	float delta = (float)server->loc_tdelta;
	if (active.value) {
		if (path->vf_120(cur_point) <= 0.0f)
			ramp = 1.0f;
		else if (ramp < 1.0f)
			ramp += delta * (1.0f / path->vf_120(cur_point));
	} else if (!way_stop_only) {
		if (path->vf_120(next_point) <= 0.0f)
			ramp = 0.0f;
		else if (ramp > 0.0f)
			ramp -= delta * (1.0f / path->vf_120(next_point));
	}
	ramp = v_clamp(ramp, 0.0f, 1.0f);
	if (active.changed) {
		if (ramp > 0.0f && !running.value) {
			running.send(sid, uid, 1);
			active.reset();
		} else if (ramp == 0.0f && running.value == 1) {
			running.send(sid, uid, 0);
			active.reset();
		}
	}
	last_ramp = ramp;
}

bool mover_e::vf_110()
{
	float delta = (float)get_tdelta();
	bool reached = false;
	jumped = false;
	if (ramp > 0.0f && cur_point != next_point) {
		float drift = (mass.r_position - way_position).length();
		if (drift > 0.001) {
			float time = move_time - vf_113(cur_point, next_point, drift);
			move_time = V_MAX(0.0f, time);
		} else
			move_time += delta * ramp;
		float dist = vf_112(cur_point, next_point, move_time);
		float length = vf_115(cur_point, next_point);
		while (dist - length >= 0.0f) {
			reached = true;
			float rest = move_time - vf_113(cur_point, next_point, length);
			vf_116();
			if (rest > 0.0f)
				move_time = rest;
			length = vf_115(cur_point, next_point);
			dist = vf_112(cur_point, next_point, move_time);
			if (ramp <= 0.0f) {
				dist = 0.0f;
				move_time = 0.0f;
			}
		}
		vf_111(cur_point, next_point, dist);
	}
	return reached;
}

void mover_e::vf_119()
{
	float time = vf_115(cur_point, next_point);
	time = vf_113(cur_point, next_point, time);
	float done = move_time - vf_113(cur_point, next_point, (mass.r_position - way_position).length() + 0.01f);
	done = V_MAX(0.0f, done);
	move_time = time - done;
	int point = cur_point;
	cur_point = next_point;
	next_point = point;
	ascending ^= true;
	way_position = mass.r_position;
}

void mover_e::vf_111(int from, int to, float dist)
{
	vec3_t end;
	vec3_t start;
	vec3_t tangent;
	double length = vf_115(from, to);
	double t = 0.0;
	if (length > 0.0)
		t = dist / length;
	if (path->path_type && !ascending) {
		int point = from;
		from = to;
		to = point;
		t = 1.0 - t;
	}
	if (path->path_type == 0)
		vec3_lerp(&way_position, &path->way_point[from], &path->way_point[to], (float)t);
	else {
		start = (path->way_curve[from] - path->way_point[from]) * path->way_factor[from];
		end = path->way_curve[to] - path->way_point[to];
		smooth_curve(path->way_point[from], start, path->way_point[to], end, (float)t, &way_position, &tangent);
	}
	if (orientation == 1) {
		quat_t rot[3];	// end, start and between: one array (inline budget), in this order (stack)
		rot[1].set_ypr(path->way_rot[from]);
		rot[0].set_ypr(path->way_rot[to]);
		rot[2].slerp(rot[1], rot[0], (float)t);
		way_rotation = rot[2].get_ypr();
	} else if (orientation == 2) {
		if (path_type == 1)
			cartes_2_ypr(&way_rotation, tangent);
		else {
			vec3_t dir;
			dir = path->way_point[to] - path->way_point[from];
			way_rotation = dir;
			way_rotation.normalize();
			cartes_2_ypr(&way_rotation, way_rotation);
		}
	}
}

void mover_e::physics()
{
	object_e::physics();
	velocity.set(0.0f, 0.0f, 0.0f);
	if (vec3_cmp(mass.r_position, way_position) == 1) {
		if (jumped) {
			mass.r_position = way_position;
			set_transforms_dirty();
		} else {
			vec3_t delta;
			delta.subm(way_position, mass.r_position);
			if (mass.physics)
				set_delta(delta);
			else {
				mass.r_position = way_position;
				set_transforms_dirty();
			}
			if (server->loc_tdelta > 0.0)
				velocity = delta / (float)server->loc_tdelta;
		}
	}
	if (vec3_cmp(mass.c_rotation, way_rotation) == 1) {
		mass.c_rotation = way_rotation;
		set_transforms_dirty();
	}
}

// Distance after a time: constant acceleration from the speed at the first point to the speed at the second one.
float mover_e::vf_112(int from, int to, float time)
{
	float length = vf_115(from, to);
	vec2_t speed;

	speed[0] = (float)path->way_speed[from];
	speed[1] = (float)path->way_speed[to];

	if (speed[0] != speed[1]) {
		vec2_t square;

		square[0] = speed[0] * speed[0];
		square[1] = speed[1] * speed[1];

		float diff = square[1] - square[0];
		float dist = diff / (length * 4.0f) * time * time;
		dist += speed[0] * time;

		float acc = diff / (length * 2.0f);

		if (acc < 0.0f && time > speed[0] / fabs(acc) && dist < length)
			dist = length;
		if (dist < 0.0f)
			dist = length;
		return dist;
	}
	return speed[0] * time;
}

// Time for a distance, the inverse of vf_112.
float mover_e::vf_113(int from, int to, float dist)
{
	float length = vf_115(from, to);
	vec2_t speed;

	speed[0] = (float)path->way_speed[from];
	speed[1] = (float)path->way_speed[to];

	if (speed[0] != speed[1]) {
		vec2_t square;

		square[0] = speed[0] * speed[0];
		square[1] = speed[1] * speed[1];

		float diff = square[1] - square[0];
		return (float)((sqrt(dist / length * diff + square[0]) - speed[0]) * (2.0f / diff * length));
	}
	return dist / speed[0];
}

// Length of the way between two points: straight, or measured along the curve in 128 steps.
float mover_e::vf_114(int from, int to)
{
	double length;

	if (path_type == 0) {
		length = vec3_dist(path->way_point[from], path->way_point[to]);
	} else {
		vec3_t start, end;

		start = (path->way_curve[from] - path->way_point[from]) * path->way_factor[from];
		end = (path->way_curve[to] - path->way_point[to]);
		length = 0.0;

		vec3_t pos[2], tangent;	// pos: this step and the one before
		pos[0].set(0.0f, 0.0f, 0.0f);

		for (int i = 0; i <= 128; i++) {
			pos[1] = pos[0];
			smooth_curve(path->way_point[from], start, path->way_point[to], end, i / 128.0f, &pos[0], &tangent);
			if (i > 0)
				length += pos[0].dist(pos[1]);
		}
	}
	return (float)length;
}

float mover_e::vf_115(int from, int to)
{
	if (path->lengths)
		return path->lengths[path->way_point_count * from + to];
	return vf_114(from, to);
}

void mover_e::vf_116()
{
	if (target_point == -1 && path->way_pause[next_point] != 0.0f || target_point == next_point) {
		if (path->way_pause[next_point] > 0.0f && target_point != next_point)
			pause_start = (float)server->loc_time;
		else
			pause_start = 0.0f;
		active.receive(sid, uid, 0);
		if (vf_120(cur_point) <= 0.0f)
			ramp = 0.0f;
		target_point = -1;
	}
	if (cur_point != next_point)
		vf_118(next_point);
	cur_point = next_point;
	if (target_point > -1) {
		if (path->movement == 1) {
			if (target_point < cur_point)
				vf_117(&cur_point, &next_point, -1);
			else if (target_point > cur_point)
				vf_117(&cur_point, &next_point, 1);
		} else if (target_point < cur_point) {
			if (cur_point - target_point < (int)path->way_point_count - cur_point + target_point - 1)
				vf_117(&cur_point, &next_point, -1);
			else
				vf_117(&cur_point, &next_point, 1);
		} else {
			if (target_point - cur_point < (int)path->way_point_count - target_point + cur_point - 1)
				vf_117(&cur_point, &next_point, 1);
			else
				vf_117(&cur_point, &next_point, -1);
		}
	} else if (ascending)
		vf_117(&cur_point, &next_point, 1);
	else
		vf_117(&cur_point, &next_point, -1);
	point_signal.send(sid, uid, 1);
}

void mover_e::vf_117(int *from, int *to, int dir)
{
	if (path->way_loop_on[*from] && path->way_loop[*from] > -1 && path->way_loop[*from] < (int)path->way_point_count)
		*to = path->way_loop[*from];
	else
		*to += dir;
	if (*to < 0) {
		if (path->movement == 2) {
			*from = path->way_point_count - 1;
			*to = *from - 1;
			jumped = true;
		} else if (path->movement == 0)
			*to = path->way_point_count - 1;
		else {
			*to = 1;
			ascending ^= true;
		}
	}
	if (*to > (int)path->way_point_count - 1) {
		if (path->movement == 2) {
			*from = 0;
			*to = 1;
			jumped = true;
		} else if (path->movement == 0)
			*to = 0;
		else {
			*to = path->way_point_count - 2;
			ascending ^= true;
		}
	}
	move_time = 0.0f;
}

// Lines and circles that the editor draws for the path: the way points, the curve through them, the directions and the loops.
int mover_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &camera)
{
	int count = 0;
	int offset = 0;
	int n = 0;
	unsigned int i;
	vec3_t tangent, start, end;
	if ((state == DSE_SELECTED || state == DSE_GHOST) && orientation) {
		ypr_2_cartes(&points[0], mass.c_rotation);
		(points[0] *= 100.0f) += mass.r_position;
		points[1] = vec3_t(4.0f, 0.0f, 0.0f);
		commands[0].type = DTE_CIRCLE;
		commands[0].offset = 0;
		commands[0].count = 1;
		commands[0].color = 0;
		count = 1;
		offset = 2;
	}
	if (way_point_count == 0)
		return count;
	if (path_type == 0) {
		for (unsigned int i = 0; i < way_point_count; i++)
			points[offset + i] = way_point[i];
		V_ASSERT(way_point_count > 0); // the checks are ours; the alignment behind them shows that a check stood here
		commands[count].offset = offset;
		commands[count].type = DTE_LINE_STRIP;
		commands[count].count = way_point_count;
		commands[count].color = 0;
		count++;
		offset += way_point_count;
	} else {
		for (i = 0; i < way_point_count - 1; i++) {
			start = (way_curve[i] - way_point[i]) * way_factor[i];
			end = way_curve[i + 1] - way_point[i + 1];
			for (int j = 0; j <= 16.0f; j++) {
				smooth_curve(way_point[i], start, way_point[i + 1], end, j / 16.0f, &points[offset + n], &tangent);
				n++;
			}
		}
		V_ASSERT(n > 0);
		commands[count].offset = offset;
		commands[count].type = DTE_LINE_STRIP;
		commands[count].count = n;
		commands[count].color = 0;
		count++;
		offset += n;
		n = 0;
		if (state == DSE_SELECTED || state == DSE_GHOST) {
			for (i = 0; i < way_point_count; i++) {
				if (orientation == 2) {
					points[offset] = way_curve[i] - way_point[i];
					points[offset].normalize();
					points[offset] *= 100.0f;
					points[offset] += way_point[i];
					points[offset + 1] = vec3_t(4.0f, 0.0f, 0.0f);
					commands[count].offset = offset;
					commands[count].type = DTE_CIRCLE;
					commands[count].count = 1;
					commands[count].color = 0;
					count++;
					offset += 2;
				}
				points[offset] = way_point[i];
				points[offset + 1] = (way_point[i] - way_curve[i]) * way_factor[i];
				points[offset + 1] += way_point[i];
				commands[count].offset = offset;
				commands[count].type = DTE_LINE;
				commands[count].count = 1;
				commands[count].color = 0;
				count++;
				offset += 2;
			}
		}
	}
	if (orientation == 1 && (state == DSE_SELECTED || state == DSE_GHOST)) {
		for (i = 0; i < way_point_count; i++) {
			points[offset] = way_rot[i];
			ypr_2_cartes(&points[offset], points[offset]);
			(points[offset] *= 100.0f) += way_point[i];
			points[offset + 1] = vec3_t(4.0f, 0.0f, 0.0f);
			commands[count].offset = offset;
			commands[count].type = DTE_CIRCLE;
			commands[count].count = 1;
			commands[count].color = 0;
			count++;
			offset += 2;
		}
	}
	if (movement == 0) {
		if (path_type == 0) {
			points[offset] = way_point[way_point_count - 1];
			points[offset + 1] = way_point[0];
			commands[count].offset = offset;
			commands[count].type = DTE_LINE;
			commands[count].count = 1;
			commands[count].color = 0xffa0a0a0;
			count++;
			offset += 2;
		} else {
			start = (way_curve[way_point_count - 1] - way_point[way_point_count - 1]) * way_factor[way_point_count - 1];
			end = way_curve[0] - way_point[0];
			for (int j = 0; j <= 16.0f; j++) {
				smooth_curve(way_point[way_point_count - 1], start, way_point[0], end, j / 16.0f, &points[offset + n], &tangent);
				n++;
			}
			commands[count].offset = offset;
			commands[count].type = DTE_LINE_STRIP;
			commands[count].count = n;
			commands[count].color = 0xffa0a0a0;
			count++;
			offset += n;
			n = 0;
		}
	}
	for (unsigned int k = 0; k < way_loop_count; k++) {
		int next = way_loop[k];
		if (next >= 0 && next < (int)way_loop_count) {
			unsigned int color = way_loop_on_count >= way_loop_count && way_loop_on[k] ? 0xff009000 : 0xff000090;
			if (path_type == 0) {
				points[offset] = way_point[k];
				points[offset + 1] = way_point[way_loop[k]];
				commands[count].offset = offset;
				commands[count].type = DTE_LINE;
				commands[count].count = 1;
				commands[count].color = color;
				count++;
				offset += 2;
			} else if (path_type == 1) {
				start = (way_curve[k] - way_point[k]) * way_factor[k];
				end = way_curve[way_loop[k]] - way_point[way_loop[k]];
				for (unsigned int j = 0; j <= 16.0f; j++) {
					smooth_curve(way_point[k], start, way_point[way_loop[k]], end, j / 16.0f, &points[offset + n], &tangent);
					n++;
				}
				commands[count].offset = offset;
				commands[count].type = DTE_LINE_STRIP;
				commands[count].count = n;
				commands[count].color = color;
				count++;
				offset += n;
				n = 0;
			}
		}
	}
	return count;
}

bool mover_e::edit_val_changed(const char *name, int index, const char *new_value, const char *old_value)
{
	entity_base_t::edit_val_changed(name, index, new_value, old_value);
	if (strcmp(name, "speed") == 0) {
		int old_speed = v_atoi(old_value);
		for (int i = 0; i < (int)way_speed_count; i++) {
			if (way_speed[i] == old_speed)
				way_speed[i] = speed;
		}
		return true;
	}
	return false;
}

void mover_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (stricmp(def->name, "way_curve") == 0) {
		if (way_curve_count == 1) {
			way_point[index] = mass.r_position;
			way_point[index][0] += 32.0f;
			way_curve[index] = way_point[index];
			way_curve[index][0] += 32.0f;
			way_curve[index][2] += 32.0f;
		} else if (index > 0 && index < (int)way_point_count - 1) {
			vec3_lerp(&way_point[index], &way_point[index - 1], &way_point[index + 1], 0.5f);
			vec3_lerp(&way_curve[index], &way_curve[index - 1], &way_curve[index + 1], 0.5f);
		} else if (way_point_count > 0 && index == 0) {
			vec3_lerp(&way_point[0], &way_curve[1], &way_point[1], 1.6f);
			way_curve[0] = way_curve[1] - way_point[1];
			way_curve[0] = way_point[0] + way_curve[0];
		} else {
			if (path_type == 0) {
				vec3_t step(0.0f, 0.0f, 32.0f);
				if (way_point_count > 2)
					vec3_lerp(&way_point[index], &way_point[index - 2], &way_point[index - 1], 2.0f);
				else
					way_point[index] = way_point[index - 1] + step;
			} else
				vec3_lerp(&way_point[index], &way_point[index - 1], &way_curve[index - 1], 1.5f);
			way_curve[index] = way_curve[index - 1] - way_point[index - 1];
			way_curve[index] = way_point[index] + way_curve[index];
		}
	} else if (stricmp(def->name, "way_rot") == 0) {
		if (way_rot_count == 1)
			way_rot[index].set(0.0f, 0.0f, 0.0f);
		else if (index == 0 && way_point_count > 1)
			way_rot[0] = way_rot[1];
		else
			way_rot[index] = way_rot[index - 1];
	} else if (stricmp(def->name, "way_speed") == 0)
		way_speed[index] = speed;
}

bool mover_e::edit_evalue_valid(evalue_def_t *def)
{
	if (strcmp(def->name, "way_curve") == 0) {
		if (path_type != 1)
			return false;
	} else if (strcmp(def->name, "way_rot") == 0) {
		if (orientation != 1)
			return false;
	} else if (strcmp(def->name, "rotation") == 0) {
		if (orientation == 0)
			return false;
	}
	return true;
}

void mover_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	vfs_write(file, &mass.r_position, 12);
	vfs_write(file, &mass.c_rotation, 12);
	vfs_write(file, &cur_point, 4);
	vfs_write(file, &next_point, 4);
	vfs_write(file, &target_point, 4);
	vfs_write(file, &ascending, 1);
	vfs_write(file, &move_time, 4);
	vfs_write(file, &way_rotation, 12);
	vfs_write(file, &way_position, 12);
	vfs_write(file, &ramp, 4);
	vfs_write(file, &last_ramp, 4);
	vfs_write(file, &velocity, 12);
	vfs_write(file, &pause_start, 4);
	vfs_write(file, &run_to.value, 4);
	vfs_write(file, &active.value, 4);
	vfs_write(file, &loop_toggle.value, 4);
	vfs_write(file, &reverse.value, 4);
	vfs_write(file, &point_signal.value, 4);
	vfs_write(file, &pos_signal.value, 4);
	vfs_write(file, &running.value, 4);
}

void mover_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	vfs_read(file, &mass.r_position, 12);
	vfs_read(file, &mass.c_rotation, 12);
	vfs_read(file, &cur_point, 4);
	vfs_read(file, &next_point, 4);
	vfs_read(file, &target_point, 4);
	vfs_read(file, &ascending, 1);
	vfs_read(file, &move_time, 4);
	vfs_read(file, &way_rotation, 12);
	vfs_read(file, &way_position, 12);
	vfs_read(file, &ramp, 4);
	vfs_read(file, &last_ramp, 4);
	vfs_read(file, &velocity, 12);
	vfs_read(file, &pause_start, 4);
	vfs_read(file, &run_to.value, 4);
	vfs_read(file, &active.value, 4);
	vfs_read(file, &loop_toggle.value, 4);
	vfs_read(file, &reverse.value, 4);
	vfs_read(file, &point_signal.value, 4);
	vfs_read(file, &pos_signal.value, 4);
	vfs_read(file, &running.value, 4);
	if (!active.value) {
		pos_signal.send(sid, uid, cur_point);
	}
	set_transforms_dirty();
}

void mover_e::system()
{
	entity_t::system();
}

