// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/wave_effector_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_wave_effector = "wave_effector";

class class_16f588 { public: static evalue_def_t evd_axis; static evalue_def_t *last_evalue_def() { return &evd_axis; } };
static const bool def_outside_lit = true;

evalue_def_t wave_effector_e::evd_outside_lit = { &class_16f588::evd_axis, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(wave_effector_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
