// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/utility_track_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/if_rend.h"
#include "game/point_dist.h"
#include <stddef.h>
#include <string.h>
#include <math.h>

const char *classname_utility_track = "utility_track";

static const int route_steps = 128;	// a curve is drawn in so many parts; names ours
static const float route_step = 1.0f / (float)route_steps;	// read at 0xb8514
static const float def_route_speed = 100.0f;
static vec3_t def_route_point_value(0.0f, 0.0f, 0.0f);
static vec3_t def_route_dir_value(0.0f, 0.0f, 0.0f);
static vec3_t def_route_orient_value(0.0f, 0.0f, 0.0f);
static bool def_draw_loop = false;

evalue_def_t utility_track_e::evd_draw_loop = { &object_e::evd_useable, "draw_loop", 0, &def_draw_loop, ET_BOOL, 0x0, 1, -1, offsetof(utility_track_e, draw_loop), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t utility_track_e::evd_route_point = { &utility_track_e::evd_draw_loop, "route_point", 0, &def_route_point_value, ET_POINT, 0x382, sizeof(vec3_t), 8, offsetof(utility_track_e, route_point), -1, offsetof(utility_track_e, route_point_count), 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_dir = { &utility_track_e::evd_route_point, "route_dir", 0, &def_route_dir_value, ET_POINT, 0x122, sizeof(vec3_t), 8, offsetof(utility_track_e, route_dir), -1, offsetof(utility_track_e, route_dir_count), 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_orient = { &utility_track_e::evd_route_dir, "route_orient", 0, &def_route_orient_value, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, offsetof(utility_track_e, route_orient), -1, offsetof(utility_track_e, route_orient_count), 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_speed = { &utility_track_e::evd_route_orient, "route_speed", 0, &def_route_speed, ET_REAL, 0x102, 4, 8, offsetof(utility_track_e, route_speed), -1, offsetof(utility_track_e, route_speed_count), 0, ME_REAL, 0 };
evalue_def_t utility_track_e::evd_track = { &utility_track_e::evd_route_speed, "track", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"route_point route_dir route_orient route_speed" };
evalue_def_t utility_track_e::evd_end_link_name = { &utility_track_e::evd_track, "end_link_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(utility_track_e, end_link_name), -1, -1, 0, ME_STRING, 0 };

static void curve_tangent(const vec3_t &p0, const vec3_t &p1, const vec3_t &p2, const vec3_t &p3, float t, vec3_t *out);

utility_track_e::utility_track_e()
{
	route_point = 0;
	route_point_count = 0;
	route_dir = 0;
	route_dir_count = 0;
	route_orient = 0;
	route_orient_count = 0;
	route_speed = 0;
	route_speed_count = 0;
	draw_loop = def_draw_loop;
	end_link_name[0] = '\0';
	orient = 0;
	next_track = 0;
	route_length = 0;
	curve_points = 0;
	curve_lengths = 0;
	type |= 0x200000;
	type_user |= 0x80;
}

utility_track_e::~utility_track_e()
{
	mem_sys_free(route_point);
	mem_sys_free(route_dir);
	mem_sys_free(route_orient);
	mem_sys_free(route_speed);
	mem_sys_free(orient);
}

void utility_track_e::init()
{
	object_e::init();
	orient = (quat_t *)mem_sys_alloc(route_orient_count * sizeof(quat_t));
	for (unsigned int i = 0; i < route_orient_count; i++)
		orient[i].set_ypr(route_orient[i]);
	route_length = (float *)mem_sys_alloc(route_point_count * sizeof(float));
	curve_points = (vec3_t **)mem_sys_alloc(route_point_count * sizeof(vec3_t *));
	curve_lengths = (float **)mem_sys_alloc(route_point_count * sizeof(float *));
	for (unsigned int j = 0; j < route_point_count; j++) {
		curve_points[j] = (vec3_t *)mem_sys_alloc(129 * sizeof(vec3_t));
		curve_lengths[j] = (float *)mem_sys_alloc(128 * sizeof(float));
		if (route_point_count == 1)
			break;
		route_length[j] = vf_94(j, j < route_point_count - 1 ? j + 1 : 0);
	}
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, end_link_name);
	next_track = (utility_track_e *)spawn_search_get();
	spawn_search_stop();
}

void utility_track_e::destroy()
{
	if (curve_points) {
		for (int i = 0; i < route_point_count; i++) {
			mem_sys_free(curve_points[i]);
			mem_sys_free(curve_lengths[i]);
		}
	}
	mem_sys_free(curve_points);
	curve_points = 0;
	mem_sys_free(curve_lengths);
	curve_lengths = 0;
	mem_sys_free(route_length);
	route_length = 0;
	if (orient)
		mem_sys_free(orient);
	orient = 0;
	entity_t::destroy();
}

// Moves the object along the track. flags: 2 back and forth, 4 closed, 8 starts again, 0x20 with route_speed, 0x40 with route_orient.
bool utility_track_e::sub_b7c90(object_e *object, int *point, float *time, int *step, int flags, float *speed, vec3_t *direction)
{
	if (route_point_count == 1)
		return false;
	float t, dist, length;
	int next;
	float delta = (float)server->loc_tdelta;
	*time += delta;
	do {
		if (flags & 4) {
			if (*step == 1 && *point == route_point_count - 1)
				next = 0;
			else if (*step == -1 && *point == 0)
				next = route_point_count - 1;
			else
				next = *point + *step;
		} else {
			next = *point + *step;
		}
		length = vf_95(*point, next);
		if (flags & 0x20) {
			float from_speed = route_speed[*point];
			float to_speed = route_speed[next];
			float diff = to_speed * to_speed - from_speed * from_speed;
			dist = *time * *time * (diff / (length * 4.0f));
			dist += from_speed * *time;
			float accel = diff / (length * 2.0f);
			if ((accel < 0.0f && *time > from_speed / fabs(accel) && dist < length) || dist < 0.0f)
				dist = length;
		} else {
			dist = *time * *speed;
		}
		t = dist / length;
		if (dist >= length) {
			if (next != 0 && next != route_point_count - 1) {
				*time -= vf_96(*point, next, flags, *speed, length);
				*point += *step;
			} else if (flags & 2) {
				*time -= vf_96(*point, next, flags, *speed, length);
				*step = -*step;
				*point = next;
			} else if (flags & 4) {
				*time -= vf_96(*point, next, flags, *speed, length);
				*point = next;
			} else if (flags & 8) {
				*time -= vf_96(*point, next, flags, *speed, length);
				*point = next == 0 ? route_point_count - 1 : 0;
				object->mass.r_position = route_point[*point];
				object->set_transforms_dirty();
			} else {
				t = 1.0f;
				object->mass.r_position = route_point[next];
				sub_b8240(object, *point, next, *step, flags, t, direction);
				if (flags & 0x20)
					*speed = route_speed[*point] * (1.0f - t) + route_speed[next] * t;
				object->set_transforms_dirty();
				return false;
			}
			if (*time < 0.0f)
				*time = 0.0f;
		}
	} while (t > 1.0f);
	int advance = *step;
	int i = advance == 1 ? 0 : 127;
	int section = advance == 1 ? *point : *point == 0 ? route_point_count - 1 : *point - 1;
	float rest = dist;
	while (rest > curve_lengths[section][i]) {
		rest -= curve_lengths[section][i];
		i += advance;
		if (i >= 128 || i <= 0) {
			i -= advance;
			rest = curve_points[section][i + advance].dist(curve_points[section][i]);
			break;
		}
	}
	vec3_t pos;
	pos = curve_points[section][i + advance] - curve_points[section][i];
	pos.normalize_fast();
	pos *= rest;
	pos += curve_points[section][i];
	if (object->mass.physics)
		object->set_delta(pos - object->get_world_pos());
	else
		object->mass.r_position = pos;
	sub_b8240(object, *point, next, *step, flags, t, direction);
	if (flags & 0x20)
		*speed = route_speed[*point] * (1.0f - t) + route_speed[next] * t;
	object->set_transforms_dirty();
	if (direction)
		*direction *= *speed;
	return true;
}

void utility_track_e::sub_b8240(object_e *object, int from, int to, int step, int flags, float t, vec3_t *direction)
{
	vec3_t from_control, to_control, tangent;
	if (step == 1) {
		from_control = route_dir[from];
		to_control = route_point[to] - (route_dir[to] - route_point[to]);
	} else {
		from_control = route_point[from] - (route_dir[from] - route_point[from]);
		to_control = route_dir[to];
	}
	curve_tangent(route_point[from], from_control, to_control, route_point[to], t, &tangent);
	if (flags & 0x40) {
		quat_t rotation;
		rotation.slerp(orient[from], orient[to], t);
		rotation.get_ypr(&object->mass.c_rotation);
		if (direction) {
			if (tangent.length_squared() > 0.0001f) {
				*direction = tangent;
				vec3_normalize_fast(direction, *direction);
			} else {
				direction->set(0.0f, 0.0f, 0.0f);
			}
		}
	} else {
		if (tangent.length_squared() > 0.0001f) {
			tangent.normalize_fast();
			cartes_2_ypr(&object->mass.c_rotation, tangent);
		} else {
			object->mass.c_rotation.set(0.0f, 0.0f, 0.0f);
		}
		if (direction)
			ypr_2_cartes(direction, object->mass.c_rotation);
	}
}

// Point of the curve with the control points p0, p1, p2, p3 at t. The name is ours.
static inline void curve_point(const vec3_t &p0, const vec3_t &p1, const vec3_t &p2, const vec3_t &p3, float t, vec3_t *out)
{
	float t2 = t * t;
	float t3 = t2 * t;
	float s = 1.0f - t;
	float s2 = s * s;
	float a = s2 * s;
	float b = s2 * t * 3.0f;
	float c = s * t2 * 3.0f;
	out->set(a * p0[0] + b * p1[0] + c * p2[0] + t3 * p3[0],
		a * p0[1] + b * p1[1] + c * p2[1] + t3 * p3[1],
		a * p0[2] + b * p1[2] + c * p2[2] + t3 * p3[2]);
}

float utility_track_e::vf_94(int from, int to)
{
	double length = 0.0;
	vec3_t offset;
	offset = route_dir[to] - route_point[to];
	vec3_t to_control = route_point[to] - offset;
	curve_points[from][0] = route_point[from];
	for (int i = 1; i < 128; i++) {
		curve_point(route_point[from], route_dir[from], to_control, route_point[to], i * route_step, &curve_points[from][i]);
		curve_lengths[from][i - 1] = point_dist(curve_points[from][i], curve_points[from][i - 1]);
		length += curve_lengths[from][i - 1];
	}
	curve_points[from][128] = route_point[to];
	curve_lengths[from][127] = curve_points[from][128].dist(curve_points[from][127]);
	double total = length + curve_lengths[from][127];
	return (float)total;
}

float utility_track_e::vf_95(int from, int to)
{
	if (route_length) {
		int i;
		if ((from == 0 && to == route_point_count - 1) || (to == 0 && from == route_point_count - 1))
			i = route_point_count - 1;
		else
			i = __min(from, to);
		return route_length[i];
	}
	return 0.0f;
}

float utility_track_e::vf_96(int from, int to, int flags, float speed, float length)
{
	float section = vf_95(from, to);
	if (flags & 0x20) {
		float speeds[2];
		speeds[0] = route_speed[from];
		speeds[1] = route_speed[to];
		if (speeds[0] != speeds[1]) {
			float square = speeds[0] * speeds[0];
			float to_square = speeds[1] * speeds[1];
			return (sqrt_rgh(length / section * (to_square - square) + square) - speeds[0]) * (2.0f / (to_square - square) * section);
		}
		return length / speeds[0];
	}
	if (speed != 0.0f)
		return length / speed;
	return 0.0f;
}

void utility_track_e::draw(const vec3_t &view)
{
	entity_t::draw(view);
	if (game_module->sub_e6eb0() && route_point_count) {
		rend_set_projection_type((projection_mode_t)1);
		int i;
		for (i = 0; i < route_point_count - 1; i++) {
			for (int j = 0; j < 128; j++)
				rend_line_plain(0xffff00, curve_points[i][j], curve_points[i][j + 1]);
		}
		for (i = 0; i < route_point_count; i++) {
			vec3_t line[2];
			line[0] = route_point[i];
			line[1] = route_point[i];
			rend_line_plain(0xff0000, line[0], line[1]);
			line[0] = route_point[i];
			line[1] = route_dir[i];
			rend_line_plain(0xff00, line[0], line[1]);
			line[0] = route_point[i];
			ypr_2_cartes(&line[1], route_orient[i]);
			line[1] *= 25.0f;
			line[1] += line[0];
			rend_line_plain(0xff, line[0], line[1]);
		}
	}
}

void utility_track_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (!stricmp(def->name, "route_dir")) {
		if (route_point_count == 1) {
			route_point[index] = mass.r_position;
			route_point[index][0] += 32.0f;
		} else if (index > 0 && index < route_point_count - 1) {
			route_point[index].lerp(route_point[index - 1], route_point[index + 1], 0.5f);
		} else {
			route_point[index].lerp(route_point[index - 1], route_dir[index - 1], 1.5f);
		}
		if (route_dir_count == 1) {
			route_dir[index] = route_point[index];
			route_dir[index][0] += 32.0f;
			route_dir[index][2] += 32.0f;
		} else {
			route_dir[index] = route_dir[index - 1] - route_point[index - 1];
			route_dir[index] = route_point[index] + route_dir[index];
		}
	}
}

void utility_track_e::edit_init()
{
	entity_base_t::edit_init();
	if ((unsigned int)route_orient_count < route_point_count) {
		set_value_size("route_orient", route_point_count);
	}
}

int utility_track_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	int i, j;
	int total = 0;
	if (route_point_count == 0)
		return 0;
	vec3_t from_dir, to_dir, dir;
	for (i = 0; i < route_point_count - 1; i++) {
		j = 0;
		from_dir = route_dir[i] - route_point[i];
		to_dir = route_dir[i + 1] - route_point[i + 1];
		vec3_t *point = &points[total];
		total += 33;
		while (j <= 32) {
			smooth_curve(route_point[i], from_dir, route_point[i + 1], to_dir, j * 0.03125f, point, &dir);
			point++;
			j++;
		}
	}
	int count = 1;
	commands[0].type = DTE_LINE_STRIP;
	commands[0].offset = 0;
	commands[0].count = total;
	commands[0].color = 0xffafaf00;
	if (draw_loop) {
		from_dir = route_dir[route_point_count - 1] - route_point[route_point_count - 1];
		to_dir = route_dir[0] - route_point[0];
		vec3_t *point = &points[total];
		for (j = 0; j <= 32; j++) {
			smooth_curve(route_point[route_point_count - 1], from_dir, route_point[0], to_dir, j * 0.03125f, point, &dir);
			point++;
		}
		commands[1].type = DTE_LINE_STRIP;
		commands[1].offset = total;
		commands[1].count = 33;
		commands[1].color = 0xffa0a0a0;
		count = 2;
	}
	return count;
}

evalue_def_t *utility_track_e::get_evalue_root()
{
	return &evd_end_link_name;
}

const char *utility_track_e::get_classname()
{
	return classname_utility_track;
}

const char *utility_track_e::get_default_name()
{
	return classname_utility_track;
}

// Derivative of the curve with the control points p0, p1, p2, p3 at t. The name is ours.
static void curve_tangent(const vec3_t &p0, const vec3_t &p1, const vec3_t &p2, const vec3_t &p3, float t, vec3_t *out)
{
	float t2 = t * t;
	float a = 6.0f * t - 3.0f * t2 - 3.0f;
	float b = 9.0f * t2 - 12.0f * t + 3.0f;
	float c = 6.0f * t - 9.0f * t2;
	float d = 3.0f * t2;
	out->set(a * p0[0] + b * p1[0] + c * p2[0] + d * p3[0],
		a * p0[1] + b * p1[1] + c * p2[1] + d * p3[1],
		a * p0[2] + b * p1[2] + c * p2[2] + d * p3[2]);
}
