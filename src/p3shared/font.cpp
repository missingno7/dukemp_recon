// Text output: glyph rectangles, kerning and the buffer of character quads.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_render.h"
#include "p3/p3_containers.h"
#include "p3/p3_system.h"
#include "p3/if_ci.h"
#include "p3/if_message.h"
#include "p3/if_rend.h"
#include "heap.h"
#include "citem.h"

font_data_t::font_data_t()
{
	for (int i = 0; i < 256; i++)
		glyph[i].clear();
	quad_max = 0;
	default_kern = 0;
	shader_count = 0;
	quad_count = 0;
	texel_x = 0.0f;
	texel_y = 0.0f;
	alloc_buffers();
}

font_data_t::~font_data_t()
{
	free_buffers();
	for (int i = 0; i < shader_count; i++)
		ci_dec_refs(shader[i]);
}

void font_data_t::alloc_buffers()
{
	buffer = mem_sys_alloc(FONT_VERTS * (sizeof(vec3_t) + sizeof(unsigned long) + sizeof(vec2_t)));
	xyz = (vec3_t *)buffer;
	color = (unsigned long *)(xyz + FONT_VERTS);
	st = (vec2_t *)(color + FONT_VERTS);
	current = NULL;
	quad_count = 0;
}

void font_data_t::free_buffers()
{
	if (buffer) {
		mem_sys_free(buffer);
		buffer = NULL;
	}
}

void font_data_t::char_info(char c, rect_t *uv, float *width, float *height)
{
	glyph_t *g = &glyph[(unsigned char)c];
	*width = (float)g->width;
	*height = (float)g->height;
	*uv = g->uv;
}

int font_data_t::char_kern(char c, char next)
{
	glyph_t *g = &glyph[(unsigned char)c];
	for (kern_t *k = g->kern_first; k && k <= g->kern_last; k++) {
		if (k->c == next)
			return k->kern;
	}
	return default_kern;
}

void font_data_t::char_type(int idx, rect_t *pos, rect_t *uv, unsigned long c)
{
	select_shader(idx);
	vec3_t *v = xyz + quad_count * 6;
	unsigned long *col = color + quad_count * 6;
	vec2_t *t = st + quad_count * 6;
	v[0].set(pos->l, pos->b, 0.0f);
	v[1].set(pos->l, pos->t, 0.0f);
	v[2].set(pos->r, pos->t, 0.0f);
	v[3] = v[0];
	v[4] = v[2];
	v[5].set(pos->r, pos->b, 0.0f);
	t[0].set(uv->l + texel_x, uv->b + texel_y);
	t[1].set(uv->l + texel_x, uv->t + texel_y);
	t[2].set(uv->r + texel_x, uv->t + texel_y);
	t[3] = t[0];
	t[4] = t[2];
	t[5].set(uv->r + texel_x, uv->b + texel_y);
	col[0] = col[1] = col[2] = col[3] = col[4] = col[5] = c;
	if (++quad_count == FONT_QUADS)
		flush();
}

void font_data_t::flush()
{
	if (quad_count && current)
		rend_cache_render(0x45, 0, 0, -1.0f, (g_type)0, current, quad_count * 6, 0, &xyz, &color, &st, NULL, NULL, NULL, NULL, 0.0f, 0);
	quad_count = 0;
}

c_item_t *font_data_t::report_shader(int idx)
{
	if (!shader_count) {
		error("font: no shaders defined!");
		return NULL;
	}
	if (idx > shader_count) {
		error("font: shader index too high!");
		return NULL;
	}
	return shader[0];
}

void font_data_t::select_shader(int idx)
{
	if (!shader_count) {
		error("font: no shaders defined!");
		return;
	}
	if (idx >= shader_count) {
		error("font: shader index too high!");
		if (current != shader[0])
			flush();
		current = shader[0];
	} else {
		if (current != shader[idx])
			flush();
		current = shader[idx];
	}
	int width, height;
	((shader_t *)current->get_mem_fix())->layer_sizes(&width, &height);
	current->unfix(1);
	float offset = rend_texel_offset();
	texel_x = offset / width;
	texel_y = offset / height;
}
