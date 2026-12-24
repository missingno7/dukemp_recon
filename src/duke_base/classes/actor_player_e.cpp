// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_forcefield_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pbomb_e.h"
#include "game/gen/actor_weap_x3000_e.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/game_track_auto_e.h"
#include "game/gen/arrow_e.h"
#include "game/gen/monkey_bar_e.h"
#include "game/game_material.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/class_138490.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/player_start_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/ui_text_e.h"
#include "game/ai_server.h"
#include "game/monst_types.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "p3/if_material.h"

const char *classname_actor_player = "actor_player";


// Shaders of the body: plain, berserk, shielded, both.
static const char *player_skins[] = {
	"models/e01/player/duke.shd", "models/e01/player/duke_beserk_fx.shd", "models/e01/player/duke_shielded.shd", "models/e01/player/duke_shielded_beserk_fx.shd"
};

// Console variables that tune the player; value is the last one read.
struct player_cvar_t {
	cvar_t *cvar;
	float value;
	const char *name;
};
static player_cvar_t player_cvars[] = {
	{ 0, -1.0f, "g_p_speed" },
	{ 0, -1.0f, "g_p_jump" },
	{ 0, -1.0f, "g_p_boost" },
	{ 0, -1.0f, "g_p_boost_up" },
	{ 0, -1.0f, "g_p_boost_down" },
	{ 0, -1.0f, "g_p_boost_sweet" },
	{ 0, -1.0f, "g_p_stair" },
	{ 0, -1.0f, "g_p_grab" },
	{ 0, -1.0f, "g_p_aa" },
	{ 0, -1.0f, "g_p_da" },
	{ 0, -1.0f, "g_p_ag" },
	{ 0, -1.0f, "g_p_dg" },
	{ 0, -1.0f, "g_p_fall" },
	{ 0, -1.0f, "g_p_hang1" },
	{ 0, -1.0f, "g_p_hang2" },
	{ 0, -1.0f, "g_p_jet_i" },
	{ 0, -1.0f, "g_p_jet_v" },
	{ 0, -1.0f, "g_p_jet_h" },
	{ 0, -1.0f, "g_p_jet_max" },
	{ 0, -1.0f, "g_p_cam_vtol" },
	{ 0, -1.0f, "g_p_cam_htol" },
	{ 0, -1.0f, "g_p_god" },
	{ 0, -1.0f, "g_p_hover" },
	{ 0, -1.0f, "g_rpg" },
	{ 0, -1.0f, "g_fps" },
	{ 0, -1.0f, "g_zoom_type" },
	{ 0, -1.0f, "g_autoswitch" },
};

// Sounds of the player: directory and files of every event.
static const char *player_sounds[16][12] = {
	{ "sounds/e01/player", "vs_jump1.ogg", "vs_jump2.ogg", "vs_jump3.ogg", "vs_jump4.ogg", "vs_jump5.ogg", 0 },
	{ "sounds/e01/player", "vs_jumpd1.ogg", "vs_jumpd2.ogg", "vs_jumpd3.ogg", "vs_jumpd4.ogg", "vs_jumpd5.ogg", 0 },
	{ "sounds/e01/player", "vs_hardland.ogg", 0 },
	{ "sounds/e01/player", "vs_pain1.ogg", "vs_pain2.ogg", "vs_pain3.ogg", "vs_pain4.ogg", "vs_pain5.ogg", 0 },
	{ "sounds/e01/player", "vs_pain_burn1.ogg", "vs_pain_burn2.ogg", 0 },
	{ "sounds/e01/player", "vs_death1.ogg", "vs_death2.ogg", "vs_death3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_fall1.ogg", "vs_death_fall2.ogg", "vs_death_fall3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_gib1.ogg", "vs_death_gib2.ogg", "vs_death_gib3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_drown1.ogg", "vs_death_drown2.ogg", "vs_death_drown3.ogg", 0 },
	{ "sounds/e01/player", "vs_pullup1.ogg", "vs_pullup2.ogg", "vs_pullup3.ogg", "vs_pullup4.ogg", "vs_pullup5.ogg", 0 },
	{ "sounds/e01/player", "vs_kick1.ogg", "vs_kick2.ogg", "vs_kick3.ogg", 0 },
	{ "sounds/e01/voice", "du_whew1.ogg", "du_whew2.ogg", 0 },
	{ "sounds/e01/player", "w_grab.ogg", 0 },
	{ "sounds/e01/player", "w_monkey_grab.ogg", 0 },
	{ "sounds/e01/weap", "kick.ogg", 0 },
	{ "sounds/e01/other", "bodyfall.ogg", 0 },
};

// Names of the animation states, of the additional ones and of the pain states in the .def files.
static const char *player_state_names[] = {
	"PS_none", "PS_idle", "PS_step", "PS_running", "PS_crouching", "PS_jump_leap", "PS_jump_float", "PS_jump_fall", "PS_jump_double",
	"PS_climb_idle", "PS_climb_up", "PS_climb_down", "PS_monkey_idle", "PS_monkey_move", "PS_monkey_crouching", "PS_hang_idle",
	"PS_hang_climb", "PS_jetpack_idle", "PS_teleport", "PS_kick_slide", "PS_death1", "PS_death2", "PS_death_pit", 0
};
static const char *player_additive_names[] = {
	"PAS_none", "PAS_idle", "PAS_look_up", "PAS_kick", "PAS_kick_jump", "PAS_kick_crush", "PAS_button_left", "PAS_button_right",
	"PAS_button_lvr_left", "PAS_button_lvr_right", "PAS_stumble", "PAS_gator_beat", "PAS_idle_alt1", "PAS_idle_alt2", "PAS_idle_alt3",
	"PAS_pushed", "PAS_pushed_air", "PAS_address_left", "PAS_address_right"
};
static const char *player_pain_names[] = {
	"PPS_none", "PPS_default"
};

// Animations of the player from scripts/player.def. Class and object names ours.
class player_anim_set_t : public anim_set_t {	// size 0x20, vtable 0x136560
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 23) {
			if (stricmp(name, player_state_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
class player_additive_set_t : public anim_set_t {	// size 0x20, vtable 0x13656c
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 19) {
			if (stricmp(name, player_additive_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
class player_pain_set_t : public anim_set_t {	// size 0x20, vtable 0x136578
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 2) {
			if (stricmp(name, player_pain_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
// Named like the blocks of player.def; these names give the order 0x181ea8, 0x181ee8, 0x181ec8 of the original (STRONG).
static player_anim_set_t player_anims;
static player_additive_set_t player_anims_add;
static player_pain_set_t player_anims_pain;

static const float fade_time = 0.2f;	// seconds that the picture takes to fade in and out
static const float push_force = 15.0f;
static const float decay_time = 0.75f;	// seconds for one point of the health above the maximum
static const float camera_near = 5.0f;	// distances of the camera for the duration of its movement
static const float camera_far = 100.0f;

// States in which 0x7f030 says no.
static int calm_states[] = { 0, 1, 2, 4, 13, 16, 17, -1 };

actor_player_e::actor_player_e()
{
	field_df0 = 0;
	field_df4 = 0;
	field_1114 = 0;
	mass.walkable_epsi = 0.7f;
	type_user |= 0x100;
	field_111c = &game_module->state->stats;
	field_111c->field_14a = true;
	memset(states, 0, sizeof(states));
	states[0] = new player_state_0_t;
	states[1] = new player_state_1_t;
	states[2] = new player_state_2_t;
	states[3] = new player_state_3_t;
	states[4] = new player_state_4_t;
	states[5] = new player_state_5_t;
	states[6] = new player_state_6_t;
	states[7] = new player_state_7_t;
	states[8] = new player_state_8_t;
	states[9] = new player_state_9_t;
	states[10] = new player_state_10_t;
	states[11] = new player_state_11_t;
	states[12] = new player_state_12_t;
	states[13] = new player_state_13_t;
	states[14] = new player_state_14_t;
	states[15] = new player_state_15_t;
	states[16] = new player_state_16_t;
	states[17] = new player_state_17_t;
	field_b7c = 0;
	sub_775d0(3);
	field_c0c = 0;
	field_c10 = 0;
	field_c14 = 0;
	field_c18 = 0;
	field_c1c = 0;
	field_c20 = 0;
	field_c24 = 0;
	field_c28 = 0;
	field_c2c = 0;
	field_d8c = false;
	field_d8d = false;
	field_ebf = false;
	field_ed8 = false;
	field_e00 = 0;
	field_e04 = 0;
	memset(field_edc, 0, sizeof(field_edc));
	field_e08 = 0.0f;
	field_e10 = 0.0f;
	field_e14 = 0.0f;
	field_e18 = 0.0f;
	field_ec8 = 0.0f;
	field_e20 = 0.0f;
	field_e24 = 0.0f;
	field_e28 = 0.0f;
	field_e30 = false;
	field_e0c = 0.0f;
	field_ebc = false;
	field_ea8 = 0.0f;
	field_c08 = 0;
	field_e58 = 0;
	field_e5c = 0.0f;
	field_eac = new vptrlist_t;
	field_eac->init_mm(16, &game_module->mm);
	field_eb0 = new vptrlist_t;
	field_eb0->init_mm(4, &game_module->mm);
	field_eb4 = new vptrlist_t;
	field_eb4->init_mm(4, &game_module->mm);
	field_eb8 = new vptrlist_t;
	field_eb8->init_mm(16, &game_module->mm);
	memset(field_c60, 0, sizeof(field_c60));
	memset(field_c30, 0, sizeof(field_c30));
	memset(field_d24, 0, sizeof(field_d24));
	memset(field_d54, 0, sizeof(field_d54));
	memset(field_cf4, 0, sizeof(field_cf4));
	memset(field_c94, 0, sizeof(field_c94));
	memset(field_cc4, 0, sizeof(field_cc4));
	memset(field_d90, 0, sizeof(field_d90));
	field_d84 = 0.0f;
	field_c90 = 0.0f;
	field_d88 = 0.0f;
	field_d8e = false;
	field_ebe = false;
	mass.stair_height = -1;
	field_bc8 = 0;
	field_bdc = 0;
	field_bd4 = 0;
	field_bd8 = 0;
	field_dfc = 0;
	field_df8 = 0;
	field_c04 = 0;
	field_e2c = 0;
	memset(field_dc0, 0, sizeof(field_dc0));
	field_de4 = 0;
	field_de8 = 0;
	field_dec = 0.0f;
	field_1104 = 1.0f;
	field_10fc = 0.0f;
	field_1100 = 0.0f;
	field_1108 = 0.0f;
	field_1118 = new input_history_t;
	if (field_1118)
		field_1118->sub_8a510(false, true);
	field_e90.set(0.0f, 0.0f, 0.0f);
	set_transforms_dirty();
	field_b60 = 1.0f;
	field_ec4 = 0.0f;
	field_e4c.set(0.0f, 0.0f, 0.0f);
	sub_77800(true);
	field_10fa = false;
	field_ebd = false;
	field_ed0 = false;
	if (game_module->state->field_2a774 < 0) {
		field_ecc = 4;
		game_module->state->field_2a774 = 0;
	} else
		field_ecc = -1;
	field_ee8 = 0;
	field_eec = 0;
	field_ee4 = 0;
	field_10f4 = 0.0f;
	field_10f8 = false;
	field_10f9 = false;
	field_ec0 = false;
	field_110c = -1;
	field_1110 = 0.0f;
	field_e31 = false;
	have_pre_draw = true;
	memset(field_ef0, 0, sizeof(field_ef0));
	s_role = (ent_role_t)3;
	c_role = (ent_role_t)2;
}

actor_player_e::~actor_player_e()
{
	delete field_1118;
	for (int i = 0; i < 18; i++)
		delete states[i];
	field_eac->remove_all();
	while (field_eb0->get_first()) {
		mem_sys_free(vptrlist_t::get_ptr(field_eb0->get_first()));
		field_eb0->remove_pos(field_eb0->get_first());
	}
	delete field_eac;
	delete field_eb0;
	field_eb8->remove_all();
	delete field_eb8;
}

void actor_player_e::init()
{
	entity_t *start = 0;
	vec3_t position = mass.r_position;
	vec3_t rotation = mass.c_rotation;
	int tries = 0;
	int i;
	sub_77420();
	sub_77560();
	sub_77800(true);
	vf_109(get_time() + 0.25, 6);
	while (!start && tries < 2) {
		game_state_t *state;
		if (tries == 0 && (state = game_module->state, !strcmp(server->name, state->checkpoint_map)))
			spawn_search("s=%d?t=%d?n=%s", sid, 1, state->checkpoint_name);
		else
			spawn_search("s=%d?t=%d?Y=%d", sid, 0x200000, 2);
		start = spawn_search_get();
		if (start) {
			if (start->type & 0x200400)
				((player_start_e *)start)->utilized.send(sid, start->uid, 1);
			position = ((player_start_e *)start)->mass.r_position;
			rotation = ((player_start_e *)start)->mass.c_rotation;
		}
		spawn_search_stop();
		tries++;
	}
	if (!game_module->game->paused) {
		mass.r_position = position;
		mass.c_rotation = rotation;
	}
	set_transforms_dirty();
	class_137378::init();
	if (game_module->state->checkpoint_track != -1) {
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 1, game_module->state->checkpoint_track);
		class_138490 *track = (class_138490 *)spawn_search_get();
		if (track && track != field_b20) {
			field_b20 = track;
			field_b5c = field_b58 = -3;
		}
		spawn_search_stop();
	}
	vf_145(server->name, start ? start->name : "");
	field_e2c = skmod_get_bone_index(model_inst, "Bip01 R Finger0");
	field_1118->sub_8a510(false, true);
	sub_7db90();
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if ((child->type & 0x40) && !stricmp(child->name, "flashlight"))
			field_dfc = (entity_t *)child;
	}
	sub_77a70();
	for (i = 0; i < 4; i++)
		field_ef0[1][i] = snd_new("sounds/e01/powerups/pu_health.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[2][i] = snd_new("sounds/e01/powerups/pu_ammo.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[3][i] = snd_new("sounds/e01/powerups/pu_weapon.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[4][i] = snd_new("sounds/e01/powerups/pu_berserk.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[7][i] = snd_new("sounds/e01/powerups/pu_key.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[6][i] = snd_new("sounds/e01/powerups/pu_nuke.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[8][i] = snd_new("sounds/e01/powerups/pu_shieldbelt.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[9][i] = snd_new("sounds/e01/powerups/pu_jetpack.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		field_ef0[10][i] = snd_new("sounds/e01/powerups/power_up.ogg", 0, (entity_proc_t *)-1);
	player_anims.add_ref();
	player_anims.load("scripts/player.def", "player_anims", 23);
	player_anims_add.add_ref();
	player_anims_add.load("scripts/player.def", "player_anims_add", 19);
	player_anims_pain.add_ref();
	player_anims_pain.load("scripts/player.def", "player_anims_pain", 2);
	field_ee8 = snd_new("sounds/e01/player/change_weap.ogg", 0, (entity_proc_t *)-1);
	field_eec = snd_new("sounds/e01/other/double_damage.ogg", 4, server);
	field_df8 = (actor_jetpack_e *)game_module->sub_e9120(server, classname_actor_jetpack, "player_jetpack");
	if (field_df8) {
		possess(field_df8);
		field_df8->init();
	}
	vf_147();
	vf_144(field_111c->weapon);
	sub_7a840();
	field_c0c = 1;
	sub_7bea0();
	sub_775d0(3);
	sub_77550();
	field_ed4 = 1.0f;
	int count = model_inst ? skmod_get_part_count(model_inst) : 0;
	for (i = 0; i < count; i++) {
		if (!stricmp(skmod_get_part_name(model_inst, i), "hide"))
			skmod_set_part_visible(model_inst, i, false);
	}
}

void actor_player_e::destroy()
{
	int i, j;
	for (i = 0; model_inst && i < 12; i++) {
		if (field_c60[i])
			skmod_remove_anim(model_inst, field_c60[i]);
		if (field_c30[i])
			skmod_remove_anim(model_inst, field_c30[i]);
		if (field_d24[i])
			skmod_remove_anim(model_inst, field_d24[i]);
		if (field_cf4[i])
			skmod_remove_anim(model_inst, field_cf4[i]);
		if (field_c94[i])
			skmod_remove_anim(model_inst, field_c94[i]);
		if (field_d90[i])
			skmod_remove_anim(model_inst, field_d90[i]);
	}
	for (i = 0; i < 32; i++) {
		for (j = 0; j < 4; j++) {
			if (field_ef0[i][j])
				snd_delete(field_ef0[i][j]);
		}
	}
	if (field_de8)
		skmod_rmv_pose_animation(model_inst, field_de8);
	if (field_de4)
		skmod_close_pose(field_de4);
	field_de4 = 0;
	field_de8 = 0;
	if (field_df8)
		field_df8->detach();
	for (i = 0; i < 2; i++) {
		if (field_edc[i])
			snd_delete(field_edc[i]);
		field_edc[i] = 0;
	}
	if (field_ee8)
		snd_delete(field_ee8);
	field_ee8 = 0;
	if (field_eec)
		snd_delete(field_eec);
	field_eec = 0;
	if (field_ee4)
		snd_delete(field_ee4);
	field_ee4 = 0;
	sub_776d0(0);
	while (field_eb0->get_first()) {
		hint_arrow_t *hint = (hint_arrow_t *)field_eb0->get_first()->ptr;
		if (hint->arrow) {
			hint->arrow->refs--;
			srv_kill(hint->arrow->server, hint->arrow);
		}
		delete hint;
		field_eb0->remove_first();
	}
	while (field_eb4 && field_eb4->get_first()) {
		delete (damage_effect_t *)field_eb4->get_first()->ptr;
		field_eb4->remove_pos(field_eb4->get_first());
	}
	delete field_eb4;
	field_eb4 = 0;
	class_137378::destroy();
	player_anims.release();
	player_anims_add.release();
	player_anims_pain.release();
}

void actor_player_e::sub_77420()
{
	tmatcher_t *coll = &mass.coll_matcher;
	coll->reset_rules(true);
	tmatcher_t *stop = &mass.stop_matcher;
	stop->reset_rules(true);
	coll->deny_ptr(this);
	stop->deny_ptr(this);
	coll->deny_superset(2, 0x2000, false);
	coll->deny_superset(2, 0x200000, false);
	coll->deny_superset(2, 0x80, false);
	coll->deny_superset(0x100, 0x10000, false);
	stop->deny_superset(2, 0x1000, false);
	stop->deny_superset(2, 0x20000, false);
	stop->deny_superset(2, 0x40, false);
	stop->deny_superset(2, 0x400, false);
	stop->deny_superset(2, 0x2000, false);
	stop->deny_superset(2, 0x200000, false);
	stop->deny_superset(2, 0x8000, false);
	stop->deny_superset(2, 0x1000000, false);
	stop->deny_superset(2, 0x80, false);
	stop->deny_superset(0x200000, 0x40, false);
	stop->deny_superset(0x200000, 0x400, false);
	stop->deny_superset(0x100, 0x4000, false);
	stop->deny_superset(0x100, 0x10000, false);
}

void actor_player_e::sub_77550()
{
	game_module->sub_e8ef0(true);
}

void actor_player_e::sub_77560()
{
	def_pool_t *pool = game_module->sub_e6d10(0);
	if (pool) {
		def_obj_t *def = pool->find("player_info", -1);
		if (def)
			vf_98(def->get_point("dimensions", -1));
	}
}

float actor_player_e::sub_775b0(int index)
{
	return player_cvars[index].value;
}

void actor_player_e::sub_775d0(int new_state)
{
	int previous = field_b7c;
	states[previous]->leave(this, new_state);
	field_b7c = new_state;
	states[new_state]->enter(this, previous);
}

void actor_player_e::sub_77610(int value)
{
	field_c0c = value;
}

void actor_player_e::sub_77620(int state)
{
	if (state == 3) {
		if (field_c1c != state)
			field_e30 = false;
	} else if (state == 10 && field_c1c != state) {
		sub_77e60(2, 0);
		sub_7adf0(vec3_t(-90.0f, 0.0f, 0.0f));
	}
	field_c18 = state;
}

void actor_player_e::sub_776b0(int value)
{
	if (value && field_b7c == 10)
		return;
	field_c24 = value;
}

void actor_player_e::sub_776d0(entity_t *entity)
{
	if (field_1114)
		phys_constraint_delete(server, field_1114);
	field_1114 = 0;
	if (entity)
		field_1114 = phys_constraint_create(server, 1, entity, this);
}

void actor_player_e::vf_95()
{
	class_137378::vf_95();
	gravity_disabled = false;
	sub_77800(true);
	sub_775d0(0);
	sub_778c0(false);
	mass.bsphere.radius = 5000.0f;
	if (field_df0)
		field_df0->mass.bsphere.radius = 5000.0f;
}

void actor_player_e::vf_96()
{
	class_137378::vf_96();
	if (field_b7c == 13) {
		field_b1c = false;
	} else if (wm_get_object(0) && wm_get_object(0)->server == server) {
		if (field_b7c == 0)
			sub_775d0(3);
		vf_140();
	}
	sub_778c0(true);
	sub_77560();
	if (field_df0)
		field_df0->vf_98(field_df0->mass.dimensions);
}

void actor_player_e::sub_77800(bool stop_push)
{
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	field_e40.set(0.0f, 0.0f, 0.0f);
	field_e34.set(0.0f, 0.0f, 0.0f);
	field_e60.set(0.0f, 0.0f, 0.0f);
	if (stop_push) {
		if (field_e4c.length_squared() > 0.001f)
			field_e5c = server ? (float)server->loc_time : 0.0f;
		field_e4c.set(0.0f, 0.0f, 0.0f);
	}
	force_clear();
}

void actor_player_e::sub_778c0(bool on)
{
	int i;
	if (!on) {
		i = 0;
		while (i < 12 && field_cf4[i])
			skmod_remove_anim(model_inst, field_cf4[i++]);
		memset(field_cf4, 0, sizeof(field_cf4));
		i = 0;
		while (i < 12 && field_c94[i])
			skmod_remove_anim(model_inst, field_c94[i++]);
		memset(field_c94, 0, sizeof(field_c94));
		i = 0;
		while (i < 12 && field_d24[i])
			skmod_set_anim_parm(model_inst, field_d24[i++], 4, 0.0f);
		i = 0;
		while (field_c60[i] && i < 12)
			skmod_set_anim_parm(model_inst, field_c60[i++], 4, 0.0f);
		i = 0;
		while (i < 12 && field_d90[i])
			skmod_set_anim_parm(model_inst, field_d90[i++], 4, 0.0f);
	} else {
		i = 0;
		while (i < 12 && field_d24[i])
			skmod_set_anim_parm(model_inst, field_d24[i++], 4, 1.0f);
		i = 0;
		while (field_c60[i] && i < 12)
			skmod_set_anim_parm(model_inst, field_c60[i++], 4, 1.0f);
	}
}

void actor_player_e::sub_77a70()
{
	char name[256];
	actor_gibs_e *gibs = (actor_gibs_e *)game_module->sub_e9120(server, classname_actor_gibs, 0);
	gibs->sub_6b5c0("duke");
	gibs->init();
	srv_kill(server, gibs);
	for (int i = 0; i < 16; i++) {
		const char **file = player_sounds[i];
		const char *dir = *file++;
		while (*file) {
			sprintf(name, "%s/%s", dir, *file++);
			snd_delete(snd_new(name, 0, (entity_proc_t *)-1));
		}
	}
}

void actor_player_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t axial;
	float near_clip, far_clip, fov;
	map_settings_e *settings = game_module->sub_e7020(server);
	update_transforms();
	rend_projection_get(&near_clip, &far_clip, &fov);
	if (atof(cvar_get("g_cam_near")->value) != near_clip || atof(cvar_get("g_cam_far")->value) != far_clip || atof(cvar_get("g_cam_fov")->value) != fov)
		rend_projection_change(atof(cvar_get("g_cam_near")->value), atof(cvar_get("g_cam_far")->value), atof(cvar_get("g_cam_fov")->value));
	if (settings && settings->far_clip != -1) {
		rend_projection_get(&near_clip, &far_clip, &fov);
		rend_projection_change(near_clip, settings->far_clip, fov);
	}
	if (field_b7c == 16) {
		axial.unify();
		float height = atof(cvar_get("g_rpg")->value);
		axial.translate(get_world_pos() + vec3_t(0.0f, height, 0.0f));
		axial.rotate(vec3_t(-90.0f, 0.0f, 0.0f));
	} else {
		axial.unify();
		axial.translate(get_world_pos() + vec3_t(0.0f, 40.0f, 0.0f));
		axial.rotate(mass.c_rotation);
	}
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void actor_player_e::vf_97(entity_proc_t *new_server)
{
	class_137378::vf_97(new_server);
	field_b20 = 0;
	field_e10 = 0.0f;
	field_e14 = 0.0f;
	field_e18 = 0.0f;
	field_b78 = 0.0f;
	field_c90 = 0.0f;
	field_d84 = 0.0f;
	field_ec8 = 0.0f;
	field_e20 = 0.0f;
	field_e28 = 0.0f;
	sub_775d0(3);
	sub_77610(1);
	sub_7bea0();
	sub_77a70();
	vf_140();
}

bool actor_player_e::sub_77e30(int index)
{
	if (index < 0 || index > 1 || !field_edc[index])
		return false;
	return snd_playing(field_edc[index]) ? true : false;
}

void actor_player_e::sub_77e60(int event, int channel)
{
	char name[256];
	int count = 1;
	const char *file = 0;
	if (channel < 0 || channel > 1)
		return;
	if (channel == 0 && field_ee4 && snd_playing(field_ee4))
		return;
	if (field_edc[channel])
		snd_delete(field_edc[channel]);
	field_edc[channel] = 0;
	const char **list = player_sounds[event];
	const char *dir = *list;
	for (list++; *list; list++) {
		if (rand() % 100 <= 100 / count++)
			file = *list;
	}
	if (file) {
		int flags;
		if (channel == 0)
			flags = 0;
		else
			flags = 1;
		sprintf(name, "%s/%s", dir, file);
		field_edc[channel] = snd_new(name, flags, server);
		if (field_edc[channel]) {
			if (channel)
				snd_position(field_edc[channel], get_world_pos());
			snd_play(field_edc[channel]);
		}
	}
}

void actor_player_e::sub_77fb0(const char *path, float delay, bool a3, bool a4)
{
	def_pool_t *pool = game_module->sub_e6d10(0);
	const char *file = 0;
	if (delay > 0.0f && !field_10f9) {
		field_10f0 = path;
		field_10f4 = delay;
		field_10f8 = a3;
		field_10f9 = a4;
		return;
	}
	if (!a4 && field_ee4 && snd_playing(field_ee4))
		return;
	if (field_111c->health <= 0)
		return;
	if (!a4 && field_10f9)
		return;
	if (field_edc[0])
		snd_delete(field_edc[0]);
	field_edc[0] = 0;
	if (a3) {
		file = path;
	} else {
		if (!pool)
			return;
		def_obj_t *def = pool->find("player_voices", -1);
		if (!def)
			return;
		int count = 1;
		const char *value = def->get_value(path, 0);
		if (!value)
			return;
		while (value && *value) {
			if (rand() % 100 < 100 / count)
				file = value;
			value = def->get_value(path, count++);
		}
	}
	if (!file)
		return;
	if (field_ee4)
		snd_delete(field_ee4);
	field_ee4 = snd_new(file, 8, (entity_proc_t *)-1);
	if (field_ee4)
		snd_play(field_ee4);
	field_10f9 = false;
}

void actor_player_e::sub_78170(entity_t *target)
{
	hint_arrow_t *hint = 0;
	float yaw = 0.0f;
	bool on_ground = false;
	int end = 0;
	bool show = true;
	if (target && atoi(cvar_get("g_hint_arrows")->get_value())) {
		game_track_auto_e *track = (game_track_auto_e *)target;
		vec3_t pos;
		vec3_t ground;
		float to_start, to_end;
		if ((target->type & 0x20) && (target->type_user & 1) && track->vf_112() == 2) {
			show = track->hint_arrow;
			track->vf_122(this, &to_start, &to_end, 0);
			if (to_start < to_end) {
				end = 1;
				pos = track->route_point[0];
			} else {
				end = 2;
				pos = track->route_point[track->route_point_count - 1];
			}
			pos[1] = mass.r_position[1];
		} else {
			if ((target->type & 0x20) && (target->type_user & 0x20))
				show = ((area_switch_e *)target)->hint_arrow;
			pos = ((object_e *)target)->get_world_pos();
		}
		if (show) {
			vptrlist_t::node_t *n = field_eb0->get_first();
			while (n && !hint) {
				hint_arrow_t *h = (hint_arrow_t *)n->ptr;
				if (h->target == target && h->field_10 == end)
					hint = h;
				n = n->next;
			}
			if (!hint) {
				if (field_b20)
					field_b20->vf_123(&pos);
				colldesc_t *desc = phys_ray_test(server, pos, pos - vec3_t(0.0f, 3000.0f, 0.0f), &mass.stop_matcher, &mass.stop_matcher);
				if (desc)
					pos = desc->local_pos + vec3_t(0.0f, mass.dimensions[1], 0.0f);
				if (end == 1 || end == 2) {
					class_137378 walker;
					vec3_t dir;
					float distance = track->arrow_dist_start;
					on_ground = true;
					walker.mass.r_position = pos;
					walker.set_transforms_dirty();
					track->vf_116(&walker);
					track->vf_114(&walker, &dir);
					if (to_start > to_end) {
						dir[1] += 180.0f;
						distance = track->arrow_dist_end;
					}
					yaw = dir[1] + 180.0f;
					ypr_2_cartes(&dir, dir);
					dir *= V_MIN(distance, V_MAX(to_start, to_end));
					track->vf_113(&walker, &dir);
					ground = dir + pos;
				}
				pos[1] += 86.0f;
				hint = (hint_arrow_t *)mem_sys_alloc(sizeof(hint_arrow_t));
				hint->arrow = create_arrow(server, pos, 0.0f, on_ground, ground, yaw);
				hint->alpha = 0.0f;
				hint->target = target;
				hint->server = server;
				hint->field_10 = end;
				if (hint->arrow)
					hint->arrow->refs++;
				field_eb0->append(hint);
			}
			hint->visible = true;
		}
	}
}

void actor_player_e::sub_785f0()
{
	vptrlist_t::node_t *n = field_eb0->get_first();
	while (n) {
		vptrlist_t::node_t *node = n;
		hint_arrow_t *hint = (hint_arrow_t *)n->ptr;
		if (hint->visible)
			hint->alpha += (float)server->loc_tdelta * 6.0f;
		else
			hint->alpha -= (float)server->loc_tdelta;
		hint->alpha = V_MIN(1.0f, V_MAX(0.0f, hint->alpha));
		hint->visible = false;
		n = n->next;
		if (hint->alpha <= 0.0f && hint->arrow) {
			hint->arrow->refs--;
			srv_kill(hint->server, hint->arrow);
			mem_sys_free(hint);
			field_eb0->remove_pos(node);
		} else {
			unsigned char c = hint->alpha * 255.0f;
			hint->arrow->sprite.color = (c << 24) | (c << 16) | (c << 8) | c;
		}
	}
}

void actor_player_e::vf_99(camera_shot_t *shot)
{
	camera_shot_t old = *shot;
	float part = __max(0.0f, __min(1.0f, 1.0f - field_e28));
	field_1118->sub_8ab90(this, (float)server->loc_tdelta, &field_b2c, shot);
	class_137378::vf_99(shot);
	float speed = __min(100.0f, field_b2c.length());
	shot->field_1c = player_cvars[19].value * speed;
	shot->field_18 = player_cvars[20].value * speed * part;
	shot->field_1c *= part;
	if ((field_b20 || field_b28) && field_b28 != field_b20) {
		shot->duration = 0.0f;
		float distance = old.position.dist(shot->position);
		if (distance > camera_near || !field_b1c) {
			if (field_b28 && field_b20 && !field_b20->camera_trans)
				shot->field_20 = true;
			else
				shot->field_21 = true;
			if (!(distance >= camera_far) && field_b1c)
				shot->duration = (distance - camera_near) / (camera_far - camera_near) * 1.5f;
			else
				shot->duration = 1.5f;
		}
	}
	if (field_b20)
		field_b28 = field_b20;
	states[field_b7c]->camera(this, shot);
}

void actor_player_e::vf_135(vec3_t *dir)
{
	update_transforms();
	states[field_b7c]->get_fire_dir(this, dir);
}

void actor_player_e::vf_136(vec3_t *origin)
{
	update_transforms();
	states[field_b7c]->get_fire_origin(this, origin);
}

vec3_t actor_player_e::vf_100()
{
	vec3_t v = mass.position_velocity + field_e40 + field_e4c;
	if (owner && (owner->type & 2))
		v += ((class_137000 *)owner)->vf_100();
	return v;
}

void actor_player_e::apply_acceleration(const vec3_t &acceleration)
{
	class_137378::apply_acceleration(acceleration);
	if (on_ground && (acceleration[0] != 0.0f || acceleration[2] != 0.0f))
		friction = 0.0f;
}

void actor_player_e::sub_78aa0(bool a1, colldesc_t *desc)
{
	vec3_t from, to, hit;
	float height = mass.dimensions[1];
	from = get_world_pos() + vec3_t(0.0f, height, 0.0f);
	to = get_world_pos();
	to[1] -= mass.dimensions[1] * 2.0f;
	material_t *data;
	if (field_b7c == 6) {
		data = material_get_data(material_name2idx("ladder"));
		if (!data)
			return;
	} else {
		if (!desc) {
			if (!phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher))
				return;
			vdatalist_t *history = phys_collide_history(server);
			if (!history || !history->get_first())
				return;
			desc = (colldesc_t *)vdatalist_t::get_data(history->get_first());
			if (!desc)
				return;
		}
		hit = desc->local_pos;
		if (!desc->entity || !(desc->entity->type & 0x100))
			return;
		data = material_get_data(desc->material_idx);
		if (!data)
			return;
	}
	game_material_t *material = (game_material_t *)data;
	if (!material)
		return;
	if (a1) {
		if ((float)server->loc_time - field_e18 > (double)0.3f) {
			material->play_footland(get_world_pos());
			mass.axial.inverse.mult_point(&hit);
			sub_8e900(hit + vec3_t(-mass.dimensions[0], 0.0f, 0.0f), vec3_t(-1.0f, 0.0f, 0.0f), desc);
			sub_8e900(hit + vec3_t(mass.dimensions[0], 0.0f, 0.0f), vec3_t(1.0f, 0.0f, 0.0f), desc);
			sub_8e900(hit + vec3_t(0.0f, 0.0f, -mass.dimensions[2]), vec3_t(0.0f, 0.0f, -1.0f), desc);
			sub_8e900(hit + vec3_t(0.0f, 0.0f, mass.dimensions[2]), vec3_t(0.0f, 0.0f, 1.0f), desc);
			field_e18 = server->loc_time;
		}
	} else {
		material->play_footstep(get_world_pos());
	}
}

void actor_player_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (field_111c->power[1] > 0.0f && (source->type & 2) && (source->type_user & 0x20000))
		((class_137000 *)source)->vf_102(2, 99999.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
	if (type == 2) {
		if (field_c1c == 4)
			return;
		if (field_b7c == 15 && source && (source->type & 2) && (source->type_user & 0x20))
			return;
	}
	if (field_a14 || field_ec0)
		return;
	if (type != 5 && (wm_get_input(0) != this || field_b7c == 0))
		return;
	if ((server->flags & 8) && !server->state) {
		net_send_u8(4, true);
		net_send(&type, sizeof(type), true);
		net_send(&damage, sizeof(damage), true);
		net_send(&direction, sizeof(direction), true);
	}
}

void actor_player_e::vf_143(int type, float damage, const vec3_t &direction, entity_t *source, entity_t *owner)
{
	vec3_t dir = direction;
	int level = 0;
	game_state_t *state = game_module->state;
	if (state->field_1c0 > 0.0f)
		damage = hurt_scale * damage;
	float force = damage * 0.01f;
	memset(field_dc0, 0, sizeof(field_dc0));
	if (field_111c->health <= 0 || sub_775b0(21) > 0.0f)
		level = 1;
	if (!draw_enabled || field_111c->power[1] > 0.0f)
		level = 2;
	for (vptrlist_t::node_t *n = field_eb4->get_first(); n && level < 2; n = n->next) {
		if (((damage_effect_t *)n->ptr)->sub_cc770() == type)
			level = 2;
	}
	if (type != 5) {
		if (dir.length_squared() < 0.001f)
			dir.set(0.0f, 0.0f, 1.0f);
		dir.normalize();
		dir.negate();
		cartes_2_ypr(&dir, dir);
		if (damage > 0.0f)
			sub_7adf0(dir);
	}
	if (rend_camera_matrix()) {
		vec3_t push;
		rend_camera_matrix()->mult_vector(&push, direction);
		push.negate();
		push.mul(force * 10000.0f);
		game_module->sub_e89a0(push[0], push[1], 0.05f);
	}
	if (type == 5) {
		sub_79e70(type, 0, -1.0f);
		return;
	}
	if (level == 0) {
		sub_792f0(1, 0, (int)-damage, true, false);
		sub_77e60(3, 0);
		if (field_b7c != 2) {
			float rest = field_111c->health - damage;
			if (rest <= 0.0f) {
				sub_79e70(type, &direction, rest);
				sub_7acb0(direction, 400);
			} else if (type == 0 || type == 1 || type == 2 || type == 9) {
				sub_776b0(1);
				field_e08 = __min(1.0, damage * 0.05f + field_e08);
			}
		}
	}
	if (field_111c->health > 0 && level < 2) {
		if (damage_effect_t::sub_cc360(type)) {
			damage_effect_t *effect = new damage_effect_t;
			effect->sub_cc420(this, type, 1.5f);
			field_eb4->append(effect);
		}
	}
}

void actor_player_e::sub_792f0(int type, int sub, int amount, bool show, bool sound)
{
	if ((server->flags & 8) && server->state == 0) {
		net_send_u8(3, true);
		net_send_u8(type, true);
		net_send_u8(sub, true);
		net_send_u16(amount, true);
		net_send_u8(show, true);
		net_send_u8(sound, true);
	}
}

void actor_player_e::sub_793a0(int type, int sub, int amount, bool show, bool sound)
{
	bool played = false;
	switch (type) {
	case 1:
		sub_79530(amount, show);
		break;
	case 2:
		sub_796e0(amount, sub, show);
		break;
	case 3:
		sub_797b0(sub, show);
		break;
	case 4:
		sub_799c0(show);
		break;
	case 5:
		sub_79ad0(amount, show);
		break;
	case 6:
		sub_79b90(amount, show);
		break;
	case 7:
		sub_79d10(sub, show);
		break;
	case 8:
		sub_79dd0(show);
		break;
	case 9:
		sub_79e00(show);
		break;
	case 10:
		sub_79a10(show);
		break;
	}
	if (type >= 0 && type < 32 && sound) {
		for (int i = 0; i < 4 && !played; i++) {
			if (field_ef0[type][i] && !snd_playing(field_ef0[type][i])) {
				snd_play(field_ef0[type][i]);
				played = true;
			}
		}
		if (!played && field_ef0[type][0])
			snd_play(field_ef0[type][0]);
	}
}

void actor_player_e::sub_79530(int amount, bool show)
{
	char text[64];
	if (field_111c->health <= 0)
		return;
	int health = field_111c->health;
	field_111c->health = __max(0, __min(999, health + amount));
	int change = field_111c->health - health;
	if (change != 0 && show) {
		if (amount > 0) {
			sprintf(text, "+%d", change);
			sub_7b9a0(text, 0xff00, -1.0f);
		} else if (amount > -100) {
			sprintf(text, "%d", change);
			sub_7b9a0(text, 0xff, -1.0f);
		}
	}
	if (field_111c->health >= 400 && field_111c->field_74 <= 0.0f) {
		if (show)
			sub_7b9a0("400 @@p_super_ego_high@@", 0xccffcc, -1.0f);
		sub_792f0(4, 0, 1, show, true);
		sub_792f0(2, 0, 1000, show, true);
		sub_792f0(2, 1, 1000, show, true);
		sub_792f0(2, 2, 1000, show, true);
		field_111c->field_74 += 1.0f;
	} else if (field_111c->health >= 250 && field_111c->field_70 <= 0.0f) {
		if (show)
			sub_7b9a0("250 @@p_ego_high@@", 0x88ff88, -1.0f);
		sub_792f0(4, 0, 1, show, true);
		field_111c->field_70 += 1.0f;
	}
}

void actor_player_e::sub_796e0(int amount, int sub, bool show)
{
	char text[64];
	int previous = field_111c->ammo[sub];
	int limit = (int)field_111c->max_ammo[sub];
	field_111c->ammo[sub] = limit < field_111c->ammo[sub] + amount ? limit : field_111c->ammo[sub] + amount;
	if (amount > 0) {
		if (show && field_111c->ammo[sub] > previous) {
			const char *name;
			if (sub == 0)
				name = "@@p_ammo@@";
			else if (sub == 1 && amount <= 1)
				name = "@@p_pipebomb@@";
			else if (sub == 1 && amount >= 2)
				name = "@@p_pipebombs@@";
			else
				name = "@@p_glopp@@";
			sprintf(text, "%d %s", field_111c->ammo[sub] - previous, name);
			sub_7b9a0(text, 0xffff, -1.0f);
		}
		if (sub == 1)
			field_111c->have_weapon[1] = true;
	}
}

void actor_player_e::sub_797b0(int sub, bool show)
{
	bool change = sub_775b0(26) > 0.0f;
	const char *text = 0;
	switch (sub) {
	case 0:
		if (!field_111c->have_weapon[0])
			text = "@@w_golden_eagle@@";
		field_111c->have_weapon[0] = true;
		sub_792f0(2, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 0");
		break;
	case 5:
		if (!field_111c->have_weapon[2])
			text = "@@w_shotgun@@";
		field_111c->have_weapon[2] = true;
		sub_792f0(2, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 2");
		break;
	case 1:
		if (!field_111c->have_weapon[3])
			text = "@@w_arifle@@";
		field_111c->have_weapon[3] = true;
		sub_792f0(2, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 3");
		break;
	case 2:
		if (!field_111c->have_weapon[4])
			text = "@@w_gray@@";
		field_111c->have_weapon[4] = true;
		sub_792f0(2, 2, ammo_pack[2], show, false);
		if (show && change)
			cmd_execute("weap 4");
		break;
	case 4:
		if (!field_111c->have_weapon[5])
			text = "@@w_rlauncher@@";
		field_111c->have_weapon[5] = true;
		sub_792f0(2, 1, 1, show, false);
		if (show && change)
			cmd_execute("weap 5");
		break;
	case 3:
		if (!field_111c->have_weapon[6])
			text = "@@w_pcannon@@";
		field_111c->have_weapon[6] = true;
		sub_792f0(2, 2, ammo_pack[2], show, false);
		if (show && change)
			cmd_execute("weap 6");
		break;
	}
	if (text && show)
		sub_7b9a0(text, 0xffff00, -1.0f);
}

void actor_player_e::sub_799c0(bool show)
{
	field_111c->power[2] = max_power[2];
	if (show)
		sub_7b9a0("@@p_berserk@@", 0xffcc99, -1.0f);
	sub_77fb0("double_damage", 1.5f, false, false);
}

void actor_player_e::sub_79a10(bool show)
{
	if (show) {
		sub_7b9a0("@@p_stats_up@@", 0xffcc99, 10.0f);
		sub_7b9a0("+1 @@p_max_pipebombs@@", 0xffffffff, 10.0f);
		sub_7b9a0("+10 @@p_max_glopp@@", 0xffffffff, 10.0f);
		sub_7b9a0("+5 @@p_max_ammo@@", 0xffffffff, 10.0f);
		sub_7b9a0("+2 @@p_max_ego@@", 0xffffffff, 10.0f);
	}
	field_111c->max_health += 2.0f;
	field_111c->max_ammo[0] += 5.0f;
	field_111c->max_ammo[1] += 1.0f;
	field_111c->max_ammo[2] += 10.0f;
}

void actor_player_e::sub_79ad0(int amount, bool show)
{
	char text[64];
	if (!field_a14 && show && field_111c->bombs == 0.0f && (field_111c->keys[0] || field_111c->keys[1] || field_111c->keys[2]))
		sub_77fb0("find_exit", 0.5f, false, false);
	field_111c->bombs += amount;
	if (show) {
		if (amount <= 1)
			sprintf(text, "@@p_bomb_diffused@@");
		else
			sprintf(text, "%d @@p_bombs_diffused@@", amount);
		sub_7b9a0(text, 0xffcc99, -1.0f);
	}
}

void actor_player_e::sub_79b90(int amount, bool show)
{
	char text[64];
	float left;
	def_pool_t *pool = game_module->sub_e6d10(5);
	game_module->sub_e7020(server);
	int part = 0;
	int episode = game_module->sub_e9240(server, &part, 0);
	field_111c->nukes += amount;
	if (pool) {
		def_obj_t *def = pool->find("episode", episode);
		if (def) {
			int count = def->get_int("nukecount", part);
			if (count > 0 && field_111c->nukes - field_111c->counted_nukes >= count) {
				field_111c->counted_nukes += count;
				sub_792f0(10, 0, 0, true, true);
				goto done;
			}
		}
	}
	if (show) {
		if (amount <= 1)
			sprintf(text, "@@p_nuke@@");
		else
			sprintf(text, "%d @@p_nukes@@", amount);
		sub_7b9a0(text, 0xffcc99, -1.0f);
	}
done:
	game_state_t *state = game_module->state;
	float total = state->get_total(0, 2, &left);
	if (game_module->state->difficulty == 2 && total >= left && game_module->state->field_1c8 <= 0.0f)
		cvar_get("g_dval6")->set("1");
}

void actor_player_e::sub_79d10(int sub, bool show)
{
	if (!field_a14 && show && !field_111c->keys[sub] && field_111c->bombs > 0.0f)
		sub_77fb0("find_exit", 0.5f, false, false);
	field_111c->keys[sub] = 1;
	if (show) {
		switch (sub) {
		case 0:
			sub_7b9a0("@@p_blue_key@@", 0xffcc99, -1.0f);
			break;
		case 1:
			sub_7b9a0("@@p_yellow_key@@", 0xffcc99, -1.0f);
			break;
		case 2:
			sub_7b9a0("@@p_red_key@@", 0xffcc99, -1.0f);
			break;
		}
	}
}

void actor_player_e::sub_79dd0(bool show)
{
	field_111c->power[1] = max_power[1];
	if (show)
		sub_7b9a0("@@p_forcefield@@", 0xffcc99, -1.0f);
}

void actor_player_e::sub_79e00(bool show)
{
	field_111c->power[0] = max_power[0];
	if (show)
		sub_7b9a0("@@p_jetpack@@", 0xffcc99, -1.0f);
}

const char *actor_player_e::vf_103(float *a1)
{
	if (field_111c->power[1] > 0.0f) {
		if (a1)
			*a1 = 1.0f;
		return "scripts/particles/damage_forcefield.sc";
	}
	return "scripts/particles/damage_blood.sc";
}

void actor_player_e::sub_79e70(int type, const vec3_t *dir, float amount)
{
	vec3_t velocity = vf_100();
	vec3_t push(0.0f, 0.0f, 0.0f);
	vec3_t facing;
	if (amount == -1.0f)
		amount = field_111c->health;
	if (type != 5)
		sub_77800(true);
	gravity_disabled = false;
	if (field_e0c <= 0.0f)
		sub_775d0(0);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	ypr_2_cartes(&facing, mass.c_rotation);
	if (dir) {
		push = *dir;
		push.normalize();
	}
	switch (type) {
	case 5:
		if (game_module->sub_e70e0(server))
			game_module->sub_e70e0(server)->sub_8d590(0);
		if (field_e0c <= 0.0f && draw_enabled) {
			if (amount > 0.0f && field_c10 != 22)
				sub_77e60(6, 0);
			sub_77610(22);
			field_e0c = 1.0f;
		}
		break;
	case 6:
		if (field_e0c <= 0.0f && draw_enabled) {
			sub_77e60(8, 0);
			sub_77610(20);
			field_e0c = 1.0f;
		}
		break;
	default:
		if (type != 7 && type != 8 && type != 3 && amount < -20.0f && draw_enabled) {
			sub_77e60(7, 0);
			mass.physics = 0;
			if (field_df0)
				field_df0->draw_enabled = false;
			field_e0c = 3.0f;
			for (entity_base_t *child = child_list; child; child = child->next_in_context) {
				if ((child->type & 2) && (child->type_user & 0x8000))
					((object_e *)child)->mass.physics = 0;
			}
			if (atoi(cvar_get("g_gore")->get_value())) {
				draw_enabled = false;
				actor_gibs_e *gibs = (actor_gibs_e *)game_module->sub_e9120(server, classname_actor_gibs, 0);
				if (gibs) {
					gibs->sub_6b5c0("duke");
					gibs->force_multiplier = 1.0f;
					gibs->amount_min = 15;
					gibs->amount_max = 20;
					gibs->size_min = 0.5f;
					gibs->size_max = 1.5f;
					gibs->flare_degree = 360.0f;
					gibs->spread = true;
					gibs->space.mulm(mass.dimensions, 1.5f);
					gibs->mass.r_position = get_world_pos();
					gibs->mass.position_velocity = velocity;
					gibs->init();
					game_module->sub_e89a0(0.0f, -30000.0f, 0.3f);
				}
			} else {
				sub_77610(20);
			}
		} else if (field_e0c <= 0.0f && draw_enabled) {
			sub_77e60(5, 0);
			vec3_t sum;
			sum.addm(facing, push);
			if (sum.length() < 0.1f)
				sub_77610(21);
			else
				sub_77610(20);
			field_e0c = 1.0f;
		}
		break;
	}
	field_e08 = 0.0f;
}

void actor_player_e::sub_7a2d0(bool die)
{
	if (die)
		field_111c->health = -100;
	sub_79e70(0, 0, -1.0f);
}

void actor_player_e::sub_7a300(bool a1)
{
	if (field_ebc || game_module->game->paused)
		return;
	field_ebc = true;
	if (game_module->game->field_568)
		game_module->game->sub_e35c0();
	if (field_df0) {
		detach_actor(field_df0);
		srv_kill(server, field_df0);
	}
	field_df0 = 0;
	if (a1)
		game_module->game->field_538 = 1;
	else
		game_module->game->field_538 = 2;
}

void actor_player_e::vf_145(const char *map, const char *name)
{
	int part;
	game_state_t *state = game_module->state;
	if (sub_7e050())
		return;
	game_module->sub_e9240(server, &part, 0);
	if (strcmp(state->checkpoint_map, map) || strcmp(state->checkpoint_name, name) || state->checkpoint_track == -1)
		game_module->sub_e8da0("@@i_prgsaved@@", 6.0f);
	v_strncpy(state->checkpoint_map, map, sizeof(state->checkpoint_map));
	v_strncpy(state->checkpoint_name, name, sizeof(state->checkpoint_name));
	if (field_b20)
		state->checkpoint_track = field_b20->uid;
	else
		state->checkpoint_track = -1;
	state->field_22530 = state->stats;
	state->field_22278 = state->stats;
}

void actor_player_e::vf_144(int weapon)
{
	char script[1024] = { 0 };
	char bone_parent[256] = { 0 };
	char bone_child[256] = { 0 };
	char name[256] = { 'w', 'e', 'a', 'p', 'o', 'n', 0 };
	field_110c = -1;
	field_1110 = 0.0f;
	if (field_df0 && (field_a14 || field_111c->health <= 0 || field_b7c == 9))
		return;
	if (weapon < 0 || weapon >= 8 || !field_111c->have_weapon[weapon])
		return;
	if (field_df0 && field_df0->weapon == weapon)
		return;
	if (field_df4 && field_df4->weapon == weapon)
		return;
	((player_state_3_t *)states[3])->field_4 = 0;
	if (server->state == 0) {
		net_send_u8(2, true);
		net_send_u32(weapon, true);
	}
	def_pool_t *pool = game_module->sub_e6d10(0);
	if (!pool)
		return;
	def_obj_t *def = pool->find("weap", weapon);
	if (def) {
		v_strncpy(script, def->get_value("script", -1), sizeof(script));
		v_strncpy(bone_parent, def->get_value("bone_parent", -1), sizeof(bone_parent));
		v_strncpy(bone_child, def->get_value("bone_child", -1), sizeof(bone_child));
		v_strncpy(name, def->get_value("name", -1), sizeof(name));
	}
	actor_weap_base_e *weap = (actor_weap_base_e *)game_module->sub_e90e0(server, script, name);
	if (weap) {
		if (field_df4) {
			field_df4->vf_130();
			detach_actor(field_df4);
			srv_kill(field_df4->server, field_df4);
		}
		field_df4 = weap;
		attach_actor(bone_parent, bone_child, field_df4);
		field_df4->weapon = weapon;
		if (!field_a14 && field_df4->get_classname() != classname_actor_weap_x3000 && !game_module->state->field_2a6f0[weapon])
			sub_77fb0(field_df4->name, 1.0f, false, false);
		game_module->state->field_2a6f0[weapon] = 1;
	}
	if (field_df0)
		field_df0->command &= ~1;
}

const char *actor_player_e::get_classname()
{
	return classname_actor_player;
}

const char *actor_player_e::vf_139()
{
	return "scripts/particles/decal_shadow_plyr.sc";
}

void actor_player_e::sub_7a840()
{
	if ((!field_df0 && field_df4) || (!field_a14 && field_111c->health > 0 && field_df4 && field_b7c != 9)) {
		if (!field_df0 || !(field_df0->status & 1)) {
			if (field_df0) {
				if (field_ee8)
					snd_play(field_ee8);
				field_df0->vf_130();
				detach_actor(field_df0);
				srv_kill(field_df0->server, field_df0);
			}
			field_df0 = field_df4;
			field_df4 = 0;
			if (field_111c)
				field_111c->weapon = field_df0->weapon;
			field_df0->command |= 1;
			field_d8c = true;
		}
	}
	if (!field_df0)
		vf_144(field_111c->weapon);
}

void actor_player_e::touch(colldesc_t *desc)
{
	float ratio = vf_100().length() / sub_775b0(0);
	class_137378::touch(desc);
	if (desc->entity && (desc->entity->type & 0x1000000) && !field_eac->find_ptr_try(desc->entity, 0))
		field_eac->append(desc->entity);
	if (desc->entity && (desc->entity->type & 0x200000) && (desc->entity->type_user & 0x400) && vf_100().length_squared() > 0.001f) {
		double now = server->loc_time;
		if (now - field_b78 > 1.0f - ratio + 0.1f) {
			tmatcher_t match;
			match.reset_rules(false);
			match.accept_superset(0x200000, 0x400, true);
			colldesc_t *hit = phys_ray_test(server, get_world_pos() + vec3_t(0.0f, mass.dimensions[1], 0.0f),
				get_world_pos() - vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f), &match, &match);
			if (hit) {
				mass.axial.inverse.mult_point(&hit->local_pos);
				sub_8e900(hit->local_pos + vec3_t(0.0f, 0.0f, ratio * mass.dimensions[2]), vec3_t(0.0f, 0.0f, -1.0f), desc);
			}
			field_b78 = server->loc_time;
		}
	}
	if (mass.stop_matcher.validate(desc->entity))
		field_e14 = field_e10;
	states[field_b7c]->touch(this, desc);
}

void actor_player_e::block(object_e *blocker, object_e *blocked)
{
	class_137000::block(blocker, blocked);
	if (blocker != blocked && (blocker->type & 0x200000)) {
		mover_adv_e *mover = (mover_adv_e *)blocker;
		if (mover->type_user & 8) {
			if (mover->type_user & 0x10)
				mover = (mover_adv_e *)mover->path;
			if (mover->when_blocked == 0 && draw_enabled)
				sub_7a2d0(true);
		}
	}
}

void actor_player_e::sub_7acb0(vec3_t push, int speed)
{
	if (mass.position_velocity[1] > 0.0f && push[1] > 0.0f)
		push[1] = 0.0f;
	field_e4c = push;
	field_e4c[1] = field_e4c[1] < 0.0f ? 0.0f : field_e4c[1];
	field_e4c.normalize();
	field_e4c.mul((float)speed);
	if (field_e4c[1] > 0.0f)
		field_e58 = 2;
	else
		field_e58 = 1;
}

void actor_player_e::sub_7adf0(vec3_t point)
{
	entity_base_t *child = child_list;
	actor_forcefield_e *shield = 0;
	if (field_111c->power[1] > 0.0f) {
		while (!shield && child) {
			if ((child->type & 2) && (child->type_user & 0x8000))
				shield = (actor_forcefield_e *)child;
			child = child->next_in_context;
		}
		if (shield)
			shield->add_hit(&point);
	}
}

void actor_player_e::c_handler()
{
	double dt = server->loc_tdelta;
	class_137378::c_handler();
	sub_7c9e0();
	sub_7d980();
	sub_7e090();
	sub_7a840();
	sub_7e190();
	if (game_module->state->field_2a774 > 0 && field_b7c != 4)
		field_b1c = true;
	states[field_b7c]->think(this);
	sub_7ca70();
	sub_7c7f0();
	sub_7bea0();
	field_a64 = 1;
	field_10fa = false;
	sub_7d1e0(2);
	sub_7cfb0();
	sub_785f0();
	sub_7db90();
	sub_7b680();
	field_e60 = mass.position_velocity;
	field_111c->time += dt;
	if (field_edc[1])
		snd_position(field_edc[1], get_world_pos());
	friction = __min(1.0, friction + dt * 2.0);
	sub_7b690();
	sub_7ba90();
	if (!field_a14 && field_ecc > 0)
		field_ecc--;
	if (field_10f4 > 0.0f) {
		field_10f4 -= (float)server->loc_tdelta;
		if (field_10f4 <= 0.0f) {
			field_10f4 = 0.0f;
			sub_77fb0(field_10f0.get_text(), 0.0f, field_10f8, field_10f9);
		}
	}
	if (sub_7b310() > 0.8f && sub_7b350() && !sub_77e30(0)) {
		sub_77e60(4, 0);
		sub_776b0(1);
		field_e08 = __min(1.0f, field_e08 + 0.25f);
	}
	if (sub_775b0(23) > 0.0f && field_b7c != 16)
		sub_775d0(16);
	else if (sub_775b0(24) > 0.0f && field_b7c != 17)
		sub_775d0(17);
	else if (sub_775b0(24) == 0.0f && sub_775b0(23) == 0.0f && (field_b7c == 17 || field_b7c == 16))
		sub_775d0(3);
	if (field_111c->power[2] > 0.0f && !snd_playing(field_eec))
		snd_play(field_eec);
	else if (field_111c->power[2] <= 0.0f && snd_playing(field_eec))
		snd_stop(field_eec);
	field_ec4 = __min(0.0f, field_ec4 + (float)server->loc_tdelta * 50.0f);
	if (field_110c != -1) {
		field_1110 -= (float)server->loc_tdelta;
		if (field_1110 <= 0.0f)
			vf_144(field_110c);
	}
	if ((field_e00 & 0x80) && !(field_e04 & 0x80) && field_df0 && field_df0->weapon != 1 && (field_c10 == 4 || !sub_7f090())) {
		if (field_111c->ammo[1] > 0) {
			vf_144(1);
			if (field_df0 && field_df4 && field_df4->get_classname() == classname_actor_weap_pbomb)
				((actor_weap_pbomb_e *)field_df4)->next_weapon = field_df0->weapon;
		} else if (!field_a14) {
			sub_77fb0("no_pipebomb", 0.5f, false, false);
		}
	}
	if (!draw_enabled && field_df0)
		field_df0->draw_enabled = false;
	sub_7e200();
	sub_7e280();
	sub_7b380();
}

void actor_player_e::vf_107(double time, unsigned char type)
{
	sub_7b730();
	double now = server->loc_time;
	vf_109(now + 0.25f, 6);
}

float actor_player_e::sub_7b310()
{
	float level = 0.0f;
	for (vptrlist_t::node_t *n = field_eb4->get_first(); n; n = n->next) {
		damage_effect_t *effect = (damage_effect_t *)n->ptr;
		level = V_MAX(level, effect->time);
	}
	return level;
}

bool actor_player_e::sub_7b350()
{
	bool found = false;
	for (vptrlist_t::node_t *n = field_eb4->get_first(); n; n = n->next) {
		if (((damage_effect_t *)n->ptr)->sub_cc770() != 2)
			found = true;
	}
	return found;
}

void actor_player_e::sub_7b380()
{
	double dt = server->loc_tdelta;
	if (wm_get_object(0) && wm_get_object(0)->server == server && game_module->game->field_534 == 0xff && !field_ed0 && !sub_7e050()) {
		float fade = game_module->sub_e71b0();
		if (fade > 0.0f) {
			fade -= (float)dt * (1.0f / fade_time);
			fade = __min(1.0f, __max(0.0f, fade));
			game_module->sub_e7170(fade, false, false);
			if (fade <= 0.0f) {
				if (game_module->state->field_2a774 > 0) {
					if (!field_a14 && field_ecc == -1)
						sub_77fb0("respawn", 0.0f, false, false);
					game_module->state->field_22530 = game_module->state->stats;
					game_module->state->field_2a774 = 0;
				}
				field_ed0 = true;
			}
		}
	}
	if (sub_7e050() && field_b7c != 2 && server == game_module->game->world) {
		if (field_c10 == 20) {
			if (skmod_get_time() - skmod_get_anim_parm(model_inst, field_d24[0], 0) > 1.7f && !field_d8e) {
				sub_77e60(15, 1);
				field_d8e = true;
			}
		} else if (field_c10 == 21) {
			if (skmod_get_time() - skmod_get_anim_parm(model_inst, field_d24[0], 0) > 0.6f && !field_d8e) {
				sub_77e60(15, 1);
				field_d8e = true;
			}
		}
		if (((field_c10 == 20 || field_c10 == 21) && skmod_anim_finished(model_inst, field_d24[0])) || (field_c10 != 20 && field_c10 != 21)) {
			field_e0c -= dt;
			if (game_module->sub_e71b0() == 1.0f)
				sub_7a300(true);
			else if (field_e0c <= fade_time)
				game_module->sub_e7170(1.0f - field_e0c / fade_time, false, false);
		}
	}
}

void actor_player_e::sub_7b680()
{
	field_eac->remove_all();
}

void actor_player_e::sub_7b690()
{
	vec3_t pos = get_world_pos();
	if (owner && !(owner->type & 0x100) && vec3_cmp(field_e9c, pos) == 1) {
		colldesc_t *hit = phys_bound_test(server, field_e9c, pos, mass.dimensions, &mass.stop_matcher, &mass.coll_matcher);
		if (hit) {
			touch(hit);
			object_e *other = (object_e *)hit->entity;
			hit->entity = this;
			other->touch(hit);
		}
	}
}

void actor_player_e::sub_7b730()
{
	vec3_t line[2];
	line[0] = vec3_t(0.0f, 0.0f, 0.0f);
	line[1] = vec3_t(0.0f, 0.0f, 1.0f);
	mass.axial.matrix.mult_point(&line[0]);
	mass.axial.matrix.mult_vector(&line[1]);
	float range = game_module->sub_e8540(line[0], line[1], 5000.0f);
	class_12b838 *monst;
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x20);
	while ((monst = (class_12b838 *)spawn_search_get()) != 0) {
		if (monst->health > 0.0f && !monst->flags.shrunk && monst->field_b71) {
			vec3_t delta;
			delta = monst->get_world_pos() - get_world_pos();
			if (delta.length_squared() < range * range) {
				mass.axial.inverse.mult_vector(&delta);
				delta.normalize();
				vec3_t forward = vec3_t(0.0f, 0.0f, 1.0f);
				if (vec3_dot(delta, forward) > 0.707f) {
					colldesc_t *hit = phys_ray_test(server, get_world_pos(), monst->get_world_pos(), &mass.stop_matcher, &mass.stop_matcher);
					if (hit && hit->entity == monst && !monst->flags.bit_30) {
						if (!field_eb8->find_ptr_try((char *)monst + monst->uid, 0)) {
							game_module->sub_e6cf0(server)->monster_seen(monst, 0);
							field_eb8->append((char *)monst + monst->uid);
						}
					}
				}
			}
		}
	}
	spawn_search_stop();
}

void actor_player_e::sub_7b9a0(const char *text, unsigned long color, float duration)
{
	char buffer[1024];
	popup_text_t *popup = sub_8bfc0();
	if (duration <= 0.0f)
		duration = 4.0f;
	if (popup) {
		popup->pos.set(0.0f, field_ec4 + 48.0f, -10.0f);
		mass.axial.matrix.mult_point(&popup->pos);
		sprintf(buffer, "<FONT FACE=help.font XSCALE=0.25 YSCALE=0.25><COLOR VALUE=%%08X><ALIGN HSTYLE=CENTER VSTYLE=CENTER>%s</ALIGN></FONT>", text);
		v_strncpy(popup->text, buffer, sizeof(popup->text) - 1);
		popup->width = 640.0f;
		popup->height = 480.0f;
		popup->alpha = 1.0f;
		popup->color = color;
		popup->duration = duration;
		field_ec4 -= 10.0f;
	}
}

void actor_player_e::sub_7ba90()
{
	char buffer[1024];
	vptrlist_t::node_t *node;
	for (node = popups.get_first(); node; node = node->next) {
		popup_text_t *popup = (popup_text_t *)node->ptr;
		if (popup) {
			ui_text_e *window = (ui_text_e *)popup->window->vf_74(1);
			if (window) {
				float duration = popup->duration;
				float alpha = popup->alpha;
				if (alpha < 0.25f)
					alpha *= 4.0f;
				else
					alpha = 1.0f;
				popup->pos[1] += 80.0 * get_tdelta() * (1.0f / duration);
				popup->alpha -= get_tdelta() * (1.0f / duration);
				sprintf(buffer, popup->text, ((int)(alpha * 255.0f) << 24) | (popup->color & 0xffffff));
				window->text.set(buffer);
				window->vf_83(true);
			}
		}
	}
	node = popups.get_first();
	while (node) {
		popup_text_t *popup = (popup_text_t *)node->ptr;
		if (popup->alpha <= 0.0f) {
			sub_8c030(popup);
			node = popups.get_first();
		} else {
			node = node->next;
		}
	}
}

int actor_player_e::sub_7bbe0(entity_t *monst, int kind)
{
	char voice[256] = { 0 };
	char name[16];
	const char *prefix;
	int score = 0;
	float delay = 0.8f;
	def_pool_t *pool = game_module->sub_e6d10(0);
	def_obj_t *def = pool ? pool->find("player_voices", -1) : 0;
	switch (kind) {
	case 0:
	case 2:
		if (kind == 0) {
			prefix = "see_";
			delay = 0.4f;
		} else {
			prefix = "kill_";
			delay = 0.8f;
		}
		v_strncpy(name, monst->get_classname(), 15);
		name[12] = 0;
		sprintf(voice, "%s%s", prefix, name);
		if (rand() % 6 == 0 || !def || !def->find(voice, 0)) {
			if (((class_12b838 *)monst)->flags.explodes)
				sprintf(voice, "%smonst_mech", prefix);
			else
				sprintf(voice, "%smonst_mutant", prefix);
		}
		score = kind == 0 ? 8 : 4;
		break;
	case 5:
		strcpy(voice, "kill_many");
		score = 4;
		delay = 0.8f;
		break;
	case 3:
		strcpy(voice, "gib_monst");
		score = 3;
		delay = 0.8f;
		break;
	case 4:
		strcpy(voice, "gib_pipebomb");
		score = 19;
		delay = 0.8f;
		break;
	}
	if (!field_a14 && voice[0])
		sub_77fb0(voice, delay, false, false);
	return score;
}

void actor_player_e::sub_7bdc0(class_130c50 *gun)
{
	int weapon = gun->weapon;
	int best = -1;
	int step = -1;
	if (field_110c != -1 || sub_775b0(26) <= 0.0f)
		return;
	if (weapon == 0)
		step = 1;
	while (step != 0 && best == -1) {
		int next = weapon + step;
		weapon = next;
		if (next < 0 || next >= 8)
			break;
		if (field_111c->have_weapon[weapon] && weapon != 1 && weapon != 4 && field_111c->ammo[weapon_ammo[weapon]] >= weapon_shot_ammo[weapon])
			best = weapon;
		if (weapon == 0 || weapon >= 7) {
			if (step >= 0)
				break;
			step = 1;
		}
	}
	if (best == -1) {
		if (!field_111c->have_weapon[4] || field_111c->ammo[weapon_ammo[4]] < weapon_shot_ammo[4])
			return;
		best = 4;
	}
	field_110c = best;
	field_1110 = 0.5f;
}

void actor_player_e::sub_7bea0()
{
	int i, j, n, count;
	double delta = server->loc_tdelta;
	double now = server->loc_time;
	bool dead = false;
	if (field_a14)
		dead = true;
	if ((field_b7c == 7 || !dead) && (field_d8c || field_c10 != field_c0c)) {
		field_d8e = false;
		field_d84 = now;
		i = 0;
		while (i < 12 && field_cf4[i])
			skmod_remove_anim(model_inst, field_cf4[i++]);
		memset(field_cf4, 0, sizeof(field_cf4));
		i = 0;
		float remaining = states[field_b7c]->sub_89160(model_inst, field_c94);
		while (i < 12 && field_c94[i])
			skmod_remove_anim(model_inst, field_c94[i++]);
		memset(field_c94, 0, sizeof(field_c94));
		n = 0;
		i = 0;
		while (i < 12 && field_d24[i]) {
			if (field_c0c != field_c10 && !field_d8d && skmod_get_anim_parm(model_inst, field_d24[i], 3) == loop_forever)
				field_cf4[n++] = field_d24[i++];
			else
				skmod_remove_anim(model_inst, field_d24[i++]);
		}
		memset(field_d24, 0, sizeof(field_d24));
		count = player_anims.anim_count(field_c0c);
		int old_count = player_anims.anim_count(field_c10);
		field_d88 = 0.0f;
		for (n = 0, i = 0; n < 12 && i < count; i++) {
			anim_desc_t *anim = player_anims.get_anim(field_c0c, i);
			if (states[field_b7c]->start_anim(this, anim, n)) {
				field_d88 = V_MAX(field_d88, anim->priority);
				for (j = 0; j < old_count; j++) {
					if (player_anims.get_anim(field_c10, j)->anim == anim->anim)
						skmod_set_anim_parm(model_inst, field_d24[n], 6, 0.0);
				}
				if (field_d8d) {
					skmod_set_anim_parm(model_inst, field_d24[n], 6, 0.0);
					skmod_set_anim_parm(model_inst, field_d24[n], 4, 1.0);
				}
				n++;
			}
		}
		count = player_anims.transition_count(field_c10, field_c0c);
		old_count = player_anims.transition_count(field_c14, field_c10);
		if (count > 0 && (!old_count || remaining <= 0.0f)) {
			player_anims.find_transition(field_c10, field_c0c);
			for (i = 0; i < __min(count, 12); i++) {
				anim_desc_t *anim = player_anims.transition_anim(field_c10, field_c0c, i);
				states[field_b7c]->start_transition(this, anim, 0);
			}
		}
		field_c14 = field_c10;
		field_c10 = field_c0c;
		field_ec8 = server->loc_time;
		if (field_d8d && field_df0 && field_df0->cur_anim) {
			skmod_remove_anim(model_inst, field_df0->cur_anim);
			field_df0->cur_anim = 0;
		}
		field_d8d = false;
	}
	if (!field_a14 && (field_d8c || field_c1c != field_c18)) {
		field_c90 = now;
		i = 0;
		while (i < 12 && field_c30[i])
			skmod_remove_anim(model_inst, field_c30[i++]);
		memset(field_c30, 0, sizeof(field_c30));
		n = 0;
		i = 0;
		while (field_c60[i] && i < 12) {
			if (skmod_get_anim_parm(model_inst, field_c60[i], 3) == loop_forever)
				field_c30[n++] = field_c60[i++];
			else
				skmod_remove_anim(model_inst, field_c60[i++]);
		}
		memset(field_c60, 0, sizeof(field_c60));
		count = player_anims_add.anim_count(field_c18);
		n = 0;
		for (i = 0; i < __min(count, 12); i++) {
			anim_desc_t *anim = player_anims_add.get_anim(field_c18, i);
			if (states[field_b7c]->start_additive(this, anim, n))
				n++;
		}
		field_c20 = field_c1c;
		field_c1c = field_c18;
	}
	if (!field_a14 && field_c28 != field_c24) {
		i = 0;
		while (i < 12 && field_d90[i])
			skmod_remove_anim(model_inst, field_d90[i++]);
		memset(field_d90, 0, sizeof(field_d90));
		n = 0;
		count = player_anims_pain.anim_count(field_c24);
		for (i = 0; i < __min(count, 12); i++) {
			anim_desc_t *anim = player_anims_pain.get_anim(field_c24, i);
			if (states[field_b7c]->start_pain(this, anim, n))
				n++;
		}
		field_c2c = field_c28;
		field_c28 = field_c24;
	}
	i = 0;
	float weight = __min(1.0, __max(0.0, 1.0 - (now - field_d84) / 0.1f));
	if (game_module->game->field_534 != 0xff)
		weight = 0.0f;
	for (; i < 12 && field_cf4[i]; i++) {
		float old_weight = skmod_get_anim_parm(model_inst, field_cf4[i], 4);
		if (weight > 0.0f)
			skmod_set_anim_parm(model_inst, field_cf4[i], 4, __min(old_weight, weight));
		else {
			skmod_remove_anim(model_inst, field_cf4[i]);
			field_cf4[i] = 0;
		}
	}
	i = 0;
	weight = __min(1.0, __max(0.0, 1.0 - (now - field_c90) / 0.1f));
	if (game_module->game->field_534 != 0xff)
		weight = 0.0f;
	for (; i < 12 && field_c30[i]; i++) {
		float old_weight = skmod_get_anim_parm(model_inst, field_c30[i], 4);
		if (weight > 0.0f)
			skmod_set_anim_parm(model_inst, field_c30[i], 4, __min(old_weight, weight));
		else {
			skmod_remove_anim(model_inst, field_c30[i]);
			field_c30[i] = 0;
		}
	}
	i = 0;
	field_e08 = __max(0.0, field_e08 - delta);
	for (; i < 12 && field_d90[i]; i++) {
		if (field_e08 > 0.0f)
			skmod_set_anim_parm(model_inst, field_d90[i], 4, field_e08);
		else {
			skmod_remove_anim(model_inst, field_d90[i]);
			field_d90[i] = 0;
		}
	}
	if (field_e08 <= 0.0f)
		sub_776b0(0);
	for (i = 0; i < 12; i++) {
		if (field_c94[i] && skmod_anim_finished(model_inst, field_c94[i])) {
			skmod_remove_anim(model_inst, field_c94[i]);
			field_c94[i] = 0;
		}
	}
	field_d8c = false;
}

void actor_player_e::sub_7c7f0()
{
	float dt = server->loc_tdelta;
	float bend = 0.0f;
	if (field_c10 == 3 && field_df0 && (field_df0->status & 2)) {
		if (field_111c->weapon != 6)
			bend = 22.0f;
		else
			bend = 11.0f;
	}
	if (field_c10 == 3 && field_c1c == 2)
		bend = 22.0f;
	float value;
	if (bend > 0.0f)
		value = field_dec + dt * 230.0f;
	else
		value = field_dec - dt * 100.0f;
	field_dec = __max(0.0f, __min(value, bend));
	if (field_dec != 0.0f) {
		if (!field_de4) {
			field_de4 = skmod_open_pose(1);
			if (field_de4) {
				skmod_set_pose_bone_name(field_de4, 0, "Bip01 Spine1");
				skmod_copy_pose_bones(field_de4, model_inst);
			}
		}
		if (!field_de8 && field_de4) {
			field_de8 = skmod_add_pose_animation(model_inst, field_de4, loop_forever);
			skmod_anim_priority(model_inst, field_de8, 1000.0);
		}
		skmod_set_pose_rotation(field_de4, 0, vec3_t(0.0f, field_dec, 0.0f), 0);
	} else if (field_de8) {
		skmod_rmv_pose_animation(model_inst, field_de8);
		field_de8 = 0;
	}
}

void actor_player_e::sub_7c9e0()
{
	int i;
	for (i = 0; i < 27; i++) {
		if (!player_cvars[i].cvar)
			player_cvars[i].cvar = cvar_get(player_cvars[i].name);
	}
	for (i = 0; i < 27; i++) {
		if (player_cvars[i].cvar && (player_cvars[i].cvar->changed || player_cvars[i].value <= -1.0f)) {
			player_cvars[i].value = atof(player_cvars[i].cvar->value);
			player_cvars[i].cvar->changed = false;
		}
	}
	mass.stair_height = player_cvars[6].value;
}

void actor_player_e::sub_7ca70()
{
	float dt = get_tdelta();
	float now = get_time();
	vec3_t previous = field_e40;
	bool ground = on_ground;
	float rate;
	if (sub_775b0(22) > 0.0f)
		ground = true;
	if (ground && field_e34.length_squared() < 0.0001)
		rate = sub_775b0(11) * friction_scale;
	else if (field_b7c == 10 && field_e34.length_squared() < 0.0001)
		rate = sub_775b0(11) * friction_scale;
	else if (ground)
		rate = sub_775b0(10) * friction_scale;
	else if (field_e34.length_squared() < 0.0001)
		rate = sub_775b0(9);
	else
		rate = sub_775b0(8);
	if (field_c10 == 2) {
		float time = now - field_e24;
		if (states[field_b7c]->sub_89160(model_inst, field_d24) <= 0.0f)
			sub_77610(1);
		else if (time > 0.11f)
			field_e34.reset();
	}
	vec3_t v[2];	// direction of the change, next value
	v[0] = field_e34 - field_e40;
	v[0].normalize();
	vec3_t accel = v[0] * rate;
	v[1] = field_e40 + accel * dt;
	if ((v[1] - field_e40).length_squared() > (field_e34 - field_e40).length_squared()) {
		if (field_e40.length_squared() > 0.0001f && field_e40.length_squared() < 0.0001f)
			sub_7e7c0();
		field_e40 = field_e34;
	} else {
		field_e40 = v[1];
	}
	if (field_e4c.length_squared() > 0.0f) {
		v[0] = field_e4c;
		v[0].normalize();
		v[0].negate();
		v[1] = field_e4c + v[0] * 800.0f * dt;
		float left = (v[1] - field_e4c).length_squared();
		if (field_e4c.length_squared() < left) {
			field_e4c.reset();
			field_e5c = server->loc_time;
		} else {
			field_e4c = v[1];
		}
	}
	if (field_e40.length_squared() > 0.0001) {
		move_along_ground(field_e40 * (float)server->loc_tdelta);
		previous.normalize();
		v[0] = field_e40;
		v[0].normalize();
		if ((previous + v[0]).length() > 1.0f)
			field_e20 += dt;
		else
			field_e20 = 0.0f;
		if (now - field_e10 > 2.0f && field_e20 > 0.75f)
			field_e28 += dt;
	} else {
		field_e28 = 0.0f;
		field_e20 = 0.0f;
	}
}

void actor_player_e::sub_7cfb0()
{
	float now = server->loc_time;
	if (wm_get_object(0) && wm_get_object(0)->server != server)
		return;
	if (game_module->sub_e71b0() == 1.0f)
		return;
	if (!on_ground && field_b7c != 6)
		return;
	if (!field_d24[0])
		return;
	float period;
	switch (field_c10) {
	case 3:
		period = 0.45f;
		break;
	case 10:
	case 11:
		period = 0.25f;
		break;
	default:
		return;
	}
	if (now - field_ec8 > period) {
		sub_78aa0(false, 0);
		field_ec8 = now - (now - field_ec8 - period);
	}
}

void actor_player_e::physics()
{
	friction_scale = 1.0f;
	sub_7d1e0(4);
	friction_scale = __max(0.0, __min(1.0, friction_scale));
	if (!gravity_disabled && mass.position_velocity[1] <= -player_cvars[12].value) {
		apply_acceleration(vec3_t(0.0f, -mass.position_velocity[1], 0.0f));
		apply_acceleration(vec3_t(0.0f, -player_cvars[12].value, 0.0f));
		field_1118->add(this, player_cvars[12].value * -0.6f);
	}
	field_1118->add(this, 0.0f);
	states[field_b7c]->physics(this);
	field_e9c = get_world_pos();
}

void actor_player_e::sub_7d1e0(int type_user_bits)
{
	entity_proc_t *old_server = server;
	spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, type_user_bits);
	for (entity_t *e = spawn_search_get(); e && server == old_server; e = spawn_search_get()) {
		if (((class_1379c8 *)e)->area_active.value)
			((class_1379c8 *)e)->vf_111(this);
	}
	spawn_search_stop();
}

void actor_player_e::process_input(int slot)
{
	unsigned int input = 0;
	if (slot < 0)
		return;
	field_e04 = field_e00;
	if ((server->flags & 8) && !server->state) {
		if (inp_impulse_value(0x69, slot) != 0.0f)
			input |= 4;
		if (inp_impulse_value(0x6a, slot) != 0.0f)
			input |= 0x20;
		if (inp_impulse_value(0x6b, slot) != 0.0f)
			input |= 0x40;
		if (inp_impulse_value(0x6c, slot) != 0.0f)
			input |= 0x80;
		if (inp_impulse_value(0x6f, slot) != 0.0f)
			input |= 0x400;
		if (inp_impulse_value(0x70, slot) != 0.0f)
			input |= 0x800;
		if (inp_impulse_value(0x6d, slot) != 0.0f)
			input |= 0x100;
		if (inp_impulse_value(0x6e, slot) != 0.0f)
			input |= 0x200;
		if (field_ebf) {
			if (input == 0)
				field_ebf = false;
			else
				input = 0;
		}
		if (inp_impulse_value(0x65, slot) != 0.0f)
			input |= 1;
		if (inp_impulse_value(0x66, slot) != 0.0f)
			input |= 2;
		if (inp_impulse_value(0x67, slot) != 0.0f)
			input |= 8;
		if (inp_impulse_value(0x68, slot) != 0.0f)
			input |= 0x10;
		if (field_c10 == 2 && !(field_e04 & 1))
			input &= ~1;
		if (field_c10 == 2 && !(field_e04 & 2))
			input &= ~2;
		if (field_b7c == 3 && field_ebe) {
			input |= 8;
			field_ebe = false;
		}
		if (input != field_e00) {
			net_send_u8(1, true);
			net_send(&input, sizeof(input), true);
			sub_7e7c0();
		}
	}
}

void actor_player_e::update_local_transforms()
{
	class_137378::update_local_transforms();
	mass.axial.rotate(field_e90);
}

void actor_player_e::draw(const vec3_t &camera)
{
	vptrlist_t::node_t *n = field_eb4->get_first();
	if (field_b7c == 17)
		return;
	class_137378::draw(camera);
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	while (n) {
		((damage_effect_t *)n->ptr)->sub_cca40(camera, server->loc_tdelta);
		n = n->next;
	}
	rend_pop();
	if (game_module->sub_e6eb0()) {
		camera_shot_t shot;
		matrix_t matrix;
		vec3_t line[3];
		rend_set_projection_type((projection_mode_t)1);
		if (field_b20)
			field_b20->vf_119(this, &shot);
		rend_line_plain(0xffff00, shot.rotation + vec3_t(0.0f, -10.0f, 0.0f), shot.rotation + vec3_t(0.0f, 10.0f, 0.0f));
		rend_line_plain(0xffff00, shot.rotation + vec3_t(-10.0f, 0.0f, 0.0f), shot.rotation + vec3_t(10.0f, 0.0f, 0.0f));
		rend_line_plain(0xffff00, shot.rotation + vec3_t(0.0f, 0.0f, -10.0f), shot.rotation + vec3_t(0.0f, 0.0f, 10.0f));
		matrix.unify();
		matrix.translate(mass.r_position);
		matrix.rotate(mass.c_rotation);
		line[0] = vec3_t(0.0f, mass.dimensions[1], -mass.dimensions[2]);
		matrix.mult_point(&line[0]);
		line[1] = line[0] + mass.position_velocity;
		rend_line_plain(0xa0, line[0], line[1]);
		line[1] = line[0] + field_e40;
		rend_line_plain(0xa000, line[0], line[1]);
	}
}

void actor_player_e::vf_146()
{
	if (field_dfc)
		((flashlight_e *)field_dfc)->activate.send(sid, uid, 1);
}

void actor_player_e::vf_147()
{
	if (field_dfc)
		((flashlight_e *)field_dfc)->activate.send(sid, uid, 0);
}

void actor_player_e::vf_134(const vec3_t &position, const vec3_t &rotation)
{
	sub_77800(true);
	class_137378::vf_134(position, rotation);
	if (field_c10 != 18) {
		sub_775d0(3);
		sub_77610(1);
	}
	if (field_b20 && field_b20->vf_112() == 2)
		states[field_b7c]->think(this);
	field_1118->sub_8a510(false, true);
	sub_7db90();
	sub_7d1e0(2);
	set_transforms_dirty();
}

int actor_player_e::vf_137(int kind, int amount)
{
	if (field_ed8)
		return amount;
	if (field_111c) {
		short *ammo = &field_111c->ammo[kind];
		if (ammo && *ammo >= amount) {
			*ammo = __max(0, *ammo - amount);
			return amount;
		}
	}
	return 0;
}

int actor_player_e::vf_138(int kind)
{
	if (field_ed8)
		return 9999;
	if (field_111c) {
		short *ammo = &field_111c->ammo[kind];
		if (ammo)
			return *ammo;
	}
	return 0;
}

void actor_player_e::check_ground()
{
	bool was_on_ground = on_ground;
	class_137378::check_ground();
	if (!was_on_ground && on_ground) {
		sub_78aa0(true, 0);
	}
}

void actor_player_e::sub_7d980()
{
	double dt = server->loc_tdelta;
	if (!field_111c)
		return;
	for (int i = 0; i < 10; i++) {
		double used = states[field_b7c]->power_rate(this, i) * dt;
		if (field_a14 || !wm_get_object(0) || (wm_get_object(0) && wm_get_object(0)->server != server))
			used = 0.0;
		switch (i) {
		case 0:
			field_111c->power[0] = __max(0.0, field_111c->power[0] - used);
			if (field_b7c == 12) {
				if (field_111c->power[0] <= 0.0f)
					sub_775d0(3);
			} else if (field_111c->power[0] > 0.0f && field_b7c != 4 && field_b7c != 5 && field_b7c != 7 && field_b7c != 11 && field_b7c != 13 && field_b7c != 0) {
				sub_775d0(12);
			}
			break;
		case 1:
		case 2:
			field_111c->power[i] = __max(0.0, field_111c->power[i] - used);
			break;
		}
	}
	int skin;
	if (model_inst && game_module->state->field_1c0 > 0.0f)
		skin = field_111c->power[2] > 0.0f ? 3 : 2;
	else
		skin = field_111c->power[2] > 0.0f ? 1 : 0;
	if (skin != field_c08) {
		field_c08 = skin;
		set_part_skin_by_name("duke_body", player_skins[skin]);
	}
}

void actor_player_e::sub_7db90()
{
	field_1118->sub_8a700(this);
}

void actor_player_e::vf_148(const char *what, const char *count)
{
	if (!field_111c)
		return;
	int amount = count ? v_atoi(count) : -1;
	if (!strcmp(what, "all")) {
		vf_148("ammo", 0);
		vf_148("health", 0);
		vf_148("keys", 0);
		vf_148("weap", 0);
		vf_148("bomb", 0);
	} else if (!strcmp(what, "kill")) {
		if (amount < 1)
			amount = 1;
		field_111c->kills += amount;
		message("%d kills given. (cheater!)", amount);
	} else if (!strcmp(what, "secret")) {
		if (amount < 1)
			amount = 1;
		field_111c->secrets += amount;
		message("%d secrets given. (cheater!)", amount);
	} else if (!strcmp(what, "ammo")) {
		sub_792f0(2, 0, 500, false, false);
		sub_792f0(2, 1, 500, false, false);
		sub_792f0(2, 2, 500, false, false);
		message("all ammo provided. (cheater!)");
	} else if (!strcmp(what, "forcefield")) {
		sub_792f0(8, 0, 0, false, false);
		message("forcefield provided. (cheater!)");
	} else if (!strcmp(what, "health")) {
		if (amount < 1)
			amount = 100;
		sub_792f0(1, 0, amount, false, false);
		message("%d health provided. (cheater!)", amount);
	} else if (!strcmp(what, "berserk")) {
		sub_792f0(4, 0, 0, false, false);
		message("berserk provided. (cheater!)");
	} else if (!strcmp(what, "jetpack")) {
		sub_792f0(9, 0, 0, false, false);
		message("jetpack provided. (cheater!)");
	} else if (!strcmp(what, "keys")) {
		for (int i = 0; i < 3; i++)
			sub_792f0(7, i, 1, false, false);
		message("all keys provided. (cheater!)");
	} else if (!strcmp(what, "weap")) {
		if (amount >= 0 && amount < 10) {
			if (amount == 7 && game_module->state->field_1c4 <= 0.0f)
				return;
			sub_792f0(3, amount, 1, false, false);
			message("weapon %d provided. (cheater!)", amount);
		} else {
			for (int i = 0; i < 10; i++) {
				char number[12];
				sprintf(number, "%d", i);
				vf_148("weap", number);
			}
		}
	} else if (!strcmp(what, "nuke")) {
		if (amount <= 0)
			amount = 10;
		sub_792f0(6, 0, amount, false, false);
		message("%d nuke(s) provided. (cheater!)", amount);
	} else if (!strcmp(what, "bomb")) {
		if (amount <= 0)
			amount = 1;
		sub_792f0(5, 0, amount, false, false);
		message("%d diffused bomb(s) provided. (cheater!)", amount);
	} else if (!strcmp(what, "power")) {
		sub_792f0(10, 0, 0, false, false);
		message("power up provided. (cheater!)");
	}
}

// Force of a push of the player.
float sub_7dfe0()
{
	float force = push_force;
	if (game_module->state->field_1bc > 0.0f)
		force = power_scale * push_force;
	if (game_module->state->stats.power[2] > 0.0f)
		force *= 10.0f;
	return force;
}

bool actor_player_e::sub_7e030(int state)
{
	return state == 3 || state == 5 || state == 4;
}

bool actor_player_e::sub_7e050()
{
	if (field_111c->health > 0 && field_c10 != 20 && field_c10 != 21 && field_c10 != 22 && draw_enabled)
		return false;
	return true;
}

void actor_player_e::sub_7e090()
{
	int max_health = field_111c->max_health;
	if (field_a14 || !wm_get_object(0) || (wm_get_object(0) && wm_get_object(0)->server != server))
		return;
	if (field_111c->health > max_health) {
		field_111c->field_158 += (float)server->loc_tdelta;
		float time = field_111c->field_158 / decay_time;
		int count = 0;
		while (time > 1.0) {
			time -= 1.0;
			count++;
		}
		if (count > 0) {
			field_111c->health -= count;
			if (field_111c->health < max_health)
				field_111c->health = max_health;
			field_111c->field_158 = time;
		}
	} else {
		field_111c->field_158 = 0.0f;
	}
}

void actor_player_e::sub_7e190()
{
	vptrlist_t::node_t *n = field_eb4->get_first();
	while (n) {
		vptrlist_t::node_t *node = n;
		n = n->next;
		damage_effect_t *effect = (damage_effect_t *)node->ptr;
		if (effect->sub_cc780()) {
			effect->sub_cc7b0(server);
		} else {
			delete effect;
			field_eb4->remove_pos(node);
		}
	}
}

void actor_player_e::sub_7e200()
{
	if ((int)sub_775b0(25) == 0)
		field_ebd = (field_e00 & 0x100) != 0;
	else if ((field_e00 & 0x100) && !(field_e04 & 0x100))
		field_ebd = !field_ebd;
	if (!field_e31 && !field_ebd)
		field_b50 = field_ed4;
	else
		field_b50 = 0.5f;
}

void actor_player_e::sub_7e280()
{
	int weapon = field_111c->weapon;
	int next = field_111c->weapon;
	bool found = false;
	int count = 8;
	if (game_module->state->field_1c4 != 0.0f)
		count = 9;
	if (!(server->flags & 8))
		return;
	int step = 0;
	if ((field_e00 & 0x400) && !(field_e04 & 0x400))
		step = -1;
	else if ((field_e00 & 0x800) && !(field_e04 & 0x800))
		step = 1;
	while (step != 0 && !found) {
		next += step;
		if (next > count - 1)
			next = 0;
		else if (next < 0)
			next = count - 1;
		if (field_111c->have_weapon[next] && field_111c->ammo[weapon_ammo[next]] >= weapon_shot_ammo[next])
			found = true;
		if (next == weapon)
			found = true;
	}
	if (next != weapon) {
		char command[64];
		sprintf(command, "weap %d", next);
		cmd_execute(command);
	}
}

void actor_player_e::sub_7e370(vec3_t *force)
{
	if ((*force)[1] > 0.0f && field_b7c == 8)
		sub_775d0(3);
}

void actor_player_e::sub_7e3a0(int uid, float time, int kind)
{
	memcpy(&field_dc0[0], &field_dc0[1], 2 * sizeof(player_request_t));
	field_dc0[2].field_0 = uid;
	field_dc0[2].field_4 = time;
	field_dc0[2].field_8 = kind;
}

void actor_player_e::store_user_state(void *file)
{
	int version = 2;
	int count = 0;
	int weapon = -1;
	int track = -1;
	class_137378::store_user_state(file);
	if (field_df0)
		weapon = field_df0->weapon;
	if (field_b20)
		track = field_b20->uid;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &weapon, sizeof(weapon));
	vfs_write(file, &mass.r_position, sizeof(mass.r_position));
	vfs_write(file, &mass.c_rotation, sizeof(mass.c_rotation));
	vfs_write(file, &track, sizeof(track));
	vfs_write(file, &field_b58, sizeof(field_b58));
	vfs_write(file, &field_b5c, sizeof(field_b5c));
	vfs_write(file, field_dc0, sizeof(field_dc0));
	count = field_eb4->get_count();
	vfs_write(file, &count, sizeof(count));
	for (vptrlist_t::node_t *n = field_eb4->get_first(); n; n = n->next) {
		damage_effect_t *effect = (damage_effect_t *)n->ptr;
		vfs_write(file, &effect->type, sizeof(effect->type));
		vfs_write(file, &effect->time, sizeof(effect->time));
	}
	vfs_write(file, &field_b7c, sizeof(field_b7c));
	states[field_b7c]->store(this, file);
	vfs_write(file, &field_e40, sizeof(field_e40));
	vfs_write(file, &field_e34, sizeof(field_e34));
	vfs_write(file, &field_e4c, sizeof(field_e4c));
}

void actor_player_e::restore_user_state(void *file)
{
	int version, weapon, track, state, count;
	class_137378::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &weapon, sizeof(weapon));
	vfs_read(file, &mass.r_position, sizeof(mass.r_position));
	vfs_read(file, &mass.c_rotation, sizeof(mass.c_rotation));
	vfs_read(file, &track, sizeof(track));
	vfs_read(file, &field_b58, sizeof(field_b58));
	vfs_read(file, &field_b5c, sizeof(field_b5c));
	vfs_read(file, field_dc0, sizeof(field_dc0));
	vfs_read(file, &count, sizeof(count));
	while (count--) {
		int type;
		float time;
		damage_effect_t *effect = new damage_effect_t;
		vfs_read(file, &type, sizeof(type));
		vfs_read(file, &time, sizeof(time));
		effect->sub_cc420(this, type, time);
		field_eb4->append(effect);
	}
	vfs_read(file, &state, sizeof(state));
	states[state]->restore(this, file);
	if (state == 0)
		state = 3;
	set_transforms_dirty();
	if (weapon != -1)
		field_111c->weapon = weapon;
	vf_144(weapon);
	spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 32, 1, track);
	entity_t *e = spawn_search_get();
	if (e)
		field_b20 = (class_138490 *)e;
	spawn_search_stop();
	if (track != -1 && !field_b20) {
		field_b58 = -3;
		field_b5c = -3;
	}
	sub_775d0(state);
	if (version >= 2) {
		vfs_read(file, &field_e40, sizeof(field_e40));
		vfs_read(file, &field_e34, sizeof(field_e34));
		vfs_read(file, &field_e4c, sizeof(field_e4c));
	}
}

void actor_player_e::sub_7e7c0()
{
	if (!server->state) {
		net_send_u8(12, true);
		net_send(&mass.r_position, sizeof(mass.r_position), true);
		net_send(&mass.c_rotation, sizeof(mass.c_rotation), true);
	}
}

void actor_player_e::vf_106(unsigned char message)
{
	unsigned long id = 0;
	unsigned char type, reset, sub, show, sound;
	vec3_t pos, rot, angles, side, position, rotation;
	int b58, b5c;
	switch (message) {
	case 1:
		net_receive(&field_e00, sizeof(field_e00));
		break;
	case 12: {
		net_receive(&position, sizeof(position));
		net_receive(&rotation, sizeof(rotation));
		if (!(server->flags & 8)) {
			mass.r_position = position;
			mass.c_rotation = rotation;
			set_transforms_dirty();
		}
		break;
	}
	case 3: {
		short amount;
		net_receive(&type, 1);
		net_receive(&sub, 1);
		net_receive(&amount, 2);
		net_receive(&show, 1);
		net_receive(&sound, 1);
		sub_793a0(type, sub, amount, show != 0, sound != 0);
		break;
	}
	case 4: {
		int kind;
		float damage;
		vec3_t dir;
		net_receive(&kind, 4);
		net_receive(&damage, 4);
		net_receive(&dir, sizeof(dir));
		vf_143(kind, damage, dir, 0, 0);
		break;
	}
	case 2: {
		net_receive_u32(&id);
		vf_144(id);
		break;
	}
	case 5: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive_u32(&id);
		spawn_search("s=%d?t=%d?u=%d", sid, 1, id);
		field_bd4 = (object_e *)spawn_search_get();
		mass.c_rotation = rot;
		spawn_search_stop();
		if (field_bd4) {
			sub_775d0(8);
			vec3_t target = pos + field_bd4->get_world_pos();
			move_along_ground(target - get_world_pos());
		}
		break;
	}
	case 6:
	case 7:
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?u=%d", sid, 1, id);
		field_bc8 = (object_e *)spawn_search_get();
		spawn_search_stop();
		sub_775d0(11);
		break;
	case 8: {
		net_receive(&pos, sizeof(pos));
		net_receive_u32(&id);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x200000, 1, id);
		field_bd0 = (monkey_bar_e *)spawn_search_get();
		spawn_search_stop();
		if (field_bd0) {
			sub_775d0(10);
			vec3_t target = pos + field_bd0->get_world_pos();
			move_along_ground(target - get_world_pos());
		}
		break;
	}
	case 9: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&angles, sizeof(angles));
		net_receive(&side, sizeof(side));
		net_receive(&b58, 4);
		net_receive(&b5c, 4);
		net_receive(&reset, 1);
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 1, id);
		field_b20 = (class_138490 *)spawn_search_get();
		spawn_search_stop();
		field_b1c = false;
		sub_775d0(4);
		field_be0 = pos;
		field_bec = rot;
		field_bf8 = side;
		mass.c_rotation = angles;
		field_b58 = b58;
		field_b5c = b5c;
		if (reset && field_b20)
			field_b20->vf_116(this);
		break;
	}
	case 10: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&angles, sizeof(angles));
		net_receive(&id, 4);
		if (vf_100()[1] < 0.0f)
			sub_77e60(12, 1);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 0x40, id);
		field_bcc = (area_ladder_e *)spawn_search_get();
		spawn_search_stop();
		field_c04 = 0;
		field_bec = pos;
		mass.c_rotation = rot;
		field_bf8 = angles;
		sub_775d0(5);
		break;
	}
	case 11:
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 0x80, id);
		field_bdc = (area_teleport_e *)spawn_search_get();
		spawn_search_stop();
		field_be0 = pos;
		mass.c_rotation = rot;
		sub_775d0(7);
		break;
	}
}

void actor_player_e::sub_7efc0(vec3_t *out)
{
	vec3_t dir, result;
	vf_135(&dir);
	if (rend_camera_matrix())
		rend_camera_matrix()->mult_vector(&result, dir);
	result[1] *= -1.0f;
	if (out)
		*out = result;
}

bool actor_player_e::sub_7f030()
{
	for (int i = 0; calm_states[i] != -1; ) {
		if (field_b7c == calm_states[i++])
			return false;
	}
	return true;
}

void actor_player_e::vf_131()
{
	class_137378::vf_131();
	sub_77800(true);
	if (field_b7c == 15) {
		sub_775d0(3);
	}
}

bool actor_player_e::sub_7f090()
{
	vptrlist_t list;
	actor_proj_pbomb_e *first = 0;
	bool found = false;
	list.init_mm(16, &game_module->mm);
	spawn_search("s=%d?t=%d?Y=%d", sid, 1, 0x400);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		if (e->get_classname() == classname_actor_proj_pbomb)
			list.append(e);
	}
	spawn_search_stop();
	for (vptrlist_t::node_t *n = list.get_first(); n; n = n->next) {
		actor_proj_pbomb_e *bomb = (actor_proj_pbomb_e *)n->ptr;
		if (!first) {
			first = bomb;
			bomb->field_c40++;
		} else {
			actor_proj_pbomb_e *group = first;
			bool merge = false;
			while (group) {
				if (group->get_world_pos().dist(bomb->get_world_pos()) < group->damage_radius + bomb->damage_radius && group->field_c40 < 3) {
					merge = true;
					break;
				}
				if (!group->field_c3c) {
					group->field_c3c = bomb;
					bomb->field_c40++;
					break;
				}
				group = group->field_c3c;
			}
			if (merge) {
				group->field_c40++;
				group->mass.r_position = (group->get_world_pos() + bomb->get_world_pos()) * 0.5f;
				group->damage_radius += bomb->damage_radius * 0.5f;
				group->damage += bomb->damage;
				srv_kill(bomb->server, bomb);
			}
		}
	}
	for (actor_proj_pbomb_e *group = first; group; group = group->field_c3c) {
		group->vf_132();
		found = true;
		if (group->field_c3c == group)
			break;
	}
	list.remove_all();
	return found;
}

void actor_player_e::sub_7f2f0(area_teleport_e *teleport)
{
	vec3_t own, target, dir;
	if (teleport->field_d30 || field_b7c == 7)
		return;
	own = vec3_t(mass.r_position[0], 0.0f, mass.r_position[2]);
	target = teleport->get_world_pos();
	if (field_b20 && field_b1c)
		field_b20->vf_123(&target);
	target[1] = 0.0f;
	dir = target - own;
	if (dir.length_squared() < 0.001)
		ypr_2_cartes(&dir, mass.c_rotation);
	dir.normalize();
	vec3_t rot;
	cartes_2_ypr(&rot, dir);
	if ((server->flags & 8) && !server->state) {
		net_send_u8(11, true);
		net_send(&target, sizeof(target), true);
		net_send(&rot, sizeof(rot), true);
		net_send_u32(teleport->uid, true);
	}
}

void actor_player_e::s_handler()
{
}
