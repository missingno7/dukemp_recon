// State 3 of the player: on the ground and in the air. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/game_track_e.h"
#include "game/gen/monkey_bar_e.h"
#include <stdlib.h>
#include <math.h>

// Order of the voices in the talks: A, B, C.
static int talks[6][3] = {
	{ 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 }
};

void player_state_3_t::enter(actor_player_e *p, int previous)
{
	p->field_b1c = true;
	p->gravity_disabled = false;
	p->field_bc8 = 0;
	p->field_bcc = 0;
	p->field_bd0 = 0;
	p->field_bd4 = 0;
	if (p->field_df0)
		p->field_df0->draw_enabled = true;
	field_4 = 0.0f;
	field_8 = -1;
	field_c = 0;
	vf_17(p);
}

void player_state_3_t::leave(actor_player_e *p, int next)
{
}

void player_state_3_t::physics(actor_player_e *p)
{
	if (p->sub_775b0(22) <= 0.0f)
		p->apply_gravity();
}
