// Property records of water_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class water_e : public class_145ea0 { public: static evalue_def_t evd_wave_amplitude, evd_wave_frequency, evd_wave_length, evd_outside_lit; };

static const bool def_outside_lit = true;
static float def_wave_amplitude = 3.0f;
static float def_wave_frequency = 2.0f;
static float def_wave_length = 30.0f;

evalue_def_t water_e::evd_wave_amplitude = { class_145ea0::last_evalue_def(), "wave_amplitude", 0, &def_wave_amplitude, ET_REAL, 0x0, 4, -1, 0xb08, -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_frequency = { &water_e::evd_wave_amplitude, "wave_frequency", 0, &def_wave_frequency, ET_REAL, 0x0, 4, -1, 0xb0c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_length = { &water_e::evd_wave_frequency, "wave_length", 0, &def_wave_length, ET_REAL, 0x0, 4, -1, 0xb10, -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_outside_lit = { &water_e::evd_wave_length, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
