// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_roach_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_roach = "monst_roach";

monst_roach_e::monst_roach_e()
{
	field_ef0 = 0;
	field_ef4 = 0;
	field_ef8 = 0;
	flags.bit_14 = true;
	monst_type = 3;
}

monst_roach_e::~monst_roach_e()
{
}

void monst_roach_e::init()
{
	class_12c940::init();
	field_b60 = 0.25f;
	field_ef0 = snd_new("sounds/e03/monst/roachwlk01.ogg", 1, server);
	field_ef4 = snd_new("sounds/e03/monst/roachwlk02.ogg", 1, server);
	field_ef8 = snd_new("sounds/e03/monst/roachwlk03.ogg", 1, server);
	field_efc = 1;
	field_f00 = 0.0f;
}

void monst_roach_e::destroy()
{
	if (field_ef0) {
		snd_delete(field_ef0);
		field_ef0 = 0;
	}
	if (field_ef4) {
		snd_delete(field_ef4);
		field_ef4 = 0;
	}
	if (field_ef8) {
		snd_delete(field_ef8);
		field_ef8 = 0;
	}
	class_12c940::destroy();
}

void monst_roach_e::vf_144()
{
	class_12c940::vf_144();
	mass.coll_matcher.deny_superset(2, 0x10000000, false);
	mass.stop_matcher.deny_superset(2, 0x10000000, false);
}
