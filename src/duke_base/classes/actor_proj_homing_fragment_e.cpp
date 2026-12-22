// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_homing_fragment_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_homing_fragment = "actor_proj_homing_fragment";

actor_proj_homing_fragment_e::~actor_proj_homing_fragment_e()
{
}

void actor_proj_homing_fragment_e::store_user_state(void *a1)
{
	int v1 = 1;
	actor_proj_prpg_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
}

void actor_proj_homing_fragment_e::restore_user_state(void *a1)
{
	actor_proj_prpg_e::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
}

void actor_proj_homing_fragment_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (field_c08) {
		snd_delete(field_c08);
	}
	field_c08 = 0;
}
