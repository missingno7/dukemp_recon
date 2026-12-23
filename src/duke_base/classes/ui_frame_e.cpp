// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_frame_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/p3_render.h"
#include "plugins/p3_inl.h"
#include <string.h>
#include "game/gen/ui_window_e.h"

static const float def_vrep = 1.0f;
static const float def_hrep = 1.0f;
static const uint def_color = 4294967295;
static const bool def_tile = true;

evalue_def_t ui_frame_e::evd_color = { ui_view_e::last_evalue_def(), "color", 0, &def_color, ET_U32, 0x0, 4, -1, 0x1e4, 0x209, -1, 0, ME_U32, 0 };
evalue_def_t ui_frame_e::evd_corner = { &ui_frame_e::evd_color, "corner", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vline = { &ui_frame_e::evd_corner, "vline", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hline = { &ui_frame_e::evd_vline, "hline", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vtip = { &ui_frame_e::evd_hline, "vtip", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_htip = { &ui_frame_e::evd_vtip, "htip", 0, "", ET_STRING, 0x0, 4, -1, 0x1f8, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_inside = { &ui_frame_e::evd_htip, "inside", 0, "", ET_STRING, 0x0, 4, -1, 0x1fc, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hrep = { &ui_frame_e::evd_inside, "hrep", 0, &def_hrep, ET_REAL, 0x0, 4, -1, 0x200, 0x209, -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_vrep = { &ui_frame_e::evd_hrep, "vrep", 0, &def_vrep, ET_REAL, 0x0, 4, -1, 0x204, 0x209, -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_tile = { &ui_frame_e::evd_vrep, "tile", 0, &def_tile, ET_BOOL, 0x0, 1, -1, 0x208, 0x209, -1, 0, ME_BOOL, 0 };

inline void release_image(c_item_t *&item)
{
	if (item) {
		ci_dec_refs(item);
		item = 0;
	}
}

ui_frame_e::ui_frame_e()
{
	hrep = def_hrep;
	vrep = def_vrep;
	type_user |= 8;
	parts[0].item = parts[1].item = parts[2].item = parts[3].item = parts[4].item = parts[5].item = 0;
	parts[0].width = parts[0].height = parts[1].width = parts[1].height = parts[2].width = parts[2].height = parts[3].width = parts[3].height = parts[4].width = parts[4].height = parts[5].width = parts[5].height = 0;
	color_flags = 0;
	field_484 = false;
	color = 0xffffffff;
	tile = true;
	field_485 = true;
}

ui_frame_e::~ui_frame_e()
{
	release_image(parts[0].item);
	release_image(parts[1].item);
	release_image(parts[2].item);
	release_image(parts[3].item);
	release_image(parts[4].item);
	release_image(parts[5].item);
}

void ui_frame_e::init()
{
	ui_view_e::init();
	vf_83(0x10);
}

void ui_frame_e::vf_78(ui_event_t *event)
{
	if (window && window->field_20c) {
		ui_view_e::vf_78(event);
	}
}

void ui_frame_e::handler()
{
	ui_view_e::handler();
	if (color_flags & 4) {
		color_flags &= ~4;
		vf_83(0x10);
	}
}

void ui_frame_e::vf_83(int flags)
{
	if (flags & 0x1d)
		field_484 = false;
	if ((flags & 0x10) || (flags & 1)) {
		for (int i = 0; i < 17; i++) {
			cached[i] = false;
		}
		field_485 = true;
	}
	if (flags & 0x10) {
		if (*corner.get_text()) {
			release_image(parts[0].item);
			parts[0].item = mm_precache(corner.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[0].item);
			if (shader) {
				shader->layer_sizes(&parts[0].width, &parts[0].height);
				parts[0].width /= 2;
				parts[0].height /= 2;
			} else {
				ci_dec_refs(parts[0].item);
				parts[0].item = 0;
			}
		} else {
			parts[0].item = 0;
		}
		if (*vline.get_text()) {
			release_image(parts[1].item);
			parts[1].item = mm_precache(vline.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[1].item);
			if (shader) {
				shader->layer_sizes(&parts[1].width, &parts[1].height);
				parts[1].width /= 2;
			} else {
				ci_dec_refs(parts[1].item);
				parts[1].item = 0;
			}
		} else {
			parts[1].item = 0;
		}
		if (*hline.get_text()) {
			release_image(parts[2].item);
			parts[2].item = mm_precache(hline.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[2].item);
			if (shader) {
				shader->layer_sizes(&parts[2].width, &parts[2].height);
				parts[2].height /= 2;
			} else {
				ci_dec_refs(parts[2].item);
				parts[2].item = 0;
			}
		} else {
			parts[2].item = 0;
		}
		if (*vtip.get_text()) {
			release_image(parts[3].item);
			parts[3].item = mm_precache(vtip.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[3].item);
			if (shader) {
				shader->layer_sizes(&parts[3].width, &parts[3].height);
				parts[3].width /= 2;
				parts[3].height *= (int)vrep;
			} else {
				ci_dec_refs(parts[3].item);
				parts[3].item = 0;
			}
		} else {
			parts[3].item = 0;
		}
		if (*htip.get_text()) {
			release_image(parts[4].item);
			parts[4].item = mm_precache(htip.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[4].item);
			if (shader) {
				shader->layer_sizes(&parts[4].width, &parts[4].height);
				parts[4].height /= 2;
				parts[4].width *= (int)hrep;
			} else {
				ci_dec_refs(parts[4].item);
				parts[4].item = 0;
			}
		} else {
			parts[4].item = 0;
		}
		if (*inside.get_text()) {
			release_image(parts[5].item);
			parts[5].item = mm_precache(inside.get_text());
			shader_t *shader = (shader_t *)ci_get_mem_nofail(parts[5].item);
			if (shader) {
				shader->layer_sizes(&parts[5].width, &parts[5].height);
				
			} else {
				ci_dec_refs(parts[5].item);
				parts[5].item = 0;
			}
		} else {
			parts[5].item = 0;
		}
	}
	ui_view_e::vf_83(flags);
}
