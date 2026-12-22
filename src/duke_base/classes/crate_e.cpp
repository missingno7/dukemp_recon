// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/crate_e.h"
#include "game/gen/class_134af0.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_crate = "crate";

static const char *enum_crate_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, 0 };
static int def_crate_type = 0;

evalue_def_t crate_e::evd_crate_type = { class_134af0::last_evalue_def(), "crate_type", 0, &def_crate_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(crate_e, field_bf8), -1, -1, 0, ME_INT, (void *)enum_crate_type };

crate_e::crate_e()
{
	field_bf8 = def_crate_type;
	field_c10 = 2;
}

crate_e::~crate_e()
{
}

void crate_e::init()
{
	class_134af0::init();
	sub_683d0(get_classname(), field_bf8);
	field_bf4 = 1;
	set_transforms_dirty();
}

void crate_e::vf_144()
{
	if (type == 1) {
		vf_145(-1);
		class_134af0::vf_144();
	} else {
		vf_145(0);
		class_134af0::vf_144();
	}
}

void crate_e::edit_init()
{
	entity_base_t::edit_init();
	sub_68a50();
	field_bf4 = 1;
}
