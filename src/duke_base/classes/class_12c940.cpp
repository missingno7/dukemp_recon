// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_12c940.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static int def_morph_target_level = 1;

evalue_def_t class_12c940::evd_morph_target_level = { class_12b838::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(class_12c940, morph_target_level), -1, -1, 0, ME_INT, 0 };

class_12c940::class_12c940()
{
	type_user |= 64;
	field_b7c |= 0x81000;
	field_ee0 = 0;
	field_ee4 = 0;
	field_ee8 = 0;
	field_bdc = 2;
	morph_target_level = def_morph_target_level;
}

void class_12c940::touch(colldesc_t *a1)
{
	class_137378::touch(a1);
}

class_12c940::~class_12c940()
{
}

void class_12c940::vf_144()
{
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 128, false);
	mass.stop_matcher.deny_superset(2, 32, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.accept_superset(2, 64, true);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 128, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
}

void class_12c940::destroy()
{
	class_12b838::destroy();
	if (field_ee4) {
		snd_delete(field_ee4);
		field_ee4 = 0;
	}
}

void class_12c940::vf_149()
{
	if (field_b94 < 20) {
		if (field_b7c & 32) {
			sub_2ea30(0, 0);
		}
		if (!field_b00) {
			field_b94 = 9;
		} else {
			vf_154();
			if (field_c68 != 14 && field_c68 != 13 && field_b94 != 13 && field_b94 != 12) {
				vf_166();
				vf_165();
			} else {
				field_be0 = server->loc_time;
			}
		}
	}
}
