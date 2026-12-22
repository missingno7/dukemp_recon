// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/blocker_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_blocker = "blocker";

static const bool def_invisible = true;
static const bool def_start_active = true;
static const bool def_creatures_only = false;
static const bool def_player_only = false;

evalue_def_t blocker_e::evd_invisible = { class_145ea0::last_evalue_def(), "invisible", 0, &def_invisible, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, invisible), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_creatures_only = { &blocker_e::evd_invisible, "creatures_only", 0, &def_creatures_only, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, creatures_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_player_only = { &blocker_e::evd_creatures_only, "player_only", 0, &def_player_only, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, player_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_start_active = { &blocker_e::evd_player_only, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, start_active), -1, -1, 0, ME_BOOL, 0 };

blocker_e::~blocker_e()
{
}

void blocker_e::draw(const vec3_t &a1)
{
	update_transforms();
	if (!invisible && active.value) {
		map_e::draw(a1);
	}
}

void blocker_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &active.value, 4);
	vfs_write(a1, &mass.physics, 1);
}
