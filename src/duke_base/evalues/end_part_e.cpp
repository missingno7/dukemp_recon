// Property records of end_part_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class end_part_e : public object_e { public: static evalue_def_t evd_story_file, evd_stats_delay, evd_fade_time, evd_background_map, evd_background_cam; };

static const float def_stats_delay = 2.0f;
static const float def_fade_time = 1.0f;

evalue_def_t end_part_e::evd_story_file = { object_e::last_evalue_def(), "story_file", 0, "", ET_FILE, 0x0, 64, -1, 0xa1c, -1, -1, 0, ME_STRING, (void *)".txt|/scripts/story/" };
evalue_def_t end_part_e::evd_stats_delay = { &end_part_e::evd_story_file, "stats_delay", 0, &def_stats_delay, ET_REAL, 0x0, 4, -1, 0xa5c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_fade_time = { &end_part_e::evd_stats_delay, "fade_time", 0, &def_fade_time, ET_REAL, 0x0, 4, -1, 0xa60, -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_background_map = { &end_part_e::evd_fade_time, "background_map", 0, "", ET_STRING, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t end_part_e::evd_background_cam = { &end_part_e::evd_background_map, "background_cam", 0, "", ET_STRING, 0x0, 4, -1, 0xa18, -1, -1, 0, ME_DSTRING, 0 };
