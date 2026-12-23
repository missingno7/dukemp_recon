// State 17 of the player: no gravity, moves with the view. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_process.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_module_t.h"

void player_state_17_t::enter(actor_player_e *p, int previous)
{
	p->field_e40.set(0.0f, 0.0f, 0.0f);
	p->field_e34.set(0.0f, 0.0f, 0.0f);
}

void player_state_17_t::leave(actor_player_e *p, int next)
{
	spawn_search("s=%d?t=%d?Y=%d", p->sid, 2, 0x200);
	game_base_proc_t *game = game_module->game;
	game->sub_e55d0((object_e *)spawn_search_get());
	spawn_search_stop();
	p->field_b1c = true;
}

void player_state_17_t::think(actor_player_e *p)
{
	vf_16(p);
	p->set_height_scale(1.0f);
	vf_17(p);
	p->field_b1c = false;
	game_module->game->sub_e55d0(p);
}

void player_state_17_t::physics(actor_player_e *p)
{
	vec3_t gravity;
	game_module->sub_e7e00(p, &gravity);
	p->force_insert(gravity, p->server->loc_tdelta);
}

void player_state_17_t::vf_16(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	p->sub_77610(1);
	vec3_t move(0.0f, 0.0f, 0.0f);
	move[2] += inp_impulse_value(0x67, 0);
	move[2] -= inp_impulse_value(0x68, 0);
	move[0] += inp_impulse_value(0x66, 0);
	move[0] -= inp_impulse_value(0x65, 0);
	move *= dt * 300.0;
	p->mass.axial.matrix.mult_vector(&move);
	move[1] = 0.0f;
	vec3_t turn(inp_impulse_value(0xcc, 0) - inp_impulse_value(0xcb, 0), inp_impulse_value(0xc9, 0) - inp_impulse_value(0xca, 0), 0.0f);
	p->mass.c_rotation += turn * 50.0f * dt;
	p->set_transforms_dirty();
	if (move.length_squared() > 0.001f) {
		p->move_along_ground(move);
		p->sub_77610(3);
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		unsigned int fire = input & PI_FIRE;
		if (p->field_df0->weapon == 1)
			fire |= input & PI_FIRE2;
		if (!p->field_df4 && fire && !p->sub_7e030(p->field_c1c))
			p->field_df0->command |= WPF_FIRE;
	}
	if ((input & PI_JUMP) && !(old_input & PI_JUMP) && p->on_ground)
		sub_88210(p);
}
