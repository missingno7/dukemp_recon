// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/bobber_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_bobber = "bobber";

static const float def_frequency = 1.0f;
static const float def_amplitude = 10.0f;
static const float def_phase = 0.0f;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t bobber_e::evd_frequency = { class_145ea0::last_evalue_def(), "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_amplitude = { &bobber_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_phase = { &bobber_e::evd_amplitude, "phase", 0, &def_phase, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, phase), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_start_active = { &bobber_e::evd_phase, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(bobber_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t bobber_e::evd_outside_lit = { &bobber_e::evd_start_active, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(bobber_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

bobber_e::~bobber_e()
{
}
