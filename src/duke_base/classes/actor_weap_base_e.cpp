// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_base_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_base = "actor_weap_base";

actor_weap_base_e::actor_weap_base_e()
{
	dryfire = 0;
	fire = false;
	smoke = 0;
	proj_damage = 5.0f;
	fire_delay = 0.1f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	attack_anim = 0;
	field_c48 = 1;
	field_c4c = 2;
	field_c50 = 3;
	field_c54 = 4;
	field_c58 = 5;
	field_c5c = 6;
	field_c60 = 7;
	idle_kind = -1;
}

actor_weap_base_e::~actor_weap_base_e()
{
}

void actor_weap_base_e::destroy()
{
	class_131598::destroy();
	sounds.release();
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	weapon_anims.release();
}

void actor_weap_base_e::vf_140(const char *key, def_obj_t *def)
{
	class_131598::vf_140(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("launch_offset", key) == 0) {
		launch_offset = def->get_point(key, -1);
	} else if (strcmp("launch_dir_offset", key) == 0) {
		launch_dir_offset = def->get_real(key, -1);
	} else if (strcmp("smoke_offset", key) == 0) {
		smoke_offset = def->get_point(key, -1);
	} else if (strcmp("smoke_dir_offset", key) == 0) {
		smoke_dir_offset = def->get_real(key, -1);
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

void actor_weap_base_e::init()
{
	class_131598::init();
	if (snd_new)
		dryfire = snd_new("sounds/e01/weap/ge_dryfire.ogg", 0, (entity_proc_t *)-1);
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "arifle_anims");
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "smokedebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			smoke = (actor_debris_e *)child;
			smoke->sub_65780("force_multiplier", 1.0f);
			smoke->sub_65780("amount_min", 1.0f);
			smoke->sub_65780("amount_max", 1.0f);
			smoke->sub_65780("scale_min", 2.0f);
			smoke->sub_65780("scale_max", 2.0f);
			smoke->sub_65780("flare_deg", 10.0f);
			break;
		}
	}
	sub_51110("base_desc");
}

void actor_weap_base_e::c_handler()
{
	static float last_time;
	static int frames;
	static int frames_per_second;

	class_131598::c_handler();
	if (owner) {
		sub_587f0();
		sub_550a0();
		sub_53c30();
		fire_delay = 0.01f;
		frames++;
		float time = server->loc_time;
		float delta = time - last_time;
		if (delta >= 1.0f) {
			last_time = time;
			frames_per_second = (1.0f / delta) * frames;
			frames = 0;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_base_e::sub_587f0()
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

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_base_e::sub_550a0()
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

void actor_weap_base_e::pre_draw()
{
	entity_t::pre_draw();
	sub_53d00();
	if (fire == true) {
		fire = false;
		sub_53f00();
	}
}

void actor_weap_base_e::sub_53c30()
{
	if (pose.ladder == true) {
		int variant;
		int kind;
		if (pose.ladder_back == true) {
			variant = field_c60;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = field_c50;
			kind = 0;
		} else {
			variant = field_c58;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind == idle_kind) {
					if (anim_done == true)
						vf_138();
				} else {
					vf_135(WPS_ATTACKING, variant);
				}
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

void actor_weap_base_e::sub_53d00()
{
	now = get_time();
	float delta = now - last_shot;
	if ((state == WPS_IDLE || delta > fire_delay) && command & WPF_FIRE) {
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = field_c5c;
			else if (pose.ladder_left == true)
				variant = field_c4c;
			else
				variant = field_c54;
		} else if (pose.up == true) {
			variant = field_c48;
		}
		if (vf_135(WPS_ATTACKING, variant)) {
			status |= WPF_FIRE;
			last_shot = now;
			state = WPS_ATTACKING;
			if (owner->type & 2 && owner->type_user & 0x10)
				((class_137378 *)owner)->vf_137(weapon_ammo[weapon], 1);
			fire = true;
		}
	} else if (state == WPS_ATTACKING && anim_done == true) {
		if (delta > idle_delay || !(command & WPF_DRAWN)) {
			if (!pose.ladder)
				vf_139(0.1f, true);
			state = WPS_IDLE;
		} else {
			vf_138();
		}
	}
}

void actor_weap_base_e::vf_133(vec3_t *out, const vec3_t &offset)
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

void actor_weap_base_e::sub_53f00()
{
	vec3_t pos, dir;

	vf_133(&pos, launch_offset);
	vf_132(&dir);
	entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_base, 0);
	if (entity) {
		entity->init();
		if (entity->type & 2 && entity->type_user & 0x400) {
			class_12d858 *projectile = (class_12d858 *)entity;
			vec3_t up;
			up[0] = 0.0f;
			up[1] = 0.0f;
			up[2] = 1.0f;
			vec3_t rotation;
			rotation = vec3_t(0.0f, 0.0f, rand() % 360);
			vec3_t velocity;

			up.rotate(rotation);
			cartes_2_ypr(&rotation, dir);
			up.rotate(rotation);
			projectile->mass.r_position = pos + dir * launch_dir_offset;
			sub_516b0(&velocity);
			velocity[1] = 0.0f;
			dir = dir.rotate_delta(vec3_t(-5.0f, 0.0f, 0.0f));
			float spread = 5 - rand() % 10;
			dir = dir.rotate_delta(vec3_t(spread, 0.0f, 0.0f));
			velocity += dir * (600.0f - rand() % 300);
			projectile->apply_acceleration(velocity);
			projectile->sub_39000((entity_t *)owner, 0.2f, true, false);
			if (game_module->state->stats.power[2] > 0.0f)
				projectile->vf_131("proj_damage", proj_damage * power_scale);
			else
				projectile->vf_131("proj_damage", proj_damage);
			projectile->sub_39980((class_137000 *)sub_510f0());
		}
	}
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		vf_132(&dir);
		vf_133(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
}

void actor_weap_base_e::draw(const vec3_t &camera)
{
	class_131598::draw(camera);
}

void actor_weap_base_e::vf_128()
{
}
