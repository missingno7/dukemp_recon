// Names: see the header.
#include <stddef.h>
#include "game/gen/ui_text_e.h"
#include "game/gen/game_module_t.h"
#include "game/ui_draw.h"


evalue_def_t ui_text_e::evd_text = { ui_view_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_text_e, text), offsetof(ui_text_e, text_flags), -1, 0, ME_DSTRING, 0 };

ui_text_e::ui_text_e()
{
	select_mode = 0;
	text_flags = 0;
	for (int i = 0; i < 1; i++) {
		cached[i] = false;
	}
	type_user |= 0x10;
}

evalue_def_t *ui_text_e::get_evalue_root()
{
	return &evd_text;
}

const char *ui_text_e::get_classname()
{
	return "ui_text";
}

ui_text_e::~ui_text_e()
{
}

void ui_text_e::init()
{
	ui_view_e::init();
}

void ui_text_e::handler()
{
	ui_view_e::handler();
	if (text_flags & 4) {
		text_flags &= ~4;
		vf_83(0x10);
	}
}

void ui_text_e::vf_70()
{
	ui_view_e::vf_70();
	if (is_visible()) {
		if (dynamic_csystem || !cached[0]) {
			ui_set_pml_ref(this);
			pml_set_bounds(&screen_coords);
			pml_render(text.get_text());
			pml_buffer_get(&buffer[0]);
			cached[0] = true;
		}
		pml_buffer_flush(&buffer[0], 0, 0);
	}
}

void ui_text_e::vf_83(int flags)
{
	if (flags & 17) {
		for (int i = 0; i < 1; i++) {
			cached[i] = false;
		}
	}
	ui_view_e::vf_83(flags);
}
