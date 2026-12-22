// Property records of fader_entity_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class fader_entity_e : public class_145ea0 { public: static evalue_def_t evd_fade_time, evd_min_trans, evd_max_trans, evd_start_active, evd_alpha_mask, evd_outside_lit; };

static const float def_fade_time = 1.0f;
static const int def_min_trans = 30;
static const int def_max_trans = 100;
static const bool def_start_active = false;
static const int def_alpha_mask = 0;
static const bool def_outside_lit = true;
static const char *enum_alpha_mask[] = { "A---", (const char *)0, "-RGB", (const char *)1, "ARGB", (const char *)2, 0 };

evalue_def_t fader_entity_e::evd_fade_time = { class_145ea0::last_evalue_def(), "fade_time", 0, &def_fade_time, ET_REAL, 0x0, 4, -1, 0xb08, -1, -1, 0, ME_REAL, 0 };
evalue_def_t fader_entity_e::evd_min_trans = { &fader_entity_e::evd_fade_time, "min_trans", 0, &def_min_trans, ET_INT, 0x0, sizeof(int), -1, 0xb0c, -1, -1, 0, ME_INT, 0 };
evalue_def_t fader_entity_e::evd_max_trans = { &fader_entity_e::evd_min_trans, "max_trans", 0, &def_max_trans, ET_INT, 0x0, sizeof(int), -1, 0xb10, -1, -1, 0, ME_INT, 0 };
evalue_def_t fader_entity_e::evd_start_active = { &fader_entity_e::evd_max_trans, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb14, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t fader_entity_e::evd_alpha_mask = { &fader_entity_e::evd_start_active, "alpha_mask", 0, &def_alpha_mask, ET_ENUM, 0x0, sizeof(int), -1, 0xb18, -1, -1, 0, ME_INT, (void *)enum_alpha_mask };
evalue_def_t fader_entity_e::evd_outside_lit = { &fader_entity_e::evd_alpha_mask, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
