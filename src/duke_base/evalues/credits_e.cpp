// Property records of credits_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class credits_e : public object_e { public: static evalue_def_t evd_roll_rate; };

static const float def_roll_rate = 1.0f;

evalue_def_t credits_e::evd_roll_rate = { object_e::last_evalue_def(), "roll_rate", 0, &def_roll_rate, ET_REAL, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_REAL, 0 };
