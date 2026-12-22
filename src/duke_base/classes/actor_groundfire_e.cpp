// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_groundfire_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_groundfire = "actor_groundfire";

actor_groundfire_e::~actor_groundfire_e()
{
}

void actor_groundfire_e::destroy()
{
	actor_mover_e::destroy();
	if (field_14b0)
		ci_dec_refs(field_14b0);
	field_14b0 = 0;
	if (field_b1c)
		ci_dec_refs(field_b1c);
	field_b1c = 0;
}
