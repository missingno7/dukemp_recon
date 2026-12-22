// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/monst_fly_e.h"
#include "game/gen/class_12b838.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_monst_fly = "monst_fly";

static int def_morph_target_level = 1;

evalue_def_t monst_fly_e::evd_morph_target_level = { class_12b838::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(monst_fly_e, morph_target_level), -1, -1, 0, ME_INT, 0 };

void monst_fly_e::vf_197(const vec3_t &a1)
{
}

void monst_fly_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	class_12b838::vf_102(a1, a2, a3, a4, a5);
}

monst_fly_e::~monst_fly_e()
{
}

void monst_fly_e::destroy()
{
	class_12b838::destroy();
	if (field_ef0) {
		snd_delete(field_ef0);
		field_ef0 = 0;
	}
	if (field_f10) {
		ci_dec_refs(field_f10);
		field_f10 = 0;
	}
}

void monst_fly_e::vf_192(bool a1, bool a2, int a3, int a4)
{
	flags.gibbed = true;
	class_12b838::vf_192(a1, a2, a3, a4);
	mass.coll_matcher.deny_superset(2, 0, false);
	mass.stop_matcher.deny_superset(2, 0, false);
	field_ef8 = server->loc_time;
}

void monst_fly_e::vf_149()
{
	if (state < 20) {
		sub_2ea30(0.0f, false);
		vf_154();
		if (anim != 14 && anim != 13 && state != 13 && state != 12) {
			vf_166();
		} else {
			next_state_time = server->loc_time;
		}
	}
}

bool monst_fly_e::vf_145()
{
	return false;
}

bool monst_fly_e::vf_164()
{
	return false;
}

void monst_fly_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_ef4, 1);
	vfs_read(a1, &field_ef8, 4);
	vfs_read(a1, &field_f08, 4);
	class_12c288::restore_user_state(a1);
}

void monst_fly_e::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
	sub_36ad0();
}
