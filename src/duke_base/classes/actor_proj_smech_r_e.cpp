// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_smech_r_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_smech_r = "actor_proj_smech_r";

void actor_proj_smech_r_e::touch(colldesc_t *a1)
{
	class_12da78::touch(a1);
}

actor_proj_smech_r_e::actor_proj_smech_r_e()
{
	type_user |= 0x400000;
	field_c00 = 20.0f;
	field_c2c = 0;
}

actor_proj_smech_r_e::~actor_proj_smech_r_e()
{
}

void actor_proj_smech_r_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (field_c2c) {
		snd_delete(field_c2c);
		field_c2c = 0;
	}
}
