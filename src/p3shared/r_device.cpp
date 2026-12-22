// Base of the renderer plug-ins: renderer, vertex buffer and device.
#define P3_API __declspec(dllexport)
#include <string.h>
#include <math.h>
#include "p3/p3_math.h"
#include "p3/p3_render.h"
#include "p3/p3_memory.h"
#include "p3/p3_image.h"
#include "p3/p3_process.h"
#include "p3/if_ci.h"
#include "p3/if_cvar.h"
#include "p3/if_process.h"
#include "p3/if_rend.h"
#include "heap.h"

static cvar_t *r_acc_tmatrix;  // 0x8c18c
static cvar_t *r_acc_envmap;   // 0x8c188

char *r_renderer_t::get_name()
{
	return name;
}

// Keeps the table sorted by the number of pixels.
void r_renderer_t::add_mode(int x_res, int y_res, int color_bits, int depth_bits, int stencil_bits, int alpha_bits, int refresh, void *user)
{
	int i;
	for (i = 0; i < mode_count; i++) {
		r_mode_t *m = &mode_table[i];
		if (m->x_res == x_res && m->y_res == y_res && m->color_bits == color_bits && m->depth_bits == depth_bits &&
			m->stencil_bits == stencil_bits && m->alpha_bits == alpha_bits) {
			m->refresh = __max(m->refresh, refresh);
			return;
		}
	}
	mode_table = (r_mode_t *)mem_sys_realloc(mode_table, (mode_count + 1) * sizeof(r_mode_t));
	for (i = 0; i < mode_count; i++) {
		r_mode_t *m = &mode_table[i];
		if (m->x_res * m->y_res > x_res * y_res) {
			memmove(m + 1, m, (mode_count - i) * sizeof(r_mode_t));
			break;
		}
	}
	mode_count++;
	r_mode_t *m = &mode_table[i];
	memset(m, 0, sizeof(r_mode_t));
	m->x_res = x_res;
	m->y_res = y_res;
	m->color_bits = color_bits;
	m->depth_bits = depth_bits;
	m->refresh = refresh;
	m->stencil_bits = stencil_bits;
	m->user = user;
}

r_renderer_t::~r_renderer_t()
{
	if (mode_table)
		mem_sys_free(mode_table);
}

r_buffer_t::~r_buffer_t()
{
}

int r_buffer_t::get_free(unsigned int)
{
	return 0;
}

void r_buffer_t::reset()
{
	vptrlist_t::node_t *node = i.get_first();
	while (node) {
		vptrlist_t::node_t *next = i.get_next(node);
		remove(vptrlist_t::get_ptr(node));
		node = next;
	}
}

r_device_t::r_device_t()
{
	type = HT_video;
	tmu_count = 1;
	linear_dest = true;
	gfx_initialized = false;
	projection_changed = true;
	renderer_count = 0;
	renderer_table = NULL;
	current_renderer = NULL;
	name = NULL;
	ref_name = NULL;
	rgb_order = true;
	suspended = NULL;
	texel_offset = 0.0f;
	draw_wireframe = false;
	default_clear_color = 0;
	matrix_stamp = 0;
	projection_mode = PM_NONE;
	last_built = NULL;
	merge_size = 2000;
	reg.imm_ptr = (char *)mem_sys_alloc(256000);
	svbuffer_list = NULL;
	svbuffer_count = 0;
	dvbuffer_list = NULL;
	dvbuffer_count = 0;
	sibuffer_list = NULL;
	sibuffer_count = 0;
	dibuffer_list = NULL;
	dibuffer_count = 0;
	device_valid = false;
	memset(&stats, 0, sizeof(stats));
	memset(&old_stats, 0, sizeof(old_stats));
	wframe_item = NULL;
	reg.imm_used = 0;
	r_acc_tmatrix = cvar_get("r_acc_tmatrix");
	r_acc_envmap = cvar_get("r_acc_envmap");
}

r_device_t::~r_device_t()
{
	if (wframe_item) {
		ci_dec_refs(wframe_item);
		wframe_item = NULL;
	}
	mem_sys_free(reg.imm_ptr);
	if (renderer_table) {
		for (int i = 0; i < renderer_count; i++)
			delete renderer_table[i];
		mem_sys_free(renderer_table);
	}
	r_acc_tmatrix = NULL;
	r_acc_envmap = NULL;
}

void r_device_t::renderer_insert(r_renderer_t *renderer)
{
	renderer_count++;
	renderer_table = (r_renderer_t **)mem_sys_realloc(renderer_table, renderer_count * sizeof(r_renderer_t *));
	renderer_table[renderer_count - 1] = renderer;
}

const char *r_device_t::driver_name()
{
	return "n/a";
}

int r_device_t::renderer_get_count()
{
	return renderer_count;
}

r_renderer_t *r_device_t::renderer_get(int index)
{
	if (index < 0)
		return current_renderer;
	return renderer_table[index];
}

bool r_device_t::init()
{
	return true;
}

void r_device_t::shutdown()
{
	if (state == HS_shutdown)
		return;
	if (current_renderer) {
		if (current_renderer->current_mode)
			mode_shutdown();
		renderer_shutdown();
		current_renderer = NULL;
	}
	hw_device_t::shutdown();
}

void r_device_t::renderer_set(r_renderer_t *renderer)
{
	current_renderer = renderer;
}

void r_device_t::mode_set(r_mode_t *mode)
{
	current_renderer->current_mode = mode;
}

void r_device_t::suspend()
{
	hw_device_t::suspend();
	mode_shutdown();
}

void r_device_t::revive()
{
	if (mode_init(current_renderer->is_windowed, false))
		hw_device_t::revive();
}

bool r_device_t::renderer_init()
{
	return true;
}

r_renderer_t *r_device_t::renderer_alloc()
{
	return NULL;
}

void r_device_t::renderer_shutdown()
{
	current_renderer = NULL;
}

int r_device_t::mode_count(r_renderer_t *renderer)
{
	return renderer->mode_count;
}

void r_device_t::mode_query(r_renderer_t *renderer, int index, int *x_res, int *y_res, int *depth_bits, int *stencil_bits)
{
	r_mode_t *mode = &renderer->mode_table[index];
	*x_res = mode->x_res;
	*y_res = mode->y_res;
	*depth_bits = mode->depth_bits;
	*stencil_bits = mode->stencil_bits;
}

int r_device_t::mode_enum(r_renderer_t *, int, int, int, int, int)
{
	return -1;
}

bool r_device_t::mode_init(bool, bool)
{
	if (!wframe_item)
		wframe_item = mm_precache("shaders/helpers/wframe.shd");
	return true;
}

void r_device_t::mode_shutdown()
{
	if (wframe_item) {
		ci_dec_refs(wframe_item);
		wframe_item = NULL;
	}
	mm_hw_free_all(0);
	mm_hw_free_all(1);
}

void r_device_t::mode_suspend()
{
}

void r_device_t::mode_revive()
{
}

inline float tan_deg(float a)
{
	return (float)tan(DEG2RAD(a));
}

void r_device_t::projection_get(matrix_t *matrix)
{
	r_state_t *s = &reg.current;
	float w = s->p_state.rect.r - s->p_state.rect.l;
	float h = s->p_state.rect.t - s->p_state.rect.b;
	float left, right, top, bottom;
	if (w > h) {
		right = s->p_state.near_plane * tan_deg(s->p_state.fov * 0.5f);
		left = -right;
		top = h / w * right;
		bottom = -top;
	} else {
		top = s->p_state.near_plane * tan_deg(s->p_state.fov * 0.5f);
		bottom = -top;
		right = w / h * top;
		left = -right;
	}
	float *m = (float *)matrix;
	m[0] = s->p_state.near_plane * 2.0f / (right - left);
	m[1] = 0.0f;
	m[2] = 0.0f;
	m[3] = 0.0f;
	m[4] = 0.0f;
	m[5] = s->p_state.near_plane * 2.0f / (top - bottom);
	m[6] = 0.0f;
	m[7] = 0.0f;
	m[8] = (right + left) / (right - left);
	m[9] = (top + bottom) / (top - bottom);
	m[10] = (s->p_state.far_plane + s->p_state.near_plane) / (s->p_state.far_plane - s->p_state.near_plane);
	m[11] = 1.0f;
	m[12] = 0.0f;
	m[13] = 0.0f;
	m[14] = s->p_state.far_plane * s->p_state.near_plane * -2.0f / (s->p_state.far_plane - s->p_state.near_plane);
	m[15] = 0.0f;
}

void r_device_t::viewport(rect_t *)
{
}

void r_device_t::clear(unsigned long, unsigned long)
{
}

void r_device_t::swap_buffers()
{
	clear(swap_clear_mask, swap_clear_color);
	old_stats = stats;
	memset(&stats, 0, sizeof(stats));
}

void r_device_t::swap_clear(unsigned long mask, unsigned long color)
{
	swap_clear_mask = mask;
	swap_clear_color = color;
}

const char *r_device_t::renderer_name(r_renderer_t *renderer)
{
	return renderer->name;
}

const char *r_device_t::renderer_vendor(r_renderer_t *)
{
	return "n/a";
}

const char *r_device_t::renderer_version(r_renderer_t *)
{
	return "n/a";
}

void r_device_t::mode_params(int *x_res, int *y_res, int *flags)
{
	if (x_res)
		*x_res = current_renderer->current_mode->x_res;
	if (y_res)
		*y_res = current_renderer->current_mode->y_res;
	if (flags)
		*flags = 0;
}

int r_device_t::max_texture_size()
{
	if (current_renderer)
		return current_renderer->max_texture_size;
	return 256;
}

void r_device_t::free_packet(rpacket_t *const)
{
}

void r_device_t::set_projection(projection_mode_t mode)
{
	if (mode == projection_mode && !projection_changed)
		return;
	projection_mode = mode;
	switch (mode) {
	case PM_FRUSTUM: {
		rect_t rect;
		float near_plane, far_plane, fov;
		rend_projection_get(&near_plane, &far_plane, &fov);
		rend_get_workspace(&rect);
		frustum(&rect, near_plane, far_plane, fov);
		break;
	}
	case PM_ORTHO: {
		rect_t rect;
		rect.l = -1.0f;
		rect.r = 1.0f;
		rect.t = 1.0f;
		rect.b = -1.0f;
		ortho(&rect, -1.0f, 1.0f, 0.0f);
		break;
	}
	}
	projection_changed = false;
}

void r_device_t::set_projection_changed()
{
	projection_changed = true;
}

// Repeats a small bitmap over the larger one.
void r_device_t::build_surface(void *dest, hbmp_t *to, hbmp_t *from)
{
	if (from->type == RGBA || from->type == BGRA) {
		memset(dest, 0, to->y_size * to->x_size * 4);
		map_mov_patch((unsigned char *)dest, (unsigned char *)from->surface, to->x_size, to->y_size, from->x_size, from->y_size,
			0, 0, 4, to->x_size / from->x_size, to->y_size / from->y_size);
	} else {
		memset(dest, 0, to->y_size * to->x_size * 3);
		map_mov_patch((unsigned char *)dest, (unsigned char *)from->surface, to->x_size, to->y_size, from->x_size, from->y_size,
			0, 0, 3, to->x_size / from->x_size, to->y_size / from->y_size);
	}
}

unsigned int r_device_t::mip_set_ptr(hbmp_t *bitmap, void *surface)
{
	unsigned int count = hbmp_mip_count(bitmap->x_size, bitmap->y_size);
	mip_surface = surface;
	mip_temp = NULL;
	mip_width = bitmap->x_size;
	mip_height = bitmap->y_size;
	mip_pixel_size = hbmp_pixel_size(bitmap->type);
	mip_pitch = bitmap->x_size * mip_pixel_size;
	return count;
}

void r_device_t::mip_destroy()
{
	if (mip_temp)
		mm_free_mem(mip_temp);
}

void r_device_t::mip_skip_next()
{
	mip_surface = (unsigned char *)mip_surface + mip_width * mip_pixel_size * mip_height;
	mip_width = mip_width > 1 ? mip_width >> 1 : 1;
	mip_height = mip_height > 1 ? mip_height >> 1 : 1;
	mip_pitch >>= 1;
}

// Returns a vertex buffer with room for the vertices; otherwise the oldest one that is not fixed, emptied.
r_buffer_t *r_device_t::bm_get_free_vb(unsigned int stride, unsigned int free, bool dynamic)
{
	r_buffer_t **list;
	unsigned int *count;
	if (dynamic) {
		list = dvbuffer_list;
		count = &dvbuffer_count;
	} else {
		list = svbuffer_list;
		count = &svbuffer_count;
	}
	unsigned int i;
	for (i = 0; i < *count; i++) {
		r_buffer_t *buffer = list[i];
		if (buffer->get_free(stride) >= (int)free)
			return buffer;
	}
	for (i = 0; i < *count; i++) {
		r_buffer_t *buffer = list[i];
		if (!buffer->is_fixed()) {
			buffer->reset();
			memmove(&list[i], &list[i + 1], (*count - (i + 1)) * sizeof(r_buffer_t *));
			list[*count - 1] = buffer;
			return buffer;
		}
	}
	return NULL;
}

r_buffer_t *r_device_t::bm_get_free_ib(unsigned int stride, unsigned int free, bool dynamic)
{
	unsigned int i;
	r_buffer_t *buffer;
	if (dynamic) {
		for (i = 0; i < dibuffer_count; i++) {
			buffer = dibuffer_list[i];
			if (buffer->get_free(stride) >= (int)free)
				return buffer;
		}
		buffer = dibuffer_list[0];
		buffer->reset();
		return buffer;
	}
	for (i = 0; i < sibuffer_count; i++) {
		buffer = sibuffer_list[i];
		if (buffer->get_free(stride) >= (int)free)
			return buffer;
	}
	buffer = sibuffer_list[0];
	buffer->reset();
	return buffer;
}

void r_device_t::hw_shd_free(c_item_t *item)
{
	mem_sys_free(item->hw_data);
	ci_hwlru_remove(item);
	item->flags &= ~4;
	item->hw_data = NULL;
	process_get("__rend_proc")->unlock();
}

void r_device_t::reset_state(r_state_t *s)
{
	int i;
	for (i = 0; i < 4; i++) {
		r_state_t::t_state_s *t = &s->t_state[i];
		t->enabled = false;
		t->texgen[0].enabled = t->texgen[1].enabled = t->texgen[2].enabled = t->texgen[3].enabled = false;
		t->texenv.mode = P_DEFAULT;
		t->texenv.lod_bias = 1.0f;
		t->matrix.identity = true;
		t->obj.handle = NULL;
		t->obj.addr[0] = t->obj.addr[1] = t->obj.addr[2] = P_DEFAULT;
		t->obj.filter.min = t->obj.filter.mag = P_DEFAULT;
		t->obj.filter.mip = P_DEFAULT;
	}
	s->r_state.depth.enabled = false;
	s->r_state.depth.offset.enabled = false;
	s->r_state.depth.func = P_LEQUAL;
	s->r_state.depth.range.min = 0.0f;
	s->r_state.depth.range.max = 1.0f;
	s->r_state.alpha.enabled = false;
	s->r_state.fog.enabled = false;
	s->r_state.blend.enabled = false;
	s->r_state.polygon.mode = P_FILL;
	s->r_state.cull.enabled = false;
	s->r_state.cull.mode = P_DEFAULT;
	s->r_state.stencil.enabled = false;
	s->r_state.primary = 0xffffffff;
	for (i = 0; i < 8; i++)
		s->light[i].enabled = false;
	s->s_state.vertex_state = false;
	s->s_state.diffuse_state = false;
	s->s_state.normal_state = false;
	// Braces are missing in the original: the pointer behind the last one is cleared, that is r_state.depth.enabled.
	for (i = 0; i < 4; i++)
		s->s_state.texcoord_state[i] = false;
		s->s_state.texcoord_ptr[i] = NULL;
}

r_renderer_t *r_device_t::renderer_get_current()
{
	return current_renderer;
}
