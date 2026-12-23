// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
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

extern const char *classname_punch_flash, *classname_actor_proj_prpg, *classname_actor_proj_pbomb, *classname_actor_proj_plasma;

static const char *enum_path_type[] = { "Stand", (const char *)0, "Bounce", (const char *)1, "Loop", (const char *)2, "Patrol", (const char *)3, "Run Once", (const char *)4, "WarpBegin", (const char *)5, 0 };
static int def_path_type = 3;
static vec3_t def_path_point(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_always_awake = false;
static bool def_specify_path = false;
static const char *vapor_shader = "shaders/effects/vaporize.shd";	// name ours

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

evalue_def_t class_12b838::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_12b838::evd_always_awake = { &class_12b838::evd_rotation, "always_awake", 0, &def_always_awake, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, always_awake), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_specify_path = { &class_12b838::evd_always_awake, "specify_path", 0, &def_specify_path, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, specify_path), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_path_type = { &class_12b838::evd_specify_path, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_12b838, path_type), -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t class_12b838::evd_spawnscript = { &class_12b838::evd_path_type, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, 0xca0, -1, 0xca4, 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t class_12b838::evd_path_point = { &class_12b838::evd_spawnscript, "path_point", 0, &def_path_point, ET_POINT, 0x82, sizeof(vec3_t), 1, 0xc24, -1, 0xc28, 0, ME_POINT, 0 };

bool class_12b838::vf_146()
{
	if (anim && anim != 1 && anim != 13 && anim != 15) {
		return false;
	} else {
		return true;
	}
}

void class_12b838::vf_186()
{
}

void class_12b838::vf_187()
{
}

void class_12b838::vf_188()
{
}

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
		if (path_point_count < 2u) {
			path_type = 0;
			specify_path = false;
			if (!gravity_disabled)
				vf_105(&mass.r_position, mass.r_position);
			home = mass.r_position;
		} else {
			for (i = 0; (unsigned int)i < path_point_count && field_b1c; i++) {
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

void class_12b838::vf_107(double a1, unsigned char a2)
{
	player = game_module->sub_e7060(server);
	switch (a2) {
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

void class_12b838::sub_2f1b0(vec3_t direction, int speed)
{
	knock_back = direction;
	vec3_normalize_fast(&knock_back, knock_back);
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
		vec3_normalize_fast(&dir, dir);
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

void class_12b838::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	if (server->flags & 8) {
		int n;
		send_byte(0x82);
		net_send(&a1, sizeof(a1), true);
		net_send(&a2, sizeof(a2), true);
		net_send(&a3, sizeof(a3), true);
		n = 0;
		if (a4) {
			if ((a4->type & 1) && !vf_158(a4->mass.r_position))
				n |= 1;
			if (a4->get_classname() == classname_actor_proj_prpg || (a4->get_classname() == classname_actor_proj_pbomb && a4->get_world_pos().dist(mass.r_position) <= ((class_12d858 *)a4)->damage_radius))
				n |= 4;
			if (a4->get_classname() == classname_actor_proj_pbomb)
				n |= 8;
			if (a4->get_classname() == classname_actor_proj_plasma && ((actor_proj_plasma_e *)a4)->field_27b8 > 0)
				n |= 2;
		}
		net_send(&n, sizeof(n), true);
		if (a5)
			n = a5->uid;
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
	vec3_t from = position;
	vec3_t to = from;
	to[1] += 0.1f;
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

bool class_12b838::vf_158(const vec3_t &a1)
{
	vec3_t dir;
	ypr_2_cartes(&dir, mass.c_rotation);
	vec3_t to;
	to = a1 - get_world_pos();
	vec3_normalize_fast(&to, to);
	if (vec3_dot(dir, to) < 0.0f)
		return false;
	return true;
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

entity_t *class_12b838::sub_347a0()
{
	if (morph) {
		return srv_spawn_script(server, morph->target, 0);
	} else {
		return 0;
	}
}

void class_12b838::edit_init()
{
	vf_143();
}

void class_12b838::vf_169()
{
}

void class_12b838::vf_179()
{
}
