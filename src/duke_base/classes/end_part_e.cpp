// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/end_part_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_end_part = "end_part";

static const float def_stats_delay = 2.0f;
static const float def_fade_time = 1.0f;

evalue_def_t end_part_e::evd_story_file = { &object_e::evd_useable, "story_file", 0, "", ET_FILE, 0x0, 64, -1, offsetof(end_part_e, story_file), -1, -1, 0, ME_STRING, (void *)".txt|/scripts/story/" };
evalue_def_t end_part_e::evd_stats_delay = { &end_part_e::evd_story_file, "stats_delay", 0, &def_stats_delay, ET_REAL, 0x0, 4, -1, offsetof(end_part_e, stats_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_fade_time = { &end_part_e::evd_stats_delay, "fade_time", 0, &def_fade_time, ET_REAL, 0x0, 4, -1, offsetof(end_part_e, fade_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_background_map = { &end_part_e::evd_fade_time, "background_map", 0, "", ET_STRING, 0x0, 4, -1, offsetof(end_part_e, background_map), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t end_part_e::evd_background_cam = { &end_part_e::evd_background_map, "background_cam", 0, "", ET_STRING, 0x0, 4, -1, offsetof(end_part_e, background_cam), -1, -1, 0, ME_DSTRING, 0 };

end_part_e::~end_part_e()
{
}
