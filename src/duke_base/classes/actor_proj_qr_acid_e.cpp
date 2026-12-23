// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_qr_acid_e.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_qr_acid = "actor_proj_qr_acid";

actor_proj_qr_acid_e::actor_proj_qr_acid_e()
{
	queen = 0;
}

actor_proj_qr_acid_e::~actor_proj_qr_acid_e()
{
	queen = 0;
}

void actor_proj_qr_acid_e::destroy()
{
	actor_proj_glopp_e::destroy();
}

void actor_proj_qr_acid_e::init()
{
	field_1044 = false;
	actor_proj_glopp_e::init();
}

void actor_proj_qr_acid_e::c_handler()
{
	actor_proj_glopp_e::c_handler();
	if (queen && field_c70 && !field_1044 && sub_3fbd0(field_c70) > 20.0f) {
		field_1044 = true;
		queen->drop_ammo(get_world_pos() + vec3_t(0.0f, 30.0f, 0.0f), 15.0f);
	}
}
