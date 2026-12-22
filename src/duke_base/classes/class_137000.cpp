// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_137000.h"
#include "game/gen/game_module_t.h"

void class_137000::net_send_user_state(void *a1)
{
	store_user_state(a1);
}

void class_137000::net_receive_user_state(void *a1)
{
	restore_user_state(a1);
}

void class_137000::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
}

void class_137000::vf_104(int a1)
{
}

void class_137000::vf_106(unsigned char a1)
{
}

void class_137000::c_handler()
{
	entity_t::c_handler();
	if (field_a1c > 0) {
		field_a1c--;
	}
}

void class_137000::vf_95()
{
	field_a14 = true;
}

void class_137000::vf_96()
{
	field_a14 = false;
}

void class_137000::vf_99(camera_shot_t *a1)
{
}

const char *class_137000::vf_103(float *a1)
{
	return 0;
}

void class_137000::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}
