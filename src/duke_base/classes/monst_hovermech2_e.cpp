// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_hovermech2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_hovermech2 = "monst_hovermech2";

void monst_hovermech2_e::init()
{
	class_129970::init();
	click_delay = 3.5f;
	height_factor = 0.65f;
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_laser_bolt.sc", "laser-bolt"));
}
