// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_131598.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

void class_131598::sub_51500(const char *a1)
{
	if (a1) {
		ci_dec_refs(mm_precache(a1));
	}
}

class_131598::class_131598()
{
	field_bcc = 0;
	field_bd0 = 0;
	field_bd4 = 0;
}

class_131598::~class_131598()
{
}

void class_131598::destroy()
{
	class_130c50::destroy();
}

void class_131598::c_handler()
{
	class_130c50::c_handler();
	vf_145();
}

void class_131598::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
}

void class_131598::sub_56160()
{
	int v1 = field_b10;
	if (!v1) {
		if (1 & field_b04) {
			if (vf_135(2, 0, 1065353216, -1082130432, -1082130432, -1082130432)) {
				draw_enabled = true;
				field_b10 = 2;
				field_b08 |= 1;
			}
		}
	} else {
		if (v1 == 2 && field_b28 == true) {
			field_b10 = 1;
		}
	}
}
