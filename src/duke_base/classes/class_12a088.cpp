// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12a088.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"

class_12a088::class_12a088()
{
	flags.can_morph = true;
	field_bdc = 0;
	monst_type = 6;
}

class_12a088::~class_12a088()
{
}

void class_12a088::destroy()
{
	if (field_ee0) {
		field_ee0->sub_39bd0(this);
	}
	class_12b838::destroy();
}

void class_12a088::vf_151()
{
	if (!field_ee7) {
		class_12b838::vf_151();
	}
}

void class_12a088::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	class_12b838::vf_102(a1, a2, a3, a4, a5);
}
