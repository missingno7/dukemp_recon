// State 5 of the player: walks to a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/class_138490.h"

void player_state_5_t::enter(actor_player_e *p, int previous)
{
	p->sub_77610(10);
	p->field_b1c = false;
	p->gravity_disabled = true;
	p->sub_77800(true);
}

void player_state_5_t::leave(actor_player_e *p, int next)
{
}

void player_state_5_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int ladder;
	if (p->field_bcc)
		ladder = p->field_bcc->uid;
	else
		ladder = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->field_bec, sizeof(p->field_bec));
	vfs_write(file, &ladder, sizeof(ladder));
}

void player_state_5_t::restore(actor_player_e *p, void *file)
{
	int version;
	int ladder;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->field_bec, sizeof(p->field_bec));
	vfs_read(file, &ladder, sizeof(ladder));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, ladder, 0x20, 0x40);
	p->field_bcc = (area_ladder_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_5_t::physics(actor_player_e *p)
{
}

void player_state_5_t::vf_16(actor_player_e *p)
{
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
	p->sub_77620(1);
}

void player_state_5_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->field_34 && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((class_137000 *)desc->entity)->vf_102(0, 100000.0f, p->vf_100(), p, p);
}
