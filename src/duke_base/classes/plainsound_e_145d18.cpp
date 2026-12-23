// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/plainsound_e_145d18.h"
#include "game/gen/game_module_t.h"
#include <string.h>
#include "p3/p3_system.h"

plainsound_e_145d18::plainsound_e_145d18()
{
}

const char *plainsound_e_145d18::get_classname()
{
	return "plainsound";
}

bool plainsound_e_145d18::edit_val_changed(const char *name, int, const char *value, const char *)
{
	if (!stricmp(name, "min_dist")) {
		max_dist = v_atof(value) * 10.0f;
		return true;
	}
	return false;
}
