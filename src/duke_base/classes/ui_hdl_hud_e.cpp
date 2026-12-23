// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/ui_hdl_hud_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_hdl_letterbox_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "game/api.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"

static const float default_330 = 0.6f;	// 0x13ad98

static cvar_t *hud;	// 0x1826b8: 1 large, 2 small

ui_hdl_hud_e::ui_hdl_hud_e()
{
	int i;

	shown.health = -1;
	shown.nukes = -1.0f;
	shown.ammo[0] = -1;
	shown.ammo[1] = -1;
	shown.ammo[2] = -1;
	shown.weapon = -1;
	for (i = 0; i < 3; i++) {
		shown.keys[i] = -1;
	}
	for (i = 0; i < 256; i++) {
		texts[i] = "";
		rect_t *rect = &places[i];
		rect->l = -1.0f;
		rect->r = -1.0f;
		rect->t = -1.0f;
		rect->b = -1.0f;
	}
	for (i = 0; i < 32; i++) {
		rect_t *rect = &frame_places[i];
		rect->l = -1.0f;
		rect->r = -1.0f;
		rect->t = -1.0f;
		rect->b = -1.0f;
	}
	memset(field_193c, 0, sizeof(field_193c));
	for (i = 0; i < 3; i++) {
		field_193c[i].unk_8 = true;
	}
	field_330 = default_330;
	boss_bar = 0;
	shown_boss_bar = 0;
	ammo_width = 0;
	power_width = 0;
}

ui_hdl_hud_e::~ui_hdl_hud_e()
{
}

void ui_hdl_hud_e::vf_70()
{
	ui_handler_default_e::vf_70();
}

void ui_hdl_hud_e::vf_68()
{
	ui_handler_default_e::vf_68();
	hud = cvar_get("g_hud");
	if (hud && window) {
		if (atoi(hud->value)) {
			sub_a2840(true);
		} else {
			sub_a2840(false);
		}
		hud->changed = true;
	}
	if (!texts[1].get_length()) {
		int i;
		for (i = 0; i < 256; i++) {
			ui_text_e *view = (ui_text_e *)window->vf_74(i);
			if (view) {
				texts[i] = view->text;
				places[i] = view->coords;
			}
		}
		for (i = 0; i < 32; i++) {
			ui_view_e *view = window->vf_74(300 + i);
			if (view) {
				frame_places[i] = view->coords;
			}
		}
	}
	ui_view_e *view = window->vf_74(6);
	if (view) {
		ammo_width = (int)view->coords.r - (int)view->coords.l;
	}
	view = window->vf_74(220);
	if (view) {
		power_width = (int)view->coords.r - (int)view->coords.l;
	}
}

void ui_hdl_hud_e::sub_a12e0(const char *text, int line)
{
	char str[1024];
	ui_text_e *view = (ui_text_e *)window->vf_74(1000 + line);
	if (view) {
		sprintf(str, "<RIGHT>%s</RIGHT>", text);
		view->text = str;
		view->vf_83(1);
	}
}

void ui_hdl_hud_e::sub_a1350()
{
	ui_text_e *view;
	int i = 0;
	while ((view = (ui_text_e *)window->vf_74(1000 + i++)) != 0) {
		view->text = "";
		view->vf_83(1);
	}
}

void ui_hdl_hud_e::sub_a2840(bool on)
{
	if (window) {
		ui_view_e *last = window->get_last_child();
		ui_view_e *view = last;
		while (view) {
			view->vf_77(on);
			view = window->get_prev_child(view);
			if (view == last) {
				break;
			}
		}
	}
}

bool ui_hdl_hud_e::sub_a2890(int ammo)
{
	player_stats_t *stats = &game_module->state->stats;
	for (int i = 0; i < 8; i++) {
		if (stats->have_weapon[i] && weapon_ammo[i] == ammo) {
			return true;
		}
	}
	return false;
}

unsigned int ui_hdl_hud_e::sub_a28d0(unsigned int from, unsigned int to, float t)
{
	unsigned int masks[4] = { 0xff000000, 0x00ff0000, 0x0000ff00, 0x000000ff };
	int shifts[4] = { 24, 16, 8, 0 };
	unsigned int color = 0;
	float s = 1.0f - t;

	for (int i = 0; i < 4; i++) {
		color |= (unsigned int)(((from & masks[i]) >> shifts[i]) * s + ((to & masks[i]) >> shifts[i]) * t) << shifts[i];
	}
	return color;
}
