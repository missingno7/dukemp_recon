// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ego_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_ego = "ego";

static const char *enum_health_type[] = { "Small Health", (const char *)0, "Large Health", (const char *)1, 0 };
static int def_health_type = 0;

evalue_def_t ego_e::evd_health_type = { actor_model_e::last_evalue_def(), "health_type", 0, &def_health_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(ego_e, health_type), -1, -1, 0, ME_INT, (void *)enum_health_type };

int ego_e::vf_146()
{
	return -26215;
}
