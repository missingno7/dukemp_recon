// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/platform_entity_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_platform_entity = "platform_entity";

static const float def_destroy_time = 2.0f;
static const float def_repair_time = 2.0f;
static const int def_fade_to = 0;
static const bool def_drop = true;
static const bool def_disappear = true;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t platform_entity_e::evd_start_active = { class_145ea0::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_destroy_time = { &platform_entity_e::evd_start_active, "destroy_time", 0, &def_destroy_time, ET_REAL, 0x0, 4, -1, offsetof(platform_entity_e, destroy_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_fade_to = { &platform_entity_e::evd_destroy_time, "fade_to", 0, &def_fade_to, ET_INT, 0x0, sizeof(int), -1, offsetof(platform_entity_e, fade_to), -1, -1, 0, ME_INT, 0 };
evalue_def_t platform_entity_e::evd_drop = { &platform_entity_e::evd_fade_to, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, drop_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_disappear = { &platform_entity_e::evd_drop, "disappear", 0, &def_disappear, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, disappear), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_repair_time = { &platform_entity_e::evd_disappear, "repair_time", 0, &def_repair_time, ET_REAL, 0x0, 4, -1, offsetof(platform_entity_e, repair_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_outside_lit = { &platform_entity_e::evd_repair_time, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(platform_entity_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

platform_entity_e::~platform_entity_e()
{
}

void platform_entity_e::destroy()
{
	map_e::destroy();
}

void platform_entity_e::damage(object_e *a1, float a2)
{
	sub_c1870();
}
