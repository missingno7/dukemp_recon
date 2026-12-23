// State 17 of the player: no gravity, moves with the view. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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
