// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_base_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_base = "actor_proj_base";

actor_proj_base_e::actor_proj_base_e()
{
	field_bd4 = 0;
	field_cc0 = 0;
	field_dc8 = 0;
	field_bc0 = 5.0f;
	field_df8 = 1.0f;
}

actor_proj_base_e::~actor_proj_base_e()
{
}

void actor_proj_base_e::destroy()
{
	class_12da78::destroy();
	if (field_dc8) {
		ci_dec_refs(field_dc8);
	}
	field_dc8 = 0;
	if (field_cc0) {
		ci_dec_refs(field_cc0);
	}
	field_cc0 = 0;
}

void actor_proj_base_e::c_handler()
{
	class_12da78::c_handler();
	if (!field_bd4 && field_b24 >= field_b20) {
		vf_136();
	}
	if (field_bd4 >= 2) {
		vf_136();
	}
}

void actor_proj_base_e::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
	switch (field_bd4) {
	case 0:
		sub_3a2f0();
		return;
	case 1:
		sub_3a580();
		return;
	default:
		return;
	}
}
