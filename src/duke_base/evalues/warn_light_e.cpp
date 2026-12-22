// Property records of warn_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class warn_light_e : public light_e { public: static evalue_def_t evd_speed, evd_clockwise, evd_start_on, evd_cone_type, evd_rot_axis; };

static const float def_speed = 90.0f;
static const bool def_clockwise = true;
static const bool def_start_on = true;
static const int def_cone_type = 1;
static const int def_rot_axis = 1;
static const char *enum_cone_type[] = { "single cone", (const char *)0, "dual cone", (const char *)1, 0 };
static const char *enum_rot_axis[] = { "X", (const char *)0, "Y", (const char *)1, "Z", (const char *)2, 0 };

evalue_def_t warn_light_e::evd_speed = { light_e::last_evalue_def(), "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0xa8c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t warn_light_e::evd_clockwise = { &warn_light_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, 0xa90, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_start_on = { &warn_light_e::evd_clockwise, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xa98, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_cone_type = { &warn_light_e::evd_start_on, "cone_type", 0, &def_cone_type, ET_ENUM, 0x0, sizeof(int), -1, 0xa9c, -1, -1, 0, ME_INT, (void *)enum_cone_type };
evalue_def_t warn_light_e::evd_rot_axis = { &warn_light_e::evd_cone_type, "rot_axis", 0, &def_rot_axis, ET_ENUM, 0x0, sizeof(int), -1, 0xaa0, -1, -1, 0, ME_INT, (void *)enum_rot_axis };
