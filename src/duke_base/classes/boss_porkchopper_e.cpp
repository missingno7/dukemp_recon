// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/point_dist.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/loop_forever.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/boss_porkchopper_child_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/actor_proj_pc_rocket_e.h"
#include "game/gen/class_129cd8.h"
#include "game/gen/class_132820.h"
#include "game/gen/class_138490.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/juke_box_e_16add0.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/particle_jetwash_e.h"
#include "game/gen/particles_e.h"
#include "game/gen/script_entity_e.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/utility_track_e.h"
#include "game/game_state.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *classname_boss_porkchopper = "boss_porkchopper";

inline void boss_porkchopper_e::start_villain_laser()
{
	villain_anim = skmod_add_animation(villain, villain_laser_data);
	if (villain_anim)
		skmod_set_anim_parm(villain, villain_anim, 3, 1.0);
}

inline void boss_porkchopper_e::start_villain_idle()
{
	villain_anim = skmod_add_animation(villain, villain_idle_data);
	if (villain_anim)
		skmod_set_anim_parm(villain, villain_anim, 3, loop_forever);
}

boss_porkchopper_e::boss_porkchopper_e()
{
	type_user |= 0x2000;
	def = 0;
	player = 0;
	spawner = 0;
	vulcan = 0;
	wing = 0;
	engine = 0;
	seat_bones = 0;
	idle_sound = 0;
	fire_vulcan_sound = 0;
	windup_vulcan_sound = 0;
	fire_rocket_sound = 0;
	door_open_sound = 0;
	door_close_sound = 0;
	ladder_unfurl_sound = 0;
	lose_wing_sound = 0;
	lose_part_sound = 0;
	voice_taunt1 = 0;
	voice_taunt2 = 0;
	pig_fall_sound = 0;
	voice_swipe1 = 0;
	voice_swipe2 = 0;
	voice_swipe_drop_ammo = 0;
	voice_lose_him = 0;
	voice_vulcan_repaired = 0;
	field_15b4 = 0;
	voice_rocket_broken = 0;
	voice_unstoppable = 0;
	cgd_sound = 0;
	parts[PART_ENGINE].debris = 0;
	parts[PART_ENGINE].smoke = 0;
	parts[PART_WING].debris = 0;
	parts[PART_WING].smoke = 0;
	parts[PART_GUN].debris = 0;
	parts[PART_GUN].smoke = 0;
	parts[PART_ENGINE_AUX1].debris = 0;
	parts[PART_ENGINE_AUX1].smoke = 0;
	parts[PART_ENGINE_AUX3].debris = 0;
	parts[PART_ENGINE_AUX3].smoke = 0;
	parts[PART_PIGDROP].debris = 0;
	parts[PART_PIGDROP].smoke = 0;
	parts[PART_ENGINE_AUX2].debris = 0;
	parts[PART_ENGINE_AUX2].smoke = 0;
	spotlight_flare = 0;
	spotlight = 0;
	shells = 0;
	sparks = 0;
	rocket_offsets = 0;
	muzzle_light = 0;
	muzzle_light_time = 0.0f;
	muzzle_light_state = 0;
	field_1768 = 0.0f;
	field_176c = 0.0f;
	field_1770 = 0;
	field_1774 = 0;
	flare_model = 0;
	villain = 0;
	villain_idle_data = 0;
	villain_laser_data = 0;
	villain_taunt_data = 0;
	villain_anim = 0;
	villain_state = 0;
	riders.init_mm(8, &game_module->mm);
	drops.init_mm(8, &game_module->mm);
	connect_duke.assign(PA_input);
	connect_duke.set_type(PT_logical);
	regp(&connect_duke, "connect_duke");
	spotlight_on.assign(PA_input);
	spotlight_on.set_type(PT_logical);
	regp(&spotlight_on, "spotlight_on");
	dead.assign(PA_output);
	dead.set_type(PT_logical);
	regp(&dead, "dead");
	have_pre_draw = true;
	started = false;
}

boss_porkchopper_e::~boss_porkchopper_e()
{
	if (seat_bones)
		free(seat_bones);
	riders.remove_all();
	drops.remove_all();
}

void boss_porkchopper_e::init()
{
	int i;
	if (game_module->sub_e6d10(DEF_BOSSES) && (def = game_module->sub_e6d10(DEF_BOSSES)->find(get_default_name(), -1)) != 0) {
		seat_count = def->get_int("ladder_bones", -1);
		if (seat_bones)
			free(seat_bones);
		seat_bones = (int *)malloc(seat_count * sizeof(int));
		field_1524 = false;
		field_1525 = false;
		lean_wanted = 0.0f;
		lean = 0.0f;
		start = mass.r_position;
		max_health = health = def->get_real("health", game_module->get_state()->difficulty);
		health_part = health / max_health;
		wing_lost_health = def->get_real("drop_pig_health", game_module->get_state()->difficulty);
		wing_bp1_health = (float)((health - wing_lost_health) * 0.8f) + wing_lost_health;
		wing_bp2_health = (float)((health - wing_lost_health) * 0.6f) + wing_lost_health;
		wing_bp3_health = (float)((health - wing_lost_health) * 0.4f) + wing_lost_health;
		wing_bp4_health = (float)((health - wing_lost_health) * 0.2f) + wing_lost_health;
		engine_bp1_health = wing_lost_health * 0.75f;
		engine_bp2_health = wing_lost_health * 0.5f;
		engine_bp3_health = wing_lost_health * 0.25f;
		wing_bp1_broken = false;
		wing_bp2_broken = false;
		wing_bp3_broken = false;
		wing_bp4_broken = false;
		engine_bp1_broken = false;
		engine_bp2_broken = false;
		engine_bp3_broken = false;
		gun_bp1_broken = false;
		gun_bp2_broken = false;
		track_speed = 0.0f;
		speed_max = 0.0f;
		speed_min = 0.0f;
		track_time = 0.0f;
		track_point = 0;
		track = 0;
		track_step = 1;
		gravity_disabled = true;
		exact_collision_enabled = true;
		vulnerable = false;
		door_opened = 0.0f;
		door_open_time = def->get_real("door_open_time", -1);
		door_open = false;
		jetwash_on = true;
		vulcan_state = CHOPPER_WAIT;
		villain_taunting = false;
		villain_taunted = false;
		villain_shooting = false;
		villain_shot = false;
		rocket_spacing = game_module->get_state()->difficulty < 2 ? 700.0f : 500.0f;
		field_14bb = false;
		duke_near_time = 0.0f;
		villain_hit_time = 0.0f;
		villain_end_time = 0.0f;
		villain_laser_time = 0.0f;
		drop_number = 0;
		wing_flash = false;
		engine_flash = false;
		rocket_num = def->get_int("rocket_num", game_module->get_state()->difficulty);
		rocket_num2 = def->get_int("rocket_num2_x", game_module->get_state()->difficulty);
		rockets = rocket_num;
		rocket_offsets = (vec3_t *)mem_sys_alloc(rocket_num2 * sizeof(vec3_t));
		for (i = 0; i < rocket_num2; i++)
			rocket_offsets[i] = vec3_t(rocket_spacing, 0.0f, 0.0f) * (float)i;
		rocket_fall_time = 0.0f;
		rockets_fired = 0;
		rockets_done = false;
		rocket_time = 0.0f;
		rocket_speed = def->get_real("rocket_speed", game_module->get_state()->difficulty);
		rocket_radius = def->get_real("rocket_radius", -1);
		rocket_damage = def->get_real("rocket_damage", game_module->get_state()->difficulty);
		rocket_latency = def->get_real("rocket_latency", -1);
		// Load the model of the rockets now.
		entity_t *rocket = game_module->sub_e90e0(server, "scripts/proj/pc_rocket.sc", "pc_rocket");
		if (rocket)
			srv_kill(server, rocket);
		vulcan_damage = def->get_real("vulcan_damage", game_module->get_state()->difficulty);
		vulcan_max_health = vulcan_health = def->get_real("vulcan_health", game_module->get_state()->difficulty);
		vulcan_lost_time = 0.0f;
		vulcan_revive_time = def->get_real("vulcan_revive_time", game_module->get_state()->difficulty);
		vulcan = (boss_porkchopper_child_e *)game_module->sub_e9120(server, classname_boss_porkchopper_child, 0);
		vulcan->set_name("porkchopper_vulcan");
		vulcan->parent = this;
		vulcan->init();
		vulcan_spinup = 0.0f;
		vulcan_fire_start = 0.0f;
		vulcan_last_shot = 0.0f;
		vulcan_spinning = false;
		vulcan_fire = false;
		vulcan_spinup_time = def->get_real("vulcan_spinup_time", game_module->get_state()->difficulty);
		vulcan_spindown_time = def->get_real("vulcan_spindown_time", game_module->get_state()->difficulty);
		vulcan_fire_for_time_hb = def->get_real("vulcan_fire_for_time_hb", game_module->get_state()->difficulty);
		vulcan_fire_tween_time_hb = def->get_real("vulcan_fire_tween_time_hb", game_module->get_state()->difficulty);
		vulcan_angle = 0.0f;
		vulcan_angle_wanted = 0.0f;
		vulcan_rotate_speed = def->get_real("vulcan_rotate_speed", game_module->get_state()->difficulty);
		vulcan_pose = 0;
		vulcan_pose_anim = 0;
		vulcan_vulnerable = false;
		vulcan_aim_time = 0.0f;
		vulcan_freeze_time = def->get_real("vulcan_freeze_time", game_module->get_state()->difficulty);
		vulcan_rps = def->get_real("vulcan_rps", -1);
		vulcan_shot_time = 1.0f / vulcan_rps;
		wing = (boss_porkchopper_child_e *)game_module->sub_e9120(server, classname_boss_porkchopper_child, 0);
		wing->set_name("porkchopper_wing");
		wing->parent = this;
		wing->init();
		engine = (boss_porkchopper_child_e *)game_module->sub_e9120(server, classname_boss_porkchopper_child, 0);
		engine->set_name("porkchopper_engine");
		engine->parent = this;
		engine->init();
		sound_near = def->get_real("sound_near_threshold", -1);
		sound_far = def->get_real("sound_far_threshold", -1);
		idle_sound = snd_new(def->get_value("sound_idle", -1), 5, server);
		snd_distances(idle_sound, 6000.0f, sound_far);
		damage_idle_sound = snd_new(def->get_value("sound_damage_idle", -1), 5, server);
		snd_distances(damage_idle_sound, 6000.0f, sound_far);
		fire_vulcan_sound = snd_new(def->get_value("sound_fire_vulcan", -1), 5, server);
		snd_distances(fire_vulcan_sound, 6000.0f, sound_far);
		windup_vulcan_sound = snd_new(def->get_value("sound_windup_vulcan", -1), 1, server);
		snd_distances(windup_vulcan_sound, sound_near, sound_far);
		fire_vulcan_end_sound = snd_new(def->get_value("sound_fire_vulcan_end", -1), 1, server);
		snd_distances(fire_vulcan_end_sound, 6000.0f, sound_far);
		fire_rocket_sound = snd_new(def->get_value("sound_fire_rocket", -1), 1, server);
		snd_distances(fire_rocket_sound, 6000.0f, sound_far);
		door_open_sound = snd_new(def->get_value("sound_door_open", -1), 1, server);
		snd_distances(door_open_sound, sound_near, sound_far);
		door_close_sound = snd_new(def->get_value("sound_door_close", -1), 1, server);
		snd_distances(door_close_sound, sound_near, sound_far);
		ladder_unfurl_sound = snd_new(def->get_value("sound_ladder_unfurl", -1), 1, server);
		snd_distances(ladder_unfurl_sound, sound_near, sound_far);
		lose_wing_sound = snd_new(def->get_value("sound_lose_wing", -1), 1, server);
		snd_distances(lose_wing_sound, 6000.0f, sound_far);
		lose_part_sound = snd_new(def->get_value("sound_lose_part", -1), 1, server);
		snd_distances(lose_part_sound, 6000.0f, sound_far);
		voice_lose_him = snd_new(def->get_value("sound_voice_lose_him", -1), 0, server);
		snd_distances(voice_lose_him, sound_near, sound_far);
		voice_vulcan_repaired = snd_new(def->get_value("sound_voice_vulcan_repaired", -1), 0, server);
		snd_distances(voice_vulcan_repaired, sound_near, sound_far);
		voice_go_go_go = snd_new(def->get_value("sound_voice_go_go_go", -1), 0, server);
		snd_distances(voice_go_go_go, sound_near, sound_far);
		voice_get_him = snd_new(def->get_value("sound_voice_get_him", -1), 0, server);
		snd_distances(voice_get_him, sound_near, sound_far);
		voice_taunt2 = snd_new(def->get_value("sound_voice_taunt2", -1), 0, server);
		snd_distances(voice_taunt2, sound_near, sound_far);
		pig_fall_sound = snd_new(def->get_value("sound_pig_fall", -1), 1, server);
		snd_distances(pig_fall_sound, sound_near, sound_far);
		voice_swipe1 = snd_new(def->get_value("sound_voice_swipe1", -1), 0, server);
		snd_distances(voice_swipe1, sound_near, sound_far);
		voice_swipe2 = snd_new(def->get_value("sound_voice_swipe2", -1), 0, server);
		snd_distances(voice_swipe2, sound_near, sound_far);
		voice_swipe_drop_ammo = snd_new(def->get_value("sound_voice_swipe_drop_ammo", -1), 0, server);
		snd_distances(voice_swipe_drop_ammo, sound_near, sound_far);
		voice_rocket_broken = snd_new(def->get_value("sound_voice_rocket_broken", -1), 0, server);
		snd_distances(voice_rocket_broken, sound_near, sound_far);
		voice_unstoppable = snd_new(def->get_value("sound_voice_unstoppable", -1), 0, server);
		snd_distances(voice_unstoppable, sound_near, sound_far);
		cgd_sound = snd_new(def->get_value("sound_cgd", -1), 0, server);
		snd_distances(cgd_sound, sound_near, sound_far);
		mass.coll_matcher.reset_rules(true);
		mass.stop_matcher.reset_rules(true);
		mass.stop_matcher.deny_superset(2, 0x100, false);
		mass.coll_matcher.deny_superset(2, 0x100, false);
		mass.stop_matcher.deny_superset(2, 0x20, false);
		mass.coll_matcher.deny_superset(2, 0x20, false);
		mass.stop_matcher.deny_superset(2, 0x400, false);
		mass.coll_matcher.deny_superset(2, 0x400, false);
		mass.stop_matcher.deny_superset(4, 0x4000, false);
		mass.coll_matcher.deny_superset(4, 0x4000, false);
		mass.stop_matcher.deny_superset(2, 0x1000, false);
		mass.coll_matcher.deny_superset(2, 0x1000, false);
		exact_collision_enabled = true;
		mass.coll_exact = true;
		vulcan->exact_collision_enabled = true;
		vulcan->mass.coll_exact = true;
		wing->exact_collision_enabled = true;
		wing->mass.coll_exact = true;
		engine->exact_collision_enabled = true;
		engine->mass.coll_exact = true;
		actor_model_e::init();
		bone_engine_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_engine_spawn", -1));
		bone_wing_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_wing_spawn", -1));
		bone_vulcan_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_vulcan_spawn", -1));
		bone_windshield_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_windshield_spawn", -1));
		bone_fuselage_rear_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_fuselage_rear_spawn", -1));
		bone_fuselage_front_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_fuselage_front_spawn", -1));
		bone_rear_stab_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_rear_stab_spawn", -1));
		bone_parent_vulcan = skmod_get_bone_index(model_inst, def->get_value("bone_parent_vulcan", -1));
		bone_bullet_spawn = skmod_get_bone_index(model_inst, def->get_value("bone_bullet_spawn", -1));
		vulcan->center_bone = skmod_get_bone_index(vulcan->model_inst, def->get_value("bone_child_vulcan_center", -1));
		engine->center_bone = skmod_get_bone_index(engine->model_inst, def->get_value("bone_child_engine_center", -1));
		wing->center_bone = skmod_get_bone_index(wing->model_inst, def->get_value("bone_child_wing_center", -1));
		spawner = (spawner_entity_e *)srv_spawn_entity(server, classname_spawner_entity, 0);
		if (spawner) {
			spawner->set_value_size("spawnscript", 1);
			spawner->set_value("spawnscript", 0, def->get_value("pigcop_script", -1));
			spawner->set_value("reset", "1");
			spawner->spawn_parent = this;
			get_bone_local_pos(&spawner->spawn_offset, def->get_value("bone_pig_spawn", -1));
			spawner->chopper = this;
			spawner->init();
		}
		field_14b9 = false;
		field_14ba = false;
		field_14b8 = false;
		drop_pig_num = def->get_int("drop_pig_num", game_module->get_state()->difficulty);
		field_14c0 = drop_pig_num / 2;
		rider_count = drop_pig_num + drop_pig_num / 2;
		vf_98(def->get_point("dimensions", -1));
		vulcan->vf_98(def->get_point("dimensions", -1));
		wing->vf_98(def->get_point("dimensions", -1));
		engine->vf_98(def->get_point("dimensions", -1));
		own_track = (utility_track_e *)game_module->sub_e9120(server, "utility_track", 0);
		own_track->set_value_size("route_point", 6);
		own_track->set_value_size("route_dir", 6);
		own_track->set_value_size("route_orient", 6);
		own_track->set_value_size("route_speed", 6);
		own_track->init();
		jetwash = (particle_jetwash_e *)game_module->sub_e9120(server, classname_particle_jetwash, 0);
		jetwash->set_value("name", "pc_rotor_debri");
		jetwash->set_value("bitmap", "shaders/particles/porkchopper_wash.shd");
		jetwash->init();
		jetwash->large = true;
		spotlight_flare = (lens_flare_e *)game_module->sub_e9120(server, classname_lens_flare, 0);
		spotlight_flare->shader_count = 3;
		spotlight_flare->shader = (char *)mem_sys_alloc(spotlight_flare->shader_count * 64);
		strcpy(spotlight_flare->shader, "shaders/effects/lensflare_01.shd");
		strcpy(spotlight_flare->shader + 64, "shaders/effects/lensflare_02.shd");
		strcpy(spotlight_flare->shader + 128, "shaders/effects/lensflare_03.shd");
		strcpy(spotlight_flare->blockedshader, "shaders/effects/lensflare_01_blocked.shd");
		spotlight_flare->directional = true;
		spotlight_flare->fov = 70.0f;
		spotlight_flare->init();
		get_bone_world_pos(&spotlight_flare->mass.r_position, def->get_value("bone_spot_light", -1));
		spotlight_flare->set_transforms_dirty();
		spotlight_flare->radius = 10.0f;
		spotlight = (free_light_e *)game_module->sub_e9120(server, "free_light", 0);
		if (spotlight) {
			spotlight->mass.light_envelope = 1;
			spotlight->mass.distance = 250.0f;
			spotlight->mass.cast_shadow = false;
			spotlight->mass.luminance = 255.0f;
			spotlight->mass.enlight_object = true;
			spotlight->mass.color.set(255.0f, 255.0f, 255.0f);
			spotlight->init();
			spotlight->activate.send(sid, uid, 0);
			spotlight->start_on = false;
		}
		flare_model = skmod_alloc("models/e01/weap/arifle_flare.grn", 0, 0);
		if (flare_model) {
			int count = skmod_get_part_count(flare_model);
			for (i = 0; i < count; i++) {
				const char *part_name = skmod_get_part_name(flare_model, i);
				if (stricmp(part_name, "asflare_mid") == 0)
					skmod_set_shader_by_name(flare_model, "models/e01/weap/asflare_mid.shd", i);
				else if (stricmp(part_name, "asflare_round") == 0)
					skmod_set_shader_by_name(flare_model, "models/e01/weap/asflare_round.shd", i);
			}
		}
		vulcan_shot = false;
		shells = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (shells) {
			shells->number_of_uses = 0;
			shells->type = 3;
			shells->auto_reset = true;
			shells->start_active = false;
			shells->init();
			shells->force_multiplier = 2.0f;
			shells->amount_min = 1;
			shells->amount_max = 1;
			shells->field_c0c = 1.0f;
			shells->field_c10 = 1.0f;
			shells->flare_degree = 0.0f;
			shells->field_c18 = 3;
			shells->particles.sprite_width = 0.3f;
			shells->particles.sprite_height = 0.1f;
		}
		sparks = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (sparks) {
			sparks->number_of_uses = 0;
			sparks->type = 2;
			sparks->auto_reset = true;
			sparks->start_active = false;
			sparks->init();
			sparks->sub_65780("force_multiplier", 1.0f);
			sparks->sub_65780("amount_min", 1.0f);
			sparks->sub_65780("amount_max", 1.0f);
			sparks->sub_65780("scale_min", 2.0f);
			sparks->sub_65780("scale_max", 2.0f);
			sparks->sub_65780("flare_deg", 10.0f);
		}
		muzzle_light = (free_light_e *)game_module->sub_e9120(server, "free_light", 0);
		if (muzzle_light) {
			muzzle_light->mass.enlight_object = true;
			muzzle_light->mass.cast_shadow = false;
			muzzle_light->mass.light_envelope = 0;
			muzzle_light->mass.distance = 50.137f;
			muzzle_light->mass.luminance = 255.0f;
			muzzle_light->mass.color.set(238.0f, 156.0f, 0.0f);
			muzzle_light->init();
			muzzle_light->activate.send(sid, uid, 0);
			muzzle_light->start_on = false;
		}
	}
}

void boss_porkchopper_e::load_model()
{
	int i;
	set_model_skin(def->get_value("model_path", -1), 0);
	skmod_set_part_visible_by_name(model_inst, def->get_value("part_name", def->get_int("ladder_p", -1)), false);
	vulcan->set_model_skin(def->get_value("model_child_vulcan", -1), 0);
	wing->set_model_skin(def->get_value("model_child_wing", -1), 0);
	engine->set_model_skin(def->get_value("model_child_engine", -1), 0);
	if (model_inst && vulcan->model_inst && wing->model_inst && engine->model_inst) {
		attach_actor(def->get_value("bone_parent_wing", -1), def->get_value("bone_child_wing", -1), wing);
		attach_actor(def->get_value("bone_parent_vulcan", -1), def->get_value("bone_child_vulcan", -1), vulcan);
		attach_actor(def->get_value("bone_parent_engine", -1), def->get_value("bone_child_engine", -1), engine);
		vulcan_pose = skmod_open_pose(1);
		if (vulcan_pose) {
			skmod_set_pose_bone_name(vulcan_pose, 0, def->get_value("bone_parent_vulcan", -1));
			skmod_copy_pose_bones(vulcan_pose, model_inst);
		}
		int count = def->get_int("high_part", -1);
		for (i = 0; i < count; i++) {
			if (strcmp(def->get_value("part_name", i), "")) {
				switch (def->get_int("part_modl", i)) {
				case 0:
					set_part_skin_by_name(def->get_value("part_name", i), def->get_value("skin_path", def->get_int("part_skin", i)));
					break;
				case 2:
					skmod_set_shader_by_name(vulcan->model_inst, def->get_value("skin_path", def->get_int("part_skin", i)), skmod_get_part_index(vulcan->model_inst, def->get_value("part_name", i)));
					break;
				case 3:
					skmod_set_shader_by_name(engine->model_inst, def->get_value("skin_path", def->get_int("part_skin", i)), skmod_get_part_index(engine->model_inst, def->get_value("part_name", i)));
					break;
				case 4:
					skmod_set_shader_by_name(wing->model_inst, def->get_value("skin_path", def->get_int("part_skin", i)), skmod_get_part_index(wing->model_inst, def->get_value("part_name", i)));
					break;
				}
			}
		}
		for (i = 0; i < seat_count; i++)
			seat_bones[i] = skmod_get_bone_index(model_inst, def->get_value("ladder_bone_name", i));
		def_pool_t *pool = def->get_children();
		for (int j = 0; j < NUM_CHOPPER_ANIMS; j++) {
			def_obj_t *anim_def = pool->find("anim", j);
			switch (anim_def->get_int("modl", -1)) {
			case 0:
				anims[j].model = model_inst;
				break;
			case 2:
				anims[j].model = vulcan->model_inst;
				break;
			case 3:
				anims[j].model = engine->model_inst;
				break;
			case 4:
				anims[j].model = wing->model_inst;
				break;
			}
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
	villain = skmod_alloc("models/e01/monst/villianx.grn", 0, 0);
	if (villain) {
		for (i = 0; i < skmod_get_part_count(villain); i++) {
			if (!strcmp(skmod_get_part_name(villain, i), "villianx_access_alpha"))
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_access_alpha.shd", i);
			else if (!strcmp(skmod_get_part_name(villain, i), "villianx_head"))
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_head.shd", i);
			else if (!strcmp(skmod_get_part_name(villain, i), "villianx_laser"))
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx_laser.shd", i);
			else
				skmod_set_shader_by_name(villain, "models/e01/monst/villianx.shd", i);
		}
		skmod_set_part_visible_by_name(villain, "villianx_laser", false);
		villain_taunt_data = skmod_load_animation("models/e01/monst/villianex_chopper_taunt.grn");
		villain_laser_data = skmod_load_animation("models/e01/monst/villianex_laser.grn");
		villain_idle_data = skmod_load_animation("models/e01/monst/villianex_idle.grn");
	}
}

void boss_porkchopper_e::set_flash(bool on_wing, bool on_engine)
{
	int i;
	if (on_wing) {
		if (!wing_flash) {
			wing_flash = true;
			for (i = 0; i < skmod_get_part_count(wing->model_inst); i++)
				skmod_set_shader_by_name(wing->model_inst, "models/e01/monst/porkchopper_body_flash.shd", i);
		}
	} else if (wing_flash) {
		wing_flash = false;
		for (i = 0; i < skmod_get_part_count(wing->model_inst); i++)
			skmod_set_shader_by_name(wing->model_inst, "models/e01/monst/porkchopper_body.shd", i);
	}
	if (on_engine) {
		if (!engine_flash) {
			engine_flash = true;
			for (i = 0; i < skmod_get_part_count(engine->model_inst); i++)
				skmod_set_shader_by_name(engine->model_inst, "models/e01/monst/porkchopper_body_parts_flash.shd", i);
		}
	} else if (engine_flash) {
		engine_flash = false;
		for (i = 0; i < skmod_get_part_count(engine->model_inst); i++)
			skmod_set_shader_by_name(engine->model_inst, "models/e01/monst/porkchopper_body_parts.shd", i);
	}
}

void boss_porkchopper_e::destroy()
{
	if (rocket_offsets) {
		mem_sys_free(rocket_offsets);
		rocket_offsets = 0;
	}
	if (own_track) {
		srv_kill(server, own_track);
		own_track = 0;
	}
	if (spawner) {
		srv_kill(server, spawner);
		spawner = 0;
	}
	if (jetwash) {
		srv_kill(server, jetwash);
		jetwash = 0;
	}
	if (spotlight_flare) {
		srv_kill(server, spotlight_flare);
		spotlight_flare = 0;
	}
	if (spotlight) {
		srv_kill(server, spotlight);
		spotlight = 0;
	}
	if (villain_anim && villain)
		skmod_remove_anim(villain, villain_anim);
	if (villain_taunt_data)
		skmod_unload_animation(villain_taunt_data);
	if (villain_laser_data)
		skmod_unload_animation(villain_laser_data);
	if (villain_idle_data)
		skmod_unload_animation(villain_idle_data);
	if (villain) {
		skmod_free(villain);
		villain = 0;
	}
	if (flare_model) {
		skmod_free(flare_model);
		flare_model = 0;
	}
	srv_kill(server, shells);
	shells = 0;
	srv_kill(server, sparks);
	sparks = 0;
	srv_kill(server, muzzle_light);
	muzzle_light = 0;
	srv_kill(server, vulcan);
	vulcan = 0;
	srv_kill(server, wing);
	wing = 0;
	srv_kill(server, engine);
	engine = 0;
	if (idle_sound) {
		snd_delete(idle_sound);
		idle_sound = 0;
	}
	if (damage_idle_sound) {
		snd_delete(damage_idle_sound);
		damage_idle_sound = 0;
	}
	if (fire_vulcan_sound) {
		snd_delete(fire_vulcan_sound);
		fire_vulcan_sound = 0;
	}
	if (windup_vulcan_sound) {
		snd_delete(windup_vulcan_sound);
		windup_vulcan_sound = 0;
	}
	if (fire_vulcan_end_sound) {
		snd_delete(fire_vulcan_end_sound);
		fire_vulcan_end_sound = 0;
	}
	if (fire_rocket_sound) {
		snd_delete(fire_rocket_sound);
		fire_rocket_sound = 0;
	}
	if (door_open_sound) {
		snd_delete(door_open_sound);
		door_open_sound = 0;
	}
	if (door_close_sound) {
		snd_delete(door_close_sound);
		door_close_sound = 0;
	}
	if (ladder_unfurl_sound) {
		snd_delete(ladder_unfurl_sound);
		ladder_unfurl_sound = 0;
	}
	if (lose_wing_sound) {
		snd_delete(lose_wing_sound);
		lose_wing_sound = 0;
	}
	if (lose_part_sound) {
		snd_delete(lose_part_sound);
		lose_part_sound = 0;
	}
	if (voice_lose_him) {
		snd_delete(voice_lose_him);
		voice_lose_him = 0;
	}
	if (voice_vulcan_repaired) {
		snd_delete(voice_vulcan_repaired);
		voice_vulcan_repaired = 0;
	}
	if (voice_go_go_go) {
		snd_delete(voice_go_go_go);
		voice_go_go_go = 0;
	}
	if (voice_get_him) {
		snd_delete(voice_get_him);
		voice_get_him = 0;
	}
	if (voice_taunt1) {
		snd_delete(voice_taunt1);
		voice_taunt1 = 0;
	}
	if (voice_taunt2) {
		snd_delete(voice_taunt2);
		voice_taunt2 = 0;
	}
	if (pig_fall_sound) {
		snd_delete(pig_fall_sound);
		pig_fall_sound = 0;
	}
	if (voice_swipe1) {
		snd_delete(voice_swipe1);
		voice_swipe1 = 0;
	}
	if (voice_swipe2) {
		snd_delete(voice_swipe2);
		voice_swipe2 = 0;
	}
	if (voice_swipe_drop_ammo) {
		snd_delete(voice_swipe_drop_ammo);
		voice_swipe_drop_ammo = 0;
	}
	if (voice_rocket_broken) {
		snd_delete(voice_rocket_broken);
		voice_rocket_broken = 0;
	}
	if (voice_unstoppable) {
		snd_delete(voice_unstoppable);
		voice_unstoppable = 0;
	}
	if (cgd_sound) {
		snd_delete(cgd_sound);
		cgd_sound = 0;
	}
	if (vulcan_pose_anim) {
		skmod_rmv_pose_animation(model_inst, vulcan_pose_anim);
		skmod_close_pose(vulcan_pose);
		vulcan_pose_anim = 0;
		vulcan_pose = 0;
	}
	for (int i = 0; i < NUM_CHOPPER_ANIMS; i++) {
		if (anims[i].data) {
			skmod_unload_animation(anims[i].data);
			anims[i].data = 0;
		}
	}
	if (parts[PART_WING].debris) {
		srv_kill(server, parts[PART_WING].debris);
		parts[PART_WING].debris = 0;
	}
	if (parts[PART_WING].smoke) {
		srv_kill(server, parts[PART_WING].smoke);
		parts[PART_WING].smoke = 0;
	}
	if (parts[PART_GUN].debris) {
		srv_kill(server, parts[PART_GUN].debris);
		parts[PART_GUN].debris = 0;
	}
	if (parts[PART_GUN].smoke) {
		srv_kill(server, parts[PART_GUN].smoke);
		parts[PART_GUN].smoke = 0;
	}
	if (parts[PART_ENGINE].debris) {
		srv_kill(server, parts[PART_ENGINE].debris);
		parts[PART_ENGINE].debris = 0;
	}
	if (parts[PART_ENGINE].smoke) {
		srv_kill(server, parts[PART_ENGINE].smoke);
		parts[PART_ENGINE].smoke = 0;
	}
	if (parts[PART_ENGINE_AUX1].debris) {
		srv_kill(server, parts[PART_ENGINE_AUX1].debris);
		parts[PART_ENGINE_AUX1].debris = 0;
	}
	if (parts[PART_ENGINE_AUX1].smoke) {
		srv_kill(server, parts[PART_ENGINE_AUX1].smoke);
		parts[PART_ENGINE_AUX1].smoke = 0;
	}
	if (parts[PART_ENGINE_AUX3].debris) {
		srv_kill(server, parts[PART_ENGINE_AUX3].debris);
		parts[PART_ENGINE_AUX3].debris = 0;
	}
	if (parts[PART_ENGINE_AUX3].smoke) {
		srv_kill(server, parts[PART_ENGINE_AUX3].smoke);
		parts[PART_ENGINE_AUX3].smoke = 0;
	}
	if (parts[PART_PIGDROP].debris) {
		srv_kill(server, parts[PART_PIGDROP].debris);
		parts[PART_PIGDROP].debris = 0;
	}
	if (parts[PART_PIGDROP].smoke) {
		srv_kill(server, parts[PART_PIGDROP].smoke);
		parts[PART_PIGDROP].smoke = 0;
	}
	if (parts[PART_ENGINE_AUX2].debris) {
		srv_kill(server, parts[PART_ENGINE_AUX2].debris);
		parts[PART_ENGINE_AUX2].debris = 0;
	}
	if (parts[PART_ENGINE_AUX2].smoke) {
		srv_kill(server, parts[PART_ENGINE_AUX2].smoke);
		parts[PART_ENGINE_AUX2].smoke = 0;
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

void boss_porkchopper_e::vf_102(int, float, const vec3_t &, object_e *, entity_t *)
{
	if (vulcan_state == 2 && field_14b8 && vulnerable) {
		vulcan_freeze_end = (float)server->loc_time + vulcan_freeze_time;
		// the bolt starts at a bone of the child, so the child stands in for the helicopter for a moment
		vulcan->parent = (boss_porkchopper_e *)vulcan;
		vulcan->spawn_bolt(vulcan->center_bone, 35.0f, vulcan_freeze_time);
		vulcan->parent = this;
	}
}

void boss_porkchopper_e::s_handler()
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

void boss_porkchopper_e::c_handler()
{
	actor_mover_e::c_handler();
	player = game_module->sub_e7060(server);
	if (!player)
		return;
	if (spawner)
		spawner->track = player->field_b20;
	double elapsed = server->loc_tdelta;
	switch (vulcan_state) {
	case CHOPPER_FLY_IN:
		fly_in(elapsed);
		break;
	case CHOPPER_FIGHT:
		fight(elapsed);
		break;
	case CHOPPER_LEAVE:
		leave(elapsed);
		break;
	case CHOPPER_WAIT:
		if (started) {
			sub_db90(CHOPPER_FIGHT, "trk_phase1");
			villain_taunted = true;
			game_module->sub_e7d70();
			game_module->sub_e7f10((int)(health - wing_lost_health), "ui/shd_hud/pc_ico_wing.shd", 0);
			game_module->sub_e7f30((int)(health - wing_lost_health));
			set_flash(true, false);
			spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "juke_box2");
			juke_box_e_16add0 *juke_box = (juke_box_e_16add0 *)spawn_search_get();
			spawn_search_stop();
			if (juke_box)
				juke_box->active.send(sid, uid, 1);
		}
		break;
	}
	vec3_t dir = track_dir;
	vec3_normalize_fast(&dir, dir);
	vec3_t facing;
	ypr_2_cartes(&facing, mass.c_rotation);
	vec3_normalize_fast(&facing, facing);
	lean_wanted = V_MAX(-1.0f, V_MIN((vec3_dot(dir, facing) * track_speed - speed_min) / (speed_max - speed_min), 1.0f));
	if (lean != lean_wanted) {
		float step = (float)server->loc_tdelta * 0.5f;
		lean += lean < lean_wanted ? step : -step;
		if ((float)fabs(lean - lean_wanted) < step)
			lean = lean_wanted;
	}
	health_part = V_MAX(0.0f, V_MIN(1.0f, div_rgh(health, wing_lost_health)));
	animate(elapsed);
	aim_vulcan();
	trace_jetwash();
	if (spotlight_on.changed) {
		spotlight_on.changed = 0;
		bool on = spotlight_on.value != 0;
		spotlight_flare->active.value = on;
	}
	if (muzzle_light_state) {
		float now = (float)server->loc_time;
		switch (muzzle_light_state) {
		case 1:
			if (now > muzzle_light_time) {
				muzzle_light_time = now + 0.05f;
				muzzle_light_state = 2;
				muzzle_light->activate.send(sid, uid, 1);
				muzzle_light->mass.r_position = muzzle_light_pos;
				muzzle_light->set_transforms_dirty();
			}
			break;
		case 2:
			if (now > muzzle_light_time) {
				muzzle_light_state = 0;
				muzzle_light->activate.send(sid, uid, 0);
			}
			break;
		}
	}
	if (snd_playing(door_open_sound))
		snd_position(door_open_sound, get_world_pos());
	if (snd_playing(door_close_sound))
		snd_position(door_close_sound, get_world_pos());
}

void boss_porkchopper_e::animate(double)
{
	if (!anims[CHOPPER_ANIM_IDLE].active)
		start_anim(CHOPPER_ANIM_IDLE);
	if (!anims[CHOPPER_ANIM_FLY].active)
		start_anim(CHOPPER_ANIM_FLY);
	skmod_set_anim_parm(anims[CHOPPER_ANIM_IDLE].model, anims[CHOPPER_ANIM_IDLE].anim, 4, health_part);
	skmod_set_anim_parm(anims[CHOPPER_ANIM_FLY].model, anims[CHOPPER_ANIM_FLY].anim, 4, 1.0f - health_part);
	if (field_1525) {
		if (!anims[CHOPPER_ANIM_6].active)
			start_anim(CHOPPER_ANIM_6);
		if (!anims[CHOPPER_ANIM_7].active)
			start_anim(CHOPPER_ANIM_7);
		skmod_set_anim_parm(anims[CHOPPER_ANIM_6].model, anims[CHOPPER_ANIM_6].anim, 4, 1.0f - __max(0.0f, lean));
		skmod_set_anim_parm(anims[CHOPPER_ANIM_7].model, anims[CHOPPER_ANIM_7].anim, 4, __max(0.0f, lean));
	} else if (field_1524) {
		if (!anims[CHOPPER_ANIM_LEAN_LEFT].active)
			start_anim(CHOPPER_ANIM_LEAN_LEFT);
		if (!anims[CHOPPER_ANIM_LEAN_RIGHT].active)
			start_anim(CHOPPER_ANIM_LEAN_RIGHT);
		if (!anims[CHOPPER_ANIM_LEAN_NONE].active)
			start_anim(CHOPPER_ANIM_LEAN_NONE);
		skmod_set_anim_parm(anims[CHOPPER_ANIM_LEAN_LEFT].model, anims[CHOPPER_ANIM_LEAN_LEFT].anim, 4, __max(0.0, lean));
		skmod_set_anim_parm(anims[CHOPPER_ANIM_LEAN_RIGHT].model, anims[CHOPPER_ANIM_LEAN_RIGHT].anim, 4, -__min(0.0f, lean));
		skmod_set_anim_parm(anims[CHOPPER_ANIM_LEAN_NONE].model, anims[CHOPPER_ANIM_LEAN_NONE].anim, 4, 1.0 - fabs(lean));
	}
	if (!field_1524) {
		if (anims[CHOPPER_ANIM_LEAN_LEFT].active) {
			skmod_remove_anim(anims[CHOPPER_ANIM_LEAN_LEFT].model, anims[CHOPPER_ANIM_LEAN_LEFT].anim);
			anims[CHOPPER_ANIM_LEAN_LEFT].active = false;
		}
		if (anims[CHOPPER_ANIM_LEAN_RIGHT].active) {
			skmod_remove_anim(anims[CHOPPER_ANIM_LEAN_RIGHT].model, anims[CHOPPER_ANIM_LEAN_RIGHT].anim);
			anims[CHOPPER_ANIM_LEAN_RIGHT].active = false;
		}
		if (anims[CHOPPER_ANIM_LEAN_NONE].active) {
			skmod_remove_anim(anims[CHOPPER_ANIM_LEAN_NONE].model, anims[CHOPPER_ANIM_LEAN_NONE].anim);
			anims[CHOPPER_ANIM_LEAN_NONE].active = false;
		}
	}
	if (anims[CHOPPER_ANIM_DAMAGE].active && skmod_anim_finished(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim)) {
		skmod_remove_anim(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim);
		anims[CHOPPER_ANIM_DAMAGE].active = false;
	}
	if (villain_taunting) {
		if (skmod_anim_finished(villain, villain_anim)) {
			skmod_remove_anim(villain, villain_anim);
			villain_anim = 0;
			villain_taunting = false;
			villain_taunted = true;
			set_villain(3);
		}
	} else if (villain_shooting) {
		if (villain_laser_time != 0.0f) {
			if (villain_laser_time <= get_time()) {
				skmod_remove_anim(villain, villain_anim);
				start_villain_laser();
				villain_laser_time = 0.0f;
			}
		} else if (villain_hit_time != 0.0f) {
			if (villain_hit_time <= get_time()) {
				villain_hit_time = 0.0f;
				vec3_t seat;
				get_bone_world_pos(&seat, seat_bones[0]);
				if (player->get_world_pos().dist_squared(seat) <= 6400.0f) {
					vec3_t impulse;
					impulse[0] = 0.0f;
					impulse[1] = -100.0f;
					impulse[2] = 0.0f;
					player->vf_102(1, 20.0f, impulse, this, this);
				}
			}
		} else if (villain_end_time == 0.0f) {
			if (skmod_anim_finished(villain, villain_anim)) {
				skmod_remove_anim(villain, villain_anim);
				start_villain_idle();
				set_door(false);
				villain_end_time = (float)server->loc_time + 1.0f;
			}
		} else if (villain_end_time != 0.0f && (float)server->loc_time >= villain_end_time) {
			villain_end_time = 0.0f;
			villain_shooting = false;
			villain_shot = true;
			duke_near_time = 0.0f;
			set_villain(0);
		}
	}
	if (anims[CHOPPER_ANIM_DOOR_OPEN].active && skmod_anim_finished(anims[CHOPPER_ANIM_DOOR_OPEN].model, anims[CHOPPER_ANIM_DOOR_OPEN].anim))
		anims[CHOPPER_ANIM_DOOR_OPEN].active = false;
	if (anims[CHOPPER_ANIM_DOOR_CLOSE].active && skmod_anim_finished(anims[CHOPPER_ANIM_DOOR_CLOSE].model, anims[CHOPPER_ANIM_DOOR_CLOSE].anim))
		anims[CHOPPER_ANIM_DOOR_CLOSE].active = false;
}

void boss_porkchopper_e::play_damage_anim(float)
{
	if (anims[CHOPPER_ANIM_DAMAGE].active)
		skmod_remove_anim(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim);
	start_anim(CHOPPER_ANIM_DAMAGE);
}

void boss_porkchopper_e::fly_in(double)
{
	snd_position(idle_sound, get_world_pos());
	if (!track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x70, &track_speed, &track_dir)) {
		mass.r_position = start;
		set_transforms_dirty();
		vulcan_state = CHOPPER_WAIT;
		track_time = 0.0f;
		track_point = -1;
	}
	if (!rockets_done) {
		if (rockets_fired < rockets) {
			if ((float)server->loc_time > rocket_latency + rocket_time) {
				rocket_time = (float)server->loc_time;
				rockets_fired++;
				if (rockets_fired == 1)
					fire_rocket(true, false, 0, false);
				else
					fire_rocket(false, false, 0, false);
			}
		} else {
			rockets_done = true;
		}
	}
	if (track_point == 2 && !villain_taunting && !villain_taunted) {
		set_villain(1);
		if (voice_taunt1)
			snd_play(voice_taunt1);
	}
}




void boss_porkchopper_e::fight(double)
{
	// The order of one sum near the end (way * (part * 0.5f) + from) needs nine or more scalar locals in front of it.
	// Their number is measured, which values had a name is inferred.
	matrix_t view;
	const vec3_t &position = get_world_pos();
	snd_position(idle_sound, position);
	if (field_1458) {
		if (!track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x70, &track_speed, &track_dir)) {
			field_1458 = false;
			track = track->next_track;
			track_point = 0;
			track_time = 0.0f;
			track_step = 1;
			rockets_fired = 0;
			actor_debris_e *debris = parts[PART_WING].debris;
			debris->field_bed = true;
			vulnerable = true;
			set_flash(true, false);
			game_module->sub_e7f10((int)(health - wing_lost_health), "ui/shd_hud/pc_ico_wing.shd", 0);
			game_module->sub_e7f30((int)(health - wing_lost_health));
			set_villain(3);
		}
		if (track_point == 2 && rockets_fired == 0) {
			// The first rocket breaks a wall of the map instead of the player.
			actor_player_e *duke = player;
			rockets_fired = 1;
			float damage = rocket_damage;
			float speed = rocket_speed;
			rocket_damage = 0.01f;
			rocket_speed = 3000.0f;
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x2000, "brk_intro");
			player = (actor_player_e *)spawn_search_get();
			spawn_search_stop();
			fire_rocket(true, false, 0, false);
			player = duke;
			rocket_damage = damage;
			rocket_speed = speed;
		}
	} else if (!field_14b8 && drop_pig_num != 0 && !field_1525) {
		track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x64, &track_speed, &track_dir);
		if (health <= wing_lost_health) {
			field_14b8 = true;
			vulnerable = false;
			set_flash(false, false);
			game_module->sub_e7f10(0, 0, 0);
			snd_play(voice_rocket_broken);
			vf_131(&view);
			own_track->destroy();
			own_track->route_point[0] = get_world_pos();
			own_track->route_dir[0] = own_track->route_point[0];
			own_track->route_orient[0] = mass.c_rotation;
			own_track->route_speed[0] = track_speed;
			view.mult_point(&own_track->route_point[1], vec3_t(0.0f, 0.0f, 400.0f));
			own_track->route_dir[1] = own_track->route_point[1];
			view.mult_vector(&own_track->route_orient[1], vec3_t(0.0f, -0.03f, 1.0f));
			cartes_2_ypr(&own_track->route_orient[1], own_track->route_orient[1]);
			own_track->route_speed[1] = track_speed * 0.5f;
			view.mult_point(&own_track->route_point[2], vec3_t(0.0f, 0.0f, 600.0f));
			own_track->route_dir[2] = own_track->route_point[2];
			view.mult_vector(&own_track->route_orient[2], vec3_t(0.0f, 0.0f, 1.0f));
			cartes_2_ypr(&own_track->route_orient[2], own_track->route_orient[2]);
			own_track->route_speed[2] = 10.0f;
			own_track->route_point_count = 3;
			own_track->route_dir_count = 3;
			own_track->route_orient_count = 3;
			own_track->route_speed_count = 3;
			own_track->init();
			track_point = 0;
			track_time = 0.0f;
			track_step = 1;
		} else if (track_point != 0 && track_point != 2) {
			if (villain_taunted && villain_state != 4 && track_point < 2) {
				set_villain(4);
			} else if (rockets_done) {
				rockets_fired = 0;
				rockets_done = false;
			}
		} else if (!rockets_done) {
			if (rockets_fired < rockets) {
				float time = (float)server->loc_time;
				if (time > rocket_latency + rocket_time) {
					if (track_point == 0) {
						if (rockets_fired == 0)
							fire_rocket(true, false, 0, true);
						else
						fire_rocket(false, false, 0, true);
					} else {
						if (rockets_fired == 0)
							fire_rocket(true, true, 0, true);
						else
						fire_rocket(false, true, rockets_fired, true);
					}
					rockets_fired++;
					rocket_time = (float)server->loc_time;
				}
			} else {
				rockets_done = true;
				rockets = track_point == 0 ? rocket_num2 : rocket_num;
				rocket_latency -= track_point == 0 ? 0.15f : -0.15f;
			}
		} else if (!villain_taunted && !villain_taunting && player->mass.r_position[0] <= mass.r_position[0] && player->mass.r_position[2] <= mass.r_position[2]) {
			set_villain(1);
			if (voice_taunt2)
				snd_play(voice_taunt2);
		}
	} else if (drop_pig_num != 0) {
		if (!field_1524) {
			own_track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x70, &track_speed, &track_dir);
			if (anims[CHOPPER_ANIM_DAMAGE].active) {
				if (skmod_anim_finished(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim)) {
					skmod_remove_anim(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim);
					anims[CHOPPER_ANIM_DAMAGE].active = false;
					skmod_set_part_visible_by_name(model_inst, def->get_value("part_name", def->get_int("ladder_p", -1)), true);
					start_anim(CHOPPER_ANIM_LADDER);
					const vec3_t &position = get_world_pos();
					snd_position(ladder_unfurl_sound, position);
					snd_play(ladder_unfurl_sound);
				}
			} else if (skmod_anim_finished(anims[CHOPPER_ANIM_LADDER].model, anims[CHOPPER_ANIM_LADDER].anim)) {
				skmod_remove_anim(anims[CHOPPER_ANIM_LADDER].model, anims[CHOPPER_ANIM_LADDER].anim);
				anims[CHOPPER_ANIM_LADDER].active = false;
				field_1524 = true;
				track = track->next_track;
				vf_131(&view);
				own_track->destroy();
				own_track->route_point[0] = get_world_pos();
				own_track->route_dir[0] = own_track->route_point[0];
				own_track->route_orient[0] = mass.c_rotation;
				own_track->route_speed[0] = track_speed;
				vec3_t dir, way;
				float dist = point_dist_squared(get_world_pos(), track->route_point[1]);
				if (dist < 500.0f * 500.0f) {
					way.set(0.0f, 0.0f, 500.0f);
					dir = track->route_point[1] - track->route_point[0];
					cartes_2_ypr(&dir, dir);
					way.rotate(dir);
				} else {
					way.set(0.0f, 0.0f, 0.0f);
				}
				own_track->route_point[2] = way + track->route_point[1];
				own_track->route_dir[2] = own_track->route_point[2];
				view.mult_vector(&own_track->route_orient[2], vec3_t(0.0f, 0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[2], own_track->route_orient[2]);
				own_track->route_speed[2] = 10.0f;
				vec3_t middle = (own_track->route_point[2] - get_world_pos()) * 0.5f;
				own_track->route_point[1] = middle + get_world_pos();
				own_track->route_dir[1] = own_track->route_point[1];
				view.mult_vector(&own_track->route_orient[1], vec3_t(0.0f, -0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[1], own_track->route_orient[1]);
				own_track->route_speed[1] = 400.0f;
				own_track->init();
				track_point = 0;
				track_time = 0.0f;
				track_step = 1;
			}
		} else if (!own_track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x70, &track_speed, &track_dir)) {
			if (own_track->route_point_count == 3) {
				own_track->destroy();
				own_track->route_point_count = 6;
				own_track->route_dir_count = 6;
				own_track->route_orient_count = 6;
				own_track->route_speed_count = 6;
				vulnerable = true;
				vulcan_vulnerable = true;
				actor_debris_e *wing = parts[PART_WING].debris;
				if (wing) {
					srv_kill(server, wing);
					parts[PART_WING].debris = 0;
				}
				entity_t *smoke = parts[PART_WING].smoke;
				if (smoke) {
					srv_kill(server, smoke);
					parts[PART_WING].smoke = 0;
				}
				actor_debris_e *debris = parts[PART_GUN].debris;
				debris->field_bed = true;
				spawner->track = player->field_b20;
				set_villain(4);
				game_module->sub_e7f10(rider_count, "ui/shd_hud/pc_ico_pig.shd", 1);
				game_module->sub_e7f30(rider_count);
			} else {
				own_track->destroy();
			}
			// Fly to the end of the track that is farther away.
			int target = get_world_pos().dist_squared(track->route_point[0]) < get_world_pos().dist_squared(track->route_point[1]) ? 1 : 0;
			vec3_t from = get_world_pos();
			vec3_t way = track->route_point[target] - from;
			vf_131(&view);
			if (drop_pig_num > field_14c0) {
				int r = rand() & 31;
				float part = r * 0.01f;
				part += 0.34f;
				own_track->route_point[0] = from;
				own_track->route_dir[0] = own_track->route_point[0];
				view.mult_vector(&own_track->route_orient[0], vec3_t(0.0f, target ? -0.03f : 0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[0], own_track->route_orient[0]);
				own_track->route_speed[0] = 10.0f;
				own_track->route_point[1] = way * (part * 0.5f) + from;
				own_track->route_dir[1] = own_track->route_point[1];
				view.mult_vector(&own_track->route_orient[1], vec3_t(0.0f, target ? -0.08f : 0.08f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[1], own_track->route_orient[1]);
				own_track->route_speed[1] = 400.0f;
				own_track->route_point[2] = way * (part + 0.005f) + from;
				own_track->route_dir[2] = own_track->route_point[2];
				view.mult_vector(&own_track->route_orient[2], vec3_t(0.0f, target ? 0.03f : -0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[2], own_track->route_orient[2]);
				own_track->route_speed[2] = 10.0f;
				own_track->route_point[3] = way * (part - 0.005f) + from;
				own_track->route_dir[3] = own_track->route_point[3];
				view.mult_vector(&own_track->route_orient[3], vec3_t(0.0f, target ? -0.03f : 0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[3], own_track->route_orient[3]);
				own_track->route_speed[3] = 10.0f;
				own_track->route_point[4] = way * ((1.0f - part) * 0.5f + part) + from;
				own_track->route_dir[4] = own_track->route_point[4];
				view.mult_vector(&own_track->route_orient[4], vec3_t(0.0f, target ? -0.08f : 0.08f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[4], own_track->route_orient[4]);
				own_track->route_speed[4] = 400.0f;
				own_track->route_point[5] = track->route_point[target];
				own_track->route_dir[5] = own_track->route_point[5];
				view.mult_vector(&own_track->route_orient[5], vec3_t(0.0f, target ? 0.03f : -0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[5], own_track->route_orient[5]);
				own_track->route_speed[5] = 10.0f;
				own_track->init();
				track_point = 0;
				track_time = 0.0f;
				track_step = 1;
			} else {
				own_track->route_point[0] = from;
				own_track->route_dir[0] = own_track->route_point[0];
				view.mult_vector(&own_track->route_orient[0], vec3_t(0.0f, target ? -0.03f : 0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[0], own_track->route_orient[0]);
				own_track->route_speed[0] = 10.0f;
				own_track->route_point[1] = way * 0.2f + from;
				own_track->route_dir[1] = own_track->route_point[1];
				own_track->route_orient[1] = own_track->route_orient[0];
				own_track->route_speed[1] = 200.0f;
				own_track->route_point[2] = way * 0.4f + from;
				own_track->route_dir[2] = own_track->route_point[2];
				own_track->route_orient[2] = own_track->route_orient[0];
				own_track->route_speed[2] = 200.0f;
				own_track->route_point[3] = way * 0.6f + from;
				own_track->route_dir[3] = own_track->route_point[3];
				own_track->route_orient[3] = own_track->route_orient[0];
				own_track->route_speed[3] = 200.0f;
				own_track->route_point[4] = way * 0.8f + from;
				own_track->route_dir[4] = own_track->route_point[4];
				own_track->route_orient[4] = own_track->route_orient[0];
				own_track->route_speed[4] = 200.0f;
				own_track->route_point[5] = track->route_point[target];
				own_track->route_dir[5] = own_track->route_point[5];
				view.mult_vector(&own_track->route_orient[5], vec3_t(0.0f, target ? 0.03f : -0.03f, 1.0f));
				cartes_2_ypr(&own_track->route_orient[5], own_track->route_orient[5]);
				own_track->route_speed[5] = 10.0f;
				own_track->init();
				track_point = 0;
				track_time = 0.0f;
				track_step = 1;
			}
			field_14b9 = false;
			field_14ba = false;
		} else if ((drop_pig_num > field_14c0 && !field_14b9 && track_point == 2)
			|| (drop_pig_num <= field_14c0 && !field_14ba && track_point == 1)
			|| (drop_pig_num <= field_14c0 && !field_14b9 && track_point == 3)) {
			if (!anims[CHOPPER_ANIM_DOOR_OPEN].active && !anims[CHOPPER_ANIM_DOOR_CLOSE].active) {
				set_door(true);
				if (!field_14ba)
					vulcan_fire = true;
				if (!field_14ba && drop_pig_num <= field_14c0) {
					field_14ba = true;
					spawner->set_value_size("monst_spawnscr", 0);
					snd_play(rand() & 1 ? voice_go_go_go : voice_get_him);
				} else {
					field_14b9 = true;
					drop_pig_num--;
					if (drop_pig_num == 0) {
						field_14b8 = false;
						vulcan_vulnerable = false;
					} else {
						snd_play(rand() & 1 ? voice_go_go_go : voice_get_him);
					}
					spawner->set_value_size("monst_spawnscr", 1);
					spawner->set_value("monst_spawnscr", "scripts/pwrup/lbullet.sc");
				}
				spawner->sub_b5f70();
			}
		} else if (door_opened != 0.0f && door_opened < get_time()) {
			set_door(false);
		} else if (vulcan_fire_start != 0.0f && vulcan_fire_for_time_hb * 2.5f + vulcan_fire_start < get_time()) {
			vulcan_fire = false;
		}
	} else {
		vulcan_fire = false;
		sub_db90(CHOPPER_LEAVE, track->end_link_name);
	}
}

void boss_porkchopper_e::leave(double)
{
	if (health <= 0.0f) {
		if (vulnerable) {
			game_module->sub_e7060(server)->sub_792f0(1, 0, 100, true, false);
			game_module->sub_e7f10(0, 0, 0);
			dead.send(sid, uid, 1);
			vulnerable = false;
			set_flash(false, false);
			vulcan_fire = false;
			snd_play(cgd_sound);
		}
		return;
	}
	snd_element_t *sound;
	if (health <= engine_bp3_health)
		sound = damage_idle_sound;
	else
		sound = idle_sound;
	snd_position(sound, get_world_pos());
	float rate = V_MIN(1.1f, V_MAX(1.0f, track_speed * 0.001f));
	snd_rate(sound, rate);
	if (!snd_playing(sound)) {
		snd_stop(sound == damage_idle_sound ? idle_sound : damage_idle_sound);
		snd_play(sound);
	}
	if (field_1458) {
		mass.physics = 0;
		if (!field_14bb && !field_15b4 && riders.get_count() > 0) {
			snd_play(pig_fall_sound);
			snd_play(voice_unstoppable);
			field_15b4 = (class_129cd8 *)riders.get_ptr(riders.get_last());
			field_14bb = true;
		}
		if (field_15b4)
			snd_position(pig_fall_sound, field_15b4->get_world_pos());
		if (riders.get_count() <= 0)
			game_module->sub_e7f10(0, 0, 0);
		if (track_point == 4 && !field_1525) {
			if (door_opened != 0.0f && door_opened < get_time())
				set_door(false);
			if (riders.get_count() <= 0) {
				field_1525 = true;
				speed_max = def->get_real("fast_speed_hb", -1);
				speed_min = def->get_real("slow_speed_hb", -1);
				track_time = 0.0f;
				spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "script_phase3");
				script_entity_e *script = (script_entity_e *)spawn_search_get();
				spawn_search_stop();
				script->sub_b40f0();
			}
		} else if (!track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x70, &track_speed, &track_dir)) {
			mass.physics = 1;
			track_point = 0;
			track_time = 0.0f;
			track_step = 1;
			field_1458 = false;
			vulnerable = true;
			set_flash(false, true);
			game_module->sub_e7f10((int)health, "ui/shd_hud/pc_ico_eng.shd", 0);
			game_module->sub_e7f30((int)health);
			vulcan_vulnerable = true;
			vulcan_spinup = (float)server->loc_time;
			parts[PART_ENGINE].debris->field_bed = true;
			parts[PART_ENGINE_AUX1].debris->field_bed = true;
			parts[PART_ENGINE_AUX3].debris->field_bed = true;
			parts[PART_PIGDROP].debris->field_bed = true;
			parts[PART_ENGINE_AUX2].debris->field_bed = true;
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track->end_link_name);
			track = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
			set_villain(0);
		}
	} else {
		int old_point = track_point;
		track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x64, &track_speed, &track_dir);
		if (old_point != track_point && (track_point == 3 || track_point == 7 || track_point == 11))
			snd_play(voice_lose_him);
		if (!villain_shooting && track_point != 3 && track_point != 7 && track_point != 11 && player) {
			vec3_t seat;
			get_bone_world_pos(&seat, seat_bones[0]);
			if (player->get_world_pos().dist_squared(seat) <= 14400.0f) {
				duke_near_time += (float)server->loc_tdelta;
				if (duke_near_time >= 5.0f)
					set_villain(2);
			} else {
				duke_near_time = 0.0f;
			}
		} else {
			duke_near_time = 0.0f;
		}
		if (vulcan_spinning) {
			if (vulcan_fire && vulcan_fire_start != 0.0f && vulcan_fire_for_time_hb + vulcan_fire_start < (float)server->loc_time)
				vulcan_fire = false;
		} else {
			if (!vulcan_fire && vulcan_fire_tween_time_hb + vulcan_spinup < (float)server->loc_time)
				vulcan_fire = true;
		}
	}
}

void boss_porkchopper_e::aim_vulcan()
{
	vulcan_shot = false;
	float elapsed = (float)server->loc_tdelta;
	float now = (float)server->loc_time;
	if (parts[PART_GUN].debris && parts[PART_GUN].debris->field_bed) {
		get_bone_world_pos(&parts[PART_GUN].debris->mass.r_position, bone_vulcan_spawn);
		parts[PART_GUN].smoke->mass.r_position = parts[PART_GUN].debris->mass.r_position;
		parts[PART_GUN].smoke->set_transforms_dirty();
		parts[PART_GUN].debris->set_transforms_dirty();
	}
	if (vulcan_health <= 0.0f) {
		if (vulcan_revive_time + vulcan_lost_time < now) {
			snd_play(voice_vulcan_repaired);
			vulcan_health = vulcan_max_health * 0.25f;
		}
		if (!anims[CHOPPER_ANIM_VULCAN].active)
			return;
	} else {
		if (!vulcan_pose_anim) {
			vulcan_pose_anim = skmod_add_pose_animation(model_inst, vulcan_pose, loop_forever);
			skmod_anim_priority(model_inst, vulcan_pose_anim, 1000.0);
		}
		bool aim = false;
		if (vulcan_aim_time < now) {
			aim = true;
			vulcan_aim_time = now + 0.5f;
		}
		if (vulcan_vulnerable) {
			if (aim) {
				vec3_t dir(0.0f, 0.0f, 0.0f);
				get_bone_world_pos(&dir, bone_parent_vulcan);
				dir = player->get_world_pos() - dir;
				vec3_normalize_fast(&dir, dir);
				vec3_t facing;
				ypr_2_cartes(&facing, mass.c_rotation);
				vulcan_angle_wanted = RAD2DEG(acos(V3_DOT(dir, facing)));
			}
		} else {
			vulcan_angle_wanted = 0.0f;
		}
		if (fabs(vulcan_angle - vulcan_angle_wanted) > 1.0) {
			if (aim) {
				if (vulcan_angle < 0.0f)
					vulcan_angle += 360.0f;
				else if (vulcan_angle >= 360.0f)
					vulcan_angle -= 360.0f;
				if (vulcan_angle_wanted < 0.0f)
					vulcan_angle_wanted += 360.0f;
				else if (vulcan_angle_wanted >= 360.0f)
					vulcan_angle_wanted -= 360.0f;
			}
			float delta = vulcan_angle_wanted - vulcan_angle;
			float step = elapsed * vulcan_rotate_speed;
			if (!(vulcan_freeze_end > now)) {
				if (fabs(delta) < step)
					vulcan_angle = vulcan_angle_wanted;
				else if ((delta < 180.0f && delta > 0.0f) || delta < -180.0f)
					vulcan_angle += step;
				else
					vulcan_angle -= step;
			}
		}
	}
	if (vulcan_fire) {
		if (!vulcan_spinning) {
			vulcan_spinup = now;
			vulcan_spinning = true;
			vulcan_fire_start = 0.0f;
			if (anims[CHOPPER_ANIM_VULCAN].active)
				skmod_remove_anim(anims[CHOPPER_ANIM_VULCAN].model, anims[CHOPPER_ANIM_VULCAN].anim);
			start_anim(CHOPPER_ANIM_VULCAN);
			snd_position(windup_vulcan_sound, vulcan->get_world_pos());
			snd_play(windup_vulcan_sound);
		}
		skmod_set_anim_parm(anims[CHOPPER_ANIM_VULCAN].model, anims[CHOPPER_ANIM_VULCAN].anim, 2, V_MAX(0.0f, V_MIN((now - vulcan_spinup) / vulcan_spinup_time, 1.0f)));
		if (vulcan_spinup + vulcan_spinup_time < now) {
			if (vulcan_fire_start == 0.0f) {
				vulcan_fire_start = now;
				vulcan_last_shot = now;
				snd_position(fire_vulcan_sound, vulcan->get_world_pos());
				snd_play(fire_vulcan_sound);
			}
			int shots = (int)floor((now - vulcan_last_shot) / vulcan_shot_time);
			for (int i = 0; i < shots; i++) {
				actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
				if (bullet) {
					bullet->init();
					get_bone_world_pos(&muzzle, bone_bullet_spawn);
					muzzle_dir.set(-vulcan_angle, 0.0f, 0.0f);
					ypr_2_cartes(&muzzle_dir, muzzle_dir);
					mass.axial.matrix.mult_vector(&muzzle_dir);
					muzzle += muzzle_dir * 58.0f;
					bullet->mass.r_position = muzzle;
					bullet->mass.position_velocity = muzzle_dir * 200.0f;
					bullet->mass.stop_matcher.deny_superset(2, 0x2000, false);
					bullet->mass.coll_matcher.deny_superset(2, 0x2000, false);
					bullet->mass.stop_matcher.deny_superset(2, 0x20, false);
					bullet->mass.coll_matcher.deny_superset(2, 0x20, false);
					bullet->mass.stop_matcher.deny_superset(2, 0x200000, false);
					bullet->mass.coll_matcher.deny_superset(2, 0x200000, false);
					bullet->sub_39000(this, 0.2f, true, false);
					bullet->sub_39000(vulcan, 0.2f, true, false);
					bullet->vf_131("proj_damage", vulcan_damage);
					bullet->sub_39980(this);
					bullet->field_bcc = 1.5f;
					bullet->expire_time = 0.0f;
					vulcan_shot = true;
					muzzle_light_time = now + 0.05f;
					muzzle_light_state = 1;
					muzzle_light_pos = muzzle;
					if (shells) {
						shells->activate.send(sid, uid, 1);
						shells->mass.r_position = muzzle;
						shells->field_c20 = 0.0f;
						shells->sub_662c0(-1080.0f, 1080.0f);
						shells->set_transforms_dirty();
					}
					if (sparks) {
						sparks->activate.send(sid, uid, 1);
						sparks->mass.r_position = muzzle;
						sparks->set_transforms_dirty();
					}
				}
				vulcan_last_shot = now;
			}
		}
	} else if (vulcan_spinning) {
		float speed = 1.0f - V_MAX(0.0f, V_MIN((now - vulcan_last_shot) / vulcan_spindown_time, 1.0f));
		skmod_set_anim_parm(anims[CHOPPER_ANIM_VULCAN].model, anims[CHOPPER_ANIM_VULCAN].anim, 2, speed);
		if (snd_playing(fire_vulcan_sound)) {
			snd_stop(fire_vulcan_sound);
			snd_position(fire_vulcan_end_sound, vulcan->get_world_pos());
			snd_play(fire_vulcan_end_sound);
		}
		if (vulcan_spindown_time + vulcan_last_shot < now) {
			vulcan_spinning = false;
			vulcan_last_shot = 0.0f;
			vulcan_fire_start = 0.0f;
			if (anims[CHOPPER_ANIM_VULCAN].active) {
				skmod_remove_anim(anims[CHOPPER_ANIM_VULCAN].model, anims[CHOPPER_ANIM_VULCAN].anim);
				anims[CHOPPER_ANIM_VULCAN].active = false;
			}
		}
	}
	if (fire_vulcan_sound && snd_playing(fire_vulcan_sound))
		snd_position(fire_vulcan_sound, vulcan->get_world_pos());
	if (fire_vulcan_end_sound && snd_playing(fire_vulcan_end_sound))
		snd_position(fire_vulcan_end_sound, vulcan->get_world_pos());
	if (windup_vulcan_sound && snd_playing(windup_vulcan_sound))
		snd_position(windup_vulcan_sound, vulcan->get_world_pos());
	skmod_set_pose_rotation(vulcan_pose, 0, vec3_t(vulcan_angle, 0.0f, 0.0f), 0);
}

void boss_porkchopper_e::fire_rocket(bool aim, bool from_above, int n, bool last)
{
	actor_proj_pc_rocket_e *rocket = (actor_proj_pc_rocket_e *)game_module->sub_e90e0(server, "scripts/proj/pc_rocket.sc", "pc_rocket");
	if (rocket && (rocket->type & 2) && (rocket->type_user & 0x400)) {
		get_bone_world_pos(&rocket->mass.r_position, bone_wing_spawn);
		if (from_above) {
			if (aim) {
				float side = (float)(rand() & 63);
				rocket_target = player->get_world_pos() + vec3_t(side, 1000.0f, 0.0f);
				rocket_target[0] -= (rockets >> 1) * rocket_spacing;
				player->field_b20->vf_123(&rocket_target);
				rocket_fall_time = (float)server->loc_time + 3.0f;
			}
			vec3_t top = rocket->mass.r_position + vec3_t(0.0f, 1000.0f, 0.0f);
			vec3_t dir(0.0f, 1.0f, 0.0f);
			const vec3_t &offset = rocket_offsets[n];
			vec3_t target = rocket_target + offset;
			player->field_b20->vf_123(&target);
			rocket->sub_4c3f0(top, target, rocket_fall_time, rocket_speed * 0.75f);
			cartes_2_ypr(&rocket->mass.c_rotation, dir);
			rocket->apply_acceleration(dir * rocket_speed);
		} else {
			if (aim) {
				rocket_target = player->get_world_pos();
				if (player->type & 2) {
					player->vf_105(&rocket_target, rocket_target);
					rocket_target[0] = rocket_target[0] + player->vf_100()[0];
					rocket_target[1] -= player->mass.dimensions[1] - player->mass.dimensions_yred;
					rocket_target[2] += player->vf_100()[2];
				}
				rocket_target -= rocket->mass.r_position;
				rocket_target = rocket_target.normalize_fast();
			}
			cartes_2_ypr(&rocket->mass.c_rotation, rocket_target);
			rocket->apply_acceleration(rocket_target * rocket_speed);
		}
		rocket->set_transforms_dirty();
		rocket->sub_39000(this, 2.0f, true, false);
		rocket->sub_39000(engine, 2.0f, true, false);
		rocket->sub_39000(wing, 2.0f, true, false);
		rocket->sub_39000(vulcan, 2.0f, true, false);
		rocket->damage_radius = rocket_radius;
		rocket->damage = rocket_damage;
		rocket->last = last;
		rocket->chopper = this;
		snd_position(fire_rocket_sound, get_world_pos());
		snd_play(fire_rocket_sound);
	}
}

void boss_porkchopper_e::sub_db90(int new_state, char *track_name)
{
	float rate_min = game_module->sub_e8030() == 0 ? 25.0f : game_module->sub_e8030() == 1 ? 35.0f : 50.0f;
	float rate_max = game_module->sub_e8030() == 0 ? 30.0f : game_module->sub_e8030() == 1 ? 40.0f : 60.0f;
	int spawn_min = game_module->sub_e8030() == 0 ? 2 : game_module->sub_e8030() == 1 ? 3 : 5;
	int spawn_max = game_module->sub_e8030() == 0 ? 3 : game_module->sub_e8030() == 1 ? 4 : 6;
	int scale_min = game_module->sub_e8030() == 0 ? 400 : game_module->sub_e8030() == 1 ? 300 : 200;
	int scale_max = game_module->sub_e8030() == 0 ? 500 : game_module->sub_e8030() == 1 ? 400 : 300;
	float radius = game_module->sub_e8030() == 0 ? 120.0f : game_module->sub_e8030() == 1 ? 110.0f : 100.0f;
	int max_particles = game_module->sub_e8030() == 0 ? 75 : game_module->sub_e8030() == 1 ? 95 : 120;
	switch (new_state) {
	case CHOPPER_WAIT:
		mass.r_position = start;
		set_transforms_dirty();
		vulcan_state = CHOPPER_WAIT;
		track_time = 0.0f;
		track_point = -1;
		if (snd_playing(idle_sound))
			snd_stop(idle_sound);
		set_villain(0);
		break;
	case CHOPPER_FLY_IN:
		{
			snd_position(idle_sound, get_world_pos());
			snd_play(idle_sound);
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
			utility_track_e *new_track = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
			if (new_track) {
				track = new_track;
				mass.r_position = new_track->route_point[0];
				track_step = 1;
				track_time = 0.0f;
				track_point = 0;
				set_transforms_dirty();
				vulcan_state = CHOPPER_FLY_IN;
			}
			rockets = rocket_num;
			rockets_fired = 0;
			rockets_done = false;
			rocket_time = 0.0f;
			vulnerable = false;
			set_villain(3);
		}
		break;
	case CHOPPER_FIGHT:
		{
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
			utility_track_e *new_track = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
			if (new_track) {
				track = new_track;
				mass.r_position = new_track->route_point[0];
				track_step = 1;
				track_time = 0.0f;
				track_point = 0;
				set_transforms_dirty();
				vulcan_state = CHOPPER_FIGHT;
			}
			rockets = rocket_num;
			rockets_fired = 0;
			rockets_done = false;
			rocket_time = 0.0f;
			speed_max = def->get_real("fast_speed_rb", -1);
			speed_min = def->get_real("slow_speed_rb", -1);
			snd_position(idle_sound, get_world_pos());
			snd_play(idle_sound);
			parts[PART_WING].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_WING].debris->field_bed = false;
			parts[PART_WING].debris->sub_655b0("metal");
			parts[PART_WING].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_WING].debris->sub_65780("amount_min", 5.0f);
			parts[PART_WING].debris->sub_65780("amount_max", 10.0f);
			parts[PART_WING].debris->sub_65780("scale_min", 0.8f);
			parts[PART_WING].debris->sub_65780("scale_max", 1.2f);
			parts[PART_WING].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_WING].debris->auto_reset = true;
			parts[PART_WING].debris->number_of_uses = 0;
			parts[PART_WING].debris->field_c1c = true;
			strcpy(parts[PART_WING].debris->name, "pc wing debri");
			parts[PART_WING].debris->init();
			parts[PART_WING].debris->activate.reset();
			parts[PART_WING].debris->start_active = false;
			parts[PART_WING].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_WING].smoke->rate_min = rate_min;
			parts[PART_WING].smoke->rate_max = rate_max;
			parts[PART_WING].smoke->spawn_min = spawn_min;
			parts[PART_WING].smoke->spawn_max = spawn_max;
			parts[PART_WING].smoke->life_span_max = 1.2f;
			parts[PART_WING].smoke->life_span_min = 0.8f;
			parts[PART_WING].smoke->scale_min = scale_min;
			parts[PART_WING].smoke->scale_max = scale_max;
			parts[PART_WING].smoke->radius = radius;
			parts[PART_WING].smoke->max_particles = max_particles;
			parts[PART_WING].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_WING].smoke->set_value("alpha_delta_graph", "-30,-100");
			parts[PART_WING].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_WING].smoke->velocity_min = 100.0f;
			parts[PART_WING].smoke->velocity_max = 250.0f;
			parts[PART_WING].smoke->velocity_cone = 60.0f;
			parts[PART_WING].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_WING].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_WING].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_WING].smoke->collide = false;
			strcpy(parts[PART_WING].smoke->name, "pc wing smoke");
			parts[PART_WING].smoke->init();
			parts[PART_WING].smoke->rate_max = 0.0f;
			parts[PART_WING].smoke->rate_min = 0.0f;
			parts[PART_GUN].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_GUN].debris->field_bed = false;
			parts[PART_GUN].debris->sub_655b0("metal");
			parts[PART_GUN].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_GUN].debris->sub_65780("amount_min", 5.0f);
			parts[PART_GUN].debris->sub_65780("amount_max", 10.0f);
			parts[PART_GUN].debris->sub_65780("scale_min", 0.8f);
			parts[PART_GUN].debris->sub_65780("scale_max", 1.2f);
			parts[PART_GUN].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_GUN].debris->auto_reset = true;
			parts[PART_GUN].debris->number_of_uses = 0;
			parts[PART_GUN].debris->field_c1c = true;
			strcpy(parts[PART_GUN].debris->name, "pc vulcan debri");
			parts[PART_GUN].debris->init();
			parts[PART_GUN].debris->activate.reset();
			parts[PART_GUN].debris->start_active = false;
			parts[PART_GUN].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_GUN].smoke->rate_min = rate_min;
			parts[PART_GUN].smoke->rate_max = rate_max;
			parts[PART_GUN].smoke->spawn_min = spawn_min;
			parts[PART_GUN].smoke->spawn_max = spawn_max;
			parts[PART_GUN].smoke->life_span_max = 1.2f;
			parts[PART_GUN].smoke->life_span_min = 0.8f;
			parts[PART_GUN].smoke->scale_min = scale_min;
			parts[PART_GUN].smoke->scale_max = scale_max;
			parts[PART_GUN].smoke->radius = radius;
			parts[PART_GUN].smoke->max_particles = max_particles;
			parts[PART_GUN].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_GUN].smoke->set_value("alpha_delta_graph", "0,-100");
			parts[PART_GUN].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_GUN].smoke->velocity_min = 100.0f;
			parts[PART_GUN].smoke->velocity_max = 250.0f;
			parts[PART_GUN].smoke->velocity_cone = 60.0f;
			parts[PART_GUN].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_GUN].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_GUN].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_GUN].smoke->collide = false;
			strcpy(parts[PART_GUN].smoke->name, "pc vulcan smoke");
			parts[PART_GUN].smoke->init();
			parts[PART_GUN].smoke->rate_max = 0.0f;
			parts[PART_GUN].smoke->rate_min = 0.0f;
			if (!started) {
				field_1458 = true;
				started = true;
				vulnerable = false;
			} else {
				field_1458 = false;
				vulnerable = true;
				parts[PART_WING].debris->field_bed = true;
			}
			set_villain(4);
		}
		break;
	case CHOPPER_LEAVE:
		{
			vulcan_state = CHOPPER_LEAVE;
			type_user |= 0x20000000;
			wing->type_user |= 0x20000000;
			vulcan->mass.physics = 1;
			engine->mass.physics = 1;
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
			track = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
			vec3_t delta = track->route_point[0];
			track->route_point[0] = get_world_pos();
			delta -= track->route_point[0];
			track->route_dir[0] -= delta;
			track->route_length[0] = track->vf_94(0, 1);
			track->route_orient[0] = mass.c_rotation;
			track->orient[0].set_ypr(track->route_orient[0]);
			track_point = 0;
			track_time = 0.0f;
			track_step = 1;
			field_1458 = true;
			vulnerable = false;
			parts[PART_ENGINE].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_ENGINE].debris->field_bed = false;
			parts[PART_ENGINE].debris->sub_655b0("metal");
			parts[PART_ENGINE].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_ENGINE].debris->sub_65780("amount_min", 5.0f);
			parts[PART_ENGINE].debris->sub_65780("amount_max", 10.0f);
			parts[PART_ENGINE].debris->sub_65780("scale_min", 0.8f);
			parts[PART_ENGINE].debris->sub_65780("scale_max", 1.2f);
			parts[PART_ENGINE].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_ENGINE].debris->auto_reset = true;
			parts[PART_ENGINE].debris->number_of_uses = 0;
			parts[PART_ENGINE].debris->field_c1c = true;
			strcpy(parts[PART_ENGINE].debris->name, "pc engine debri");
			parts[PART_ENGINE].debris->init();
			parts[PART_ENGINE].debris->activate.reset();
			parts[PART_ENGINE].debris->start_active = false;
			parts[PART_ENGINE].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_ENGINE].smoke->rate_min = rate_min;
			parts[PART_ENGINE].smoke->rate_max = rate_max;
			parts[PART_ENGINE].smoke->spawn_min = spawn_min;
			parts[PART_ENGINE].smoke->spawn_max = spawn_max;
			parts[PART_ENGINE].smoke->life_span_max = 1.2f;
			parts[PART_ENGINE].smoke->life_span_min = 0.8f;
			parts[PART_ENGINE].smoke->scale_min = scale_min;
			parts[PART_ENGINE].smoke->scale_max = scale_max;
			parts[PART_ENGINE].smoke->radius = radius;
			parts[PART_ENGINE].smoke->max_particles = max_particles;
			parts[PART_ENGINE].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_ENGINE].smoke->set_value("alpha_delta_graph", "0,-100");
			parts[PART_ENGINE].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_ENGINE].smoke->velocity_min = 100.0f;
			parts[PART_ENGINE].smoke->velocity_max = 250.0f;
			parts[PART_ENGINE].smoke->velocity_cone = 60.0f;
			parts[PART_ENGINE].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_ENGINE].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_ENGINE].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_ENGINE].smoke->collide = false;
			strcpy(parts[PART_ENGINE].smoke->name, "pc engine smoke");
			parts[PART_ENGINE].smoke->init();
			parts[PART_ENGINE].smoke->rate_max = 0.0f;
			parts[PART_ENGINE].smoke->rate_min = 0.0f;
			parts[PART_ENGINE_AUX1].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_ENGINE_AUX1].debris->field_bed = false;
			parts[PART_ENGINE_AUX1].debris->sub_655b0("metal");
			parts[PART_ENGINE_AUX1].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_ENGINE_AUX1].debris->sub_65780("amount_min", 5.0f);
			parts[PART_ENGINE_AUX1].debris->sub_65780("amount_max", 10.0f);
			parts[PART_ENGINE_AUX1].debris->sub_65780("scale_min", 0.8f);
			parts[PART_ENGINE_AUX1].debris->sub_65780("scale_max", 1.2f);
			parts[PART_ENGINE_AUX1].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_ENGINE_AUX1].debris->auto_reset = true;
			parts[PART_ENGINE_AUX1].debris->number_of_uses = 0;
			parts[PART_ENGINE_AUX1].debris->field_c1c = true;
			strcpy(parts[PART_ENGINE_AUX1].debris->name, "pc rearstab debri");
			parts[PART_ENGINE_AUX1].debris->init();
			parts[PART_ENGINE_AUX1].debris->activate.reset();
			parts[PART_ENGINE_AUX1].debris->start_active = false;
			parts[PART_ENGINE_AUX1].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_ENGINE_AUX1].smoke->rate_min = rate_min;
			parts[PART_ENGINE_AUX1].smoke->rate_max = rate_max;
			parts[PART_ENGINE_AUX1].smoke->spawn_min = spawn_min;
			parts[PART_ENGINE_AUX1].smoke->spawn_max = spawn_max;
			parts[PART_ENGINE_AUX1].smoke->life_span_max = 1.2f;
			parts[PART_ENGINE_AUX1].smoke->life_span_min = 0.8f;
			parts[PART_ENGINE_AUX1].smoke->scale_min = scale_min;
			parts[PART_ENGINE_AUX1].smoke->scale_max = scale_max;
			parts[PART_ENGINE_AUX1].smoke->radius = radius;
			parts[PART_ENGINE_AUX1].smoke->max_particles = max_particles;
			parts[PART_ENGINE_AUX1].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_ENGINE_AUX1].smoke->set_value("alpha_delta_graph", "-30,-100");
			parts[PART_ENGINE_AUX1].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_ENGINE_AUX1].smoke->velocity_min = 100.0f;
			parts[PART_ENGINE_AUX1].smoke->velocity_max = 250.0f;
			parts[PART_ENGINE_AUX1].smoke->velocity_cone = 60.0f;
			parts[PART_ENGINE_AUX1].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX1].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_ENGINE_AUX1].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX1].smoke->collide = false;
			strcpy(parts[PART_ENGINE_AUX1].smoke->name, "pc rear stab smoke");
			parts[PART_ENGINE_AUX1].smoke->init();
			parts[PART_ENGINE_AUX1].smoke->rate_max = 0.0f;
			parts[PART_ENGINE_AUX1].smoke->rate_min = 0.0f;
			parts[PART_ENGINE_AUX3].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_ENGINE_AUX3].debris->field_bed = false;
			parts[PART_ENGINE_AUX3].debris->sub_655b0("metal");
			parts[PART_ENGINE_AUX3].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_ENGINE_AUX3].debris->sub_65780("amount_min", 5.0f);
			parts[PART_ENGINE_AUX3].debris->sub_65780("amount_max", 10.0f);
			parts[PART_ENGINE_AUX3].debris->sub_65780("scale_min", 0.8f);
			parts[PART_ENGINE_AUX3].debris->sub_65780("scale_max", 1.2f);
			parts[PART_ENGINE_AUX3].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_ENGINE_AUX3].debris->auto_reset = true;
			parts[PART_ENGINE_AUX3].debris->number_of_uses = 0;
			parts[PART_ENGINE_AUX3].debris->field_c1c = true;
			strcpy(parts[PART_ENGINE_AUX3].debris->name, "pc fuselage debri");
			parts[PART_ENGINE_AUX3].debris->init();
			parts[PART_ENGINE_AUX3].debris->activate.reset();
			parts[PART_ENGINE_AUX3].debris->start_active = false;
			parts[PART_ENGINE_AUX3].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_ENGINE_AUX3].smoke->rate_min = rate_min;
			parts[PART_ENGINE_AUX3].smoke->rate_max = rate_max;
			parts[PART_ENGINE_AUX3].smoke->spawn_min = spawn_min;
			parts[PART_ENGINE_AUX3].smoke->spawn_max = spawn_max;
			parts[PART_ENGINE_AUX3].smoke->life_span_max = 1.2f;
			parts[PART_ENGINE_AUX3].smoke->life_span_min = 0.8f;
			parts[PART_ENGINE_AUX3].smoke->scale_min = scale_min;
			parts[PART_ENGINE_AUX3].smoke->scale_max = scale_max;
			parts[PART_ENGINE_AUX3].smoke->radius = radius;
			parts[PART_ENGINE_AUX3].smoke->max_particles = max_particles;
			parts[PART_ENGINE_AUX3].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_ENGINE_AUX3].smoke->set_value("alpha_delta_graph", "-30,-100");
			parts[PART_ENGINE_AUX3].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_ENGINE_AUX3].smoke->velocity_min = 100.0f;
			parts[PART_ENGINE_AUX3].smoke->velocity_max = 250.0f;
			parts[PART_ENGINE_AUX3].smoke->velocity_cone = 60.0f;
			parts[PART_ENGINE_AUX3].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX3].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_ENGINE_AUX3].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX3].smoke->collide = false;
			strcpy(parts[PART_ENGINE_AUX3].smoke->name, "pc fuselage smoke");
			parts[PART_ENGINE_AUX3].smoke->init();
			parts[PART_ENGINE_AUX3].smoke->rate_max = 0.0f;
			parts[PART_ENGINE_AUX3].smoke->rate_min = 0.0f;
			parts[PART_PIGDROP].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_PIGDROP].debris->field_bed = false;
			parts[PART_PIGDROP].debris->sub_655b0("metal");
			parts[PART_PIGDROP].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_PIGDROP].debris->sub_65780("amount_min", 5.0f);
			parts[PART_PIGDROP].debris->sub_65780("amount_max", 10.0f);
			parts[PART_PIGDROP].debris->sub_65780("scale_min", 0.8f);
			parts[PART_PIGDROP].debris->sub_65780("scale_max", 1.2f);
			parts[PART_PIGDROP].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_PIGDROP].debris->auto_reset = true;
			parts[PART_PIGDROP].debris->number_of_uses = 0;
			parts[PART_PIGDROP].debris->field_c1c = true;
			strcpy(parts[PART_PIGDROP].debris->name, "pc fuselage debri");
			parts[PART_PIGDROP].debris->init();
			parts[PART_PIGDROP].debris->activate.reset();
			parts[PART_PIGDROP].debris->start_active = false;
			parts[PART_PIGDROP].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_PIGDROP].smoke->rate_min = rate_min;
			parts[PART_PIGDROP].smoke->rate_max = rate_max;
			parts[PART_PIGDROP].smoke->spawn_min = spawn_min;
			parts[PART_PIGDROP].smoke->spawn_max = spawn_max;
			parts[PART_PIGDROP].smoke->life_span_max = 1.2f;
			parts[PART_PIGDROP].smoke->life_span_min = 0.8f;
			parts[PART_PIGDROP].smoke->scale_min = scale_min;
			parts[PART_PIGDROP].smoke->scale_max = scale_max;
			parts[PART_PIGDROP].smoke->radius = radius;
			parts[PART_PIGDROP].smoke->max_particles = max_particles;
			parts[PART_PIGDROP].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_PIGDROP].smoke->set_value("alpha_delta_graph", "-30,-100");
			parts[PART_PIGDROP].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_PIGDROP].smoke->velocity_min = 100.0f;
			parts[PART_PIGDROP].smoke->velocity_max = 250.0f;
			parts[PART_PIGDROP].smoke->velocity_cone = 60.0f;
			parts[PART_PIGDROP].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_PIGDROP].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_PIGDROP].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_PIGDROP].smoke->collide = false;
			strcpy(parts[PART_PIGDROP].smoke->name, "pc fuselage f smoke");
			parts[PART_PIGDROP].smoke->init();
			parts[PART_PIGDROP].smoke->rate_max = 0.0f;
			parts[PART_PIGDROP].smoke->rate_min = 0.0f;
			parts[PART_ENGINE_AUX2].debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			parts[PART_ENGINE_AUX2].debris->field_bed = false;
			parts[PART_ENGINE_AUX2].debris->sub_655b0("glass");
			parts[PART_ENGINE_AUX2].debris->sub_65780("force_multiplier", 3.0f);
			parts[PART_ENGINE_AUX2].debris->sub_65780("amount_min", 5.0f);
			parts[PART_ENGINE_AUX2].debris->sub_65780("amount_max", 10.0f);
			parts[PART_ENGINE_AUX2].debris->sub_65780("scale_min", 0.8f);
			parts[PART_ENGINE_AUX2].debris->sub_65780("scale_max", 1.2f);
			parts[PART_ENGINE_AUX2].debris->sub_65780("flare_deg", 360.0f);
			parts[PART_ENGINE_AUX2].debris->auto_reset = true;
			parts[PART_ENGINE_AUX2].debris->number_of_uses = 0;
			parts[PART_ENGINE_AUX2].debris->field_c1c = true;
			strcpy(parts[PART_ENGINE_AUX2].debris->name, "pc windshield debri");
			parts[PART_ENGINE_AUX2].debris->init();
			parts[PART_ENGINE_AUX2].debris->activate.reset();
			parts[PART_ENGINE_AUX2].debris->start_active = false;
			parts[PART_ENGINE_AUX2].smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
			parts[PART_ENGINE_AUX2].smoke->rate_min = rate_min;
			parts[PART_ENGINE_AUX2].smoke->rate_max = rate_max;
			parts[PART_ENGINE_AUX2].smoke->spawn_min = spawn_min;
			parts[PART_ENGINE_AUX2].smoke->spawn_max = spawn_max;
			parts[PART_ENGINE_AUX2].smoke->life_span_max = 1.2f;
			parts[PART_ENGINE_AUX2].smoke->life_span_min = 0.8f;
			parts[PART_ENGINE_AUX2].smoke->scale_min = scale_min;
			parts[PART_ENGINE_AUX2].smoke->scale_max = scale_max;
			parts[PART_ENGINE_AUX2].smoke->radius = radius;
			parts[PART_ENGINE_AUX2].smoke->max_particles = max_particles;
			parts[PART_ENGINE_AUX2].smoke->acceleration_min.set(0.0f, 125.0f, 0.0f);
			parts[PART_ENGINE_AUX2].smoke->set_value("alpha_delta_graph", "-30,-100");
			parts[PART_ENGINE_AUX2].smoke->set_value("scale_delta_graph", "0,400");
			parts[PART_ENGINE_AUX2].smoke->velocity_min = 100.0f;
			parts[PART_ENGINE_AUX2].smoke->velocity_max = 250.0f;
			parts[PART_ENGINE_AUX2].smoke->velocity_cone = 60.0f;
			parts[PART_ENGINE_AUX2].smoke->velocity_dir.set(-90.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX2].smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
			parts[PART_ENGINE_AUX2].smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			parts[PART_ENGINE_AUX2].smoke->collide = false;
			strcpy(parts[PART_ENGINE_AUX2].smoke->name, "pc windshield smoke");
			parts[PART_ENGINE_AUX2].smoke->init();
			parts[PART_ENGINE_AUX2].smoke->rate_max = 0.0f;
			parts[PART_ENGINE_AUX2].smoke->rate_min = 0.0f;
		}
		break;
	}
}

void boss_porkchopper_e::pre_draw()
{
	update_transforms();
	entity_t::pre_draw();
	if (connect_duke.changed && connect_duke.value) {
		connect_duke.changed = 0;
		player->field_bd8 = this;
		player->sub_775d0(13);
		player->update_transforms();
	}
	if (spotlight_flare && spotlight) {
		if (spotlight_flare->active.value) {
			get_bone_world_pos(&spotlight_flare->mass.r_position, def->get_value("bone_spot_light", -1));
			spotlight_flare->mass.c_rotation = mass.c_rotation;
			spotlight_flare->set_transforms_dirty();
			if (game_module->sub_e8030() == 2) {
				vec3_t dir;
				ypr_2_cartes(&dir, spotlight_flare->mass.c_rotation);
				spotlight->mass.r_position = spotlight_flare->mass.r_position;
				spotlight->mass.r_position += dir * 800.0f;
				spotlight->mass.target = dir * 10000.0f;
				spotlight->mass.target += spotlight_flare->mass.r_position;
				spotlight->set_transforms_dirty();
				spotlight->activate.send(sid, uid, 1);
			} else {
				spotlight->activate.send(sid, uid, 0);
			}
		} else {
			spotlight->activate.send(sid, uid, 0);
		}
	}
	if (parts[PART_WING].debris && parts[PART_WING].debris->field_bed) {
		get_bone_world_pos(&parts[PART_WING].debris->mass.r_position, bone_wing_spawn);
		parts[PART_WING].smoke->mass.r_position = parts[PART_WING].debris->mass.r_position;
		parts[PART_WING].smoke->set_transforms_dirty();
		parts[PART_WING].debris->set_transforms_dirty();
	}
	if (parts[PART_ENGINE].debris && parts[PART_ENGINE].debris->field_bed) {
		get_bone_world_pos(&parts[PART_ENGINE].debris->mass.r_position, bone_engine_spawn);
		parts[PART_ENGINE].smoke->mass.r_position = parts[PART_ENGINE].debris->mass.r_position;
		parts[PART_ENGINE].smoke->set_transforms_dirty();
		parts[PART_ENGINE].debris->set_transforms_dirty();
	}
	if (parts[PART_ENGINE_AUX1].debris && parts[PART_ENGINE_AUX1].debris->field_bed) {
		get_bone_world_pos(&parts[PART_ENGINE_AUX1].debris->mass.r_position, bone_rear_stab_spawn);
		parts[PART_ENGINE_AUX1].smoke->mass.r_position = parts[PART_ENGINE_AUX1].debris->mass.r_position;
		parts[PART_ENGINE_AUX1].smoke->set_transforms_dirty();
		parts[PART_ENGINE_AUX1].debris->set_transforms_dirty();
	}
	if (parts[PART_ENGINE_AUX3].debris && parts[PART_ENGINE_AUX3].debris->field_bed) {
		get_bone_world_pos(&parts[PART_ENGINE_AUX3].debris->mass.r_position, bone_fuselage_rear_spawn);
		parts[PART_ENGINE_AUX3].smoke->mass.r_position = parts[PART_ENGINE_AUX3].debris->mass.r_position;
		parts[PART_ENGINE_AUX3].smoke->set_transforms_dirty();
		parts[PART_ENGINE_AUX3].debris->set_transforms_dirty();
	}
	if (parts[PART_PIGDROP].debris && parts[PART_PIGDROP].debris->field_bed) {
		get_bone_world_pos(&parts[PART_PIGDROP].debris->mass.r_position, bone_fuselage_front_spawn);
		parts[PART_PIGDROP].smoke->mass.r_position = parts[PART_PIGDROP].debris->mass.r_position;
		parts[PART_PIGDROP].smoke->set_transforms_dirty();
		parts[PART_PIGDROP].debris->set_transforms_dirty();
	}
	if (parts[PART_ENGINE_AUX2].debris && parts[PART_ENGINE_AUX2].debris->field_bed) {
		get_bone_world_pos(&parts[PART_ENGINE_AUX2].debris->mass.r_position, bone_windshield_spawn);
		parts[PART_ENGINE_AUX2].smoke->mass.r_position = parts[PART_ENGINE_AUX2].debris->mass.r_position;
		parts[PART_ENGINE_AUX2].smoke->set_transforms_dirty();
		parts[PART_ENGINE_AUX2].debris->set_transforms_dirty();
	}
}

void boss_porkchopper_e::draw(const vec3_t &camera)
{
	int i;
	if ((villain_state == 3 || villain_state == 1 || villain_state == 2) && villain) {
		axial_t axial = mass.axial;
		vec3_t offset;
		get_bone_local_pos(&offset, "door_spawn");
		offset += vec3_t(0.0f, 4.0f, -6.0f);
		axial.translate(offset);
		axial.rotate(vec3_t(0.0f, 270.0f, 0.0f));
		rend_push_mult(&axial.matrix, &axial.inverse);
		skmod_draw(villain);
		rend_pop();
	}
	float sphere = mass.bsphere.radius;
	if (vulcan_state != CHOPPER_WAIT)
		mass.bsphere.radius *= 10.0f;
	actor_model_e::draw(camera);
	mass.bsphere.radius = sphere;
	if (!model_enabled) {
		model_enabled = true;
		skmod_set_model_enabled(model_inst, true);
		for (i = 0; i < attachment_count; i++)
			skmod_set_model_enabled(attachments[i], model_enabled);
	}
	if (vulcan_shot) {
		get_bone_world_pos(&muzzle, bone_bullet_spawn);
		muzzle_dir.set(-vulcan_angle, 0.0f, 0.0f);
		ypr_2_cartes(&muzzle_dir, muzzle_dir);
		mass.axial.matrix.mult_vector(&muzzle_dir);
		muzzle += muzzle_dir * 58.0f;
		if (!flare_model)
			return;
		vec3_t position, dir;
		position = muzzle;
		dir = muzzle_dir;
		vec3_t rotation;
		float jitter;
		cartes_2_ypr(&rotation, dir);
		position += dir * 50.0f;
		jitter = ((rand() & 63) - 30.0f) * 0.1f;
		position[0] += jitter;
		jitter = ((rand() & 63) - 30.0f) * 0.1f;
		position[1] += jitter;
		jitter = ((rand() & 63) - 30.0f) * 0.1f;
		position[2] += jitter;
		float pitch = rotation[0];
		rotation[0] = rotation[2];
		rotation[2] = pitch;
		rotation[1] -= 90.0f;
		matrix_t matrix;
		matrix.unify();
		matrix.translate(position);
		matrix.rotate(rotation);
		matrix.scale(vec3_t(0.112f, 0.112f, 0.112f));
		matrix_t roll;
		roll.unify();
		roll.rotate(vec3_t((float)((rand() & 3) * 90), 0.0f, 0.0f));
		matrix = roll * matrix;
		matrix_t inverse = matrix;
		transpose_matrix(&inverse);
		rend_push_mult(&matrix, &inverse);
		skmod_draw(flare_model);
		rend_pop();
	}
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type(PM_FRUSTUM);
		for (i = 0; i < seat_count - 1; i++) {
			vec3_t from, to;
			get_bone_world_pos(&from, seat_bones[i]);
			get_bone_world_pos(&to, seat_bones[i + 1]);
			rend_line_plain(0xff0000ff, from, to);
		}
		rend_line_plain(0xff0000ff, spotlight_flare->get_world_pos(), spotlight->get_world_pos());
	}
}

vec3_t boss_porkchopper_e::vf_100()
{
	return track_dir;
}

void boss_porkchopper_e::vf_131(matrix_t *m)
{
	vec3_t rotation;
	if (track_dir.length_squared() > 0.0001f) {
		cartes_2_ypr(&rotation, track_dir);
	} else {
		rotation[1] = mass.c_rotation[1];
		rotation[0] = rotation[2] = 0.0f;
	}
	rotate_matrix(m, rotation);
	m->data[3] = mass.axial.matrix.data[3];
	m->data[7] = mass.axial.matrix.data[7];
	m->data[11] = mass.axial.matrix.data[11];
	m->data[12] = mass.axial.matrix.data[12];
	m->data[13] = mass.axial.matrix.data[13];
	m->data[14] = mass.axial.matrix.data[14];
	m->data[15] = mass.axial.matrix.data[15];
}

void boss_porkchopper_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t axial;
	vec3_t shake(0.0f, 0.0f, 0.0f);
	vec3_t turn(0.0f, 0.0f, 0.0f);
	vec3_t roll(0.0f, 0.0f, 0.0f);
	vec3_t eye, look;
	matrix_t bone;
	skmod_get_bone_transform(model_inst, seat_bones[1], &bone);
	bone.mult_point(&look, vec3_t(0.0f, 0.0f, 0.0f));
	eye.set(1200.0f, 0.0f, 0.0f);
	eye.rotate(mass.c_rotation);
	eye += mass.r_position;
	look.rotate(mass.c_rotation);
	look += mass.r_position;
	look = look - eye;
	cartes_2_ypr(&look, look);
	game_module->sub_e8fc0(server, &shake, &turn, &roll);
	axial.unify();
	axial.translate(eye + shake);
	axial.rotate(look + turn);
	axial.rotate(roll);
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void boss_porkchopper_e::trace_jetwash()
{
	if (!jetwash_on) {
		jetwash->active = false;
		return;
	}
	tmatcher_t matcher;
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0, true);
	vec3_t end = get_world_pos() - vec3_t(0.0f, 1000.0f, 0.0f);
	if (phys_ray_collide(server, get_world_pos(), end, &jetwash->mass.r_position, &matcher, &matcher)) {
		jetwash->active = true;
		jetwash->set_transforms_dirty();
	} else {
		jetwash->active = false;
	}
}

void boss_porkchopper_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &started, sizeof(started));
}

void boss_porkchopper_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &started, sizeof(started));
}

void boss_porkchopper_e::touch(colldesc_t *desc)
{
	actor_mover_e::touch(desc);
}

void boss_porkchopper_e::set_villain(int state)
{
	bool closed;
	villain_state = state;
	switch (state) {
	case 3:
		villain_anim = skmod_add_animation(villain, villain_idle_data);
		if (villain_anim)
			skmod_set_anim_parm(villain, villain_anim, 3, loop_forever);
		set_door(true);
		closed = false;
		break;
	case 1:
		villain_taunting = true;
		villain_taunted = false;
		villain_anim = skmod_add_animation(villain, villain_taunt_data);
		if (villain_anim)
			skmod_set_anim_parm(villain, villain_anim, 3, 1.0);
		set_door(true);
		closed = false;
		break;
	case 2:
		villain_shooting = true;
		villain_shot = false;
		villain_laser_time = (float)server->loc_time + 0.2f;
		villain_hit_time = (float)server->loc_time + 0.5f;
		villain_anim = skmod_add_animation(villain, villain_idle_data);
		if (villain_anim)
			skmod_set_anim_parm(villain, villain_anim, 3, loop_forever);
		set_door(true);
		closed = false;
		skmod_set_part_visible_by_name(villain, "villianx_laser", true);
		{
			actor_player_e *duke = player;
			if ((rand() & 3) && duke->field_111c->ammo[0] < (int)duke->field_111c->max_ammo[0])
				drop_ammo(vec3_t(0.0f, 0.0f, 0.0f), 5.0f, true);
			else
				snd_play(rand() & 1 ? voice_swipe1 : voice_swipe2);
		}
		break;
	case 4:
		if (villain_anim && villain)
			skmod_remove_anim(villain, villain_anim);
		villain_anim = 0;
		set_door(false);
		closed = true;
		break;
	default:
		if (villain_anim && villain)
			skmod_remove_anim(villain, villain_anim);
		villain_anim = 0;
		set_door(false);
		closed = false;
		skmod_set_part_visible_by_name(villain, "villianx_laser", false);
		break;
	}
	skmod_set_part_visible_by_name(model_inst, def->get_value("part_name", def->get_int("morphix1_p", -1)), closed);
	skmod_set_part_visible_by_name(model_inst, def->get_value("part_name", def->get_int("morphix2_p", -1)), closed);
	skmod_set_part_visible_by_name(model_inst, def->get_value("part_name", def->get_int("morphix3_p", -1)), closed);
}

void boss_porkchopper_e::set_door(bool open)
{
	if (open) {
		if (!door_open) {
			door_open = true;
			start_anim(CHOPPER_ANIM_DOOR_OPEN);
			skmod_release_anim(model_inst, anims[CHOPPER_ANIM_DOOR_OPEN].anim);
			snd_position(door_open_sound, get_world_pos());
			snd_play(door_open_sound);
			door_opened = (float)server->loc_time + door_open_time;
		}
	} else if (door_open) {
		door_open = false;
		start_anim(CHOPPER_ANIM_DOOR_CLOSE);
		skmod_release_anim(model_inst, anims[CHOPPER_ANIM_DOOR_CLOSE].anim);
		snd_position(door_close_sound, get_world_pos());
		snd_play(door_close_sound);
		door_opened = 0.0f;
	}
}

void boss_porkchopper_e::drop_ammo(vec3_t position, float duration, bool from_door)
{
	if (!from_door && drops.get_count() >= 3)
		return;
	class_132820 *ammo = (class_132820 *)srv_spawn_script(server, "scripts/pwrup/lbullet.sc", 0);
	if (ammo) {
		if (!from_door) {
			ammo->mass.r_position = position;
			if (ammo->type_user & 0x10)
				ammo->field_b38 = mass.r_position;
			if (ammo->type_user & 4) {
				ammo->apply_acceleration(vec3_t(0.0f, 750.0f, 0.0f));
				ammo->gravity_disabled = false;
				ammo->mass.steady = false;
			}
		} else {
			get_bone_world_pos(&ammo->mass.r_position, "door_spawn");
			vec3_t offset(100.0f, 0.0f, -30.0f);
			mass.axial.matrix.mult_vector(&offset);
			ammo->mass.r_position += offset;
			if (ammo->type_user & 0x10)
				ammo->field_b38 = mass.r_position;
			if (ammo->type_user & 4) {
				vec3_t velocity(0.0f, -50.0f, 0.0f);
				velocity.rotate(mass.c_rotation);
				ammo->apply_acceleration(velocity + track_dir);
				ammo->gravity_disabled = false;
				ammo->mass.steady = false;
			}
			ammo->vf_98(vec3_t(ammo->mass.dimensions[0] * 2.0f, ammo->mass.dimensions[1], ammo->mass.dimensions[2] * 2.0f));
			snd_play(voice_swipe_drop_ammo);
		}
		sprintf(ammo->name, "pcr_drp-%s", ammo->get_classname());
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

const char *boss_porkchopper_e::vf_103(float *)
{
	return "scripts/particles/damage_sparks.sc";
}
