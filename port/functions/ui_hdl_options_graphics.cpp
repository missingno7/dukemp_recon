// unit: src/duke_base/classes/ui_hdl_options_graphics_e.cpp
// replaces: void ui_hdl_options_graphics_e::update_mode()
// Port: the entry for the resolution shows the render scale (r_scale); settings.mode holds it, in percent (the font has no sign for that). See port/overlay.json.
void ui_hdl_options_graphics_e::update_mode()
{
	char str[256];

	ui_button_e *button = (ui_button_e *)window->vf_74(9);
	if (button) {
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5>%d</FONT>", settings.mode);
		button->s_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.5 YSCALE=0.5 TYPE=1>%d</FONT>", settings.mode);
		button->s2_pml = str;
		button->d_pml = str;
		button->vf_83(1);
	}
}
