// Property records of mover_elect_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class mover_adv_e { public: static evalue_def_t evd_path_struct; static evalue_def_t *last_evalue_def() { return &evd_path_struct; } };
class mover_elect_e : public mover_adv_e { public: static evalue_def_t evd_mechnukem, evd_outside_lit, evd_damage_per_diff; };

static const bool def_outside_lit = true;
static const int def_damage_per_diff = 6;
static bool def_mechnukem = false;

evalue_def_t mover_elect_e::evd_mechnukem = { mover_adv_e::last_evalue_def(), "mechnukem", 0, &def_mechnukem, ET_BOOL, 0x0, 1, -1, 0xf98, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_outside_lit = { &mover_elect_e::evd_mechnukem, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_damage_per_diff = { &mover_elect_e::evd_outside_lit, "damage_per_diff", 0, &def_damage_per_diff, ET_INT, 0x0, sizeof(int), -1, 0xf94, -1, -1, 0, ME_INT, 0 };
