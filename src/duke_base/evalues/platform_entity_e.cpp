// Property records of platform_entity_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class platform_entity_e : public class_145ea0 { public: static evalue_def_t evd_start_active, evd_destroy_time, evd_fade_to, evd_drop, evd_disappear, evd_repair_time, evd_outside_lit; };

static const float def_destroy_time = 2.0f;
static const float def_repair_time = 2.0f;
static const int def_fade_to = 0;
static const bool def_drop = true;
static const bool def_disappear = true;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t platform_entity_e::evd_start_active = { class_145ea0::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb16, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_destroy_time = { &platform_entity_e::evd_start_active, "destroy_time", 0, &def_destroy_time, ET_REAL, 0x0, 4, -1, 0xb08, -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_fade_to = { &platform_entity_e::evd_destroy_time, "fade_to", 0, &def_fade_to, ET_INT, 0x0, sizeof(int), -1, 0xb10, -1, -1, 0, ME_INT, 0 };
evalue_def_t platform_entity_e::evd_drop = { &platform_entity_e::evd_fade_to, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, 0xb14, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_disappear = { &platform_entity_e::evd_drop, "disappear", 0, &def_disappear, ET_BOOL, 0x0, 1, -1, 0xb15, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_repair_time = { &platform_entity_e::evd_disappear, "repair_time", 0, &def_repair_time, ET_REAL, 0x0, 4, -1, 0xb0c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_outside_lit = { &platform_entity_e::evd_repair_time, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
