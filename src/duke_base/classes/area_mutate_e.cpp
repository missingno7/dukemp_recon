// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_mutate_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"

const char *classname_area_mutate = "area_mutate";

area_mutate_e::area_mutate_e()
{
}

area_mutate_e::~area_mutate_e()
{
}

// Kills every actor in the area that can mutate.
void area_mutate_e::c_handler()
{
	if (!area_active.value)
		return;
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 32);
	class_12b838 *v1;
	while ((v1 = (class_12b838 *)spawn_search_get()) != 0) {
		if ((v1->field_b7c & 0x1000) && vf_110(v1))
			v1->vf_102(3, 100.0f, (int)&vec3_t(0.0f, 0.0f, 0.0f), (int)this, (int)this);
	}
	spawn_search_stop();
}
