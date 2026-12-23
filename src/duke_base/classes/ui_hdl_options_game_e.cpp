// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_options_game_e.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_slider_e.h"
#include "game/gen/ui_inputline_e.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_options_game_e::handler()
{
	ui_handler_default_e::handler();
}

ui_hdl_options_game_e::ui_hdl_options_game_e()
{
}

ui_hdl_options_game_e::~ui_hdl_options_game_e()
{
}

bool ui_hdl_options_game_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (id == 31) {
		ui_inputline_e *line = (ui_inputline_e *)window->vf_74(31);
		if (line) {
			ui_view_e *button = window->vf_74(30);
			if (button) {
				if (strlen(cvar_get("g_gore_pass")->value) == 0 || !stricmp(line->get_text(), cvar_get("g_gore_pass")->value)) {
					button->set_active(true);
				} else if (!gore) {
					button->set_active(false);
				}
			}
		}
	}
	if ((message == 10 || message == 51 || message == 55) && (id == 10 || id == 20)) {
		set_volumes();
	}
	if (message == 5) {
		switch (id) {
		case 1:
			restore_volumes();
			break;
		case 2:
			accept();
			break;
		case 30:
			gore = !gore;
			update_texts();
			break;
		case 40:
			hints = !hints;
			update_texts();
			break;
		case 50:
			demo = demo == -1 ? 0 : -1;
			update_texts();
			break;
		case 60:
			hud = hud == 1 ? 2 : 1;
			update_texts();
			break;
		case 70:
			zoom_toggle = !zoom_toggle;
			update_texts();
			break;
		case 80:
			autoswitch = !autoswitch;
			update_texts();
			break;
		}
	}
	return false;
}

void ui_hdl_options_game_e::vf_70()
{
	ui_handler_default_e::vf_70();
	ui_slider_e *slider = (ui_slider_e *)window->vf_74(10);
	if (slider) {
		sfx_volume = (float)atof(cvar_get("s_sfx_volume")->get_value());
		int volume = (int)(sfx_volume * 10.0f);
		slider->vf_86(10);
		slider->vf_85(0);
		slider->vf_84(volume);
		slider->vf_83(1);
	}
	slider = (ui_slider_e *)window->vf_74(20);
	if (slider) {
		music_volume = (float)atof(cvar_get("s_music_volume")->get_value());
		int volume = (int)(music_volume * 10.0f);
		slider->vf_86(10);
		slider->vf_85(0);
		slider->vf_84(volume);
		slider->vf_83(1);
	}
	ui_view_e *button = window->vf_74(30);
	if (button) {
		gore = v_atoi(cvar_get("g_gore")->get_value());
		if (!gore && strlen(cvar_get("g_gore_pass")->value)) {
			button->set_active(false);
		}
		ui_inputline_e *line = (ui_inputline_e *)window->vf_74(31);
		if (line) {
			line->set_input("");
			line->set_cursor(0, false);
			line->vf_83(1);
		}
	}
	if (window->vf_74(50)) {
		demo = v_atoi(cvar_get("g_demo")->get_value());
	}
	if (window->vf_74(60)) {
		hud = v_atoi(cvar_get("g_hud")->get_value());
	}
	if (window->vf_74(40)) {
		hints = v_atoi(cvar_get("g_hint_level")->get_value());
	}
	if (window->vf_74(70)) {
		zoom_toggle = v_atoi(cvar_get("g_zoom_type")->get_value());
	}
	if (window->vf_74(80)) {
		autoswitch = v_atoi(cvar_get("g_autoswitch")->get_value());
	}
	update_texts();
}

void ui_hdl_options_game_e::update_texts()
{
	set_text(30, gore, "@@i_on@@", "@@i_off@@");
	set_text(50, demo > -1, "@@i_on@@", "@@i_off@@");
	set_text(60, hud == 1, "@@i_full@@", "@@i_minimal@@");
	set_text(40, hints == 1, "@@i_on@@", "@@i_off@@");
	set_text(70, zoom_toggle, "@@i_toggle@@", "@@i_normal@@");
	set_text(80, autoswitch, "@@i_on@@", "@@i_off@@");
}

void ui_hdl_options_game_e::set_text(int id, int on, const char *on_text, const char *off_text)
{
	char normal[1024], selected[1024], disabled[1024];

	ui_button_e *button = (ui_button_e *)window->vf_74(id);
	if (button) {
		if (on) {
			sprintf(normal, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", on_text);
			sprintf(selected, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", on_text);
			sprintf(disabled, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=2>%s</FONT>", on_text);
		} else {
			sprintf(normal, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", off_text);
			sprintf(selected, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", off_text);
			sprintf(disabled, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=2>%s</FONT>", off_text);
		}
		button->s_pml = normal;
		button->s2_pml = selected;
		button->d_pml = disabled;
		button->vf_83(1);
	}
}

void ui_hdl_options_game_e::set_volumes()
{
	cvar_t *cvar;
	char str[64];

	ui_slider_e *slider = (ui_slider_e *)window->vf_74(10);
	if (slider) {
		sprintf(str, "%f", slider->vf_87() * 0.1f);
		cvar = cvar_get("s_sfx_volume");
		cvar->set(str);
	}
	slider = (ui_slider_e *)window->vf_74(20);
	if (slider) {
		sprintf(str, "%f", slider->vf_87() * 0.1f);
		cvar = cvar_get("s_music_volume");
		cvar->set(str);
	}
	snd_apply();
}

void ui_hdl_options_game_e::accept()
{
	cvar_t *cvar;
	cvar = cvar_get("g_demo");
	cvar->set(demo > -1 ? "0" : "-1");
	cvar = cvar_get("g_hud");
	cvar->set(hud == 1 ? "1" : "2");
	cvar = cvar_get("g_hint_level");
	cvar->set(hints ? "1" : "0");
	cvar = cvar_get("g_zoom_type");
	cvar->set(zoom_toggle ? "1" : "0");
	cvar = cvar_get("g_autoswitch");
	cvar->set(autoswitch ? "1" : "0");
	if (v_atoi(cvar_get("g_gore")->value) != gore) {
		ui_inputline_e *line = (ui_inputline_e *)window->vf_74(31);
		if (!gore && line) {
			cvar_get("g_gore")->set("0");
			cvar_get("g_gore_pass")->set(line->get_text());
		} else if (strlen(cvar_get("g_gore_pass")->value) && !stricmp(line->get_text(), cvar_get("g_gore_pass")->value)) {
			cvar_get("g_gore")->set("1");
			cvar_get("g_gore_pass")->set("");
		} else if (!strlen(cvar_get("g_gore_pass")->value)) {
			cvar_get("g_gore")->set("1");
			cvar_get("g_gore_pass")->set("");
		}
	}
	if (demo == -1 && game_module->game->paused) {
		cmd_execute("exit");
	}
	set_volumes();
}

void ui_hdl_options_game_e::restore_volumes()
{
	cvar_t *cvar;
	char str[64];

	sprintf(str, "%f", sfx_volume);
	cvar = cvar_get("s_sfx_volume");
	cvar->set(str);
	sprintf(str, "%f", music_volume);
	cvar = cvar_get("s_music_volume");
	cvar->set(str);
	snd_apply();
}
