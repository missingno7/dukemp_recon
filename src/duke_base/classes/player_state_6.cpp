// State 6 of the player: on a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pcannon_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/class_138490.h"

void player_state_6_t::enter(actor_player_e *p, int previous)
{
	p->sub_77800(true);
	p->field_b1c = true;
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
	field_4 = false;
}

void player_state_6_t::leave(actor_player_e *p, int next)
{
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
}

void player_state_6_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int ladder;
	if (p->field_bcc)
		ladder = p->field_bcc->uid;
	else
		ladder = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &ladder, sizeof(ladder));
}

void player_state_6_t::restore(actor_player_e *p, void *file)
{
	int version;
	int ladder;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &ladder, sizeof(ladder));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, ladder, 0x20, 0x40);
	p->field_bcc = (area_ladder_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_6_t::physics(actor_player_e *p)
{
}
