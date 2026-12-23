// State 10 of the player: on monkey bars. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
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
