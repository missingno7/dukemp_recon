// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_area_teleport = "area_teleport";

static const char *enum_effect_type[] = { "Normal", (const char *)0, "None", (const char *)1, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "None", (const char *)2, 0 };
static bool def_start_on = true;
static int def_effect_type = 1;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static float def_delay = 0.0f;
static int def_fade_style = 0;

evalue_def_t area_teleport_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_teleport_e::evd_target = { &area_teleport_e::evd_rotation, "target", 0, "", ET_STRING, 0x0, 32, -1, offsetof(area_teleport_e, target), -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_teleport_e::evd_start_on = { &area_teleport_e::evd_target, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(area_teleport_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_teleport_e::evd_effect_type = { &area_teleport_e::evd_start_on, "effect_type", 0, &def_effect_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, effect_type), -1, -1, 0, ME_INT, (void *)enum_effect_type };
evalue_def_t area_teleport_e::evd_fade_style = { &area_teleport_e::evd_effect_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, fade_style), -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t area_teleport_e::evd_delay = { &area_teleport_e::evd_fade_style, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(area_teleport_e, delay), -1, -1, 0, ME_REAL, 0 };

void area_teleport_e::destroy()
{
	entity_t::destroy();
}
