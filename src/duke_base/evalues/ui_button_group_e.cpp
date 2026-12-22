// Property records of ui_button_group_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_group_e { public: static evalue_def_t evd_clip; static evalue_def_t *last_evalue_def() { return &evd_clip; } };
class ui_button_group_e : public ui_group_e { public: static evalue_def_t evd_text; };


evalue_def_t ui_button_group_e::evd_text = { ui_group_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x1ec, -1, 0, ME_DSTRING, 0 };
