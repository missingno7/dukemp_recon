// State 14 of the player: kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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

void player_state_14_t::sub_82b70(actor_player_e *p, bool wall)
{
	tmatcher_t matcher, ignore;
	vec3_t size = p->mass.dimensions;
	bool hit = false;
	entity_t *enemy = 0;
	vec3_t from = p->get_world_pos();
	vec3_t to, point;
	p->mass.axial.matrix.mult_vector(&to, vec3_t(0.0f, 0.0f, 1.0f));
	to *= p->mass.dimensions[2] * 3.0f;
	to += from;
	if (p->field_c1c == 4)
		to[1] -= p->mass.dimensions[2];
	if (target && !wall) {
		spawn_search("s=%d?u=%d?t=%d", p->sid, target, 2);
		entity_t *e = spawn_search_get();
		if (e) {
			if (!(e->type_user & 0x20) || !((class_12b838 *)e)->morph || !((class_12b838 *)e)->morph->active) {
				((class_137000 *)e)->vf_102(1, sub_7dfe0(), to - from, p, p);
				enemy = e;
				hit = true;
				point = ((object_e *)e)->get_world_pos();
			}
		}
		spawn_search_stop();
	} else {
		ignore.reset_rules(false);
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		matcher.deny_superset(2, 0x80, false);
		matcher.accept_superset(2, 0x20, true);
		matcher.accept_superset(2, 0x4000000, true);
		matcher.accept_superset(2, 0x10000000, true);
		if (p->field_c1c != 4)
			size[1] -= 25.0f;
		else
			size[1] -= 15.0f;
		colldesc_t *desc = phys_bound_test(p->server, from, to, size, &matcher, &ignore);
		if (desc) {
			if (wall) {
				if ((desc->entity->type & 0x100) && !(desc->entity->type_user & 0x2000)) {
					float length = to.dist(from);
					float distance = desc->local_pos.dist(from);
					vec3_t dir;
					ypr_2_cartes(&dir, p->mass.c_rotation);
					dir.negate();
					p->sub_7acb0(dir, (int)(1.0f - distance / length) * 400);
					p->sub_77620(0);
					p->sub_775d0(3);
				}
			} else {
				vdatalist_t *history = phys_collide_history(p->server);
				if (history) {
					for (vdatalist_t::node_t *node = history->get_first(); node; node = history->get_next(node)) {
						colldesc_t *d = (colldesc_t *)vdatalist_t::get_data(node);
						if (d && d->entity && d->entity->uid != target) {
							entity_t *e = d->entity;
							if (e->type & 2) {
								if (!((e->type_user & 0x20) && ((class_12b838 *)e)->health <= 0.0f)) {
									float damage = sub_7dfe0();
									if (p->field_dc0[2].field_0 == e->uid && p->field_dc0[1].field_0 == e->uid && (float)p->server->loc_time - p->field_dc0[1].field_4 < 1.5f) {
										damage *= 5.0f;
										p->sub_7b9a0("@@p_combo@@", 0xffcc99, -1.0f);
										memset(p->field_dc0, 0, sizeof(p->field_dc0));
									}
									if (p->field_c1c == 4)
										damage *= 2.0f;
									((class_137000 *)e)->vf_102(1, damage, to - from, p, p);
									p->sub_7e3a0(e->uid, p->server->loc_time, 1);
									enemy = e;
									hit = true;
								}
							} else {
								((object_e *)e)->damage(p, sub_7dfe0());
								hit = true;
							}
							point.set(0.0f, 0.0f, 70.0f);
							p->mass.axial.matrix.mult_point(&point);
						}
					}
				}
			}
		}
	}
	if (hit) {
		if (game_module->get_state()->field_1bc > 0.0f) {
			actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(p->server, classname_actor_debris, 0);
			if (debris) {
				if (!strcmp("actor_debris", debris->get_classname())) {
					debris->sub_655b0("sparks");
					debris->sub_65780("amount_min", 3.0f);
					debris->sub_65780("amount_max", 5.0f);
					debris->sub_65780("scale_min", 0.5f);
					debris->sub_65780("scale_max", 0.5f);
					debris->sub_65780("flare_deg", 30.0f);
					debris->mass.r_position.set(0.0f, 0.0f, 70.0f);
					p->mass.axial.matrix.mult_point(&debris->mass.r_position);
					debris->field_c18 = 3;
				}
				debris->init();
			}
		}
		punch_flash_e *flash = (punch_flash_e *)game_module->sub_e9120(p->server, classname_punch_flash, 0);
		if (flash) {
			flash->mass.r_position = point;
			flash->init();
		}
		if (enemy)
			game_module->sub_e8be0(enemy, point, from - to);
	}
	target = 0;
}
