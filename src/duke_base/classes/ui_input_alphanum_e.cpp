// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <ctype.h>
#include "game/ui_event.h"
#include "game/gen/ui_input_alphanum_e.h"
#include "game/gen/game_module_t.h"

void ui_input_alphanum_e::vf_78(ui_event_t *event)
{
	if (event->type == UIE_KEY) {
		if (!event->key.down) {
			key_repeat = false;
			return;
		}
		if (!key_repeat && event->key.code != 0x1c && event->key.code != 0x9c) {
			repeat_event = *event;
			key_repeat = true;
			repeat_time = 0.75;
		}
		switch (event->key.code) {
		case 0x0e:	// backspace
		case 0x0f:	// tab
		case 0x1c:	// return
		case 0x53:	// delete, number block
		case 0x9c:	// enter, number block
		case 0xc7:	// home
		case 0xc8:	// up
		case 0xcb:	// left
		case 0xcd:	// right
		case 0xcf:	// end
		case 0xd0:	// down
		case 0xd2:	// insert
		case 0xd3:	// delete
			ui_inputline_e::vf_78(event);
			break;
		default:
			if (isalnum((char)event->key.ch) || event->key.ch == ' ') {
				ui_inputline_e::vf_78(event);
			} else {
				event->type = UIE_NONE;
			}
			break;
		}
	} else {
		ui_inputline_e::vf_78(event);
	}
}

const char *ui_input_alphanum_e::get_classname()
{
	return "ui_input_alphanum";
}
