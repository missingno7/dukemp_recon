// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_talker_mgr_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_talker_mgr = "monst_talker_mgr";

monst_talker_mgr_e::monst_talker_mgr_e()
{
	type_user |= 0x2000000;
	field_a64 = 0;
	field_a68 = 0;
	field_a6c = 0;
	field_a70 = 0;
}

monst_talker_mgr_e::~monst_talker_mgr_e()
{
	sub_38ae0(0, 1);
}
