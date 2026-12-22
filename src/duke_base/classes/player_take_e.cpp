// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/player_take_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_player_take = "player_take";

static const char *enum_take[] = { "Weapons & Ammo", (const char *)0, 0 };
static int def_take = 3;

evalue_def_t player_take_e::evd_take = { &object_e::evd_useable, "take", 0, &def_take, ET_ENUM, 0x0, sizeof(int), -1, offsetof(player_take_e, take), -1, -1, 0, ME_INT, (void *)enum_take };

player_take_e::player_take_e()
{
	type |= 0x200000;
	take = def_take;
	trigger.assign(PA_input);
	trigger.set_type(PT_logical);
	regp(&trigger, "trigger");
	triggered.assign(PA_output);
	triggered.set_type(PT_logical);
	regp(&triggered, "triggered");
}

player_take_e::~player_take_e()
{
}
