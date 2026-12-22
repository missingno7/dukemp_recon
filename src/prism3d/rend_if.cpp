// The renderer of the program: console variables, sorting pools, device, mode and packets (0x1e0c0-0x1fb90). File name: ours.
#include <windows.h>
#include <string.h>
#undef RGB
#include "prism3d/rend.h"
#include "prism3d/hw.h"
#include "prism3d/cmd.h"
#include "prism3d/prism3d.h"
#include "prism3d/process.h"
#include "prism3d/sys.h"
#include "prism3d/window.h"
#include "prism3d/new.h"
#include "prism3d/rend_proc.h"
#include "p3/p3_asm.h"
#include "plugins/p3_inl.h"

inline void *operator new(size_t, void *p) { return p; }

inline float rect_t::width() const { return r - l; }
inline float rect_t::height() const { return b - t; }
inline void rect_t::set(float left, float right, float top, float bottom)
{
	l = left;
	r = right;
	t = top;
	b = bottom;
}

P3_EXPORT void mm_hw_free_all(int type);
P3_EXPORT r_bucket_t *rend_alloc_bucket(r_proto_t *const proto);
P3_EXPORT void rend_free_bucket(r_bucket_t *const bucket);

extern int desktop_width;
extern int desktop_height;

r_device_t *renderer;
static bool set_merge_size(cvar_t *, const char *value);

static cvar_t r_device = { "r_device", "dx8", 2, 0, true };
static cvar_t r_renderer = { "r_renderer", "default", 2, 0, true };
static cvar_t r_mode = { "r_mode", "640x480x16", 2, 0, true };
static cvar_t r_fullscreen = { "r_fullscreen", "1" };
static cvar_t r_displayrefresh = { "r_displayrefresh", "0" };
static cvar_t r_gamma = { "r_gamma", "1.0", 1 };
static cvar_t r_tex_quality = { "r_tex_quality", "0", 0, 0, true };
static cvar_t r_tex_detail = { "r_tex_detail", "0", 0, 0, true };
static cvar_t r_tex_filter = { "r_tex_filter", "4", 0, 0, true };
cvar_t r_stats = { "r_stats", "0" };
static cvar_t r_merge = { "r_merge", "50", 0, set_merge_size };
static cvar_t r_screen_size = { "r_screen_size", "0" };
static cvar_t r_sync = { "r_sync", "0" };
static cvar_t r_hw = { "r_hw", "<unknown>", 2, 0, false, true };
static cvar_t r_vendor = { "r_vendor", "<unknown>", 2, 0, false, true };
static cvar_t r_version = { "r_version", "<unknown>", 2, 0, false, true };
static cvar_t r_extensions = { "r_extensions", "<unknown>", 2, 0, false, true };
static cvar_t r_wireframe = { "r_wireframe", "<unknown>" };
static cvar_t r_acc_envmap = { "r_acc_envmap", "0", 0, 0, false, true };
static cvar_t r_acc_tmatrix = { "r_acc_tmatrix", "0", 0, 0, false, true };

static cmd_t restart_cmd = { "r_restart", rend_restart };
static cmd_t hw_flush_cmd = { "hw_flush", rend_hw_flush };

static int merge_size = 50;

static r_pool_ops solid_pool = { "Nontranslucent geometry pool", "solid", 10, rend_solid_insert };
static r_pool_ops decal_pool = { "Decal geometry pool", "decal", 20, rend_solid_insert };
static r_pool_ops semitranslucent_pool = { "Semi-translucent non-sortable geometry pool", "semitranslucent", 30, rend_solid_insert };
static r_pool_ops translucent_pool = { "Translucent sortable geometry pool", "translucent", 40, rend_translucent_insert };
static r_pool_ops ortho_pool = { "Ortho [2D] geometry pool", "ortho", 50, rend_ortho_insert };

static vdatalist_t rend_packets;
static bmem_manager packet_mm;
static vptrlist_t rend_pools;
static bmem_manager pool_mm;
static vdatalist_t rend_protos;
static bmem_manager proto_mm;
static vdatalist_t rend_buckets;
static bmem_manager bucket_queue_mm;
static bmem_manager bucket_mm;

static bool rend_active;
static bool was_fullscreen;
static void (*capture_list[4])(const hbmp_t *);
static unsigned int capture_count;

static bool set_merge_size(cvar_t *, const char *value)
{
	merge_size = v_atoi(value);
	return true;
}

P3_EXPORT void rend_ortho_insert(r_pool_t *const pool, r_proto_t *const proto)
{
	r_bucket_t *bucket = 0;
	int priority = ((shader_t *)ci_get_mem_fix(proto->shader_item))->priority;
	vptrlist_t *queue = &pool->bucket_queue;
	vptrlist_t::node_t *node;

	for (node = queue->get_first(); node; node = node->next) {
		bucket = (r_bucket_t *)node->ptr;
		if (priority < bucket->priority) {
			bucket = rend_alloc_bucket(proto);
			bucket->mode = PM_ORTHO;
			bucket->priority = priority;
			bucket->shader_item = proto->shader_item;
			queue->insert(node, bucket);
			break;
		}
		if (priority == bucket->priority) {
			if (proto->shader_item < bucket->shader_item) {
				bucket = rend_alloc_bucket(proto);
				bucket->priority = priority;
				bucket->mode = PM_ORTHO;
				bucket->shader_item = proto->shader_item;
				queue->insert(node, bucket);
				break;
			}
			if (proto->shader_item == bucket->shader_item) {
				if (bucket->matrix_stamp != stamp) {
					bucket = rend_alloc_bucket(proto);
					bucket->priority = priority;
					bucket->mode = PM_ORTHO;
					bucket->shader_item = proto->shader_item;
					queue->insert(node, bucket);
				}
				break;
			}
		}
	}
	ci_unfix(proto->shader_item);
	if (!node) {
		bucket = rend_alloc_bucket(proto);
		bucket->priority = priority;
		bucket->mode = PM_ORTHO;
		bucket->shader_item = proto->shader_item;
		queue->append(bucket);
	}
	if (bucket)
		bucket->queue.append(proto);
	else
		error("<rend> can't allocate ortho bucket");
}

P3_EXPORT void rend_translucent_insert(r_pool_t *const pool, r_proto_t *const proto)
{
	r_bucket_t *bucket = 0;
	int priority = ((shader_t *)ci_get_mem_fix(proto->shader_item))->priority;
	vptrlist_t::node_t *node;
	float radius;
	float z;
	vec3_t p;

	const vec3_t *center = proto->packet[0]->driver->bound(proto->packet[0], proto, &radius);
	const matrix_t *m = rend_get_matrix();
	const matrix_t *c = rend_camera_matrix();
	mult_point_matrix(&p, center, m, 1, sizeof(vec3_t), sizeof(vec3_t));
	mult_point_matrix_z(&z, &p, c, 1, sizeof(vec3_t), sizeof(vec3_t));
	int z_dist = round_int(z);
	vptrlist_t *queue = &pool->bucket_queue;
	for (node = queue->get_first(); node; node = node->next) {
		bucket = (r_bucket_t *)node->ptr;
		if (priority < bucket->priority) {
			bucket = rend_alloc_bucket(proto);
			bucket->priority = priority;
			bucket->z_dist = z_dist;
			bucket->shader_item = proto->shader_item;
			queue->insert(node, bucket);
			break;
		}
		if (priority == bucket->priority && bucket->z_dist < z) {
			bucket = rend_alloc_bucket(proto);
			bucket->shader_item = proto->shader_item;
			bucket->priority = priority;
			bucket->z_dist = z_dist;
			queue->insert(node, bucket);
			break;
		}
	}
	ci_unfix(proto->shader_item);
	if (!node) {
		bucket = rend_alloc_bucket(proto);
		bucket->shader_item = proto->shader_item;
		bucket->priority = priority;
		bucket->z_dist = z_dist;
		queue->append(bucket);
	}
	if (bucket)
		bucket->queue.append(proto);
	else
		error("<rend> can't allocate translucent bucket!");
}

P3_EXPORT void rend_solid_insert(r_pool_t *const pool, r_proto_t *const proto)
{
	r_bucket_t *bucket;
	vptrlist_t *queue = &pool->bucket_queue;
	vptrlist_t::node_t *node;

	for (node = queue->get_first(); node; node = node->next) {
		bucket = (r_bucket_t *)node->ptr;
		if (proto->shader_item < bucket->shader_item) {
			bucket = rend_alloc_bucket(proto);
			bucket->shader_item = proto->shader_item;
			queue->insert(node, bucket);
			break;
		}
		if (proto->shader_item == bucket->shader_item) {
			if (stamp > bucket->matrix_stamp) {
				bucket = rend_alloc_bucket(proto);
				bucket->shader_item = proto->shader_item;
				queue->insert(node, bucket);
			}
			break;
		}
	}
	if (!node) {
		bucket = rend_alloc_bucket(proto);
		bucket->shader_item = proto->shader_item;
		queue->append(bucket);
	}
	bucket->queue.append(proto);
}

void rend_init()
{
	RECT rect;

	cvar_register_variable(&r_mode, 0);
	cvar_register_variable(&r_device, 0);
	cvar_register_variable(&r_renderer, 0);
	cvar_register_variable(&r_fullscreen, 0);
	cvar_register_variable(&r_displayrefresh, 0);
	cvar_register_variable(&r_gamma, 0);
	cvar_register_variable(&r_tex_quality, 0);
	cvar_register_variable(&r_tex_detail, 0);
	cvar_register_variable(&r_tex_filter, 0);
	cvar_register_variable(&r_sync, 0);
	cvar_register_variable(&r_screen_size, 0);
	cvar_register_variable(&r_stats, 0);
	cvar_register_variable(&r_merge, 0);
	cvar_register_variable(&r_hw, 0);
	cvar_register_variable(&r_vendor, 0);
	cvar_register_variable(&r_version, 0);
	cvar_register_variable(&r_extensions, 0);
	cvar_register_variable(&r_wireframe, 0);
	cvar_register_variable(&r_acc_envmap, 0);
	cvar_register_variable(&r_acc_tmatrix, 0);
	cmd_register_command(&restart_cmd);
	cmd_register_command(&hw_flush_cmd);
	rend_display_modes();
	vdatalist_t::init_mm_only(sizeof(rpacket_t), 1024, &packet_mm);
	vdatalist_t::init_mm_only(sizeof(r_proto_t), 1024, &proto_mm);
	vdatalist_t::init_mm_only(sizeof(r_bucket_t), 1024, &bucket_mm);
	vptrlist_t::init_mm_only(32, &pool_mm);
	vptrlist_t::init_mm_only(2048, &bucket_queue_mm);
	rend_packets.init_mm(&packet_mm);
	rend_buckets.init_mm(&bucket_mm);
	rend_protos.init_mm(&bucket_mm);
	rend_pools.init_mm(&pool_mm);
	rend_register_pool(&solid_pool);
	rend_register_pool(&decal_pool);
	rend_register_pool(&semitranslucent_pool);
	rend_register_pool(&translucent_pool);
	rend_register_pool(&ortho_pool);
	GetWindowRect(GetDesktopWindow(), &rect);
	desktop_width = rect.right - rect.left;
	desktop_height = rect.bottom - rect.top;
	r_ops_init();
	process_add(new rend_proc_t, -1, 0, 0);
}

void rend_shutdown()
{
	vptrlist_t::node_t *next;

	for (vptrlist_t::node_t *node = rend_pools.get_first(); node; node = next) {
		next = node->next;
		rend_unregister_pool((r_pool_t *)node->ptr);
	}
	rend_pools.remove_all();
}

void rend_get_system()
{
	int system, minor, major;

	sys_version(&system, &minor, &major);
}

void rend_close_device()
{
	if (renderer) {
		renderer->shutdown();
		renderer = 0;
	}
}

bool rend_set_device(r_device_t *device)
{
	if (renderer) {
		renderer->shutdown();
		renderer->state = HS_shutdown;
	}
	device->init();
	device->state = HS_running;
	renderer = device;
	return true;
}

bool rend_set_renderer(r_renderer_t *r)
{
	renderer->current_renderer = r;
	return true;
}

bool rend_set_mode(r_mode_t *mode)
{
	renderer->current_renderer->current_mode = mode;
	return true;
}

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

bool rend_open()
{
	int x, y, bits;
	rect_t workspace;

	hw_get_context();
	wm_lock--;
	r_device_t *device = rend_eval_devicestring(r_device.get_string());
	if (!device)
		error("<rnd> Device string evaluation failed! (%s)", r_device.get_string());
	r_renderer_t *r = rend_eval_rendererstring(device, r_renderer.get_string());
	if (!r)
		error("<rnd> Renderer string evaluation failed! (%s)", r_renderer.get_string());
	rend_set_device(device);
	bool windowed = v_atoi(r_fullscreen.get_string()) == 0;
	r_mode_t *mode = rend_eval_modestring(r, r_mode.get_string());
	if (cvar_get("HOST")) {
		windowed = true;
		mode->x_res = (int)client_rect.width();
		mode->y_res = (int)client_rect.height();
	}
	rend_set_renderer(r);
	if (rend_init_renderer()) {
		rend_set_mode(mode);
		if (!rend_init_mode(windowed, false)) {
			error("<rnd> can't switch to mode : %s", r_mode.get_string());
			rend_set_mode(rend_eval_modestring(r, r_mode.get_ext_value()));
			r_displayrefresh.set("0");
			if (!rend_init_mode(windowed, false)) {
				error("<rnd> can't switch to default mode : %s", r_mode.get_ext_value());
				wm_lock++;
				return false;
			}
			r_mode.set_default();
		}
	}
	rend_get_params(&x, &y, &bits);
	rend_projection_clear();
	rend_projection_change(4.0f, 8000.0f, 90.0f);
	workspace.set(0.0f, (float)x, (float)y, 0.0f);
	rend_set_workspace(&workspace);
	rend_pump_messages();
	wm_lock++;
	return true;
}

P3_EXPORT void rend_restart()
{
	int x, y, bits;
	rect_t workspace;
	RECT rect;

	r_device_t *device = rend_eval_devicestring(r_device.get_string());
	r_renderer_t *r = rend_eval_rendererstring(device, r_renderer.get_string());
	bool windowed = v_atoi(r_fullscreen.get_string()) == 0;
	r_mode_t *mode = rend_eval_modestring(r, r_mode.get_string());
	rend_end_frame();
	rend_free_packets();
	wm_lock--;
	rend_shutdown_mode();
	rend_close_device();
	rend_pump_messages();
	rend_set_device(device);
	rend_set_renderer(r);
	rend_set_mode(mode);
	rend_init_mode(windowed, false);
	rend_pump_messages();
	hw_get_context();
	rend_pump_messages();
	rend_get_params(&x, &y, &bits);
	workspace.set(0.0f, (float)x, (float)y, 0.0f);
	rend_set_workspace(&workspace);
	rend_projection_changed();
	if (renderer->current_renderer->is_windowed) {
		HWND desktop = GetDesktopWindow();
		GetWindowRect(desktop, &rect);
		RedrawWindow(desktop, &rect, 0, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_ERASENOW | RDW_FRAME);
		GetWindowRect(gwindow, &rect);
		RedrawWindow(gwindow, &rect, 0, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASENOW);
	}
	wm_lock++;
	rend_begin_frame();
}

P3_EXPORT void rend_hw_flush()
{
	mm_hw_free_all(0);
	mm_hw_free_all(1);
}

static void pool_nop(r_pool_t *const)
{
}

P3_EXPORT r_pool_t *rend_register_pool(r_pool_ops *ops)
{
	if (!ops->pre_render)
		ops->pre_render = pool_nop;
	if (!ops->post_render)
		ops->post_render = pool_nop;
	r_pool_t *pool = new r_pool_t;
	pool->bucket_queue.init_mm(&bucket_queue_mm);
	rend_pools.append(pool);
	pool->ops = ops;
	message("<rnd> registering (%s)", ops->descr);
	return pool;
}

P3_EXPORT void *rend_get_pool(const char *name)
{
	for (vptrlist_t::node_t *node = rend_pools.get_first(); node; node = node->next) {
		r_pool_t *pool = (r_pool_t *)node->ptr;
		if (!strcmp(pool->ops->name, name))
			return pool;
	}
	return 0;
}

P3_EXPORT void rend_unregister_pool(r_pool_t *pool)
{
	rend_pools.remove_pos(rend_pools.find_ptr(pool, 0));
	delete pool;
}

P3_EXPORT r_proto_t *rend_alloc_proto(unsigned int count)
{
	r_proto_t *next = 0;

	while (count--) {
		vdatalist_t::node_t *node = rend_protos.append();
		r_proto_t *proto = (r_proto_t *)(node + 1);
		proto->set_next(next);
		proto->node = node;
		proto->lmap_item = 0;
		proto->shader_item = 0;
		proto->packet_count = 0;
		proto->count = 0;
		proto->i_offset = 0;
		proto->v_offset = 0;
		proto->flags = 0;
		proto->ls_limit = 0;
		next = proto;
	}
	return next;
}

P3_EXPORT void rend_free_proto(r_proto_t *const proto)
{
	r_proto_t *next;

	for (r_proto_t *p = proto; p; p = next) {
		next = p->get_next();
		for (unsigned int i = 0; i < p->packet_count; i++) {
			c_item_t *item = p->packet[i]->get_item();
			if (item)
				ci_dec_refs(item);
		}
		p->free();
		rend_protos.remove_pos(p->node);
	}
}

P3_EXPORT void rend_queue_proto_pool(r_proto_t *const proto, void *pool)
{
	for (r_proto_t *p = proto; p; p = p->get_next()) {
		if ((p->flags & 4) == 4)
			p->time += renderer->get_time();
		else if (!(p->flags & 2))
			p->time = renderer->get_time();
		for (unsigned int i = 0; i < proto->packet_count; i++) {
			c_item_t *item = proto->packet[i]->get_item();
			if (item)
				ci_inc_refs(item);
		}
	}
	((r_pool_t *)pool)->ops->insert((r_pool_t *)pool, proto);
}

P3_EXPORT void rend_queue_proto(r_proto_t *const proto)
{
	void *pool = ((shader_t *)ci_get_mem_fix(proto->shader_item))->pool;

	ci_unfix(proto->shader_item);
	rend_queue_proto_pool(proto, pool);
}

inline rpacket_t::rpacket_t()
{
	refs = 1;
	driver = 0;
	node = 0;
	flags = 0;
	desc = 0;
	cache = 0;
	item = 0;
}

P3_EXPORT rpacket_t *rend_alloc_packet()
{
	vdatalist_t::node_t *node = rend_packets.append();
	rpacket_t *packet = (rpacket_t *)(node + 1);

	new (packet) rpacket_t;
	packet->node = node;
	return packet;
}

P3_EXPORT void rend_free_packet(rpacket_t *const packet)
{
	renderer->free_packet(packet);
	rend_packets.remove_pos(packet->node);
}

void rend_free_packets()
{
	for (vdatalist_t::node_t *node = rend_packets.get_first(); node; node = node->next)
		renderer->free_packet((rpacket_t *)(node + 1));
}

P3_EXPORT void rend_flush_pools()
{
	rect_t r;

	if (rend_get_viewport(&r))
		rend_set_viewport(&r);
	for (vptrlist_t::node_t *n = rend_pools.get_first(); n; n = n->next) {
		r_pool_t *pool = (r_pool_t *)n->ptr;
		if (pool->bucket_queue.get_count()) {
			vptrlist_t::node_t *next;

			pool->ops->pre_render(pool);
			for (vptrlist_t::node_t *node = pool->bucket_queue.get_first(); node; node = next) {
				next = node->next;
				r_bucket_t *bucket = (r_bucket_t *)node->ptr;
				renderer->render_bucket(bucket);
				pool->bucket_queue.remove_pos(node);
				rend_free_bucket(bucket);
			}
			pool->ops->post_render(pool);
		}
	}
}

P3_EXPORT r_bucket_t *rend_alloc_bucket(r_proto_t *const proto)
{
	vdatalist_t::node_t *node = rend_buckets.append();
	r_bucket_t *bucket = (r_bucket_t *)(node + 1);

	bucket->node = node;
	new (&bucket->queue) vptrlist_t;
	bucket->queue.init_mm(&bucket_queue_mm);
	bucket->mode = PM_FRUSTUM;
	bucket->matrix_stamp = stamp;
	if (proto->flags & 1) {
		bucket->pretransformed = 1;
		bucket->matrix.unify();
		bucket->inverse.unify();
	} else {
		bucket->pretransformed = 0;
		bucket->matrix = *matrix;
		bucket->inverse = *inverse;
	}
	return bucket;
}

P3_EXPORT void rend_free_bucket(r_bucket_t *const bucket)
{
	rend_buckets.remove_pos(bucket->node);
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
