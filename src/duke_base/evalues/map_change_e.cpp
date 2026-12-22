// Property records of map_change_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class map_change_e : public class_1379c8 { public: static evalue_def_t evd_rotation, evd_target_map, evd_target_dest, evd_change_type, evd_fade_style, evd_loading_message; };

static const char *enum_change_type[] = { "Keep Loaded", (const char *)0, "Release Me", (const char *)1, "Release All", (const char *)2, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "Instant", (const char *)2, 0 };
static bool def_loading_message = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_change_type = 0;
static int def_fade_style = 0;

evalue_def_t map_change_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t map_change_e::evd_target_map = { &map_change_e::evd_rotation, "target_map", 0, "", ET_STRING, 0x0, 64, -1, 0xb5c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_target_dest = { &map_change_e::evd_target_map, "target_dest", 0, "", ET_STRING, 0x0, 64, -1, 0xb9c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_change_type = { &map_change_e::evd_target_dest, "change_type", 0, &def_change_type, ET_ENUM, 0x0, sizeof(int), -1, 0xbdc, -1, -1, 0, ME_INT, (void *)enum_change_type };
evalue_def_t map_change_e::evd_fade_style = { &map_change_e::evd_change_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, 0xbe0, -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t map_change_e::evd_loading_message = { &map_change_e::evd_fade_style, "loading_message", 0, &def_loading_message, ET_BOOL, 0x0, 1, -1, 0xbe4, -1, -1, 0, ME_BOOL, 0 };
