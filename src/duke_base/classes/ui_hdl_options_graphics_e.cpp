// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_options_graphics_e.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_slider_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/p3_render.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_options_graphics_e::handler()
{
	ui_handler_default_e::handler();
}

bool graphics_settings_t::read(r_renderer_t *renderer, def_obj_t *def)
{
	char name[256];

	sprintf(name, "%dx%dx%d", def->get_int("res_x", -1), def->get_int("res_y", -1), def->get_int("res_depth", -1));
	set_mode(renderer, name);
	tex_quality = def->get_int("tex_quality", -1);
	tex_detail = def->get_int("tex_detail", -1);
	tex_filter = def->get_int("tex_filter", -1);
	effects = def->get_int("effects", -1);
	return true;
}

void graphics_settings_t::set_mode(r_renderer_t *renderer, const char *name)
{
	if (renderer) {
		r_mode_t *found = rend_eval_modestring(renderer, name);
		if (!found) {
			rend_mode_get(renderer, 0);
			mode = 0;
		} else {
			int count = rend_mode_count(renderer);
			int i;
			for (i = 0; i < count; i++) {
				if (rend_mode_get(renderer, i) == found) {
					break;
				}
			}
			mode = i;
		}
	}
}

bool graphics_settings_t::matches(r_renderer_t *renderer, def_obj_t *def)
{
	bool same = true;

	if (renderer) {
		r_mode_t *current = rend_mode_get(renderer, mode);
		if (current) {
			same &= current->x_res == def->get_int("res_x", -1);
			same &= current->y_res == def->get_int("res_y", -1);
			same &= current->color_bits == def->get_int("res_depth", -1);
		}
	}
	same &= tex_quality == def->get_int("tex_quality", -1);
	same &= tex_detail == def->get_int("tex_detail", -1);
	same &= tex_filter == def->get_int("tex_filter", -1);
	same &= effects == def->get_int("effects", -1);
	return same;
}

ui_hdl_options_graphics_e::ui_hdl_options_graphics_e()
{
	device_index = 0;
	renderer_index = 0;
	device = 0;
	renderer = 0;
	mode_count = 0;
	modes = 0;
}

ui_hdl_options_graphics_e::~ui_hdl_options_graphics_e()
{
	mem_sys_free(modes);
}

void ui_hdl_options_graphics_e::vf_70()
{
	ui_handler_default_e::vf_70();
	read_settings();
}

void ui_hdl_options_graphics_e::update_device()
{
	char name[256], str[256];

	if (device && renderer) {
		update_renderer();
		ui_button_e *button = (ui_button_e *)window->vf_74(4);
		if (button) {
			strcpy(name, device->name);
			strupr(name);
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", name);
			button->s_pml = str;
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", name);
			button->s2_pml = str;
			button->d_pml = str;
			button->vf_83(1);
		}
	}
}

void ui_hdl_options_graphics_e::update_renderer()
{
	char name[256], str[256];

	if (renderer) {
		int i, n;
		int count = rend_mode_count(renderer);
		mem_sys_free(modes);
		mode_count = 0;
		for (i = 0; i < count; i++) {
			if (is_mode_shown(rend_mode_get(renderer, i))) {
				mode_count++;
			}
		}
		int size = mode_count * sizeof(int);
		modes = (int *)mem_sys_alloc(size);
		n = 0;
		for (i = 0; i < count; i++) {
			if (is_mode_shown(rend_mode_get(renderer, i))) {
				modes[n++] = i;
			}
		}
		fullscreen = v_atoi(cvar_get("r_fullscreen")->get_value());
		update_fullscreen();
		ui_button_e *button = (ui_button_e *)window->vf_74(6);
		if (button) {
			strcpy(name, renderer->name);
			strupr(name);
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", name);
			button->s_pml = str;
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", name);
			button->s2_pml = str;
			button->d_pml = str;
			button->vf_83(1);
		}
	}
}

void ui_hdl_options_graphics_e::update_fullscreen()
{
	char normal[256], selected[256];

	ui_button_e *button = (ui_button_e *)window->vf_74(7);
	if (button) {
		button->set_active(true);
		if (!renderer->can_render_windowed) {
			fullscreen = 1;
			button->set_active(false);
		}
		if (!fullscreen) {
			sprintf(normal, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>@@i_off@@</FONT>");
			sprintf(selected, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>@@i_off@@</FONT>");
		} else {
			sprintf(normal, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>@@i_on@@</FONT>");
			sprintf(selected, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>@@i_on@@</FONT>");
		}
		button->s_pml = normal;
		button->s2_pml = selected;
		button->d_pml = selected;
		button->vf_83(1);
	}
}

void ui_hdl_options_graphics_e::update_mode()
{
	char str[256];

	if (renderer) {
		r_mode_t *mode = rend_mode_get(renderer, settings.mode);
		if (mode) {
			ui_button_e *button = (ui_button_e *)window->vf_74(9);
			if (button) {
				sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%dx%dx%d</FONT>", mode->x_res, mode->y_res, mode->color_bits);
				button->s_pml = str;
				sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%dx%dx%d</FONT>", mode->x_res, mode->y_res, mode->color_bits);
				button->s2_pml = str;
				button->d_pml = str;
				button->vf_83(1);
			}
		}
	}
}

void ui_hdl_options_graphics_e::update_tex_quality()
{
	char str[256];

	ui_button_e *button = (ui_button_e *)window->vf_74(11);
	if (button) {
		switch (settings.tex_quality) {
		case 2:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", "@@i_32bit@@");
			break;
		case 1:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", "@@i_16bit@@");
			break;
		case 0:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", "@@i_default@@");
			break;
		}
		button->s_pml = str;
		switch (settings.tex_quality) {
		case 2:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", "@@i_32bit@@");
			break;
		case 1:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", "@@i_16bit@@");
			break;
		case 0:
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", "@@i_default@@");
			break;
		}
		button->s2_pml = str;
		button->d_pml = str;
		button->vf_83(1);
	}
}

void ui_hdl_options_graphics_e::update_tex_filter()
{
	char str[256];

	ui_button_e *button = (ui_button_e *)window->vf_74(15);
	if (button) {
		if (settings.tex_filter != 5) {
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", "@@i_bilinear@@");
			button->s_pml = str;
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", "@@i_bilinear@@");
			button->s2_pml = str;
			button->d_pml = str;
		} else {
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", "@@i_trilinear@@");
			button->s_pml = str;
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", "@@i_trilinear@@");
			button->s2_pml = str;
			button->d_pml = str;
		}
		button->vf_83(1);
	}
}

void ui_hdl_options_graphics_e::update_preset()
{
	char str[1024];
	int i = 0;
	def_pool_t *pool = game_module->sub_e6d10(DEF_GFX_DEFAULTS);
	const char *name = "@@i_custom@@";
	def_obj_t *setting = pool->find("setting", i);

	while (setting) {
		if (settings.matches(renderer, setting)) {
			name = setting->get_value("name", -1);
			break;
		}
		i++;
		setting = pool->find("setting", i);
	}
	if (name) {
		ui_button_e *button = (ui_button_e *)window->vf_74(101);
		if (button) {
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", name);
			button->s_pml = str;
			sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", name);
			button->s2_pml = str;
			button->d_pml = str;
			button->vf_83(1);
		}
	}
}

void ui_hdl_options_graphics_e::next_preset()
{
	int i = 0;
	def_pool_t *pool = game_module->sub_e6d10(DEF_GFX_DEFAULTS);
	ui_button_e *button = (ui_button_e *)window->vf_74(101);

	if (button) {
		settings.read(renderer, pool->find("setting", i));
		def_obj_t *setting = pool->find("setting", i);
		while (setting) {
			if (strstr(button->s_pml.get_text(), setting->get_value("name", -1))) {
				i++;
				setting = pool->find("setting", i);
				if (!setting) {
					setting = pool->find("setting", 0);
				}
				settings.read(renderer, setting);
				break;
			}
			i++;
			setting = pool->find("setting", i);
		}
	}
	update_settings();
}

void ui_hdl_options_graphics_e::update_settings()
{
	ui_slider_e *slider = (ui_slider_e *)window->vf_74(13);
	if (slider) {
		slider->vf_86(2);
		slider->vf_85(0);
		slider->vf_84(settings.tex_detail);
		slider->vf_83(1);
	}
	slider = (ui_slider_e *)window->vf_74(19);
	if (slider) {
		slider->vf_86(2);
		slider->vf_85(0);
		slider->vf_84(settings.effects);
		slider->vf_83(1);
	}
	update_tex_quality();
	update_tex_filter();
	update_mode();
	update_preset();
}

void ui_hdl_options_graphics_e::read_settings()
{
	find_device();
	find_renderer();
	update_device();
	ui_slider_e *slider = (ui_slider_e *)window->vf_74(17);
	if (slider) {
		gamma = (float)atof(cvar_get("r_gamma")->get_value());
		int position = (int)(17.0f - (gamma - 0.3f) * 10.0f);
		slider->vf_86(17);
		slider->vf_85(1);
		slider->vf_84(position);
		slider->set_active(v_atoi(cvar_get("r_fullscreen")->get_value()) != 0);
		if (slider->is_enabled()) {
			slider->background = "<IMG SRC=ui/shd_options/slider_back.shd XSCALE=STRETCH YSCALE=STRETCH>";
		} else {
			slider->background = "<COLOR VALUE=FFA0A0A0><IMG SRC=ui/shd_options/slider_back.shd XSCALE=STRETCH YSCALE=STRETCH>";
		}
		slider->vf_83(1);
	}
	settings.tex_quality = atoi(cvar_get("r_tex_quality")->get_value()) / 16;
	settings.tex_detail = 2 - atoi(cvar_get("r_tex_detail")->get_value());
	settings.effects = atoi(cvar_get("g_effects")->get_value());
	settings.tex_filter = atoi(cvar_get("r_tex_filter")->get_value());
	settings.set_mode(renderer, cvar_get("r_mode")->get_value());
	update_settings();
	update_preset();
}

bool ui_hdl_options_graphics_e::accept()
{
	char str[64];
	cvar_t *cvar;
	ui_slider_e *slider;

	rend_device_count();
	if (device) {
		cvar = cvar_get("r_device");
		if (strcmp(cvar->get_value(), device->ref_name)) {
			cvar->set(device->ref_name);
			rend_restart();
			read_settings();
			return false;
		}
	}
	if (renderer) {
		cvar = cvar_get("r_renderer");
		if (strcmp(cvar->get_value(), renderer->name)) {
			cvar->set(renderer->name);
		}
	}
	if (renderer) {
		r_mode_t *mode = rend_mode_get(renderer, settings.mode);
		if (mode) {
			sprintf(str, "%dx%dx%d", mode->x_res, mode->y_res, mode->color_bits);
			cvar = cvar_get("r_mode");
			if (strcmp(cvar->get_value(), str)) {
				cvar->set(str);
			}
		}
	}
	sprintf(str, "%d", fullscreen);
	cvar = cvar_get("r_fullscreen");
	if (strcmp(cvar->get_value(), str)) {
		cvar->set(str);
	}
	sprintf(str, "%d", settings.tex_quality * 16);
	cvar = cvar_get("r_tex_quality");
	if (strcmp(cvar->get_value(), str)) {
		cvar->set(str);
	}
	slider = (ui_slider_e *)window->vf_74(13);
	if (slider) {
		settings.tex_detail = 2 - slider->vf_87();
	}
	sprintf(str, "%d", settings.tex_detail);
	cvar = cvar_get("r_tex_detail");
	if (strcmp(cvar->get_value(), str)) {
		cvar->set(str);
	}
	sprintf(str, "%d", settings.tex_filter);
	cvar = cvar_get("r_tex_filter");
	if (strcmp(cvar->get_value(), str)) {
		cvar->set(str);
	}
	slider = (ui_slider_e *)window->vf_74(19);
	if (slider) {
		sprintf(str, "%d", slider->vf_87());
		cvar = cvar_get("g_effects");
		cvar->set(str);
	}
	rend_restart();
	rend_hw_flush();
	return true;
}

bool ui_hdl_options_graphics_e::restore_gamma()
{
	char str[64];

	sprintf(str, "%f", gamma);
	cvar_t *cvar = cvar_get("r_gamma");
	cvar->set(str);
	return true;
}

bool ui_hdl_options_graphics_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if ((message == 10 || message == 51 || message == 55) && id == 17) {
		ui_slider_e *slider = (ui_slider_e *)window->vf_74(17);
		if (slider) {
			char str[64];
			float position = slider->vf_87() * 0.1f;
			sprintf(str, "%f", 2.0f - position);
			cvar_t *cvar = cvar_get("r_gamma");
			cvar->set(str);
			this->message("gamma: %s", str);
		}
	}
	if (message == 5) {
		switch (id) {
		case 2:
			if (accept()) {
				cmd_execute("escape");
			}
			break;
		case 1:
			if (restore_gamma()) {
				cmd_execute("escape");
			}
			break;
		case 3:
		case 4:
			device_index++;
			if (device_index >= rend_device_count()) {
				device_index = 0;
			}
			device = rend_device_get(device_index);
			update_device();
			break;
		case 5:
		case 6:
			renderer_index++;
			if (renderer_index >= rend_renderer_count(device)) {
				renderer_index = 0;
			}
			renderer = rend_renderer_get(device, renderer_index);
			update_renderer();
			break;
		case 7:
			fullscreen = !fullscreen;
			update_fullscreen();
			break;
		case 101:
			next_preset();
			break;
		case 9:
			if (renderer) {
				settings.mode++;
				while (!has_mode(settings.mode)) {
					settings.mode++;
					if (settings.mode >= rend_mode_count(renderer)) {
						settings.mode = 0;
					}
				}
				update_mode();
			}
			update_preset();
			break;
		case 11:
			settings.tex_quality++;
			if (settings.tex_quality > 2) {
				settings.tex_quality = 0;
			}
			update_tex_quality();
			update_preset();
			break;
		case 15:
			settings.tex_filter++;
			if (settings.tex_filter > 5) {
				settings.tex_filter = 4;
			}
			update_tex_filter();
			update_preset();
			break;
		case 19:
			update_preset();
			break;
		}
	}
	return false;
}

bool ui_hdl_options_graphics_e::has_mode(int mode)
{
	for (int i = 0; i < mode_count; i++) {
		if (modes[i] == mode) {
			return true;
		}
	}
	return false;
}

bool ui_hdl_options_graphics_e::is_mode_shown(r_mode_t *mode)
{
	if (mode->x_res >= 640 && mode->x_res * 480 == mode->y_res * 640) {
		return true;
	}
	return false;
}

void ui_hdl_options_graphics_e::find_device()
{
	int count = rend_device_count();
	device = rend_device_get_current();
	for (device_index = 0; device_index < count; device_index++) {
		if (device == rend_device_get(device_index)) {
			break;
		}
	}
}

void ui_hdl_options_graphics_e::find_renderer()
{
	if (device) {
		int count = rend_renderer_count(device);
		renderer = rend_renderer_get_current(device);
		if (!renderer) {
			renderer = rend_renderer_get(device, 0);
			renderer_index = 0;
		} else {
			for (renderer_index = 0; renderer_index < count; renderer_index++) {
				if (renderer == rend_renderer_get(device, renderer_index)) {
					break;
				}
			}
		}
	}
}
