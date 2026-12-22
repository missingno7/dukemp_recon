// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_ratoid3_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_ratoid3 = "monst_ratoid3";

monst_ratoid3_e::monst_ratoid3_e()
{
	field_ee8 = 0;
}

void monst_ratoid3_e::init()
{
	class_12a088::init();
	field_eec = false;
}

void monst_ratoid3_e::destroy()
{
	if (field_ee8) {
		srv_kill(server, field_ee8);
		field_ee8 = 0;
	}
	class_12a088::destroy();
}

void monst_ratoid3_e::c_handler()
{
	class_12a088::c_handler();
}

void monst_ratoid3_e::vf_214()
{
	int v1 = rand();
	if ((v1 & 127) >= 100) {
		srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
	} else {
		if ((v1 & 127) >= 60) {
			srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade");
		} else {
			srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade");
		}
	}
}

void monst_ratoid3_e::vf_215()
{
	srv_kill(server, srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade"));
}

void monst_ratoid3_e::vf_194(bool a1)
{
	class_12b838::vf_194(a1);
	if (flags.gibbed) {
		sub_27d00();
	}
}

void monst_ratoid3_e::set_alpha(float a1)
{
	class_12b838::set_alpha(a1);
	if (death_type != 10 && model_inst) {
		skmod_set_color(model_inst, skmod_get_part_index(model_inst, "pack"), (((((((int)((a1 * 255.0f)) << 8) | (int)((a1 * 255.0f))) << 8) | (int)((a1 * 255.0f))) << 8) | (int)((a1 * 255.0f))));
	}
}

void monst_ratoid3_e::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_eec, 1);
	class_12a088::store_user_state(a1);
}

void monst_ratoid3_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_eec, 1);
	class_12a088::restore_user_state(a1);
}
