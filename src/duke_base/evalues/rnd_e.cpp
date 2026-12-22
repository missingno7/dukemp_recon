// Property records of rnd_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class rnd_e : public entity_t { public: static evalue_def_t evd_min_range, evd_max_range; };

static const int def_min_range = 0;
static const int def_max_range = 1;

evalue_def_t rnd_e::evd_min_range = { entity_t::last_evalue_def(), "min_range", 0, &def_min_range, ET_INT, 0x0, sizeof(int), -1, 0x1b8, -1, -1, 0, ME_INT, 0 };
evalue_def_t rnd_e::evd_max_range = { &rnd_e::evd_min_range, "max_range", 0, &def_max_range, ET_INT, 0x0, sizeof(int), -1, 0x1bc, -1, -1, 0, ME_INT, 0 };
