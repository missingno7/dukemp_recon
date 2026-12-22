// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_handler_default_e.h"
#include "game/gen/game_module_t.h"

const char *classname_ui_handler_default = "ui_handler_default";

ui_handler_default_e::ui_handler_default_e()
{
	field_fc = 0;
	field_100 = 0;
	field_104 = 0;
	field_1d0 = 0;
	field_1c8 = -1;
}

void ui_handler_default_e::vf_70()
{
	ui_handler_e::init();
	game_module->field_85 = vf_75();
}

void ui_handler_default_e::vf_69()
{
	if (field_ec) {
		snd_delete(field_ec);
	}
	if (field_f0) {
		snd_delete(field_f0);
	}
	if (field_f4) {
		snd_delete(field_f4);
	}
	if (field_f8) {
		snd_delete(field_f8);
	}
}

bool ui_handler_default_e::vf_75()
{
	return false;
}
