// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>
#include "game/api.h"
#include "game/gen/ui_window_e.h"
#include <stddef.h>


evalue_def_t ui_button_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x248, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s_pml = { &ui_button_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x249, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s2_pml = { &ui_button_e::evd_s_pml, "s2_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x24a, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_d_pml = { &ui_button_e::evd_s2_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x24b, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_p_pml = { &ui_button_e::evd_d_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x24c, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_commands = { &ui_button_e::evd_p_pml, "commands", 0, "", ET_STRING, 0x0, 4, 16, 0x1f8, -1, 0x250, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_type = { &ui_button_e::evd_commands, "type", 0, "", ET_STRING, 0x0, 16, -1, offsetof(ui_button_e, type), -1, -1, 0, ME_STRING, 0 };

ui_button_e::ui_button_e()
{
	field_258 = 0;
	n_pml_flags = 0;
	s_pml_flags = 0;
	s2_pml_flags = 0;
	d_pml_flags = 0;
	p_pml_flags = 0;
	type[0] = 0;
	commands_count = 0;
	field_254 = false;
	field_304 = false;
	for (int i = 0; i < 5; i++) {
		cached[i] = false;
	}
	type_user |= 2;
}

ui_button_e::~ui_button_e()
{
}

void ui_button_e::init()
{
	ui_view_e::init();
	if (!_stricmp(type, "check")) {
		field_258 = 1;
	} else {
		if (!_stricmp(type, "radio")) {
			field_258 = 2;
		}
	}
}

void ui_button_e::handler()
{
	ui_view_e::handler();
	if ((n_pml_flags & 4) || (s_pml_flags & 4) || (s2_pml_flags & 4) || (p_pml_flags & 4) || (d_pml_flags & 4)) {
		n_pml_flags &= ~4;
		s_pml_flags &= ~4;
		s2_pml_flags &= ~4;
		p_pml_flags &= ~4;
		d_pml_flags &= ~4;
		vf_83(0x10);
	}
}

void ui_button_e::vf_78(int a1)
{
	ui_view_e::vf_78(a1);
	if (window && window->field_20c) {
		return;
	}
	if (!sub_114eb0()) {
		return;
	}
	if (field_258 == 1) {
		if (ui_get_ctrlcallback()((void *)a1) & 1) {
			vf_86();
			*(int *)a1 = 0;
		}
	} else if (field_258 == 2) {
		if (ui_get_ctrlcallback()((void *)a1) & 1) {
			vf_86();
			*(int *)a1 = 0;
		}
	} else if (field_258 == 0) {
		if (ui_get_ctrlcallback()((void *)a1) & 1) {
			vf_85(true);
			*(int *)a1 = 0;
		}
		if (ui_get_ctrlcallback()((void *)a1) & 2) {
			vf_86();
			*(int *)a1 = 0;
		}
	}
}

bool ui_button_e::vf_84()
{
	return field_254;
}

bool ui_button_e::vf_85(bool on)
{
	bool old = field_254;
	field_254 = on;
	if (field_258 == 2 && owner && on) {
		for (entity_base_t *e = owner->child_list; e; e = e->next_in_context) {
			if (e != this && (e->type_user & 2)) {
				((ui_button_e *)e)->vf_85(false);
			}
		}
	}
	return old;
}

bool ui_button_e::vf_80(ui_view_e *view, int message, void *a3, void *a4)
{
	if (message == 1 && !field_258) {
		vf_85(0);
	}
	return ui_view_e::vf_80(view, message, a3, a4);
}

void ui_button_e::vf_87(int index, const char *command)
{
	if (index < 0) {
		for (int i = 0; i < 16; i++) {
			commands[i].set("");
		}
	} else {
		evd_commands.set(this, &evd_commands, index % 16, command);
	}
}

void ui_button_e::vf_86()
{
	if (field_258 == 1) {
		vf_85(!vf_84());
	} else if (field_258 == 2) {
		vf_85(true);
	} else {
		vf_85(false);
	}
	vf_80(this, 5, 0, 0);
	for (int i = 0; !(window && window->field_20c) && i < 16 && commands[i].get_text()[0]; i++) {
		vf_72(commands[i].get_text());
	}
}

void ui_button_e::vf_83(char flags)
{
	if (flags & 0x1d) {
		field_304 = false;
	}
	if (flags & 0x11) {
		for (int i = 0; i < 5; i++) {
			cached[i] = false;
		}
	}
	ui_view_e::vf_83(flags);
}
