// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/game_track_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_asm.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <malloc.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

#define max(a, b) (((a) > (b)) ? (a) : (b))

const char *classname_game_track = "game_track";

static const char *enum_sync_cameras[] = { "Don't Edit Sync", (const char *)0, "Literal Offset", (const char *)1, "Length Scale", (const char *)2, 0 };
static vec3_t def_val_route_point(0.0f, 0.0f, 0.0f);
static vec3_t def_val_route_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_val_camera_offset(300.0f, 0.0f, 0.0f);
static vec3_t def_val_add_offset(0.0f, 0.0f, 0.0f);
static bool def_no_offset = false;
static bool def_sync_cameras = false;
static bool def_looped = false;
static const float min_length = 0.001f;	// 0x138680, name ours
static const float max_steps = 32.0f;	// 0x138684, name ours

evalue_def_t game_track_e::evd_route_point = { class_138490::last_evalue_def(), "route_point", 0, &def_val_route_point, ET_POINT, 0x382, sizeof(vec3_t), 8, offsetof(game_track_e, route_point), -1, offsetof(game_track_e, route_point_count), 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_route_dir = { &game_track_e::evd_route_point, "route_dir", 0, &def_val_route_dir, ET_POINT, 0x122, sizeof(vec3_t), 8, offsetof(game_track_e, route_dir), -1, offsetof(game_track_e, route_dir_count), 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_camera_offset = { &game_track_e::evd_route_dir, "camera_offset", 0, &def_val_camera_offset, ET_POINT, 0x122, sizeof(vec3_t), 8, offsetof(game_track_e, camera_offset), -1, offsetof(game_track_e, camera_offset_count), 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_no_offset = { &game_track_e::evd_camera_offset, "no_offset", 0, &def_no_offset, ET_BOOL, 0x2, 1, 8, offsetof(game_track_e, no_offset), -1, offsetof(game_track_e, no_offset_count), 0, ME_BOOL, 0 };
evalue_def_t game_track_e::evd_add_offset = { &game_track_e::evd_no_offset, "add_offset", 0, &def_val_add_offset, ET_POINT, 0x2, sizeof(vec3_t), 8, offsetof(game_track_e, add_offset), -1, offsetof(game_track_e, add_offset_count), 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_sync_cameras = { &game_track_e::evd_add_offset, "sync_cameras", 0, &def_sync_cameras, ET_ENUM, 0x0, sizeof(int), -1, offsetof(game_track_e, sync_cameras), -1, -1, 0, ME_INT, (void *)enum_sync_cameras };
evalue_def_t game_track_e::evd_looped = { &game_track_e::evd_sync_cameras, "looped", 0, &def_looped, ET_BOOL, 0x0, 1, -1, offsetof(game_track_e, looped), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t game_track_e::evd_track = { &game_track_e::evd_looped, "track", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"route_point route_dir camera_offset no_offset add_offset" };

game_track_e::game_track_e()
{
	route_point = 0;
	route_point_count = 0;
	route_dir = 0;
	route_dir_count = 0;
	camera_offset = 0;
	camera_offset_count = 0;
	no_offset = 0;
	no_offset_count = 0;
	add_offset = 0;
	add_offset_count = 0;
	sync_cameras = def_sync_cameras;
	looped = def_looped;
	step_count = 0;
	curve = 0;
	stride = 0;
	ready = false;
}

game_track_e::~game_track_e()
{
	mem_sys_free(route_point);
	mem_sys_free(route_dir);
	mem_sys_free(camera_offset);
	mem_sys_free(no_offset);
	mem_sys_free(add_offset);
}

void game_track_e::edit_init()
{
	entity_base_t::edit_init();
	if ((unsigned int)no_offset_count < route_point_count) {
		set_value_size("no_offset", route_point_count);
	}
	if ((unsigned int)add_offset_count < route_point_count) {
		set_value_size("add_offset", route_point_count);
	}
	ready = true;
}

void game_track_e::pre_init()
{
	class_1379c8::pre_init();
	if ((unsigned int)route_point_count < 2)
		looped = false;
	for (unsigned int i = 0; i < route_point_count; i++) {
		camera_offset[i][1] -= route_point[i][1];
		route_point[i][1] = 0.0f;
		route_dir[i][1] = 0.0f;
		if (i == route_point_count - 1 && looped && route_point_count > 1)
			get_side_dir(&route_dir[i], i, 0);
		else
			get_side_dir(&route_dir[i], i, i + 1);
	}
	build_curve();
	ready = true;
}

void game_track_e::destroy()
{
	class_138490::destroy();
	mem_sys_free(step_count);
	step_count = 0;
	mem_sys_free(curve);
	curve = 0;
}

void game_track_e::build_curve()
{
	vec4_t *prev = 0;
	unsigned int i;
	mem_sys_free(step_count);
	step_count = (int *)mem_sys_alloc(route_point_count * sizeof(int));
	stride = 0;
	for (i = 0; i < route_point_count; i++) {
		step_count[i] = get_steps(i);
		int n2 = step_count[i] + 1;
		stride = max(stride, (unsigned int)n2);
	}
	mem_sys_free(curve);
	curve = (vec4_t *)mem_sys_alloc(stride * route_point_count * sizeof(vec4_t));
	memset(curve, 0, stride * route_point_count * sizeof(vec4_t));
	for (i = 0; i < route_point_count; i++) {
		unsigned int next = i + 1;
		if (i >= route_point_count - 1 && (!looped || (unsigned int)route_point_count <= 1)) {
			int n = route_point_count - 1;
			vec4_t *point = &curve[n * stride];
			*point = route_point[route_point_count - 1];
			if (!prev)
				(*point)[3] = 0.0f;
			else
				(*point)[3] = point->dist(*prev) + (*prev)[3];
			prev = point;
		} else {
			if (i >= route_point_count - 1)
				next = 0;
			// The frame has room for a third element that is not used; a variable of its own would leave no room.
			vec3_t line[3];
			vec3_t dir;
			line[0] = route_dir[i] - route_point[i];
			line[1] = route_dir[next] - route_point[next];
			for (unsigned int j = 0; j <= step_count[i]; j++) {
				vec4_t *point = &curve[stride * i + j];
				smooth_curve(route_point[i], line[0], route_point[next], line[1], (float)j / step_count[i], point, &dir);
				if (!prev)
					(*point)[3] = 0.0f;
				else
					(*point)[3] = point->dist(*prev) + (*prev)[3];
				prev = point;
			}
		}
	}
}

void game_track_e::get_side_dir(vec3_t *dir, int from, int to)
{
	*dir = route_dir[from];
	if (from < route_point_count && to < route_point_count) {
		vec3_t line[2];
		line[0] = route_dir[from];
		line[0][1] = route_point[from][1];
		line[0] = line[0] - route_point[from];
		line[1] = route_point[from];
		line[1][1] = route_point[to][1];
		line[1] = line[1] - route_point[to];
		if (line[0].length() > line[1].length() * 0.5f) {
			line[0].normalize_fast();
			line[0].mul(line[1].length() * 0.5f);
			*dir = route_point[from] + line[0];
		}
	}
	if (route_point_count > 0)
		(*dir)[1] = route_point[0][1];
}

void game_track_e::get_plane(const vec3_t &a, const vec3_t &b, vec4_t *plane)
{
	if (plane) {
		vec3_t up;
		up = b;
		up[1] += 1.0f;
		points_compute_equation(a, b, up, plane, 0.0f);
	}
}

int game_track_e::vf_115(class_137378 *object)
{
	int same = 1;
	vec3_t rotation;
	vec3_t dir;
	vec3_t view;
	vf_114(object, &rotation);
	ypr_2_cartes(&dir, rotation);
	dir[1] = 0.0f;
	dir.normalize_fast();
	ypr_2_cartes(&view, object->mass.c_rotation);
	view[1] = 0.0f;
	view.normalize_fast();
	if ((view - dir).length() > 0.5f)
		same = 0;
	return same;
}

bool game_track_e::find_step(const vec3_t &pos, int segment, int *step)
{
	bool found = false;
	if (segment < 0 || segment > route_point_count - 1)
		return false;
	for (int i = 0; i < step_count[segment] && !found; i++) {
		if (on_step(pos, segment, i)) {
			*step = i;
			found = true;
		}
	}
	return found;
}

bool game_track_e::on_step(const vec3_t &pos, int segment, int step)
{
	vec3_t line[2];
	vec3_t point;
	point = pos;
	point[1] = 0.0f;
	get_line(segment, step, &line[0], &line[1]);
	return point_on_line_xz(line[0], line[1], point) == 2;
}

int game_track_e::get_steps(int segment)
{
	int steps = (int)max_steps;
	int next;
	vec3_t point;
	if (segment >= route_point_count - 1 && !(segment == route_point_count - 1 && looped))
		return 1;
	if (segment == route_point_count - 1)
		next = 0;
	else
		next = segment + 1;
	float from = get_line_point_squaredist(route_point[segment], route_dir[segment], route_point[next], &point);
	vec3_t *dir = route_dir;
	float to = get_line_point_squaredist(dir[segment], route_point[next], route_dir[next], &point);
	if (from < 1.0f && to < 1.0f)
		return 1;
	if (from < 5.0f && to < 5.0f)
		return (int)(max_steps * 0.25f);
	if (from < 10.0f && to < 10.0f)
		return (int)(max_steps * 0.5f);
	return steps;
}

// Whether the point lies beside the segment: in front of both ends, each looking at the other.
bool game_track_e::is_beside(const vec3_t &pos, const vec3_t &a, const vec3_t &b)
{
	bool result = false;
	vec3_t dir;
	vec3_t to;
	dir = b - a;
	dir.normalize_fast();
	cartes_2_ypr(&dir, dir);
	to = pos - a;
	to.normalize_fast();
	to.rotate_yaw(-dir[1]);
	if (to[2] >= 0.0f) {
		dir = a - b;
		dir.normalize_fast();
		cartes_2_ypr(&dir, dir);
		to = pos - b;
		to.normalize_fast();
		to.rotate_yaw(-dir[1]);
		if (to[2] >= 0.0f)
			result = true;
	}
	return result;
}

int game_track_e::find_segment(class_137378 *object, int *step)
{
	float best = 3.37e38f;
	int best_segment = -3;
	int best_step = -3;
	int found = -3;
	int tried[3] = { -3, -3 };	// the third element is not used, but the stack has it
	float to_start, to_end;
	int segment = object->field_b58;
	int old_step = object->field_b5c;
	unsigned int i;
	vec3_t pos;
	if (segment < -2 || segment > route_point_count - 1)
		segment = -3;
	if (segment == -3 || segment == -1 || segment == -2 || old_step < 0 || old_step > step_count[segment] - 1)
		old_step = -3;
	if (step)
		*step = -3;
	pos = object->mass.r_position;
	pos[1] = 0.0f;
	if (segment >= 0 && on_step(pos, segment, old_step)) {
		found = segment;
		if (step)
			*step = old_step;
	}
	if (found == -3 && segment > 0) {
		tried[0] = segment - 1;
		if (find_step(pos, tried[0], step))
			found = tried[0];
	}
	if (found == -3 && segment >= 0 && segment < route_point_count - 2) {
		tried[1] = segment + 1;
		if (find_step(pos, tried[1], step))
			found = tried[1];
	}
	for (i = 0; i < route_point_count - 1 && found == -3; i++) {
		if (i != tried[0] && i != tried[1] && find_step(pos, i, step))
			found = i;
	}
	if (found == -3 && looped && find_step(pos, route_point_count - 1, step))
		found = route_point_count - 1;
	if (found == -3) {
		vec3_t dir;
		dir = route_point[0] - pos;
		to_start = vec3_length_squared(dir);
		dir = route_point[route_point_count - 1] - pos;
		to_end = vec3_length_squared(dir);
		int side = point_on_line_xz(route_dir[0], route_point[0], pos);
		if (side == 3 || side == 2)
			found = -1;
		if (found == -3 || to_end < to_start) {
			side = point_on_line_xz(route_point[route_point_count - 1], route_dir[route_point_count - 1], pos);
			if (side == 3 || side == 2)
				found = -2;
		}
	}
	if (found == -3 || ((found == -1 || found == -2) && object->field_b38.length_squared() < 0.001f)) {
		if (segment >= 0 && segment + 1 <= route_point_count - 1) {
			find_nearest(pos, segment, &best, &best_segment, &best_step);
			find_nearest(pos, segment + 1, &best, &best_segment, &best_step);
			find_nearest(pos, segment - 1, &best, &best_segment, &best_step);
		} else {
			for (i = 0; i < route_point_count - 1; i++)
				find_nearest(pos, i, &best, &best_segment, &best_step);
		}
		if (found == -3 || (best < to_start && best < to_end)) {
			found = best_segment;
			if (step)
				*step = best_step;
		}
	}
	return found;
}

void game_track_e::find_nearest(const vec3_t &pos, int segment, float *best, int *best_segment, int *best_step)
{
	if (segment >= 0 && segment <= route_point_count - 2) {
		for (int i = 0; i < step_count[segment]; i++) {
			vec3_t line[2];
			vec3_t point;
			float distance;
			get_line(segment, i, &line[0], &line[1]);
			if (is_beside(pos, line[0], line[1]))
				distance = get_line_point_squaredist(line[1], line[0], pos, &point);
			else
				distance = vec3_dist_squared(line[0], pos);
			if (distance < *best) {
				*best_segment = segment;
				*best_step = i;
				*best = distance;
			}
		}
	}
}

bool game_track_e::get_line(int segment, int step, vec3_t *a, vec3_t *b)
{
	bool inside = true;
	if (segment >= 0 && segment < route_point_count - 1 && step >= 0) {
		int i = stride * segment + step;
		*a = curve[i];
		*b = curve[i + 1];
	} else if (segment == -1 || segment == 0) {
		*a = route_point[0] - route_dir[0] + route_point[0];
		*b = route_point[0];
		inside = false;
	} else if (segment == -2 || segment >= route_point_count - 1) {
		if (looped) {
			int i = (route_point_count - 1) * stride + step;
			*a = curve[i];
			*b = curve[i + 1];
		} else {
			*a = route_point[route_point_count - 1];
			*b = route_dir[route_point_count - 1];
			inside = false;
		}
	}
	return inside;
}

bool game_track_e::get_add_line(int segment, vec3_t *a, vec3_t *b)
{
	bool inside = true;
	if (segment >= 0 && (unsigned int)segment < (unsigned int)add_offset_count - 1) {
		*a = add_offset[segment];
		*b = add_offset[segment + 1];
	} else if (segment == -1 || segment == 0) {
		*a = add_offset[0];
		*b = add_offset[0];
		inside = false;
	} else if (segment == -2 || (unsigned int)segment >= (unsigned int)add_offset_count - 1) {
		*a = add_offset[add_offset_count - 1];
		*b = add_offset[add_offset_count - 1];
		inside = false;
	}
	return inside;
}

bool game_track_e::vf_114(class_137378 *object, vec3_t *angles)
{
	bool ahead = false;
	if (route_point_count > 1) {
		int segment = object->field_b58;
		int step = object->field_b5c;
		if (segment < -2 || segment > route_point_count - 1)
			segment = -3;
		if (segment == -3 || segment == -1 || segment == -2 || step < 0 || step > step_count[segment] - 1)
			step = -3;
		int point;
		if (segment == -1)
			point = 0;
		else if (segment == -2)
			point = route_point_count - 1;
		else
			point = segment;
		if (point >= 0 && point <= route_point_count - 1) {
			vec3_t line[2];
			vec3_t camera, dir;
			get_line(segment, step, &line[0], &line[1]);
			*angles = line[1] - line[0];
			(*angles)[1] = 0.0f;
			vec3_normalize_fast(angles, *angles);
			cartes_2_ypr(angles, *angles);
			camera = camera_offset[point] - route_point[point];
			camera.normalize_fast();
			dir = route_dir[point] - route_point[point];
			dir.normalize_fast();
			cartes_2_ypr(&dir, dir);
			camera.rotate_yaw_rad(DEG2RAD(-dir[1]));
			if (camera[0] < 0.0f)
				ahead = true;
			return ahead;
		}
		error("invalid segment for entity '%s'!", object->name);
	}
	return false;
}

void game_track_e::vf_113(class_137378 *object, vec3_t *move)
{
	if (route_point_count > 1) {
		int step;
		int new_segment, new_step;
		int segment = find_segment(object, &step);
		adjust_offset(object, move, segment, step, &new_segment, &new_step);
		object->field_b58 = new_segment;
		object->field_b5c = new_step;
	}
}

void game_track_e::adjust_offset(class_137378 *object, vec3_t *offset, int segment, int step, int *new_segment, int *new_step)
{
	vec3_t line[2];
	vec3_t part[2];
	vec3_t pos, target, end, nearest;
	float distance = 0.0f;
	float length = 0.0f;
	int at = segment;
	int at_step = step;
	int s = 0;
	int t = 0;
	pos = object->mass.r_position;
	pos[1] = 0.0f;
	target = *offset;
	target[1] = 0.0f;
	end = pos + target;
	end[1] = 0.0f;
	get_line(segment, step, &line[0], &line[1]);
	get_line_point_squaredist(line[0], line[1], end, &nearest);
	int side = point_on_line_xz(line[0], line[1], nearest);
	if (side == 1) {
		distance = end.dist(line[0]);
		bool past_end = segment == -2;
		if (distance > 0.0f) {
			if (past_end) {
				s = route_point_count - 2;
				t = step_count[route_point_count - 2] - 1;
			} else {
				s = segment;
				t = step - 1;
			}
			while (s >= 0 && distance > 0.0f) {
				for (; t >= 0; t--) {
					get_line(s, t, &part[0], &part[1]);
					length = part[0].dist(part[1]);
					if (distance <= length) {
						vec3_lerp(&target, &part[1], &part[0], distance / length);
						target = target - pos;
						at = s;
						at_step = t;
						s = -1;
						t = -1;
					}
					distance -= length;
				}
				if (looped && s - 1 < 0)
					s = route_point_count;
				s--;
				t = step_count[s] - 1;
			}
			if (distance > 0.0f) {
				get_line(-1, -3, &line[0], &line[1]);
				target = line[0] - line[1];
				target.normalize_fast();
				target.mul(distance);
				if (segment == -1)
					target = line[0] + target - pos;
				else
					target = line[1] + target - pos;
				at = -1;
				at_step = -3;
			}
		}
	} else if (side == 3) {
		distance = end.dist(line[1]);
		if (distance > 0.0f) {
			if (segment == -1) {
				s = 0;
				t = 0;
			} else {
				s = segment;
				t = step + 1;
			}
			do {
				if ((s >= route_point_count - 1 || s == -2) && (!looped || s >= route_point_count))
					break;
				for (; s >= 0 && s < route_point_count && distance > 0.0f && t < step_count[s]; t++) {
					get_line(s, t, &part[0], &part[1]);
					length = part[0].dist(part[1]);
					if (distance <= length) {
						target.lerp(part[0], part[1], distance / length);
						target = target - pos;
						at = s;
						at_step = t;
						t = step_count[s];
						s = route_point_count;
					}
					distance -= length;
				}
				if (looped && s + 1 > route_point_count - 1)
					s = 0;
				else
					s++;
				t = 0;
			} while (distance > 0.0f);
			if (distance > 0.0f) {
				get_line(-2, -3, &line[0], &line[1]);
				target = line[1] - line[0];
				target.normalize_fast();
				target.mul(distance);
				if (segment == -2)
					target = line[1] + target - pos;
				else
					target = line[0] + target - pos;
				at = -2;
				at_step = -3;
			}
		}
	} else if (side == 2) {
		target = nearest - pos;
		at = segment;
		at_step = step;
	} else {
		error("ERROR: _adjust_offset (%s) : off section! this should not happen!", object->name);
		at = object->field_b58;
		at_step = object->field_b5c;
	}
	if (at >= 0 && at > route_point_count - 1) {
		error("ERROR: _adjust_offset (%s) : off track! this should not happen!", object->name);
		at = object->field_b58;
		at_step = object->field_b5c;
	}
	if (new_segment)
		*new_segment = at;
	if (new_step)
		*new_step = at_step;
	(*offset)[0] = target[0];
	(*offset)[2] = target[2];
}

void game_track_e::vf_116(class_137378 *object)
{
	vec3_t line[2];
	vec3_t *nearest = &line[0];
	if (route_point_count > 1) {
		vec3_t pos;
		int step;
		pos = object->mass.r_position;
		pos[1] = 0.0f;
		int segment = find_segment(object, &step);
		if (segment != -3) {
			vec4_t plane;
			int new_segment, new_step;
			get_line(segment, step, &line[0], &line[1]);
			get_line_point_squaredist(line[1], line[0], pos, &pos);
			if (line[1].dist_squared(pos) < line[0].dist_squared(pos))
				nearest = &line[1];
			pos = pos - *nearest;
			object->mass.r_position[0] = (*nearest)[0];
			object->mass.r_position[2] = (*nearest)[2];
			adjust_offset(object, &pos, segment, step, &new_segment, &new_step);
			pos = pos + *nearest;
			object->mass.r_position[0] = pos[0];
			object->mass.r_position[2] = pos[2];
			get_line(new_segment, new_step, &line[0], &line[1]);
			get_plane(line[0], line[1], &plane);
			turn_along(plane, object);
			object->field_b58 = new_segment;
			object->field_b5c = new_step;
			object->set_transforms_dirty();
		}
	}
}

void game_track_e::vf_123(vec3_t *position)
{
	class_137378 object;
	object.field_b58 = -3;
	object.field_b5c = -3;
	object.field_b20 = this;
	object.field_b1c = true;
	object.field_b38 = vec3_t(0.0f, 0.0f, 0.0f);
	object.field_b44 = vec3_t(0.0f, 0.0f, 0.0f);
	object.mass.r_position = *position;
	vf_116(&object);
	*position = object.mass.r_position;
}

void game_track_e::vf_120(class_137378 *object, const vec3_t &position)
{
	vec3_t line[2];
	line[0] = vec3_t(0.0f, 0.0f, 0.0f);
	line[1] = position;
	if (fabs(line[1][0]) > 0.0001 || fabs(line[1][2]) > 0.0001) {
		vec4_t plane;
		get_plane(line[0], line[1], &plane);
		turn_along(plane, object);
	}
}

// Turns the object so that it looks along the plane: its place and a point in front of it are both put on the plane.
void game_track_e::turn_along(const vec4_t &plane, class_137378 *object)
{
	vec3_t pos, dir;
	pos = object->get_world_pos();
	ypr_2_cartes(&dir, object->mass.c_rotation);

	// Not vec3_t::rotate_yaw: both results are computed before the first store.
	float s = t_sin_r(DEG2RAD(10.0f));
	float c = t_cos_r(DEG2RAD(10.0f));
	float x = dir[0], z = dir[2];
	float new_x = x * c - z * s;
	float new_z = z * c + x * s;
	dir[0] = new_x;
	dir[2] = new_z;

	dir += pos;
	get_plane_normal_point(dir, plane, &dir, 0);
	get_plane_normal_point(pos, plane, &pos, 0);
	pos = dir - pos;
	cartes_2_ypr(&pos, pos);
	object->mass.c_rotation[1] = pos[1];
}

bool game_track_e::vf_121(class_137378 *object)
{
	int segment = object->field_b58;
	if (segment > -1 && (unsigned int)segment < (unsigned int)no_offset_count)
		return !no_offset[segment];
	return true;
}

void game_track_e::vf_118(vec3_t *offset, const vec3_t &position)
{
	class_137378 object;
	int step;
	if (route_point_count <= 1)
		return;
	object.field_b20 = this;
	object.field_b1c = true;
	object.field_b58 = -3;
	object.field_b5c = -3;
	object.mass.r_position = position;
	int segment = find_segment(&object, &step);
	vf_116(&object);
	vf_124(offset, object.mass.r_position, segment, step);
}

void game_track_e::vf_117(vec3_t *offset, class_137378 *object)
{
	if (route_point_count > 1)
		vf_124(offset, object->mass.r_position, object->field_b58, object->field_b5c);
}

// Distance of two points. Not vec3_t::dist(): the bytes need the squares as floats of their own. Name ours, no copy of its own.
static inline float get_dist(const vec3_t &a, const vec3_t &b)
{
	float x = (a[0] - b[0]) * (a[0] - b[0]);
	float y = (a[1] - b[1]) * (a[1] - b[1]);
	float z = (a[2] - b[2]) * (a[2] - b[2]);
	float dist = (float)sqrt(x + y + z);
	return dist;
}

void game_track_e::vf_124(vec3_t *offset, const vec3_t &position, int segment, int step)
{
	if (route_point_count > 1) {
		if (segment == -1) {
			*offset = camera_offset[0] - route_point[0];
		} else if (segment == -2) {
			*offset = camera_offset[route_point_count - 1] - route_point[route_point_count - 1];
		} else if (segment >= 0 && (segment < route_point_count - 1 || (looped && segment == route_point_count - 1)) && step >= 0 && step < step_count[segment]) {
			vec3_t line[2];
			
			vec3_t dir[2], point[2], tangent;
			int end;
			int next;
			get_line(segment, step, &line[0], &line[1]);
			vec3_t pos;
			pos = position;
			pos[1] = 0.0f;
			int start;
			float length;
			if (segment == route_point_count - 1) {
				start = stride * segment;
				end = start + step_count[segment];
				length = curve[end][3] - curve[start][3];
			} else {
				start = stride * segment;
				end = stride * (segment + 1);
				length = curve[end][3] - curve[start][3];
			}
			float distance = pos.dist(line[0]) + (curve[start + step][3] - curve[start][3]);
			if (length > 0.001f) {
				if (looped && segment == route_point_count - 1)
					next = 0;
				else
					next = segment + 1;
				float scale = get_dist(camera_offset[next], camera_offset[segment]);
				scale /= get_dist(route_point[next], route_point[segment]);
				dir[0] = route_dir[segment] - route_point[segment];
				dir[1] = route_dir[next] - route_point[next];
				smooth_curve(camera_offset[segment], dir[0] * scale, camera_offset[next], dir[1] * scale, distance / length, &point[0], &tangent);
				smooth_curve(route_point[segment], dir[0], route_point[next], dir[1], distance / length, &point[1], &tangent);
				*offset = point[0] - point[1];
			} else {
				*offset = camera_offset[segment];
			}
		}
	}
}

void game_track_e::vf_125(vec3_t *out, const vec3_t &position, int segment, int step)
{
	*out = vec3_t(0.0f, 0.0f, 0.0f);
	if ((unsigned int)add_offset_count >= (unsigned int)route_point_count) {
		if (segment == -1) {
			*out = add_offset[0];
		} else if (segment == -2) {
			*out = add_offset[add_offset_count - 1];
		} else if (segment >= 0 && (segment < route_point_count - 1 || (looped && segment == route_point_count - 1)) && step >= 0 && step < step_count[segment]) {
			vec3_t offset[2], line[2];
			vec3_t pos;
			int next;
			int last = route_point_count - 1;
			get_add_line(segment, &offset[0], &offset[1]);
			get_line(segment, step, &line[0], &line[1]);
			pos = position;
			pos[1] = 0.0f;
			if (looped && segment == last)
				next = 0;
			else
				next = segment + 1;
			int start = stride * segment;
			int end = stride * next;
			float length = curve[end][3] - curve[start][3];
			if (length > 0.001f) {
				int current = start + step;
				float done = curve[current][3] - curve[start][3];
				float distance = pos.dist(line[0]) + done;
				float t = distance / length;
				out->lerp(offset[0], offset[1], t);
			} else {
				*out = add_offset[segment];
			}
		}
	}
}

void game_track_e::vf_119(class_137378 *object, camera_shot_t *shot)
{
	object->get_world_pos();
	if (shot && (object->type & 2) && (object->type_user & 0x10)) {
		int segment = object->field_b58;
		int step = object->field_b5c;
		vec3_t origin, offset, add, camera, look;
		origin = object->get_world_pos();
		offset = object->field_b2c;
		offset.rotate_yaw(object->mass.c_rotation[1]);
		adjust_offset(object, &offset, object->field_b58, object->field_b5c, &segment, &step);
		vf_125(&add, object->get_world_pos() + offset, segment, step);
		if (add.length_squared() > min_length) {
			offset += add;
			adjust_offset(object, &offset, segment, step, &segment, &step);
		}
		vec3_t pos;
		pos = origin + offset;
		vf_124(&camera, origin, object->field_b58, object->field_b5c);
		vec3_t start;
		start = origin + camera;
		vf_124(&camera, pos, segment, step);
		look = camera + pos;
		camera.mulm(look - pos, object->field_b50);
		look = pos + camera;
		tmatcher_t match;
		match.reset_rules(false);
		match.accept_superset(0x100, 0, true);
		match.deny_superset(0x100, 0x8000, false);
		match.deny_superset(0x100, 0x10000, false);
		match.deny_superset(0x100, 0x20000, false);
		match.deny_superset(0x100, 0x400, false);
		if (!shot->field_28 && start.dist_squared(look) > 0.1f) {
			colldesc_t *hit = phys_bound_test(server, start, look, vec3_t(16.0f, 16.0f, 16.0f), &match, &match);
			if (hit) {
				if (v_atoi(cvar_get("g_debug")->value) > 0) {
					static int count = 0;
					message("CAMERA COLLIDING with '%s'! [%d]", hit->entity ? hit->entity->name : "UNKNOWN", count++);
				}
				pos -= look - hit->local_pos;
				look = hit->local_pos;
			}
		}
		shot->rotation = pos;
		shot->position = look;
	}
}

void game_track_e::draw(const vec3_t &camera)
{
	class_1379c8::draw(camera);
	if (!game_module->sub_e6eb0())
		return;
	actor_player_e *player = game_module->sub_e7060(server);
	if (route_point_count == 0)
		return;
	rend_set_projection_type((projection_mode_t)1);
	if (player->field_b20 != this)
		return;

	vec3_t points[129];
	vec3_t offset;
	unsigned int i;
	vec3_t line[2], side[2], dir;
	for (i = 0; i < route_point_count; i++) {
		int next;
		if (i == route_point_count - 1) {
			if (!looped)
				continue;
			next = 0;
		} else {
			if (i == route_point_count)
				continue;
			next = i + 1;
		}
		side[0] = route_dir[i] - route_point[i];
		side[1] = route_dir[next] - route_point[next];
		int steps = get_steps(i);
		int j;
		for (j = 0; j <= steps; j++) {
			float t = (float)j / (float)steps;
			smooth_curve(route_point[i], side[0], route_point[next], side[1], t, &points[j], &dir);
			points[j][1] = player->mass.r_position[1];
		}
		rend_line_strip(0xafaf00, points, steps + 1);
		for (j = 0; (float)j <= max_steps; j++) {
			float u = (float)j / max_steps;
			smooth_curve(route_point[i], side[0], route_point[next], side[1], u, &points[j], &dir);
			vf_124(&offset, points[j], i, (int)((float)(j / (int)max_steps) * (float)steps));
			points[j] += offset * 0.5f;
			points[j][1] += player->mass.r_position[1];
		}
		rend_line_strip(0xafaf, points, (int)max_steps + 1);
	}
	if (!looped) {
		get_line(-1, 0, &line[0], &line[1]);
		line[0] = line[0] - line[1];	// not -=: the difference is built in a temporary object
		line[0].normalize();
		line[0] = line[1] + line[0] * 500.0f;
		vf_124(&offset, line[0], -1, 0);
		line[0] += offset * 0.5f;
		line[0][1] = line[0][1] + player->mass.r_position[1];
		vf_124(&offset, line[1], -1, 0);
		line[1] += offset * 0.5f;
		line[1][1] = line[1][1] + player->mass.r_position[1];
		rend_line_plain(0xafaf, line[0], line[1]);
		get_line(-2, 0, &line[0], &line[1]);
		line[1] = line[1] - line[0];
		line[1].normalize();
		line[1] = line[0] + line[1] * 500.0f;
		vf_124(&offset, line[0], -2, 0);
		line[0] += offset * 0.5f;
		line[0][1] += player->mass.r_position[1];
		vf_124(&offset, line[1], -2, 0);
		line[1] += offset * 0.5f;
		line[1][1] += player->mass.r_position[1];
		rend_line_plain(0xafaf, line[0], line[1]);
	}
	for (i = 0; i < route_point_count; i++) {
		unsigned int color = 0xffff00;
		if (i == 0 || i == route_point_count - 1)
			color = 0xffffffff;
		points[0] = route_point[i];
		points[0][1] = player->mass.r_position[1] + 5.0f;
		points[1] = route_point[i];
		points[1][1] = player->mass.r_position[1] - 5.0f;
		rend_line_plain(color, points[0], points[1]);
		points[0] = route_point[i];
		points[1] = route_dir[i];
		points[0][1] = player->mass.r_position[1];
		points[1][1] = player->mass.r_position[1];
		rend_line_plain(0xffff00, points[0], points[1]);
	}
}

void game_track_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (!stricmp(def->name, "camera_offset")) {
		if (route_point_count == 1) {
			route_point[index] = mass.r_position;
			route_point[index][0] += 32.0f;
			route_dir[index] = route_point[index];
			route_dir[index][0] += 32.0f;
			route_dir[index][2] += 32.0f;
			camera_offset[index] = route_point[index];
			camera_offset[index][2] -= 100.0f;
		} else if (index > 0 && (unsigned int)index < route_point_count - 1) {
			route_point[index].lerp(route_point[index - 1], route_point[index + 1], 0.5f);
			route_dir[index].lerp(route_dir[index - 1], route_dir[index + 1], 0.5f);
			camera_offset[index].lerp(camera_offset[index - 1], camera_offset[index + 1], 0.5f);
		} else if ((unsigned int)route_point_count > 0 && index == 0) {
			route_point[index].lerp(route_dir[index + 1], route_point[index + 1], 1.6f);
			route_dir[index] = route_dir[index + 1] - route_point[index + 1];
			route_dir[index] = route_point[index] + route_dir[index];
			camera_offset[index] = camera_offset[index + 1] - route_point[index + 1];
			vec3_t offset;
			offset = route_point[index] + camera_offset[index];
			camera_offset[index] = offset;
		} else {
			route_point[index].lerp(route_point[index - 1], route_dir[index - 1], 1.5f);
			route_dir[index] = route_dir[index - 1] - route_point[index - 1];
			route_dir[index] = route_point[index] + route_dir[index];
			camera_offset[index] = camera_offset[index - 1] - route_point[index - 1];
			camera_offset[index] = route_point[index] + camera_offset[index];
		}
	}
}

bool game_track_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	float scale = 1.0f;
	if (sync_cameras && ready && !stricmp(name, "camera_offset")) {
		vec3_t pos;
		vec3_t delta;
		char bracket;
		sscanf(old_value, "%c %f %f %f %c", &bracket, &pos[0], &pos[1], &pos[2], &bracket);
		delta = camera_offset[index] - pos;
		if ((pos - route_point[index]).length() > 0.001)
			scale = (camera_offset[index] - route_point[index]).length() / (pos - route_point[index]).length();
		for (unsigned int i = 0; i < camera_offset_count; i++) {
			if (i != index) {
				if (sync_cameras == 1) {
					camera_offset[i] += delta;
				} else if (sync_cameras == 2) {
					float length = (camera_offset[i] - route_point[i]).length();
					camera_offset[i] = camera_offset[i] - route_point[i];
					vec3_normalize(&camera_offset[i]);
					camera_offset[i] = route_point[i] + camera_offset[i] * length * scale;
				}
			}
		}
	}
	return false;
}

int game_track_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	int total = 0;
	int camera_total = 0;
	if (route_point_count == 0)
		return 0;

	int size = ((int)max_steps + 1) * route_point_count;
	vec3_t *camera_points = (vec3_t *)_alloca(size * sizeof(vec3_t));
	bool *sharp = (bool *)_alloca(size);
	float *angles = (float *)_alloca(size * sizeof(float));
	memset(sharp, 0, size);

	unsigned int i;
	vec3_t side[4], tangent;
	for (i = 0; i < route_point_count; i++) {
		int next;
		if (i == route_point_count - 1) {
			if (!looped)
				continue;
			next = 0;
		} else {
			if (i == route_point_count)
				continue;
			next = i + 1;
		}
		vec3_t camera[2], point[2], side_dir[2];
		camera[0] = camera_offset[i];
		camera[1] = camera_offset[next];
		camera[0][1] = camera[0][1] - (route_point[i][1] - route_point[0][1]);
		camera[1][1] -= route_point[next][1] - route_point[0][1];
		point[0] = route_point[i];
		point[1] = route_point[next];
		point[0][1] = point[1][1] = route_point[0][1];
		get_side_dir(&side_dir[0], i, next);
		get_side_dir(&side_dir[1], next, i + 2);
		side[0] = side_dir[0] - point[0];
		side[1] = camera[0] - point[0];
		side[1][1] = side[0][1];
		side[0].normalize();
		side[1].normalize();
		angles[i] = ((float)acos(V3_DOT(side[1], side[0]))) * (180.0f / 3.14159265f);
		if ((int)i > 1) {
			float middle = (angles[i] + angles[i - 2]) * 0.5f;
			float length[2];
			length[0] = route_point[i - 2].dist(route_point[i - 1]);
			length[1] = route_point[i].dist(route_point[i - 1]);
			float bend = (float)fabs(middle - angles[i - 1]) / (float)fabs((angles[i - 2] - angles[i]) * (V_MAX(length[0], length[1]) * 0.01f));
			bend = V_MAX(0.0f, V_MIN(1.0f, bend));
			if (bend > 0.6)
				sharp[i - 1] = true;
		}
		vec3_t dir[4];
		dir[0] = side_dir[0] - point[0];
		dir[1] = side_dir[1] - point[1];
		int steps = get_steps(i);
		int j;
		for (j = 0; j <= steps; j++) {
			float t = (float)j / (float)steps;
			smooth_curve(point[0], dir[0], point[1], dir[1], t, &points[total], &tangent);
			total++;
		}
		float scale = camera[0].dist(camera[1]) / point[0].dist(point[1]);
		dir[2] = dir[0] * scale;
		dir[3] = dir[1] * scale;
		for (j = 0; (float)j <= max_steps; j++) {
			float u = (float)j / max_steps;
			smooth_curve(camera[0], dir[2], camera[1], dir[3], u, &camera_points[camera_total], &tangent);
			camera_total++;
		}
	}

	commands[0].type = DTE_LINE_STRIP;
	commands[0].offset = 0;
	commands[0].count = total;
	commands[0].color = 0xffafaf00;
	int count = 1;
	int offset = total;
	total = 0;
	if (state == DSE_SELECTED || state == DSE_GHOST) {
		memcpy(points + offset, camera_points, camera_total * sizeof(vec3_t));
		commands[1].type = DTE_LINE_STRIP;
		commands[1].offset = offset;
		commands[1].count = camera_total;
		commands[1].color = 0xff00afaf;
		offset += camera_total;
		for (i = 0; i < route_point_count; i++) {
			points[offset + total] = camera_offset[i];
			total++;
		}
		V_ASSERT(total == (int)route_point_count);  // condition ours
		commands[2].type = DTE_BOX;
		commands[2].offset = offset;
		commands[2].count = total;
		commands[2].color = 0xffafaf00;
		count = 3;
		offset += total;
		for (i = 0; i < route_point_count; i++) {
			if (sharp[i]) {
				side[0] = camera_offset[i] - route_point[i];
				side[0].normalize();
				side[0].rotate_yaw(90.0f);
				side[0] *= 4.0f;
				points[offset] = camera_offset[i] + side[0];
				points[offset + 1] = route_point[i] + side[0];
				commands[count].type = DTE_LINE;
				commands[count].offset = offset;
				commands[count].count = 1;
				commands[count].color = 0xff0000ff;
				count++;
				offset += 2;
			}
		}
	}
	return count;
}

unsigned int game_track_e::edit_camera_ctrl()
{
	return route_point_count;
}

bool game_track_e::edit_get_camera(vec3_t *position, vec3_t *rotation, float *fov, float part)
{
	*fov = 50.0f;
	class_137378 object;
	camera_shot_t shot;
	vec3_t line[2];
	build_curve();
	int segment = (int)(part * (float)((unsigned int)route_point_count - 1));
	float start = (float)segment / (float)((unsigned int)route_point_count - 1);
	float t = (part - start) / (1.0f / (float)((unsigned int)route_point_count - 1));
	int step = (int)(step_count[segment] * t);
	get_line(segment, step, &line[0], &line[1]);
	vec3_lerp(&object.mass.r_position, &line[0], &line[1], t);
	object.set_transforms_dirty();
	object.field_b58 = segment;
	object.field_b5c = step;
	shot.field_28 = true;
	vf_119(&object, &shot);
	*position = shot.position;
	*rotation = shot.rotation - shot.position;
	vec3_normalize(rotation);
	cartes_2_ypr(rotation, *rotation);
	return true;
}

bool game_track_e::vf_122(class_137378 *object, float *a2, float *a3, bool *a4)
{
	if (a2)
		*a2 = 0.0f;
	if (a3)
		*a3 = 0.0f;
	if (a4)
		*a4 = false;
	return true;
}

int game_track_e::vf_112()
{
	return 1;
}

void game_track_e::handler()
{
	world_e::handler();
}
