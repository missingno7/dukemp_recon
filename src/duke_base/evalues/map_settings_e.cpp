// Property records of map_settings_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class map_settings_e : public entity_t { public: static evalue_def_t evd_episode_type, evd_episode_part, evd_gravity_scale, evd_recordable, evd_map_info, evd_far_clip; };

static int def_gravity_scale = 100;
static bool def_recordable = true;
static int def_far_clip = -1;
static int def_episode_type = 0;
static int def_episode_part = 0;

evalue_def_t map_settings_e::evd_episode_type = { entity_t::last_evalue_def(), "episode_type", 0, &def_episode_type, ET_INT, 0x1, sizeof(int), -1, 0xe4, -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_episode_part = { &map_settings_e::evd_episode_type, "episode_part", 0, &def_episode_part, ET_INT, 0x1, sizeof(int), -1, 0xe8, -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_gravity_scale = { &map_settings_e::evd_episode_part, "gravity_scale", 0, &def_gravity_scale, ET_INT, 0x0, sizeof(int), -1, 0xec, -1, -1, 0, ME_INT, 0 };
evalue_def_t map_settings_e::evd_recordable = { &map_settings_e::evd_gravity_scale, "recordable", 0, &def_recordable, ET_BOOL, 0x0, 1, -1, 0xf0, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t map_settings_e::evd_map_info = { &map_settings_e::evd_recordable, "map_info", 0, "", ET_STRING, 0x2, 4, 2, 0xf8, -1, 0xfc, 0, ME_DSTRING, 0 };
evalue_def_t map_settings_e::evd_far_clip = { &map_settings_e::evd_map_info, "far_clip", 0, &def_far_clip, ET_INT, 0x0, sizeof(int), -1, 0xf4, -1, -1, 0, ME_INT, 0 };
