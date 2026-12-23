// Names: see the header.
#include <stddef.h>
#include "game/ui_event.h"
#include "game/gen/ui_menuitem_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include "game/ui_draw.h"
#include "p3/p3_system.h"
#include "p3/p3_containers.h"
#include <string.h>
#include "game/api.h"
#include "game/gen/ui_window_e.h"


evalue_def_t ui_menuitem_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_menuitem_e, n_pml), offsetof(ui_menuitem_e, n_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_s_pml = { &ui_menuitem_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_menuitem_e, s_pml), offsetof(ui_menuitem_e, s_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_d_pml = { &ui_menuitem_e::evd_s_pml, "d_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_menuitem_e, d_pml), offsetof(ui_menuitem_e, d_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_text = { &ui_menuitem_e::evd_d_pml, "text", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_menuitem_e, text), offsetof(ui_menuitem_e, text_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_commands = { &ui_menuitem_e::evd_text, "commands", 0, "", ET_STRING, 0x0, sizeof(dstring_t), 16, offsetof(ui_menuitem_e, commands), -1, offsetof(ui_menuitem_e, commands_count), 0, ME_DSTRING, 0 };

ui_menuitem_e::ui_menuitem_e()
{
	n_pml_flags = 0;
	s_pml_flags = 0;
	d_pml_flags = 0;
	text_flags = 0;
	commands_count = 0;
	field_23c = false;
	for (int i = 0; i < 3; i++) {
		cached[i] = false;
	}
	type_user |= 4;
	select_mode |= 4;
}

evalue_def_t *ui_menuitem_e::get_evalue_root()
{
	return &evd_commands;
}

const char *ui_menuitem_e::get_classname()
{
	return "ui_menuitem";
}

ui_menuitem_e::~ui_menuitem_e()
{
}

void ui_menuitem_e::vf_70()
{
	ui_view_e::vf_70();
	if (!(window && window->field_20c) && !field_23c && !area_set) {
		ui_set_pml_ref(this);
		pml_set_bounds(&screen_coords);
		char line[1024];
		v_snprintf(line, sizeof(line), s_pml.get_text(), text.get_text());
		line[sizeof(line) - 1] = 0;
		rect_t bounds;
		pml_get_bounds(line, &bounds);
		v_snprintf(line, sizeof(line), n_pml.get_text(), text.get_text());
		line[sizeof(line) - 1] = 0;
		rect_t other;
		pml_get_bounds(line, &other);
		bounds.unite(&other);
		screen_area = bounds;
		area.l = csystem_width(screen_area.l - screen_coords.l) + coords.l;
		area.r = csystem_width((float)screen_area.width()) + area.l;
		area.b = csystem_height(screen_area.b - screen_coords.b) + coords.b;
		area.t = csystem_height((float)screen_area.height()) + area.b;
		field_23c = true;
	}
	if (!is_visible()) {
		return;
	}
	if (dynamic_csystem || !(cached[0] && cached[1] && cached[2])) {
		ui_set_pml_ref(this);
		char line[1024];
		if (dynamic_csystem || !cached[0]) {
			pml_set_bounds(&screen_coords);
			v_snprintf0(line, sizeof(line), n_pml.get_text(), text.get_text());
			pml_render(line);
			pml_buffer_get(&buffers[0]);
			cached[0] = true;
		}
		if (dynamic_csystem || !cached[1]) {
			pml_set_bounds(&screen_coords);
			v_snprintf0(line, sizeof(line), s_pml.get_text(), text.get_text());
			pml_render(line);
			pml_buffer_get(&buffers[1]);
			cached[1] = true;
		}
		if (dynamic_csystem || !cached[2]) {
			pml_set_bounds(&screen_coords);
			v_snprintf0(line, sizeof(line), d_pml.get_text(), text.get_text());
			pml_render(line);
			pml_buffer_get(&buffers[2]);
			cached[2] = true;
		}
	}
	if (is_enabled()) {
		if (is_selected()) {
			pml_buffer_flush(&buffers[1], 0, 0);
		} else {
			pml_buffer_flush(&buffers[0], 0, 0);
		}
	} else {
		pml_buffer_flush(&buffers[2], 0, 0);
	}
}

void ui_menuitem_e::handler()
{
	ui_view_e::handler();
	if ((text_flags & 4) || (n_pml_flags & 4) || (s_pml_flags & 4) || (d_pml_flags & 4)) {
		text_flags &= ~4;
		n_pml_flags &= ~4;
		s_pml_flags &= ~4;
		d_pml_flags &= ~4;
		vf_83(0x10);
	}
}

void ui_menuitem_e::vf_78(ui_event_t *event)
{
	ui_view_e::vf_78(event);
	if (window && window->field_20c) {
		return;
	}
	if (is_selected() && (ui_get_ctrlcallback()(event) & 1)) {
		vf_85();
		event->type = UIE_NONE;
	}
}

void ui_menuitem_e::vf_84(int index, const char *command)
{
	if (index < 0) {
		for (int i = 0; i < 16; i++) {
			commands[i].set("");
		}
	} else {
		evd_commands.set(this, &evd_commands, index % 16, command);
	}
}

bool ui_menuitem_e::vf_72(const char *command)
{
	bool handled = ui_view_e::vf_72(command);
	if (handled) {
		return handled;
	}
	arg_t args;
	args.separate(command, ' ', -1, true, false);
	if ((args.argc == 3 || args.argc == 4) && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "set_cmd")) {
		vf_84(v_atoi(args.argv[2]), args.argv[3]);
		return true;
	}
	if (args.argc == 2 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "press")) {
		vf_85();
		return true;
	}
	return false;
}

void ui_menuitem_e::vf_85()
{
	vf_80(this, 5, 0, 0);
	for (int i = 0; !window->field_20c && i < 16 && commands[i].get_text()[0]; i++) {
		vf_72(commands[i].get_text());
	}
}

void ui_menuitem_e::vf_83(int flags)
{
	if (flags & 0x1d) {
		field_23c = false;
	}
	if (flags & 0x11) {
		for (int i = 0; i < 3; i++) {
			cached[i] = false;
		}
	}
	ui_view_e::vf_83(flags);
}
