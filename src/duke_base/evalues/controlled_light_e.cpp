// Property records of controlled_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class controlled_light_e : public light_e { public: static evalue_def_t evd_start_on; };

static const bool def_start_on = true;

evalue_def_t controlled_light_e::evd_start_on = { light_e::last_evalue_def(), "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xa80, -1, -1, 0, ME_BOOL, 0 };
