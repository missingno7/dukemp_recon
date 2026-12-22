// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_fade_text_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_time = 2.0f;
static const float def_delay = 0.0f;
static const float def_scale = 1.0f;
static const int def_move_x = 0;
static const int def_move_y = 20;

evalue_def_t ui_fade_text_e::evd_time = { ui_text_e::last_evalue_def(), "time", 0, &def_time, ET_REAL, 0x0, 4, -1, offsetof(ui_fade_text_e, time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ui_fade_text_e::evd_delay = { &ui_fade_text_e::evd_time, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(ui_fade_text_e, delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ui_fade_text_e::evd_move_x = { &ui_fade_text_e::evd_delay, "move_x", 0, &def_move_x, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_fade_text_e, move_x), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_fade_text_e::evd_move_y = { &ui_fade_text_e::evd_move_x, "move_y", 0, &def_move_y, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_fade_text_e, move_y), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_fade_text_e::evd_fade_text = { &ui_fade_text_e::evd_move_y, "fade_text", 0, "", ET_STRING, 0x0, 256, -1, offsetof(ui_fade_text_e, fade_text), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_font = { &ui_fade_text_e::evd_fade_text, "font", 0, "", ET_STRING, 0x0, 64, -1, offsetof(ui_fade_text_e, font), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_color = { &ui_fade_text_e::evd_font, "color", 0, "", ET_STRING, 0x0, 7, -1, offsetof(ui_fade_text_e, color), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_scale = { &ui_fade_text_e::evd_color, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(ui_fade_text_e, scale), -1, -1, 0, ME_REAL, 0 };

ui_fade_text_e::~ui_fade_text_e()
{
}

void ui_fade_text_e::sub_ab8e0()
{
	field_218 = 0;
	field_1e2 = false;
}

void ui_fade_text_e::vf_84(unsigned char a1)
{
	char v1[256];
	sprintf((char *)v1, "<FONT FACE=%s XSCALE=%f YSCALE=%f><COLOR VALUE=%X%s>%s</FONT>", font, scale, scale, a1, color, fade_text);
	text.set((const char *)v1);
	vf_83(1);
}
