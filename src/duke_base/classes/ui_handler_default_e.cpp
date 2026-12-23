// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_handler_default_e.h"
#include "p3/p3_system.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

const char *classname_ui_handler_default = "ui_handler_default";

ui_handler_default_e::ui_handler_default_e()
{
	field_fc = 0;
	field_100 = 0;
	field_104 = 0;
	clock = 0;
	tooltip_view = -1;
}

void ui_handler_default_e::handler()
{
	float tdelta = (float)get_tdelta();
	ui_handler_e::handler();
	clock += tdelta;
	if (tooltip_view >= 0 && clock - tooltip_time >= 1.0f) {
		ui_view_e *view = window->vf_74(tooltip_view);
		if (view && view->tooltip[0]) {
			char text[128];
			v_snprintf(text, sizeof(text), "<CENTER><FONT FACE=arial.font XSCALE=0.55 YSCALE=0.55 SPACING=1.5 TYPE=5>\\0%s</FONT></CENTER>", view->tooltip);
			text[sizeof(text) - 1] = 0;
			entity_base_t *tip = (entity_base_t *)ui_pget(1);
			if (tip) {
				tip->set_value("pml", text);
			}
		}
	}
}

void ui_handler_default_e::vf_70()
{
	ui_handler_e::init();
	game_module->field_85 = vf_75();
}

void ui_handler_default_e::vf_71()
{
	tooltip_view = -1;
	entity_base_t *tip = (entity_base_t *)ui_pget(1);
	if (tip) {
		tip->set_value("pml", "");
	}
}

bool ui_handler_default_e::vf_65(ui_view_e *view, int message, void *a3, void *a4)
{
	ui_handler_e::vf_65(view, message, a3, a4);
	if (view && view->id > 0 && message == 56 && field_f8 && (view->type_user & 0x26)) {
		snd_play(field_f8);
	}
	return false;
}

bool ui_handler_default_e::vf_64(int id, int message, void *a3, void *a4)
{
	if (message == 0) {
		tooltip_view = id;
		tooltip_time = clock;
		return false;
	}
	if (message == 1 || message == 5) {
		tooltip_view = -1;
		entity_base_t *tip = (entity_base_t *)ui_pget(1);
		if (tip) {
			tip->set_value("pml", "");
		}
	}
	if (message == 5) {
		bool silent = false;
		bool accept = false;
		bool refuse = false;
		unsigned int i;
		for (i = 0; i < field_fc; i++) {
			if (field_108[i] == id) {
				silent = true;
				break;
			}
		}
		for (i = 0; i < field_100; i++) {
			if (field_148[i] == id) {
				accept = true;
				break;
			}
		}
		for (i = 0; i < field_104; i++) {
			if (field_188[i] == id) {
				refuse = true;
				break;
			}
		}
		if (!silent && field_f4) {
			snd_play(field_f4);
		}
		if (accept && field_f0) {
			snd_play(field_f0);
		}
		if (refuse && field_ec) {
			snd_play(field_ec);
		}
	}
	return false;
}

void ui_handler_default_e::vf_68()
{
	field_ec = snd_new("sounds/ui/int_nono.ogg", 0, (entity_proc_t *)-1);
	field_f0 = snd_new("sounds/ui/int_accept.ogg", 0, (entity_proc_t *)-1);
	field_f4 = snd_new("sounds/ui/int_click.ogg", 0, (entity_proc_t *)-1);
	field_f8 = snd_new("sounds/ui/int_mouseover.ogg", 0, (entity_proc_t *)-1);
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
