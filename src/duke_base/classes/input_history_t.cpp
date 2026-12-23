// Camera offset that follows the keys of the player. Class name and all member names ours.
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/player_states.h"
#include "game/gen/class_138490.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/game_process.h"
#include "plugins/p3_inl.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { OFF_WINDOW, OFF_HSPEED, OFF_HTOL, OFF_HFACTOR, OFF_HIDLE, OFF_ULINE, OFF_DLINE, OFF_VARS };

struct offset_var_t {	// name ours
	cvar_t *var;	// 0x0
	float value;	// 0x4
	const char *name;	// 0x8
};

static offset_var_t offset_vars[OFF_VARS] = {
	{ 0, -1.0f, "g_off_window" },
	{ 0, -1.0f, "g_off_hspeed" },
	{ 0, -1.0f, "g_off_htol" },
	{ 0, -1.0f, "g_off_hfactor" },
	{ 0, -1.0f, "g_off_hidle" },
	{ 0, -1.0f, "g_off_uline" },
	{ 0, -1.0f, "g_off_dline" }
};

// Seconds between two entries of side[] and up[]; the original loads it from memory (0x136e30).
static const float key_interval = 0.1f;
static int last_second = 0;	// 0x181f10

input_history_t::input_history_t()
{
	side = 0;
	up = 0;
	sub_8a650();
	sub_8a510(true, true);
}

input_history_t::~input_history_t()
{
	mem_sys_free(side);
	mem_sys_free(up);
}

void input_history_t::sub_8a510(bool resize, bool all)
{
	if (resize && offset_vars[OFF_WINDOW].value > 0.0f) {
		mem_sys_free(side);
		mem_sys_free(up);
		count = (int)(offset_vars[OFF_WINDOW].value / key_interval) + 1;
		side = (float *)mem_sys_alloc(count * sizeof(float));
		up = (float *)mem_sys_alloc(count * sizeof(float));
	}
	memset(side, 0, count * sizeof(float));
	memset(up, 0, count * sizeof(float));
	side_index = 0;
	next_time = 0.0;
	speed = 0.0f;
	side_average = 0.0f;
	up_average = 0.0f;
	old_side_average = 0.0f;
	old_up_average = 0.0f;
	left_time = 0.0;
	right_time = 0.0;
	up_time = 0.0;
	down_time = 0.0;
	move = 0.0f;
	old_move = 0.0f;
	offset.set(0.0f, 0.0f, 0.0f);
	if (all) {
		wanted.set(0.0f, 0.0f, 0.0f);
		old_wanted.set(0.0f, 0.0f, 0.0f);
		view.set(0.0f, 0.0f, 0.0f);
	}
	memset(history, 0, sizeof(history));
	last_time = 0.0f;
	index = 0;
	peak = 0.0f;
	frames = 0;
}

void input_history_t::sub_8a650()
{
	bool resize = false;
	int i;
	for (i = 0; i < OFF_VARS; i++) {
		if (!offset_vars[i].var)
			offset_vars[i].var = cvar_get(offset_vars[i].name);
	}
	for (i = 0; i < OFF_VARS; i++) {
		if (offset_vars[i].var && (offset_vars[i].var->changed || offset_vars[i].value <= -1.0f)) {
			offset_vars[i].value = (float)atof(offset_vars[i].var->value);
			if (i == OFF_WINDOW)
				resize = true;
			offset_vars[i].var->changed = false;
		}
	}
	if (resize)
		sub_8a510(true, true);
}

void input_history_t::sub_8a700(actor_player_e *p)
{
	double now = (float)p->server->loc_time;
	double dt = p->server->loc_tdelta;
	unsigned int input = p->field_e00;
	vec3_t dir(0.0f, 0.0f, 0.0f);
	float max_speed = offset_vars[OFF_HSPEED].value;
	float dead_zone = offset_vars[OFF_HTOL].value;
	float direction = 0.0f;
	float target = 0.0f;
	sub_8a650();
	sub_8ac10(p, &dir);
	if (!frames)
		sub_8a510(false, false);
	if (input & PI_LEFT)
		left_time = now;
	if (input & PI_RIGHT)
		right_time = now;
	if (input & PI_UP)
		up_time = now;
	if (input & PI_DOWN)
		down_time = now;
	wanted.set(0.0f, 0.0f, 0.0f);
	if (!(input & PI_LOOK)) {
		if (now > next_time) {
			old_side_average = side_average;
			old_up_average = up_average;
			up_average = 0.0f;
			side_average = 0.0f;
			for (int i = 0; i < count; i++) {
				side_average += side[i];
				up_average += up[i];
			}
			float scale = 1.0f / count;
			side_average *= scale;
			up_average *= scale;
			up[side_index] = 0.0f;
			side[side_index] = 0.0f;
			if ((input & PI_LEFT) && !(input & PI_RIGHT))
				side[side_index] = -1.0f;
			else if (!(input & PI_LEFT) && (input & PI_RIGHT))
				side[side_index] = 1.0f;
			if ((input & PI_UP) && !(input & PI_DOWN))
				up[side_index] = 1.0f;
			else if (!(input & PI_UP) && (input & PI_DOWN))
				up[side_index] = -1.0f;
			side_index++;
			if (side_index > count - 1)
				side_index = 0;
			next_time = key_interval + now;
		}
		if (left_time > right_time && now - left_time > offset_vars[OFF_HIDLE].value)
			direction = -1.0f;
		else if (right_time > left_time && now - right_time > offset_vars[OFF_HIDLE].value)
			direction = 1.0f;
		else if (side_average > dead_zone)
			direction = (side_average - dead_zone) * (1.0 / dead_zone);
		else if (side_average < -dead_zone)
			direction = (side_average + dead_zone) * (1.0 / dead_zone);
		speed += direction * max_speed;
		if (speed < -max_speed)
			speed = -max_speed;
		if (speed > max_speed)
			speed = max_speed;
		if (p->field_b7c)
			offset[0] += speed * dt;
		if (offset[0] < -50.0f)
			offset[0] = -50.0f;
		if (offset[0] > 50.0f)
			offset[0] = 50.0f;
		if (p->field_b20 && !p->field_b20->vf_121(p)) {
			if (offset[0] > 0.0f)
				target = offset[0] - max_speed * 2.0f * dt;
			else if (offset[0] < 0.0f)
				target = offset[0] + max_speed * 2.0f * dt;
			if (fabs(target - offset[0]) > fabs(target))
				offset[0] = 0.0f;
			else
				offset[0] = target;
		}
	} else if (p->field_b7c) {
		if (p->field_e00 & PI_DOWN)
			wanted[1] = -320.0f;
		if (p->field_e00 & PI_UP)
			wanted[1] = 320.0f;
		if (p->field_e00 & PI_LEFT)
			wanted[0] = -200.0f;
		if (p->field_e00 & PI_RIGHT)
			wanted[0] = 200.0f;
	}
	wanted[1] += sub_8af30();
	game_module->sub_e8ab0(&view, view, wanted, old_wanted, 4.0f, 0.1f, 1.0f, (float)p->server->loc_tdelta);
	old_wanted = wanted;
	frames++;
}

void input_history_t::sub_8ab90(actor_player_e *p, double dt, vec3_t *offset_out, camera_shot_t *shot)
{
	if (offset_out) {
		*offset_out = offset + view;
		sub_8ac10(p, offset_out);
		if (p->field_b7c == 4) {
			offset_out->set(0.0f, 0.0f, 0.0f);
			p->field_b54 = 0;
		}
	}
}

void input_history_t::sub_8ac10(actor_player_e *p, vec3_t *offset)
{
	int back = 0;
	int turned = 0;
	double now = (float)p->server->loc_time;
	vec3_t dir = p->field_e40;
	dir.rotate_yaw_rad(DEG2RAD(-p->mass.c_rotation[1]));
	if (p->field_b20) {
		vec3_t rotation;
		back = p->field_b20->vf_114(p, &rotation);
		turned = p->field_b20->vf_115(p);
	}
	if (back) {
		offset->rotate_yaw_rad(DEG2RAD(90.0f));
		dir.rotate_yaw_rad(DEG2RAD(-90.0f));
	} else {
		offset->rotate_yaw_rad(DEG2RAD(-90.0f));
		dir.rotate_yaw_rad(DEG2RAD(90.0f));
	}
	if (turned) {
		offset->rotate_yaw_rad(DEG2RAD(180.0f));
		dir.rotate_yaw_rad(DEG2RAD(180.0f));
	}
	if (last_second != now) {
		old_move = move;
		move = dir[0];
	}
	last_second = (int)now;
}

void input_history_t::add(entity_t *owner, float value)
{
	const float time = 0.1f;
	static float interval = time / 32.0f;	// initialised at run time in the original

	if (fabs(value) > fabs(peak))
		peak = value;
	double now = owner->server->loc_time;
	if (now - last_time > interval) {
		history[index] = peak;
		index++;
		if (index > 31)
			index = 0;
		last_time = (float)owner->server->loc_time;
		peak = 0.0f;
	}
}

float input_history_t::sub_8af30()
{
	float sum = 0.0f;
	for (int i = 0; i < 32; i++)
		sum += history[i];
	return sum / 32.0f;
}
