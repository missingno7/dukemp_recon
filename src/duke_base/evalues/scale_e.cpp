// Property records of scale_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class scale_e : public entity_t { public: static evalue_def_t evd_input_min, evd_output_min, evd_input_max, evd_output_max, evd_wrap_input; };

static const int def_input_min = 0;
static const int def_output_min = 0;
static const int def_input_max = 0;
static const int def_output_max = 0;
static const bool def_wrap_input = false;

evalue_def_t scale_e::evd_input_min = { entity_t::last_evalue_def(), "input_min", 0, &def_input_min, ET_INT, 0x0, sizeof(int), -1, 0x1b4, -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_output_min = { &scale_e::evd_input_min, "output_min", 0, &def_output_min, ET_INT, 0x0, sizeof(int), -1, 0x1bc, -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_input_max = { &scale_e::evd_output_min, "input_max", 0, &def_input_max, ET_INT, 0x0, sizeof(int), -1, 0x1b8, -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_output_max = { &scale_e::evd_input_max, "output_max", 0, &def_output_max, ET_INT, 0x0, sizeof(int), -1, 0x1c0, -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_wrap_input = { &scale_e::evd_output_max, "wrap_input", 0, &def_wrap_input, ET_BOOL, 0x0, 1, -1, 0x1c4, -1, -1, 0, ME_BOOL, 0 };
