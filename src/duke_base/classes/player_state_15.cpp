// State 15 of the player: sliding kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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

void player_state_15_t::enter(actor_player_e *p, int previous)
{
	time = p->server->loc_time;
	p->sub_77e60(0, 0);
}

void player_state_15_t::leave(actor_player_e *p, int next)
{
	p->field_e34.set(0.0f, 0.0f, 0.0f);
	p->field_e40.set(0.0f, 0.0f, 0.0f);
	end_time = p->server->loc_time;
}

void player_state_15_t::store(actor_player_e *p, void *file)
{
}

void player_state_15_t::restore(actor_player_e *p, void *file)
{
}

void player_state_15_t::think(actor_player_e *p)
{
	if (time - end_time < 0.25f) {
		p->sub_775d0(3);
		return;
	}
	p->sub_77610(19);
	p->set_height_scale(0.5f);
	if ((float)p->server->loc_time - time > (double)0.4f) {
		if (!sub_8a2b0(p, 0, 0)) {
			if (!sub_8a390(p)) {
				p->mass.c_rotation.negate();
				p->field_e40.negate();
				p->field_e34.negate();
			}
		} else {
			p->field_e34.set(0.0f, 0.0f, 0.0f);
		}
	} else {
		if (!sub_8a390(p)) {
			if (!sub_8a2b0(p, 0, 0)) {
				p->mass.c_rotation.negate();
				p->field_e40.negate();
				p->field_e34.negate();
			} else {
				p->field_e40.set(0.0f, 0.0f, 0.0f);
				p->field_e34.set(0.0f, 0.0f, 0.0f);
			}
		}
	}
	if (p->field_e40.length_squared() < 0.001f)
		p->sub_775d0(3);
}

void player_state_15_t::physics(actor_player_e *p)
{
	if (p->sub_775b0(22) <= 0.0f)
		p->apply_gravity();
}

void player_state_15_t::vf_16(actor_player_e *p)
{
}
