// Property records of ui_logview_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_logview_e : public ui_view_e { public: static evalue_def_t evd_offset; };

static const int def_offset = 0;

evalue_def_t ui_logview_e::evd_offset = { ui_view_e::last_evalue_def(), "offset", 0, &def_offset, ET_INT, 0x0, sizeof(int), -1, 0x1e4, -1, -1, 0, ME_INT, 0 };
