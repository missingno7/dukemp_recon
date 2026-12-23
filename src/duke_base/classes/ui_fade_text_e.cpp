// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_fade_text_e.h"
#include "game/api.h"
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

ui_fade_text_e::ui_fade_text_e()
{
	time = def_time;
	delay = def_delay;
	move_x = def_move_x;
	move_y = def_move_y;
	scale = def_scale;
	visible = false;
	fade_text[0] = 0;
	font[0] = 0;
	color[0] = 0;
	state_time = 0;
	state = 0;
	type_user |= 0x40000000;
}

ui_fade_text_e::~ui_fade_text_e()
{
}

void ui_fade_text_e::init()
{
	ui_text_e::init();
	start = coords;
}

void ui_fade_text_e::handler()
{
	ui_text_e::handler();
	switch (state) {
	case 2: {
		double t = (sys_get_time() - state_time);
		if (t > time) {
			sub_ab8e0();
		} else {
			t /= time;
			int x = (int)(move_x * t);
			int y = (int)(move_y * t);
			coords.b = start.b + y;
			coords.t = start.t + y;
			coords.r = start.r + x;
			coords.l = start.l + x;
			vf_84((unsigned char)((1.0 - t) * 255.0));
		}
		break;
	}
	case 1: {
		double t = sys_get_time() - state_time;
		if (t > delay) {
			state = 2;
			state_time = sys_get_time();
		}
		break;
	}
	}
}

void ui_fade_text_e::sub_ab8e0()
{
	state = 0;
	visible = false;
}

void ui_fade_text_e::vf_84(unsigned char alpha)
{
	char pml[256];
	sprintf((char *)pml, "<FONT FACE=%s XSCALE=%f YSCALE=%f><COLOR VALUE=%X%s>%s</FONT>", font, scale, scale, alpha, color, fade_text);
	text.set((const char *)pml);
	vf_83(1);
}
