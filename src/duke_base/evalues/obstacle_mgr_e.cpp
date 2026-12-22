// Property records of obstacle_mgr_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class obstacle_mgr_e : public object_e { public: static evalue_def_t evd_interval_min, evd_interval_max, evd_use_next_track, evd_use_track_speed, evd_use_track_orient, evd_track_name; };

static const float def_interval_min = 10.0f;
static const float def_interval_max = 10.0f;
static const bool def_use_next_track = true;
static const bool def_use_track_speed = false;
static const bool def_use_track_orient = false;

evalue_def_t obstacle_mgr_e::evd_interval_min = { object_e::last_evalue_def(), "interval_min", 0, &def_interval_min, ET_REAL, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_interval_max = { &obstacle_mgr_e::evd_interval_min, "interval_max", 0, &def_interval_max, ET_REAL, 0x0, 4, -1, 0xa18, -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_next_track = { &obstacle_mgr_e::evd_interval_max, "use_next_track", 0, &def_use_next_track, ET_BOOL, 0x0, 1, -1, 0xa1c, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_speed = { &obstacle_mgr_e::evd_use_next_track, "use_track_speed", 0, &def_use_track_speed, ET_BOOL, 0x0, 1, -1, 0xa1d, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_orient = { &obstacle_mgr_e::evd_use_track_speed, "use_track_orient", 0, &def_use_track_orient, ET_BOOL, 0x0, 1, -1, 0xa1e, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_track_name = { &obstacle_mgr_e::evd_use_track_orient, "track_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xa1f, -1, -1, 0, ME_STRING, 0 };
