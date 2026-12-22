// Property records of bobber_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class bobber_e : public class_145ea0 { public: static evalue_def_t evd_frequency, evd_amplitude, evd_phase, evd_start_active, evd_outside_lit; };

static const float def_frequency = 1.0f;
static const float def_amplitude = 10.0f;
static const float def_phase = 0.0f;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t bobber_e::evd_frequency = { class_145ea0::last_evalue_def(), "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, 0xb20, -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_amplitude = { &bobber_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, 0xb24, -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_phase = { &bobber_e::evd_amplitude, "phase", 0, &def_phase, ET_REAL, 0x0, 4, -1, 0xb28, -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_start_active = { &bobber_e::evd_phase, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb2c, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t bobber_e::evd_outside_lit = { &bobber_e::evd_start_active, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
