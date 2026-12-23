// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/gen/actor_proj_explo_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>

actor_proj_explo_e::actor_proj_explo_e()
{
	damage_radius = 150.0f;
	damage = 40.0f;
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

void actor_proj_explo_e::c_handler()
{
	class_12d858::c_handler();
	vf_135(damage_radius, damage, 0);
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_explo_e::vf_131(const char *key, float value)
{
	if (strcmp("radius", key) == 0)
		damage_radius = value;
	else if (strcmp("amount", key) == 0)
		damage = value;
}

void actor_proj_explo_e::destroy()
{
	class_12d858::destroy();
}

const char *classname_actor_proj_explo = "actor_proj_explo";
