// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/game_state.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_pbomb_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_pbomb = "actor_weap_pbomb";

actor_weap_pbomb_e::actor_weap_pbomb_e()
{
	throw_state = 0;
	release = false;
	return_visible = 0.0f;
	throw_anim = 0;
	up_throw_anim = 1;
	ladder_left_throw_anim = 2;
	ladder_left_idle_anim = 3;
	ladder_right_throw_anim = 4;
	ladder_right_idle_anim = 5;
	ladder_back_throw_anim = 6;
	ladder_back_idle_anim = 7;
	crouch_throw_anim = 8;
	swing_throw_anim = 9;
	idle_kind = -1;
	crouch_launch = 1.25f;
	crouch_return_visible = 0.5f;
	default_launch = 0.6f;
	default_return_visible = 1.0f;
	ladderback_launch = 0.2f;
	ladderback_return_visible = 0.52f;
	ladderleft_launch = 0.52f;
	ladderleft_return_visible = 0.7f;
	ladderright_launch = 0.4f;
	ladderright_return_visible = 0.33f;
	up_launch = 0.5f;
	up_return_visible = 0.7f;
	swing_launch = 0.4f;
	swing_return_visible = 0.33f;
	draw_enabled = false;
	empty = true;
	next_weapon = -1;
	proj_damage = 45.0f;
}

actor_weap_pbomb_e::~actor_weap_pbomb_e()
{
}

void actor_weap_pbomb_e::destroy()
{
	class_131108::destroy();
	weapon_anims.release();
}

void actor_weap_pbomb_e::vf_140(const char *key, def_obj_t *def)
{
	class_131108::vf_140(key, def);
	if (stricmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (stricmp("anim_class", key) == 0) {
		switch (def->get_int(key, -1)) {
		case 0:
			anim_class = "single";
			break;
		case 1:
			anim_class = "heavy";
			break;
		case 2:
			anim_class = "throw";
			break;
		}
	} else if (stricmp("default_launch", key) == 0) {
		default_launch = def->get_real(key, -1);
	} else if (stricmp("default_return_visible", key) == 0) {
		default_return_visible = def->get_real(key, -1);
	} else if (stricmp("crouch_launch", key) == 0) {
		crouch_launch = def->get_real(key, -1);
	} else if (stricmp("crouch_return_visible", key) == 0) {
		crouch_return_visible = def->get_real(key, -1);
	} else if (stricmp("up_launch", key) == 0) {
		up_launch = def->get_real(key, -1);
	} else if (stricmp("up_return_visible", key) == 0) {
		up_return_visible = def->get_real(key, -1);
	} else if (stricmp("ladderback_launch", key) == 0) {
		ladderback_launch = def->get_real(key, -1);
	} else if (stricmp("ladderback_return_visible", key) == 0) {
		ladderback_return_visible = def->get_real(key, -1);
	} else if (stricmp("ladderleft_launch", key) == 0) {
		ladderleft_launch = def->get_real(key, -1);
	} else if (stricmp("ladderleft_return_visible", key) == 0) {
		ladderleft_return_visible = def->get_real(key, -1);
	} else if (stricmp("ladderright_launch", key) == 0) {
		ladderright_launch = def->get_real(key, -1);
	} else if (stricmp("ladderright_return_visible", key) == 0) {
		ladderright_return_visible = def->get_real(key, -1);
	} else if (stricmp("swing_launch", key) == 0) {
		swing_launch = def->get_real(key, -1);
	} else if (stricmp("swing_return_visible", key) == 0) {
		swing_return_visible = def->get_real(key, -1);
	} else if (stricmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	}
}

void actor_weap_pbomb_e::init()
{
	class_131108::init();
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "pbomb_anims");
	sub_51110("pbomb_desc");
	srv_kill(server, game_module->sub_e90e0(server, "scripts/proj/pbomb.sc", "pipe-bomb"));
}

void actor_weap_pbomb_e::c_handler()
{
	run_throw();
	class_131108::c_handler();
	run_draw();
	sub_550a0();
	run_ladder();
	throw_bomb();
	spawn_search("s=%d?t=%d?Y=%d", sid, 1, 0x400);
	entity_t *entity = spawn_search_get();
	while (entity) {
		if (entity->get_classname() == classname_actor_proj_pbomb)
			sub_51000((class_12d858 *)entity);
		entity = spawn_search_get();
	}
	spawn_search_stop();
	if (empty == true)
		check_ammo();
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_pbomb_e::sub_550a0()
{
	if (state != WPS_IDLE && state != WPS_ATTACKING) {
		if (state == WPS_HOLSTERING && anim_done == true) {
			state = WPS_NONE;
			status &= ~WPF_DRAWN;
		}
	} else {
		if (!(command & WPF_DRAWN)) {
			if (vf_135(WPS_HOLSTERING)) {
				state = WPS_HOLSTERING;
			}
		}
	}
}

void actor_weap_pbomb_e::pre_draw()
{
	entity_t::pre_draw();
}

void actor_weap_pbomb_e::check_ammo()
{
	if (owner && owner->type & 2 && owner->type_user & 0x10 && ((actor_player_e *)owner)->vf_138(weapon_ammo[weapon]) >= 1) {
		empty = false;
		draw_enabled = true;
	}
}

void actor_weap_pbomb_e::run_ladder()
{
	if (pose.ladder == true && !empty) {
		int variant;
		int kind;
		if (pose.ladder_back == true) {
			variant = ladder_back_idle_anim;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = ladder_left_idle_anim;
			kind = 0;
		} else {
			variant = ladder_right_idle_anim;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind != idle_kind)
					vf_135(WPS_ATTACKING, variant);
				else if (anim_done == true)
					vf_138();
			} else {
				vf_135(WPS_ATTACKING, variant);
			}
			idle_kind = kind;
		}
	} else if (idle_kind >= 0) {
		idle_kind = -1;
		if (!empty)
			vf_139(0.1f, true);
	}
}

void actor_weap_pbomb_e::run_draw()
{
	if (state == WPS_NONE) {
		if (command & WPF_DRAWN) {
			if (vf_135(WPS_UNHOLSTERING)) {
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else if (state == WPS_UNHOLSTERING && anim_done == true) {
		vf_135(WPS_IDLE);
		state = WPS_IDLE;
	}
}

void actor_weap_pbomb_e::run_throw()
{
	float delta = now - last_shot;
	actor_player_e *player = 0;
	bool hit = false;
	if (owner && owner->type & 2 && owner->type_user & 0x100)
		player = (actor_player_e *)owner;
	bool fire = (command & WPF_FIRE) != 0;
	if (next_weapon > -1)
		fire = true;
	if (!fire) {
		throw_state = 0;
	} else if (state != WPS_ATTACKING && player) {
		if (!(old_command & WPF_FIRE)) {
			if (command & WPF_FIRE && player->field_c10 != 4)
				hit = player->sub_7f090();
			if (!pose.crouched && hit) {
				projectiles.list.remove_all();
				projectiles.pos = 0;
				throw_state = 2;
			}
		}
		if (projectiles.list.get_count() >= 8) {
			if (!(command & WPF_FIRE) && next_weapon > -1)
				player->vf_144(next_weapon);
			return;
		}
		if (state == WPS_IDLE && throw_state < 2) {
			class_137378 *thrower = (class_137378 *)owner;
			throw_state = 1;
			if (!thrower)
				return;
			if (thrower->type & 2 && thrower->type_user & 0x10) {
				if (!thrower->vf_138(weapon_ammo[weapon])) {
					draw_enabled = false;
					empty = true;
					if (!projectiles.list.get_count())
						vf_129();
				}
				if (!thrower->vf_137(weapon_ammo[weapon], 1))
					return;
			}
			int variant;
			float launch;
			get_throw(&variant, &launch, &return_visible);
			state = WPS_ATTACKING;
			status |= WPF_FIRE;
			vf_135(WPS_ATTACKING, variant);
			sub_50f50(launch, 0);
			last_shot = now;
			throw_pose = pose;
			anim_done = false;
		}
	}
	if (state == WPS_ATTACKING && anim_done == true) {
		if (next_weapon > -1 && (!(old_command & WPF_FIRE) || !(command & WPF_FIRE))) {
			if (player)
				player->vf_144(next_weapon);
			next_weapon = -1;
		} else if (delta > idle_delay || !(command & WPF_DRAWN)) {
			if (pose.ladder != true)
				vf_139(0.1f, true);
		} else {
			vf_138();
			return;
		}
		state = WPS_IDLE;
		status &= ~WPF_FIRE;
	}
}

void actor_weap_pbomb_e::get_throw(int *anim, float *launch, float *visible)
{
	*anim = throw_anim;
	*launch = default_launch;
	if (pose.ladder == true) {
		if (pose.ladder_back == true) {
			*anim = ladder_back_throw_anim;
			*launch = ladderback_launch;
			*visible = ladderback_return_visible;
		} else if (pose.ladder_left == true) {
			*anim = ladder_left_throw_anim;
			*launch = ladderleft_launch;
			*visible = ladderleft_return_visible;
		} else {
			*anim = ladder_right_throw_anim;
			*launch = ladderright_launch;
			*visible = ladderright_return_visible;
		}
	} else if (pose.swinging == true) {
		*anim = swing_throw_anim;
		*launch = swing_launch;
		*visible = swing_return_visible;
	} else if (pose.up == true) {
		*anim = up_throw_anim;
		*launch = up_launch;
		*visible = up_return_visible;
	} else if (pose.crouched == true) {
		*anim = crouch_throw_anim;
		*launch = crouch_launch;
		*visible = crouch_return_visible;
	} else {
		*visible = default_return_visible;
	}
}

void actor_weap_pbomb_e::throw_bomb()
{
	if (release) {
		release = false;
		if (throw_state <= 1 && projectiles.list.get_count() < 8) {
			vec3_t offset(0.0f, 0.0f, 0.0f);
			vec3_t dir, pos;
			class_12da78 *bomb = (class_12da78 *)srv_spawn_script(server, "scripts/proj/pbomb.sc", "pipe-bomb");
			if (bomb) {
				vf_132(&dir);
				vf_133(&pos, offset);
				if (bomb->type & 2 && bomb->type_user & 0x400) {
					game_state_t *game = game_module->state;
					if (game->stats.power[2] > 0.0f)
						bomb->damage = proj_damage * power_scale;
					else
						bomb->damage = proj_damage;
					bomb->mass.r_position = pos;
					if (!throw_pose.up && owner && owner->type & 2 && owner->type_user & 2) {
						vec3_t from = ((object_e *)owner)->get_world_pos();
						get_edge_point(from, from + dir * 100.0f, pos, &from);
						if (!throw_pose.crouched) {
							from[1] = pos[1];
						} else {
							vec3_t below = from;
							below[1] -= 50.0f;
							vec3_t hit;
							tmatcher_t coll;
							tmatcher_t stop;
							coll.reset_rules(false);
							coll.deny_superset(0x100, 0x10000, false);
							coll.deny_superset(0x100, 0x20000, false);
							coll.accept_superset(0x100, 0, true);
							stop.reset_rules(false);
							if (phys_ray_collide(server, from, below, &hit, &coll, &stop))
								from[1] = hit[1] + mass.dimensions[1] + 5.0f;
							else
								from[1] = pos[1];
						}
						bomb->mass.r_position = from;
					}
					if (!throw_pose.crouched) {
						if (throw_pose.up == true) {
							vec3_t velocity;
							sub_516b0(&velocity);
							velocity += dir * (float)(rand() % 40 + 580);
							velocity.rotate_delta(vec3_t((float)(rand() % 20 - 10), 0.0f, 0.0f));
							bomb->vf_134(velocity);
						} else {
							vec3_t up(0.0f, 0.0f, 1.0f);
							vec3_t rotation(45.0f, 0.0f, 0.0f);
							up.rotate(rotation);
							cartes_2_ypr(&rotation, dir);
							up.rotate(rotation);
							vec3_t velocity;
							sub_516b0(&velocity);
							velocity += up * (float)(rand() % 40 + 330);
							velocity.rotate_delta(vec3_t((float)(rand() % 20 - 10), 0.0f, 0.0f));
							bomb->vf_134(velocity);
						}
					} else {
						bomb->vf_134(dir);
					}
					bomb->sub_39000((entity_t *)owner, 1.1f, true, false);
					bomb->sub_39980(sub_510f0());
				}
			}
			draw_enabled = false;
			sub_50f50(return_visible, 1);
		}
	}
}

void actor_weap_pbomb_e::vf_133(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone == -1) {
			class_131108::vf_133(out, offset);
			return;
		}
		matrix_t m;
		*out = offset;
		skmod_get_bone_transform(model_inst, bone, &m);
		m.mult_point(out);
		mass.axial.matrix.mult_point(out);
		if (owner && owner->type & 2 && owner->type_user & 0x100) {
			tmatcher_t matcher;
			matcher.reset_rules(true);
			matcher.deny_superset(2, 0x1000, false);
			matcher.deny_superset(2, 0x400, false);
			matcher.deny_superset(2, 0x800, false);
			matcher.deny_superset(0x200000, 0x400, false);
			matcher.deny_superset(0x100, 0x10000, false);
			matcher.deny_superset(0x100, 0x20000, false);
			matcher.deny_superset(2, 0x80, false);
			matcher.deny_superset(2, 0x20000000, false);
			matcher.deny_superset(2, 0x100, false);
			colldesc_t *hit = phys_ray_test(server, ((object_e *)owner)->get_world_pos(), *out, &matcher, &matcher);
			if (hit)
				*out = hit->local_pos;
		}
	}
}

void actor_weap_pbomb_e::vf_131(int id)
{
	switch (id) {
	case 0:
		release = true;
		break;
	case 1:
		if (!empty)
			draw_enabled = true;
		break;
	}
}

void actor_weap_pbomb_e::vf_128()
{
	precache_sound("sounds/e01/explo/pipe-explode.ogg", 0);
	entity_t *effect = game_module->sub_e9120(server, classname_explo_effect1, 0);
	if (effect) {
		effect->init();
		srv_kill(server, effect);
	}
}
