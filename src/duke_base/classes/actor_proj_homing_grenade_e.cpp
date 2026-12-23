// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_homing_grenade_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_homing_grenade = "actor_proj_homing_grenade";

actor_proj_homing_grenade_e::~actor_proj_homing_grenade_e()
{
}

void actor_proj_homing_grenade_e::destroy()
{
	class_12da78::destroy();
	if (field_c40) {
		snd_delete(field_c40);
	}
	if (field_c44) {
		snd_delete(field_c44);
	}
	field_c40 = 0;
}

void actor_proj_homing_grenade_e::vf_132()
{
	field_c3c = true;
}
