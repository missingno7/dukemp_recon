// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_geagle_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_geagle = "actor_weap_geagle";

actor_weap_geagle_e::actor_weap_geagle_e()
{
	shot_pending = false;
	casings = 0;
	smoke = 0;
	shots = 0;
	proj_damage = 10.0f;
	auto_reload_time = 2.0f;
	auto_reload_left = 0.0f;
	reloading = false;
	clip_amount = 3;
	shot_delay = 0.2f;
	auto_fire_time = 0.2f;
	reload_time = 1.0f;
	reload_time_multiplier = 1.0f;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	casing_dir_offset = 0.0f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	flash.shader = 0;
	flash.active = false;
	flash.texcoords[0].set(0.0f, 0.0f);
	flash.texcoords[1].set(1.0f, 0.0f);
	flash.texcoords[2].set(0.0f, 1.0f);
	flash.texcoords[3].set(1.0f, 0.0f);
	flash.texcoords[4].set(1.0f, 1.0f);
	flash.texcoords[5].set(0.0f, 1.0f);
	flash.colors[0] = 0xffffffff;
	flash.colors[1] = 0xffffffff;
	flash.colors[2] = 0xffffffff;
	flash.colors[3] = 0xffffffff;
	flash.colors[4] = 0xffffffff;
	flash.colors[5] = 0xffffffff;
	light_offset.set(0.0f, 0.0f, 0.0f);
	light_dir_offset = 0.0f;
	attack_sounds[2] = 0;
	attack_sounds[1] = 0;
	attack_sounds[0] = 0;
	dryfire = 0;
	reload_sound = 0;
	attack_anim = 0;
	up_attack_anim = 1;
	reload_anim = 2;
	ladder_left_attack_anim = 3;
	ladder_left_idle_anim = 4;
	ladder_left_reload_anim = 5;
	ladder_attack_anim = 6;
	ladder_idle_anim = 7;
	ladder_reload_anim = 8;
	ladder_back_attack_anim = 9;
	ladder_back_idle_anim = 10;
	ladder_back_reload_anim = 11;
	swing_attack_anim = 12;
	swing_reload_anim = 13;
	idle_kind = -1;
	shot_ready = true;
	released = true;
	fire_queued = false;
}

actor_weap_geagle_e::~actor_weap_geagle_e()
{
}

void actor_weap_geagle_e::destroy()
{
	class_131598::destroy();
	if (flash.shader)
		ci_dec_refs(flash.shader);
	flash.shader = 0;
	if (attack_sounds[0])
		snd_delete(attack_sounds[0]);
	if (attack_sounds[1])
		snd_delete(attack_sounds[1]);
	if (attack_sounds[2])
		snd_delete(attack_sounds[2]);
	if (dryfire)
		snd_delete(dryfire);
	if (reload_sound)
		snd_delete(reload_sound);
	weapon_anims.release();
}

void actor_weap_geagle_e::vf_140(const char *key, def_obj_t *def)
{
	class_131598::vf_140(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("auto_fire_time", key) == 0) {
		auto_fire_time = def->get_real(key, -1);
	} else if (strcmp("auto_reload_timer", key) == 0) {
		auto_reload_time = def->get_real(key, -1);
	} else if (strcmp("reload_time", key) == 0) {
		reload_time = def->get_real(key, -1);
	} else if (strcmp("reload_time_multiplier", key) == 0) {
		reload_time_multiplier = def->get_real(key, -1);
	} else if (strcmp("clip_amount", key) == 0) {
		clip_amount = def->get_real(key, -1);
	} else if (strcmp("launch_offset", key) == 0) {
		launch_offset = def->get_point(key, -1);
	} else if (strcmp("launch_dir_offset", key) == 0) {
		launch_dir_offset = def->get_real(key, -1);
	} else if (strcmp("muzzle_light_offset", key) == 0) {
		light_offset = def->get_point(key, -1);
	} else if (strcmp("muzzle_light_dir_offset", key) == 0) {
		light_dir_offset = def->get_real(key, -1);
	} else if (strcmp("smoke_offset", key) == 0) {
		smoke_offset = def->get_point(key, -1);
	} else if (strcmp("smoke_dir_offset", key) == 0) {
		smoke_dir_offset = def->get_real(key, -1);
	} else if (strcmp("casing_offset", key) == 0) {
		casing_offset = def->get_point(key, -1);
	} else if (strcmp("casing_dir_offset", key) == 0) {
		casing_dir_offset = def->get_real(key, -1);
	} else if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (strcmp("anim_class", key) == 0) {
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
	}
}

void actor_weap_geagle_e::init()
{
	entity_base_t *child;

	class_131598::init();
	if (snd_new) {
		attack_sounds[0] = snd_new("sounds/e01/weap/ge_attack1.ogg", 0, (entity_proc_t *)-1);
		attack_sounds[1] = snd_new("sounds/e01/weap/ge_attack2.ogg", 0, (entity_proc_t *)-1);
		attack_sounds[2] = snd_new("sounds/e01/weap/ge_attack3.ogg", 0, (entity_proc_t *)-1);
		dryfire = snd_new("sounds/e01/weap/ge_dryfire.ogg", 0, (entity_proc_t *)-1);
		reload_sound = snd_new("sounds/e01/weap/ge_reload.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "geagle_anims");
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "casingdebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			casings = (actor_debris_e *)child;
			casings->sub_65780("force_multiplier", 1.0f);
			casings->sub_65780("amount_min", 1.0f);
			casings->sub_65780("amount_max", 1.0f);
			casings->sub_65780("scale_min", 1.0f);
			casings->sub_65780("scale_max", 1.0f);
			casings->sub_65780("flare_deg", 0.0f);
			casings->particles.sprite_width = 0.2f;
			casings->particles.sprite_height = 0.1f;
			casings->sub_662c0(-1080.0f, 1080.0f);
			break;
		}
	}
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "smokedebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			smoke = (actor_debris_e *)child;
			smoke->sub_65780("force_multiplier", 1.0f);
			smoke->sub_65780("amount_min", 2.0f);
			smoke->sub_65780("amount_max", 2.0f);
			smoke->sub_65780("scale_min", 2.0f);
			smoke->sub_65780("scale_max", 2.0f);
			smoke->sub_65780("flare_deg", 10.0f);
			break;
		}
	}
	sub_51110("geagle_desc");
	int count = weapon_anims.id_count;
	for (int i = 0; i < count; i++) {
		int variants = weapon_anims.anim_count(i);
		if (variants > 0) {
			for (int j = 0; j < variants; j++) {
				anim_desc_t *desc = weapon_anims.get_anim(i, j);
				if (desc->special[0] && stricmp(desc->special, "reload_group") == 0)
					desc->speed *= reload_time_multiplier;
			}
		}
	}
	reload_time /= reload_time_multiplier;
	flash.shader = mm_precache("shaders/effects/geflash.shd");
	entity_t *bullet = game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		srv_kill(server, bullet);
	}
}

void actor_weap_geagle_e::c_handler()
{
	class_131598::c_handler();
	if (owner) {
		if (state == WPS_IDLE) {
			actor_player_e *player = game_module->sub_e7060(server);
			if (owner != player || !player->sub_7e050()) {
				if (auto_reload_left > 0.0f) {
					float frame_time = server->loc_tdelta;
					auto_reload_left -= frame_time;
					if (auto_reload_left <= 0.0f && shots)
						sub_553e0(true);
				}
			}
		} else {
			auto_reload_left = auto_reload_time;
		}
		sub_587f0();
		sub_550a0();
		sub_54fc0();
		if (state == WPS_ATTACKING)
			draw_enabled = true;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_geagle_e::sub_587f0()
{
	int old = state;
	if (!old) {
		if (WPF_DRAWN & command) {
			if (vf_135(WPS_UNHOLSTERING)) {
				draw_enabled = true;
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else {
		if (old == WPS_UNHOLSTERING && anim_done == true) {
			vf_135(WPS_IDLE);
			state = WPS_IDLE;
		}
	}
}

void actor_weap_geagle_e::pre_draw()
{
	entity_t::pre_draw();
	sub_55120();
	if (shot_pending == true && shot_ready == true) {
		shot_pending = false;
		sub_55500();
	}
}

void actor_weap_geagle_e::sub_54fc0()
{
	if (pose.ladder == true) {
		int variant;
		int kind;
		if (pose.ladder_back == true) {
			variant = ladder_back_idle_anim;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = ladder_left_idle_anim;
			kind = 0;
		} else {
			variant = ladder_idle_anim;
			kind = 1;
		}
		if (state == WPS_IDLE && !reloading && anim_done == true) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind == idle_kind)
					vf_138();
				else
					vf_135(WPS_ATTACKING, variant);
			} else {
				vf_135(WPS_ATTACKING, variant);
			}
			idle_kind = kind;
		}
	} else if (idle_kind >= 0) {
		idle_kind = -1;
		vf_139(0.1f, true);
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_geagle_e::sub_550a0()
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

void actor_weap_geagle_e::sub_55120()
{
	float delta = now - last_shot;

	if (reloading == true && delta >= shot_delay)
		reloading = false;
	if (command & WPF_FIRE) {
		if (released)
			fire_queued = true;
	} else {
		released = true;
	}
	if ((state == WPS_IDLE || delta >= shot_delay) && fire_queued) {
		int variant = attack_anim;
		fire_queued = false;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = ladder_back_attack_anim;
			else if (pose.ladder_left == true)
				variant = ladder_left_attack_anim;
			else
				variant = ladder_attack_anim;
		} else if (pose.swinging == true) {
			variant = swing_attack_anim;
		} else if (pose.up == true) {
			variant = up_attack_anim;
		}
		bool was_idle = false;
		if (state == WPS_IDLE)
			was_idle = true;
		last_shot = now;
		status |= WPF_FIRE;
		state = WPS_ATTACKING;
		if (shots != clip_amount && owner->type & 2 && owner->type_user & 0x10) {
			if (!((class_137378 *)owner)->vf_137(weapon_ammo[weapon], 1)) {
				shot_delay = auto_fire_time;
				if (dryfire)
					snd_play(dryfire);
				game_module->sub_e89a0(0.0f, 2000.0f, 0.05f);
				vf_135(WPS_ATTACKING, variant);
				vf_129();
				return;
			}
		}
		shots++;
		if (shots > clip_amount) {
			sub_553e0(false);
		} else {
			if (shots == clip_amount)
				sub_50f50(0.2f, 2);
			shot_delay = auto_fire_time;
			vf_135(WPS_ATTACKING, variant);
			shot_pending = true;
			released = false;
			if (was_idle == true) {
				sub_50f50(0.04f, 0);
				shot_ready = false;
			}
		}
	} else if (state == WPS_ATTACKING && anim_done == true) {
		if (!reloading && (delta > idle_delay || !(command & WPF_DRAWN))) {
			if (!pose.ladder)
				vf_139(0.1f, true);
			state = WPS_IDLE;
		} else {
			vf_138();
		}
	}
}

void actor_weap_geagle_e::sub_553e0(bool slow)
{
	if (reloading != true) {
		shot_delay = reload_time;
		idle_kind = -1;
		shots = 0;
		if (reload_sound)
			snd_play(reload_sound);
		reloading = true;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				vf_135(WPS_ATTACKING, ladder_back_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
			else if (pose.ladder_left == true)
				vf_135(WPS_ATTACKING, ladder_left_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
			else
				vf_135(WPS_ATTACKING, ladder_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		} else if (pose.swinging == true) {
			vf_135(WPS_ATTACKING, swing_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		} else if (slow) {
			vf_135(WPS_ATTACKING, reload_anim, 0.75f, 0.0f, 0.1f, 105.0f);
		} else {
			vf_135(WPS_ATTACKING, reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		}
	}
}

void actor_weap_geagle_e::sub_55500()
{
	vec3_t dir;
	vec3_t launch;

	vf_132(&dir);
	vf_133(&launch, launch_offset);
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t push;
		((actor_player_e *)owner)->sub_7efc0(&push);
		game_module->sub_e89a0(push[0] * 8000.0f, push[1] * 8000.0f, 0.05f);
	}
	entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (entity) {
		entity->init();
		if (entity->type & 2 && entity->type_user & 0x400) {
			actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)entity;
			bullet->mass.coll_matcher.deny_ptr(owner);
			bullet->mass.stop_matcher.deny_ptr(owner);
			bullet->tracer_color = 0xff40ffff;
			if (pose.crouched == true)
				bullet->tracer_offset.set(0.0f, 30.0f, 0.0f);
			else
				bullet->tracer_offset.set(0.0f, 20.0f, 0.0f);
			sub_508f0(&bullet->mass.r_position);
			bullet->mass.position_velocity = dir;
			bullet->sub_39000((entity_t *)owner, 0.2f, true, false);
			if (game_module->state->stats.power[2] > 0.0f)
				bullet->vf_131("proj_damage", proj_damage * power_scale);
			else
				bullet->vf_131("proj_damage", proj_damage);
			bullet->field_bcc = 1.0f;
			bullet->sub_39980(sub_510f0());
			bullet->handler();
		}
	}
	light_time = now + 0.05f;
	light_state = 1;
	vf_133(&light_position, light_offset);
	light_position += dir * light_dir_offset;
	mass.axial.inverse.mult_point(&light_position, light_position);
	flash.end_time = now + 0.1f;
	flash.active = true;
	flash.position_valid = false;
	if (casings) {
		casings->activate.send(sid, uid, 1);
		vf_133(&casings->mass.r_position, casing_offset);
		casings->mass.r_position += dir * casing_dir_offset;
		mass.axial.inverse.mult_point(&casings->mass.r_position, casings->mass.r_position);

		vec3_t up(0.0f, 0.0f, 1.0f);
		vec3_t back = dir * -1.0f;
		vec3_t rotation(60.0f, rand() % 5 + 15.0f, 0.0f);
		up.rotate(rotation);
		cartes_2_ypr(&rotation, back);
		up.rotate(rotation);
		cartes_2_ypr(&casings->mass.c_rotation, up);
	}
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		vf_132(&dir);
		vf_133(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
	int i = rand() % 3;
	if (attack_sounds[i])
		snd_play(attack_sounds[i]);
	sub_8bb60(250000.0f);
}

void actor_weap_geagle_e::draw(const vec3_t &camera)
{
	class_131598::draw(camera);
	vf_141(&flash);
}

void actor_weap_geagle_e::vf_131(int event)
{
	switch (event) {
	case 0:
		shot_ready = true;
		return;
	case 2:
		sub_553e0(false);
		return;
	default:
		return;
	}
}

// The linker folded this copy with actor_weap_base_e::vf_133 (0x53e70).
void actor_weap_geagle_e::vf_133(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

void actor_weap_geagle_e::vf_128()
{
	sub_51500("shaders/particles/explo.shd");
	sub_51500("shaders/particles/bullet_casing.shd");
	sub_51500("shaders/particles/glopptest.shd");
	sub_51500("shaders/particles/smoke1.shd");
	sub_51500("shaders/particles/spark1.shd");
	sub_51500("scripts/explosions/decal1.sc");
	sub_51500("shaders/effects/geflash.shd");
	precache_sound("sounds/e01/weap/ric1.ogg", 1);
	precache_sound("sounds/e01/weap/ric2.ogg", 1);
	precache_sound("sounds/e01/weap/ge_attack1.ogg", 0);
	precache_sound("sounds/e01/weap/ge_attack2.ogg", 0);
	precache_sound("sounds/e01/weap/ge_attack3.ogg", 0);
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e01/weap/ge_reload.ogg", 0);
}
