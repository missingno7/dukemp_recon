// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_forcefield_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pbomb_e.h"
#include "game/gen/actor_weap_x3000_e.h"
#include "game/gen/arrow_e.h"
#include "game/gen/class_138490.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/ui_text_e.h"
#include "game/kill_stats.h"
#include "game/monst_types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/game_state.h"

const char *classname_actor_player = "actor_player";

// Ammunition of the weapons: kind and amount of one shot.
extern int ammo_type[10];
extern int ammo_use[10];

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

// Seconds that the picture takes to fade in and out.
static const float fade_time = 0.2f;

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

float actor_player_e::sub_775b0(int a1)
{
	return player_cvars[a1].value;
}

void actor_player_e::sub_775d0(int a1)
{
	int previous = field_b7c;
	states[previous]->leave(this, a1);
	field_b7c = a1;
	states[a1]->enter(this, previous);
}

void actor_player_e::sub_77610(int a1)
{
	field_c0c = a1;
}

void actor_player_e::sub_77620(int a1)
{
	if (a1 == 3) {
		if (field_c1c != a1)
			field_e30 = false;
	} else if (a1 == 10 && field_c1c != a1) {
		sub_77e60(2, 0);
		sub_7adf0(vec3_t(-90.0f, 0.0f, 0.0f));
	}
	field_c18 = a1;
}

void actor_player_e::sub_776b0(int a1)
{
	if (a1 && field_b7c == 10)
		return;
	field_c24 = a1;
}

void actor_player_e::sub_776d0(entity_t *a1)
{
	if (field_1114)
		phys_constraint_delete(server, field_1114);
	field_1114 = 0;
	if (a1)
		field_1114 = phys_constraint_create(server, 1, a1, this);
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
	} else if (wm_get_object(0) && ((entity_t *)wm_get_object(0))->server == server) {
		if (field_b7c == 0)
			sub_775d0(3);
		vf_140();
	}
	sub_778c0(true);
	sub_77560();
	if (field_df0)
		field_df0->vf_98(field_df0->mass.dimensions);
}

void actor_player_e::sub_77800(bool a1)
{
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	field_e40.set(0.0f, 0.0f, 0.0f);
	field_e34.set(0.0f, 0.0f, 0.0f);
	field_e60.set(0.0f, 0.0f, 0.0f);
	if (a1) {
		if (field_e4c.length_squared() > 0.001f)
			field_e5c = server ? (float)server->loc_time : 0.0f;
		field_e4c.set(0.0f, 0.0f, 0.0f);
	}
	force_clear();
}

void actor_player_e::sub_778c0(bool a1)
{
	int i;
	if (!a1) {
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

void actor_player_e::vf_97(int a1)
{
	class_137378::vf_97(a1);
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

bool actor_player_e::sub_77e30(int a1)
{
	if (a1 < 0 || a1 > 1 || !field_edc[a1])
		return false;
	return snd_playing(field_edc[a1]) ? true : false;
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

void actor_player_e::sub_77fb0(const char *a1, float a2, bool a3, bool a4)
{
	def_pool_t *pool = game_module->sub_e6d10(0);
	const char *file = 0;
	if (a2 > 0.0f && !field_10f9) {
		field_10f0 = a1;
		field_10f4 = a2;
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
		file = a1;
	} else {
		if (!pool)
			return;
		def_obj_t *def = pool->find("player_voices", -1);
		if (!def)
			return;
		int count = 1;
		const char *value = def->get_value(a1, 0);
		if (!value)
			return;
		while (value && *value) {
			if (rand() % 100 < 100 / count)
				file = value;
			value = def->get_value(a1, count++);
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
			hint->arrow->field_a20 = (c << 24) | (c << 16) | (c << 8) | c;
		}
	}
}

void actor_player_e::vf_135(vec3_t *a1)
{
	update_transforms();
	states[field_b7c]->get_fire_dir(this, a1);
}

void actor_player_e::vf_136(vec3_t *a1)
{
	update_transforms();
	states[field_b7c]->get_fire_origin(this, a1);
}

vec3_t actor_player_e::vf_100()
{
	vec3_t v = mass.position_velocity + field_e40 + field_e4c;
	if (owner && (owner->type & 2))
		v += ((class_137000 *)owner)->vf_100();
	return v;
}

void actor_player_e::apply_acceleration(const vec3_t &a1)
{
	class_137378::apply_acceleration(a1);
	if (on_ground && (a1[0] != 0.0f || a1[2] != 0.0f))
		friction = 0.0f;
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

void actor_player_e::sub_797b0(int sub, bool show)
{
	bool change = sub_775b0(26) > 0.0f;
	const char *text = 0;
	switch (sub) {
	case 0:
		if (!field_111c->have_weapon[0])
			text = "@@w_golden_eagle@@";
		field_111c->have_weapon[0] = true;
		sub_792f0(2, 0, 25, show, false);
		if (show && change)
			cmd_execute("weap 0");
		break;
	case 5:
		if (!field_111c->have_weapon[2])
			text = "@@w_shotgun@@";
		field_111c->have_weapon[2] = true;
		sub_792f0(2, 0, 25, show, false);
		if (show && change)
			cmd_execute("weap 2");
		break;
	case 1:
		if (!field_111c->have_weapon[3])
			text = "@@w_arifle@@";
		field_111c->have_weapon[3] = true;
		sub_792f0(2, 0, 25, show, false);
		if (show && change)
			cmd_execute("weap 3");
		break;
	case 2:
		if (!field_111c->have_weapon[4])
			text = "@@w_gray@@";
		field_111c->have_weapon[4] = true;
		sub_792f0(2, 2, 50, show, false);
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
		sub_792f0(2, 2, 50, show, false);
		if (show && change)
			cmd_execute("weap 6");
		break;
	}
	if (text && show)
		sub_7b9a0(text, 0xffff00, -1.0f);
}

void actor_player_e::sub_799c0(bool show)
{
	field_111c->power[2] = 30.0f;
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
	field_111c->power[1] = 30.0f;
	if (show)
		sub_7b9a0("@@p_forcefield@@", 0xffcc99, -1.0f);
}

void actor_player_e::sub_79e00(bool show)
{
	field_111c->power[0] = 20.0f;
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
					gibs->field_bf8 = 1.0f;
					gibs->field_bf0 = 15;
					gibs->field_bf4 = 20;
					gibs->field_c0c = 0.5f;
					gibs->field_c10 = 1.5f;
					gibs->field_bfc = 360.0f;
					gibs->field_c15 = true;
					gibs->field_c18.mulm(mass.dimensions, 1.5f);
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

void actor_player_e::sub_7a2d0(bool a1)
{
	if (a1)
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
	if (field_df0 && field_df0->field_b00 == weapon)
		return;
	if (field_df4 && field_df4->field_b00 == weapon)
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
		field_df4->field_b00 = weapon;
		if (!field_a14 && field_df4->get_classname() != classname_actor_weap_x3000 && !game_module->state->field_2a6f0[weapon])
			sub_77fb0(field_df4->name, 1.0f, false, false);
		game_module->state->field_2a6f0[weapon] = 1;
	}
	if (field_df0)
		field_df0->field_b04 &= ~1;
}

const char *actor_player_e::vf_139()
{
	return "scripts/particles/decal_shadow_plyr.sc";
}

void actor_player_e::sub_7a840()
{
	if ((!field_df0 && field_df4) || (!field_a14 && field_111c->health > 0 && field_df4 && field_b7c != 9)) {
		if (!field_df0 || !(field_df0->field_b08 & 1)) {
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
				field_111c->weapon = field_df0->field_b00;
			field_df0->field_b04 |= 1;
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

void actor_player_e::block(object_e *a1, object_e *a2)
{
	class_137000::block(a1, a2);
	if (a1 != a2 && (a1->type & 0x200000)) {
		mover_adv_e *mover = (mover_adv_e *)a1;
		if (mover->type_user & 8) {
			if (mover->type_user & 0x10)
				mover = (mover_adv_e *)mover->field_e84;
			if (mover->when_blocked == 0 && draw_enabled)
				sub_7a2d0(true);
		}
	}
}

void actor_player_e::sub_7acb0(float a1, float a2, float a3, int a4)
{
	if (mass.position_velocity[1] > 0.0f && a2 > 0.0f)
		a2 = 0.0f;
	field_e4c.set(a1, a2, a3);
	field_e4c[1] = field_e4c[1] < 0.0f ? 0.0f : field_e4c[1];
	field_e4c.normalize();
	field_e4c.mul((float)a4);
	if (field_e4c[1] > 0.0f)
		field_e58 = 2;
	else
		field_e58 = 1;
}

void actor_player_e::sub_7adf0(vec3_t a1)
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
			shield->sub_698a0(&a1);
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
	if ((field_e00 & 0x80) && !(field_e04 & 0x80) && field_df0 && field_df0->field_b00 != 1 && (field_c10 == 4 || !sub_7f090())) {
		if (field_111c->ammo[1] > 0) {
			vf_144(1);
			if (field_df0 && field_df4 && field_df4->get_classname() == classname_actor_weap_pbomb)
				field_df4->field_c48 = field_df0->field_b00;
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

void actor_player_e::vf_107(double a1, unsigned char a2)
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
	if (wm_get_object(0) && ((entity_t *)wm_get_object(0))->server == server && game_module->game->field_534 == -1 && !field_ed0 && !sub_7e050()) {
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
				vec3_t forward;
				forward = vec3_t(0.0f, 0.0f, 1.0f);
				if (vec3_dot(delta, forward) > 0.707f) {
					colldesc_t *hit = phys_ray_test(server, get_world_pos(), monst->get_world_pos(), &mass.stop_matcher, &mass.stop_matcher);
					if (hit && hit->entity == monst && !monst->flags.bit_30) {
						if (!field_eb8->find_ptr_try((char *)monst + monst->uid, 0)) {
							game_module->sub_e6cf0(server)->sub_c5140(monst, 0);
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

void actor_player_e::sub_7bdc0(class_130c50 *a1)
{
	int weapon = a1->field_b00;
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
		if (field_111c->have_weapon[weapon] && weapon != 1 && weapon != 4 && field_111c->ammo[ammo_type[weapon]] >= ammo_use[weapon])
			best = weapon;
		if (weapon == 0 || weapon >= 7) {
			if (step >= 0)
				break;
			step = 1;
		}
	}
	if (best == -1) {
		if (!field_111c->have_weapon[4] || field_111c->ammo[ammo_type[4]] < ammo_use[4])
			return;
		best = 4;
	}
	field_110c = best;
	field_1110 = 0.5f;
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

void actor_player_e::sub_7cfb0()
{
	float now = server->loc_time;
	if (wm_get_object(0) && ((entity_t *)wm_get_object(0))->server != server)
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

void actor_player_e::check_ground()
{
	bool v1 = on_ground;
	class_137378::check_ground();
	if (!v1 && on_ground) {
		sub_78aa0(true, 0);
	}
}

void actor_player_e::vf_131()
{
	class_137378::vf_131();
	sub_77800(true);
	if (field_b7c == 15) {
		sub_775d0(3);
	}
}

void actor_player_e::s_handler()
{
}
