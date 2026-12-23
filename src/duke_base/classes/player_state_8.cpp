// State 8 of the player: hangs on an edge. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_8_t::enter(actor_player_e *p, int previous)
{
	p->sub_77800(true);
	p->gravity_disabled = true;
	p->sub_77e60(12, 1);
	time = p->server->loc_time;
	if (p->field_bd4 && (p->field_bd4->type & 0x1000000))
		p->sub_776d0(p->field_bd4);
	if (sub_803a0(p))
		p->sub_77e60(11, 0);
	p->field_ea8 = p->server->loc_time;
}

void player_state_8_t::leave(actor_player_e *p, int next)
{
	if (next != 9)
		p->sub_776d0(0);
	p->field_e6c = p->mass.r_position;
	p->field_e10 = p->server->loc_time;
}

void player_state_8_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int edge = -1;
	if (p->field_bd4)
		edge = p->field_bd4->uid;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &edge, sizeof(edge));
}

void player_state_8_t::restore(actor_player_e *p, void *file)
{
	int version;
	int edge;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &edge, sizeof(edge));
	spawn_search("s=%d?u=%d?t=%d", p->sid, edge, 1);
	p->field_bd4 = (object_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_8_t::think(actor_player_e *p)
{
	vf_16(p);
	vf_17(p);
	p->set_height_scale(1.0f);
	double now = p->server->loc_time;
	p->field_ea8 = now;
	if (p->field_bd4 && !p->field_bd4->mass.physics)
		p->sub_775d0(3);
}

void player_state_8_t::physics(actor_player_e *p)
{
}

// Whether the player fell far to the side before the edge and hangs high above the ground.

void player_state_8_t::vf_16(actor_player_e *p)
{
	vec3_t dir, view;
	dir[2] = dir[1] = dir[0] = 0.0f;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	p->sub_77610(15);
	p->sub_77620(1);
	p->sub_77800(true);
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
	if (!(input & PI_LOOK) && (input & PI_DOWN) && !(input & PI_UP))
		p->sub_775d0(3);
	if (!(old_input & PI_JUMP) && (input & PI_JUMP) && (float)p->server->loc_time - time > (double)0.1f)
		sub_88210(p);
	if (!(input & PI_LOOK) && (input & PI_UP)) {
		vec3_t line[3];	// the third one is never used, the stack frame has room for it
		line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, p->mass.dimensions[2] + 0.1f);
		line[1] = line[0] + vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, 0.0f);
		p->mass.axial.matrix.mult_point(&line[0]);
		p->mass.axial.matrix.mult_point(&line[1]);
		if (!phys_ray_test(p->server, line[0], line[1], &p->mass.stop_matcher, &p->mass.stop_matcher))
			p->sub_775d0(9);
	}
	dir = sub_87fd0(p, false, &view);
	if (dir.length_squared() > 0.001f) {
		dir.normalize();
		ypr_2_cartes(&view, p->mass.c_rotation);
		dir = dir + view;
		if (dir.length_squared() < 0.1f) {
			p->sub_775d0(3);
			p->field_d8d = true;
		}
	}
}

bool player_state_8_t::sub_803a0(actor_player_e *p)
{
	vec3_t line[2];
	line[0] = p->field_e6c;
	line[1] = p->get_world_pos();
	line[1][1] = 0.0f;
	line[0][1] = 0.0f;
	if (line[0].dist(line[1]) >= 300.0f) {
		line[0] = p->get_world_pos();
		line[1] = line[0] - vec3_t(0.0f, 400.0f, 0.0f);
		if (!phys_bound_test(p->server, line[0], line[1], p->mass.dimensions, &p->mass.stop_matcher, &p->mass.stop_matcher))
			return true;
	}
	return false;
}
