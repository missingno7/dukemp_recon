// Names: see the header.
#include <stddef.h>
#include "game/gen/ui_frame_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/p3_render.h"
#include "plugins/p3_inl.h"
#include <string.h>
#include <stdlib.h>
#include "game/ui_draw.h"
#include "p3/p3_system.h"
#include "game/gen/ui_window_e.h"

static const float def_vrep = 1.0f;
static const float def_hrep = 1.0f;
static const uint def_color = 4294967295;
static const bool def_tile = true;

evalue_def_t ui_frame_e::evd_color = { ui_view_e::last_evalue_def(), "color", 0, &def_color, ET_U32, 0x0, 4, -1, offsetof(ui_frame_e, color), offsetof(ui_frame_e, color_flags), -1, 0, ME_U32, 0 };
evalue_def_t ui_frame_e::evd_corner = { &ui_frame_e::evd_color, "corner", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, corner), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vline = { &ui_frame_e::evd_corner, "vline", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, vline), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hline = { &ui_frame_e::evd_vline, "hline", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, hline), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vtip = { &ui_frame_e::evd_hline, "vtip", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, vtip), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_htip = { &ui_frame_e::evd_vtip, "htip", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, htip), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_inside = { &ui_frame_e::evd_htip, "inside", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_frame_e, inside), offsetof(ui_frame_e, color_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hrep = { &ui_frame_e::evd_inside, "hrep", 0, &def_hrep, ET_REAL, 0x0, 4, -1, offsetof(ui_frame_e, hrep), offsetof(ui_frame_e, color_flags), -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_vrep = { &ui_frame_e::evd_hrep, "vrep", 0, &def_vrep, ET_REAL, 0x0, 4, -1, offsetof(ui_frame_e, vrep), offsetof(ui_frame_e, color_flags), -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_tile = { &ui_frame_e::evd_vrep, "tile", 0, &def_tile, ET_BOOL, 0x0, 1, -1, offsetof(ui_frame_e, tile), offsetof(ui_frame_e, color_flags), -1, 0, ME_BOOL, 0 };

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

evalue_def_t *ui_frame_e::get_evalue_root()
{
	return &evd_tile;
}

const char *ui_frame_e::get_classname()
{
	return "ui_frame";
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

// draws the rendered pieces; inline: the loop on members gives [this + i] instead of [i + this] (0x11bfc0)
inline void flush_cached(const bool *cached, pml_buffer_t *buffers, int count)
{
	for (int i = 0; i < count; i++) {
	if (cached[i]) {
		pml_buffer_flush(&buffers[i], 0.0f, 0.0f);
	}
}

}

// Lays out the frame: the inside, the sides, the corners and the two tips, each rendered into a buffer of its own.
void ui_frame_e::vf_70()
{
	ui_view_e::vf_70();
	if (!(window && window->field_20c) && !field_484) {
		area = coords;
		field_484 = true;
	}
	if (!is_visible()) {
		return;
	}
	if (dynamic_csystem || field_485) {
		ui_set_pml_ref(this);
		rect_t saved = coords;
		char line[1024];
		rect_t bounds;
		if (parts[5].item) {
			int w = v_min(parts[0].width, parts[1].width);
			int h = v_min(parts[0].height, parts[2].height);
			coords = saved;
			coords.l += w;
			coords.r -= w;
			coords.t += h;
			coords.b -= h;
			if (coords.l <= coords.r && coords.t <= coords.b) {
				v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s XSCALE=REPEAT YSCALE=REPEAT>", color, inside.get_text());
				get_screen_coords(&bounds);
				pml_set_bounds(&bounds);
				pml_render(line);
				pml_buffer_get(&buffers[0]);
				cached[0] = true;
			}
		}
		if (parts[2].item) {
			coords = saved;
			coords.l += parts[0].width;
			coords.r -= parts[0].width;
			if (parts[4].item && parts[4].width != 0.0f) {
				coords.l += parts[4].width;
				coords.r -= parts[4].width;
			}
			if (coords.l <= coords.r) {
				coords.b = coords.t + parts[2].height;
				get_screen_coords(&bounds);
				v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s XSCALE=%s BOTTOM=0.5>", color, hline.get_text(), tile ? "REPEAT" : "STRETCH");
				pml_set_bounds(&bounds);
				pml_render(line);
				pml_buffer_get(&buffers[7]);
				cached[7] = true;
				coords.b = saved.b;
				coords.t = saved.b - parts[2].height;
				get_screen_coords(&bounds);
				v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s XSCALE=%s TOP=0.5>", color, hline.get_text(), tile ? "REPEAT" : "STRETCH");
				pml_set_bounds(&bounds);
				pml_render(line);
				pml_buffer_get(&buffers[8]);
				cached[8] = true;
			}
		}
		if (parts[1].item) {
			coords = saved;
			coords.r = coords.l + parts[1].width;
			coords.t += parts[0].height;
			coords.b -= parts[0].height;
			if (parts[3].item && parts[3].height != 0.0f) {
				coords.t += parts[3].height;
				coords.b -= parts[3].height;
			}
			if (coords.t <= coords.b) {
				get_screen_coords(&bounds);
				v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s YSCALE=%s RIGHT=0.5>", color, vline.get_text(), tile ? "REPEAT" : "STRETCH");
				pml_set_bounds(&bounds);
				pml_render(line);
				pml_buffer_get(&buffers[5]);
				cached[5] = true;
				coords.r = saved.r;
				coords.l = saved.r - parts[1].width;
				get_screen_coords(&bounds);
				v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s YSCALE=%s LEFT=0.5>", color, vline.get_text(), tile ? "REPEAT" : "STRETCH");
				pml_set_bounds(&bounds);
				pml_render(line);
				pml_buffer_get(&buffers[6]);
				cached[6] = true;
			}
		}
		if (parts[0].item) {
			coords = saved;
			coords.r = coords.l + parts[0].width;
			coords.b = coords.t + parts[0].height;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s RIGHT=0.5 BOTTOM=0.5>", color, corner.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[1]);
			cached[1] = true;
			coords.b = saved.b;
			coords.t = saved.b - parts[0].height;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s TOP=0.5f RIGHT=0.5f>", color, corner.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[2]);
			cached[2] = true;
			coords.r = saved.r;
			coords.l = saved.r - parts[0].width;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s LEFT=0.5f TOP=0.5f>", color, corner.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[3]);
			cached[3] = true;
			coords.t = saved.t;
			coords.b = saved.t + parts[0].height;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s LEFT=0.5f BOTTOM=0.5f>", color, corner.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[4]);
			cached[4] = true;
		}
		if (parts[4].item && parts[4].width != 0.0f) {
			coords = saved;
			coords.l += parts[0].width;
			coords.r = v_min(coords.l + parts[4].width, saved.r - parts[0].width);
			coords.b = coords.t + parts[4].height;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s BOTTOM=0.5 XSCALE=REPEAT>", color, htip.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[13]);
			cached[13] = true;
			float border = parts[0].width;	// a float local: the width stays on the FPU through the maximum
			coords.r = saved.r - border;
			coords.l = v_max(coords.r - parts[4].width, saved.l + border);
			get_screen_coords(&bounds);
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[14]);
			cached[14] = true;
			coords.b = saved.b;
			coords.t = saved.b - parts[4].height;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s TOP=0.5f XSCALE=REPEAT>", color, htip.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[15]);
			cached[15] = true;
			coords.l = saved.l + parts[0].width;
			coords.r = v_min(coords.l + parts[4].width, saved.r - parts[0].width);
			get_screen_coords(&bounds);
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[16]);
			cached[16] = true;
		}
		if (parts[3].item && parts[3].height != 0.0f) {
			coords = saved;
			coords.t += parts[0].height;
			coords.b = v_min(coords.t + parts[3].height, saved.b - parts[0].height);
			coords.r = coords.l + parts[3].width;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s RIGHT=0.5>", color, vtip.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[9]);
			cached[9] = true;
			coords.b = saved.b - parts[0].height;
			coords.t = v_max(coords.b - parts[3].height, saved.t + parts[0].height);
			get_screen_coords(&bounds);
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[10]);
			cached[10] = true;
			coords.r = saved.r;
			coords.l = saved.r - parts[3].width;
			get_screen_coords(&bounds);
			v_snprintf0(line, sizeof(line), "<COLOR VALUE=%08lX><IMG SRC=%s LEFT=0.5f>", color, vtip.get_text());
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[11]);
			cached[11] = true;
			coords.t = saved.t + parts[0].height;
			coords.b = v_min(coords.t + parts[3].height, saved.b - parts[0].height);
			get_screen_coords(&bounds);
			pml_set_bounds(&bounds);
			pml_render(line);
			pml_buffer_get(&buffers[12]);
			cached[12] = true;
		}
		coords = saved;
		field_485 = false;
	}
	flush_cached(cached, buffers, 17);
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
