// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_ratoid2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_ratoid2 = "monst_ratoid2";

void monst_ratoid2_e::vf_215()
{
	srv_kill(server, srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade"));
}
