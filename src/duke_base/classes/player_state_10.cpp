// State 10 of the player: on monkey bars. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/p3_rotatem.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/monkey_bar_e.h"
#include <math.h>

void player_state_10_t::enter(actor_player_e *p, int previous)
{
	p->gravity_disabled = true;
	p->sub_77800(true);
	p->sub_77e60(13, 1);
	moving = false;
	phase = 0.0f;
	start = p->get_world_pos();
	time = p->server->loc_time;
	delta.set(0.0f, 0.0f, 0.0f);
	move_time = 0.0f;
	fire_time = 0.0f;
	if (p->field_bd0) {
		bar_pos = p->field_bd0->get_world_pos();
		p->field_bd0->field_a48 = p->server->loc_time;
	}
}

void player_state_10_t::leave(actor_player_e *p, int next)
{
	for (int i = 0; i < 12; i++) {
		if (p->field_c94[i])
			skmod_remove_anim(p->model_inst, p->field_c94[i]);
		p->field_c94[i] = 0;
	}
}

void player_state_10_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int bar;
	if (p->field_bd0)
		bar = p->field_bd0->uid;
	else
		bar = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &bar, sizeof(bar));
}

void player_state_10_t::restore(actor_player_e *p, void *file)
{
	int version;
	int bar;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &bar, sizeof(bar));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, bar, 0x200000, 1);
	p->field_bd0 = (monkey_bar_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_10_t::think(actor_player_e *p)
{
	p->set_height_scale(1.0f);
	vf_16(p);
	if (p->field_bd0)
		p->field_bd0->field_a48 = p->server->loc_time;
}

void player_state_10_t::physics(actor_player_e *p)
{
	vec3_t moved;
	vec3_t pos = p->get_world_pos();
	float height = p->mass.dimensions[1] * 1.35f;
	float old_y = pos[1];
	pos += delta;
	if (p->field_bd0) {
		vec3_t line[2], dirs[2], dir;
		p->field_bd0->vf_94(&line[0], &line[1]);
		p->field_bd0->vf_95(&dirs[0], &dirs[1]);
		pos[1] += height;
		get_line_point_squaredist(line[0], line[1], pos, &pos);
		if (point_on_line_xz(line[0], line[1], pos) == 2) {
			vec3_t part;
			smooth_curve(line[0], dirs[0], line[1], dirs[1], (pos - line[0]).length() / (line[0] - line[1]).length(), &pos, &dir);
			delta[1] += pos[1] - height - old_y;
		} else {
			p->sub_775d0(3);
			delta.reset();
		}
		if (p->field_bd0) {
			moved = p->field_bd0->get_world_pos() - bar_pos;
			delta += moved;
			start += moved;
			start[1] = 0.0f;
			bar_pos = p->field_bd0->get_world_pos();
		}
	}
	p->set_delta(delta);
	delta.set(0.0f, 0.0f, 0.0f);
}

void player_state_10_t::vf_16(actor_player_e *p)
{
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	float swing_length[9] = { 0.0f, 2.57f, 2.57f, 0.0f, 33.68f, 36.91f, 36.91f, 33.68f, 78.15f };
	float swing_time[9] = { 0.0f, 0.067f, 0.133f, 0.2f, 0.8f, 0.867f, 0.934f, 1.0f, 1.583333f };
	bool swing = false;
	bool raised = false;
	p->sub_77610(12);
	p->sub_77620(1);
	if ((float)p->server->loc_time - time > 0.5 && !(input & PI_LOOK) && !(input & PI_DOWN) && (input & PI_UP))
		p->sub_77610(14);
	if (p->field_c10 == 14) {
		if (sub_89160(p->model_inst, p->field_c94) == 0.0f)
			p->set_height_scale(-0.5f);
		if ((input & PI_LOOK) || !(input & PI_UP))
			p->set_height_scale(1.0f);
	}
	if (p->get_height_scale() < 1.0f) {
		p->sub_77610(14);
		raised = true;
	}
	p->field_e34.reset();
	vec3_t view;
	vec3_t dir;
	vec3_t step;
	dir = sub_87fd0(p, false, &view);
	if ((input & (PI_LEFT | PI_RIGHT)) && !raised && p->field_b20 && !(p->field_df0->status & 4)) {
		if ((float)p->server->loc_time - fire_time > 0.5f) {
			move_time = p->server->loc_time;
			swing = true;
			if ((input & (PI_LEFT | PI_RIGHT)) != (old_input & (PI_LEFT | PI_RIGHT)))
				moving = false;
			if (!moving) {
				phase = 0.0f;
				start = p->get_world_pos();
				start[1] = 0.0f;
			}
			p->sub_77610(13);
			if (phase > swing_time[8]) {
				phase -= swing_time[8];
				step = vec3_t(0.0f, 0.0f, sub_85160(swing_time[8], swing_length, swing_time, 8));
				step.rotate_yaw(p->mass.c_rotation[1]);
				V3_INC(start, step);
			}
			step = vec3_t(0.0f, 0.0f, sub_85160(phase, swing_length, swing_time, sub_85190(phase, swing_length, swing_time, 9)));
			step.rotatem_yaw(step, p->mass.c_rotation[1]);
			step += start;
			vec3_t pos(p->get_world_pos()[0], 0.0f, p->get_world_pos()[2]);
			delta = step - pos;
			phase += (float)p->server->loc_tdelta * 1.3f;
		}
	}
	moving = swing;
	if (dir.length_squared() > 0.001) {
		p->mass.c_rotation = dir;
		p->mass.c_rotation.normalize();
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	}
	if (!(input & PI_LOOK) && (input & PI_DOWN) && !(input & PI_UP))
		p->sub_775d0(3);
	if (input & PI_JUMP) {
		p->sub_775d0(3);
		sub_88210(p);
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->field_df4 && p->field_c10 == 12 && (float)p->server->loc_time - move_time > 0.5f) {
			p->field_df0->command |= WPF_FIRE;
			fire_time = p->server->loc_time;
		}
	}
}

float player_state_10_t::sub_85160(float t, const float *y, const float *x, int i)
{
	return (t - x[i]) / (x[i + 1] - x[i]) * (y[i + 1] - y[i]) + y[i];
}

int player_state_10_t::sub_85190(float t, const float *y, const float *x, int count)
{
	int k = -1;
	for (int i = 0; i < count - 1 && k == -1; i++) {
		if (t >= x[i] && t <= x[i + 1])
			k = i;
	}
	return k;
}
