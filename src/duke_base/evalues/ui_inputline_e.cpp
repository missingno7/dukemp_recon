// Property records of ui_inputline_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_inputline_e : public ui_view_e { public: static evalue_def_t evd_style, evd_prompt, evd_cursor, evd_limit, evd_keep_input; };

static const int def_limit = 255;
static const bool def_keep_input = true;

evalue_def_t ui_inputline_e::evd_style = { ui_view_e::last_evalue_def(), "style", 0, "%s", ET_STRING, 0x0, 4, -1, 0x1e4, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_prompt = { &ui_inputline_e::evd_style, "prompt", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_cursor = { &ui_inputline_e::evd_prompt, "cursor", 0, "_", ET_STRING, 0x0, 4, -1, 0x1ec, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_limit = { &ui_inputline_e::evd_cursor, "limit", 0, &def_limit, ET_INT, 0x0, sizeof(int), -1, 0x1f0, -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_inputline_e::evd_keep_input = { &ui_inputline_e::evd_limit, "keep_input", 0, &def_keep_input, ET_BOOL, 0x0, 1, -1, 0x1f4, -1, -1, 0, ME_BOOL, 0 };
