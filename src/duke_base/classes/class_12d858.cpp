// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12d858.h"
#include "game/gen/game_module_t.h"

void class_12d858::destroy()
{
	actor_model_e::destroy();
}

void class_12d858::vf_132()
{
}

void class_12d858::c_handler()
{
	field_b24 = server->loc_time;
	actor_mover_e::c_handler();
	sub_38f70();
}

void class_12d858::vf_134(const vec3_t &a1)
{
	vf_128(a1);
	cartes_2_ypr(&mass.c_rotation, a1);
}

void class_12d858::vf_128(const vec3_t &a1)
{
	actor_mover_e::vf_128(a1);
	cartes_2_ypr(&mass.c_rotation, a1);
}

void class_12d858::vf_131(int a1, int a2)
{
}
