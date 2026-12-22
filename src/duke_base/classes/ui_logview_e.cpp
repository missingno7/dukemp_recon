// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_logview_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_offset = 0;

evalue_def_t ui_logview_e::evd_offset = { ui_view_e::last_evalue_def(), "offset", 0, &def_offset, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_logview_e, offset), -1, -1, 0, ME_INT, 0 };
