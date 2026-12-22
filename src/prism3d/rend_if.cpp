// Device, renderer and mode part of the render interface. File name: ours.
#include <windows.h>
#include <string.h>
#undef RGB
#include "prism3d/rend.h"
#include "prism3d/hw.h"
#include "prism3d/cmd.h"

extern int desktop_width;
extern int desktop_height;

r_device_t *renderer;
static bool rend_active;
static bool was_fullscreen;
static void (*capture_list[4])(const hbmp_t *);
static unsigned int capture_count;

int rend_device_count()
{
	int count = hw_device_count();
	int n = 0;

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_video && d->detected)
			n++;
	}
	return n;
}

int rend_renderer_count(r_device_t *d)
{
	return d->renderer_count;
}

r_renderer_t *rend_renderer_get(r_device_t *d, int i)
{
	return d->renderer_table[i];
}

r_renderer_t *rend_renderer_get_current(r_device_t *d)
{
	return d->current_renderer;
}

hw_state rend_renderer_get_hw_state()
{
	if (renderer)
		return renderer->state;
	return HS_shutdown;
}

bool rend_init_renderer()
{
	message("<rnd> init renderer : %s", renderer->name);
	if (renderer->renderer_init())
		return true;
	error("<rnd> failed to init");
	return false;
}

bool rend_init_mode(bool windowed, bool restart)
{
	r_mode_t *m = renderer->current_renderer->current_mode;

	message("<rnd> init mode : %dx%dx%d w=%d", m->x_res, m->y_res, m->color_bits, windowed);
	return renderer->mode_init(windowed, restart);
}

void rend_shutdown_mode()
{
	message("<rnd> shutdown mode");
	renderer->mode_shutdown();
}

int rend_mode_count(r_renderer_t *r)
{
	return r->mode_count;
}

r_mode_t *rend_mode_get(r_renderer_t *r, int i)
{
	return &r->mode_table[i];
}

r_device_t *rend_device_get(int n)
{
	int k = 0;
	int count = hw_device_count();

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->detected && d->type == HT_video && k++ == n)
			return (r_device_t *)d;
	}
	return 0;
}

r_device_t *rend_device_get_current()
{
	return renderer;
}

void rend_display_devices()
{
	int count = hw_device_count();

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_video)
			message("%d. %s", i, ((r_device_t *)d)->driver_name());
	}
}

r_mode_t *rend_eval_modestring(r_renderer_t *r, const char *s)
{
	arg_t args;
	int x = 640, y = 480, bits = 16;

	args.separate(s, 'x', -1, true, false);
	if (args.argc >= 1)
		x = v_atoi(args.argv[0]);
	if (args.argc >= 2)
		y = v_atoi(args.argv[1]);
	if (args.argc >= 3)
		bits = v_atoi(args.argv[2]);
	if (args.argc >= 4)
		v_atoi(args.argv[3]);
	if (args.argc >= 5)
		v_atoi(args.argv[4]);
	for (int i = 0; i < r->mode_count; i++) {
		r_mode_t *m = &r->mode_table[i];
		if (m->x_res == x && m->y_res == y && m->color_bits == bits)
			return m;
	}
	if (r->mode_count)
		return r->mode_table;
	return 0;
}

r_device_t *rend_eval_devicestring(const char *s)
{
	r_device_t *last = 0;
	int count = hw_device_count();

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->detected && d->type == HT_video) {
			last = (r_device_t *)d;
			if (!_stricmp(d->ref_name, s))
				return (r_device_t *)d;
		}
	}
	return last;
}

r_renderer_t *rend_eval_rendererstring(r_device_t *d, const char *s)
{
	for (int i = 0; i < d->renderer_count; i++) {
		r_renderer_t *r = d->renderer_table[i];
		if (!_stricmp(s, r->name))
			return r;
	}
	if (d->renderer_count)
		return d->renderer_table[0];
	return 0;
}

void rend_desktop_res(int *x, int *y)
{
	*x = desktop_width;
	*y = desktop_height;
}

void rend_get_params(int *x, int *y, int *bits)
{
	r_mode_t *m = renderer->current_renderer->current_mode;

	if (m) {
		if (x)
			*x = m->x_res;
		if (y)
			*y = m->y_res;
		if (bits)
			*bits = m->color_bits;
	} else {
		if (x)
			*x = 1;
		if (y)
			*y = 1;
		if (bits)
			*bits = 16;
	}
}

void rend_projection_changed()
{
	renderer->set_projection_changed();
}

void rend_pump_messages();

// Called when the application gets or loses the focus.
bool rend_set_active(bool active)
{
	bool changed = false;

	if (rend_active == active)
		return false;
	hw_get_context();
	r_device_t *d = rend_device_get_current();
	wm_lock--;
	if (d) {
		r_renderer_t *r = rend_renderer_get_current(d);
		if (r) {
			if (active) {
				if (!r->is_windowed) {
					changed = true;
					was_fullscreen = true;
					cvar_get("r_fullscreen")->set("0");
					rend_shutdown_mode();
					rend_pump_messages();
				}
			} else {
				if (was_fullscreen) {
					was_fullscreen = false;
					cvar_get("r_fullscreen")->set("1");
					rend_init_mode(false, false);
				}
				changed = true;
			}
			rend_active = active;
		}
	}
	wm_lock++;
	return changed;
}

void rend_pump_messages()
{
	MSG msg;

	while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

void rend_update_window()
{
	RECT rect;

	if (!renderer)
		return;
	r_mode_t *m = renderer->current_renderer->current_mode;
	hw_context_t c = *hw_get_context();
	cvar_t *host = cvar_get("HOST");
	if (renderer->current_renderer->is_windowed) {
		if (host)
			return;
		SetWindowLong(c.window, GWL_STYLE, WS_CAPTION | WS_SYSMENU);
		SetWindowLong(c.window, GWL_EXSTYLE, WS_EX_OVERLAPPEDWINDOW);
		int x = GetSystemMetrics(SM_CXSCREEN);
		int y = GetSystemMetrics(SM_CYSCREEN);
		rect.left = (x - m->x_res) / 2;
		rect.right = (x + m->x_res) / 2;
		rect.top = (y - m->y_res) / 2;
		rect.bottom = (y + m->y_res) / 2;
		AdjustWindowRectEx(&rect, WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_OVERLAPPEDWINDOW);
		SetWindowPos(c.window, 0, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, SWP_SHOWWINDOW);
		ShowWindow(c.window, SW_SHOW);
		HWND desktop = GetDesktopWindow();
		GetWindowRect(desktop, &rect);
		RedrawWindow(desktop, &rect, 0, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_ERASENOW | RDW_FRAME);
	} else {
		if (host)
			return;
		SetWindowLong(c.window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
		SetWindowLong(c.window, GWL_EXSTYLE, 0);
	}
}

void wm_set_client_rect(int x, int y, int width, int height);
P3_EXPORT void inp_cursor_reset();

void rend_set_window_pos(int x, int y, int width, int height)
{
	wm_set_client_rect(x, y, width, height);
	inp_cursor_reset();
}

void rend_line_plain(unsigned long color, const vec3_t &a, const vec3_t &b)
{
	renderer->line(color, a, b);
}

void rend_line_strip(unsigned long color, const vec3_t *points, int count)
{
	renderer->line_strip(color, points, count);
}

hbmp_type rend_suggest_format(hbmp_type t)
{
	if (t == PALLETIZED_RGB)
		return RGB;
	if (t == PALLETIZED_RGBA)
		return RGBA;
	return t;
}

int rend_max_texture_size()
{
	if (renderer)
		return renderer->max_texture_size();
	return 256;
}

void rend_swapbuffers()
{
	rend_frame_stats();
	renderer->swap_buffers();
}

void rend_get_image(void *buffer, rect_t *r)
{
	renderer->get_image(buffer, r);
}

void rend_mode_params(int *x, int *y, int *bits)
{
	renderer->mode_params(x, y, bits);
}

void rend_hw_load(c_item_t *i)
{
	renderer->hw_load(i);
}

void rend_hw_free(c_item_t *i)
{
	renderer->hw_free(i);
}

void rend_hw_shd_load(c_item_t *i)
{
	renderer->hw_shd_load(i);
}

void rend_hw_shd_free(c_item_t *i)
{
	renderer->hw_shd_free(i);
}

void rend_begin_frame()
{
	renderer->begin_frame();
}

void rend_end_frame()
{
	renderer->end_frame();
}

const r_stats_t *rend_get_stats()
{
	return renderer->get_stats();
}

void rend_clear(unsigned long mask, unsigned long color)
{
	rect_t r;

	if (rend_get_viewport(&r))
		rend_set_viewport(&r);
	renderer->clear(mask, color);
}

void rend_swap_clear(unsigned long mask, unsigned long color)
{
	renderer->swap_clear(mask, color);
}

void rend_set_viewport(rect_t *r)
{
	renderer->viewport(r);
}

void rend_set_time(float t)
{
	renderer->set_time(t);
}

float rend_texel_offset()
{
	return renderer->get_texel_offset();
}

void rend_set_projection_type(projection_mode_t mode)
{
	renderer->set_projection(mode);
}

void rend_screen_capture(void (*func)(const hbmp_t *))
{
	capture_list[capture_count++] = func;
}

inline rect_t::rect_t(float _l, float _r, float _t, float _b)
{
	l = _l;
	r = _r;
	t = _t;
	b = _b;
}

void rend_do_screen_capture()
{
	int x, y;
	hbmp_t bmp;

	if (!capture_count)
		return;
	rend_get_params(&x, &y, 0);
	void *buffer = mem_sys_alloc(x * y * 3);
	rect_t r(0, (float)x, (float)y, 0);
	rend_get_image(buffer, &r);
	bmp.x_size = bmp.x_orig = x;
	bmp.y_size = bmp.y_orig = y;
	bmp.type = RGB;
	bmp.surface = buffer;
	while (capture_count > 0)
		capture_list[--capture_count](&bmp);
	mem_sys_free(buffer);
}
