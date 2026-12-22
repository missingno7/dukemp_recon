// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/credits_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_credits = "credits";

static const float def_roll_rate = 1.0f;

evalue_def_t credits_e::evd_roll_rate = { &object_e::evd_useable, "roll_rate", 0, &def_roll_rate, ET_REAL, 0x0, 4, -1, offsetof(credits_e, roll_rate), -1, -1, 0, ME_REAL, 0 };

credits_e::credits_e()
{
	type |= 0x200000;
	execute.assign(PA_input);
	execute.set_type(PT_logical);
	regp(&execute, "execute");
	finished.assign(PA_output);
	finished.set_type(PT_logical);
	regp(&finished, "finished");
	roll_rate = def_roll_rate;
}

credits_e::~credits_e()
{
}
