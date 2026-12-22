// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/breakable_adv_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_breakable_adv = "breakable_adv";

static const bool def_outside_lit = true;
static const bool def_boss_damage = false;
static const char *enum_damage_type[] = { "Explosive/Melee", (const char *)0, "Any", (const char *)1, 0 };
static bool def_start_active = true;
static bool def_debris = true;
static int def_damage_type = 0;

evalue_def_t breakable_adv_e::evd_start_active = { breakable_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_debris = { &breakable_adv_e::evd_start_active, "debris", 0, &def_debris, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, debris), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_damage_type = { &breakable_adv_e::evd_debris, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(breakable_adv_e, damage_type), -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t breakable_adv_e::evd_outside_lit = { &breakable_adv_e::evd_damage_type, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(breakable_adv_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_boss_damage = { &breakable_adv_e::evd_outside_lit, "boss_damage", 0, &def_boss_damage, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, boss_damage), -1, -1, 0, ME_BOOL, 0 };

breakable_adv_e::~breakable_adv_e()
{
}

void breakable_adv_e::damage(object_e *a1, float a2)
{
	if (active.value) {
		breakable_e::damage(a1, a2);
	}
}
