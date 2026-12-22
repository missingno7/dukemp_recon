// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/launcher_entity_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_launcher_entity = "launcher_entity";

static const bool def_all_at_once = false;
static vec3_t def_position(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t launcher_entity_e::evd_position = { &object_e::evd_useable, "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_rotation = { &launcher_entity_e::evd_position, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_launch_list = { &launcher_entity_e::evd_rotation, "launch_list", 0, "", ET_STRING, 0x2, 4, 1, 0xa14, -1, 0xa18, 0, ME_DSTRING, 0 };
evalue_def_t launcher_entity_e::evd_all_at_once = { &launcher_entity_e::evd_launch_list, "all_at_once", 0, &def_all_at_once, ET_BOOL, 0x0, 1, -1, offsetof(launcher_entity_e, all_at_once), -1, -1, 0, ME_BOOL, 0 };

launcher_entity_e::~launcher_entity_e()
{
}

void launcher_entity_e::handler()
{
	if (active.changed) {
		if (active.value) {
			sub_afa50();
			active.value = 0;
		}
		active.reset();
	}
}
