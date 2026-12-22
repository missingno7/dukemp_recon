// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/game_module_t.h"

bool ui_hdl_help_e::vf_64(int a1, int a2, int a3, int a4)
{
	ui_handler_default_e::vf_64(a1, a2, a3, a4);
	if (a2 == 5) {
		if (a1 == 2) {
			sub_a0eb0(-1, 0);
			return false;
		} else {
			if (a1 == 3) {
				sub_a0eb0(1, 0);
				return false;
			} else {
				return false;
			}
		}
	} else {
		return false;
	}
}
