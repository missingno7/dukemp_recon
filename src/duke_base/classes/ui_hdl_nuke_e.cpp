// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_nuke_e.h"
#include "game/gen/game_module_t.h"

ui_hdl_nuke_e::~ui_hdl_nuke_e()
{
}

void ui_hdl_nuke_e::vf_69()
{
	ui_handler_default_e::vf_69();
	if (field_224) {
		skmod_unload_animation(field_224);
	}
	if (field_228) {
		skmod_unload_animation(field_228);
	}
	if (field_22c) {
		skmod_unload_animation(field_22c);
	}
	if (field_210) {
		snd_delete(field_210);
	}
	if (field_214) {
		snd_delete(field_214);
	}
	if (field_218) {
		snd_delete(field_218);
	}
	if (field_220) {
		skmod_unload_animation(field_220);
	}
	if (field_21c) {
		snd_delete(field_21c);
	}
}
