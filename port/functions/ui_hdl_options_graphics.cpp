// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_device()
// Port: entries for what the port can choose, in the places of those that would do nothing here. WIDESCREEN VIEW for DRIVER, VSYNC for RENDERER,
// RENDER SCALE for RESOLUTION, FRAME LIMIT for TEXTURE QUALITY. The words are in game_module_t::sub_e8070, the rest in port/overlay.json.
static void set_entry(ui_window_e *window, int id, const char *value)
{
	char str[256];

	ui_button_e *button = (ui_button_e *)window->vf_74(id);
	if (button) {
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%s</FONT>", value);
		button->s_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%s</FONT>", value);
		button->s2_pml = str;
		button->d_pml = str;
		button->vf_83(1);
	}
}

// The script has a line of text there. A slider like that for gamma takes its place, the text moves to the right of it and shows the percent.
extern "C" void (*srv_spawn_child_string)();
enum { WIDE_SLIDER = 4, WIDE_TEXT = 24, WIDE_STEP = 5 };

static ui_slider_e *widescreen_slider(ui_window_e *window)
{
	ui_view_e *there = window->vf_74(WIDE_SLIDER);
	ui_slider_e *like = (ui_slider_e *)window->vf_74(17);
	if (window->vf_74(WIDE_TEXT))
		return (ui_slider_e *)there;
	if (!there || !like)
		return 0;
	ui_slider_e *slider = (ui_slider_e *)((entity_t *(*)(entity_proc_t *, const char *, const char *, bool))srv_spawn_child_string)((entity_proc_t *)process_get("__ui_proc"),
		"spawn ui_slider {\n}\n", 0, false);  // false: it will belong to the window, which takes it along at its end; as ui_hdl_episode_e makes its pictures
	if (!slider)
		return 0;
	slider->csystem = like->csystem;
	slider->coords = like->coords;
	slider->coords.offset(0.0f, there->coords.t - like->coords.t - 5.0f);  // $slide_offset of the script
	slider->background = "<IMG SRC=ui/shd_options/slider_back.shd XSCALE=STRETCH YSCALE=STRETCH>";
	slider->n_pml = like->n_pml.get_text();
	slider->s_pml = like->s_pml.get_text();
	slider->d_pml = like->d_pml.get_text();
	slider->p_pml = like->p_pml.get_text();
	slider->tab = there->tab;
	slider->vf_86(100 / WIDE_STEP);
	slider->vf_85(0);
	there->set_id(WIDE_TEXT);
	there->tab = -1;
	there->coords.l = slider->coords.r + 10.0f;
	there->set_active(false);
	there->vf_83(0x29);
	slider->set_id(WIDE_SLIDER);
	((ui_group_e *)there->owner)->insert(slider, 0);
	slider->vf_83(9);
#ifdef __ANDROID__
	// The app always covers the screen, and the system never tears a picture: no VSYNC, no FULLSCREEN. What stands above them moves down
	float top = there->coords.t, up = window->vf_74(6)->coords.t, end = window->vf_74(7)->coords.b;
	for (ui_view_e *view = window->get_first_child(); view; view = (ui_view_e *)view->next_in_context) {
		if (view->coords.t >= up && view->coords.b <= end) {
			view->set_id(-1);
			view->vf_77(false);
		} else if (view == slider || view->coords.t == top) {
			view->coords.offset(0.0f, 2.0f * (up - top));
			view->vf_83(9);
		}
	}
#endif
	return slider;
}

void ui_hdl_options_graphics_e::update_widescreen()
{
	char str[16];

	ui_slider_e *slider = widescreen_slider(window);
	if (slider) {
		slider->vf_84(widescreen / WIDE_STEP);
		sprintf(str, "%d", widescreen);
		set_entry(window, WIDE_TEXT, str);
	}
}

// The picture behind the menu follows the slider; the setting changes only with ACCEPT
void ui_hdl_options_graphics_e::try_widescreen()
{
	char str[16];

	ui_slider_e *slider = widescreen_slider(window);
	if (slider && widescreen != slider->vf_87() * WIDE_STEP) {
		widescreen = slider->vf_87() * WIDE_STEP;
		port_widescreen_try = widescreen / 100.0f;
		sprintf(str, "%d", widescreen);
		set_entry(window, WIDE_TEXT, str);
	}
}

void ui_hdl_options_graphics_e::vf_71()
{
	ui_handler_default_e::vf_71();
	port_widescreen_try = -1.0f;
}

void ui_hdl_options_graphics_e::accept_port()
{
	char str[16];

	sprintf(str, "%d", widescreen);
	cvar_get("r_widescreen")->set(str);
	cvar_get("r_sync")->set(sync ? "1" : "0");
	sprintf(str, "%d", max_rate);
	cvar_get("r_maxfps")->set(str);
}

void ui_hdl_options_graphics_e::update_device()
{
	if (device && renderer) {
		widescreen = v_atoi(cvar_get("r_widescreen")->get_value());
		sync = v_atoi(cvar_get("r_sync")->get_value());
		max_rate = v_atoi(cvar_get("r_maxfps")->get_value());
		update_widescreen();
		update_renderer();
	}
}
// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_renderer()
// Port: VSYNC in place of the renderer; there is no list of video modes
void ui_hdl_options_graphics_e::update_renderer()
{
	if (renderer) {
		fullscreen = v_atoi(cvar_get("r_fullscreen")->get_value());
		update_fullscreen();
		set_entry(window, 6, sync ? "@@i_on@@" : "@@i_off@@");
	}
}
// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_mode()
// Port: RENDER SCALE in place of the resolution
void ui_hdl_options_graphics_e::update_mode()
{
	char str[16];

	sprintf(str, "%d", settings.mode);  // percent; the font has no sign for that
	set_entry(window, 9, str);
}
// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_tex_quality()
// Port: FRAME LIMIT in place of the quality of textures, which are always complete
void ui_hdl_options_graphics_e::update_tex_quality()
{
	char str[16];

	sprintf(str, max_rate > 0 ? "%d" : "SCREEN", max_rate);
	set_entry(window, 11, str);
}
// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_tex_filter()
// Port: with NEAREST and ANISOTROPIC; the values of r_tex_filter are in port/platform/render.cpp
void ui_hdl_options_graphics_e::update_tex_filter()
{
	set_entry(window, 15, settings.tex_filter < 4 ? "NEAREST" : settings.tex_filter == 4 ? "@@i_bilinear@@" : settings.tex_filter == 5 ? "@@i_trilinear@@" : "ANISOTROPIC");
}
