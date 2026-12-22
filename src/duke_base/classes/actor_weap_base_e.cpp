// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_base = "actor_weap_base";

actor_weap_base_e::~actor_weap_base_e()
{
}

void actor_weap_base_e::pre_draw()
{
	entity_t::pre_draw();
	sub_53d00();
	if (field_c14 == true) {
		field_c14 = false;
		sub_53f00();
	}
}

void actor_weap_base_e::draw(const vec3_t &a1)
{
	class_131598::draw(a1);
}

void actor_weap_base_e::vf_128()
{
}
