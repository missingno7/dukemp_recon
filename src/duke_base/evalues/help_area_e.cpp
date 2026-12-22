// Property records of help_area_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class help_area_e : public class_1379c8 { public: static evalue_def_t evd_message, evd_hint_level, evd_show_multiple, evd_display_time, evd_pause_game; };

static bool def_show_multiple = true;
static float def_display_time = 2.0f;
static int def_hint_level = 0;
static bool def_pause_game = false;

evalue_def_t help_area_e::evd_message = { class_1379c8::last_evalue_def(), "message", 0, "", ET_STRING, 0x0, 256, -1, 0xaf4, -1, -1, 0, ME_STRING, 0 };
evalue_def_t help_area_e::evd_hint_level = { &help_area_e::evd_message, "hint_level", 0, &def_hint_level, ET_INT, 0x0, sizeof(int), -1, 0xbf4, -1, -1, 0, ME_INT, 0 };
evalue_def_t help_area_e::evd_show_multiple = { &help_area_e::evd_hint_level, "show_multiple", 0, &def_show_multiple, ET_BOOL, 0x0, 1, -1, 0xbfc, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t help_area_e::evd_display_time = { &help_area_e::evd_show_multiple, "display_time", 0, &def_display_time, ET_REAL, 0x0, 4, -1, 0xbf8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t help_area_e::evd_pause_game = { &help_area_e::evd_display_time, "pause_game", 0, &def_pause_game, ET_BOOL, 0x0, 1, -1, 0xbfd, -1, -1, 0, ME_BOOL, 0 };
