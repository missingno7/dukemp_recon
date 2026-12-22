// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_prpg_e.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_prpg = "actor_weap_prpg";

void actor_weap_prpg_e::c_handler()
{
	class_131108::c_handler();
	sub_587f0();
	sub_550a0();
	sub_5a110();
	sub_5a4f0();
	if (field_b10 == 6) {
		draw_enabled = true;
	}
	sub_5add0();
}

void actor_weap_prpg_e::pre_draw()
{
	entity_t::pre_draw();
	sub_5a1e0();
}

void actor_weap_prpg_e::vf_131(int a1)
{
	if (!a1) {
		field_c00 = true;
	}
}

void actor_weap_prpg_e::vf_128()
{
	sub_66030("sounds/e01/explo/pipe-explode.ogg", 0);
}

void actor_weap_prpg_e::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
	sub_5a940();
}
