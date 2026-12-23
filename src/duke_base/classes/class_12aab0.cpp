// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_12aab0.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include <string.h>

extern const char *classname_monst_roachoid2;

monst_anim_set_t class_12aab0::anims;

class_12aab0::class_12aab0()
{
	flags.bit_14 = true;
	flags.can_morph = true;
	field_bdc = 0;
	monst_type = 8;
	ranged_dist = 400.0f;
}

class_12aab0::~class_12aab0()
{
}

void class_12aab0::init()
{
	class_12b838::init();
	hiss_sound1 = snd_new("sounds/e03/monst/roachoid_hiss01.ogg", 1, server);
	hiss_sound2 = snd_new("sounds/e03/monst/roachoid_hiss02.ogg", 1, server);
	spit_sound = snd_new("sounds/e03/monst/roachoid_spit.ogg", 1, server);
	if (spit_sound)
		snd_distances(spit_sound, 500.0f, 1500.0f);
	sounds.voice[MSND_IDLE].set("sounds/e03/monst/roachoid_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_PAIN].set("sounds/e03/monst/roachoid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e03/monst/roachoid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e03/monst/roachoid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	if (model_inst) {
		if (attachment_count > 0) {
			if (get_classname() == classname_monst_roachoid2) {
				skmod_set_part_visible_by_name(attachments[0], "armor_teeth", false);
				skmod_set_part_visible_by_name(attachments[0], "armor_back", false);
			}
		} else {
			skmod_set_part_visible_by_name(model_inst, "wing", false);
		}
	}
	idle_delay = 0.367f;
	field_bb4 = 0.0f;
	melee_hit_delay = 0.44f;
	melee_sound_delay = 0.44f;
	flags.punch_flash = true;
	punch_flash_pos.set(0.0f, 0.0f, 30.0f);
	entity_t *glopp = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
	if (glopp) {
		glopp->init();
		srv_kill(server, glopp);
	}
}

void class_12aab0::destroy()
{
	if (hiss_sound1) {
		snd_delete(hiss_sound1);
		hiss_sound1 = 0;
	}
	if (hiss_sound2) {
		snd_delete(hiss_sound2);
		hiss_sound2 = 0;
	}
	if (spit_sound) {
		snd_delete(spit_sound);
		spit_sound = 0;
	}
	class_12b838::destroy();
}

void class_12aab0::vf_144()
{
	class_12b838::vf_144();
	mass.coll_matcher.deny_superset(2, 0x10000000, false);
	mass.stop_matcher.deny_superset(2, 0x10000000, false);
}

void class_12aab0::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	vec3_t v1 = player->mass.r_position;
	vec3_t v2 = mass.r_position;
	float dist = (v1[2] - v2[2]) * (v1[2] - v2[2]);
	dist += (v1[0] - v2[0]) * (v1[0] - v2[0]);
	if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 14;
		else
			state = 3;
	} else if (dist <= melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 15;
		else
			state = 3;
	} else {
		if (vf_181(&destination))
			vf_182(mass.r_position + direction * 50.0f);
		state = 6;
	}
}

void class_12aab0::vf_192(bool a1, bool a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (hiss_sound1) {
		if (snd_playing(hiss_sound1)) {
			snd_stop(hiss_sound1);
		}
	}
	if (hiss_sound2) {
		if (snd_playing(hiss_sound2)) {
			snd_stop(hiss_sound2);
		}
	}
	if (spit_sound) {
		if (snd_playing(spit_sound)) {
			snd_stop(spit_sound);
		}
	}
}

actor_proj_glopp_e *class_12aab0::sub_28b70()
{
	float pitch = 0.0f;
	bool straight = false;
	vec3_t direction;
	if (player) {
		const vec3_t &from = get_world_pos();
		const vec3_t &to = player->get_world_pos();
		direction = to - from;
		direction[1] = 0.0f;
		mass.axial.inverse.mult_vector(&direction, direction);
		if (direction[2] > 0.001f) {
			float dist = direction.length_squared();
			if (dist < 150.0f * 150.0f)
				pitch = -35.0f;
			else if (dist < 400.0f * 400.0f)
				{
				float part = dist * 6.2e-6f;
				pitch = part * 35.0f - 35.0f;
			}
			else if (flags.boss)
				straight = true;
		}
	}
	entity_t *spawned = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
	actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)spawned;
	if (spawned && (spawned->type & 2) && (spawned->type_user & 0x400)) {
		glopp->mass.r_position = get_world_pos();
		ypr_2_cartes(&direction, mass.c_rotation);
		vec3_t turn;
		turn[1] = turn[2] = 0.0f;
		if (straight) {
			turn[0] = 8.0f;
			direction = direction.rotate_delta(turn);
			glopp->field_c38 = 1200.0f;
			glopp->field_c3c = 1200.0f;
		} else {
			turn[0] = pitch + 45.0f;
			direction = direction.rotate_delta(turn);
			glopp->field_c38 = 500.0f;
			glopp->field_c3c = 500.0f;
		}
		cartes_2_ypr(&glopp->mass.c_rotation, direction);
		glopp->field_c34 = 0.0f;
		strcpy(glopp->name, "roachoid_shot");
		glopp->init();
		glopp->damage = damage_ranged;
		glopp->sub_39000(this, 10.0f, true, false);
	}
	return glopp;
}

void class_12aab0::vf_186()
{
	update_transforms();
	sub_28b70();
	if (spit_sound) {
		snd_position(spit_sound, mass.r_position);
		snd_play(spit_sound);
	}
}

void class_12aab0::set_alpha(float a1)
{
	if (death_type == 3) {
		class_12b838::set_alpha(a1);
	} else {
		set_brightness(a1);
	}
}
