// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/boss_porkchopper_child_e.h"
#include "game/gen/game_module_t.h"

boss_porkchopper_child_e::~boss_porkchopper_child_e()
{
}

void boss_porkchopper_child_e::init()
{
	actor_model_e::init();
	field_b30 = 0;
	field_b34 = 0;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(2, 32, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
}

void boss_porkchopper_child_e::destroy()
{
	actor_model_e::destroy();
}
