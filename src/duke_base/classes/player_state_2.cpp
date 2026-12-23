// State 2 of the player: caught by a gator. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_2_t::enter(actor_player_e *p, int previous)
{
	player_state_0_t::enter(p, previous);
	p->sub_77800(true);
	p->sub_77620(11);
}

void player_state_2_t::leave(actor_player_e *p, int next)
{
	player_state_0_t::leave(p, next);
	p->sub_77620(0);
}

void player_state_2_t::think(actor_player_e *p)
{
	player_state_0_t::think(p);
	if (p->field_c1c == 11 && sub_89160(p->model_inst, p->field_c60) <= 0.0f) {
		p->sub_775d0(3);
		if (p->field_111c->health <= 0)
			p->sub_79e70(0, 0, -1.0f);
	}
}
