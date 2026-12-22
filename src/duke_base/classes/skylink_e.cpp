// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/skylink_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_start_active = true;

evalue_def_t skylink_e::evd_world_name = { class_14af50::last_evalue_def(), "world_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(skylink_e, world_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_portal_name = { &skylink_e::evd_world_name, "portal_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(skylink_e, portal_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_start_active = { &skylink_e::evd_portal_name, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(skylink_e, start_active), -1, -1, 0, ME_BOOL, 0 };
