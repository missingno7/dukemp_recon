// Property records of ui_text_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_text_e : public ui_view_e { public: static evalue_def_t evd_text; };


evalue_def_t ui_text_e::evd_text = { ui_view_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x1e8, -1, 0, ME_DSTRING, 0 };
