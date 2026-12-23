// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_12aab0.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include <string.h>
#include "game/gen/monst_roachoid1_e.h"
#include "game/gen/monst_roachoid2_e.h"
#include "game/gen/monst_roachoid3_e.h"
#include "game/gen/monst_roachoidB_e.h"
#include "game/gen/spawner_entity_e.h"
#include "p3/p3_asm.h"
#include "p3/p3_system.h"

const char *classname_monst_roachoid1 = "monst_roachoid1";
const char *classname_monst_roachoid2 = "monst_roachoid2";
const char *classname_monst_roachoid3 = "monst_roachoid3";
const char *classname_monst_roachoidB = "monst_roachoidB";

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
	vec3_t target = player->mass.r_position;
	vec3_t here = mass.r_position;
	float dist = (target[2] - here[2]) * (target[2] - here[2]);
	dist += (target[0] - here[0]) * (target[0] - here[0]);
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

void class_12aab0::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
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
			glopp->min_speed = 1200.0f;
			glopp->max_speed = 1200.0f;
		} else {
			turn[0] = pitch + 45.0f;
			direction = direction.rotate_delta(turn);
			glopp->min_speed = 500.0f;
			glopp->max_speed = 500.0f;
		}
		cartes_2_ypr(&glopp->mass.c_rotation, direction);
		glopp->spread = 0.0f;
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

void class_12aab0::set_alpha(float alpha)
{
	if (death_type == 3) {
		class_12b838::set_alpha(alpha);
	} else {
		set_brightness(alpha);
	}
}

void monst_roachoid3_e::init()
{
	class_12aab0::init();
	ducked = false;
	duck_time = -1.0f;
}

void monst_roachoid3_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	float now = server->loc_time;
	if (ducked)
		duck_time = -1.0f;
	else if (duck_time != -1.0f && now > duck_time)
		ducked = true;
}

void monst_roachoid3_e::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	vec3_t target = player->mass.r_position;
	vec3_t here = mass.r_position;
	float dist = (target[2] - here[2]) * (target[2] - here[2]);
	dist += (target[0] - here[0]) * (target[0] - here[0]);
	if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 14;
		else
			state = 11;
	} else if (dist <= melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 15;
	} else {
		if (vf_181(&destination))
			vf_182(mass.r_position + direction * 50.0f);
		state = 6;
	}
}

void monst_roachoid3_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (anim == 11)
		damage = 0.0f;
	class_12b838::vf_102(type, damage, direction, source, owner);
}

void monst_roachoid3_e::vf_168()
{
	if (state != 11) {
		class_12b838::vf_168();
	} else {
		next_anim = 11;
	}
}

bool monst_roachoid3_e::vf_180()
{
	if (anim >= 10 && anim <= 12) {
		return false;
	} else {
		return class_12b838::vf_180();
	}
}

void monst_roachoid3_e::vf_199(int anim)
{
	switch (anim) {
	case 10:
		duck_time = (float)server->loc_time + 0.77f;
		break;
	case 12:
		ducked = false;
		class_12b838::vf_199(12);
	default:
		class_12b838::vf_199(anim);
		break;
	}
}

void monst_roachoid3_e::vf_201(int anim)
{
	switch (anim) {
	case 10:
		set_height_scale(0.35f);
		break;
	case 12:
		set_height_scale(1.0f);
		break;
	default:
		class_12b838::vf_201(anim);
		break;
	}
}

void monst_roachoid3_e::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &ducked, sizeof(ducked));
	if (duck_time != -1.0f) {
		float t = now;
		float time = duck_time - t;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &duck_time, sizeof(duck_time));
	}
	class_12b838::store_user_state(file);
}

void monst_roachoid3_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &ducked, 1);
	vfs_read(file, &duck_time, 4);
	class_12b838::restore_user_state(file);
}

void monst_roachoid3_e::vf_205()
{
	if (duck_time != -1.0f)
		duck_time += (float)server->loc_time;
	class_12b838::vf_205();
}

monst_roachoidB_e::monst_roachoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	glopp = 0;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_roachoidB_e::init()
{
	monst_roachoid3_e::init();
	to_right = false;
	left_spawner = 0;
	right_spawner = 0;
	ranged_dist = 600.0f;
}

monst_roachoidB_e::~monst_roachoidB_e()
{
}

void monst_roachoidB_e::destroy()
{
	class_12aab0::destroy();
}

void monst_roachoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}

void monst_roachoidB_e::c_handler()
{
	if (!left_spawner) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_left");
		left_spawner = (spawner_entity_e *)spawn_search_get();
		spawn_search_stop();
	}
	if (!right_spawner) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_right");
		right_spawner = (spawner_entity_e *)spawn_search_get();
		spawn_search_stop();
	}
	if (glopp) {
		sub_297a0();
	}
	monst_roachoid3_e::c_handler();
}

void monst_roachoidB_e::vf_151()
{
	if (vf_157()) {
		if (!vf_158(player->mass.r_position)) {
			flags.want_turn = true;
			return;
		}
		if ((anim < 24 || anim > 40) && (float)server->loc_time > next_attack_time)
			state = 14;
		else
			state = 3;
	} else {
		class_12b838::vf_151();
	}
}

void monst_roachoidB_e::vf_186()
{
	actor_proj_glopp_e *shot = sub_28b70();
	if (spit_sound) {
		snd_position(spit_sound, mass.r_position);
		snd_play(spit_sound);
	}
	if (!glopp && vf_157() && right_spawner && left_spawner) {
		glopp = shot;
		shot->refs++;
		glopp->held = true;
		glopp->model_scale.set(3.0f, 3.0f, 3.0f);
		glopp_time = server->loc_time;
		vec3_t right = right_spawner->get_world_pos();
		vec3_t left = left_spawner->get_world_pos();
		mass.axial.inverse.mult_vector(&right, right);
		mass.axial.inverse.mult_vector(&left, left);
		if (right[2] > left[2]) {
			to_right = true;
			glopp_to = right_spawner->get_world_pos();
		} else {
			to_right = false;
			glopp_to = left_spawner->get_world_pos();
		}
		glopp_from = glopp->get_world_pos();
		glopp_dist = glopp_to.dist(glopp_from);
	}
}

void monst_roachoidB_e::sub_297a0()
{
	float t = v_min(1.0f, ((float)server->loc_time - glopp_time) * 0.66f);
	vec3_t position;
	vec3_lerp(&position, &glopp_from, &glopp_to, t);
	position[1] += t_sin_r(t * 3.14159265f) * glopp_dist * 0.33f;
	glopp->sub_3e940(position);
	if (t >= 1.0f) {
		glopp->refs--;
		srv_kill(server, glopp);
		glopp = 0;
		if (to_right)
			right_spawner->sub_b5f70();
		else
			left_spawner->sub_b5f70();
	}
}

void monst_roachoidB_e::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	int none = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &to_right, sizeof(to_right));
	if (glopp)
		vfs_write(file, &glopp->uid, sizeof(glopp->uid));
	else
		vfs_write(file, &none, sizeof(none));
	vfs_write(file, &glopp_from, sizeof(glopp_from));
	vfs_write(file, &glopp_to, sizeof(glopp_to));
	float time = glopp_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &glopp_dist, sizeof(glopp_dist));
	monst_roachoid3_e::store_user_state(file);
}

void monst_roachoidB_e::restore_user_state(void *file)
{
	int version, glopp_uid;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &to_right, sizeof(to_right));
	vfs_read(file, &glopp_uid, sizeof(glopp_uid));
	if (glopp_uid != -1) {
		spawn_search("s=%d?u=%d", sid, glopp_uid);
		glopp = (actor_proj_glopp_e *)spawn_search_get();
		spawn_search_stop();
	} else {
		glopp = 0;
	}
	vfs_read(file, &glopp_from, sizeof(glopp_from));
	vfs_read(file, &glopp_to, sizeof(glopp_to));
	vfs_read(file, &glopp_time, sizeof(glopp_time));
	vfs_read(file, &glopp_dist, sizeof(glopp_dist));
	monst_roachoid3_e::restore_user_state(file);
}

void monst_roachoidB_e::vf_205()
{
	glopp_time += (float)server->loc_time;
	monst_roachoid3_e::vf_205();
}
