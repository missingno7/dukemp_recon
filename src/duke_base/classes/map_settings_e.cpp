// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_map_settings = "map_settings";

static int def_gravity_scale = 100;
static bool def_recordable = true;
static int def_far_clip = -1;
static int def_episode_type = 0;
static int def_episode_part = 0;

evalue_def_t map_settings_e::evd_episode_type = { &entity_t::evd_run_visible, "episode_type", 0, &def_episode_type, ET_INT, 0x1, sizeof(int), -1, offsetof(map_settings_e, episode_type), -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_episode_part = { &map_settings_e::evd_episode_type, "episode_part", 0, &def_episode_part, ET_INT, 0x1, sizeof(int), -1, offsetof(map_settings_e, episode_part), -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_gravity_scale = { &map_settings_e::evd_episode_part, "gravity_scale", 0, &def_gravity_scale, ET_INT, 0x0, sizeof(int), -1, offsetof(map_settings_e, gravity_scale), -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_recordable = { &map_settings_e::evd_gravity_scale, "recordable", 0, &def_recordable, ET_BOOL, 0x0, 1, -1, offsetof(map_settings_e, recordable), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t map_settings_e::evd_map_info = { &map_settings_e::evd_recordable, "map_info", 0, "", ET_STRING, 0x2, sizeof(dstring_t), 2, offsetof(map_settings_e, map_info), -1, offsetof(map_settings_e, map_info_count), 0, ME_DSTRING, 0 };
evalue_def_t map_settings_e::evd_far_clip = { &map_settings_e::evd_map_info, "far_clip", 0, &def_far_clip, ET_INT, 0x0, sizeof(int), -1, offsetof(map_settings_e, far_clip), -1, -1, 0, ME_INT, 0 };

map_settings_e::map_settings_e()
{
	type |= 0x200000;
	type_user |= 0x40000;
	episode_type = 0;
	episode_part = 0;
	gravity_scale = def_gravity_scale;
	recordable = def_recordable;
	map_info = 0;
	map_info_count = 0;
	far_clip = def_far_clip;
}

map_settings_e::~map_settings_e()
{
	game_module->sub_e6f90(this);
	mem_sys_free(map_info);
}

void map_settings_e::pre_init()
{
	entity_t::pre_init();
	game_module->sub_e6f30(this);
}

void map_settings_e::handler()
{
	entity_t::handler();
}
