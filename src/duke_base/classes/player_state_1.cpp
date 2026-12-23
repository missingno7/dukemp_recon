// State 1 of the player: looks at the camera. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_1_t::enter(actor_player_e *p, int previous)
{
	player_state_0_t::enter(p, previous);
	time = p->server->loc_time;
}

void player_state_1_t::think(actor_player_e *p)
{
	player_state_0_t::think(p);
	object_e *viewer = (object_e *)wm_get_object(0);
	if (viewer) {
		vec3_t delta;
		delta = viewer->get_world_pos() - p->get_world_pos();
		p->mass.axial.inverse.mult_vector(&delta);
		if (delta[0] < 0.0f)
			p->sub_77620(18);
		else
			p->sub_77620(17);
	}
	if ((float)p->server->loc_time - time > 5.0f)
		p->sub_775d0(3);
}
