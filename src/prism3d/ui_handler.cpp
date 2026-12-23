// Handler of a user interface window: the part that the program itself has. File name: ours.
#include "prism3d/ui.h"

void ui_handler_e::set_window(ui_window_e *w)
{
	if (window) {
		window->refs--;
		window = 0;
	}
	if (w) {
		window = w;
		window->refs++;
	}
}
