// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_femech3_e.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femech3 = "monst_femech3";

void monst_femech3_e::set_alpha(float a1)
{
	if (death_type == 3) {
		class_12b838::set_alpha(a1);
	} else {
		set_brightness(a1);
	}
}
