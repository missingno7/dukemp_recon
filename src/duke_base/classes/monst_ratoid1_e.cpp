// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_ratoid1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_ratoid1 = "monst_ratoid1";

void monst_ratoid1_e::vf_214()
{
	srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
}
