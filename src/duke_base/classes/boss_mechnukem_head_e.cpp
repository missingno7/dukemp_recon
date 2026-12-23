// Names: see the header.
#include <stddef.h>
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/boss_types.h"
#include "game/effects.h"
#include "game/model_effect.h"
#include "game/state_dirs.h"
#include "game/gen/boss_mechnukem_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_mduke_ray_e.h"
#include "game/gen/area_damage_e.h"
#include "game/gen/class_12d858.h"
#include "game/gen/game_module_t.h"
#include "game/gen/jet_exhaust_e.h"
#include "game/gen/mover_elect_e.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/boss_mechnukem_head_e.h"

const char *classname_boss_mechnukem_head = "boss_mechnukem_head";

// Names of the following objects are ours.
static const char *head_bone = "head_attach";
static const char *anim_files[6] = {
	"models/e08/monst/mechnukem_head_bjaw_open.grn",
	"models/e08/monst/mechnukem_head_bjaw_close.grn",
	"models/e08/monst/mechnukem_head_face_open.grn",
	"models/e08/monst/mechnukem_head_forehead_open.grn",
	"models/e08/monst/mechnukem_head_face_close.grn",
	"models/e08/monst/mechnukem_head_forehead_close.grn",
};
static const char *torpedo_voice_files[2] = { "sounds/e08/voice/mx_dodgethis.ogg", "sounds/e08/voice/mx_takethat.ogg" };

static const double FOREVER = FLT_MAX;
static const float move_speed = 50.0f;
static const float goal_height = 150.0f;
static const float goal_distance = 200.0f;
static const float hover_height = 200.0f;
static const float rocket_interval = 4.0f;
static const float special_interval = 25.0f;

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_head_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(boss_mechnukem_head_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };

boss_mechnukem_head_e::boss_mechnukem_head_e()
{
	type_user |= 0x1000000;
	strcpy(name, classname_boss_mechnukem_head);
	if (game_module->sub_e6d10(DEF_BOSSES))
		def = game_module->sub_e6d10(DEF_BOSSES)->find(classname_boss_mechnukem_head, -1);
	CHECK_DEF();
	sounds.init_mm(16, &game_module->mm);
	memset(channels, 0, sizeof(channels));
	start.assign(PA_input);
	start.set_type(PT_logical);
	regp(&start, "start");
	start_final_trans.assign(PA_output);
	start_final_trans.set_type(PT_logical);
	regp(&start_final_trans, "start_final_trans");
	start_final.assign(PA_output);
	start_final.set_type(PT_logical);
	regp(&start_final, "start_final");
	dead.assign(PA_output);
	dead.set_type(PT_logical);
	regp(&dead, "dead");
	special_wanted.assign(PA_output);
	special_wanted.set_type(PT_logical);
	regp(&special_wanted, "special_wanted");
	special_finished.assign(PA_output);
	special_finished.set_type(PT_logical);
	regp(&special_finished, "special_finished");
	special_ready.assign(PA_input);
	special_ready.set_type(PT_logical);
	regp(&special_ready, "special_ready");
	cockpit_open.assign(PA_input);
	cockpit_open.set_type(PT_logical);
	regp(&cockpit_open, "cockpit_open");
	cockpit_close.assign(PA_input);
	cockpit_close.set_type(PT_logical);
	regp(&cockpit_close, "cockpit_close");
	charge_rays.assign(PA_input);
	charge_rays.set_type(PT_logical);
	regp(&charge_rays, "charge_rays");
	vf_98(def->get_anglepoint("dimensions", -1));
	gravity_disabled = true;
	field_a15 = true;
	attached = false;
	rocket_time = 0.0f;
	torpedo_time = 0.0f;
	link_time = 0.0f;
	move_time = 0.0f;
	state_time = 0.0f;
	torpedo_delay = 0.0f;
	unk_10a8 = 0;
	unk_10ac = 0;
	break_time = -1.0f;
	move_state = 0;
	link_health = 0.0f;
	ray_charge = 0.0f;
	lucky_shot = 0;
	torpedo_voices = 0;
	memset(effects, 0, sizeof(effects));
	memset(parts, 0, sizeof(parts));
	effect_count = 0;
	electrified = 0.0f;
	right_ray = 0;
	left_ray = 0;
	linked = 0;
	platform = 0;
	sway.set(0.0f, 0.0f, 0.0f);
	sway_rotation.set(0.0f, 0.0f, 0.0f);
	goal.set(0.0f, 0.0f, 0.0f);
	sway_scale = 0.0f;
	special_time = 0.0f;
	special_stage = 0;
	memset(&finger, 0, sizeof(finger));
	jets[0] = jets[1] = jets[2];
	have_pre_draw = true;
	torso = 0;
	target = 0;
	anim_data = 0;
	anims[1] = 0;
	anims[0] = 0;
	villain = 0;
	unk_1108 = 0;
	villain_taunt = 0;
	villain_idle = 0;
	villain_anim = 0;
	taunt_time = 0.0f;
	rocket_pending = false;
	electrified_sound = 0;
	last_owner = 0;
	cur_anim = -1;
}

boss_mechnukem_head_e::~boss_mechnukem_head_e()
{
}

inline void release(electric_finger_t *&p)
{
	if (p) {
		p->release();
		delete p;
	}
	p = 0;
}

void boss_mechnukem_head_e::init()
{
	int i;
	char text[256];
	actor_model_e::init();
	start_final_trans.send(sid, uid, start_final_trans.value);
	start_final.send(sid, uid, start_final.value);
	special_wanted.send(sid, uid, special_wanted.value);
	special_finished.send(sid, uid, special_finished.value);
	health = def->get_real("health", game_module->get_state()->difficulty);
	link_frequency = def->get_real("link_frequency", game_module->get_state()->difficulty);
	elect_frequency = def->get_real("elect_frequency", game_module->get_state()->difficulty);
	cancel_link = def->get_real("cancel_link", game_module->get_state()->difficulty);
	stage_health0 = def->get_real("stage_health0_", game_module->get_state()->difficulty);
	stage_health1 = def->get_real("stage_health1_", game_module->get_state()->difficulty);
	spawn_search("s=%d?t=%d?Y=%d", sid, 2, 0x800000);
	torso = (boss_mechnukem_e *)spawn_search_get();
	if (torso)
		torso->refs++;
	spawn_search_stop();
	for (i = 0; *def->get_value("sound", i); i++) {
		boss_sound_t *sound = (boss_sound_t *)mem_sys_alloc(sizeof(boss_sound_t));
		const char *value = def->get_value("sound", i);
		const char *file = strchr(value, ';') + 1;
		v_strncpy(text, value, sizeof(text));
		text[file - value - 1] = 0;
		sound->group = game_module->sub_e7720(text);
		sound->file = file;
		snd_delete(snd_new(file, 1, (entity_proc_t *)-1));
		sounds.append(sound);
	}
	electrified_sound = snd_new("sounds/e08/monst/md_electrified.ogg", 5, (entity_proc_t *)-1);
	lucky_shot = snd_new("sounds/e08/voice/mx_luckyshot.ogg", 0, (entity_proc_t *)-1);
	torpedo_voices = (snd_element_t **)mem_sys_alloc(2 * sizeof(snd_element_t *));
	// unsigned counters compared as signed numbers: the order of the squares in normalize() shows the conversions, the spelling is ours
	for (unsigned int j = 0; (int)j < 2; j++)
		torpedo_voices[j] = snd_new(torpedo_voice_files[j], 0, (entity_proc_t *)-1);
	load_model();
	create_effects();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x800000, false);
	mass.stop_matcher.deny_superset(2, 0x800000, false);
	mass.stop_matcher.deny_superset(0x100, 0, false);
	mass.coll_matcher.deny_superset(0x100, 0, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	set_state(0);
	finger = new electric_finger_t;
	finger->fixed_end = true;
	finger->width = 48.0f;
	finger->waves.reset();
	finger->waves.add_triangle(48.0f, 50.0f, 100.0f, 0.0f);
	finger->waves.add(16.0f, 150.0f, 10.0f, 0.0f);
	finger->face_camera = true;
	finger->init(20);
	finger->active = false;
	for (unsigned int k = 0; (int)k < 3; k++) {
		jets[k] = (jet_exhaust_e *)game_module->sub_e9120(server, classname_jet_exhaust, 0);
		if (jets[k]) {
			jets[k]->mass.r_position = def->get_anglepoint("jet_pos", k);
			jets[k]->set_transforms_dirty();
			vec3_t direction;
			direction = jets[k]->mass.r_position;
			direction.normalize();
			direction *= 250.0f;
			jets[k]->exhaust_dir = direction;
			possess(jets[k]);
			jets[k]->init();
			jets[k]->active.send(sid, uid, 0);
		}
	}
	if (def) {
		anim_data = (skmod_anim_data_t **)mem_sys_alloc(6 * sizeof(skmod_anim_data_t *));
		for (i = 0; i < 6; i++)
			anim_data[i] = skmod_load_animation(anim_files[i]);
	}
	villain = skmod_alloc("models/e01/monst/villianx.grn", 0, 0);
	if (villain) {
		for (i = 0; i < skmod_get_part_count(villain); i++) {
			if (strcmp(skmod_get_part_name(villain, i), "villianx_access_alpha") == 0)
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_access_alpha.shd", i);
			else if (strcmp(skmod_get_part_name(villain, i), "villianx_head") == 0)
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_head.shd", i);
			else if (strcmp(skmod_get_part_name(villain, i), "villianx_laser") == 0)
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_laser.shd", i);
			else
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx.shd", i);
		}
		skmod_set_part_visible_by_name(villain, "villianx_laser", false);
		villain_idle = skmod_load_animation("models/e01/monst/villianex_controll.grn");
		villain_taunt = skmod_load_animation("models/e01/monst/villianex_head_taunt.grn");
	}
}

void boss_mechnukem_head_e::destroy()
{
	int i;
	actor_model_e::destroy();
	play_anim(-1, 0, false);
	for (vptrlist_t::node_t *pos = sounds.get_first(); pos; pos = sounds.get_next(pos))
		mem_sys_free(sounds.get_ptr(pos));
	sounds.remove_all();
	for (i = 0; i < 4; i++) {
		if (channels[i])
			snd_delete(channels[i]);
		channels[i] = 0;
	}
	release(finger);
	if (villain_idle)
		skmod_unload_animation(villain_idle);
	if (villain_taunt)
		skmod_unload_animation(villain_taunt);
	if (villain_anim && villain)
		skmod_remove_anim(villain, villain_anim);
	if (villain)
		skmod_free(villain);
	if (lucky_shot)
		snd_delete(lucky_shot);
	lucky_shot = 0;
	for (i = 0; i < 2; i++)
		snd_delete(torpedo_voices[i]);
	mem_sys_free(torpedo_voices);
	torpedo_voices = 0;
	free_effects();
	if (electrified_sound)
		snd_delete(electrified_sound);
	electrified_sound = 0;
	for (i = 0; i < 6; i++) {
		if (anim_data && anim_data[i])
			skmod_unload_animation(anim_data[i]);
	}
	mem_sys_free(anim_data);
	anim_data = 0;
	if (torso) {
		if (attached) {
			torso->detach_actor(this);
			if (last_owner)
				last_owner->add_child(this);
		}
		torso->refs--;
	}
	torso = 0;
}

// A `skin_path' of the definition is "shader;part".
void boss_mechnukem_head_e::load_model()
{
	char shader[256];
	set_model_skin(def->get_value("model_path", -1), 0);
	for (int i = 0; *def->get_value("skin_path", i); i++) {
		const char *skin = def->get_value("skin_path", i);
		const char *part = strchr(skin, ';') + 1;
		v_strncpy(shader, skin, sizeof(shader));
		shader[part - skin - 1] = 0;
		set_part_skin_by_name(shader, part);
	}
	if (model_inst)
		skmod_set_light_limit(model_inst, 8);
}

void boss_mechnukem_head_e::set_state(int new_state)
{
	if (state != new_state) {
		if (new_state == 1)
			play_sound(0, "rigging_loop", true);
		else if (new_state == 3)
			play_sound(0, "hover_jet", true);
		else
			stop_sound(0);
		link_time = (float)server->loc_time;
		move_time = (float)server->loc_time;
		if (finger)
			finger->active = false;
		if (linked)
			linked->electrified.send(sid, uid, 0);
		linked = 0;
		if (new_state == 4) {
			play_sound(3, "link", false);
			sway.set(0.0f, 0.0f, 0.0f);
			sway_rotation.set(0.0f, 0.0f, 0.0f);
			sway_scale = 0.0f;
			mass.r_position = get_home();
		} else if (new_state == 5) {
			if (torso) {
				mass.r_position.set(0.0f, 0.0f, 0.0f);
				mass.c_rotation.set(0.0f, 0.0f, 0.0f);
				start_final_trans.send(sid, uid, 1);
			}
		} else if (new_state == 6)
			special_time = 0.0f;
		last_state = state;
		state = new_state;
		state_time = (float)server->loc_time;
	}
}

void boss_mechnukem_head_e::s_handler()
{
}

void boss_mechnukem_head_e::c_handler()
{
	int i;
	check_pins();
	for (i = 0; i < 4; i++) {
		if (channels[i]) {
			snd_distances(channels[i], 1000.0f, 5000.0f);
			snd_position(channels[i], get_world_pos());
		}
	}
	update_villain();
	if (!state)
		return;
	if (!torso) {
		error("mechnukem torso not found!");
		return;
	}
	if (torso->model_inst && torso->hand_part > 0)
		skmod_set_part_visible(torso->model_inst, torso->hand_part, state >= 5);
	switch (state) {
	case 1:
		run_rigging();
		break;
	case 2:
		run_break();
		break;
	case 3:
		run_hover();
		break;
	case 4:
		run_link();
		break;
	case 5:
		run_transition();
		break;
	case 6:
		run_final();
		break;
	case 7:
		run_death();
		break;
	}
	if (finger)
		finger->update(server);
	if (electrified > 0.0f && electrified_sound && !snd_playing(electrified_sound)) {
		vec3_t pos;
		get_bone_world_pos(&pos, head_bone);
		snd_position(electrified_sound, pos);
		snd_play(electrified_sound);
	} else if (electrified <= 0.0f && electrified_sound && snd_playing(electrified_sound))
		snd_stop(electrified_sound);
	for (i = 0; i < effect_count; i++) {
		if (electrified > 0.0f && effects[i] && skmod_get_part_visible(model_inst, parts[i]->index))
			effects[i]->update(server);
	}
	if (electrified > 0.0f)
		electrified -= (float)server->loc_tdelta;
	charge();
	update_health_bar();
	update_anim();
}

void boss_mechnukem_head_e::start_fight()
{
	set_state(1);
	move_time = rocket_time = link_time = (float)server->loc_time;
	choose_goal();
}

void boss_mechnukem_head_e::check_pins()
{
	if (start.get_value() && !state)
		start_fight();
	if (cockpit_open.changed && cockpit_open.get_value()) {
		cockpit_open.reset();
		play_anim(3, false, true);
		play_anim(2, false, true);
		play_sound(3, "open", false);
	}
	if (cockpit_close.changed && cockpit_close.get_value()) {
		cockpit_close.reset();
		play_anim(5, false, true);
		play_anim(4, false, true);
		play_sound(3, "close", false);
	}
}

// Plays one of the sounds of a group.
void boss_mechnukem_head_e::play_sound(int channel, const char *group, bool loop)
{
	unsigned char id = game_module->sub_e7720(group);
	const char *file = 0;
	int count = 0;
	for (vptrlist_t::node_t *pos = sounds.get_first(); pos; pos = sounds.get_next(pos)) {
		boss_sound_t *sound = (boss_sound_t *)sounds.get_ptr(pos);
		if (sound->group == id) {
			if (rand() % 100 <= 100 / (count + 1))
				file = sound->file;
			count++;
		}
	}
	if (file) {
		if (channels[channel])
			snd_delete(channels[channel]);
		channels[channel] = snd_new(file, loop ? 4 : 0, server);
		if (channels[channel]) {
			snd_position(channels[channel], get_world_pos());
			snd_play(channels[channel]);
		}
	}
}

void boss_mechnukem_head_e::stop_sound(int channel)
{
	if (channels[channel])
		snd_delete(channels[channel]);
	channels[channel] = 0;
}

void boss_mechnukem_head_e::update_local_transforms()
{
	actor_model_e::update_local_transforms();
	mass.axial.translate(sway);
	mass.axial.rotate(sway_rotation);
}

// Keeps the head on the neck of the torso.
void boss_mechnukem_head_e::pre_draw()
{
	bool on_actor = false;
	if (owner && owner->type & 2)
		on_actor = true;
	if (state >= 5 && !on_actor && model_inst && torso && torso->model_inst) {
		matrix_t neck;
		matrix_t bone;
		int index;
		torso->update_transforms();
		update_transforms();
		index = skmod_get_bone_index(torso->model_inst, head_bone);
		skmod_get_bone_transform(torso->model_inst, index, &neck);
		vec3_t pos[2], dir[2];
		pos[0].set(0.0f, 0.0f, 0.0f);
		dir[0].set(0.0f, 0.0f, 1.0f);
		neck.mult_point(&pos[0]);
		neck.mult_vector(&dir[0]);
		dir[0].rotate(vec3_t(-90.0f, 0.0f, 0.0f));
		index = skmod_get_bone_index(model_inst, head_bone);
		skmod_get_bone_transform(model_inst, index, &bone);
		pos[1].set(0.0f, 0.0f, 0.0f);
		bone.mult_point(&pos[1]);
		pos[1].negate();
		mass.r_position = pos[1] + pos[0];
		torso->mass.axial.matrix.mult_point(&mass.r_position);
		mass.c_rotation = dir[0];
		torso->mass.axial.matrix.mult_vector(&mass.c_rotation);
		cartes_2_ypr(&mass.c_rotation, mass.c_rotation);
		set_transforms_dirty();
	}
}

void boss_mechnukem_head_e::charge()
{
	if (charge_rays.get_value()) {
		ray_charge = V_MAX(0.1f, V_MIN(1.0f, (float)server->loc_tdelta * 2.0f + ray_charge));
		aim_rays();
	}
}

// The head hangs on the crane.
void boss_mechnukem_head_e::run_rigging()
{
	vec3_t delta;
	update_link();
	if (is_near(goal, move_speed, false)) {
		delta = goal - mass.r_position;
		delta[1] = 0.0f;
		set_delta(delta);
		if (delta.length_squared() > 0.001)
			play_sound(3, "rigging_change", false);
		if (break_time >= 0.0f && break_time - (float)server->loc_tdelta <= 0.0f) {
			play_sound(3, "rigging_break", false);
			set_state(2);
			break_time = -1.0f;
		} else if (break_time < 0.0f && is_near(goal, move_speed, true)) {
			delta = goal - mass.r_position;
			delta[0] = delta[2] = 0.0f;
			set_delta(delta);
			if (delta.length_squared() > 0.001)
				play_sound(3, "rigging_change", false);
			if (move_state)
				set_state(4);
			else
				choose_goal();
		} else if (break_time < 0.0f) {
			delta = goal - mass.r_position;
			delta[0] = delta[2] = 0.0f;
			delta.normalize();
			delta *= move_speed;
			set_delta(delta * (float)server->loc_tdelta);
		}
		if (break_time >= 0.0f) {
			break_time -= (float)server->loc_tdelta;
			stop_sound(0);
		}
	} else {
		delta = goal - mass.r_position;
		delta[1] = 0.0f;
		delta.normalize();
		delta *= move_speed;
		set_delta(delta * (float)server->loc_tdelta);
	}
}

// The crane breaks, the head falls to the ground and loses its jaw, its nose and its shades.
void boss_mechnukem_head_e::run_break()
{
	static float last_now = 0.0f;
	float times[5] = { 0.5f, 0.75f, 1.5f, 2.5f, 2.75f };
	int radius = (int)(mass.dimensions[2] * 0.75f);
	double now = server->loc_time;
	float time[2];	// since the state began: now and in the last frame
	vec3_t pos;
	time[0] = (float)now - state_time;
	time[1] = last_now - state_time;
	last_now = (float)now;
	electrified = V_MAX(electrified, (float)server->loc_tdelta + 0.5f);
	if (skmod_get_part_visible_by_name(model_inst, "mechaduke_jaw")) {
		if (mass.r_position[1] <= get_home()[1]) {
			mass.r_position[1] = get_home()[1];
			mass.position_velocity.set(0.0f, 0.0f, 0.0f);
			skmod_set_part_visible_by_name(model_inst, "mechaduke_jaw", false);
			pos.set(0.0f, -100.0f, 150.0f);
			mass.axial.matrix.mult_point(&pos);
			explode(pos, 15);
			electrified = 0.5f;
			state_time = (float)server->loc_time;
		} else {
			vec3_t gravity;
			game_module->sub_e7e00(this, &gravity);
			force_insert(gravity * 0.7f, (float)get_tdelta());
		}
		return;
	}
	for (int i = 0; i < 5; i++) {
		if (time[0] >= times[i] && time[1] < times[i]) {
			pos.set((float)(rand() % (radius + radius) - radius), (float)(rand() % (radius + radius) - radius), (float)(rand() % (int)(radius * 0.5f) + radius));
			mass.axial.matrix.mult_point(&pos);
			explode(pos, 10);
			electrified = 0.5f;
		}
	}
	if (time[0] >= 6.0f && time[1] < 6.0f) {
		pos.set(75.0f, 50.0f, 150.0f);
		mass.axial.matrix.mult_point(&pos);
		explode(pos, 15);
		pos.set(-75.0f, 50.0f, 150.0f);
		mass.axial.matrix.mult_point(&pos);
		explode(pos, 15);
		skmod_set_part_visible_by_name(model_inst, "mechaduke_nose", false);
		skmod_set_part_visible_by_name(model_inst, "mechaduke_shades", false);
		electrified = 0.5f;
	}
	if (time[0] > 10.0f && lucky_shot && !snd_playing(lucky_shot)) {
		goal.set(0.0f, hover_height, 0.0f);
		torso->mass.axial.matrix.mult_vector(&goal);
		goal += get_home();
		set_state(3);
	} else if (time[0] > 7.5f && lucky_shot && !snd_playing(lucky_shot))
		snd_play(lucky_shot);
}

// The head flies.
void boss_mechnukem_head_e::run_hover()
{
	int i;
	vec3_t delta;
	for (i = 0; i < 3; i++) {
		if (jets[i])
			jets[i]->active.send(sid, uid, 1);
	}
	update_link();
	if (move_state)
		sway_scale -= (float)get_tdelta() * 15.0f;
	else
		sway_scale += (float)get_tdelta() * 6.0f;
	sway_scale = V_MIN(20.0f, V_MAX(0.0f, sway_scale));
	sway[0] = sin(get_time() * 2.5f);
	sway[0] *= sway_scale * 0.5f;
	sway[1] = sin(get_time() * 1.5f);
	sway[1] *= sway_scale;
	sway[2] = sin(get_time() * 2.5f);
	sway[2] *= sway_scale * 0.5f;
	sway_rotation[0] = sin(get_time() * 0.75f);
	sway_rotation[0] *= sway_scale * 0.2f;
	sway_rotation[1] = sin(get_time() * 0.95f);
	sway_rotation[1] *= sway_scale * 0.2f;
	sway_rotation[2] = sin(get_time() * 1.05f);
	sway_rotation[2] *= sway_scale * 0.2f;
	if (is_near(goal, move_speed, false)) {
		delta = goal - mass.r_position;
		delta[1] = 0.0f;
		set_delta(delta);
		if (is_near(goal, move_speed, true)) {
			delta = goal - mass.r_position;
			delta[0] = delta[2] = 0.0f;
			set_delta(delta);
			if (move_state) {
				for (i = 0; i < 3; i++) {
					if (jets[i])
						jets[i]->active.send(sid, uid, 0);
				}
				set_state(4);
			} else
				choose_goal();
		} else {
			delta = goal - mass.r_position;
			delta[0] = delta[2] = 0.0f;
			delta.normalize();
			delta *= move_speed;
			set_delta(delta * (float)get_tdelta());
		}
	} else {
		delta = goal - mass.r_position;
		delta[1] = 0.0f;
		delta.normalize();
		delta *= move_speed;
		set_delta(delta * (float)get_tdelta());
	}
	if (!move_state && get_time() - rocket_time > rocket_interval) {
		start_rocket();
		rocket_time = (float)server->loc_time;
	}
}

// The head sits on the torso and launches a torpedo.
void boss_mechnukem_head_e::run_link()
{
	actor_player_e *player = game_module->sub_e7060(server);	// not used, but the call is in the original
	move_state = 0;
	if (finger)
		finger->active = false;
	if (get_time() - state_time > 2.0) {
		if (torpedo_time < state_time) {
			if (health > stage_health1)
				launch_torpedo();
			else
				torpedo_time = (float)server->loc_time;
			torpedo_delay = 2.0f;
		} else if (torpedo_delay <= 0.0f) {
			goal.set(0.0f, hover_height, 0.0f);
			torso->mass.axial.matrix.mult_vector(&goal);
			goal += get_home();
			if (last_state == 3 && health <= stage_health1) {
				set_state(5);
				move_state = 0;
			} else
				set_state(last_state);
		} else
			torpedo_delay -= (float)server->loc_tdelta;
	}
}

// The torso walks to its place.
void boss_mechnukem_head_e::run_transition()
{
	electrified = V_MAX(electrified, (float)server->loc_tdelta + 0.5f);
	if (target)
		aim_rays();
	else
		stop_rays();
	if (torso && !torso->idle_anim)
		torso->start_idle();
	if (torso && torso->arrived && !start_final.get_value()) {
		start_final.send(sid, uid, 1);
		set_state(6);
	}
	special_time = (float)server->loc_time;
}

void boss_mechnukem_head_e::run_final()
{
	if (target)
		aim_rays();
	else
		stop_rays();
	if (torso && !torso->idle_anim)
		torso->start_idle();
	if (!special_wanted.get_value() && get_time() - special_time > special_interval)
		special_wanted.send(sid, uid, 1);
	if (special_ready.get_value() && special_wanted.get_value()) {
		if (special_stage == 0 && torso) {
			torso->start_attack();
			if (!attached) {
				last_owner = owner;
				if (last_owner)
					last_owner->remove_child(this);
				torso->attach_actor(head_bone, head_bone, this);
				mass.r_position.set(0.0f, 0.0f, 0.0f);
				mass.c_rotation.set(0.0f, 0.0f, 0.0f);
				set_transforms_dirty();
				attached = true;
			}
			special_stage = 1;
		} else if (special_stage == 1 && torso && torso->attack_finished()) {
			special_time = (float)server->loc_time;
			if (attached) {
				torso->detach_actor(this);
				if (last_owner)
					last_owner->add_child(this);
				last_owner = 0;
				attached = false;
			}
			special_stage = 0;
			special_wanted.send(sid, uid, 0);
			special_finished.send(sid, uid, 1);
		}
	}
}

void boss_mechnukem_head_e::run_death()
{
	static float last_now = 0.0f;
	int i;
	float times[10] = { 0.5f, 0.75f, 1.5f, 2.5f, 2.75f, 4.5f, 6.0f, 7.5f, 7.75f, 8.3f };
	int radius = (int)(mass.dimensions[2] * 0.75f);
	double now = server->loc_time;
	float time[2];	// since the state began: now and in the last frame
	time[0] = (float)now - state_time;
	time[1] = last_now - state_time;
	last_now = (float)now;
	stop_rays();
	electrified = V_MAX(electrified, (float)server->loc_tdelta + 0.5f);
	for (i = 0; i < 10; i++) {
		if (time[0] >= times[i] && time[1] < times[i]) {
			vec3_t pos((float)(rand() % (radius + radius) - radius), (float)(rand() % (radius + radius) - radius), (float)(rand() % (radius + radius) - radius));
			mass.axial.matrix.mult_point(&pos);
			explode(pos, 7);
			electrified = 0.5f;
		}
	}
	if (time[0] > 13.0f) {
		for (i = 0; i < 10; i++) {
			vec3_t pos((float)(rand() % (radius + radius) - radius), (float)(rand() % (radius + radius) - radius), (float)(rand() % (radius + radius) - radius));
			mass.axial.matrix.mult_point(&pos);
			explode(pos, 5);
		}
		draw_enabled = false;
		set_state(8);
	}
}

// The bolt goes to the torso, or to the platform of the player.
void boss_mechnukem_head_e::update_link()
{
	if (move_state && finger) {
		torso->get_bone_world_pos(&finger->end, head_bone);
		get_bone_world_pos(&finger->start, head_bone);
		finger->set_shader("shaders/particles/electric_finger_green.shd");
		finger->active = true;
		if (linked)
			linked->electrified.send(sid, uid, 0);
		linked = 0;
	} else if (platform && get_time() - link_time > elect_frequency) {
		if (linked)
			linked->electrified.send(sid, uid, 0);
		linked = platform;
		linked->electrified.send(sid, uid, 1);
		link_time = (float)server->loc_time;
	} else if (linked) {
		if (finger) {
			get_bone_world_pos(&finger->start, head_bone);
			finger->end = linked->get_world_pos();
			finger->set_shader(0);
			finger->active = true;
		}
		if ((float)server->loc_time - link_time > 1.0) {
			linked->electrified.send(sid, uid, 0);
			linked = 0;
			if (finger)
				finger->active = false;
		}
	}
}

void boss_mechnukem_head_e::set_platform(mover_elect_e *new_platform)
{
	platform = new_platform;
}

void boss_mechnukem_head_e::choose_goal()
{
	if (get_time() - move_time > link_frequency) {
		move_time = (float)server->loc_time;
		goal = get_home();
		link_health = health;
		move_state = 1;
		return;
	}
	switch (rand() % 4) {
	case 0:
		goal.set(-goal_distance, 0.0f, 0.0f);
		break;
	case 1:
		goal.set(-goal_distance, goal_height, 0.0f);
		break;
	case 2:
		goal.set(goal_distance, goal_height, 0.0f);
		break;
	case 3:
		goal.set(goal_distance, 0.0f, 0.0f);
		break;
	}
	goal[1] += hover_height;
	torso->mass.axial.matrix.mult_vector(&goal);
	goal += get_home();
	move_state = 0;
}

vec3_t boss_mechnukem_head_e::get_home()
{
	vec3_t neck;
	vec3_t offset;
	torso->get_bone_world_pos(&neck, head_bone);
	get_bone_local_pos(&offset, head_bone);
	mass.axial.matrix.mult_vector(&offset);
	neck -= offset;
	return neck;
}

bool boss_mechnukem_head_e::is_near(vec3_t pos, float speed, bool with_height)
{
	float distance;
	if (with_height)
		distance = mass.r_position.dist(pos);
	else {
		vec3_t from;
		from = mass.r_position;
		from[1] = pos[1] = 0.0f;
		distance = from.dist(pos);
	}
	if (distance <= get_tdelta() * speed)
		return true;
	return false;
}

void boss_mechnukem_head_e::update_anim()
{
	if (cur_anim == 0 && skmod_anim_finished(model_inst, anims[0])) {
		if (rocket_pending)
			launch_rocket();
		play_anim(1, false, false);
	}
}

// Morgan Mechnukem... the man at the controls of the head.
void boss_mechnukem_head_e::update_villain()
{
	bool taunting = false;
	bool idle = false;
	if (state != 8 && villain) {
		if (villain_anim && !skmod_anim_finished(villain, villain_anim) && skmod_get_anim_parm(villain, villain_anim, 3) == 1.0)
			taunting = true;
		if (villain_anim && !skmod_anim_finished(villain, villain_anim) && skmod_get_anim_parm(villain, villain_anim, 3) > 1.0)
			idle = true;
		if ((float)server->loc_time - taunt_time > 20.0 && !taunting && villain_taunt) {
			if (villain_anim)
				skmod_remove_anim(villain, villain_anim);
			villain_anim = skmod_add_animation(villain, villain_taunt);
			if (villain_anim)
				skmod_set_anim_parm(villain, villain_anim, 3, 1.0);
			taunt_time = (float)server->loc_time;
		} else if (!taunting && !idle && villain_idle) {
			if (villain_anim)
				skmod_remove_anim(villain, villain_anim);
			villain_anim = skmod_add_animation(villain, villain_idle);
			if (villain_anim)
				skmod_set_anim_parm(villain, villain_anim, 3, FOREVER);
		}
	}
}

// Every phase of the fight has a health bar of its own.
void boss_mechnukem_head_e::update_health_bar()
{
	float value = 0.0f;
	float full = def->get_real("health", game_module->get_state()->difficulty);
	switch (state) {
	case 1:
		full -= stage_health0;
		value = health - stage_health0;
		break;
	case 4:
		if (last_state == 1) {
			full -= stage_health0;
			value = health - stage_health0;
			break;
		}
	case 3:
	case 5:
		full = stage_health0 - stage_health1;
		value = health - stage_health1;
		break;
	case 6:
		full = stage_health1;
		value = health;
		break;
	case 2:
	case 7:
	case 8:
		value = 0.0f;
		break;
	}
	if (value <= 0.0f)
		game_module->sub_e7f10(0, 0, 0);
	else
		game_module->sub_e7f10((int)full, 0, 0);
	game_module->sub_e7f30((int)value);
}

void boss_mechnukem_head_e::start_rocket()
{
	play_anim(0, false, false);
	rocket_pending = true;
}

void boss_mechnukem_head_e::launch_rocket()
{
	static int number = 0;
	char name[256];
	vec3_t pos;
	vec3_t direction;
	sprintf(name, "proj_mduke_r_%d", number++);
	entity_t *entity = game_module->sub_e90e0(server, "scripts/proj/mduke_r.sc", name);
	if (entity) {
		pos.set(0.0f, -100.0f, mass.dimensions[2] + 20.0f);
		direction.set(0.0f, 0.0f, 1.0f);
		mass.axial.matrix.mult_point(&pos);
		mass.axial.matrix.mult_vector(&direction);
		play_sound(1, "rocketl", false);
		if (entity->type & 2 && entity->type_user & 0x400) {
			class_12d858 *rocket = (class_12d858 *)entity;
			rocket->mass.r_position = pos;
			rocket->apply_acceleration(direction * 150.0f);
			rocket->sub_39980(this);
			rocket->sub_39000(this, 3.0f, true, false);
			rocket->damage = 18.0f;
		}
	}
	rocket_pending = false;
}

void boss_mechnukem_head_e::launch_torpedo()
{
	static int number = 0;
	char name[256];
	vec3_t pos;
	vec3_t direction;
	snd_element_t *voice = torpedo_voices[rand() % 2];
	if (voice)
		snd_play(voice);
	sprintf(name, "proj_mduke_torp_%d", number++);
	entity_t *entity = game_module->sub_e90e0(server, "scripts/proj/mduke_torp.sc", name);
	if (entity) {
		pos.set(0.0f, 100.0f, mass.dimensions[2] + 50.0f);
		direction.set(0.0f, 0.0f, 1.0f);
		mass.axial.matrix.mult_point(&pos);
		mass.axial.matrix.mult_vector(&direction);
		play_sound(1, "torpl", false);
		if (entity->type & 2 && entity->type_user & 0x400) {
			class_12d858 *torpedo = (class_12d858 *)entity;
			torpedo->mass.r_position = pos;
			torpedo->sub_39980(this);
			torpedo->sub_39000(this, 3.0f, true, false);
			torpedo->damage = 25.0f;
		}
	}
	torpedo_time = (float)server->loc_time;
}

// The rays of the eyes: they end at the target, or do not leave the eyes while they are charged.
void boss_mechnukem_head_e::aim_rays()
{
	actor_player_e *player = game_module->sub_e7060(server);	// not used, but the call is in the original
	if (!left_ray) {
		left_ray = (actor_proj_mduke_ray_e *)game_module->sub_e9120(server, classname_actor_proj_mduke_ray, 0);
		left_ray->init();
	}
	if (!right_ray) {
		right_ray = (actor_proj_mduke_ray_e *)game_module->sub_e9120(server, classname_actor_proj_mduke_ray, 0);
		right_ray->init();
	}
	left_ray->sub_4a240(1);
	right_ray->sub_4a240(1);
	mass.axial.matrix.mult_point(&left_ray->mass.r_position, vec3_t(-50.0f, 30.0f, 150.0f));
	mass.axial.matrix.mult_point(&right_ray->mass.r_position, vec3_t(50.0f, 30.0f, 150.0f));
	left_ray->ray_start = left_ray->mass.r_position;
	right_ray->ray_start = right_ray->mass.r_position;
	left_ray->damaging = false;
	right_ray->damaging = false;
	if (target) {
		left_ray->ray_target = target->get_world_pos();
		right_ray->ray_target = target->get_world_pos();
		left_ray->ray_scale = 1.0f;
		right_ray->ray_scale = 1.0f;
		ray_charge = 0.0f;
		charge_rays.receive(sid, uid, 0);
	} else {
		left_ray->ray_target = left_ray->ray_start;
		right_ray->ray_target = right_ray->ray_start;
		left_ray->ray_scale = ray_charge;
		right_ray->ray_scale = ray_charge;
	}
}

void boss_mechnukem_head_e::stop_rays()
{
	if (left_ray)
		left_ray->sub_4a240(0);
	if (right_ray)
		right_ray->sub_4a240(0);
}

void boss_mechnukem_head_e::explode(const vec3_t &pos, int debris_count)
{
	actor_explo_e *explo = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explo) {
		if (strcmp("actor_explo", explo->get_classname()) == 0) {
			explo->vf_132("Effect 1");
			explo->mass.r_position = pos;
		}
		explo->init();
	}
	if (debris_count > 0) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			debris->sub_655b0("robot");
			debris->sub_65780("force_multiplier", 3.0f);
			debris->sub_65780("amount_min", (float)debris_count);
			debris->sub_65780("amount_max", (float)debris_count);
			debris->sub_65780("scale_min", 1.0f);
			debris->sub_65780("scale_max", 2.0f);
			debris->sub_65780("flare_deg", 180.0f);
			debris->mass.r_position = pos;
			debris->init();
		}
	}
}

// Damage. The head stops at two marks of its health, where the next phase of the fight begins.
void boss_mechnukem_head_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	int stage = 0;
	if (state == 2 || state == 4 || state == 5 || state == 7 || state == 8 || move_state == 2)
		return;
	damage = health - damage;
	health = damage;
	if (electrified < 0.5f)
		electrified = 0.5f;
	if (damage <= 0.0f) {
		set_state(7);
		dead.send(sid, uid, 1);
		if (game_module->sub_e7060(server))
			game_module->sub_e7060(server)->field_ec0 = true;
		stage = 2;
	} else if (state == 3 && damage <= stage_health1) {
		health = stage_health1;
		goal = get_home();
		move_state = 2;
	} else if (state == 1 && damage <= stage_health0) {
		health = stage_health0;
		goal = get_home();
		break_time = 2.0f;
		stage = 2;
		if (finger)
			finger->active = false;
	} else if (move_state == 1 && link_health - damage >= cancel_link)
		stage = 1;
	if (move_state == 1 && stage > 0) {
		move_state = 0;
		if (stage == 1) {
			electrified = 3.0f;
			goal.set(0.0f, hover_height, 0.0f);
			torso->mass.axial.matrix.mult_vector(&goal);
			goal += get_home();
			goal[1] = V_MAX(goal[1], get_world_pos()[1]);
			if (finger)
				finger->active = false;
		}
	}
}

int boss_mechnukem_head_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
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

void boss_mechnukem_head_e::edit_draw_3d(edit_draw_state_t, const vec3_t &pos, const vec3_t &)
{
	if (!model_inst)
		load_model();
	mass.r_position = pos;
	set_transforms_dirty();
	update_transforms();
	draw(get_world_pos());
}

void boss_mechnukem_head_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (finger && finger->active)
		finger->draw();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	for (int i = 0; i < effect_count; i++) {
		if (electrified > 0.0f && effects[i] && skmod_get_part_visible(model_inst, parts[i]->index))
			effects[i]->draw(camera);
	}
	rend_pop();
	if (state != 8 && villain) {
		axial_t axial;
		if (owner && owner->type & 2) {
			matrix_t bone;
			vec3_t pos;
			vec3_t rotation;
			int index = skmod_get_bone_index(model_inst, head_bone);
			skmod_get_bone_transform(model_inst, index, &bone);
			bone.mult_point(&pos, vec3_t(-100.0f, 0.0f, 130.0f));
			bone.mult_vector(&rotation, vec3_t(-1.0f, 0.0f, 0.0f));
			mass.axial.matrix.mult_point(&pos);
			mass.axial.matrix.mult_vector(&rotation);
			cartes_2_ypr(&rotation, rotation);
			axial.unify();
			axial.translate(pos);
			axial.rotate(rotation);
		} else {
			axial = mass.axial;
			vec3_t offset;
			offset.set(0.0f, 15.0f, 65.0f);
			axial.translate(offset);
		}
		rend_push_mult(&axial.matrix, &axial.inverse);
		skmod_draw(villain);
		rend_pop();
	}
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type((projection_mode_t)1);
		rend_line_plain(0xffffff, goal + vec3_t(0.0f, -10.0f, 0.0f), goal + vec3_t(0.0f, 10.0f, 0.0f));
		rend_line_plain(0xffffff, goal + vec3_t(-10.0f, 0.0f, 0.0f), goal + vec3_t(10.0f, 0.0f, 0.0f));
		rend_line_plain(0xffffff, goal + vec3_t(0.0f, 0.0f, -10.0f), goal + vec3_t(0.0f, 0.0f, 10.0f));
	}
}

void boss_mechnukem_head_e::touch(colldesc_t *desc)
{
	actor_player_e *player = (actor_player_e *)desc->entity;
	if (player->type & 2 && player->type_user & 0x100) {
		if (state == 2)
			player->sub_7a2d0(true);
		else if (player->field_111c->health > 0)
			player->vf_102(2, 10.0f, player->mass.r_position - mass.r_position, this, this);
	}
}

void boss_mechnukem_head_e::create_effects()
{
	const char *part_names[4] = { "mechaduke_shades", "mechaduke_head", "mechaduke_upper", "mechaduke_jaw" };
	if (!model_inst)
		return;
	effect_skin_t *skin = (effect_skin_t *)((c_item_t *)model_inst)->get_mem_fix();
	if (!skin)
		return;
	effect_count = __min(32, __min(4, skmod_get_part_count(model_inst)));
	for (int i = 0; i < effect_count; i++) {
		parts[i] = (boss_part_t *)mem_sys_alloc(sizeof(boss_part_t));
		parts[i]->index = skmod_get_part_index(model_inst, part_names[i]);
		parts[i]->size = skmod_copy_mesh(model_inst, parts[i]->index, 0, 0);
		parts[i]->data = (vec3_t *)mem_sys_alloc(parts[i]->size);
		skmod_copy_mesh(model_inst, parts[i]->index, parts[i]->data, parts[i]->size);
		effects[i] = new electric_effect_t;
		electric_mesh_desc_t desc;
		desc.vertex_count = skin->vertex_counts[parts[i]->index];
		desc.index_count = skin->index_counts[parts[i]->index];
		desc.vertices = parts[i]->data;
		desc.normals = parts[i]->data + skin->vertex_counts[parts[i]->index];
		desc.indices = (unsigned short *)(parts[i]->data + skin->vertex_counts[parts[i]->index] * 2);
		effects[i]->init(desc);
	}
	((c_item_t *)model_inst)->unfix(1);
}

void boss_mechnukem_head_e::free_effects()
{
	for (int i = 0; i < effect_count; i++) {
		mem_sys_free(parts[i]->data);
		mem_sys_free(parts[i]);
		delete effects[i];
	}
	effect_count = 0;
}

void boss_mechnukem_head_e::set_target(area_damage_e *area, bool active)
{
	if (!active) {
		if (target)
			target = 0;
	} else
		target = area;
}

// Starts an animation in the first slot that is free.
void boss_mechnukem_head_e::play_anim(int number, bool loop, bool blend)
{
	int i;
	bool started = false;
	if (model_inst) {
		if (!blend) {
			for (i = 0; i < 2; i++) {
				if (anims[i] && model_inst)
					skmod_remove_anim(model_inst, anims[i]);
				anims[i] = 0;
			}
		}
		for (i = 0; i < 2 && !started && number >= 0; i++) {
			if (!anims[i] || skmod_anim_finished(model_inst, anims[i])) {
				if (anims[i])
					skmod_remove_anim(model_inst, anims[i]);
				anims[i] = skmod_add_animation(model_inst, anim_data[number]);
				if (anims[i]) {
					skmod_set_anim_parm(model_inst, anims[i], 6, 0.0);
					skmod_set_anim_parm(model_inst, anims[i], 8, 0.0);
					skmod_set_anim_parm(model_inst, anims[i], 5, 1.0);
					skmod_set_anim_parm(model_inst, anims[i], 7, 1.0);
					if (loop)
						skmod_set_anim_parm(model_inst, anims[i], 3, FOREVER);
					started = true;
				}
			}
		}
		cur_anim = number;
	}
}

void boss_mechnukem_head_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &state, sizeof(state));
	vfs_write(file, &last_state, sizeof(last_state));
	vfs_write(file, &health, sizeof(health));
	vfs_write(file, &rocket_time, sizeof(rocket_time));
	vfs_write(file, &torpedo_time, sizeof(torpedo_time));
	vfs_write(file, &link_time, sizeof(link_time));
	vfs_write(file, &move_time, sizeof(move_time));
	vfs_write(file, &torpedo_delay, sizeof(torpedo_delay));
	vfs_write(file, &unk_10a8, sizeof(unk_10a8));
	vfs_write(file, &unk_10ac, sizeof(unk_10ac));
	vfs_write(file, &state_time, sizeof(state_time));
	vfs_write(file, &special_time, sizeof(special_time));
	vfs_write(file, &special_stage, sizeof(special_stage));
	vfs_write(file, &ray_charge, sizeof(ray_charge));
	vfs_write(file, &move_state, sizeof(move_state));
	vfs_write(file, &link_health, sizeof(link_health));
	vfs_write(file, &break_time, sizeof(break_time));
	vfs_write(file, &goal, sizeof(goal));
	vfs_write(file, &sway, sizeof(sway));
	vfs_write(file, &sway_rotation, sizeof(sway_rotation));
	vfs_write(file, &sway_scale, sizeof(sway_scale));
	vfs_write(file, &taunt_time, sizeof(taunt_time));
	vfs_write(file, &rocket_pending, sizeof(rocket_pending));
	vfs_write(file, &attached, sizeof(attached));
}

void boss_mechnukem_head_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &state, sizeof(state));
	vfs_read(file, &last_state, sizeof(last_state));
	vfs_read(file, &health, sizeof(health));
	vfs_read(file, &rocket_time, sizeof(rocket_time));
	vfs_read(file, &torpedo_time, sizeof(torpedo_time));
	vfs_read(file, &link_time, sizeof(link_time));
	vfs_read(file, &move_time, sizeof(move_time));
	vfs_read(file, &torpedo_delay, sizeof(torpedo_delay));
	vfs_read(file, &unk_10a8, sizeof(unk_10a8));
	vfs_read(file, &unk_10ac, sizeof(unk_10ac));
	vfs_read(file, &state_time, sizeof(state_time));
	vfs_read(file, &special_time, sizeof(special_time));
	vfs_read(file, &special_stage, sizeof(special_stage));
	vfs_read(file, &ray_charge, sizeof(ray_charge));
	vfs_read(file, &move_state, sizeof(move_state));
	vfs_read(file, &link_health, sizeof(link_health));
	vfs_read(file, &break_time, sizeof(break_time));
	vfs_read(file, &goal, sizeof(goal));
	vfs_read(file, &sway, sizeof(sway));
	vfs_read(file, &sway_rotation, sizeof(sway_rotation));
	vfs_read(file, &sway_scale, sizeof(sway_scale));
	vfs_read(file, &taunt_time, sizeof(taunt_time));
	vfs_read(file, &rocket_pending, sizeof(rocket_pending));
	vfs_read(file, &attached, sizeof(attached));
	if (state >= 3 && model_inst) {
		skmod_set_part_visible_by_name(model_inst, "mechaduke_nose", false);
		skmod_set_part_visible_by_name(model_inst, "mechaduke_shades", false);
		skmod_set_part_visible_by_name(model_inst, "mechaduke_jaw", false);
	}
}
