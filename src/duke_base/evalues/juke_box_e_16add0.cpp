// Property records of juke_box_e_16add0. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class juke_box_e_178668 { public: static evalue_def_t evd_loop_delay; static evalue_def_t *last_evalue_def() { return &evd_loop_delay; } };
class juke_box_e_16add0 : public juke_box_e_178668 { public: static evalue_def_t evd_start_active, evd_start_fresh, evd_fade_in_time, evd_fade_out_time, evd_pausable; };

static const bool def_start_active = true;
static const bool def_start_fresh = false;
static const float def_fade_in_time = 0.0f;
static const float def_fade_out_time = 0.0f;
static const bool def_pausable = false;

evalue_def_t juke_box_e_16add0::evd_start_active = { juke_box_e_178668::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0x4104, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_16add0::evd_start_fresh = { &juke_box_e_16add0::evd_start_active, "start_fresh", 0, &def_start_fresh, ET_BOOL, 0x0, 1, -1, 0x4105, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_16add0::evd_fade_in_time = { &juke_box_e_16add0::evd_start_fresh, "fade_in_time", 0, &def_fade_in_time, ET_REAL, 0x0, 4, -1, 0x4108, -1, -1, 0, ME_REAL, 0 };
evalue_def_t juke_box_e_16add0::evd_fade_out_time = { &juke_box_e_16add0::evd_fade_in_time, "fade_out_time", 0, &def_fade_out_time, ET_REAL, 0x0, 4, -1, 0x410c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t juke_box_e_16add0::evd_pausable = { &juke_box_e_16add0::evd_fade_out_time, "pausable", 0, &def_pausable, ET_BOOL, 0x0, 1, -1, 0x4110, -1, -1, 0, ME_BOOL, 0 };
