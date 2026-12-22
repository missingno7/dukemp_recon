// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_mduke_r_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_mduke_r = "actor_proj_mduke_r";

actor_proj_mduke_r_e::actor_proj_mduke_r_e()
{
	type_user |= 0x400000;
	field_c00 = 10.0f;
	field_c08 = 0;
	field_c0c = 1.0f;
	field_c10 = 3.0f;
	model_scale[0] = 0.5f;
	model_scale[1] = 0.5f;
	model_scale[2] = 0.5f;
}

actor_proj_mduke_r_e::~actor_proj_mduke_r_e()
{
}

void actor_proj_mduke_r_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (field_c08) {
		snd_delete(field_c08);
	}
	field_c08 = 0;
}
