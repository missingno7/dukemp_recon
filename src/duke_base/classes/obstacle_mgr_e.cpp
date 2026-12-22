// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/obstacle_mgr_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_obstacle_mgr = "obstacle_mgr";

static const float def_interval_min = 10.0f;
static const float def_interval_max = 10.0f;
static const bool def_use_next_track = true;
static const bool def_use_track_speed = false;
static const bool def_use_track_orient = false;

evalue_def_t obstacle_mgr_e::evd_interval_min = { &object_e::evd_useable, "interval_min", 0, &def_interval_min, ET_REAL, 0x0, 4, -1, offsetof(obstacle_mgr_e, interval_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_interval_max = { &obstacle_mgr_e::evd_interval_min, "interval_max", 0, &def_interval_max, ET_REAL, 0x0, 4, -1, offsetof(obstacle_mgr_e, interval_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_next_track = { &obstacle_mgr_e::evd_interval_max, "use_next_track", 0, &def_use_next_track, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_next_track), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_speed = { &obstacle_mgr_e::evd_use_next_track, "use_track_speed", 0, &def_use_track_speed, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_track_speed), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_orient = { &obstacle_mgr_e::evd_use_track_speed, "use_track_orient", 0, &def_use_track_orient, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_track_orient), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_track_name = { &obstacle_mgr_e::evd_use_track_orient, "track_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_mgr_e, track_name), -1, -1, 0, ME_STRING, 0 };
