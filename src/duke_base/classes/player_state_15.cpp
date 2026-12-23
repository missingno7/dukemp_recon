// State 15 of the player: sliding kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_state.h"
#include "game/game_types.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include "game/gen/punch_flash_e.h"
#include <string.h>

float sub_7dfe0();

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

void player_state_15_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (!desc->field_34)
		return;
	if (!(desc->entity->type & 2)) {
		((object_e *)desc->entity)->damage(p, sub_7dfe0());
		return;
	}
	if (!(desc->entity->type_user & 0x40) && !p->mass.stop_matcher.validate(desc->entity))
		return;
	float scale;
	if (!(desc->entity->type_user & 0x40)) {
		p->field_e34.set(0.0f, 0.0f, 0.0f);
		p->field_e40.set(0.0f, 0.0f, 0.0f);
		scale = 0.5f;
	} else {
		scale = 1.0f;
	}
	if ((desc->entity->type_user & 0x20) && ((class_12b838 *)desc->entity)->health <= 0.0f)
		return;
	int uid = desc->entity->uid;
	float damage = sub_7dfe0() * scale;
	if (p->field_dc0[2].field_0 == uid && p->field_dc0[1].field_0 == uid && (float)p->server->loc_time - p->field_dc0[1].field_4 < 1.5f) {
		damage *= 5.0f;
		p->sub_7b9a0("@@p_combo@@", 0xffcc99, -1.0f);
		memset(p->field_dc0, 0, sizeof(p->field_dc0));
	}
	((class_137000 *)desc->entity)->vf_102(1, damage, ((object_e *)desc->entity)->get_world_pos() - p->get_world_pos(), p, p);
	p->sub_7e3a0(uid, p->server->loc_time, 0);
	if (desc->entity->type_user & 0x20)
		((class_12b838 *)desc->entity)->sub_2f1b0(((object_e *)desc->entity)->get_world_pos() - p->get_world_pos(), 250);
	if (game_module->state->field_1bc > 0.0f) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(p->server, classname_actor_debris, 0);
		if (debris) {
			if (!strcmp("actor_debris", debris->get_classname())) {
				debris->sub_655b0("sparks");
				debris->sub_65780("amount_min", 3.0f);
				debris->sub_65780("amount_max", 5.0f);
				debris->sub_65780("scale_min", 0.5f);
				debris->sub_65780("scale_max", 0.5f);
				debris->sub_65780("flare_deg", 30.0f);
				debris->mass.r_position.set(0.0f, -20.0f, 30.0f);
				p->mass.axial.matrix.mult_point(&debris->mass.r_position);
				debris->field_c18 = 3;
			}
			debris->init();
		}
	}
	punch_flash_e *flash = (punch_flash_e *)game_module->sub_e9120(p->server, classname_punch_flash, 0);
	if (flash) {
		flash->mass.r_position.set(0.0f, -20.0f, 30.0f);
		p->mass.axial.matrix.mult_point(&flash->mass.r_position);
		flash->init();
		vec3_t dir = p->mass.c_rotation;
		dir.negate();
		ypr_2_cartes(&dir, dir);
		game_module->sub_e8be0(desc->entity, flash->mass.r_position, dir);
	}
}
