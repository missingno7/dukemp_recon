// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_defs.h"
#include <float.h>
#include <stddef.h>
#pragma hdrstop
#include "game/gen/gun_e.h"

const char *classname_gun = "gun";

static const char *enum_gun_type[] = { "golden_eagle", (const char *)0, "assault_rifle", (const char *)1, "glopp_ray", (const char *)2, "pulse_cannon", (const char *)3, "rocket_launcher", (const char *)4, "shotgun", (const char *)5, 0 };
static int def_gun_type = 0;

evalue_def_t gun_e::evd_gun_type = { actor_model_e::last_evalue_def(), "gun_type", 0, &def_gun_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(gun_e, gun_type), -1, -1, 0, ME_INT, (void *)enum_gun_type };

gun_e::gun_e()
{
	gun_type = def_gun_type;
	pwrup_animation = 0;
	vf_98(vec3_t(32.0f, 32.0f, 32.0f));
	type_user |= 0x8000000;
}

gun_e::~gun_e()
{
}

unsigned long gun_e::get_edit_color()
{
	return 0xff0000ff;
}

const char **get_gun_type_enum()
{
	return enum_gun_type;
}


void gun_e::init()
{
	char model[256];
	char skin[256];
	char animation[256];

	pickup_desc_t *desc = get_desc();
	class_137378::init();
	sprintf(model, "models/%s.grn", get_model_name());
	sprintf(skin, "models/%s.shd", get_model_name());
	sprintf(animation, "models/%s_pwrup.grn", get_model_name());
	set_model_skin(model, skin);
	if (gun_type == 1) {
		set_part_skin_by_name("arifle_ammo_box", "models/e02/weap/arifle_ammo_box.shd");
		set_part_skin_by_name("bullets", "models/e02/weap/ar_bullets.shd");
		set_part_skin_by_name("frontsite", "models/e02/weap/ar_frontsite.shd");
	} else if (gun_type == 2) {
		set_part_skin_by_name("gray_glass", "models/e03/weap/gray_glass.shd");
		set_part_skin_by_name("gray_goo_fx", "models/e03/weap/gray_goo_fx.shd");
	}
	for (int i = 0; model_inst && i < skmod_get_part_count(model_inst); i++) {
		if (!stricmp(skmod_get_part_name(model_inst, i), "hide"))
			skmod_set_part_visible(model_inst, i, false);
	}
	if (model_inst) {
		pwrup_animation = skmod_load_animation(animation);
		if (pwrup_animation) {
			skmod_anim_t *anim = skmod_add_animation(model_inst, pwrup_animation);
			skmod_set_anim_parm(model_inst, anim, 3, loop_forever);
			skmod_release_anim(model_inst, anim);
		}
	}
	picked_up_pin.send(sid, uid, 0);
	if (model_inst)
		appear();
	else
		disappear();
	precache();
}

void gun_e::destroy()
{
	class_132820::destroy();
	if (pwrup_animation) {
		skmod_unload_animation(pwrup_animation);
	}
	pwrup_animation = 0;
}

int gun_e::pick_up(actor_player_e *player)
{
	if (player->field_111c)
		player->sub_792f0(3, gun_type, 1, true, true);
	return class_132820::pick_up(player);
}

const char *gun_e::get_model_name()
{
	switch (gun_type) {
	case 0:
		return "e01/weap/geagle";
	case 5:
		return "e01/weap/shotgun";
	case 1:
		return "e02/weap/arifle";
	case 2:
		return "e03/weap/gray";
	case 4:
		return "e04/weap/prpg";
	case 3:
		return "e05/weap/pcannon";
	default:
		return "";
	}
}

void gun_e::precache()
{
	int weapon = -1;
	def_pool_t *pool = game_module->sub_e6d10(0);
	if (pool) {
		switch (gun_type) {
		case 0:
			weapon = 0;
			break;
		case 5:
			weapon = 1;
			break;
		case 1:
			weapon = 3;
			break;
		case 2:
			weapon = 4;
			break;
		case 4:
			weapon = 5;
			break;
		case 3:
			weapon = 6;
			break;
		}
		def_obj_t *def = pool->find("weap", weapon);
		if (def)
			precache_weapon(def->get_value("script", -1));
	}
}
