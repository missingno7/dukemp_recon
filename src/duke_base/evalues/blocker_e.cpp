// Property records of blocker_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class blocker_e : public class_145ea0 { public: static evalue_def_t evd_invisible, evd_creatures_only, evd_player_only, evd_start_active; };

static const bool def_invisible = true;
static const bool def_start_active = true;
static const bool def_creatures_only = false;
static const bool def_player_only = false;

evalue_def_t blocker_e::evd_invisible = { class_145ea0::last_evalue_def(), "invisible", 0, &def_invisible, ET_BOOL, 0x0, 1, -1, 0xb09, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_creatures_only = { &blocker_e::evd_invisible, "creatures_only", 0, &def_creatures_only, ET_BOOL, 0x0, 1, -1, 0xb0a, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_player_only = { &blocker_e::evd_creatures_only, "player_only", 0, &def_player_only, ET_BOOL, 0x0, 1, -1, 0xb0b, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_start_active = { &blocker_e::evd_player_only, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb08, -1, -1, 0, ME_BOOL, 0 };
