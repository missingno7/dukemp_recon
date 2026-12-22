// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_mover_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_mover = "actor_mover";

actor_mover_e::~actor_mover_e()
{
}

void actor_mover_e::c_handler()
{
	actor_model_e::c_handler();
	sub_90d80();
}

void actor_mover_e::physics()
{
	object_e::physics();
	sub_91210();
}

void actor_mover_e::vf_95()
{
	field_b02 = field_b01;
	field_b01 = true;
	class_137000::vf_95();
}

void actor_mover_e::vf_96()
{
	field_b01 = field_b02;
	actor_model_e::vf_96();
}
