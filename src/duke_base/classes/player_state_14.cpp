// State 14 of the player: kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"

void player_state_14_t::enter(actor_player_e *p, int previous)
{
	time = p->server->loc_time;
	target = 0;
	field_4 = false;
	field_5 = false;
	field_6 = false;
	p->sub_77610(1);
}

void player_state_14_t::leave(actor_player_e *p, int next)
{
}

void player_state_14_t::store(actor_player_e *p, void *file)
{
}

void player_state_14_t::restore(actor_player_e *p, void *file)
{
}

void player_state_14_t::physics(actor_player_e *p)
{
	if (p->sub_775b0(22) <= 0.0f)
		p->apply_gravity();
}

void player_state_14_t::vf_16(actor_player_e *p)
{
}

void player_state_14_t::touch(actor_player_e *p, colldesc_t *desc)
{
}
