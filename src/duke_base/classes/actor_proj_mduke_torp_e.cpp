// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_mduke_torp_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_mduke_torp = "actor_proj_mduke_torp";

actor_proj_mduke_torp_e::actor_proj_mduke_torp_e()
{
	field_bd4 = 0;
	field_bd8 = 0;
	type_user |= 0x400000;
}

actor_proj_mduke_torp_e::~actor_proj_mduke_torp_e()
{
}

void actor_proj_mduke_torp_e::destroy()
{
	class_12da78::destroy();
	if (field_bd4) {
		snd_delete(field_bd4);
	}
	field_bd4 = 0;
	ci_dec_refs(field_bd8);
	field_bd8 = 0;
}
