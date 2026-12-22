// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/game_track_auto_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_game_track_auto = "game_track_auto";

static const char *enum_auto_type[] = { "Normal", (const char *)0, "Force Both", (const char *)1, "Force Forward", (const char *)2, "Force Back", (const char *)3, 0 };
static bool def_hint_arrow = true;
static float def_arrow_dist_start = 110.0f;
static float def_arrow_dist_end = 110.0f;
static int def_auto_type = 0;

evalue_def_t game_track_auto_e::evd_auto_type = { game_track_e::last_evalue_def(), "auto_type", 0, &def_auto_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(game_track_auto_e, auto_type), -1, -1, 0, ME_INT, (void *)enum_auto_type };
evalue_def_t game_track_auto_e::evd_hint_arrow = { &game_track_auto_e::evd_auto_type, "hint_arrow", 0, &def_hint_arrow, ET_BOOL, 0x0, 1, -1, offsetof(game_track_auto_e, hint_arrow), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t game_track_auto_e::evd_arrow_dist_start = { &game_track_auto_e::evd_hint_arrow, "arrow_dist_start", 0, &def_arrow_dist_start, ET_REAL, 0x0, 4, -1, offsetof(game_track_auto_e, arrow_dist_start), -1, -1, 0, ME_REAL, 0 };
evalue_def_t game_track_auto_e::evd_arrow_dist_end = { &game_track_auto_e::evd_arrow_dist_start, "arrow_dist_end", 0, &def_arrow_dist_end, ET_REAL, 0x0, 4, -1, offsetof(game_track_auto_e, arrow_dist_end), -1, -1, 0, ME_REAL, 0 };

game_track_auto_e::game_track_auto_e()
{
	auto_type = def_auto_type;
	hint_arrow = def_hint_arrow;
	arrow_dist_start = def_arrow_dist_start;
	arrow_dist_end = def_arrow_dist_end;
	field_b48 = 0;
}

game_track_auto_e::~game_track_auto_e()
{
}
