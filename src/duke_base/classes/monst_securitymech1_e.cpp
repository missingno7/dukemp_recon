// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_securitymech1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_securitymech1 = "monst_securitymech1";

void monst_securitymech1_e::init()
{
	class_12b4d8::init();
	field_f14 = 1;
}
