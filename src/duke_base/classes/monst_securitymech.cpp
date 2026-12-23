// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_12b4d8.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/free_light_e.h"
#include "p3/p3_collide.h"
#include <stdlib.h>
#include "game/gen/monst_securitymech1_e.h"
#include "game/gen/monst_securitymech2_e.h"
#include "game/gen/monst_securitymech3_e.h"
#include "game/gen/actor_proj_smech_r_e.h"

const char *classname_monst_securitymech1 = "monst_securitymech1";
const char *classname_monst_securitymech2 = "monst_securitymech2";
const char *classname_monst_securitymech3 = "monst_securitymech3";

monst_anim_set_t class_12b4d8::anims;

class_12b4d8::class_12b4d8()
{
	field_bdc = 0;
	monst_type = 12;
	walk_step2 = 0.5f;
	run_step2 = 0.5f;
	turn_step2 = 0.2f;
	left_foot = true;
	charging = false;
	walk_step1 = 0.6f;
	run_step1 = 0.52f;
	turn_step1 = 0.3f;
	sub_2ac10(false);
	flags.can_hyper = true;
	flags.gun_light = true;
	advance_state = 0;
	alert_shown = false;
	ranged_dist = 600.0f;
	melee_dist = 1.0f;
	field_f14 = 1;
}

class_12b4d8::~class_12b4d8()
{
}

void class_12b4d8::init()
{
	class_12b838::init();
	gun_light->light->mass.distance = 100.0f;
	field_b60 = scale * 1.8f;
	sounds.voice[MSND_IDLE].set("sounds/e05/monst/securitymech_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_DEATH].set("sounds/e05/monst/securitymech_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_PAIN].set("sounds/e05/monst/securitymech_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_NOTICE].set("sounds/e05/monst/securitymech_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	if (model_inst) {
		set_part_skin(skmod_get_part_index(model_inst, "alert_fx"), "models/e05/monst/securitymech_fx.shd");
		if (get_classname() == classname_monst_securitymech1) {
			skmod_set_part_visible_by_name(model_inst, "chest", false);
			skmod_set_part_visible_by_name(model_inst, "gun_cover", false);
			skmod_set_part_visible_by_name(model_inst, "left_hip_armor", false);
			skmod_set_part_visible_by_name(model_inst, "left_leg_pump", false);
			skmod_set_part_visible_by_name(model_inst, "left_shin", false);
			skmod_set_part_visible_by_name(model_inst, "left_thigh", false);
			skmod_set_part_visible_by_name(model_inst, "power_box_guard", false);
			skmod_set_part_visible_by_name(model_inst, "right_hip_armor", false);
			skmod_set_part_visible_by_name(model_inst, "right_leg_pump", false);
			skmod_set_part_visible_by_name(model_inst, "right_shin", false);
			skmod_set_part_visible_by_name(model_inst, "right_thigh", false);
			skmod_set_part_visible_by_name(model_inst, "security_shield", false);
			skmod_set_part_visible_by_name(model_inst, "rocket", false);
		} else if (get_classname() == classname_monst_securitymech2) {
			skmod_set_part_visible_by_name(model_inst, "left_slide", false);
			skmod_set_part_visible_by_name(model_inst, "right_slide", false);
			skmod_set_part_visible_by_name(model_inst, "chest", false);
			skmod_set_part_visible_by_name(model_inst, "left_shin", false);
			skmod_set_part_visible_by_name(model_inst, "right_shin", false);
			skmod_set_part_visible_by_name(model_inst, "security_shield", false);
			skmod_set_part_visible_by_name(model_inst, "rocket", false);
		} else if (get_classname() == classname_monst_securitymech3) {
			skmod_set_part_visible_by_name(model_inst, "left_slide", false);
			skmod_set_part_visible_by_name(model_inst, "right_slide", false);
		}
	}
	walk_sound1 = snd_new("sounds/e05/monst/securitymech_walk01.ogg", 1, server);
	snd_distances(walk_sound1, 1000.0f, 3000.0f);
	walk_sound2 = snd_new("sounds/e05/monst/securitymech_walk02.ogg", 1, server);
	snd_distances(walk_sound2, 1000.0f, 3000.0f);
	walk_sound1b = snd_new("sounds/e05/monst/securitymech_walk01b.ogg", 1, server);
	snd_distances(walk_sound1b, 1000.0f, 3000.0f);
	walk_sound2b = snd_new("sounds/e05/monst/securitymech_walk02b.ogg", 1, server);
	snd_distances(walk_sound2b, 1000.0f, 3000.0f);
	fall_sound = snd_new("sounds/e05/monst/securitymech_fall.ogg", 1, server);
	snd_distances(fall_sound, 1000.0f, 3000.0f);
	attack_sound = snd_new("sounds/e05/monst/securitymech_attack.ogg", 1, server);
	snd_distances(attack_sound, 1000.0f, 3000.0f);
	flags.explodes = true;
	hyper_mode->smoke_radius = 30.0f;
	flags.face_attacker = false;
}

void class_12b4d8::destroy()
{
	if (walk_sound1) {
		snd_delete(walk_sound1);
		walk_sound1 = 0;
	}
	if (walk_sound2) {
		snd_delete(walk_sound2);
		walk_sound2 = 0;
	}
	if (walk_sound1b) {
		snd_delete(walk_sound1b);
		walk_sound1b = 0;
	}
	if (walk_sound2b) {
		snd_delete(walk_sound2b);
		walk_sound2b = 0;
	}
	if (fall_sound) {
		snd_delete(fall_sound);
		fall_sound = 0;
	}
	if (attack_sound) {
		snd_delete(attack_sound);
		attack_sound = 0;
	}
	class_12b838::destroy();
}

void class_12b4d8::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (hyper_mode)
		sub_34e30();
	if (walk_sound1) {
		float now = skmod_get_time();
		sub_2abd0(now);
	}
	if (flags.dead == true)
		return;
	if (walk_sound1 && walk_sound2 && walk_sound1b && walk_sound2b && fall_sound) {
		snd_position(walk_sound1, get_world_pos());
		snd_position(walk_sound2, get_world_pos());
		snd_position(walk_sound1b, get_world_pos());
		snd_position(walk_sound2b, get_world_pos());
		snd_position(fall_sound, get_world_pos());
	}
	switch (advance_state) {
	case 1:
		advance_time -= (float)server->loc_tdelta;
		if (advance_time <= 0.0f) {
			advance_time = (rand() % 30) * 0.1f + 1.0f;
			advance_state++;
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			vf_182(mass.r_position + direction * 50.0f);
			state = 6;
		}
		break;
	case 2:
		advance_time -= (float)server->loc_tdelta;
		if (advance_time <= 0.0f)
			advance_state = 0;
		break;
	}
	if (flags.alert && !alert_shown)
		set_part_skin(skmod_get_part_index(model_inst, "alert_fx"), "models/e05/monst/securitymech_fx2.shd");
	else if (!flags.alert && alert_shown)
		set_part_skin(skmod_get_part_index(model_inst, "alert_fx"), "models/e05/monst/securitymech_fx.shd");
	alert_shown = flags.alert;
}

void class_12b4d8::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	float dist = player->mass.r_position.dist(mass.r_position);
	if (!advance_state && dist < ranged_dist && dist > melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 14;
		else
			state = 3;
	} else if (dist <= melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 15;
	} else if (!advance_state) {
		if (vf_181(&destination))
			vf_182(mass.r_position + direction * 50.0f);
		state = 6;
	}
}

void class_12b4d8::vf_199(int anim)
{
	float delay;
	sub_2ac10(true);
	switch (anim) {
	case 14:
		sub_2ab60(0.0f, 0);
		left_foot = true;
		sub_2ab60(sub_35420(0.5f), 1);
		break;
	case 13:
		sub_2ab60(0.0f, 0);
		left_foot = true;
		sub_2ab60(sub_35420(turn_step2), 1);
		break;
	case 15:
	case 16:
		sub_2ab60(0.0f, 0);
		left_foot = true;
		break;
	case 17:
		sub_2ab60(0.6f, 2);
		sub_2ab60(0.1f, 0);
		left_foot = true;
		break;
	case 60:
	case 62:
		delay = sub_35420(1.0f / move_speed) * 0.2f;
		sub_2ab60(delay, 3);
		break;
	case 61:
	case 63:
		delay = sub_35420(1.0f / move_speed) * 0.45f;
		sub_2ab60(delay, 3);
		break;
	}
	class_12b838::vf_199(anim);
}

void class_12b4d8::vf_201(int anim)
{
	if (anim == 17) {
		vf_155();
		next_turn_time = server->loc_time;
		state = 13;
	}
	class_12b838::vf_201(anim);
}

void class_12b4d8::vf_101(int type, float damage, const damage_source_t *source)
{
	vec3_t local;
	mass.axial.inverse.mult_point(&local, source->pos);
	if (!source->blast && !(scale * 10.0f < local[1])) {
		sub_2ea30(20.0f, false);
		if (player) {
			vec3_t toward;
			toward = player->mass.r_position - mass.r_position;
			toward[1] = 0.0f;
			toward.normalize();
			toward += mass.r_position;
			if (flags.turn_clear && !vf_158(toward) && state != 13 && state != 12 && anim != 13 && anim != 14)
				state = 13;
		}
	} else {
		class_12b838::vf_102(type, damage, *(const vec3_t *)source, source->inflictor, source->attacker);
	}
}

void class_12b4d8::vf_104(entity_t *entity)
{
	if (entity == player)
		advance_state = 0;
}

void class_12b4d8::sub_2ab60(float delay, int type)
{
	int i = sub_2abb0();
	if (i != -1) {
		events[i].active = true;
		events[i].time = skmod_get_time() + delay;
		events[i].type = type;
	}
}

int class_12b4d8::sub_2abb0()
{
	for (int i = 0; i < 5; i++) {
		if (!events[i].active)
			return i;
	}
	return -1;
}

void class_12b4d8::sub_2abd0(float now)
{
	for (int i = 0; i < 5; i++) {
		if (events[i].active && !(now < events[i].time)) {
			events[i].active = false;
			sub_2ac80(events[i].type);
		}
	}
}

void class_12b4d8::sub_2ac10(bool keep_step)
{
	int i;
	if (keep_step == true) {
		float now = skmod_get_time();
		for (i = 0; i < 5; i++) {
			if (events[i].active) {
				switch (events[i].type) {
				case 1:
					if (events[i].time - now > 0.1f)
						events[i].active = false;
					break;
				default:
					events[i].active = false;
					break;
				}
			}
		}
	} else {
		for (i = 0; i < 5; i++)
			events[i].active = false;
	}
}

void class_12b4d8::sub_2ac80(int type)
{
	switch (type) {
	case 0:
		sub_2add0();
		break;
	case 1:
		if (left_foot)
			snd_play(walk_sound1);
		else
			snd_play(walk_sound2);
		break;
	case 2:
		{
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			direction = direction.rotate_delta(vec3_t(60.0f, 0.0f, 0.0f));
			apply_acceleration(direction * 500.0f);
			charging = true;
		}
		break;
	case 3:
		if (draw_enabled && fall_sound)
			snd_play(fall_sound);
		break;
	}
}

static __inline void play_step(class_12b4d8 *mech)
{
	if (mech->left_foot)
		snd_play(mech->walk_sound1b);
	else
		snd_play(mech->walk_sound2b);
	mech->left_foot = !mech->left_foot;
	if (mech->hyper_mode->active == true) {
		snd_rate(mech->walk_sound1b, 1.5f);
		snd_rate(mech->walk_sound2b, 1.5f);
	}
}
void class_12b4d8::sub_2add0()
{
	float delay;
	switch (anim) {
	case 15:
		play_step(this);
		delay = sub_35420(1.0f / move_speed) * walk_step1;
		sub_2ab60(delay, 0);
		delay = sub_35420(1.0f / move_speed) * walk_step2;
		sub_2ab60(delay, 1);
		break;
	case 16:
		play_step(this);
		delay = sub_35420(1.0f / move_speed) * run_step1;
		sub_2ab60(delay, 0);
		delay = sub_35420(1.0f / move_speed) * run_step2;
		sub_2ab60(delay, 1);
		break;
	case 13:
		play_step(this);
		delay = sub_35420(turn_step1);
		sub_2ab60(delay, 0);
		delay = sub_35420(turn_step2);
		sub_2ab60(delay, 1);
		break;
	case 17:
		play_step(this);
		break;
	}
}

void class_12b4d8::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += eye_height - 6.0f;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->sub_39000(this, 0.2f, true, false);
		bullet->vf_131("clip_to_frustrum", 0.0f);
		bullet->sub_39980(this);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 100.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
		if (attack_sound) {
			snd_position(attack_sound, mass.r_position);
			snd_play(attack_sound);
		}
	}
	if (!advance_state) {
		advance_state = 1;
		advance_time = 1.0f;
	}
}

void class_12b4d8::vf_188()
{
	draw_enabled = false;
	entity_t *explosion = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explosion) {
		explosion->set_value("explosion_type", "1");
		explosion->set_value("damage_amount", "40");
		explosion->init();
		((object_e *)explosion)->mass.r_position = mass.r_position;
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		debris->sub_655b0("robot");
		debris->sub_65780("force_multiplier", 3.0f);
		debris->sub_65780("amount_min", 50.0f);
		debris->sub_65780("amount_max", 50.0f);
		debris->sub_65780("scale_min", 0.8f);
		debris->sub_65780("scale_max", 2.0f);
		debris->sub_65780("flare_deg", 180.0f);
		debris->mass.r_position = mass.r_position;
		debris->init();
	}
	field_b80 = 1;
}

void class_12b4d8::touch(colldesc_t *desc)
{
	class_12b838::touch(desc);
	if (charging && !(desc->entity->type & 2)) {
		snd_play(walk_sound1);
		charging = false;
		state = 13;
	}
}

void class_12b4d8::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
	sub_34e70(camera);
}

void class_12b4d8::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
}

void class_12b4d8::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &left_foot, sizeof(left_foot));
	vfs_write(file, &charging, sizeof(charging));
	vfs_write(file, &alert_shown, sizeof(alert_shown));
	vfs_write(file, events, sizeof(events));
	vfs_write(file, &advance_time, sizeof(advance_time));
	vfs_write(file, &advance_state, sizeof(advance_state));
	class_12b838::store_user_state(file);
}

void class_12b4d8::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &left_foot, sizeof(left_foot));
	vfs_read(file, &charging, sizeof(charging));
	vfs_read(file, &alert_shown, sizeof(alert_shown));
	vfs_read(file, events, sizeof(events));
	vfs_read(file, &advance_time, sizeof(advance_time));
	vfs_read(file, &advance_state, sizeof(advance_state));
	class_12b838::restore_user_state(file);
}

void monst_securitymech1_e::init()
{
	class_12b4d8::init();
	field_f14 = 1;
}

void monst_securitymech2_e::init()
{
	class_12b4d8::init();
	field_f14 = 2;
	burst_delay = 0.05f;
	shots = 3;
}

void monst_securitymech2_e::vf_186()
{
	class_12b4d8::vf_186();
	shots--;
	if (shots > 0) {
		flags.idle_pending = true;
		idle_time = (float)server->loc_time + burst_delay;
		advance_state = 0;
		advance_time = 0.0f;
	} else {
		shots = 3;
		flags.idle_pending = false;
		idle_time = 0.0f;
	}
}

void monst_securitymech2_e::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, 4);
	vfs_write(file, &shots, 4);
	class_12b4d8::store_user_state(file);
}

void monst_securitymech2_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &shots, 4);
	class_12b4d8::restore_user_state(file);
}

void monst_securitymech3_e::init()
{
	class_12b4d8::init();
	gun_rate = attack_rate;
	rocket_rate = attack_rate + 3.0f;
	field_f14 = 3;
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r.sc", "smech_r"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r"));
}

void monst_securitymech3_e::vf_186()
{
	if (player && get_world_pos().dist_squared(player->get_world_pos()) < 300.0f * 300.0f) {
		class_12b4d8::vf_186();
		attack_rate = gun_rate;
		return;
	}
	for (int i = 0; i < 3; i++) {
		actor_proj_smech_r_e *rocket;
		if (i == 0)
			rocket = (actor_proj_smech_r_e *)srv_spawn_script(server, "scripts/proj/proj_smech_r.sc", "smech_r");
		else
			rocket = (actor_proj_smech_r_e *)srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r");
		if (rocket) {
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			rocket->spiral_angle = i * 120.0f;
			rocket->damage = 5.0f;
			mass.axial.matrix.mult_point(&rocket->mass.r_position, rocket->mass.r_position);
			rocket->path_position = get_world_pos();
			rocket->apply_acceleration(direction * 800.0f);
			rocket->sub_39000(this, 5.0f, true, false);
			rocket->sub_39980(this);
			attack_rate = rocket_rate;
		}
	}
}
