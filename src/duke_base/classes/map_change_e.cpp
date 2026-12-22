// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/map_change_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_map_change = "map_change";

static const char *enum_change_type[] = { "Keep Loaded", (const char *)0, "Release Me", (const char *)1, "Release All", (const char *)2, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "Instant", (const char *)2, 0 };
static bool def_loading_message = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_change_type = 0;
static int def_fade_style = 0;

evalue_def_t map_change_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t map_change_e::evd_target_map = { &map_change_e::evd_rotation, "target_map", 0, "", ET_STRING, 0x0, 64, -1, offsetof(map_change_e, target_map), -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_target_dest = { &map_change_e::evd_target_map, "target_dest", 0, "", ET_STRING, 0x0, 64, -1, offsetof(map_change_e, target_dest), -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_change_type = { &map_change_e::evd_target_dest, "change_type", 0, &def_change_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(map_change_e, change_type), -1, -1, 0, ME_INT, (void *)enum_change_type };
evalue_def_t map_change_e::evd_fade_style = { &map_change_e::evd_change_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, offsetof(map_change_e, fade_style), -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t map_change_e::evd_loading_message = { &map_change_e::evd_fade_style, "loading_message", 0, &def_loading_message, ET_BOOL, 0x0, 1, -1, offsetof(map_change_e, loading_message), -1, -1, 0, ME_BOOL, 0 };

map_change_e::map_change_e()
{
	type_user |= 16;
	target_map[0] = 0;
	target_dest[0] = 0;
	change_type = def_change_type;
	fade_style = def_fade_style;
	loading_message = def_loading_message;
	field_c58 = false;
	field_c60 = 0;
	field_c64 = 0;
	field_c68 = 0;
	field_c5c = 0;
	field_c54 = 0;
	force_change.assign(PA_input);
	force_change.set_type(PT_logical);
	regp(&force_change, "force_change");
	field_c50 = 0;
	class_138a88::vf_112();
}

map_change_e::~map_change_e()
{
}
