// Property records of ui_modelview_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_modelview_e : public ui_view_e { public: static evalue_def_t evd_model, evd_skins; };


evalue_def_t ui_modelview_e::evd_model = { ui_view_e::last_evalue_def(), "model", 0, "", ET_PMD, 0x0, 64, -1, 0x1e4, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_modelview_e::evd_skins = { &ui_modelview_e::evd_model, "skins", 0, "", ET_SHADER, 0x0, 64, 10, 0x224, -1, 0x4a4, 0, ME_STRING, 0 };
