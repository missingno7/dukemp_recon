// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/jetpack_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"

const char *classname_jetpack = "jetpack";

jetpack_e::jetpack_e()
{
	vf_98(vec3_t(32.0f, 32.0f, 32.0f));
	stays = 1;
}

jetpack_e::~jetpack_e()
{
}

unsigned long jetpack_e::get_edit_color()
{
	return 0xff663333;
}


