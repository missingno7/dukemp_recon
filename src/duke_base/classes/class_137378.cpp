// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_137378.h"
#include "game/gen/game_module_t.h"

int class_137378::vf_137(int a1, int a2)
{
	return a2;
}

class_137378::~class_137378()
{
}

void class_137378::c_handler()
{
	actor_mover_e::c_handler();
	vf_141();
	check_ground();
	vf_140();
}

void class_137378::destroy()
{
	actor_model_e::destroy();
	if (field_b68) {
		decal_remove_single(server, field_b68);
	}
	field_b68 = 0;
	if (field_b6c) {
		decal_remove_single(server, field_b6c);
	}
	field_b6c = 0;
}

void class_137378::physics()
{
	actor_mover_e::physics();
}

void class_137378::check_ground()
{
	if (field_b71) {
		actor_mover_e::check_ground();
	} else {
		on_ground = true;
	}
}

void class_137378::vf_141()
{
	if (field_b68) {
		decal_remove_single(server, field_b68);
	}
	field_b68 = 0;
	if (field_b6c) {
		decal_remove_single(server, field_b6c);
	}
	field_b6c = 0;
}

void class_137378::pre_draw()
{
	entity_t::pre_draw();
	if (field_b60 > 0.0f && model_enabled && draw_enabled) {
		vf_142();
	}
}

void class_137378::vf_131()
{
	mass.position_velocity[0] = 0.0f;
	mass.position_velocity[1] = 0.0f;
	mass.position_velocity[2] = 0.0f;
}

void class_137378::vf_95()
{
	field_b1d = field_b1c;
	field_b1c = false;
	actor_mover_e::vf_95();
}

void class_137378::vf_96()
{
	field_b1c = field_b1d;
	actor_mover_e::vf_96();
}

int class_137378::vf_138(int a1)
{
	return 0;
}
