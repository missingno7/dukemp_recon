// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/mover_elect_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_mover_elect = "mover_elect";

static const bool def_outside_lit = true;
static const int def_damage_per_diff = 6;
static bool def_mechnukem = false;

evalue_def_t mover_elect_e::evd_mechnukem = { mover_adv_e::last_evalue_def(), "mechnukem", 0, &def_mechnukem, ET_BOOL, 0x0, 1, -1, offsetof(mover_elect_e, mechnukem), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_outside_lit = { &mover_elect_e::evd_mechnukem, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(mover_elect_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_damage_per_diff = { &mover_elect_e::evd_outside_lit, "damage_per_diff", 0, &def_damage_per_diff, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_elect_e, damage_per_diff), -1, -1, 0, ME_INT, 0 };

mover_elect_e::mover_elect_e()
{
	electrified.assign(PA_input);
	electrified.set_type(PT_logical);
	regp(&electrified, "electrified");
	mechnukem = def_mechnukem;
	damage_per_diff = 6;
	field_1004 = 0;
	field_100c = 0;
	outside_lit = true;
}

mover_elect_e::~mover_elect_e()
{
}

void mover_elect_e::store_user_state(void *a1)
{
	int v1 = 1;
	mover_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &electrified.value, 4);
}

void mover_elect_e::restore_user_state(void *a1)
{
	mover_e::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &electrified.value, 4);
}
