// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/ai_server.h"
#include "game/gen/class_12b838.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/particle_system.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/monst_talker_mgr_e.h"
#include "p3/p3_system.h"
#include <stddef.h>

#include "game/game_material.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/class_129cd8.h"
#include "game/gen/boss_porkchopper_e.h"
#include "p3/if_material.h"

extern const char *classname_punch_flash, *classname_actor_proj_prpg, *classname_actor_proj_pbomb, *classname_actor_proj_plasma;

static const char *enum_path_type[] = { "Stand", (const char *)0, "Bounce", (const char *)1, "Loop", (const char *)2, "Patrol", (const char *)3, "Run Once", (const char *)4, "WarpBegin", (const char *)5, 0 };
static int def_path_type = 3;
static vec3_t def_path_point_value(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation_value(0.0f, 0.0f, 0.0f);
static bool def_always_awake = false;
static bool def_specify_path = false;

// One attached model as the .def file describes it. The size is that of the stack object in 0x2cef0; the use of the rest is unknown.
struct attachment_def_t {	// size 0x20
	const char *model;	// 0x0
	const char *skin;	// 0x4
	const char *parent_bone;	// 0x8
	const char *child_bone;	// 0xc
	char unk_10[16];
};

static __inline float dist_xz_sq(vec3_t a, vec3_t b)
{
	float z = b[2] - a[2];
	float x = b[0] - a[0];
	float d = z * z;
	d += x * x;
	return d;
}

evalue_def_t class_12b838::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation_value, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(class_12b838, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_12b838::evd_always_awake = { &class_12b838::evd_rotation, "always_awake", 0, &def_always_awake, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, always_awake), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_specify_path = { &class_12b838::evd_always_awake, "specify_path", 0, &def_specify_path, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, specify_path), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_path_type = { &class_12b838::evd_specify_path, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_12b838, path_type), -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t class_12b838::evd_spawnscript = { &class_12b838::evd_path_type, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, offsetof(class_12b838, spawnscript), -1, offsetof(class_12b838, spawnscript_count), 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t class_12b838::evd_path_point = { &class_12b838::evd_spawnscript, "path_point", 0, &def_path_point_value, ET_POINT, 0x82, sizeof(vec3_t), 1, offsetof(class_12b838, path_point), -1, offsetof(class_12b838, path_point_count), 0, ME_POINT, 0 };

// Names of the animations of the monsters; name of the array ours.
const char *monst_anim_names[] = {
	"AS_none", "AS_stand_pass", "AS_idle_1", "AS_idle_2", "AS_idle_3", "AS_pass2aggr", "AS_stand_aggr", "AS_stand_aggr_uzi", "AS_drink", "AS_piss",
	"AS_stand2crouch", "AS_crouch", "AS_crouch2stand", "AS_turn_pass", "AS_turn_aggr", "AS_walk", "AS_run", "AS_jump", "AS_fall", "AS_roll",
	"AS_roll2stand_part1", "AS_roll2stand_part2", "AS_stand2roll_part1", "AS_stand2roll_part2", "AS_load_weapon1_stand", "AS_ready_weapon1_stand",
	"AS_ready_weapon1_hold_stand", "AS_fire_weapon1_stand", "AS_fire_weapon1burst_stand", "AS_unready_weapon1_stand", "AS_load_weapon2_stand",
	"AS_ready_weapon2_stand", "AS_ready_weapon2_hold_stand", "AS_fire_weapon2_stand", "AS_unready_weapon2_stand", "AS_load_weapon1_crouch",
	"AS_ready_weapon1_crouch", "AS_ready_weapon1_hold_crouch", "AS_fire_weapon1_crouch", "AS_fire_weapon1burst_crouch", "AS_unready_weapon1_crouch",
	"AS_jump_kick_prepare", "AS_jump_kick_start", "AS_jump_kick_hold", "AS_jump_kick_land", "AS_jump_hold", "AS_jump_land", "AS_jump_forward_start",
	"AS_jump_forward_hold", "AS_jump_forward_land", "AS_jump_back_start", "AS_jump_back_hold", "AS_jump_back_land", "AS_script_chopper_out",
	"AS_script_chopper_ladder_slide", "AS_script_chopper_ladder_land", "AS_pain_f1", "AS_pain_f2", "AS_pain_b1", "AS_pain_b2", "AS_death_f1", "AS_death_f2",
	"AS_death_b1", "AS_death_b2", "AS_morph", "AS_hyper"
};

static const char *vapor_shader = "shaders/effects/vaporize.shd";	// name ours

class_12b838::class_12b838()
{
	type_user |= 0x20;
	specify_path = def_specify_path;
	path_point = 0;
	path_point_count = 0;
	path_index = 0;
	path_step = 1;
	path_type = def_path_type;
	field_c38 = 0.0f;
	spawnscript = 0;
	spawnscript_count = 0;
	player = 0;
	always_awake = def_always_awake;
	next_state_time = 0.0f;
	state_change_time = 5.0f;
	death_type = 0;
	max_health = 5.0f;
	morph_health = 5.0f;
	health = 100.0f;
	field_c7c = 0.0f;
	dead.assign(PA_output);
	dead.set_type(PT_logical);
	regp(&dead, "dead");
	dead.value = 0;
	field_bdc = 3;
	think_time = 0.5f;
	walking_speed = 5.0f;
	medium_speed = 7.5f;
	running_speed = 10.0f;
	field_b98 = 0;
	state = 0;
	anim = 0;
	sent_anim = 0;
	hurt_anim = 0;
	received_anim = 0;
	anim_handle = 0;
	hurt_anim_handle = 0;
	next_anim = 0;
	alert_time = 0.0f;
	ranged_dist = 350.0f;
	melee_dist = 70.0f;
	field_bb4 = 1.0f;
	field_bb8 = 0.0f;
	idle_delay = 0.0f;
	idle_time = 0.0f;
	attack_rate = 1.0f;
	melee_sound_delay = 0.3f;
	melee_hit_delay = 0.3f;
	next_attack_time = 0.0f;
	attack_speed = 1.0f;
	move_speed = 1.0f;
	anim_speed = 1.0f;
	field_b80 = -1;
	fade_time = 0.0f;
	fade_rate = 0.5f;
	scale = 1.0f;
	damage_ranged = 10.0f;
	damage_melee = 10.0f;
	next_turn_time = 0.0f;
	flags.bumped = false;
	flags.want_turn = false;
	flags.turn_clear = false;
	flags.sees_player = false;
	flags.bit_4 = false;
	flags.alert = false;
	flags.idle_pending = false;
	flags.hurt = false;
	flags.gibbed = false;
	flags.dead = false;
	flags.face_attacker = true;
	flags.explodes = false;
	flags.shrunk = false;
	flags.stomped = false;
	flags.bit_14 = false;
	flags.bit_21 = false;
	field_b60 = 1.0f;
	velocity.set(0.0f, 0.0f, 0.0f);
	destination.set(0.0f, 0.0f, 0.0f);
	home.set(0.0f, 0.0f, 0.0f);
	field_ca8.set(0.0f, 0.0f, 0.0f);
	knock_back.set(0.0f, 0.0f, 0.0f);
	flags.bit_15 = false;
	flags.knocked_back = false;
	flags.can_morph = false;
	flags.can_hyper = false;
	flags.gun_light = false;
	flags.boss = false;
	flags.dormant = false;
	flags.bit_30 = false;
	flags.bit_31 = false;
	morph = 0;
	morph_partner = 0;
	morph_shader = 0;
	morph_glow = 0;
	hyper_mode = 0;
	squish_sound = 0;
	morph_down_sound = 0;
	morph_up_sound = 0;
	morph_down_sound2 = 0;
	morph_up_sound2 = 0;
	hyper_sound = 0;
	vapor_sound = 0;
	swipe_sound = 0;
	gun_light = 0;
	damage_effect = 0;
	talker_mgr = 0;
	morph_uid = -1;
	s_role = NET_authority;
	c_role = NET_simulated;
}

class_12b838::~class_12b838()
{
	mem_sys_free(path_point);
	if (talker_mgr)
		talker_mgr->remove(this, false);
}

void class_12b838::init()
{
	int i;
	class_137378::init();
	vf_144();
	vf_143();
	if (flags.can_morph) {
		morph = new monst_morph_t;
		memset(morph, 0, sizeof(monst_morph_t));
		morph->requested = false;
		morph->active = false;
		morph->scale_in_start = 1.0f;
		morph->ground = 0.0f;
		morph->scale_out_end = 1.0f;
		morph->appears = false;
		morph->target_level = 1;
		morph->dimensions = mass.dimensions;
		morph->glows = false;
		morph_shader = mm_precache("shaders/effects/morph_magic.shd");
		morph_glow = new sprite_t;
		morph_glow->uv0.set(0.0f, 0.0f);
		morph_glow->uv1.set(1.0f, 1.0f);
		morph_glow->color = 0;
		morph_glow->size = 1.0f;
		morph_glow->rotation = 0.0f;
	}
	if (flags.can_hyper) {
		hyper_mode = new monst_hyper_t;
		memset(hyper_mode, 0, sizeof(monst_hyper_t));
		hyper_mode->active = false;
		hyper_mode->smoke = 0;
		hyper_mode->sparks = 0;
		hyper_mode->smoke_radius = 10.0f;
		hyper_mode->spark_radius = 10.0f;
	}
	if (flags.gun_light) {
		gun_light = new monst_gun_light_t;
		memset(gun_light, 0, sizeof(monst_gun_light_t));
		gun_light->light = (free_light_e *)game_module->sub_e9120(server, "free_light", 0);
		if (gun_light->light) {
			gun_light->light->mass.enlight_object = true;
			gun_light->light->mass.cast_shadow = false;
			gun_light->light->mass.light_envelope = 0;
			gun_light->light->mass.distance = 50.137f;
			gun_light->light->mass.luminance = 255.0f;
			gun_light->light->mass.color.set(55.0f, 220.0f, 220.0f);
			gun_light->light->init();
			gun_light->light->activate.send(sid, uid, 0);
			gun_light->light->start_on = false;
		}
	}
	event_count = 0;
	event_first = -1;
	event_free = 4;
	events[0].next = -1;
	for (i = 1; i < 5; i++)
		events[i].next = i - 1;
	def_obj_t *def = 0;
	if (game_module->sub_e6d10(DEF_MONSTERS)) {
		def = game_module->sub_e6d10(DEF_MONSTERS)->find(get_default_name(), -1);
		if (def) {
			morph_health = max_health = health = def->get_real("health", game_module->get_state()->difficulty);
			health_reward = def->get_real("health_reward", game_module->get_state()->difficulty);
			walking_speed = def->get_real("walkingspeed", -1);
			medium_speed = def->get_real("mediumspeed", -1);
			running_speed = def->get_real("runningspeed", -1);
			state_change_time = def->get_real("state_change_time", -1);
			think_time = def->get_real("think_time", -1);
			vision_dist = def->get_real("vision_dist", -1);
			vision_ang = def->get_real("vision_ang", -1);
			eye_height = def->get_real("y_dist_cntr_2_eye", -1);
			attack_rate = def->get_real("attack_rate", -1);
			attack_speed = def->get_real("attack_speed_multiplier", -1);
			move_speed = def->get_real("move_speed_multiplier", -1);
			scale = def->get_real("scale", -1);
			damage_ranged = def->get_real("damage_ranged", -1);
			damage_melee = def->get_real("damage_melee", -1);
			if (flags.can_morph) {
				morph->target_level = def->get_int("morph_target_level", -1);
				v_strncpy(morph->target, def->get_value("morph_target", morph->target_level), sizeof(morph->target) - 1);
				morph->duration = def->get_real("morph_time", -1);
				morph->scale_out_end = def->get_real("morph_scale_out_end", -1);
				morph->scale_in_start = def->get_real("morph_scale_in_start", -1);
			}
			if (flags.can_hyper) {
				hyper_mode->duration = def->get_real("hyper_time", -1);
				hyper_mode->speed = def->get_real("hyper_speed_multiplier", -1);
			}
			melee_hit_delay = def->get_real("melee_hit_delay", -1);
			melee_sound_delay = def->get_real("melee_sound_delay", -1);
		}
	}
	if (specify_path) {
		if (path_point_count < 2) {
			path_type = 0;
			specify_path = false;
			if (!gravity_disabled)
				vf_105(&mass.r_position, mass.r_position);
			home = mass.r_position;
		} else {
			for (i = 0; i < path_point_count && field_b1c; i++) {
				if (field_b20)
					field_b20->vf_123(&path_point[i]);
				if (!gravity_disabled)
					vf_105(&path_point[i], path_point[i]);
			}
			if (path_point_count) {
				mass.r_position = home = destination = path_point[0];
			}
		}
	} else {
		if (field_b1c && field_b20)
			field_b20->vf_123(&mass.r_position);
		if (!gravity_disabled)
			vf_105(&mass.r_position, mass.r_position);
		home = mass.r_position;
	}
	sub_305b0();
	home = mass.r_position;
	flags.moving = false;
	flags.arrived = false;
	eye_height *= scale;
	walking_speed *= get_scale();
	running_speed *= get_scale();
	field_b60 *= get_scale();
	model_scale.set(get_scale(), get_scale(), get_scale());
	vf_109((float)server->loc_time + think_time, 2);
	vf_109((float)server->loc_time + think_time, 1);
	vf_108(1, 5);
	vf_108(2, 2);
	const char *name = vf_204();
	vf_206()->add_ref();
	vf_206()->load("scripts/monst/monsters.def", name, MONST_ANIM_COUNT);
	if (def) {
		sounds.voice[MSND_NOTICE].set(def->get_value("alert_sound", -1), server);
		sounds.voice[MSND_NOTICE].priority = 10000;
		sounds.voice[MSND_NOTICE].interval = 1.0f;
	}
	squish_sound = snd_new("/sounds/e01/weap/squish1.ogg", 1, server);
	swipe_sound = snd_new("sounds/e03/monst/ratoid_swipe.ogg", 1, server);
	if (flags.can_morph) {
		morph_down_sound = snd_new("/sounds/e01/weap/morph_down.ogg", 1, server);
		morph_up_sound = snd_new("/sounds/e01/weap/morph_up.ogg", 1, server);
		if (def && !flags.shrunk) {
			const char *sound = def->get_value("morph_down_sound", -1);
			if (sound && *sound)
				morph_down_sound2 = snd_new(sound, 1, server);
			sound = def->get_value("morph_up_sound", -1);
			if (sound && *sound)
				morph_up_sound2 = snd_new(sound, 1, server);
		}
	}
	if (flags.can_hyper)
		hyper_sound = snd_new("/sounds/e01/monst/hyper_mode_loop.ogg", 5, server);
	vapor_sound = snd_new("/sounds/e01/weap/pcannon_vapor.ogg", 1, server);
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x2000000);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		if ((e->type & 2) && (e->type_user & 0x2000000))
			talker_mgr = (monst_talker_mgr_e *)e;
	}
	spawn_search_stop();
	if (!talker_mgr) {
		monst_talker_mgr_e *mgr = (monst_talker_mgr_e *)game_module->sub_e9120(server, classname_monst_talker_mgr, 0);
		if (mgr)
			talker_mgr = mgr;
		talker_mgr->init();
	}
	if (talker_mgr)
		talker_mgr->add(this);
	if (monst_type != 7 && monst_type != 5)
		set_alpha(1.0f);
	if (owner && (owner->type & 0x100))
		flags.bit_21 = true;
	mass.stair_height = 15;
	ci_dec_refs(mm_precache(vapor_shader));
	flags.punch_flash = false;
	punch_flash_time = 0.0f;
	flags.restored = false;
	flags.resend = false;
	flags.blocked = false;
	flags.alarm_others = false;
	if (flags.boss) {
		flags.bit_30 = true;
		always_awake = true;
	}
}

void class_12b838::post_init()
{
	static bool target_loading = false;
	class_137378::post_init();
	if (flags.can_morph && !target_loading) {
		target_loading = true;
		srv_kill(server, srv_spawn_script(server, morph->target, 0));
		target_loading = false;
	}
}

void class_12b838::vf_143()
{
	if (game_module->sub_e6d10(DEF_MONSTERS)) {
		def_obj_t *def = game_module->sub_e6d10(DEF_MONSTERS)->find(get_default_name(), -1);
		if (def) {
			float size = def->get_real("scale", -1);
			vf_98(def->get_point("dimensions", -1) * size);
		}
	}
}

void class_12b838::load_model()
{
	if (game_module->sub_e6d10(DEF_MONSTERS)) {
		def_obj_t *def = game_module->sub_e6d10(DEF_MONSTERS)->find(get_default_name(), -1);
		if (def) {
			set_model_skin(def->get_value("model_path", -1), 0);
			if (model_inst) {
				int parts = skmod_get_part_count(model_inst);
				int i = 0;
				const char *skin = def->get_value("skin_path", i);
				while (model_inst && skin && *skin) {
					const char *part = def->get_value("skin_part", i);
					if (*part) {
						set_part_skin_by_name(part, skin);
					} else if (parts > 1) {
						for (int j = i; j < parts; j++)
							set_part_skin(j, skin);
					} else {
						set_part_skin(i, skin);
					}
					i++;
					skin = def->get_value("skin_path", i);
				}
			}
		}
	}
}

void class_12b838::load_attachments()
{
	if (game_module->sub_e6d10(DEF_MONSTERS)) {
		def_obj_t *def = game_module->sub_e6d10(DEF_MONSTERS)->find(get_default_name(), -1);
		if (def) {
			int i = 0;
			attachment_def_t part;
			part.model = def->get_value("att_model", i);
			while (model_inst && part.model && *part.model) {
				part.parent_bone = def->get_value("att_bone_prnt", i);
				part.child_bone = def->get_value("att_bone_chld", i);
				part.skin = def->get_value("att_skin", i);
				attach_model(part.parent_bone, part.child_bone, part.model, part.skin);
				i++;
				part.model = def->get_value("att_model", i);
			}
		}
	}
}

void class_12b838::vf_144()
{
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 128, false);
	mass.stop_matcher.deny_superset(2, 64, false);
	mass.stop_matcher.deny_superset(0x200000, 64, false);
	mass.stop_matcher.deny_superset(0x200000, 0x400, false);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 128, false);
}

void class_12b838::destroy()
{
	if (hyper_mode) {
		if (hyper_mode->smoke) {
			hyper_mode->smoke->release();
			hyper_mode->smoke = 0;
		}
		if (hyper_mode->sparks) {
			hyper_mode->sparks->release();
			hyper_mode->sparks = 0;
		}
		delete hyper_mode;
		hyper_mode = 0;
	}
	if (morph) {
		if (morph_shader)
			ci_dec_refs(morph_shader);
		morph_shader = 0;
		if (morph_glow)
			delete morph_glow;
		morph_glow = 0;
		delete morph;
		morph = 0;
	}
	if (gun_light) {
		if (gun_light->light) {
			srv_kill(server, gun_light->light);
			gun_light->light = 0;
		}
		delete gun_light;
		gun_light = 0;
	}
	if (flags.can_morph)
		sub_34c20();
	class_137378::destroy();
	vf_206()->release();
	sounds.release();
	if (squish_sound) {
		snd_delete(squish_sound);
		squish_sound = 0;
	}
	if (morph_down_sound) {
		snd_delete(morph_down_sound);
		morph_down_sound = 0;
	}
	if (morph_up_sound) {
		snd_delete(morph_up_sound);
		morph_up_sound = 0;
	}
	if (morph_down_sound2) {
		snd_delete(morph_down_sound2);
		morph_down_sound2 = 0;
	}
	if (morph_up_sound2) {
		snd_delete(morph_up_sound2);
		morph_up_sound2 = 0;
	}
	if (hyper_sound) {
		snd_delete(hyper_sound);
		hyper_sound = 0;
	}
	if (vapor_sound) {
		snd_delete(vapor_sound);
		vapor_sound = 0;
	}
	if (swipe_sound) {
		snd_delete(swipe_sound);
		swipe_sound = 0;
	}
	if (damage_effect) {
		delete damage_effect;
		damage_effect = 0;
	}
}

void class_12b838::s_handler()
{
	if (flags.restored) {
		vf_205();
		flags.restored = false;
	}
	if (field_a14 | flags.dormant) {
		class_137378::s_handler();
		return;
	}
	class_137378::s_handler();
	vf_147();
	vf_148();
}

void class_12b838::vf_147()
{
	player = game_module->sub_e7060(server);
	if (!player)
		return;
	if (morph && morph->active)
		return;
	if (!field_b71 && !flags.alert) {
		if (state != 1) {
			state = 1;
			sub_2ea30(0.0f, false);
		}
		next_turn_time = (float)server->loc_time + 2.0f;
		return;
	}
	flags.turn_clear = vf_162();
	vf_149();
	if (flags.want_turn && flags.turn_clear) {
		if (flags.alert)
			state = 13;
		else
			state = 12;
		flags.want_turn = false;
		flags.arrived = true;
	}
}

void class_12b838::vf_148()
{
	if (sent_anim != anim || flags.resend) {
		send_byte(0x81);
		int n = anim;
		net_send(&n, sizeof(n), true);
		net_send(&mass.r_position, sizeof(vec3_t), true);
		net_send(&mass.c_rotation, sizeof(vec3_t), true);
		net_send(&mass.position_velocity, sizeof(vec3_t), true);
		net_send(&destination, sizeof(vec3_t), true);
		sent_anim = anim;
		flags.resend = false;
	}
}

void class_12b838::c_handler()
{
	if (flags.restored) {
		vf_205();
		flags.restored = false;
	}
	if (field_a14 || flags.dormant) {
		class_137378::c_handler();
		return;
	}
	player = game_module->sub_e7060(server);
	if (!player)
		return;
	class_137378::c_handler();
	if (morph_uid != -1) {
		spawn_search("s=%d?u=%d", sid, morph_uid);
		entity_t *e = spawn_search_get();
		if (e && (e->type & 2) && (e->type_user & 0x20)) {
			vf_210((class_12b838 *)e);
			morph_uid = -1;
		}
		spawn_search_stop();
	}
	if (morph && morph->active == true)
		vf_208();
	if (hyper_mode && hyper_mode->active == true)
		vf_212();
	sub_33e60();
	if (flags.knocked_back)
		sub_2f210();
	if (damage_effect) {
		if (!damage_effect->sub_cc780()) {
			delete damage_effect;
			damage_effect = 0;
		} else {
			damage_effect->sub_cc7b0(server);
		}
	}
	float now = get_time();
	if (flags.dead) {
		if (flags.alarm_others && on_ground && !flags.knocked_back) {
			vf_197(mass.r_position);
			flags.alarm_others = false;
		}
		vf_168();
		vf_200();
		if (draw_enabled && fade_time != 0.0f && now > fade_time) {
			float alpha = 1.0f - (now - fade_time) * fade_rate;
			field_b64 = alpha;
			if (alpha > 0.01f) {
				set_alpha(alpha);
			} else {
				draw_enabled = false;
				field_b80 = 1;
			}
		}
		if (field_b80 > -1 && field_b80-- < 1 && !replicated)
			vf_193();
		return;
	}
	sounds.update(server, get_world_pos());
	if (flags.idle_pending && now > idle_time) {
		flags.idle_pending = false;
		vf_186();
	}
	vf_168();
	vf_200();
	vf_185();
	if (flags.punch_flash && punch_flash_time != 0.0f && punch_flash_time < get_time()) {
		punch_flash_time = 0.0f;
		object_e *flash = (object_e *)game_module->sub_e9120(server, classname_punch_flash, 0);
		if (flash) {
			flash->mass.r_position = punch_flash_pos;
			mass.axial.matrix.mult_point(&flash->mass.r_position);
			flash->init();
		}
	}
	if (gun_light && gun_light->state) {
		float time = server->loc_time;
		switch (gun_light->state) {
		case 1:
			if (time > gun_light->time) {
				gun_light->state = 2;
				gun_light->time = time + 0.05f;
				gun_light->light->activate.send(sid, uid, 1);
				gun_light->light->mass.r_position = gun_light->position;
				gun_light->light->set_transforms_dirty();
			}
			break;
		case 2:
			if (time > gun_light->time) {
				gun_light->state = 0;
				gun_light->light->activate.send(sid, uid, 0);
			}
			break;
		}
	}
	if (damage_effect) {
		if (!damage_effect->sub_cc780()) {
			delete damage_effect;
			damage_effect = 0;
		} else {
			damage_effect->sub_cc7b0(server);
		}
	}
}

void class_12b838::vf_107(double time, unsigned char type)
{
	player = game_module->sub_e7060(server);
	switch (type) {
	case 1:
		vf_109(think_time + get_time(), 1);
		if (!flags.dead && !field_a14 && flags.sees_player)
			sub_2ea30(20.0f, false);
		break;
	case 2:
		vf_109(think_time + get_time(), 2);
		if (flags.dead || field_a14)
			break;
		if (field_b71) {
			if (!flags.bit_30 && flags.sees_player && flags.alert && player && !vf_156() && !vf_157())
				game_module->sub_e6cf0(server)->monster_seen(this, 1);
			if (player) {
				if (player->sub_7e050())
					flags.sees_player = false;
				else
					flags.sees_player = vf_161(player);
				if (!flags.sees_player && !flags.alert && get_world_pos().dist_squared(player->mass.r_position) < 90000.0f)
					sub_2ea30(20.0f, false);
			}
		} else {
			flags.sees_player = false;
		}
		break;
	}
}

void class_12b838::vf_149()
{
	if (state == 18) {
		if (anim == 65) {
			state = 3;
			flags.arrived = true;
		}
		return;
	}
	if (hyper_mode && hyper_mode->active && vf_181(0))
		vf_182(vf_184(-1));
	if (state >= 16)
		return;
	if (alert_time > 0.0f)
		alert_time -= (float)server->loc_tdelta;
	else
		sub_2ea30(0.0f, false);
	if (!gravity_disabled && !on_ground && anim != 17 && anim != 18 && anim < 42 && state != 13) {
		state = 9;
		return;
	}
	if (!gravity_disabled && !on_ground)
		return;
	if (!gravity_disabled && on_ground && (anim == 17 || anim == 18 || anim >= 42)) {
		vf_182(mass.r_position);
		if (flags.alert)
			state = 3;
		else
			state = 1;
		return;
	}
	if (flags.alert)
		vf_150();
	else
		vf_154();
	vf_166();
	vf_165();
}

void class_12b838::vf_154()
{
	vec3_t dest;
	int r = rand() & 0x1ff;
	switch (path_type) {
	case 0:
		flags.moving = false;
		state = 1;
		if (r == 0)
			state = 2;
		break;
	case 2:
		if (vf_181(0)) {
			if (path_index + path_step == path_point_count)
				path_index = 0;
			else if (path_index + path_step < 0)
				path_index = path_point_count + path_step;
			else
				path_index += path_step;
			dest = vf_184(path_index);
			vf_182(dest);
		}
		if (state != 12)
			state = 5;
		break;
	case 1:
		if (vf_181(0)) {
			dest = vf_184(-1);
			vf_182(dest);
		}
		if (state != 12)
			state = 5;
		break;
	case 3:
		if (next_state_time < get_time() || (anim >= 15 && anim <= 16 && vf_181(0))) {
			if (state == 1) {
				dest = vf_184(-1);
				vf_182(dest);
				if (state != 12) {
					if (vec3_cmp(destination, mass.r_position) == 1) {
						state = 5;
					} else {
						state = 1;
						if (r == 0)
							state = 2;
					}
				}
				double now = server->loc_time;
				next_state_time = (float)now + sub_35420(5.0f);
			} else {
				if (anim != 13 && anim != 14 && state != 12 && state != 13) {
					vf_182(mass.r_position);
					state = 1;
					if (r == 0)
						state = 2;
				}
				double now = server->loc_time;
				next_state_time = (float)now + sub_35420((rand() & 3) + state_change_time);
			}
		}
		break;
	case 4:
		if (vf_181(0)) {
			if (path_step + path_index == path_point_count) {
				path_type = 0;
				state = 1;
				return;
			}
			dest = vf_184(-1);
			vf_182(dest);
		}
		if (state != 12)
			state = 5;
		break;
	case 5:
		if (vf_181(0)) {
			if (path_step + path_index == path_point_count) {
				vf_105(&mass.r_position, path_point[0]);
				set_transforms_dirty();
				path_index = 1;
			}
			dest = vf_184(-1);
			vf_182(dest);
		}
		if (state != 12)
			state = 5;
		break;
	}
}

void class_12b838::vf_150()
{
	if (is_turning())
		return;
	if (anim >= 24 && anim <= 40) {
		vf_152();
		return;
	}
	if (!vf_158(player->mass.r_position)) {
		vf_153();
		return;
	}
	if (!vf_156() && !vf_157() && (!hyper_mode || !hyper_mode->active)) {
		if (flags.sees_player)
			vf_152();
		else
			vf_151();
	} else {
		vf_151();
	}
}

void class_12b838::vf_152()
{
	float now = get_time();
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	float d = dist_xz_sq(mass.r_position, player->mass.r_position);
	if (d < ranged_dist * ranged_dist && d > melee_dist * melee_dist) {
		if (!(anim >= 24 && anim <= 40) && now > next_attack_time)
			state = 14;
		else
			state = 3;
	} else if (d <= melee_dist * melee_dist) {
		if (!(anim >= 24 && anim <= 40) && now > next_attack_time)
			state = 15;
		else
			state = 3;
	} else {
		if (vf_181(0)) {
			vec3_t dir;
			ypr_2_cartes(&dir, mass.c_rotation);
			vf_182(mass.r_position + dir * 50.0f);
		}
		state = 6;
	}
}

void class_12b838::vf_153()
{
	if (!is_turning() && flags.turn_clear) {
		flags.want_turn = true;
		flags.arrived = true;
	} else {
		vf_151();
	}
}

void class_12b838::vf_151()
{
	float now = get_time();
	if (!flags.blocked) {
		if (next_state_time <= now) {
			bool walking = anim >= 15 && anim <= 16;
			if (!walking) {
				if (vf_181(0)) {
					vec3_t dir;
					ypr_2_cartes(&dir, mass.c_rotation);
					vf_182(mass.r_position + dir * 133.0f);
				}
				state = 6;
			} else if (vf_158(player->mass.r_position)) {
				vf_182(mass.r_position);
				state = 3;
			} else {
				vf_182(mass.r_position);
				if (!is_turning() && flags.turn_clear)
					flags.want_turn = true;
			}
			next_state_time = sub_35420(((rand() & 2) + state_change_time) * 0.5f) + now;
		}
	} else {
		vf_182(mass.r_position);
		state = 3;
		if (next_state_time < now) {
			if (!is_turning() && flags.turn_clear)
				flags.want_turn = true;
			next_state_time = sub_35420(((rand() & 2) + state_change_time) * 0.5f) + now;
		}
	}
}

void class_12b838::vf_168()
{
	switch (state) {
	case 0:
		vf_169();
		break;
	case 1:
	case 2:
	case 3:
		vf_170();
		break;
	case 5:
		vf_171();
		break;
	case 12:
	case 13:
		vf_172();
		break;
	case 20:
		vf_173();
		break;
	case 6:
		vf_174();
		break;
	case 14:
	case 15:
		vf_175();
		break;
	case 16:
	case 17:
		vf_176();
		break;
	case 18:
		vf_177();
		break;
	case 7:
	case 8:
		vf_178();
		break;
	case 19:
		vf_179();
		break;
	}
}

void class_12b838::vf_170()
{
	if (next_anim == 5 && anim != 5)
		return;
	if (anim != 0) {
		if (state == 1) {
			next_anim = 1;
		} else if (state == 2) {
			if (anim != 2 && anim != 3 && anim != 4) {
				int r = rand() % 99;
				if (r < 33)
					next_anim = 2;
				else
					next_anim = r < 66 ? 3 : 4;
				if (!vf_206()->get_anim(next_anim, 0))
					next_anim = 1;
			} else {
				next_anim = 1;
			}
		} else if (state == 3) {
			if (next_anim != 41)
				next_anim = 6;
		}
	} else {
		next_anim = 1;
	}
}

void class_12b838::vf_171()
{
	next_anim = 15;
}

void class_12b838::vf_172()
{
	if (state != 12) {
		next_anim = 14;
	} else {
		next_anim = 13;
	}
}

void class_12b838::vf_173()
{
	if (death_type == 0) {
		next_anim = 60;
	} else if (death_type == 2) {
		next_anim = 61;
	} else if (death_type == 1) {
		next_anim = 62;
	} else if (death_type == 3) {
		if (next_anim != 63) {
			next_anim = 63;
			unsigned int part = skmod_get_part_count(model_inst);
			const char *shader = vapor_shader;
			while (part) {
				part--;
				set_part_skin(part, shader);
				skmod_set_model_draw_time(model_inst, part, 0);
			}
			for (int i = 0; i < attachment_count; i++) {
				part = skmod_get_part_count(attachments[i]);
				while (part) {
					part--;
					skmod_set_shader_by_name(attachments[i], shader, part);
					skmod_set_model_draw_time(attachments[i], part, 0);
				}
			}
			gravity_disabled = true;
			fade_rate = 1.42f;
			fade_time = server->loc_time;
		}
	}
}

void class_12b838::vf_174()
{
	next_anim = 16;
}

void class_12b838::vf_175()
{
	if (state == 14) {
		next_anim = 27;
	} else {
		next_anim = 33;
	}
}

void class_12b838::vf_176()
{
	next_anim = 64;
}

void class_12b838::vf_177()
{
	next_anim = 65;
}

void class_12b838::vf_178()
{
	if (monst_type != 7) {
		next_anim = 17;
	}
}

void class_12b838::sub_2ea30(float time, bool set)
{
	if (time > 0.0f) {
		if (field_b71) {
			if (!flags.alert && !flags.boss) {
				if (monst_type == 10) {
					if (!(rand() & 3)) {
						sounds.request(MSND_NOTICE);
						next_anim = 5;
					}
				} else {
					sounds.request(MSND_NOTICE);
				}
			}
			flags.alert = true;
			if (set)
				alert_time = time;
			else if (alert_time < time)
				alert_time = time;
		}
	} else {
		alert_time = 0.0f;
		flags.alert = false;
	}
}

void class_12b838::touch(colldesc_t *desc)
{
	class_137378::touch(desc);
	class_137000 *other = (class_137000 *)desc->entity;
	if (vf_145() && (other->type & 2) && (other->type_user & 0x100)) {
		actor_player_e *who = (actor_player_e *)other;
		if (flags.dead)
			return;
		if (morph && morph->active)
			return;
		if (who->field_111c->health <= 0)
			return;
		sub_2ea30(20.0f, false);
		if (hyper_mode && hyper_mode->active == true) {
			if (vf_158(who->mass.r_position))
				flags.want_turn = true;
			who->vf_102(2, 5.0f, who->mass.r_position - mass.r_position, this, this);
		} else if (!vf_156() && !vf_157()) {
			state = 3;
			vf_182(mass.r_position);
			stop();
			next_state_time = (float)server->loc_time + 1.0f;
			if (!damage_effect) {
				vptrlist_t::node_t *node = who->field_eb4->get_first();
				while (node) {
					vptrlist_t::node_t *p = node;
					node = node->next;
					if (((damage_effect_t *)p->ptr)->sub_cc770() == 8) {
						vf_102(8, 5.0f, vec3_t(0.0f, 0.0f, 0.0f), who, who);
						break;
					}
				}
			}
		}
	}
	if (!(other->type & 0x100))
		return;
	game_material_t *material = (game_material_t *)material_get_data(desc->material_idx);
	if ((other->type & 0x200000) && (other->type_user & 0x400)) {
		double now = server->loc_time;
		if (now - field_b78 > 0.33f) {
			vec3_t point;
			if (vf_100()[1] < -5.0f) {
				if (material)
					material->play_footland(get_world_pos());
				mass.axial.inverse.mult_point(&point, desc->local_pos);
				sub_8e900(point + vec3_t(-mass.dimensions[0], 0.0f, 0.0f), vec3_t(-1.0f, 0.0f, 0.0f), desc);
				sub_8e900(point + vec3_t(mass.dimensions[0], 0.0f, 0.0f), vec3_t(1.0f, 0.0f, 0.0f), desc);
				sub_8e900(point + vec3_t(0.0f, 0.0f, -mass.dimensions[2]), vec3_t(0.0f, 0.0f, -1.0f), desc);
				sub_8e900(point + vec3_t(0.0f, 0.0f, mass.dimensions[2]), vec3_t(0.0f, 0.0f, 1.0f), desc);
			} else if (vf_100().length_squared() > 0.001f) {
				tmatcher_t matcher;
				matcher.reset_rules(false);
				matcher.accept_superset(0x200000, 0x400, true);
				vec3_t hit;
				if (phys_ray_collide(server, mass.r_position + vec3_t(0.0f, mass.dimensions[1], 0.0f), mass.r_position - vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f), &hit, &matcher, &matcher)) {
					mass.axial.inverse.mult_point(&hit);
					sub_8e900(hit + vec3_t(0.0f, 0.0f, mass.dimensions[2] * 0.5f), vec3_t(0.0f, 0.0f, -1.0f), desc);
				}
			}
			field_b78 = server->loc_time;
		}
	}
}

void class_12b838::sub_2f1b0(vec3_t direction, int speed)
{
	knock_back = direction;
	knock_back.normalize_fast();
	knock_back *= (float)speed;
	flags.knocked_back = true;
}

void class_12b838::sub_2f210()
{
	float time = server->loc_tdelta;
	if (knock_back.length_squared() > 0.001f) {
		if (gravity_disabled)
			set_delta(knock_back * time);
		else
			move_along_ground(knock_back * time);
		vec3_t dir = knock_back;
		dir.normalize_fast();
		dir.negate();
		vec3_t rest;
		rest = dir * 800.0f * time + knock_back;
		if ((rest - knock_back).length_squared() > knock_back.length_squared())
			knock_back.set(0.0f, 0.0f, 0.0f);
		else
			knock_back = rest;
	} else {
		flags.knocked_back = false;
	}
}

void class_12b838::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (server->flags & 8) {
		int n;
		send_byte(0x82);
		net_send(&type, sizeof(type), true);
		net_send(&damage, sizeof(damage), true);
		net_send(&direction, sizeof(direction), true);
		n = 0;
		if (source) {
			if ((source->type & 1) && !vf_158(source->mass.r_position))
				n |= 1;
			if (source->get_classname() == classname_actor_proj_prpg || (source->get_classname() == classname_actor_proj_pbomb && source->get_world_pos().dist(mass.r_position) <= ((class_12d858 *)source)->damage_radius))
				n |= 4;
			if (source->get_classname() == classname_actor_proj_pbomb)
				n |= 8;
			if (source->get_classname() == classname_actor_proj_plasma && ((actor_proj_plasma_e *)source)->finger_count > 0)
				n |= 2;
		}
		net_send(&n, sizeof(n), true);
		if (owner)
			n = owner->uid;
		else
			n = -1;
		net_send(&n, sizeof(n), true);
	}
}

void class_12b838::vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who)
{
	float old_health = health;
	bool in_front = !(how & 1);
	float reward;
	if (type == 1) {
		if (flags.shrunk)
			reward = 1.0f;
		else
			reward = health_reward * 2.0f;
	} else {
		reward = health_reward;
	}
	if (flags.dead && (type == 7 || type == 8 || type == 6))
		return;
	switch (type) {
	case 3:
		if (flags.shrunk && !(health <= 0.0f) && (!morph || !morph->active)) {
			morph_health -= damage;
			if (morph_health <= 0.0f) {
				morph_health = 0.0f;
				if ((server->flags & 8) && !morph->requested)
					vf_209();
			}
		}
		break;
	case 4:
		if (!flags.shrunk && !(health <= 0.0f) && (!morph || !morph->active) && (!hyper_mode || !hyper_mode->active)) {
			morph_health -= damage;
			if (morph_health <= 0.0f) {
				if (!flags.dead && who == game_module->sub_e7060(server))
					game_module->sub_e7060(server)->sub_792f0(1, 0, (int)reward, true, false);
				morph_health = 0.0f;
				if (flags.explodes)
					vf_213();
				else if ((server->flags & 8) && !morph->requested)
					vf_209();
			} else {
				sub_2ea30(20.0f, false);
				if (player) {
					vec3_t look_at;
					if (!flags.shrunk)
						look_at = player->mass.r_position - mass.r_position;
					else
						look_at = mass.r_position - player->mass.r_position;
					look_at[1] = 0.0f;
					look_at.normalize();
					look_at[0] += mass.r_position[0];
					look_at[1] += mass.r_position[1];
					look_at[2] += mass.r_position[2];
					if (flags.turn_clear && !is_turning() && !vf_158(look_at))
						flags.want_turn = true;
				}
			}
		}
		break;
	default:
		if (damage > 0.0f) {
			if (health > 0.0f) {
				if (flags.face_attacker && anim >= 15 && anim <= 16) {
					vf_182(mass.r_position);
					state = 3;
				}
				if (player) {
					vec3_t look_at;
					if (!flags.shrunk)
						look_at = player->mass.r_position - mass.r_position;
					else
						look_at = mass.r_position - player->mass.r_position;
					look_at[1] = 0.0f;
					look_at.normalize();
					look_at += mass.r_position;
					if (flags.turn_clear && !is_turning() && !vf_158(look_at))
						flags.want_turn = true;
				}
				sub_2ea30(20.0f, false);
				if (in_front)
					hurt_anim = 56;
				else
					hurt_anim = 58;
			}
			health -= damage;
		}
		if (flags.boss)
			game_module->sub_e7f30((int)health);
		if (health <= 0.0f) {
			if (!flags.dead && !flags.shrunk)
				sub_2f1b0(dir, 350);
			if (!flags.dead && who == game_module->sub_e7060(server))
				game_module->sub_e7060(server)->sub_792f0(1, 0, (int)reward, true, false);
			bool gib = (how & 4) != 0;
			if (!gib)
				gib = type == 9 && flags.shrunk;
			int chance;
			if (how & 2)
				chance = -1;
			else
				chance = rand() % 100 + 1;
			if (flags.shrunk && type == 1) {
				flags.stomped = true;
				snd_position(squish_sound, get_world_pos());
				snd_play(squish_sound);
			}
			vf_192(gib, in_front, chance, type);
			if (death_type == 3) {
				snd_position(vapor_sound, get_world_pos());
				snd_play(vapor_sound);
			} else if (death_type == 2 && who == game_module->sub_e7060(server) && ((actor_player_e *)who)->field_c1c == 4) {
				death_type = 0;
			}
			if (!flags.bit_30) {
				if (!flags.explodes && (how & 8))
					game_module->sub_e6cf0(server)->monster_seen(this, 4);
				if (gib || (old_health > -30.0f && flags.gibbed))
					game_module->sub_e6cf0(server)->monster_seen(this, 3);
				else if (old_health > 0.0f)
					game_module->sub_e6cf0(server)->monster_seen(this, 2);
			}
		} else {
			flags.hurt = true;
			field_c7c = V_MIN(1.0f, damage + field_c7c);
			if (type == 1)
				sub_2f1b0(dir, 300);
			sounds.request(MSND_PAIN);
		}
		if (!damage_effect && damage_effect_t::sub_cc360(type)) {
			damage_effect = new damage_effect_t;
			damage_effect->sub_cc420(this, type, 2.5f);
		}
		break;
	}
}

void class_12b838::vf_192(bool gib, bool in_front, int chance, int type)
{
	if (!dead.value)
		dead.send(sid, uid, 1);
	type_user |= 0x80;
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
	if (hyper_sound && snd_playing(hyper_sound))
		snd_stop(hyper_sound);
	if (flags.gun_light && gun_light && gun_light->state) {
		gun_light->state = 0;
		gun_light->light->activate.send(sid, uid, 0);
	}
	if (flags.boss)
		game_module->sub_e7f10(0, 0, 0);
	if (flags.dead) {
		vf_194(gib);
		return;
	}
	if (talker_mgr) {
		talker_mgr->remove(this, false);
		talker_mgr = 0;
	}
	fade_time = (float)server->loc_time + 1.0f;
	gravity_disabled = false;
	if (player)
		player->field_111c->kills += 1.0f;
	vf_189();
	sounds.play(MSND_DEATH);
	state = 20;
	if (type == 10 && chance == -1)
		death_type = 3;
	else if (anim >= 24 && anim <= 40)
		death_type = 2;
	else if (!in_front)
		death_type = 1;
	else
		death_type = 0;
	if (!flags.dead && death_type != 3 && !flags.explodes)
		flags.alarm_others = true;
	flags.dead = true;
	if (gib || health <= -30.0f)
		vf_194(gib);
}

void class_12b838::vf_194(bool gib)
{
	if (!flags.gibbed && death_type != 3 && (gib || !(health > -30.0f))) {
		if (!flags.explodes) {
			if (atoi(cvar_get("g_gore")->get_value())) {
				actor_gibs_e *gibs = (actor_gibs_e *)game_module->sub_e9120(server, classname_actor_gibs, 0);
				if (gibs) {
					gibs->sub_6b5c0("chunks");
					gibs->spread = true;
					gibs->space = mass.dimensions;
					gibs->force_multiplier = 1.0f;
					gibs->size_min = 0.5f;
					gibs->size_max = 1.5f;
					gibs->flare_degree = 180.0f;
					gibs->amount_min = 15;
					gibs->amount_max = 15;
					gibs->mass.r_position = mass.r_position;
					gibs->puss = flags.bit_14;
					gibs->init();
				}
				flags.gibbed = true;
				draw_enabled = false;
				field_b80 = 1;
			}
		} else {
			flags.gibbed = true;
			vf_188();
		}
		mass.physics = 0;
	}
}

void class_12b838::vf_193()
{
	srv_kill(server, this);
}

void class_12b838::vf_197(const vec3_t &position)
{
	monst_alert_t alert;
	alert.kind = 3;
	alert.position = position;
	alert.monster = this;
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x40);
	class_12b838 *monst;
	while ((monst = (class_12b838 *)spawn_search_get()) != 0) {
		if (!(position.dist_squared(monst->get_world_pos()) > 250000.0f))
			monst->vf_190(&alert);
	}
	spawn_search_stop();
}

void class_12b838::vf_190(const monst_alert_t *alert)
{
	if (flags.dead)
		return;
	monst_event_t data;
	switch (alert->kind) {
	case 1:
		data.position = alert->position;
		sub_33d50(0.1f, 0, &data);
		break;
	case 0:
		data.position = alert->position;
		sub_33d50(0.1f, 1, &data);
		break;
	}
}

void class_12b838::vf_185()
{
	float time = server->loc_tdelta;
	float speed;
	switch (anim) {
	case 15:
		speed = move_speed * walking_speed;
		break;
	case 16:
	case 19:
	case 20:
	case 23:
		speed = move_speed * running_speed;
		break;
	default:
		speed = 0.0f;
		break;
	}
	if (hyper_mode && hyper_mode->active == true)
		speed *= hyper_mode->speed;
	if (speed != field_c38) {
		field_c38 = speed;
		vf_183(speed);
	}
	vec3_t delta = velocity * time;
	if (flags.moving) {
		if (get_world_pos().dist_squared(destination) <= delta.length_squared()) {
			delta = destination - get_world_pos();
			flags.moving = false;
			flags.arrived = true;
			next_state_time = server->loc_time;
			velocity.set(0.0f, 0.0f, 0.0f);
			field_c38 = 0.0f;
		}
	}
	if (gravity_disabled)
		set_delta(delta);
	else
		move_along_ground(delta);
}

vec3_t class_12b838::vf_100()
{
	if (owner && (owner->type & 2))
		return velocity + ((class_137000 *)owner)->vf_100();
	return velocity;
}

void class_12b838::sub_305b0()
{
	vec3_t from, to;
	from[0] = to[0] = 0.0f;
	from[1] = mass.dimensions[1];
	to[1] = -mass.dimensions[1];
	from[2] = to[2] = 0.0f;
	from += mass.r_position;
	to += mass.r_position;
	vec3_t size(mass.dimensions[0], 0.1f, mass.dimensions[2]);
	vec3_t hit;
	if (phys_bound_collide(server, from, to, size, &hit, &mass.stop_matcher, &mass.stop_matcher))
		mass.r_position[1] = hit[1] - to[1] + mass.r_position[1] + 0.1f;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	set_transforms_dirty();
}

bool class_12b838::sub_30690(const vec3_t &position)
{
	vec3_t from;
	from = position;
	vec3_t to;
	to[0] = from[0];
	to[1] = from[1] + 0.1f;
	to[2] = from[2];
	if (!server->pending_signal && phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher))
		return false;
	return true;
}

bool class_12b838::vf_156()
{
	if (!player)
		return false;
	bool above = false;
	if (player->on_ground) {
		if (player->mass.r_position[1] - player->mass.dimensions[1] > mass.dimensions[1] + mass.r_position[1])
			above = true;
	} else if (player->field_e10 + 1.5f > (float)server->loc_time) {
		if (player->field_e6c[1] - player->mass.dimensions[1] > mass.dimensions[1] + mass.r_position[1])
			above = true;
	}
	return above;
}

bool class_12b838::vf_157()
{
	if (!player)
		return false;
	bool below = false;
	if (player->mass.dimensions[1] + player->mass.r_position[1] < mass.r_position[1] - mass.dimensions[1])
		below = true;
	return below;
}

bool class_12b838::vf_158(const vec3_t &point)
{
	vec3_t dir;
	ypr_2_cartes(&dir, mass.c_rotation);
	vec3_t to;
	to = point - get_world_pos();
	to.normalize_fast();
	if (vec3_dot(dir, to) < 0.0f)
		return false;
	return true;
}

bool class_12b838::vf_159(const vec3_t &point)
{
	return point[0] == get_world_pos()[0] && point[2] == get_world_pos()[2] && point[1] != get_world_pos()[1];
}

bool class_12b838::vf_160(object_e *object)
{
	matrix_t own, other;
	if (!object)
		return false;
	update_transforms();
	object->update_transforms();
	own.unify();
	own.translate(get_world_pos());
	other.unify();
	other.translate(object->get_world_pos());
	mass.bbox.transform(&own);
	object->mass.bbox.transform(&other);
	if (mass.bbox.intersect_trans(&object->mass.bbox) || mass.bbox.overlap_trans(&object->mass.bbox)
		|| object->mass.bbox.intersect_trans(&mass.bbox) || object->mass.bbox.overlap_trans(&mass.bbox))
		return true;
	return false;
}

bool class_12b838::vf_164()
{
	if (state == 14 || state == 15 || state == 13 || state == 12 || state == 1 || state == 2 || state == 3
		|| anim == 13 || anim == 14 || (anim >= 24 && anim <= 40))
		return false;
	bool found = false;
	vec3_t from;
	from = mass.r_position;
	vec3_t to, hit;
	ypr_2_cartes(&to, mass.c_rotation);
	to *= (scale * 50.0f);
	to += from;
	from = to;
	to[1] = from[1] - mass.dimensions[1] * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher);
	const vdatalist_t *list = phys_collide_history(server);
	if (list) {
		for (const vdatalist_t::node_t *pos = list->get_first(); pos; pos = list->get_next(pos)) {
			colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(pos);
			if (desc && (desc->entity->type & 0x100)) {
				found = true;
				break;
			}
		}
	}
	return !found;
}

void class_12b838::vf_165()
{
	if (gravity_disabled || state == 14 || state == 15 || state == 13 || state == 12 || state == 1 || state == 2 || state == 3
		|| anim == 13 || anim == 14 || (anim >= 24 && anim <= 40))
		return;
	flags.blocked = vf_164();
	if (flags.blocked) {
		if (anim != 15 && anim != 1 && (anim == 16 || anim == 6 || anim == 7))
			state = 3;
		else
			state = 1;
		vf_182(mass.r_position);
		if (specify_path)
			path_step = -path_step;
	}
}

void class_12b838::vf_166()
{
	if (state == 2 || state == 1 || state == 14 || state == 7 || state == 8 || anim == 17 || anim == 18 || anim >= 42 || is_turning())
		return;
	if (anim != 16 && anim != 15 && anim != 19 && flags.sees_player) {
		if (state == 6 && flags.bumped) {
			state = 3;
			flags.bumped = false;
		}
		return;
	}
	vec3_t from;
	from = mass.r_position;
	vec3_t to, hit;
	ypr_2_cartes(&to, mass.c_rotation);
	vec3_t size;
	size = mass.dimensions;
	to *= (scale * 50.0f);
	to += from;
	phys_bound_collide(server, from, to, size, &hit, &mass.stop_matcher, &mass.stop_matcher);
	vdatalist_t *history = phys_collide_history(server);
	if ((int)history->get_count() > 0) {
		colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(history->get_first());
		if (desc) {
			entity_t *entity = desc->entity;
			if (entity && ((entity->type & 0x100) || (entity->type & 2)) && entity != player && (entity->type_user ^ 0x8000)) {
				if (entity->type & 0x100) {
					vec3_t normal;
					game_module->sub_e7780(this, &normal);
					if (vec3_dot(normal, vec3_t(0.0f, 1.0f, 0.0f)) > 0.7f) {
						flags.bumped = false;
						return;
					}
				}
				field_ca8 = mass.r_position;
				vf_182(mass.r_position);
				if (specify_path)
					path_step = -path_step;
				if (flags.turn_clear) {
					flags.want_turn = true;
				} else {
					if (flags.alert)
						state = 3;
					else
						state = 1;
					flags.bumped = true;
				}
			}
		}
	}
}

void class_12b838::vf_167()
{
	if (!on_ground)
		flags.bit_15 = false;
	vec3_t from;
	from = mass.r_position;
	vec3_t to;
	to = mass.r_position;
	vec3_t hit;
	to[1] = mass.r_position[1] - 20.0f;
	phys_bound_collide(server, from, to, mass.dimensions, &hit, &mass.stop_matcher, &mass.stop_matcher);
	vdatalist_t *history = phys_collide_history(server);
	if ((int)history->get_count() > 0) {
		colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(history->get_first());
		if (desc) {
			entity_t *entity = desc->entity;
			if (entity && ((entity->type & 0x100) || (entity->type & 2)) && entity != player && (entity->type_user ^ 0x8000)) {
				if (entity->type & 0x100) {
					vec3_t normal;
					game_module->sub_e7780(this, &normal);
					if (vec3_dot(normal, vec3_t(0.0f, 1.0f, 0.0f)) < 0.99f)
						flags.bit_15 = true;
					else
						flags.bit_15 = false;
				}
			}
		}
	}
}

const char *class_12b838::vf_204()
{
	return "default_anims";
}

bool class_12b838::vf_162()
{
	float now = server->loc_time;
	bool clear = false;
	if (is_turning() || now < next_turn_time)
		return false;
	if (flags.alert)
		return true;
	vec3_t size;
	size = mass.dimensions;
	size *= 0.5f;
	vec3_t from, to;
	from = mass.r_position;
	from[1] += (size[1] * 0.5f);
	ypr_2_cartes(&to, mass.c_rotation);
	to *= (scale * -40.0f);
	to += from;
	colldesc_t *hit = phys_bound_test(server, from, to, size, &mass.stop_matcher, &mass.stop_matcher);
	if (!hit)
		clear = true;
	else if (hit->entity && (hit->entity->type & 2))
		clear = true;
	return clear;
}

bool class_12b838::vf_163()
{
	float now = server->loc_time;
	bool blocked = false;
	if (is_turning() || now < next_turn_time)
		return false;
	tmatcher_t matcher;
	matcher.reset_rules(true);
	matcher.deny_ptr(this);
	matcher.deny_superset(2, 0x1000, false);
	matcher.deny_superset(2, 0x400, false);
	matcher.deny_superset(2, 0x40, false);
	matcher.deny_superset(0x100, 0x20000, false);
	vec3_t size;
	size = mass.dimensions;
	size *= 0.5f;
	vec3_t from, to;
	from = mass.r_position;
	from[1] += (size[1] * 0.5f);
	ypr_2_cartes(&to, mass.c_rotation);
	to *= (scale * 100.0f);
	to += from;
	colldesc_t *hit = phys_bound_test(server, from, to, size, &matcher, &matcher);
	if (hit) {
		entity_t *entity = hit->entity;
		if (entity && ((entity->type & 0x100) || (entity->type & 2)) && flags.turn_clear)
			blocked = true;
	}
	return blocked;
}

void class_12b838::vf_155()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[0] *= -1.0f;
	direction[2] *= -1.0f;
	cartes_2_ypr(&mass.c_rotation, direction);
	if (vf_181(0)) {
		if (flags.alert)
			state = 3;
		else
			state = 1;
	} else {
		vf_182(destination);
		if (flags.alert)
			state = 6;
		else
			state = 5;
	}
	field_b44 = mass.c_rotation;
	set_transforms_dirty();
}

bool class_12b838::vf_161(object_e *object)
{
	if (!object || !field_b71)
		return false;
	if ((player->get_world_pos() - get_world_pos()).length_squared() > 1000000.0f)
		return false;
	tmatcher_t matcher;
	matcher.reset_rules(true);
	matcher.deny_ptr(this);
	matcher.deny_superset(2, 0x1000, false);
	matcher.deny_superset(2, 0x400, false);
	matcher.deny_superset(2, 0x40, false);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	if ((object->type & 2) && (object->type_user & 1)) {
		bool hidden = ((class_136e40 *)object)->field_a64 == 0;
		if (hidden)
			return false;
	}
	if (!field_b71)
		return false;
	float height = ((actor_model_e *)object)->get_height_scale();
	vec3_t from, to;
	from = mass.r_position;
	from[1] += eye_height;
	to = object->mass.r_position;
	if (height < 0.75f)
		to[1] -= height * object->mass.dimensions[1];
	vec3_t look = mass.c_rotation;
	ypr_2_cartes(&look, look);
	vec3_t direction = to - from;
	direction.normalize_fast();
	if ((direction ^ look) > 0.5) {
		vec3_t flat = direction;
		vec3_t flat_look = look;
		flat_look[1] = 0.0f;
		flat[1] = 0.0f;
		flat.normalize_fast();
		flat_look.normalize_fast();
		if (!(vec3_dot(flat, flat_look) < 0.92f)) {
			colldesc_t *hit = phys_ray_test(server, from, to, &matcher, &matcher);
			if (hit && (hit->entity == object || ((hit->entity->type & 2) && (hit->entity->type_user & 0x8000))))
				return true;
			to[1] -= height * object->mass.dimensions[1];
			hit = phys_ray_test(server, from, to, &matcher, &matcher);
			if (hit && (hit->entity == object || ((hit->entity->type & 2) && (hit->entity->type_user & 0x8000))))
				return true;
			to[1] += height * object->mass.dimensions[1] * 2.0f;
			hit = phys_ray_test(server, from, to, &matcher, &matcher);
			if (hit && (hit->entity == object || ((hit->entity->type & 2) && (hit->entity->type_user & 0x8000))))
				return true;
		}
	}
	return false;
}

bool class_12b838::vf_195()
{
	float old = get_height_scale();
	set_height_scale(1.0f);
	if (get_height_scale() != 1.0f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

bool class_12b838::vf_196()
{
	float old = get_height_scale();
	set_height_scale(0.6f);
	if (get_height_scale() != 0.6f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

void class_12b838::vf_106(unsigned char message)
{
	switch (message) {
	case 0x81:
		if (field_a14) {
			int n;
			vec3_t v;
			net_receive(&n, sizeof(n));
			net_receive(&v, sizeof(v));
			net_receive(&v, sizeof(v));
			net_receive(&v, sizeof(v));
			net_receive(&v, sizeof(v));
		} else {
			net_receive_u32((unsigned long *)&received_anim);
			net_receive(&mass.r_position, sizeof(mass.r_position));
			net_receive(&mass.c_rotation, sizeof(mass.c_rotation));
			net_receive(&mass.position_velocity, sizeof(mass.position_velocity));
			net_receive(&destination, sizeof(destination));
			set_transforms_dirty();
			field_c38 = 0.0f;
			velocity.set(0.0f, 0.0f, 0.0f);
		}
		break;
	case 0x82: {
		int type;
		float damage;
		vec3_t direction;
		int how;
		int n;
		net_receive(&type, sizeof(type));
		net_receive(&damage, sizeof(damage));
		net_receive(&direction, sizeof(direction));
		net_receive(&how, sizeof(how));
		net_receive(&n, sizeof(n));
		spawn_search("s=%d?u=%d", sid, n);
		entity_t *who = spawn_search_get();
		spawn_search_stop();
		vf_191(type, damage, direction, how, who);
		break;
	}
	case 0x83:
		flags.dormant = false;
		game_module->sub_e7f10((int)health, 0, 0);
		game_module->sub_e7f30((int)health);
		flags.bit_31 = true;
		break;
	case 0x84:
		net_receive_u32((unsigned long *)&morph_uid);
		break;
	}
}

void class_12b838::store_user_state(void *file)
{
	int version = 1;
	int none = -1;
	float now = server->loc_time;
	float time;
	bool playing;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &flags, sizeof(flags));
	vfs_write(file, &field_b80, sizeof(field_b80));
	vfs_write(file, &health, sizeof(health));
	vfs_write(file, &morph_health, sizeof(morph_health));
	vfs_write(file, &state, sizeof(state));
	vfs_write(file, &field_b98, sizeof(field_b98));
	vfs_write(file, &alert_time, sizeof(alert_time));
	time = field_bb8 - now;
	vfs_write(file, &time, sizeof(time));
	time = idle_time - now;
	vfs_write(file, &time, sizeof(time));
	time = next_attack_time - now;
	vfs_write(file, &time, sizeof(time));
	if (player)
		vfs_write(file, &player->uid, sizeof(player->uid));
	else
		vfs_write(file, &none, sizeof(none));
	time = next_state_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &death_type, sizeof(death_type));
	vfs_write(file, &scale, sizeof(scale));
	vfs_write(file, &attack_speed, sizeof(attack_speed));
	vfs_write(file, &move_speed, sizeof(move_speed));
	vfs_write(file, &anim_speed, sizeof(anim_speed));
	time = next_turn_time - now;
	vfs_write(file, &time, sizeof(time));
	if (fade_time != 0.0f) {
		time = fade_time - now;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &fade_time, sizeof(fade_time));
	}
	vfs_write(file, &fade_rate, sizeof(fade_rate));
	vfs_write(file, &path_index, sizeof(path_index));
	vfs_write(file, &path_step, sizeof(path_step));
	vfs_write(file, &destination, sizeof(destination));
	vfs_write(file, &home, sizeof(home));
	vfs_write(file, &next_anim, sizeof(next_anim));
	vfs_write(file, &sent_anim, sizeof(sent_anim));
	vfs_write(file, &anim, sizeof(anim));
	vfs_write(file, &received_anim, sizeof(received_anim));
	vfs_write(file, &hurt_anim, sizeof(hurt_anim));
	vfs_write(file, &field_c7c, sizeof(field_c7c));
	if (anim_handle) {
		playing = true;
		vfs_write(file, &playing, sizeof(playing));
		double age = skmod_get_time() - skmod_get_anim_parm(model_inst, anim_handle, 0);
		vfs_write(file, &age, sizeof(age));
	} else {
		playing = false;
		vfs_write(file, &playing, sizeof(playing));
	}
	if (hurt_anim_handle) {
		playing = true;
		vfs_write(file, &playing, sizeof(playing));
		double age = skmod_get_time() - skmod_get_anim_parm(model_inst, hurt_anim_handle, 0);
		vfs_write(file, &age, sizeof(age));
	} else {
		playing = false;
		vfs_write(file, &playing, sizeof(playing));
	}
	vfs_write(file, &field_ca8, sizeof(field_ca8));
	vfs_write(file, &knock_back, sizeof(knock_back));
	vfs_write(file, &events, sizeof(events));
	vfs_write(file, &event_count, sizeof(event_count));
	vfs_write(file, &event_first, sizeof(event_first));
	vfs_write(file, &event_free, sizeof(event_free));
	if (morph) {
		vfs_write(file, &morph->ground, sizeof(morph->ground));
		vfs_write(file, &morph->time, sizeof(morph->time));
		vfs_write(file, &morph->target_level, sizeof(morph->target_level));
		vfs_write(file, &morph->dimensions, sizeof(morph->dimensions));
		vfs_write(file, &morph->scale, sizeof(morph->scale));
		vfs_write(file, &morph->requested, sizeof(morph->requested));
		vfs_write(file, &morph->active, sizeof(morph->active));
		vfs_write(file, &morph->finished, sizeof(morph->finished));
		vfs_write(file, &morph->appears, sizeof(morph->appears));
		vfs_write(file, &morph->vanishes, sizeof(morph->vanishes));
		vfs_write(file, &morph->glows, sizeof(morph->glows));
		if (morph_partner)
			vfs_write(file, &morph_partner->uid, sizeof(morph_partner->uid));
		else
			vfs_write(file, &none, sizeof(none));
		vfs_write(file, &morph_uid, sizeof(morph_uid));
		vfs_write(file, &morph_glow->color, sizeof(morph_glow->color));
	}
	if (hyper_mode) {
		vfs_write(file, &hyper_mode->time, sizeof(hyper_mode->time));
		vfs_write(file, &hyper_mode->spark_delay, sizeof(hyper_mode->spark_delay));
		vfs_write(file, &hyper_mode->smoke_delay, sizeof(hyper_mode->smoke_delay));
		vfs_write(file, &hyper_mode->active, sizeof(hyper_mode->active));
		vfs_write(file, &hyper_mode->finished, sizeof(hyper_mode->finished));
	}
	if (punch_flash_time != 0.0f) {
		time = punch_flash_time - now;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &punch_flash_time, sizeof(punch_flash_time));
	}
	if (damage_effect && damage_effect->get_time() > 0.0f) {
		none = damage_effect->sub_cc770();
		time = damage_effect->get_time();
		vfs_write(file, &none, sizeof(none));
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &none, sizeof(none));
	}
	class_137378::store_user_state(file);
	flags.resend = true;
}

void class_12b838::restore_user_state(void *file)
{
	int version;
	int id;
	float time;
	bool playing;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &flags, sizeof(flags));
	vfs_read(file, &field_b80, sizeof(field_b80));
	vfs_read(file, &health, sizeof(health));
	vfs_read(file, &morph_health, sizeof(morph_health));
	vfs_read(file, &state, sizeof(state));
	vfs_read(file, &field_b98, sizeof(field_b98));
	vfs_read(file, &alert_time, sizeof(alert_time));
	vfs_read(file, &field_bb8, sizeof(field_bb8));
	vfs_read(file, &idle_time, sizeof(idle_time));
	vfs_read(file, &next_attack_time, sizeof(next_attack_time));
	vfs_read(file, &id, sizeof(id));
	if (id != -1) {
		spawn_search("s=%d?u=%d", sid, id);
		player = (actor_player_e *)spawn_search_get();
		spawn_search_stop();
	} else {
		player = 0;
	}
	vfs_read(file, &next_state_time, sizeof(next_state_time));
	vfs_read(file, &death_type, sizeof(death_type));
	vfs_read(file, &scale, sizeof(scale));
	vfs_read(file, &attack_speed, sizeof(attack_speed));
	vfs_read(file, &move_speed, sizeof(move_speed));
	vfs_read(file, &anim_speed, sizeof(anim_speed));
	vfs_read(file, &next_turn_time, sizeof(next_turn_time));
	vfs_read(file, &fade_time, sizeof(fade_time));
	vfs_read(file, &fade_rate, sizeof(fade_rate));
	vfs_read(file, &path_index, sizeof(path_index));
	vfs_read(file, &path_step, sizeof(path_step));
	vfs_read(file, &destination, sizeof(destination));
	vfs_read(file, &home, sizeof(home));
	vfs_read(file, &next_anim, sizeof(next_anim));
	vfs_read(file, &sent_anim, sizeof(sent_anim));
	vfs_read(file, &anim, sizeof(anim));
	vfs_read(file, &received_anim, sizeof(received_anim));
	vfs_read(file, &hurt_anim, sizeof(hurt_anim));
	vfs_read(file, &field_c7c, sizeof(field_c7c));
	// Until vf_205 the first two components of the velocity hold the ages of the animations.
	vfs_read(file, &playing, sizeof(playing));
	if (playing) {
		double age;
		vfs_read(file, &age, sizeof(age));
		velocity[0] = age;
	} else {
		velocity[0] = 3.37e38f;
	}
	vfs_read(file, &playing, sizeof(playing));
	if (playing) {
		double age;
		vfs_read(file, &age, sizeof(age));
		velocity[1] = age;
	} else {
		velocity[1] = 3.37e38f;
	}
	vfs_read(file, &field_ca8, sizeof(field_ca8));
	vfs_read(file, &knock_back, sizeof(knock_back));
	vfs_read(file, &events, sizeof(events));
	vfs_read(file, &event_count, sizeof(event_count));
	vfs_read(file, &event_first, sizeof(event_first));
	vfs_read(file, &event_free, sizeof(event_free));
	if (morph) {
		vfs_read(file, &morph->ground, sizeof(morph->ground));
		vfs_read(file, &morph->time, sizeof(morph->time));
		vfs_read(file, &morph->target_level, sizeof(morph->target_level));
		vfs_read(file, &morph->dimensions, sizeof(morph->dimensions));
		vfs_read(file, &morph->scale, sizeof(morph->scale));
		vfs_read(file, &morph->requested, sizeof(morph->requested));
		vfs_read(file, &morph->active, sizeof(morph->active));
		vfs_read(file, &morph->finished, sizeof(morph->finished));
		vfs_read(file, &morph->appears, sizeof(morph->appears));
		vfs_read(file, &morph->vanishes, sizeof(morph->vanishes));
		vfs_read(file, &morph->glows, sizeof(morph->glows));
		vfs_read(file, &id, sizeof(id));
		if (id != -1) {
			spawn_search("s=%d?u=%d", sid, id);
			morph_partner = (class_12b838 *)spawn_search_get();
			spawn_search_stop();
		} else {
			morph_partner = 0;
		}
		vfs_read(file, &morph_uid, sizeof(morph_uid));
		vfs_read(file, &morph_glow->color, sizeof(morph_glow->color));
	}
	if (hyper_mode) {
		vfs_read(file, &hyper_mode->time, sizeof(hyper_mode->time));
		vfs_read(file, &hyper_mode->spark_delay, sizeof(hyper_mode->spark_delay));
		vfs_read(file, &hyper_mode->smoke_delay, sizeof(hyper_mode->smoke_delay));
		vfs_read(file, &hyper_mode->active, sizeof(hyper_mode->active));
		vfs_read(file, &hyper_mode->finished, sizeof(hyper_mode->finished));
	}
	vfs_read(file, &punch_flash_time, sizeof(punch_flash_time));
	if (flags.dead) {
		type_user |= 0x80;
		dead.value = 1;
	}
	vfs_read(file, &id, sizeof(id));
	if (id != -1) {
		damage_effect = new damage_effect_t;
		vfs_read(file, &time, sizeof(time));
		damage_effect->sub_cc420(this, id, time);
	} else {
		damage_effect = 0;
	}
	class_137378::restore_user_state(file);
	flags.restored = true;
	flags.resend = true;
	if (flags.boss && flags.bit_31)
		send_byte(0x83);
}

void class_12b838::vf_205()
{
	float now = server->loc_time;
	anim_desc_t *desc;
	field_bb8 = now + field_bb8;
	idle_time = now + idle_time;
	next_attack_time = now + next_attack_time + 1.0f;
	next_state_time = now + next_state_time;
	next_turn_time = now + next_turn_time;
	if (fade_time != 0.0f)
		fade_time = now + fade_time;
	if (punch_flash_time != 0.0f)
		punch_flash_time = now + punch_flash_time;
	if (velocity[0] != 3.37e38f) {
		desc = vf_206()->get_anim(anim, 0);
		if (desc && desc->anim && model_inst) {
			anim_handle = skmod_add_animation(model_inst, desc->anim);
			if (anim_handle) {
				skmod_anim_priority(model_inst, anim_handle, desc->priority);
				skmod_set_anim_parm(model_inst, anim_handle, 4, desc->weight);
				skmod_set_anim_parm(model_inst, anim_handle, 6, desc->ease_in_time);
				skmod_set_anim_parm(model_inst, anim_handle, 5, desc->ease_in);
				skmod_set_anim_parm(model_inst, anim_handle, 8, desc->ease_out_time);
				skmod_set_anim_parm(model_inst, anim_handle, 7, desc->ease_out);
				skmod_set_anim_parm(model_inst, anim_handle, 3, desc->loop);
				skmod_set_anim_parm(model_inst, anim_handle, 2, anim_speed * desc->speed);
				skmod_set_anim_parm(model_inst, anim_handle, 0, skmod_get_time() - velocity[0]);
			}
		}
	}
	if (velocity[1] != 3.37e38f) {
		desc = vf_206()->get_anim(hurt_anim, 0);
		if (desc && desc->anim && model_inst) {
			hurt_anim_handle = skmod_add_animation(model_inst, desc->anim);
			if (hurt_anim_handle) {
				skmod_anim_priority(model_inst, hurt_anim_handle, desc->priority);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 4, desc->weight);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 6, desc->ease_in_time);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 5, desc->ease_in);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 8, desc->ease_out_time);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 7, desc->ease_out);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 3, desc->loop);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 0, skmod_get_time() - velocity[1]);
			}
		}
	}
	velocity.set(0.0f, 0.0f, 0.0f);
	if (hyper_mode && hyper_mode->active)
		sub_34f60();
}

void class_12b838::draw(const vec3_t &camera)
{
	class_137378::draw(camera);
	if (always_awake)
		field_b71 = true;
	if (health <= 0.0f) {
		if (state != 21 && model_inst) {
			skmod_set_model_enabled(model_inst, true);
			for (int i = 0; i < attachment_count; i++)
				skmod_set_model_enabled(attachments[i], true);
		}
		return;
	}
	if (damage_effect) {
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		damage_effect->sub_cca40(camera, server->loc_tdelta);
		rend_pop();
	}
	if (morph && morph->glows && rend_sphere_visible(get_world_pos(), mass.bsphere.radius)) {
		vec3_t offset;
		morph_glow->pos = get_world_pos();
		rend_get_camera(&offset);
		offset -= get_world_pos();
		offset.normalize_fast();
		offset *= 50.0f;
		morph_glow->pos += offset;
		rend_sprite(morph_shader, morph_glow->pos, 1.0f, 1, morph_glow, 1.0f, 1.0f, false, -1.0f);
	}
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type(PM_FRUSTUM);
		if (specify_path) {
			for (unsigned int i = 0; i < path_point_count - 1; i++)
				rend_line_plain(0xffffff, path_point[i], path_point[i + 1]);
		}
	}
}

void class_12b838::set_alpha(float alpha)
{
	if (death_type == 3) {
		if (model_inst) {
			float time = (float)server->loc_time - fade_time;
			int parts = skmod_get_part_count(model_inst);
			int bucket = 2;
			if (!(alpha < 1.0f))
				bucket = 0;
			unsigned long color = (int)(alpha * 255.0f);
			color |= ((((color << 8) | color) << 8) | color) << 8;
			int i;
			skmod_set_model_bucket(model_inst, bucket);
			for (i = 0; i < parts; i++) {
				skmod_set_color(model_inst, i, color);
				skmod_set_model_draw_time(model_inst, i, time);
			}
			for (i = 0; i < attachment_count; i++) {
				skmod_set_model_bucket(attachments[i], bucket);
				parts = skmod_get_part_count(attachments[i]);
				for (int j = 0; j < parts; j++) {
					skmod_set_color(attachments[i], j, color);
					skmod_set_model_draw_time(attachments[i], j, time);
				}
			}
		}
	} else {
		actor_model_e::set_alpha(alpha);
	}
}

void class_12b838::vf_200()
{
	float time = get_tdelta();
	anim_desc_t *desc;
	int new_anim;
	if (server->flags & 8)
		new_anim = vf_203();
	else
		new_anim = received_anim;
	if (vf_202(new_anim)) {
		vf_201(anim);
		if (anim_handle) {
			skmod_remove_anim(model_inst, anim_handle);
			anim_handle = 0;
		}
		bool turned = false;
		if (anim == 13 || anim == 14)
			turned = true;
		anim = new_anim;
		vf_199(new_anim);
		desc = vf_206()->get_anim(anim, 0);
		if (desc && desc->anim && model_inst) {
			anim_handle = skmod_add_animation(model_inst, desc->anim);
			if (anim_handle) {
				float ease_in_time = desc->ease_in_time;
				float ease_in = desc->ease_in;
				if (turned) {
					ease_in_time = 0.0f;
					ease_in = 1.0f;
				}
				skmod_anim_priority(model_inst, anim_handle, desc->priority);
				skmod_set_anim_parm(model_inst, anim_handle, 4, desc->weight);
				skmod_set_anim_parm(model_inst, anim_handle, 6, ease_in_time);
				skmod_set_anim_parm(model_inst, anim_handle, 5, ease_in);
				skmod_set_anim_parm(model_inst, anim_handle, 8, desc->ease_out_time);
				skmod_set_anim_parm(model_inst, anim_handle, 7, desc->ease_out);
				skmod_set_anim_parm(model_inst, anim_handle, 3, desc->loop);
				skmod_set_anim_parm(model_inst, anim_handle, 2, anim_speed * desc->speed);
			}
		}
	}
	if (flags.hurt && vf_180()) {
		if (hurt_anim_handle) {
			skmod_remove_anim(model_inst, hurt_anim_handle);
			hurt_anim_handle = 0;
		}
		desc = vf_206()->get_anim(hurt_anim, 0);
		if (desc && desc->anim && model_inst) {
			hurt_anim_handle = skmod_add_animation(model_inst, desc->anim);
			if (hurt_anim_handle) {
				skmod_anim_priority(model_inst, hurt_anim_handle, desc->priority);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 4, desc->weight);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 6, desc->ease_in_time);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 5, desc->ease_in);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 8, desc->ease_out_time);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 7, desc->ease_out);
				skmod_set_anim_parm(model_inst, hurt_anim_handle, 3, desc->loop);
			}
		}
	} else if (field_c7c >= 0.0f && hurt_anim_handle) {
		if (vf_180()) {
			skmod_set_anim_parm(model_inst, hurt_anim_handle, 4, field_c7c);
		} else {
			skmod_remove_anim(model_inst, hurt_anim_handle);
			hurt_anim_handle = 0;
		}
	}
	if (field_c7c > 0.0f && hurt_anim_handle)
		field_c7c -= time * 3.0f;
	if (field_c7c < 0.0f && hurt_anim_handle) {
		field_c7c = 0.0f;
		skmod_remove_anim(model_inst, hurt_anim_handle);
		hurt_anim_handle = 0;
	}
	flags.hurt = false;
}

void class_12b838::vf_199(int n)
{
	if (hyper_mode && hyper_mode->active == true)
		anim_speed *= hyper_mode->speed;
	else
		anim_speed = 1.0f;
	switch (n) {
	case 15:
	case 16:
		anim_speed *= move_speed;
		break;
	case 27:
		if (!flags.idle_pending) {
			flags.idle_pending = true;
			idle_time = (float)server->loc_time + idle_delay;
		}
		break;
	case 33:
		sub_33d50(melee_hit_delay, 2, 0);
		if (flags.punch_flash)
			punch_flash_time = (float)server->loc_time + melee_hit_delay;
		break;
	case 10:
		if (!(server->flags & 8))
			set_height_scale(0.6f);
		break;
	}
}

void class_12b838::vf_201(int n)
{
	switch (n) {
	case 13:
	case 14:
		if (server->flags & 8)
			vf_155();
		next_turn_time = get_time();
		if (monst_type != 11)
			next_turn_time += 1.0f;
		break;
	case 27:
	case 33:
		next_attack_time = (float)server->loc_time + attack_rate;
		break;
	case 12:
		if (!(server->flags & 8))
			set_height_scale(1.0f);
		break;
	}
}

bool class_12b838::vf_180()
{
	switch (anim) {
	case 13:
	case 14:
	case 15:
	case 16:
	case 19:
	case 20:
	case 21:
	case 22:
	case 23:
		return false;
	}
	return true;
}

bool class_12b838::vf_202(int n)
{
	bool change = false;
	if (anim == n)
		return false;
	if (n >= 60 || !anim_handle || skmod_anim_finished(model_inst, anim_handle))
		return true;
	switch (anim) {
	case 43:
	case 45:
	case 48:
	case 51:
		if (on_ground || punch_flash_time != 0.0f)
			change = true;
		break;
	case 0:
	case 1:
	case 6:
	case 7:
	case 11:
	case 15:
	case 16:
	case 18:
	case 19:
	case 26:
	case 54:
	case 56:
		change = true;
		break;
	}
	return change;
}

// The animation that leads from the present one to the wanted one.
int class_12b838::vf_203()
{
	int n = anim;
	if (next_anim >= 60 || (next_anim == 5 && n != 5)
		|| (monst_type == 7 && n != 17 && n != 18 && n < 42
			&& (next_anim == 17 || (next_anim == 47 && n != 47) || (next_anim == 50 && n != 50) || (next_anim == 41 && n != 41))))
		return next_anim;
	switch (n) {
	case 0:
	case 18:
	case 21:
	case 41:
	case 65:
		n = next_anim;
		break;
	case 1:
		switch (next_anim) {
		case 6:
		case 7:
		case 11:
		case 14:
		case 16:
		case 19:
		case 27:
		case 28:
		case 33:
		case 38:
		case 39:
			n = next_anim;
			break;
		default:
			n = next_anim;
			break;
		}
		break;
	case 64:
		n = 1;
		break;
	case 2:
	case 3:
	case 4:
	case 8:
	case 9:
		n = 1;
	case 6:
	case 7:
		switch (next_anim) {
		case 1:
		case 2:
		case 3:
		case 4:
		case 9:
		case 13:
		case 15:
			n = 1;
			break;
		case 8:
			n = 8;
			break;
		case 11:
			if (monst_type == 5) {
				if (vf_196() == true)
					n = 10;
			} else {
				n = 10;
			}
			break;
		case 19:
			if (vf_196() == true)
				n = 22;
			break;
		default:
			n = next_anim;
			break;
		}
		break;
	case 15:
		switch (next_anim) {
		default:
			n = next_anim;
			break;
		case 6:
		case 7:
		case 11:
		case 14:
		case 16:
		case 19:
		case 27:
		case 28:
		case 33:
		case 38:
		case 39:
			n = next_anim;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 8:
		case 9:
		case 13:
			n = 1;
			break;
		}
		break;
	case 13:
		switch (next_anim) {
		default:
			n = next_anim;
			break;
		case 6:
		case 7:
		case 11:
		case 14:
		case 16:
		case 19:
		case 27:
		case 28:
		case 33:
		case 38:
		case 39:
			n = next_anim;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 8:
		case 9:
		case 13:
		case 15:
			n = 1;
			break;
		}
		break;
	case 14:
		switch (next_anim) {
		default:
			n = next_anim;
			break;
		case 6:
		case 11:
		case 14:
		case 16:
		case 19:
		case 27:
		case 28:
		case 33:
		case 38:
		case 39:
			n = get_ready_anim();
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 8:
		case 9:
		case 15:
			n = 1;
			break;
		}
		break;
	case 16:
		switch (next_anim) {
		default:
			n = next_anim;
			break;
		case 6:
		case 7:
		case 11:
		case 14:
		case 19:
		case 27:
		case 28:
		case 33:
		case 38:
		case 39:
			n = get_ready_anim();
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 8:
		case 9:
		case 13:
			n = 1;
			break;
		}
		break;
	case 27:
	case 28:
		switch (next_anim) {
		case 11:
			if (monst_type == 5) {
				if (vf_196() == true)
					n = 10;
			} else {
				n = 10;
			}
			break;
		case 14:
			n = get_ready_anim();
			break;
		case 26:
		case 29:
			n = next_anim;
			break;
		default:
			n = get_ready_anim();
			break;
		}
		break;
	case 33:
		switch (next_anim) {
		case 14:
			n = get_ready_anim();
			break;
		default:
			n = get_ready_anim();
			break;
		}
		break;
	case 5:
		if (next_anim == 5)
			n = get_ready_anim();
		else
			n = get_ready_anim();
		break;
	case 10:
		switch (next_anim) {
		case 10:
		case 11:
		case 35:
		case 36:
		case 38:
		case 39:
			n = next_anim;
			break;
		default:
			n = 12;
			break;
		}
		break;
	case 11:
	case 35:
	case 36:
	case 37:
	case 38:
	case 39:
	case 40:
		switch (next_anim) {
		case 11:
		case 35:
		case 36:
		case 37:
		case 38:
		case 39:
		case 40:
			n = next_anim;
			break;
		default:
			n = 12;
			break;
		}
		break;
	case 12:
		if (vf_195() == true)
			n = next_anim;
		break;
	case 24:
	case 25:
	case 26:
	case 29:
		switch (next_anim) {
		case 11:
		case 35:
		case 36:
		case 37:
			if (monst_type == 5) {
				if (vf_196() == true)
					n = 10;
			} else {
				n = 10;
			}
			break;
		default:
			n = next_anim;
			break;
		}
		break;
	case 53:
		mass.r_position[1] -= 30.0f;
		set_transforms_dirty();
	case 54:
	case 55:
		n = next_anim;
		break;
	case 22:
		n = 23;
		break;
	case 23:
		n = 19;
		break;
	case 19:
		if (next_anim != 19 && vf_195() == true)
			n = 20;
		break;
	case 20:
		n = 21;
		break;
	case 17:
		if (monst_type != 7)
			n = next_anim;
		else
			n = 45;
		break;
	case 45:
		n = 46;
		break;
	case 47:
		n = 48;
		break;
	case 48:
		n = 49;
		break;
	case 50:
		n = 51;
		break;
	case 51:
		n = 52;
		break;
	case 42:
		n = 43;
		break;
	case 43:
		n = 44;
		break;
	case 44:
	case 46:
	case 49:
	case 52:
		n = 6;
		break;
	}
	return n;
}

void class_12b838::vf_95()
{
	class_137378::vf_95();
	if (anim_handle) {
		if (!skmod_anim_finished(model_inst, anim_handle)) {
			skmod_remove_anim(model_inst, anim_handle);
		}
	}
	if (hurt_anim_handle) {
		if (!skmod_anim_finished(model_inst, hurt_anim_handle)) {
			skmod_remove_anim(model_inst, hurt_anim_handle);
		}
	}
	hurt_anim_handle = 0;
	anim_handle = 0;
}

void class_12b838::vf_96()
{
	class_137378::vf_96();
}

void class_12b838::vf_198()
{
	anim = 0;
	anim_handle = 0;
	next_anim = 1;
	vf_200();
}

void class_12b838::sub_33d50(float delay, int event, const monst_event_t *data)
{
	monst_delayed_event_t *e = sub_33da0();
	if (!e) {
		vf_207(event, data);
		return;
	}
	e->delay = delay;
	e->event = event;
	if (data)
		e->data = *data;
}

monst_delayed_event_t *class_12b838::sub_33da0()
{
	monst_delayed_event_t *e = 0;
	if (event_count < 5) {
		int n = event_free;
		e = &events[n];
		event_count++;
		int first = event_first;
		event_first = n;
		event_free = e->next;
		e->next = first;
	}
	return e;
}

void class_12b838::sub_33df0(int n, int prev)
{
	if (n == event_first)
		event_first = events[n].next;
	else
		events[prev].next = events[n].next;
	events[n].next = event_free;
	event_free = n;
	event_count--;
}

void class_12b838::sub_33e60()
{
	if (event_first == -1)
		return;
	float time = server->loc_tdelta;
	int n = event_first;
	int prev = -1;
	while (n != -1 && event_count) {
		monst_delayed_event_t *e = &events[n];
		e->delay -= time;
		if (e->delay <= 0.0f) {
			vf_207(e->event, &e->data);
			int next = e->next;
			sub_33df0(n, prev);
			n = next;
		} else {
			prev = n;
			n = e->next;
		}
	}
}

void class_12b838::vf_207(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 1:
		if (!flags.alert) {
			field_b71 = true;
			next_anim = 5;
			if (!flags.boss)
				sounds.request(MSND_NOTICE);
			state = 3;
			sub_2ea30(10.0f, false);
		}
		break;
	case 0:
		if (vf_146() == true) {
			field_b71 = true;
			state = 3;
			sub_2ea30(10.0f, false);
			if (!flags.boss)
				sounds.request(MSND_PAIN);
		}
		break;
	case 2:
		vf_187();
		break;
	case 7:
		sounds.request(MSND_IDLE);
		break;
	case 8:
		set_height_scale(data->position[0]);
		break;
	}
}

void class_12b838::vf_208()
{
	float time = server->loc_tdelta;
	morph->time -= time;
	if (morph->time <= 0.0f) {
		morph->time = 0.0f;
		morph->finished = true;
		if (morph->vanishes) {
			flags.dead = true;
			flags.gibbed = true;
			draw_enabled = false;
			gravity_disabled = false;
			state = 21;
			field_b80 = 0;
			sub_34c20();
			dead.send(sid, uid, 1);
			type_user |= 0x80;
			if (monst_type == 5) {
				class_129cd8 *rider = (class_129cd8 *)this;
				if (rider->chopper) {
					rider->chopper->riders.remove_ptr(this);
					rider->chopper->rider_count--;
					game_module->sub_e7f30(rider->chopper->rider_count);
					if (rider->chopper->field_15b4 == this)
						rider->chopper->field_15b4 = 0;
					rider->chopper = 0;
				}
			}
		} else {
			morph->appears = true;
			state = 0;
			mass.dimensions = morph->dimensions;
			vf_98(mass.dimensions);
			model_scale = morph->scale;
		}
	}
	if (morph->finished == true) {
		morph->glows = false;
		if (morph->appears == true) {
			if (!sub_30690(mass.r_position) && monst_type != 4) {
				int range = 5;
				vec3_t offset;
				int i = 0;
				for (;;) {
					offset = vec3_t(rand() % (range * 2) - range, rand() % (range * 2), rand() % (range * 2) - range);
					if (sub_30690(mass.r_position + offset))
						break;
					range *= 2;
					if (++i >= 5) {
						vf_102(2, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), 0, player);
						return;
					}
				}
				morph->appears = false;
				morph->active = false;
				mass.physics = 1;
				if (gravity_disabled)
					mass.r_position += offset;
				else
					vf_105(&mass.r_position, mass.r_position + offset);
				set_transforms_dirty();
			} else {
				morph->appears = false;
				morph->active = false;
				mass.r_position[1] += 3.0f;
				mass.physics = 1;
				set_transforms_dirty();
			}
		}
		if (player && !flags.shrunk && vf_160(player))
			vf_102(2, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), 0, player);
		return;
	}
	float part = morph->time / morph->duration;
	if (!morph->vanishes)
		part = 1.0f - part;
	set_alpha(part);
	if (morph->glows) {
		float glow = 255.0f - part * 255.0f;
		if (glow > 128.0f)
			glow = 128.0f - (glow - 128.0f);
		unsigned int c = (int)(glow * 2.0f) & 0xff;
		morph_glow->color = 0xff000000 | (c << 16) | (c << 8) | c;
	}
	float size;
	if (morph->vanishes == true)
		size = morph->time / morph->duration * (1.0f - morph->scale_out_end) + morph->scale_out_end;
	else
		size = morph->time / morph->duration * (morph->scale_in_start - 1.0f) + 1.0f;
	model_scale = morph->scale * size;
	mass.dimensions = morph->dimensions * size;
	vf_98(mass.dimensions);
	if (morph->vanishes) {
		if (player && flags.shrunk && vf_160(player)) {
			vec3_t direction = player->get_world_pos() - get_world_pos();
			direction[0] += direction[0] < 0.0f ? -60.0f : 60.0f;
			direction.normalize_fast();
			player->sub_7acb0(direction, 650);
		}
		mass.r_position[1] = mass.dimensions[1] + morph->ground;
		set_transforms_dirty();
		if (morph_partner) {
			morph_partner->mass.r_position[1] = morph_partner->mass.dimensions[1] + morph->ground;
			morph_partner->mass.c_rotation = mass.c_rotation;
			morph_partner->set_transforms_dirty();
		}
	}
}

entity_t *class_12b838::sub_347a0()
{
	if (morph) {
		return srv_spawn_script(server, morph->target, 0);
	} else {
		return 0;
	}
}

void class_12b838::vf_209()
{
	if (!(server->flags & 8) || morph->requested == true)
		return;
	morph->requested = true;
	class_12b838 *other = (class_12b838 *)sub_347a0();
	if (other && (other->type & 2) && (other->type_user & 0x20)) {
		v_snprintf(other->name, sizeof(other->name) - 1, "%s_m", name);
		other->mass.r_position = get_world_pos();
		other->mass.c_rotation = mass.c_rotation;
		other->set_transforms_dirty();
		other->home = home;
		other->mass.physics = 0;
		other->draw_enabled = false;
		other->field_b20 = field_b20;
		other->morph->target_level = morph->target_level;
		other->vf_211();
		srv_replicate(server, other);
		send_byte(0x84);
		int n = other->uid;
		net_send(&n, sizeof(n), true);
	}
}

void class_12b838::vf_210(class_12b838 *other)
{
	snd_element_t *sound;
	vf_189();
	state = 17;
	type_user |= 0x80;
	morph->dimensions = mass.dimensions;
	morph->scale = model_scale;
	morph->vanishes = true;
	morph->active = true;
	morph->finished = false;
	if (morph->duration <= 0.0f)
		morph->duration = 1.0f;
	morph->time = morph->duration;
	sub_34c20();
	morph_partner = other;
	other->morph_partner = this;
	morph_partner->draw_enabled = true;
	mass.stop_matcher.deny_ptr(morph_partner);
	morph_partner->field_b20 = field_b20;
	morph_partner->morph->target_level = morph->target_level;
	morph->ground = get_world_pos()[1] - mass.dimensions[1];
	if (!on_ground)
		gravity_disabled = true;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	if (type_user & 0x40)
		sound = morph_partner->morph_up_sound;
	else
		sound = morph_down_sound;
	if (sound) {
		if (snd_playing(sound))
			snd_stop(sound);
		snd_position(sound, get_world_pos());
		snd_play(sound);
	}
	if (type_user & 0x40)
		sound = morph_partner->morph_up_sound2;
	else
		sound = morph_down_sound2;
	if (sound) {
		if (snd_playing(sound))
			snd_stop(sound);
		snd_position(sound, get_world_pos());
		snd_play(sound);
	}
	morph->glows = true;
	morph_glow->color = 0;
	morph_glow->size = 1.0f;
	morph_glow->rotation = 0.0f;
}


void class_12b838::vf_211()
{
	if (morph->active == true)
		return;
	state = 16;
	morph->scale = model_scale;
	morph->dimensions = mass.dimensions;
	morph->active = true;
	morph->vanishes = false;
	morph->finished = false;
	if (morph->duration <= 0.0f)
		morph->duration = 1.0f;
	morph->time = morph->duration;
	set_alpha(0.0f);
}


void class_12b838::sub_34c20()
{
	if (!morph_partner)
		return;
	if (morph_partner->morph_partner == this) {
		morph_partner->mass.physics = 1;
		if (!morph_partner->pending_signal && !sub_30690(morph_partner->mass.r_position))
			morph_partner->sub_305b0();
		morph_partner->morph_partner = 0;
	}
	morph_partner = 0;
}


void class_12b838::vf_212()
{
	if (hyper_mode->finished == true)
		return;
	snd_position(hyper_sound, get_world_pos());
	float dt = server->loc_tdelta;
	hyper_mode->time -= dt;
	if (hyper_mode->time <= 0.0f) {
		if (snd_playing(hyper_sound))
			snd_stop(hyper_sound);
		hyper_mode->time = 0.0f;
		hyper_mode->finished = true;
		flags.dead = true;
		health = -100.0f;
		vf_192(true, true, 0, 0);
		return;
	}
	hyper_mode->spark_delay -= dt;
	if (hyper_mode->spark_delay <= 0.0f) {
		hyper_mode->spark_delay = rand() % 100 * 0.01f + 0.1f;
		sub_35120(5, get_world_pos());
	}
	hyper_mode->smoke_delay -= dt;
	if (hyper_mode->smoke_delay <= 0.0f) {
		hyper_mode->smoke_delay = 0.2f;
		sub_35330(5, get_world_pos());
	}
}


void class_12b838::sub_34e30()
{
	if (hyper_mode && hyper_mode->smoke && hyper_mode->sparks) {
		hyper_mode->smoke->update(server);
		hyper_mode->sparks->update(server);
	}
}


void class_12b838::sub_34e70(const vec3_t &camera)
{
	if (hyper_mode && hyper_mode->smoke && hyper_mode->sparks) {
		hyper_mode->smoke->draw(camera, true);
		hyper_mode->sparks->draw(camera, true);
	}
}


void class_12b838::vf_213()
{
	if (hyper_mode->active == true)
		return;
	hyper_mode->active = true;
	hyper_mode->finished = false;
	if (hyper_mode->duration <= 1.0f)
		hyper_mode->duration = 1.0f;
	hyper_mode->time = hyper_mode->duration;
	hyper_mode->smoke_delay = 0.0f;
	hyper_mode->spark_delay = 0.0f;
	sub_34f60();
	sub_2ea30(20.0f, false);
	state = 18;
	snd_position(hyper_sound, get_world_pos());
	snd_play(hyper_sound);
}


void class_12b838::sub_34f60()
{
	particle_system_t *system;
	if (!hyper_mode->smoke) {
		hyper_mode->smoke = new particle_system_t;
		system = hyper_mode->smoke;
		system->coll_matcher.reset_rules(false);
		system->stop_matcher.reset_rules(false);
		system->stop_matcher.deny_superset(0x100, 0x10000, false);
		system->stop_matcher.deny_superset(0x100, 0x20000, false);
		system->stop_matcher.accept_superset(0x100, 0, true);
		system->set_shader("shaders/particles/smoke_01.shd");
		system->alloc(40, 0);
		system->gravity.set(0.0f, -300.0f, 0.0f);
	}
	if (!hyper_mode->sparks) {
		hyper_mode->sparks = new particle_system_t;
		system = hyper_mode->sparks;
		system->coll_matcher.reset_rules(false);
		system->stop_matcher.reset_rules(false);
		system->stop_matcher.deny_superset(0x100, 0x10000, false);
		system->stop_matcher.deny_superset(0x100, 0x20000, false);
		system->stop_matcher.accept_superset(0x100, 0, true);
		system->set_shader("shaders/particles/spark_orange.shd");
		system->alloc(40, 0);
		system->gravity.set(0.0f, -300.0f, 0.0f);
	}
}


void class_12b838::sub_35120(int count, vec3_t position)
{
	if (!hyper_mode->sparks)
		return;
	vec3_t up(90.0f, 0.0f, 0.0f);
	float radius = hyper_mode->spark_radius;
	particle_system_t *sparks = hyper_mode->sparks;
	vec3_t start;
	random_on_sphere(&start, radius);
	start += position;
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = sparks->add_particle();
		if (!p)
			return;
		p->pos = start;
		float yaw = rand() % 101 * 0.01;
		yaw *= 30.0f;
		vec3_t rotation(0.0f, 0.0f, rand() % 360);
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(yaw);
		p->velocity.rotate(rotation);
		p->velocity.rotate(up);
		float speed = (float)(rand() % 100);
		p->velocity *= (speed + 30.0f);
		p->velocity *= 2.0f;
		p->life = 1.0f;
		p->size = 1.0f;
		p->gravity = true;
		p->shrink = 0.0f;
		p->additive = 2;
		p->alpha = 1.0f;
		p->fade = 1.0f;
		p->collision = PSYS_COLLIDE_NONE;
		p->ground_state = 1;
		p->is_trail = 0;
	}
}


void class_12b838::sub_35330(int count, vec3_t position)
{
	particle_system_t *smoke = hyper_mode->smoke;
	if (!smoke)
		return;
	float radius = hyper_mode->smoke_radius;
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = smoke->add_particle();
		if (!p)
			return;
		random_on_sphere(&p->pos, radius);
		p->pos += position;
		p->velocity.set(0.0f, 1.0f, 0.0f);
		p->velocity *= rand() % 100 + 20.0f;
		p->life = 1.0f;
		p->size = 1.0f;
		p->shrink = 0.0f;
		p->gravity = false;
		p->additive = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f;
		p->collision = PSYS_COLLIDE_NONE;
		p->is_trail = 0;
	}
}


float class_12b838::sub_35420(float time)
{
	if (hyper_mode && hyper_mode->active == true)
		return time / hyper_mode->speed;
	return time;
}


void class_12b838::vf_189()
{
	if (monst_type == 5 && ((class_129cd8 *)this)->chopper && spawnscript_count) {
		((class_129cd8 *)this)->chopper->drop_ammo(get_world_pos(), 0.0f, false);
	} else if (server->flags & 8) {
		int side = 0;
		for (int i = 0; i < spawnscript_count; i++) {
			if (i)
				side = ((unsigned char)i & 1) == 1 ? -1 : 1;
			if (!spawnscript[i])
				continue;
			actor_mover_e *object = (actor_mover_e *)srv_spawn_script_ex(server, spawnscript[i], "monst_drop", NET_authority, NET_simulated);
			if (!object)
				continue;
			if (object->type_user & 4) {
				object->mass.r_position = mass.r_position;
				object->apply_acceleration(vec3_t(125.0f * side * ((i + 1.0f) * 0.5f), 750.0f, 0.0f));
				object->gravity_disabled = false;
				object->mass.steady = false;
				if (object->type_user & 0x10)
					((class_137378 *)object)->field_b38 = mass.r_position;
			}
			v_snprintf(object->name, 63, "drop-%s", object->get_classname());
			srv_replicate(server, object);
		}
	}
	set_value_size("spawnscript", 0);
}

void class_12b838::edit_init()
{
	vf_143();
}


void class_12b838::edit_set_initial(evalue_def_t *def, int i)
{
	if (stricmp(def->name, "path_point"))
		return;
	if (specify_path) {
		if (path_point_count == 1) {
			path_point[i] = mass.r_position;
		} else if (i == path_point_count - 1) {
			path_point[i] = path_point[i - 1];
			path_point[i][0] += 32.0f;
			path_point[i][2] += 32.0f;
		} else if (i == 0) {
			path_point[0] = mass.r_position + (path_point[1] - mass.r_position) * 0.5f;
		} else {
			path_point[i] = path_point[i - 1] + (path_point[i + 1] - path_point[i - 1]) * 0.5f;
		}
	} else {
		set_value_size(&evd_path_point, 0);
	}
}


bool class_12b838::edit_val_changed(const char *name, int, const char *value, const char *)
{
	bool changed = false;
	if (!stricmp(name, "specify_path")) {
		if (!stricmp(value, "true")) {
			if (path_point_count < 2) {
				set_value_size(&evd_path_point, 2);
				path_point[0][0] = get_world_pos()[0] - 64.0f;
				path_point[0][1] = get_world_pos()[1];
				path_point[0][2] = get_world_pos()[2];
				path_point[1][0] = get_world_pos()[0] + 64.0f;
				path_point[1][1] = get_world_pos()[1];
				path_point[1][2] = get_world_pos()[2];
				changed = true;
			}
		} else {
			set_value_size(&evd_path_point, 0);
			changed = true;
		}
	}
	return changed;
}


int class_12b838::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	if (specify_path && path_point_count) {
		for (unsigned int i = 0; i < path_point_count; i++)
			points[i] = path_point[i];
		V_ASSERT(command_count < 1);  // condition ours
		commands[command_count].type = DTE_LINE_STRIP;
		commands[command_count].offset = point_count;
		commands[command_count].count = path_point_count;
		commands[command_count].color = 0;
		point_count += path_point_count;
		command_count++;
	}
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	points[point_count] += mass.r_position;
	points[point_count + 1] = mass.r_position;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff0000ff;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff0000ff);
	return command_count;
}

void class_12b838::vf_169()
{
}

void class_12b838::vf_179()
{
}

// The linker folded this with the copy of electric_effect_t.
void class_12b838::random_on_sphere(vec3_t *position, float radius)
{
	float yaw = rand() % 101 * 0.01f;
	yaw *= 360.0f;
	vec3_t rotation(0.0f, 0.0f, rand() % 360);
	vec3_t v(0.0f, 0.0f, 1.0f);
	v.rotate_yaw(yaw);
	v.rotate(rotation);
	*position = v * radius;
}
