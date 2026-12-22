// Property records of camera_quake_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1402d0 { public: static evalue_def_t evd_start_active; static evalue_def_t *last_evalue_def() { return &evd_start_active; } };
class camera_quake_e : public class_1402d0 { public: static evalue_def_t evd_intensity, evd_ramp_time; };

static int def_intensity = 50;
static float def_ramp_time = 1.0f;

evalue_def_t camera_quake_e::evd_intensity = { class_1402d0::last_evalue_def(), "intensity", 0, &def_intensity, ET_INT, 0x0, sizeof(int), -1, 0x168, -1, -1, 0, ME_INT, 0 };
evalue_def_t camera_quake_e::evd_ramp_time = { &camera_quake_e::evd_intensity, "ramp_time", 0, &def_ramp_time, ET_REAL, 0x0, 4, -1, 0x16c, -1, -1, 0, ME_REAL, 0 };
