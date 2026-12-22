// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_historyline_e.h"
#include "game/gen/game_module_t.h"

ui_historyline_e::ui_historyline_e()
{
	prompt.set("> ");
	type_user |= 0x1000;
	field_1c5c = 0;
	field_1c58 = 0;
}
