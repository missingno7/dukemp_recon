// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_roachoidB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_roachoidB = "monst_roachoidB";

void monst_roachoidB_e::init()
{
	monst_roachoid3_e::init();
	field_f64 = false;
	field_f5c = 0;
	field_f60 = 0;
	ranged_dist = 600.0f;
}

monst_roachoidB_e::~monst_roachoidB_e()
{
}

void monst_roachoidB_e::destroy()
{
	class_12aab0::destroy();
}

void monst_roachoidB_e::c_handler()
{
	if (!field_f5c) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_left");
		field_f5c = spawn_search_get();
		spawn_search_stop();
	}
	if (!field_f60) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_right");
		field_f60 = spawn_search_get();
		spawn_search_stop();
	}
	if (field_f68) {
		sub_297a0();
	}
	monst_roachoid3_e::c_handler();
}
