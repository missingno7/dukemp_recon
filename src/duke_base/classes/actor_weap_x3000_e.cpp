// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_x3000_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_x3000 = "actor_weap_x3000";

actor_weap_x3000_e::~actor_weap_x3000_e()
{
}

void actor_weap_x3000_e::vf_140(const char *a1, int a2)
{
	class_130c50::vf_140(a1, a2);
}

void actor_weap_x3000_e::pre_draw()
{
	entity_t::pre_draw();
	sub_5c8f0();
}

void actor_weap_x3000_e::vf_128()
{
}
