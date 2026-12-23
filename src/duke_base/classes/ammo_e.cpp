// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_defs.h"
#include "game/player_stats.h"
#include <stddef.h>
#pragma hdrstop
#include "game/gen/ammo_e.h"

const char *classname_ammo = "ammo";

static const char *enum_ammo_type[] = { "Small Bullet", (const char *)0, "Large Bullet", (const char *)1, "Small C5", (const char *)2, "Large C5", (const char *)3, "Small Glopp", (const char *)4, "Large Glopp", (const char *)5, 0 };
static int def_ammo_type = 0;

evalue_def_t ammo_e::evd_ammo_type = { actor_model_e::last_evalue_def(), "ammo_type", 0, &def_ammo_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(ammo_e, ammo_type), -1, -1, 0, ME_INT, (void *)enum_ammo_type };

ammo_e::ammo_e()
{
	ammo_type = def_ammo_type;
	vf_98(vec3_t(24.0f, 24.0f, 24.0f));
	full_sound = 0;
	full_told = false;
}

unsigned long ammo_e::get_edit_color()
{
	return 0xff3366ff;
}

ammo_e::~ammo_e()
{
}

void ammo_e::init()
{
	int i, n;

	class_132820::init();
	switch (ammo_type) {
	case 5:
		if (model_inst) {
			n = skmod_get_part_count(model_inst);
			for (i = 0; i < n; i++) {
				const char *part = skmod_get_part_name(model_inst, i);
				if (!stricmp(part, "largeglopp"))
					skmod_set_shader_by_name(model_inst, "models/e01/powerups/largeglopp.shd", i);
				else if (!stricmp(part, "largeglopp_fx"))
					skmod_set_shader_by_name(model_inst, "models/e01/powerups/largeglopp_fx.shd", i);
				else if (!stricmp(part, "largeglopp_glass"))
					skmod_set_shader_by_name(model_inst, "models/e01/powerups/largeglopp_glass.shd", i);
				else if (!stricmp(part, "smallglopp"))
					skmod_set_shader_by_name(model_inst, "models/e01/powerups/smallglopp.shd", i);
			}
		}
		break;
	case 4:
		if (model_inst) {
			n = skmod_get_part_count(model_inst);
			for (i = 0; i < n; i++) {
				const char *part = skmod_get_part_name(model_inst, i);
				if (!stricmp(part, "smallglopp"))
					skmod_set_shader_by_name(model_inst, "models/e01/powerups/smallglopp.shd", i);
			}
		}
		break;
	}
	full_sound = snd_new("sounds/e01/powerups/pu_no_ammo.ogg", 0, server);
	precache();
}

void ammo_e::destroy()
{
	class_132820::destroy();
	if (full_sound) {
		snd_delete(full_sound);
		full_sound = 0;
	}
}

const char *ammo_e::get_model_name()
{
	switch (ammo_type) {
	case 0:
		return "smallbullet";
	case 1:
		return "largebullet";
	case 2:
		return "smallc5";
	case 3:
		return "largec5";
	case 4:
		return "smallglopp";
	case 5:
		return "largeglopp";
	default:
		return "";
	}
}

int ammo_e::pick_up(actor_player_e *player)
{
	player_stats_t *stats = player->field_111c;
	if (stats) {
		int max_bullets = (int)stats->max_ammo[0];
		int max_c5 = (int)stats->max_ammo[1];
		int max_glopp = (int)stats->max_ammo[2];
		int type;
		int amount;
		bool full = true;
		switch (ammo_type) {
		case 0:
			if (stats->ammo[0] < max_bullets) {
				amount = 10;
				type = 0;
				full = false;
			}
			break;
		case 1:
			if (stats->ammo[0] < max_bullets) {
				amount = 50;
				type = 0;
				full = false;
			}
			break;
		case 2:
			if (stats->ammo[1] < max_c5) {
				amount = 1;
				type = 1;
				full = false;
			}
			break;
		case 3:
			if (stats->ammo[1] < max_c5) {
				amount = 10;
				type = 1;
				full = false;
			}
			break;
		case 4:
			if (stats->ammo[2] < max_glopp) {
				amount = 25;
				type = 2;
				full = false;
			}
			break;
		case 5:
			if (stats->ammo[2] < max_glopp) {
				amount = 100;
				type = 2;
				full = false;
			}
			break;
		}
		if (!full) {
			player->sub_792f0(2, type, amount, true, true);
			disappear();
			if (class_132820::pick_up(player))
				return 1;
		} else if (!full_told) {
			if (full_sound)
				snd_play(full_sound);
			full_told = true;
		}
	}
	return 0;
}

void ammo_e::c_handler()
{
	class_132820::c_handler();
	if (full_told) {
		actor_player_e *player = game_module->sub_e7060(server);
		if (player) {
			float dist = get_world_pos().dist_squared(player->get_world_pos());
			if (dist > (player->mass.bsphere.radius + mass.bsphere.radius) * (player->mass.bsphere.radius + mass.bsphere.radius))
				full_told = false;
		} else {
			full_told = false;
		}
	}
}

void ammo_e::precache()
{
	int weapon = -1;
	def_pool_t *pool = game_module->sub_e6d10(0);
	if (pool) {
		switch (ammo_type) {
		case 2:
		case 3:
			weapon = 2;
			break;
		}
		def_obj_t *def = pool->find("weap", weapon);
		if (def)
			precache_weapon(def->get_value("script", -1));
	}
}
