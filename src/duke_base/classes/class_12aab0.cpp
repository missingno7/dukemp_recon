// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12aab0.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/game_module_t.h"

class_12aab0::class_12aab0()
{
	field_b7c |= 0x84000;
	field_bdc = 0;
	field_b9c = 8;
	field_bac = 400.0f;
}

class_12aab0::~class_12aab0()
{
}

void class_12aab0::destroy()
{
	if (field_ee0) {
		snd_delete(field_ee0);
		field_ee0 = 0;
	}
	if (field_ee4) {
		snd_delete(field_ee4);
		field_ee4 = 0;
	}
	if (field_ee8) {
		snd_delete(field_ee8);
		field_ee8 = 0;
	}
	class_12b838::destroy();
}

void class_12aab0::vf_144()
{
	class_12b838::vf_144();
	mass.coll_matcher.deny_superset(2, 0x10000000, false);
	mass.stop_matcher.deny_superset(2, 0x10000000, false);
}

void class_12aab0::vf_192(int a1, int a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_ee0) {
		if (snd_playing(field_ee0)) {
			snd_stop(field_ee0);
		}
	}
	if (field_ee4) {
		if (snd_playing(field_ee4)) {
			snd_stop(field_ee4);
		}
	}
	if (field_ee8) {
		if (snd_playing(field_ee8)) {
			snd_stop(field_ee8);
		}
	}
}

void class_12aab0::vf_186()
{
	update_transforms();
	sub_28b70();
	if (field_ee8) {
		snd_position(field_ee8, mass.r_position);
		snd_play(field_ee8);
	}
}

void class_12aab0::vf_125(float a1)
{
	if (field_c04 == 3) {
		class_12b838::vf_125(a1);
	} else {
		sub_90930(a1);
	}
}
