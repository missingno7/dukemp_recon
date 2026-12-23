// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_pc_rocket_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_pc_rocket = "actor_proj_pc_rocket";

actor_proj_pc_rocket_e::actor_proj_pc_rocket_e()
{
	field_bd4 = 0;
	field_c10 = 0;
	chopper = 0;
	gravity_disabled = true;
}

actor_proj_pc_rocket_e::~actor_proj_pc_rocket_e()
{
}

void actor_proj_pc_rocket_e::destroy()
{
	class_12da78::destroy();
	if (field_bd4) {
		snd_delete(field_bd4);
		field_bd4 = 0;
	}
}

void actor_proj_pc_rocket_e::physics()
{
	actor_mover_e::physics();
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
}
