// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_gibs_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_gibs = "actor_gibs";

static bool def_start_active = true;
static bool def_puss = false;

evalue_def_t actor_gibs_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_gibs_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_gibs_e::evd_puss = { &actor_gibs_e::evd_start_active, "puss", 0, &def_puss, ET_BOOL, 0x0, 1, -1, offsetof(actor_gibs_e, puss), -1, -1, 0, ME_BOOL, 0 };

void actor_gibs_e::sub_6b5c0(const char *a1)
{
	if (!_stricmp("chunks", a1)) {
		field_f3c = 1;
	} else {
		if (!_stricmp("duke", a1)) {
			field_f3c = 2;
		}
	}
}
