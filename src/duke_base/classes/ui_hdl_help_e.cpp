// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/game_module_t.h"

bool ui_hdl_help_e::vf_64(int id, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_64(id, message, a3, a4);
	if (message == 5) {
		if (id == 2) {
			sub_a0eb0(-1, 0);
			return false;
		} else {
			if (id == 3) {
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
