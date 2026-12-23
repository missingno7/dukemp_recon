// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_qr_acid_e.h"
#include "game/gen/actor_proj_qr_barrel_e.h"
#include "game/gen/camera_quake_e.h"
#include "game/gen/class_132820.h"
#include "game/gen/game_module_t.h"
#include "game/gen/juke_box_e_16add0.h"
#include "game/gen/mover_sub_train_car_e.h"
#include "game/gen/script_entity_e.h"
#include "game/gen/utility_track_e.h"
#include "game/game_state.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *classname_boss_queenroach = "boss_queenroach";


static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_queenroach_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

boss_queenroach_e::boss_queenroach_e()
{
	type_user |= 0x4000;
	def = 0;
	if (game_module->sub_e6d10(DEF_BOSSES))
		def = game_module->sub_e6d10(DEF_BOSSES)->find(get_default_name(), -1);
	vf_98(def->get_point("dimensions", -1));
	open_eyes.assign(PA_input);
	open_eyes.set_type(PT_logical);
	regp(&open_eyes, "open_eyes");
	run_2_death.assign(PA_input);
	run_2_death.set_type(PT_logical);
	regp(&run_2_death, "run_2_death");
	dead.assign(PA_output);
	dead.set_type(PT_logical);
	regp(&dead, "dead");
	start_derail.assign(PA_output);
	start_derail.set_type(PT_analog);
	regp(&start_derail, "start_derail");
	track = 0;
	field_1674 = 0;
	player = 0;
	barrel_script = 0;
	acid_script = 0;
	barrel_bone = 0;
	hr_hand_bone = 0;
	hl_hand_bone = 0;
	ll_hand_bone = 0;
	hl_shoulder_bone = 0;
	spit_bone = 0;
	barrel = 0;
	ambient_sound = 0;
	idle_sound[0] = 0;
	idle_sound[1] = 0;
	hiss_sound[0] = 0;
	hiss_sound[1] = 0;
	swipe_sound = 0;
	spit_sound = 0;
	pain_sound = 0;
	step_sound = 0;
	leap_swipe_sound = 0;
	lunge_sound = 0;
	swipe_hit_sound = 0;
	drops.init_mm(8, &game_module->mm);
}

boss_queenroach_e::~boss_queenroach_e()
{
	drops.remove_all();
}

// The linker folded this copy with boss_mechnukem_head_e::edit_draw (0x5a10).
int boss_queenroach_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &here = mass.r_position;
	points[point_count] += here;
	points[point_count + 1] = here;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff0000ff;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff0000ff);
	return command_count;
}

void boss_queenroach_e::init()
{
	finished = false;
	track_speed = 0.0f;
	track_dir.set(0.0f, 0.0f, 0.0f);
	track = 0;
	field_1674 = 0;
	track_time = 0.0f;
	track_point = 0;
	track_step = 1;
	start = mass.r_position;
	health = def->get_real("health", game_module->get_state()->difficulty);
	chase_health = def->get_real("chase_health", game_module->get_state()->difficulty);
	car1_health = def->get_real("car1_health", game_module->get_state()->difficulty);
	car2_health = def->get_real("car2_health", game_module->get_state()->difficulty);
	car3_health = def->get_real("car3_health", game_module->get_state()->difficulty);
	car4_health = def->get_real("car4_health", game_module->get_state()->difficulty);
	car1_lost = false;
	car2_lost = false;
	car3_lost = false;
	car4_lost = false;
	moving = false;
	fighting = false;
	max_health = health;
	health_part = 1.0f;
	vulnerable = false;
	state = QR_STATE_WAIT;
	touch_damage = def->get_real("touch_damage", game_module->get_state()->difficulty);
	swipe_damage = def->get_real("swipe_damage", game_module->get_state()->difficulty);
	spit_damage = def->get_real("spit_damage", game_module->get_state()->difficulty);
	attack_latency = def->get_real("attack_latency", game_module->get_state()->difficulty);
	swipe_time_high = def->get_real("swipe_coll_time_high", -1);
	swipe_time_low = def->get_real("swipe_coll_time_low", -1);
	swiped = false;
	barrel_spawn_time_h = def->get_real("barrel_spawn_time_h", -1);
	barrel_switch_time_h = def->get_real("barrel_switch_time_h", -1);
	barrel_release_time_h = def->get_real("barrel_release_time_h", -1);
	barrel_spawn_time_l = def->get_real("barrel_spawn_time_l", -1);
	barrel_switch_time_l = def->get_real("barrel_switch_time_l", -1);
	barrel_release_time_l = def->get_real("barrel_release_time_l", -1);
	barrel_damage = def->get_real("barrel_damage", game_module->get_state()->difficulty);
	barrel_spawned = false;
	barrel_switched = false;
	barrel_released = false;
	derail_duration = 7.5f;
	derail_end = 0.0f;
	spit_done = false;
	spit_time = def->get_real("acid_spit_time", -1);
	attack_start = 0.0f;
	next_attack = 0.0f;
	player = 0;
	near_range_squared = 418.33f * 418.33f;
	attacking = false;
	swiping = false;
	throwing = false;
	spitting = false;
	push_velocity.set(0.0f, 0.0f, 0.0f);
	swipe_from_high[0].set(0.0f, 70.0f, 450.0f);
	swipe_from_high[1].set(0.0f, 18.0f, 450.0f);
	swipe_from_low[0].set(0.0f, -250.0f, 400.0f);
	swipe_from_low[1].set(0.0f, -250.0f, 300.0f);
	swipe_from_low[2].set(0.0f, -250.0f, 200.0f);
	swipe_from_low[3].set(0.0f, -250.0f, 100.0f);
	swipe_to_high[0].set(0.0f, 70.0f, 0.0f);
	swipe_to_high[1].set(0.0f, 18.0f, 0.0f);
	swipe_to_low[0].set(0.0f, 0.0f, 0.0f);
	swipe_to_low[1].set(0.0f, 0.0f, 0.0f);
	swipe_to_low[2].set(0.0f, 0.0f, 0.0f);
	swipe_to_low[3].set(0.0f, 0.0f, 0.0f);
	barrel = 0;
	high_vel = def->get_point("high_vel", -1);
	high_off = def->get_point("high_off", -1);
	low_vel = def->get_point("low_vel", -1);
	low_off = def->get_point("low_off", -1);
	spit_off = def->get_point("spit_off", -1);
	runspit_off = def->get_point("runspit_off", -1);
	barrel_script = def->get_value("barrel_script", -1);
	acid_script = def->get_value("acid_script", -1);
	spit_bone = def->get_value("spit_bone", -1);
	barrel_bone = def->get_value("barrel_bone", -1);
	hr_hand_bone = def->get_value("hr_hand_bone", -1);
	hl_hand_bone = def->get_value("hl_hand_bone", -1);
	ll_hand_bone = def->get_value("ll_hand_bone", -1);
	hl_shoulder_bone = def->get_value("hl_shoulder_bone", -1);
	dying = false;
	last_track = false;
	bound_center.set(0.0f, 0.0f, 0.0f);
	derailing = false;
	drop_number = 0;
	dead_anim = false;
	started = false;
	gravity_disabled = true;
	mass.stop_matcher.deny_superset(0x100, 0, false);
	mass.coll_exact = true;
	exact_collision_enabled = true;
	actor_model_e::init();
	spit_bone_index = skmod_get_bone_index(model_inst, spit_bone);
	pelvis_bone_index = skmod_get_bone_index(model_inst, "Bip01 Pelvis");
	sound_near = def->get_real("sound_near_threshold", -1);
	sound_far = def->get_real("sound_far_threshold", -1);
	for (int i = 0; i < 2; i++) {
		idle_sound[i] = snd_new(def->get_value("sound_idle", i), 1, server);
		snd_distances(idle_sound[i], sound_near, sound_far);
		hiss_sound[i] = snd_new(def->get_value("sound_hiss", i), 1, server);
		snd_distances(hiss_sound[i], sound_near, sound_far);
	}
	ambient_sound = snd_new(def->get_value("sound_ambient", -1), 5, server);
	snd_distances(ambient_sound, sound_near, sound_far);
	swipe_sound = snd_new(def->get_value("sound_swipe", -1), 1, server);
	snd_distances(swipe_sound, 5000.0f, sound_far);
	spit_sound = snd_new(def->get_value("sound_spit", -1), 1, server);
	snd_distances(spit_sound, sound_near, sound_far);
	pain_sound = snd_new(def->get_value("sound_pain", -1), 1, server);
	snd_distances(pain_sound, 5000.0f, sound_far);
	step_sound = snd_new(def->get_value("sound_step", -1), 5, server);
	snd_distances(step_sound, 5000.0f, sound_far);
	leap_swipe_sound = snd_new(def->get_value("sound_leap_swipe", -1), 1, server);
	snd_distances(leap_swipe_sound, 5000.0f, sound_far);
	lunge_sound = snd_new(def->get_value("sound_lunge", -1), 1, server);
	snd_distances(lunge_sound, 5000.0f, sound_far);
	swipe_hit_sound = snd_new(def->get_value("sound_swipe_hit", -1), 1, server);
	snd_distances(swipe_hit_sound, 5000.0f, sound_far);
	// Load the models of the projectiles now.
	entity_t *acid = game_module->sub_e90e0(server, acid_script, 0);
	if (acid)
		srv_kill(server, acid);
	barrel = (actor_proj_qr_barrel_e *)game_module->sub_e90e0(server, barrel_script, "qr_barrel");
	if (barrel) {
		srv_kill(server, barrel);
		barrel = 0;
	}
}

void boss_queenroach_e::load_model()
{
	set_model_skin(def->get_value("model_path", -1), 0);
	if (model_inst) {
		int count = def->get_int("high_part", -1);
		for (int i = 0; i < count; i++) {
			if (strcmp(def->get_value("part_name", i), "") && !def->get_int("part_modl", i))
				skmod_set_shader_by_name(model_inst, def->get_value("skin_path", def->get_int("part_skin", i)), skmod_get_part_index(model_inst, def->get_value("part_name", i)));
		}
		def_pool_t *pool = def->get_children();
		for (int j = 0; j < QR_ANIM_COUNT; j++) {
			def_obj_t *anim_def = pool->find("anim", j);
			if (!anim_def->get_int("modl", -1))
				anims[j].model = model_inst;
			anims[j].data = skmod_load_animation(anim_def->get_value("anim", -1));
			anims[j].loops = anim_def->get_int("loop", -1) == -1 ? loop_forever : anim_def->get_int("loop", -1);
			anims[j].ease_in = anim_def->get_real("ease_in", -1);
			anims[j].ease_in_time = anim_def->get_real("ease_in_time", -1);
			anims[j].ease_out = anim_def->get_real("ease_out", -1);
			anims[j].ease_out_time = anim_def->get_real("ease_out_time", -1);
			anims[j].priority = anim_def->get_real("priority", -1);
			anims[j].speed = anim_def->get_real("speed", -1);
			anims[j].weight = anim_def->get_real("weight", -1);
			strcpy(anims[j].special, strlen(anim_def->get_value("special", -1)) > 64 ? "too long" : anim_def->get_value("special", -1));
		}
	}
}

void boss_queenroach_e::destroy()
{
	int i;
	for (i = 0; i < 2; i++) {
		if (idle_sound[i]) {
			snd_delete(idle_sound[i]);
			idle_sound[i] = 0;
		}
		if (hiss_sound[i]) {
			snd_delete(hiss_sound[i]);
			hiss_sound[i] = 0;
		}
	}
	if (ambient_sound) {
		snd_delete(ambient_sound);
		ambient_sound = 0;
	}
	if (swipe_sound) {
		snd_delete(swipe_sound);
		swipe_sound = 0;
	}
	if (spit_sound) {
		snd_delete(spit_sound);
		spit_sound = 0;
	}
	if (pain_sound) {
		snd_delete(pain_sound);
		pain_sound = 0;
	}
	if (step_sound) {
		snd_delete(step_sound);
		step_sound = 0;
	}
	if (leap_swipe_sound) {
		snd_delete(leap_swipe_sound);
		leap_swipe_sound = 0;
	}
	if (lunge_sound) {
		snd_delete(lunge_sound);
		lunge_sound = 0;
	}
	if (swipe_hit_sound) {
		snd_delete(swipe_hit_sound);
		swipe_hit_sound = 0;
	}
	for (i = 0; i < QR_ANIM_COUNT; i++) {
		if (anims[i].data)
			skmod_unload_animation(anims[i].data);
	}
	for (vptrlist_t::node_t *node = drops.get_first(); node; node = drops.get_next(node)) {
		boss_drop_t *drop = (boss_drop_t *)drops.get_ptr(node);
		drops.remove_pos(node);
		unregp(drop->picked_up);
		delete drop->picked_up;
		delete drop;
	}
	actor_model_e::destroy();
}

void boss_queenroach_e::s_handler()
{
	entity_t::s_handler();
	if (drops.get_count() > 0) {
		for (vptrlist_t::node_t *node = drops.get_first(); node; node = drops.get_next(node)) {
			boss_drop_t *drop = (boss_drop_t *)drops.get_ptr(node);
			if (drop->picked_up->value || (drop->end_time != 0.0f && (float)server->loc_time > drop->end_time)) {
				drops.remove_pos(node);
				if (!drop->picked_up->value)
					srv_kill(server, drop->object);
				unregp(drop->picked_up);
				delete drop->picked_up;
				delete drop;
			}
		}
	}
}

void boss_queenroach_e::c_handler()
{
	actor_mover_e::c_handler();
	if (open_eyes.changed && open_eyes.value) {
		open_eyes.changed = 0;
		skmod_set_shader_by_name(model_inst, "models/e04/monst/queenroach_head.shd", skmod_get_part_index(model_inst, "queen_head"));
	}
	if (field_a14)
		return;
	player = game_module->sub_e7060(server);
	if (!player)
		return;
	double elapsed = server->loc_tdelta;
	vf_131(elapsed);
	switch (state) {
	case QR_STATE_WAIT:
		if (started) {
			set_state(QR_STATE_CHASE, "track_queenroach");
			game_module->sub_e7d70();
			spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "juke_box2");
			juke_box_e_16add0 *juke_box = (juke_box_e_16add0 *)spawn_search_get();
			spawn_search_stop();
			if (juke_box)
				juke_box->active.send(sid, uid, 1);
		}
		break;
	case QR_STATE_CHASE:
		chase(elapsed);
		break;
	case QR_STATE_TRAIN:
		fight_on_train(elapsed);
		break;
	}
	mass.position_velocity[0] = 0.0f;
	mass.position_velocity[2] = 0.0f;
}

void boss_queenroach_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (health <= 0.0f)
		return;
	if (source->name[0] == 'q' && source->name[1] == 'r' && source->name[2] == '_')
		return;
	if (!vulnerable)
		return;
	health -= damage;
	if (!snd_playing(pain_sound))
		snd_play(pain_sound);
	snd_position(pain_sound, get_world_pos());
	if (state == QR_STATE_CHASE) {
		game_module->sub_e7f30((int)(health - chase_health));
		if (!anims[QR_ANIM_PAIN].active)
			start_anim(QR_ANIM_PAIN);
	} else if (state == QR_STATE_TRAIN) {
		game_module->sub_e7f30((int)health);
		if (!anims[QR_ANIM_RUN_PAIN].active && !collide_outside_bounds)
			start_anim(QR_ANIM_RUN_PAIN);
	}
	if (state == QR_STATE_CHASE && health < chase_health) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "boss_script2_cavein_escape");
		script_entity_e *script = (script_entity_e *)spawn_search_get();
		spawn_search_stop();
		if (script)
			script->sub_b40f0();
		vulnerable = false;
		game_module->sub_e7f10(0, 0, 0);
		health = chase_health - 0.001f;
		snd_stop(ambient_sound);
	} else if (state == QR_STATE_TRAIN) {
		if (!car1_lost && health < car1_health) {
			car1_lost = true;
			health = car1_health - 0.001f;
			game_module->sub_e7f30((int)health);
			car_name.set("train_engine_rear");
			start_derail.send(sid, uid, 1);
			derailing = true;
			vulnerable = false;
		} else if (!car2_lost && health < car2_health) {
			car2_lost = true;
			health = car2_health - 0.001f;
			game_module->sub_e7f30((int)health);
			car_name.set("train_car_3");
			start_derail.send(sid, uid, 2);
			derailing = true;
			vulnerable = false;
		} else if (!car3_lost && health < car3_health) {
			car3_lost = true;
			health = car3_health - 0.001f;
			game_module->sub_e7f30((int)health);
			car_name.set("train_car_2");
			start_derail.send(sid, uid, 3);
			derailing = true;
			vulnerable = false;
		} else if (!car4_lost && health < car4_health) {
			car4_lost = true;
			health = car4_health - 0.001f;
			game_module->sub_e7f30((int)health);
			car_name.set("train_car_1");
			start_derail.send(sid, uid, 4);
			derailing = true;
			vulnerable = false;
		} else if (health <= 0.0f) {
			health = 0.0f;
			spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "boss_script3_final_crash");
			script_entity_e *script = (script_entity_e *)spawn_search_get();
			spawn_search_stop();
			if (script)
				script->sub_b40f0();
			remove_drops();
			dying = true;
			dead_anim = true;
			game_module->sub_e7f10(0, 0, 0);
			vulnerable = false;
			derailing = true;
		}
	}
}

void boss_queenroach_e::touch(colldesc_t *desc)
{
	if (desc->entity == player)
		player->vf_102(2, touch_damage, track_dir, this, this);
	actor_mover_e::touch(desc);
}

void boss_queenroach_e::vf_131(double elapsed)
{
	if (state == QR_STATE_CHASE) {
		if (!anims[QR_ANIM_IDLE].active)
			start_anim(QR_ANIM_IDLE);
	} else if (state == QR_STATE_TRAIN) {
		if (anims[QR_ANIM_IDLE].active) {
			skmod_remove_anim(anims[QR_ANIM_IDLE].model, anims[QR_ANIM_IDLE].anim);
			anims[QR_ANIM_IDLE].active = false;
		}
		if (dead_anim) {
			if (!anims[QR_ANIM_DEATH].active) {
				skmod_remove_anim(anims[QR_ANIM_RUN].model, anims[QR_ANIM_RUN].anim);
				anims[QR_ANIM_RUN].active = false;
				start_anim(QR_ANIM_DEATH);
			}
		} else {
			if (!anims[QR_ANIM_RUN].active)
				start_anim(QR_ANIM_RUN);
		}
	}
	if (anims[QR_ANIM_PAIN].active && skmod_anim_finished(anims[QR_ANIM_PAIN].model, anims[QR_ANIM_PAIN].anim)) {
		skmod_remove_anim(anims[QR_ANIM_PAIN].model, anims[QR_ANIM_PAIN].anim);
		anims[QR_ANIM_PAIN].active = false;
	}
	if (anims[QR_ANIM_RUN_PAIN].active && skmod_anim_finished(anims[QR_ANIM_RUN_PAIN].model, anims[QR_ANIM_RUN_PAIN].anim)) {
		skmod_remove_anim(anims[QR_ANIM_RUN_PAIN].model, anims[QR_ANIM_RUN_PAIN].anim);
		anims[QR_ANIM_RUN_PAIN].active = false;
	}
	if (anims[QR_ANIM_LUNGE].active && skmod_anim_finished(anims[QR_ANIM_LUNGE].model, anims[QR_ANIM_LUNGE].anim)) {
		skmod_remove_anim(anims[QR_ANIM_LUNGE].model, anims[QR_ANIM_LUNGE].anim);
		anims[QR_ANIM_LUNGE].active = false;
	}
}

void boss_queenroach_e::chase(double elapsed)
{
	double now = server->loc_time;
	if (next_attack < now) {
		if (!attacking && !player->field_a14) {
			next_attack = (rand() & 1) + attack_latency + now;
			vec3_t to_player, side;
			to_player = player->get_world_pos() - get_world_pos();
			side = to_player;
			side[1] = 0.0f;
			float range = side.length_squared();
			vec3_normalize_fast(&to_player, to_player);
			ypr_2_cartes(&side, mass.c_rotation);
			vec3_cross(&side, side, get_world_pos());
			vec3_normalize_fast(&side, side);
			float dot = vec3_dot(side, to_player);
			if (range < near_range_squared) {
				if (dot > 0.0f) {
					if (rand() & 1)
						begin_spit();
					else
						begin_swipe(true);
				} else {
					begin_swipe(false);
				}
			} else {
				if (dot > 0.0f)
					begin_throw(true);
				else
					begin_throw(false);
			}
		}
	}
	if (attacking) {
		if (swiping)
			swipe();
		else if (throwing)
			throw_barrel();
		else if (spitting)
			spit();
	}
	if ((rand() & 31) == 31) {
		int i = rand() & 1;
		snd_position(idle_sound[i], get_world_pos());
		snd_play(idle_sound[i]);
	}
	snd_position(ambient_sound, get_world_pos());
}

void boss_queenroach_e::fight_on_train(double elapsed)
{
	if (finished)
		return;
	double now = server->loc_time;
	snd_position(step_sound, get_world_pos());
	if (fighting) {
		if (derailing && !anims[QR_ANIM_LEAP_SWIPE].active) {
			start_anim(QR_ANIM_DERAIL);
			derailing = false;
			moving = true;
			fighting = false;
			vulnerable = false;
			derail_end = (float)server->loc_time + derail_duration;
			player->field_ed4 = 2.0f;
			return;
		}
		if (next_attack < now) {
			if (!attacking) {
				next_attack = (rand() & 1) + attack_latency + now;
				vec3_t own = get_world_pos();
				vec3_t other = player->get_world_pos();
				float dz = own[2] - other[2];
				float dx = own[0] - other[0];
				if (dx * dx + dz * dz < near_range_squared)
					begin_leap_swipe();
				else
					begin_run_spit();
			}
		}
		if (attacking) {
			if (swiping)
				leap_swipe();
			if (spitting)
				run_spit();
		}
	} else if (dying) {
		if (moving) {
			if (!track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x61, &track_speed, &track_dir)) {
				moving = false;
				if (last_track) {
					if (snd_playing(step_sound))
						snd_stop(step_sound);
					game_module->sub_e7060(server)->sub_792f0(1, 0, 100, true, false);
					dead.send(sid, uid, 1);
					finished = true;
				} else {
					spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track->end_link_name);
					track = (utility_track_e *)spawn_search_get();
					spawn_search_stop();
					mass.r_position = track->route_point[0];
					mass.c_rotation = track->route_orient[0];
					set_transforms_dirty();
					track_point = 0;
					track_time = 0.0f;
					track_step = 1;
				}
			}
		} else if (run_2_death.changed && run_2_death.value) {
			run_2_death.changed = 0;
			moving = true;
			last_track = true;
		}
	} else if (moving) {
		if (!track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x61, &track_speed, &track_dir)) {
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track->end_link_name);
			track = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
			mass.r_position = track->route_point[0];
			mass.c_rotation = track->route_orient[0];
			set_transforms_dirty();
			track_point = 0;
			track_time = 0.0f;
			track_step = 1;
			moving = false;
			fighting = true;
			vulnerable = true;
			if (fabs(health - chase_health) < 1.0) {
				game_module->sub_e7f10((int)health, 0, 0);
				game_module->sub_e7f30((int)health);
			}
		}
		if (derail_end != 0.0f) {
			player->field_ed4 = 2.0f;
			if (derail_end < now) {
				derail_end = 0.0f;
				remove_drops();
				player->field_ed4 = 1.0f;
				start_anim(QR_ANIM_LUNGE);
				spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x10, car_name.get_text());
				mover_sub_train_car_e *car = (mover_sub_train_car_e *)spawn_search_get();
				spawn_search_stop();
				if (car)
					car->derail();
				snd_position(lunge_sound, get_world_pos());
				snd_play(lunge_sound);
			}
		}
		if (!snd_playing(step_sound))
			snd_play(step_sound);
	}
}

void boss_queenroach_e::begin_swipe(bool high)
{
	if (high) {
		start_anim(QR_ANIM_SWIPE_HIGH);
		swipe_time = swipe_time_high;
	} else {
		start_anim(QR_ANIM_SWIPE_LOW);
		swipe_time = swipe_time_low;
	}
	attacking = true;
	swiping = true;
	attack_start = server->loc_time;
	swiped = false;
	ypr_2_cartes(&push_velocity, mass.c_rotation);
	push_velocity *= 200.0f;
}

void boss_queenroach_e::swipe()
{
	if (!swiped && attack_start + swipe_time < (float)server->loc_time) {
		swiped = true;
		snd_position(swipe_sound, get_world_pos());
		snd_play(swipe_sound);
		int count = anims[QR_ANIM_SWIPE_HIGH].active ? 2 : 4;
		for (int i = 0; i < count; i++) {
			vec3_t from, to, hit;
			if (anims[QR_ANIM_SWIPE_HIGH].active) {
				from = swipe_from_high[i];
				to = swipe_to_high[i];
			} else {
				from = swipe_from_low[i];
				to = swipe_to_low[i];
			}
			mult_point_matrix(&from, &from, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			mult_point_matrix(&to, &to, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			if (player->ray_collide(from, to, &hit, 0, 0, 0)) {
				player->vf_102(1, swipe_damage, push_velocity, this, this);
				player->sub_7acb0(push_velocity, 400);
				snd_position(swipe_hit_sound, get_world_pos());
				snd_play(swipe_hit_sound);
				break;
			}
		}
	}
	if (anims[QR_ANIM_SWIPE_HIGH].active && skmod_anim_finished(anims[QR_ANIM_SWIPE_HIGH].model, anims[QR_ANIM_SWIPE_HIGH].anim)) {
		skmod_remove_anim(anims[QR_ANIM_SWIPE_HIGH].model, anims[QR_ANIM_SWIPE_HIGH].anim);
		anims[QR_ANIM_SWIPE_HIGH].active = false;
		attacking = false;
		swiping = false;
	}
	if (anims[QR_ANIM_SWIPE_LOW].active && skmod_anim_finished(anims[QR_ANIM_SWIPE_LOW].model, anims[QR_ANIM_SWIPE_LOW].anim)) {
		skmod_remove_anim(anims[QR_ANIM_SWIPE_LOW].model, anims[QR_ANIM_SWIPE_LOW].anim);
		anims[QR_ANIM_SWIPE_LOW].active = false;
		attacking = false;
		swiping = false;
	}
}

void boss_queenroach_e::begin_throw(bool high)
{
	if (high) {
		start_anim(QR_ANIM_THROW_HIGH);
		barrel_spawn_time = barrel_spawn_time_h;
		barrel_switch_time = barrel_switch_time_h;
		barrel_release_time = barrel_release_time_h;
	} else {
		start_anim(QR_ANIM_THROW_LOW);
		barrel_spawn_time = barrel_spawn_time_l;
		barrel_switch_time = barrel_switch_time_l;
		barrel_release_time = barrel_release_time_l;
	}
	attacking = true;
	throwing = true;
	attack_start = server->loc_time;
	barrel_spawned = false;
	barrel_switched = false;
	barrel_released = false;
	int i = rand() & 1;
	snd_position(hiss_sound[i], get_world_pos());
	snd_play(hiss_sound[i]);
}

void boss_queenroach_e::throw_barrel()
{
	if (!barrel_spawned) {
		if (attack_start + barrel_spawn_time < (float)server->loc_time) {
			barrel_spawned = true;
			barrel = (actor_proj_qr_barrel_e *)game_module->sub_e90e0(server, barrel_script, "qr_barrel");
			barrel->field_c44 = true;
			barrel->sub_39000(this, 10.0f, true, false);
			barrel->damage = barrel_damage;
			attach_actor("b_end01", barrel_bone, barrel);
		}
	} else if (!barrel_switched) {
		if (attack_start + barrel_switch_time < (float)server->loc_time) {
			barrel_switched = true;
			detach_actor(barrel);
			if (anims[QR_ANIM_THROW_LOW].active)
				attach_actor("hand_throw_close", barrel_bone, barrel);
			else
				attach_actor("hand_throw_far", barrel_bone, barrel);
		}
	} else if (!barrel_released) {
		if (attack_start + barrel_release_time < (float)server->loc_time) {
			barrel_released = true;
			detach_actor(barrel);
			vec3_t velocity = anims[QR_ANIM_THROW_LOW].active ? ((rand() & 1) ? vec3_t(0.0f, 0.0f, 0.0f) : vec3_t(0.0f, 100.0f, 0.0f)) + low_vel
				: high_vel - ((rand() & 1) ? vec3_t(0.0f, 0.0f, 0.0f) : vec3_t(0.0f, 200.0f, 0.0f));
			barrel->mass.r_position = anims[QR_ANIM_THROW_LOW].active ? low_off : high_off;
			mult_vector_matrix(&velocity, &velocity, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			mult_point_matrix(&barrel->mass.r_position, &barrel->mass.r_position, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			barrel->set_transforms_dirty();
			barrel->vf_134(velocity);
			barrel->field_c44 = false;
		}
	}
	if (anims[QR_ANIM_THROW_LOW].active && skmod_anim_finished(anims[QR_ANIM_THROW_LOW].model, anims[QR_ANIM_THROW_LOW].anim)) {
		skmod_remove_anim(anims[QR_ANIM_THROW_LOW].model, anims[QR_ANIM_THROW_LOW].anim);
		anims[QR_ANIM_THROW_LOW].active = false;
		attacking = false;
		throwing = false;
	}
	if (anims[QR_ANIM_THROW_HIGH].active && skmod_anim_finished(anims[QR_ANIM_THROW_HIGH].model, anims[QR_ANIM_THROW_HIGH].anim)) {
		skmod_remove_anim(anims[QR_ANIM_THROW_HIGH].model, anims[QR_ANIM_THROW_HIGH].anim);
		anims[QR_ANIM_THROW_HIGH].active = false;
		attacking = false;
		throwing = false;
	}
}

void boss_queenroach_e::begin_spit()
{
	start_anim(QR_ANIM_SPIT);
	attacking = true;
	spitting = true;
	spit_done = false;
	attack_start = server->loc_time;
}

void boss_queenroach_e::spit()
{
	if (!spit_done && attack_start + spit_time < get_time()) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction = direction.rotate_delta(vec3_t(45.0f, 0.0f, 0.0f));
		entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_qr_acid, "qr_acid");
		if (entity && (entity->type & 2) && (entity->type_user & 0x400)) {
			actor_proj_qr_acid_e *acid = (actor_proj_qr_acid_e *)entity;
			acid->mass.r_position = spit_off;
			mult_point_matrix(&acid->mass.r_position, &acid->mass.r_position, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			cartes_2_ypr(&acid->mass.c_rotation, direction);
			float range = sqrt_rgh(get_world_pos().dist_squared(player->get_world_pos())) + 20.0f;
			acid->min_speed = range;
			acid->spread = 0.0f;
			acid->max_speed = range;
			acid->queen = this;
			acid->init();
			acid->damage = spit_damage;
			acid->sub_39000(this, 10.0f, true, false);
		}
		snd_position(spit_sound, mass.r_position);
		snd_play(spit_sound);
		spit_done = true;
	}
	if (anims[QR_ANIM_SPIT].active && skmod_anim_finished(anims[QR_ANIM_SPIT].model, anims[QR_ANIM_SPIT].anim)) {
		skmod_remove_anim(anims[QR_ANIM_SPIT].model, anims[QR_ANIM_SPIT].anim);
		anims[QR_ANIM_SPIT].active = false;
		attacking = false;
		spitting = false;
	}
}

void boss_queenroach_e::begin_leap_swipe()
{
	start_anim(QR_ANIM_LEAP_SWIPE);
	attacking = true;
	swiping = true;
	attack_start = get_time();
	swiped = false;
	collide_outside_bounds = true;
	mass.bsphere.set(mass.dimensions * -3.0f, 0.0f);
	mass.bsphere.resize(mass.dimensions * 3.0f);
	mass.bsphere.expand();
	snd_position(leap_swipe_sound, get_world_pos());
	snd_play(leap_swipe_sound);
	snd_stop(step_sound);
	ypr_2_cartes(&push_velocity, mass.c_rotation);
	push_velocity *= 300.0f;
	camera_quake_e *quake = (camera_quake_e *)game_module->sub_e9120(game_module->get_game()->world, classname_camera_quake, 0);
	if (quake) {
		quake->level = 50;
		quake->ramp_time = 0.1f;
		quake->init();
		quake->vf_64();
	}
}

void boss_queenroach_e::leap_swipe()
{
	int i;
	vec3_t from, to, hit;
	if (attack_start + 0.5f < (float)server->loc_time) {
		for (i = 0; i < 3; i++) {
			from.set(0.0f, 70.0f + (15.0f * i), 500.0f);
			to.set(0.0f, 70.0f + (15.0f * i), 350.0f);
			mult_point_matrix(&from, &from, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			mult_point_matrix(&to, &to, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			if (player->ray_collide(from, to, &hit, 0, 0, 0)) {
				player->vf_102(1, swipe_damage, push_velocity, this, this);
				player->sub_7acb0(push_velocity, 550);
				break;
			}
		}
	}
	if (!swiped && attack_start + 1.5f < (float)server->loc_time) {
		swiped = true;
		snd_position(swipe_sound, get_world_pos());
		snd_play(swipe_sound);
		for (i = 0; i < 2; i++) {
			from = swipe_from_high[i];
			to = swipe_to_high[i];
			mult_point_matrix(&from, &from, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			mult_point_matrix(&to, &to, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			if (player->ray_collide(from, to, &hit, 0, 0, 0)) {
				player->vf_102(1, swipe_damage, push_velocity, this, this);
				player->sub_7acb0(push_velocity, 450);
				snd_position(swipe_hit_sound, get_world_pos());
				snd_play(swipe_hit_sound);
				break;
			}
		}
	}
	if (anims[QR_ANIM_LEAP_SWIPE].active && skmod_anim_finished(anims[QR_ANIM_LEAP_SWIPE].model, anims[QR_ANIM_LEAP_SWIPE].anim)) {
		skmod_remove_anim(anims[QR_ANIM_LEAP_SWIPE].model, anims[QR_ANIM_LEAP_SWIPE].anim);
		anims[QR_ANIM_LEAP_SWIPE].active = false;
		attacking = false;
		swiping = false;
		snd_play(step_sound);
		collide_outside_bounds = false;
		vf_98(mass.dimensions);
	}
}

void boss_queenroach_e::begin_run_spit()
{
	start_anim(QR_ANIM_RUN_SPIT);
	attacking = true;
	spitting = true;
	spit_done = false;
	attack_start = server->loc_time;
}

void boss_queenroach_e::run_spit()
{
	if (!spit_done && attack_start + spit_time < get_time()) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction = direction.rotate_delta(vec3_t(45.0f, 0.0f, 0.0f));
		entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_qr_acid, "qr_acid");
		if (entity && (entity->type & 2) && (entity->type_user & 0x400)) {
			actor_proj_qr_acid_e *acid = (actor_proj_qr_acid_e *)entity;
			acid->mass.r_position = runspit_off;
			mult_point_matrix(&acid->mass.r_position, &acid->mass.r_position, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			cartes_2_ypr(&acid->mass.c_rotation, direction);
			float range = sqrt_rgh(get_world_pos().dist_squared(player->get_world_pos())) - 100.0f;
			if (range > 900.0f)
				range -= 80.0f;
			acid->min_speed = range;
			acid->spread = 0.0f;
			acid->max_speed = range;
			acid->queen = this;
			acid->init();
			acid->damage = spit_damage;
			acid->sub_39000(this, 10.0f, true, false);
		}
		snd_position(spit_sound, mass.r_position);
		snd_play(spit_sound);
		spit_done = true;
	}
	if (anims[QR_ANIM_RUN_SPIT].active && skmod_anim_finished(anims[QR_ANIM_RUN_SPIT].model, anims[QR_ANIM_RUN_SPIT].anim)) {
		skmod_remove_anim(anims[QR_ANIM_RUN_SPIT].model, anims[QR_ANIM_RUN_SPIT].anim);
		anims[QR_ANIM_RUN_SPIT].active = false;
		attacking = false;
		spitting = false;
	}
}

void boss_queenroach_e::set_state(int new_state, const char *track_name)
{
	state = new_state;
	switch (state) {
	case QR_STATE_CHASE: {
		spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
		track = (utility_track_e *)spawn_search_get();
		spawn_search_stop();
		mass.r_position = track->route_point[0];
		vec3_t direction = track->route_point[1] - track->route_point[0];
		if (direction.length_squared() > 0.0001f)
			cartes_2_ypr(&mass.c_rotation, direction);
		else
			mass.c_rotation.set(0.0f, 0.0f, 0.0f);
		track_time = 0.0f;
		track_point = 0;
		set_transforms_dirty();
		vulnerable = true;
		game_module->sub_e7f10((int)(health - chase_health), 0, 0);
		game_module->sub_e7f30((int)(health - chase_health));
		set_height_scale(0.75f);
		snd_position(ambient_sound, get_world_pos());
		snd_play(ambient_sound);
		if (!started)
			started = true;
		break;
	}
	case QR_STATE_TRAIN: {
		vf_96();
		snd_position(step_sound, get_world_pos());
		snd_play(step_sound);
		spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
		track = (utility_track_e *)spawn_search_get();
		spawn_search_stop();
		mass.r_position = track->route_point[0];
		vec3_t direction = track->route_point[1] - track->route_point[0];
		if (direction.length_squared() > 0.0001f)
			cartes_2_ypr(&mass.c_rotation, direction);
		else
			mass.c_rotation.set(0.0f, 0.0f, 0.0f);
		track_point = 0;
		track_time = 0.0f;
		track_step = 1;
		set_transforms_dirty();
		next_attack = 0.0f;
		attacking = false;
		swiping = false;
		spitting = false;
		throwing = false;
		spit_time = def->get_real("acid_run_spit_time", -1);
		swipe_from_high[0].set(0.0f, 75.0f, 800.0f);
		swipe_from_high[1].set(0.0f, 50.0f, 800.0f);
		swipe_to_high[0].set(0.0f, 75.0f, 350.0f);
		swipe_to_high[1].set(0.0f, 50.0f, 350.0f);
		near_range_squared = 793.7f * 793.7f;
		moving = true;
		set_height_scale(0.5f);
		break;
	}
	}
}

void boss_queenroach_e::vf_95()
{
	actor_mover_e::vf_95();
	for (int i = 0; i < QR_ANIM_COUNT; i++) {
		if (anims[i].active) {
			skmod_remove_anim(anims[i].model, anims[i].anim);
			anims[i].active = false;
		}
	}
}

void boss_queenroach_e::vf_96()
{
	actor_mover_e::vf_96();
}

void boss_queenroach_e::draw(const vec3_t &camera)
{
	float radius = mass.bsphere.radius;
	if (state != QR_STATE_WAIT)
		mass.bsphere.radius *= 10.0f;
	actor_model_e::draw(camera);
	mass.bsphere.radius = radius;
	if (!model_enabled) {
		model_enabled = true;
		skmod_set_model_enabled(model_inst, true);
		for (int i = 0; i < attachment_count; i++)
			skmod_set_model_enabled(attachments[i], model_enabled);
	}
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type(PM_FRUSTUM);
		if (swiping && swiped) {
			int count = anims[QR_ANIM_SWIPE_HIGH].active || anims[QR_ANIM_LEAP_SWIPE].active ? 2 : 4;
			for (int i = 0; i < count; i++) {
				vec3_t from, to;
				if (anims[QR_ANIM_SWIPE_HIGH].active || anims[QR_ANIM_LEAP_SWIPE].active) {
					from = swipe_from_high[i];
					to = swipe_to_high[i];
				} else {
					from = swipe_from_low[i];
					to = swipe_to_low[i];
				}
				mult_point_matrix(&from, &from, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				mult_point_matrix(&to, &to, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				rend_line_plain(0xffffff, from, to);
			}
		}
	}
}

vec3_t boss_queenroach_e::vf_94(float *radius)
{
	if (collide_outside_bounds) {
		*radius = mass.dimensions[0];
		if (*radius < mass.dimensions[1])
			*radius = mass.dimensions[1];
		if (*radius < mass.dimensions[2])
			*radius = mass.dimensions[2];
		get_bone_world_pos(&bound_center, pelvis_bone_index);
		return bound_center;
	}
	*radius = mass.bsphere.radius;
	return get_world_pos();
}

void boss_queenroach_e::drop_ammo(vec3_t position, float duration)
{
	class_132820 *ammo = (class_132820 *)srv_spawn_script(server, "scripts/pwrup/sglopp.sc", 0);
	if (ammo) {
		ammo->mass.r_position = position;
		if (ammo->type_user & 0x10)
			ammo->field_b38 = mass.r_position;
		if (ammo->type_user & 4) {
			ammo->apply_acceleration(vec3_t(0.0f, 100.0f, 0.0f));
			ammo->gravity_disabled = false;
			ammo->mass.steady = false;
		}
		sprintf(ammo->name, "qr_drp-%s", ammo->get_classname());
		ammo->set_transforms_dirty();
		boss_drop_t *drop = new boss_drop_t;
		drop->picked_up = new pin_t;
		drop->object = ammo;
		drop->end_time = duration != 0.0f ? (float)server->loc_time + duration : 0.0f;
		drop->picked_up->assign(PA_input);
		drop->picked_up->set_type(PT_logical);
		char pin_name[140];
		sprintf(pin_name, "ammo_picked_up%i", drop_number++);
		regp(drop->picked_up, pin_name);
		sprintf(pin_name, "%s.%s", name, drop->picked_up->name);
		((class_132820 *)drop->object)->picked_up_pin.connect(pin_name);
		drop->picked_up->reset();
		drops.append(drop);
		if (drops.get_count() > 3) {
			drop = (boss_drop_t *)drops.remove_first();
			srv_kill(server, drop->object);
			unregp(drop->picked_up);
			delete drop->picked_up;
			delete drop;
		}
	}
}

void boss_queenroach_e::remove_drops()
{
	if (drops.get_count() > 0) {
		for (vptrlist_t::node_t *node = drops.get_first(); node; node = drops.get_next(node)) {
			boss_drop_t *drop = (boss_drop_t *)drops.get_ptr(node);
			if (drop) {
				drops.remove_pos(node);
				srv_kill(server, drop->object);
				unregp(drop->picked_up);
				delete drop->picked_up;
				delete drop;
			}
		}
	}
}

void boss_queenroach_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &started, sizeof(started));
}

void boss_queenroach_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &started, sizeof(started));
}
