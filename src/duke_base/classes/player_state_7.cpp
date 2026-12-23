// State 7 of the player: walks into a teleporter. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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
#include "game/gen/area_teleport_e.h"

void player_state_7_t::enter(actor_player_e *p, int previous)
{
	p->field_b1c = false;
	p->sub_77800(true);
	p->sub_77620(0);
	if (p->field_df0)
		p->field_df0->draw_enabled = false;
}

void player_state_7_t::leave(actor_player_e *p, int next)
{
	p->field_b1c = true;
	p->field_bdc = 0;
}

void player_state_7_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int teleport;
	if (p->field_bdc)
		teleport = p->field_bdc->uid;
	else
		teleport = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->field_be0, sizeof(p->field_be0));
	vfs_write(file, &teleport, sizeof(teleport));
}

void player_state_7_t::restore(actor_player_e *p, void *file)
{
	int version;
	int teleport;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->field_be0, sizeof(p->field_be0));
	vfs_read(file, &teleport, sizeof(teleport));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, teleport, 0x20, 0x80);
	p->field_bdc = (area_teleport_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_7_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t step(0.0f, 0.0f, 0.0f);
	vec3_t pos(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	vf_17(p);
	p->set_height_scale(1.0f);
	ypr_2_cartes(&step, p->mass.c_rotation);
	step *= p->sub_775b0(0);
	step *= V_MIN(0.1f, dt);
	if (p->field_bdc && p->field_bdc->effect_type == 0
		&& (pos - (pos + step)).length_squared() >= (pos - p->field_be0).length_squared()) {
		if (p->field_c10 != 18)
			p->sub_77610(18);
		p->sub_77800(true);
		p->field_e00 = 0;
		if (p->field_c10 == 18 && sub_89160(p->model_inst, p->field_d24) <= 0.001f && p->field_bdc) {
			p->field_bdc->sub_9d6e0(p);
			p->sub_775d0(0);
		}
		step = p->field_be0 - pos;
		p->move_along_ground(step);
	} else if (p->field_c10 != 18) {
		p->mass.c_rotation = p->field_be0 - pos;
		vec3_normalize(&p->mass.c_rotation);
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
		p->sub_77610(3);
		p->move_along_ground(step);
	}
}

// The linker folded this copy with player_state_3_t::physics (0x835d0).
void player_state_7_t::physics(actor_player_e *p)
{
	if (p->sub_775b0(22) <= 0.0f)
		p->apply_gravity();
}

// The linker folded this copy with player_state_4_t::touch (0x83da0).
void player_state_7_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->field_34 && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((class_137000 *)desc->entity)->vf_102(0, 100000.0f, p->vf_100(), p, p);
}

// The linker folded this copy with player_state_5_t::vf_16 (0x87fa0).
void player_state_7_t::vf_16(actor_player_e *p)
{
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
	p->sub_77620(1);
}
