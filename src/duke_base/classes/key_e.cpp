// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include <stddef.h>
#pragma hdrstop
#include "game/gen/key_e.h"

const char *classname_key = "key";

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_key_type = 0;

evalue_def_t key_e::evd_key_type = { actor_model_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(key_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };

key_e::key_e()
{
	key_type = def_key_type;
	fade_glow = 1;
	gravity_disabled = true;
}

unsigned long key_e::get_edit_color()
{
	return 0xffaa6666;
}

key_e::~key_e()
{
}

void key_e::init()
{
	pickup_desc_t *desc = get_desc();
	class_137378::init();
	switch (key_type) {
	case 0:
		glow_shader = mm_precache("shaders/effects/key_blue_flare.shd");
		break;
	case 1:
		glow_shader = mm_precache("shaders/effects/key_yellow_flare.shd");
		break;
	case 2:
		glow_shader = mm_precache("shaders/effects/key_red_flare.shd");
		break;
	}
	if (desc) {
		set_model_skin(desc->model, desc->skin);
	}
	if (model_inst) {
		appear();
	} else {
		disappear();
	}
}

int key_e::pick_up(actor_player_e *player)
{
	if (player->field_111c && key_type >= 0 && key_type <= 2) {
		player->sub_792f0(7, key_type, 1, true, true);
	}
	draw_enabled = false;
	return class_132820::pick_up(player);
}

const char *key_e::get_model_name()
{
	switch (key_type) {
	case 0:
		return "key_blue";
	case 1:
		return "key_yellow";
	case 2:
		return "key_red";
	}
	return "";
}
