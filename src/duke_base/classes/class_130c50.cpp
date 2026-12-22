// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_130c50.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

void class_130c50::vf_131(int a1)
{
}

void class_130c50::destroy()
{
	actor_model_e::destroy();
}

void class_130c50::vf_128()
{
}

void class_130c50::c_handler()
{
	field_b14 = server->loc_time;
	sub_51520();
	if (field_b8b == true && !field_b85) {
		sub_51730();
	}
	field_b8b = field_b85;
	vf_137();
	if (!field_b24) {
		field_b08 &= -3;
		field_b0c = field_b04;
	} else {
		field_b0c = field_b04;
	}
}

void class_130c50::vf_138()
{
	if (field_b34 != true && field_b30) {
		int v1 = vf_142();
		if (v1 && field_b24) {
			skmod_set_anim_parm((skmod_model_t *)v1, field_b24, 2, 0.0f);
			field_b34 = true;
		}
	}
}

void class_130c50::vf_130()
{
	sub_51730();
	field_b8c = true;
}

void class_130c50::sub_51730()
{
	if (field_b30) {
		int v1 = vf_142();
		if (v1 && field_b24) {
			field_b38 = false;
			skmod_set_anim_parm((skmod_model_t *)v1, field_b24, 2, 1.0f);
			skmod_remove_anim((skmod_model_t *)v1, field_b24);
			field_b24 = 0;
		}
	}
}

void class_130c50::vf_129()
{
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		((actor_player_e *)owner)->sub_7bdc0(this);
	}
}

void class_130c50::sub_550a0()
{
	if (field_b10 != 1 && field_b10 != 6) {
		if (field_b10 == 3 && field_b28 == true) {
			field_b10 = 0;
			field_b08 &= -2;
		}
	} else {
		if (!(field_b04 & 1)) {
			if (vf_135(3, 0, 1065353216, -1082130432, -1082130432, -1082130432)) {
				field_b10 = 3;
			}
		}
	}
}

void class_130c50::sub_587f0()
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
			vf_135(1, 0, 1065353216, -1082130432, -1082130432, -1082130432);
			field_b10 = 1;
		}
	}
}

void class_130c50::vf_140(const char *a1, int a2)
{
}
