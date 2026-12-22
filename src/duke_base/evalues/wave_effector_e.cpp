// Property records of wave_effector_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class wave_effector_e : public class_145ea0 { public: static evalue_def_t evd_wave_amplitude, evd_wave_frequency, evd_wave_length, evd_wave_phase, evd_axis, evd_outside_lit; };

static const bool def_outside_lit = true;
static const char *enum_axis[] = { "x axis", (const char *)0, "y axis", (const char *)1, "z axis", (const char *)2, 0 };
static float def_wave_amplitude = 5.0f;
static float def_wave_frequency = 3.0f;
static float def_wave_length = 30.0f;
static int def_axis = 1;
static float def_wave_phase = 0.0f;

evalue_def_t wave_effector_e::evd_wave_amplitude = { class_145ea0::last_evalue_def(), "wave_amplitude", 0, &def_wave_amplitude, ET_REAL, 0x2, 4, 2, 0xb08, -1, 0xb0c, 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_frequency = { &wave_effector_e::evd_wave_amplitude, "wave_frequency", 0, &def_wave_frequency, ET_REAL, 0x2, 4, 2, 0xb10, -1, 0xb14, 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_length = { &wave_effector_e::evd_wave_frequency, "wave_length", 0, &def_wave_length, ET_REAL, 0x2, 4, 2, 0xb18, -1, 0xb1c, 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_phase = { &wave_effector_e::evd_wave_length, "wave_phase", 0, &def_wave_phase, ET_REAL, 0x2, 4, 2, 0xb20, -1, 0xb24, 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_axis = { &wave_effector_e::evd_wave_phase, "axis", 0, &def_axis, ET_ENUM, 0x2, sizeof(int), 2, 0xb28, -1, 0xb2c, 0, ME_INT, (void *)enum_axis };
evalue_def_t wave_effector_e::evd_outside_lit = { &wave_effector_e::evd_axis, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
