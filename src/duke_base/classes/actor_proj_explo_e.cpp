// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_explo_e.h"
#include "game/gen/game_module_t.h"

actor_proj_explo_e::actor_proj_explo_e()
{
	field_bc4 = 150.0f;
	field_bc0 = 40.0f;
}

actor_proj_explo_e::~actor_proj_explo_e()
{
}

void actor_proj_explo_e::init()
{
	class_12d858::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
}

void actor_proj_explo_e::destroy()
{
	class_12d858::destroy();
}
