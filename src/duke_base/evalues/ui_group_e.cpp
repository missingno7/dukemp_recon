// Property records of ui_group_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_group_e : public ui_view_e { public: static evalue_def_t evd_clip; };

static const bool def_clip = false;

evalue_def_t ui_group_e::evd_clip = { ui_view_e::last_evalue_def(), "clip", 0, &def_clip, ET_BOOL, 0x0, 1, -1, 0x1e4, -1, -1, 0, ME_BOOL, 0 };
