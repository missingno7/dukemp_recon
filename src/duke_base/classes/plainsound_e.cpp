// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/plainsound_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_plainsound = "plainsound";

static bool def_pausable = false;

evalue_def_t plainsound_e::evd_pausable = { &sound_e::evd_max_dist, "pausable", 0, &def_pausable, ET_BOOL, 0x0, 1, -1, offsetof(plainsound_e, pausable), -1, -1, 0, ME_BOOL, 0 };

plainsound_e::plainsound_e()
{
	type |= 0x200000;
	pausable = def_pausable;
	volume_ctrl.assign(PA_input);
	volume_ctrl.set_type(PT_analog);
	regp(&volume_ctrl, "volume_ctrl");
}

plainsound_e::~plainsound_e()
{
}
