// Names: see the header.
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

static const int power_max[10] = { 20, 30, 30 };	// 0x13ad70
static const float default_330 = 0.6f;	// 0x13ad98
static const float berserk_rate = 10.0f;	// 0x13ad9c: of the blinking
static const float blink_rate = 15.0f;	// 0x13ada0
static const float low_ammo = 0.149f;	// 0x13ada4: part of the maximum

static int small_places[] = {	// 0x168ce8: views of the small display: identifier, left edge (-1: unchanged); a single 0 ends it
	301, -1,
	310, -1,
	303, 442,
	304, 350,
	0
};

static int large_ids[] = { 500, 501, 502, 503, 504, 0 };	// 0x168d0c: only in the large display

static const char *power_shaders[3][2] = {	// 0x168d24: on, off
	{ "ui/shd_hud/jetpack.shd", "ui/shd_hud/jetpack_disabled.shd" },
	{ "ui/shd_hud/forcefield.shd", "ui/shd_hud/forcefield_disabled.shd" },
	{ "ui/shd_hud/berserk.shd", "ui/shd_hud/berserk_disabled.shd" }
};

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

void ui_hdl_hud_e::handler()
{
	unsigned int ammo_color = 0xffffffff;
	bool map_info = atoi(cvar_get("g_map_info")->get_value()) != 0;
	player_stats_t *stats = &game_module->state->stats;
	char str[1024] = { 0 };
	char icon[1024] = { 0 };
	bool weapons_changed = false;
	def_pool_t *pool = game_module->sub_e6d10(DEF_PLAYER);
	ui_text_e *view;
	float level;
	const char *shader;
	int width;
	int i;

	ui_window_e *letterbox = ui_wget("system_03", "letterbox", 0);
	if (letterbox) {
		ui_hdl_letterbox_e *letterbox_handler = (ui_hdl_letterbox_e *)letterbox->handler_entity;
		ui_view_e *border = window->vf_74(12345);
		if (border) {
			if (letterbox_handler->state) {
				border->vf_77(false);
			} else {
				border->vf_77(true);
			}
		}
	}
	ui_handler_default_e::handler();
	if (!game_module->get_game()) {
		return;
	}

	i = 0;
	while ((view = (ui_text_e *)window->vf_74(1000 + i++)) != 0) {
		view->vf_77(map_info);
	}

	if (hud && window && hud->changed) {
		if (atoi(hud->value)) {
			sub_a2840(true);
		} else {
			sub_a2840(false);
		}
		for (i = 0; i < 32; i++) {
			view = (ui_text_e *)window->vf_74(300 + i);
			if (view) {
				if (atoi(hud->value) == 1) {
					view->vf_77(true);
					view->coords = frame_places[i];
				} else if (atoi(hud->value) == 2) {
					view->vf_77(false);
					for (int *place = small_places; place[0] > 0; place += 2) {
						if (300 + i == place[0]) {
							if (place[1] >= 0) {
								view->coords.l = (float)place[1];
							}
							view->vf_77(true);
						}
					}
				}
				view->vf_83(1);
			}
		}
		for (int *large = large_ids; *large > 0; large++) {
			view = (ui_text_e *)window->vf_74(*large);
			if (view) {
				if (atoi(hud->value) == 1) {
					view->vf_77(true);
				} else {
					view->vf_77(false);
				}
				view->vf_83(1);
			}
		}
		stats->field_14a = true;
		hud->changed = false;
	}

	if (!stats) {
		return;
	}
	if (game_module->get_game()->field_534 == 0xff) {
		game_module->sub_e8e80((float)server->loc_tdelta);
	}

	if (stats->field_14a) {
		boss_bar = 0;
	} else if (stats->field_14c > 0) {
		boss_bar = V_MIN(1.0f, boss_bar + (float)server->loc_tdelta * 0.75f);
	} else {
		boss_bar = V_MAX(0.0f, boss_bar - (float)server->loc_tdelta * 0.5f);
	}
	if (stats->field_14a || stats->field_14c != shown.field_14c || stats->field_154 != shown.field_154 || boss_bar != shown_boss_bar) {
		ui_view_e *frame = window->vf_74(301);
		if (frame) {
			view = (ui_text_e *)window->vf_74(210);
			if (view) {
				unsigned int color = 0xff0000ff;
				level = V_MAX(0.0f, V_MIN(1.0f, (float)stats->field_154 / stats->field_14c));
				if (level > 0.33333f) {
					color = 0xff00ffff;
				}
				if (level > 0.66667f) {
					color = 0xff00ff00;
				}
				int width = (int)(places[210].r - places[210].l);
				sprintf(str, texts[210].get_text(), color);
				view->text = str;
				if (level > 0.0f) {
					view->vf_77(true);
				} else {
					view->vf_77(false);
				}
				view->coords.r = width * level + view->coords.l;
				view->vf_83(1);
			}
			frame->coords.b = frame_places[1].b * boss_bar;
			frame->coords.t = frame->coords.b - (frame_places[1].b - frame_places[1].t);
			frame->vf_83(1);
			shown_boss_bar = boss_bar;
		}
		view = (ui_text_e *)window->vf_74(209);
		if (view) {
			if (stats->field_150) {
				sprintf(str, texts[209].get_text(), 0xffffffff, stats->field_150);
				view->text = str;
				view->vf_83(1);
				view->vf_77(true);
			} else {
				view->vf_77(false);
			}
		}
		shown.field_14c = stats->field_14c;
		shown.field_154 = stats->field_154;
	}
	view = (ui_text_e *)window->vf_74(310);
	if (view) {
		view->coords.t = frame_places[1].b * boss_bar + frame_places[10].t;
	}

	vptrlist_t::node_t *node = game_module->messages.get_first();
	for (i = 0; i < 4; i++) {
		view = (ui_text_e *)window->vf_74(215 + i);
		if (view) {
			hud_message_t *message = 0;
			if (node) {
				message = (hud_message_t *)vptrlist_t::get_ptr(node);
				node = game_module->messages.get_next(node);
			}
			if (message && !game_module->get_game()->paused) {
				float level = V_MIN(1.0f, message->time < 0.0f ? 1.0f : message->time);
				unsigned int color = sub_a28d0(0x00ffcc99, 0xffffcc99, level);
				sprintf(str, texts[215 + i].get_text(), color, message->text);
				view->text = str;
				view->vf_83(1);
				view->vf_77(true);
			} else {
				view->vf_77(false);
			}
		}
	}

	if (stats->field_14a) {
		view = (ui_text_e *)window->vf_74(70);
		if (view) {
			int episode = 0;
			int part = 0;
			if (game_module->get_game()->world) {
				episode = game_module->sub_e9240(game_module->get_game()->world, &part, 0);
			}
			sprintf(icon, "<COLOR VALUE=%08X>E%dP%d", 0xff5eb6e0, episode + 1, part + 1);
			sprintf(str, texts[70].get_text(), icon);
			view->text = str;
			view->vf_83(1);
		}
	}

	if (stats->field_14a || stats->nukes != shown.nukes) {
		view = (ui_text_e *)window->vf_74(10);
		if (view) {
			unsigned int color = stats->counted_nukes > 0.0f ? 0xff00ff00 : 0xff5eb6e0;
			sprintf(str, texts[10].get_text(), color, (int)stats->nukes);
			view->text = str;
			view->vf_83(1);
		}
		shown.nukes = stats->nukes;
	}

	if (stats->field_14a || stats->bombs != shown.bombs) {
		view = (ui_text_e *)window->vf_74(60);
		if (view) {
			if (stats->bombs > 0.0f) {
				view->vf_77(true);
			} else {
				view->vf_77(false);
			}
		}
		shown.bombs = stats->bombs;
	}

	if (stats->field_14a || stats->keys[0] != shown.keys[0] || stats->keys[1] != shown.keys[1] || stats->keys[2] != shown.keys[2]) {
		const char *key_icons[3] = { "ui/shd_hud/key01.shd", "ui/shd_hud/key02.shd", "ui/shd_hud/key03.shd" };
		int part;
		int key;
		game_module->sub_e9240(game_module->get_game()->world, &part, 0);
		switch (part) {
		case 0:
			key = 1;
			break;
		case 1:
			key = 0;
			break;
		case 2:
			key = 2;
			break;
		}
		view = (ui_text_e *)window->vf_74(65);
		if (view) {
			if (stats->keys[key] > 0) {
				view->vf_77(true);
			} else {
				view->vf_77(false);
			}
			sprintf(str, texts[65].get_text(), key_icons[key]);
			view->text = str;
			view->vf_83(1);
		}
		memcpy(shown.keys, stats->keys, sizeof(shown.keys));
	}

	for (i = 0; i < 8; i++) {
		if (stats->field_14a || stats->have_weapon[i] != shown.have_weapon[i]) {
			weapons_changed = true;
			shown.have_weapon[i] = stats->have_weapon[i];
		}
	}
	if (stats->field_14a || stats->weapon != shown.weapon || stats->power[2] > 0.0f) {
		shown.weapon = stats->weapon;
		shown.field_148 = stats->field_148;
		weapons_changed = true;
		view = (ui_text_e *)window->vf_74(11);
		if (view) {
			def_obj_t *def = pool->find("weap", stats->weapon);
			if (def) {
				v_strncpy(icon, def->get_value("icon", -1), 256);
			}
			unsigned int color = 0xffffffff;
			if (stats->power[2] > 0.0f) {
				float rate = berserk_rate;
				if (stats->power[2] < 3.0f) {
					rate = berserk_rate * 5.0f;
				} else if (stats->power[2] < 10.0f) {
					rate = berserk_rate * 2.0f;
				}
				color = sub_a28d0(0xffffffff, 0xff0000ff, ((float)sin(get_time() * rate) + 1.0f) * 0.5f);
			}
			sprintf(str, texts[11].get_text(), color, icon);
			view->text = str;
			view->vf_83(1);
		}
		if (stats->power[2] > 0.0f) {
			shown.weapon = -1;
		}
	}
	if (weapons_changed) {
		for (i = 0; i < 8; i++) {
			view = (ui_text_e *)window->vf_74(50 + i);
			if (view) {
				unsigned int color;
				bool missing;
				if (stats->have_weapon[i]) {
					color = stats->weapon == i ? 0xffffcc99 : 0xff5eb6e0;
					missing = false;
				} else {
					color = 0x94ffffff;
					missing = true;
				}
				sprintf(str, texts[50 + i].get_text(), missing, color, i + 1);
				view->text = str;
				view->vf_83(1);
			}
		}
	}

	for (i = 0; i < 3; i++) {
		bool missing = false;
		if (stats->field_14a || shown.ammo[i] != stats->ammo[i] || weapons_changed) {
			unsigned int bar_color;
			if (!sub_a2890(i)) {
				bar_color = 0x44ffffff;
				missing = true;
			} else if (weapon_ammo[stats->weapon] == i) {
				ammo_color = 0xffffcc99;
				bar_color = stats->ammo[i] <= low_ammo * stats->max_ammo[i] ? 0x940000ff : 0x94ffcc99;
			} else {
				ammo_color = 0xff5eb6e0;
				bar_color = stats->ammo[i] <= low_ammo * stats->max_ammo[i] ? 0x940000cc : 0x945eb6e0;
			}
			view = (ui_text_e *)window->vf_74(3 + i);
			if (view) {
				sprintf(str, texts[3 + i].get_text(), missing, ammo_color, stats->ammo[i]);
				view->text = str;
				view->vf_83(1);
			}
			view = (ui_text_e *)window->vf_74(6 + i);
			if (view) {
				level = V_MIN(1.0f, stats->ammo[i] / stats->max_ammo[i]);
				if (level == 0.0f) {
					width = 0;
					view->vf_77(false);
				} else {
					width = __min(ammo_width, ((int)(ammo_width * level) + 4) & ~3);
					view->vf_77(true);
				}
				sprintf(str, texts[6 + i].get_text(), bar_color);
				view->text = str;
				view->coords.l = view->coords.r - width;
				view->vf_83(1);
			}
		}
		shown.ammo[i] = stats->ammo[i];
	}

	if (stats->field_14a || stats->health != shown.health || stats->health >= 400) {
		view = (ui_text_e *)window->vf_74(2);
		if (view) {
			unsigned int color;
			if (stats->health <= 25) {
				color = 0xff0000cc;
			} else if (stats->health >= 400) {
				color = sub_a28d0(0xff00ff00, 0xff5eb6e0, ((float)sin(get_time() * blink_rate) + 1.0f) * 0.5f);
			} else {
				color = stats->health >= 250 ? 0xff00ff00 : 0xff5eb6e0;
			}
			sprintf(str, texts[2].get_text(), color, stats->health < 0 ? 0 : stats->health);
			view->text = str;
			view->vf_83(1);
		}
		shown.health = stats->health;
	}

	if (stats->field_14a || stats->power[1] != shown.power[1]) {
		shader = "ui/shd_hud/forcefield.shd";
		unsigned int color;
		if (stats->power[1] > 10.0f) {
			color = 0xff5eb6e0;
		} else if (stats->power[1] <= 0.0f) {
			color = 0xffffffff;
			shader = "ui/shd_hud/forcefield_disabled.shd";
		} else {
			color = sub_a28d0(0xffffffff, 0xff5eb6e0, ((float)sin(get_time() * blink_rate) + 1.0f) * 0.5f);
		}
		view = (ui_text_e *)window->vf_74(15);
		if (view) {
			sprintf(str, texts[15].get_text(), color, shader);
			view->text = str;
			view->vf_83(1);
		}
	}
	if (stats->field_14a || stats->power[0] != shown.power[0]) {
		shader = "ui/shd_hud/jetpack.shd";
		unsigned int color;
		if (stats->power[0] > 10.0f) {
			color = 0xff5eb6e0;
		} else if (stats->power[0] <= 0.0f) {
			color = 0xffffffff;
			shader = "ui/shd_hud/jetpack_disabled.shd";
		} else {
			color = sub_a28d0(0xffffffff, 0xff5eb6e0, ((float)sin(get_time() * blink_rate) + 1.0f) * 0.5f);
		}
		view = (ui_text_e *)window->vf_74(16);
		if (view) {
			sprintf(str, texts[16].get_text(), color, shader);
			view->text = str;
			view->vf_83(1);
		}
	}

	for (i = 0; i < 3; i++) {
		if (stats->field_14a || shown.power[i] != stats->power[i]) {
			shader = power_shaders[i][0];
			unsigned int color = 0xff5eb6e0;
			if (stats->power[i] <= 0.0f) {
				shader = power_shaders[i][1];
				color = 0xffffffff;
			} else if (power_max[i] * 0.33f > stats->power[i]) {
				color = sub_a28d0(0xffffffff, 0xff5eb6e0, ((float)sin(get_time() * blink_rate) + 1.0f) * 0.5f);
			}
			view = (ui_text_e *)window->vf_74(220 + i + 3);
			if (view) {
				sprintf(str, texts[223 + i].get_text(), color, shader);
				view->text = str;
				view->vf_83(1);
			}
			view = (ui_text_e *)window->vf_74(220 + i);
			if (view) {
				level = V_MIN(1.0f, stats->power[i] / power_max[i]);
				if (level == 0.0f) {
					width = 0;
					view->vf_77(false);
				} else {
					width = __min(power_width, ((int)(power_width * level) + 4) & ~3);
					view->vf_77(true);
				}
				sprintf(str, texts[6 + i].get_text(), level > 0.33f ? 0x945eb6e0 : 0x940000cc);
				view->text = str;
				view->coords.r = view->coords.l + width;
				view->vf_83(1);
			}
		}
		shown.power[i] = stats->power[i];
	}
	stats->field_14a = false;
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
