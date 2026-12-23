// State 16 of the player: no gravity, moves along the axes. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_process.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_module_t.h"

void player_state_16_t::enter(actor_player_e *p, int previous)
{
	p->field_e40.set(0.0f, 0.0f, 0.0f);
	p->field_e34.set(0.0f, 0.0f, 0.0f);
}

void player_state_16_t::leave(actor_player_e *p, int next)
{
	spawn_search("s=%d?t=%d?Y=%d", p->sid, 2, 0x200);
	game_base_proc_t *game = game_module->game;
	game->sub_e55d0((object_e *)spawn_search_get());
	spawn_search_stop();
	p->field_b1c = true;
}

void player_state_16_t::think(actor_player_e *p)
{
	vf_16(p);
	p->set_height_scale(1.0f);
	vf_17(p);
	p->field_b1c = false;
	game_module->game->sub_e55d0(p);
}

void player_state_16_t::physics(actor_player_e *p)
{
	vec3_t gravity;
	game_module->sub_e7e00(p, &gravity);
	p->force_insert(gravity, p->server->loc_tdelta);
}

void player_state_16_t::vf_16(actor_player_e *p)
{
	unsigned int input = p->field_e00;
	vec3_t dir(0.0f, 0.0f, 0.0f);
	double dt = p->server->loc_tdelta;
	p->sub_77610(1);
	if ((input & PI_UP) && !(input & PI_DOWN))
		dir.set(0.0f, 0.0f, 1.0f);
	if ((input & PI_DOWN) && !(input & PI_UP))
		dir.set(0.0f, 0.0f, -1.0f);
	if ((input & PI_LEFT) && !(input & PI_RIGHT))
		dir.set(-1.0f, 0.0f, 0.0f);
	if ((input & PI_RIGHT) && !(input & PI_LEFT))
		dir.set(1.0f, 0.0f, 0.0f);
	if (dir.length_squared() > 0.001f) {
		cartes_2_ypr(&p->mass.c_rotation, dir);
		p->move_along_ground(dir * 300.0f * dt);
		p->sub_77610(3);
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (!p->field_df4 && fire && !p->sub_7e030(p->field_c1c))
			p->field_df0->command |= WPF_FIRE;
	}
}
