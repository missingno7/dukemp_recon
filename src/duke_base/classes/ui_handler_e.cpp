// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_handler_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"

ui_view_e *ui_handler_e::vf_66(ui_view_e *view)
{
	return 0;
}

ui_view_e *ui_handler_e::vf_67(ui_view_e *view)
{
	return 0;
}

void ui_handler_e::init()
{
}

void ui_handler_e::vf_68()
{
}

void ui_handler_e::vf_69()
{
}

void ui_handler_e::vf_70()
{
}

void ui_handler_e::vf_71()
{
}

void ui_handler_e::vf_72()
{
}

void ui_handler_e::vf_73()
{
}

void ui_handler_e::vf_74()
{
}

bool ui_handler_e::vf_64(int id, int message, void *a3, void *a4)
{
	return false;
}

bool ui_handler_e::vf_65(ui_view_e *view, int message, void *a3, void *a4)
{
	return false;
}

ui_handler_e::ui_handler_e()
{
	window = 0;
}

void ui_handler_e::sig_system()
{
	if (pending_signal == SIG_term && window) {
		window->refs--;
		window = 0;
	}
	entity_t::sig_system();
}

void ui_handler_e::handler()
{
	entity_t::handler();
}

void ui_handler_e::set_window(ui_window_e *a1)
{
	if (window) {
		window->refs--;
		window = 0;
	}
	if (a1) {
		window = a1;
		a1->refs++;
	}
}
