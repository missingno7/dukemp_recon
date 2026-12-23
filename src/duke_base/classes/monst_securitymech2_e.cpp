// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_securitymech2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_securitymech2 = "monst_securitymech2";

void monst_securitymech2_e::init()
{
	class_12b4d8::init();
	field_f14 = 2;
	burst_delay = 0.05f;
	shots = 3;
}

void monst_securitymech2_e::vf_186()
{
	class_12b4d8::vf_186();
	shots--;
	if (shots > 0) {
		flags.idle_pending = true;
		idle_time = (float)server->loc_time + burst_delay;
		advance_state = 0;
		advance_time = 0.0f;
	} else {
		shots = 3;
		flags.idle_pending = false;
		idle_time = 0.0f;
	}
}

void monst_securitymech2_e::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &shots, 4);
	class_12b4d8::store_user_state(a1);
}

void monst_securitymech2_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &shots, 4);
	class_12b4d8::restore_user_state(a1);
}
