// Property records of wave_effector_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_16f588 { public: static evalue_def_t evd_axis; static evalue_def_t *last_evalue_def() { return &evd_axis; } };
class wave_effector_e : public class_16f588 { public: static evalue_def_t evd_outside_lit; };

static const bool def_outside_lit = true;

evalue_def_t wave_effector_e::evd_outside_lit = { &class_16f588::evd_axis, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
