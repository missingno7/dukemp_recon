// Property records of plainsound_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class sound_e { public: P3SHARED static evalue_def_t evd_max_dist; static evalue_def_t *last_evalue_def() { return &evd_max_dist; } };
class plainsound_e : public sound_e { public: static evalue_def_t evd_pausable; };

static bool def_pausable = false;

evalue_def_t plainsound_e::evd_pausable = { sound_e::last_evalue_def(), "pausable", 0, &def_pausable, ET_BOOL, 0x0, 1, -1, 0xb54, -1, -1, 0, ME_BOOL, 0 };
