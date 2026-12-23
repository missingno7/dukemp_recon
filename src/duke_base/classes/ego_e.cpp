// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include <stddef.h>
#pragma hdrstop
#include "game/gen/ego_e.h"

const char *classname_ego = "ego";

static const char *enum_health_type[] = { "Small Health", (const char *)0, "Large Health", (const char *)1, 0 };
static int def_health_type = 0;

evalue_def_t ego_e::evd_health_type = { actor_model_e::last_evalue_def(), "health_type", 0, &def_health_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(ego_e, health_type), -1, -1, 0, ME_INT, (void *)enum_health_type };

ego_e::ego_e()
{
	health_type = def_health_type;
	vf_98(vec3_t(24.0f, 24.0f, 24.0f));
}

ego_e::~ego_e()
{
}

unsigned long ego_e::get_edit_color()
{
	return 0xffff9999;
}

void ego_e::edit_init()
{
	health_type = max(0, min(1, health_type));
	entity_base_t::edit_init();
}

void ego_e::init()
{
	health_type = max(0, min(1, health_type));
	class_132820::init();
}

int ego_e::pick_up(actor_player_e *player)
{
	int given = 0;
	if (player->field_111c) {
		switch (health_type) {
		case 0:
			player->sub_792f0(1, 0, 10, true, true);
			given = 1;
			break;
		case 1:
			player->sub_792f0(1, 0, 100, true, true);
			given = 1;
			break;
		}
	}
	disappear();
	if (given && class_132820::pick_up(player))
		return 1;
	return 0;
}

const char *ego_e::get_model_name()
{
	switch (health_type) {
	case 1:
		return "largehealth";
	default:
		return "smallhealth";
	}
}
