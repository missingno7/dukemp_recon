// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/barrel_e.h"
#include "game/gen/class_134af0.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_barrel = "barrel";

static const char *enum_barrel_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, "Flaming", (const char *)3, 0 };
static int def_barrel_type = 0;

evalue_def_t barrel_e::evd_barrel_type = { class_134af0::last_evalue_def(), "barrel_type", 0, &def_barrel_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(barrel_e, field_bf8), -1, -1, 0, ME_INT, (void *)enum_barrel_type };

barrel_e::barrel_e()
{
	field_bf8 = def_barrel_type;
	field_c84 = 0;
	field_c88 = 0;
	field_c10 = 1;
}

barrel_e::~barrel_e()
{
}

void barrel_e::edit_init()
{
	entity_base_t::edit_init();
	sub_68a50();
	field_bf4 = 0;
}
