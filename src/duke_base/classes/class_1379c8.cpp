// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_1379c8.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static bool def_area_start_active = true;

evalue_def_t class_1379c8::evd_area_start_active = { &area_e::evd_resource, "area_start_active", 0, &def_area_start_active, ET_BOOL, 0x0, 1, -1, offsetof(class_1379c8, area_start_active), -1, -1, 0, ME_BOOL, 0 };

void class_1379c8::vf_111(actor_player_e *a1)
{
}

class_1379c8::class_1379c8()
{
	area_active.assign(PA_input);
	area_active.set_type(PT_logical);
	regp(&area_active, "area_active");
	area_start_active = def_area_start_active;
	s_role = NET_authority;
	c_role = NET_simulated;
}

class_1379c8::~class_1379c8()
{
}

void class_1379c8::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &area_active.value, 4);
}

void class_1379c8::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &area_active.value, 4);
}
