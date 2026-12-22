// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_group_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_clip = false;

evalue_def_t ui_group_e::evd_clip = { ui_view_e::last_evalue_def(), "clip", 0, &def_clip, ET_BOOL, 0x0, 1, -1, offsetof(ui_group_e, clip), -1, -1, 0, ME_BOOL, 0 };

bool ui_group_e::vf_87(int a1)
{
	return true;
}
