// State 5 of the player: walks to a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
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

void player_state_5_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	vf_17(p);
	p->set_height_scale(1.0f);
	vec3_t step;
	step = p->mass.c_rotation;
	ypr_2_cartes(&step, step);
	step *= p->sub_775b0(0);
	step *= V_MIN(0.1f, dt);
	p->sub_77610(3);
	float moved = (pos - (pos + step)).length_squared();
	if (moved >= (pos - p->field_bec).length_squared()) {
		step = p->field_bec - pos;
		if (p->field_c04 == 0) {
			p->sub_77610(9);
			p->sub_775d0(6);
		} else {
			p->sub_77610(1);
			p->sub_775d0(3);
		}
		p->mass.c_rotation = p->field_bf8;
		p->vf_140();
		p->move_along_ground(step);
		if (p->field_b20) {
			ypr_2_cartes(&step, p->mass.c_rotation);
			p->field_b20->vf_113(p, &step);
			p->field_b20->vf_120(p, step);
		}
	} else {
		p->mass.c_rotation = p->field_bec - p->get_world_pos();
		p->mass.c_rotation[1] = 0.0f;
		vec3_normalize(&p->mass.c_rotation);
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
		p->move_along_ground(step);
	}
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
