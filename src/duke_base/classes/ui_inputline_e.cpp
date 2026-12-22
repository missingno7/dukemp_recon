// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_inputline_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_limit = 255;
static const bool def_keep_input = true;

evalue_def_t ui_inputline_e::evd_style = { ui_view_e::last_evalue_def(), "style", 0, "%s", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, style), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_prompt = { &ui_inputline_e::evd_style, "prompt", 0, "", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, prompt), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_cursor = { &ui_inputline_e::evd_prompt, "cursor", 0, "_", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, cursor), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_limit = { &ui_inputline_e::evd_cursor, "limit", 0, &def_limit, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_inputline_e, limit), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_inputline_e::evd_keep_input = { &ui_inputline_e::evd_limit, "keep_input", 0, &def_keep_input, ET_BOOL, 0x0, 1, -1, offsetof(ui_inputline_e, keep_input), -1, -1, 0, ME_BOOL, 0 };

void ui_inputline_e::init()
{
	ui_view_e::init();
	limit &= 255;
	if (!keep_input) {
		field_1a8 &= -9;
	}
}
