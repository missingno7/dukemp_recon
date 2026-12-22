// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/water_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_water = "water";

static const bool def_outside_lit = true;
static float def_wave_amplitude = 3.0f;
static float def_wave_frequency = 2.0f;
static float def_wave_length = 30.0f;

evalue_def_t water_e::evd_wave_amplitude = { class_145ea0::last_evalue_def(), "wave_amplitude", 0, &def_wave_amplitude, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_frequency = { &water_e::evd_wave_amplitude, "wave_frequency", 0, &def_wave_frequency, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_length = { &water_e::evd_wave_frequency, "wave_length", 0, &def_wave_length, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_length), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_outside_lit = { &water_e::evd_wave_length, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(water_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
