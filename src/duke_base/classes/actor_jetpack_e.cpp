// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_jetpack = "actor_jetpack";

actor_jetpack_e::~actor_jetpack_e()
{
}

void actor_jetpack_e::pre_draw()
{
	entity_t::pre_draw();
	sub_6d7c0();
}
