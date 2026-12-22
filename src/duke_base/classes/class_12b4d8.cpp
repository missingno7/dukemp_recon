// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12b4d8.h"
#include "game/gen/game_module_t.h"

class_12b4d8::class_12b4d8()
{
	field_bdc = 0;
	monst_type = 12;
	field_ef8 = 0.5f;
	field_efc = 0.5f;
	field_f00 = 0.2f;
	field_f10 = true;
	field_f11 = false;
	field_f04 = 0.6f;
	field_f08 = 0.52f;
	field_f0c = 0.3f;
	sub_2ac10(0);
	flags.can_hyper = true;
	flags.gun_light = true;
	field_f5c = 0;
	field_f18 = false;
	ranged_dist = 600.0f;
	melee_dist = 1.0f;
	field_f14 = 1;
}

class_12b4d8::~class_12b4d8()
{
}

void class_12b4d8::destroy()
{
	if (field_ee4) {
		snd_delete(field_ee4);
		field_ee4 = 0;
	}
	if (field_ee8) {
		snd_delete(field_ee8);
		field_ee8 = 0;
	}
	if (field_eec) {
		snd_delete(field_eec);
		field_eec = 0;
	}
	if (field_ef0) {
		snd_delete(field_ef0);
		field_ef0 = 0;
	}
	if (field_ef4) {
		snd_delete(field_ef4);
		field_ef4 = 0;
	}
	if (field_ee0) {
		snd_delete(field_ee0);
		field_ee0 = 0;
	}
	class_12b838::destroy();
}
