// Property records of ui_window_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_group_e { public: static evalue_def_t evd_clip; static evalue_def_t *last_evalue_def() { return &evd_clip; } };
class ui_window_e : public ui_group_e { public: static evalue_def_t evd_wclass; };


evalue_def_t ui_window_e::evd_wclass = { ui_group_e::last_evalue_def(), "wclass", 0, "", ET_STRING, 0x0, 32, -1, 0x1e8, -1, -1, 0, ME_STRING, 0 };
