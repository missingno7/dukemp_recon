// State 14 of the player: kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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

void player_state_14_t::think(actor_player_e *p)
{
	if (p->on_ground) {
		p->field_e40.set(0.0f, 0.0f, 0.0f);
		p->field_e34.set(0.0f, 0.0f, 0.0f);
	}
	if (p->field_e4c.length_squared() > 0.001f)
		p->move_along_ground(p->field_e4c * p->server->loc_tdelta);
	if (!p->sub_7e030(p->field_c1c) && (p->field_e40.length_squared() < 0.001 || !p->on_ground)) {
		if (p->on_ground)
			p->sub_77620(3);
		else
			p->sub_77620(4);
		object_e *enemy = sub_89230(p, p->mass.dimensions[2] * 3.0f, 0x20);
		if (enemy) {
			target = enemy->uid;
			if ((enemy->type_user & 0x20) && (enemy->type_user & 0x40)) {
				p->sub_77620(5);
				p->mass.c_rotation = enemy->get_world_pos() - p->get_world_pos();
				p->mass.c_rotation[1] = 0.0f;
				p->mass.c_rotation.normalize();
				cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
				p->set_transforms_dirty();
			}
		}
	}
	if (p->sub_7e030(p->field_c1c)) {
		float sound_time, hit_time, sweep_time;
		float now = skmod_get_time();
		float t = now - (float)skmod_get_anim_parm(p->model_inst, p->field_c60[0], 0);
		if (p->field_c1c == 5) {
			sound_time = 0.5f;
			hit_time = 0.7f;
			sweep_time = 0.5f;
		} else if (p->field_c1c == 3) {
			sound_time = 0.24000001f;
			hit_time = 0.344f;
			sweep_time = 0.24000001f;
		} else if (p->field_c1c == 4) {
			sound_time = 0.05f;
			hit_time = 0.17f;
			sweep_time = 0.085f;
		}
		if (!field_6 && t > sound_time) {
			p->sub_77e60(10, 0);
			field_6 = true;
		}
		if (!field_4 && t > hit_time) {
			sub_82b70(p, false);
			field_4 = true;
		}
		if (p->field_c1c == 3 && !field_4 && !field_5 && t > sweep_time) {
			sub_82b70(p, true);
			field_5 = true;
		}
		if (sub_89160(p->model_inst, p->field_c60) <= 0.0f)
			p->sub_775d0(3);
		if (p->field_c1c == 4 && p->on_ground)
			p->sub_775d0(3);
	}
	object_e *edge = 0;
	vec3_t pos;
	if (p->field_b7c != 8) {
		if (sub_89a40(p, &pos, &edge)) {
			p->field_bd4 = edge;
			p->sub_775d0(8);
			p->move_along_ground(pos - p->get_world_pos());
		}
	}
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

// The hit of the kick; `wall': pushes the player back from a wall.
