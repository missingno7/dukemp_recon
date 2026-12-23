// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_pbomb = "actor_proj_pbomb";

actor_proj_pbomb_e::~actor_proj_pbomb_e()
{
}

void actor_proj_pbomb_e::vf_132()
{
	field_bfc = true;
}

void actor_proj_pbomb_e::destroy()
{
	class_12da78::destroy();
	if (field_c38) {
		snd_delete(field_c38);
	}
	field_c38 = 0;
}
