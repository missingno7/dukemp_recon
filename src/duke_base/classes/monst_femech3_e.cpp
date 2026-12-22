// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_femech3_e.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femech3 = "monst_femech3";

void monst_femech3_e::vf_125(float a1)
{
	if (field_c04 == 3) {
		class_12b838::vf_125(a1);
	} else {
		sub_90930(a1);
	}
}
