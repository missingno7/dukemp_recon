// gl.dll: OpenGL renderer.
// Names of the virtual functions come from r_device_t (CodeView), gl_read from an export; private names are ours.
#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#define gl_read rend_gl_read  // the pointer of this name in if_rend.h
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/cvar_def.h"
#include "plugins/gl_funcs.h"
#include "p3/p3_render.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/p3_asm.h"

#undef gl_read

#define GL_TEXTURE0_ARB 0x84C0

struct hw_context_t {  // size 8 or more
	HINSTANCE instance;      // 0x0
	HWND window;             // 0x4
};

extern "C" {
extern void (*hw_device_insert)(hw_device_t *device);
extern void (*hw_device_remove)(hw_device_t *device);
extern hw_context_t *(*hw_get_context)();
extern void (*hw_set_new_context)(hw_context_t *context);
}

class gl_renderer_t : public r_renderer_t {
};

class gl_device_t : public r_device_t {  // size 0x52dc
public:
	HDC dc;                        // 0x4c28
	bool arrays_locked;            // 0x4c2c
	char unk_4c30[8];              // 0x4c30
	HGLRC context;                 // 0x4c38
	char unk_4c3c[16];             // 0x4c3c
	gl_funcs_t gl;                 // 0x4c4c
	char unk_52d4[8];              // 0x52d4

	gl_device_t();
	virtual ~gl_device_t();
	virtual bool detect();
	virtual bool init();
	virtual void shutdown();
	virtual void suspend();
	virtual void revive();
	virtual bool renderer_init();
	virtual void renderer_shutdown();
	virtual r_renderer_t *renderer_alloc();
	virtual bool mode_init(bool windowed, bool);
	virtual void mode_shutdown();
	virtual void modelview_set(const matrix_t *matrix);
	virtual void modelview_get(matrix_t *matrix);
	virtual void modelview_identity();
	virtual void viewport(rect_t *rect);
	virtual void clear(unsigned long mask, unsigned long color);
	virtual void swap_buffers();
	virtual void get_image(void *image, rect_t *rect);
	virtual void line(unsigned long color, const vec3_t &a, const vec3_t &b);
	virtual void line_strip(unsigned long color, const vec3_t *points, int count);
	virtual void frustum(rect_t *rect, float near_plane, float far_plane, float fov);
	virtual void ortho(rect_t *rect, float near_plane, float far_plane, float fov);
	virtual void update_state(r_state_t *state, unsigned int mask);
	virtual void prune_v();
	virtual void recache_v(unsigned int);
	virtual void recache_i();
	virtual void hw_pass_context(unsigned int stream);
	virtual void hw_load(c_item_t *item);
	virtual void hw_free(c_item_t *item);
	virtual void begin_frame();
	virtual void end_frame();
	virtual void hw_flush();
	virtual void unk_57(int, int, int, int);
	virtual void unk_58(int);
	virtual void unk_59(int);
	virtual void unk_60(int, int);
	virtual void unk_61(int);
	virtual void unk_62(int);
	virtual void unk_63(int);
	virtual void unk_64(int, int);
	virtual void unk_65(int, int, int, int);
	virtual void unk_66(int);
	virtual void unk_67(int, int);
	virtual void unk_68(int);
	virtual void unk_69(int, int);

	void set_client_unit(unsigned int unit);
	void set_unit(unsigned int unit);
	void lock_arrays(int count);
	void unlock_arrays();
	void update_render_state(r_state_t *state);
	void update_client_state(r_state_t *state);
	void update_lights(r_state_t *state);
};

class gl_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	gl_proc_t(void *handle);
	virtual void dll_finish();
};

bool gl_set_gamma(cvar_def_t *cvar, const char *value);
bool gl_set_sync(cvar_def_t *cvar, const char *value);
bool gl_set_wireframe(cvar_def_t *cvar, const char *value);
bool gl_free();

static const char *device_name = "OpenGL";
static const char *device_ref_name = "gl";

static cvar_def_t gl_hw = { "gl_hw", "<unknown>", 2, 0, false, true };
static cvar_def_t gl_vendor = { "gl_vendor", "<unknown>", 2, 0, false, true };
static cvar_def_t gl_version = { "gl_version", "<unknown>", 2, 0, false, true };
static cvar_def_t gl_extensions = { "gl_extensions", "<unknown>", 2, 0, false, true };
static cvar_def_t gl_fullscreen = { "gl_fullscreen", "1", 0, 0, true };
static cvar_def_t gl_gamma = { "gl_gamma", "1.0", 1, gl_set_gamma, true };
static cvar_def_t gl_tex_quality = { "gl_tex_quality", "0", 0, 0, true };
static cvar_def_t gl_tex_detail = { "gl_tex_detail", "0", 0, 0, true };
static cvar_def_t gl_tex_filter = { "gl_tex_filter", "4", 0, 0, true };
static cvar_def_t gl_displayrefresh = { "gl_displayrefresh", "0", 0, 0, true };
static cvar_def_t gl_sync = { "gl_sync", "0", 0, gl_set_sync, true };
static cvar_def_t gl_ext_multitexture = { "gl_ext_multitexture", "1", 0, 0, true };
static cvar_def_t gl_cva = { "gl_cva", "1", 0, 0, true };
static cvar_def_t gl_automip = { "gl_automip", "1", 0, 0, true };
static cvar_def_t gl_compress = { "gl_compress", "0", 0, 0, true };
static cvar_def_t gl_compress_s3tc = { "gl_compress_s3tc", "0", 0, 0, true };
static cvar_def_t gl_ext_edge_clamp = { "gl_ext_edge_clamp", "1", 0, 0, true };
static cvar_def_t gl_ext_env_add = { "gl_ext_env_add", "1", 0, 0, true };
static cvar_def_t gl_range_elements = { "gl_range_elements", "0", 0, 0, true };
static cvar_def_t gl_lod_bias = { "gl_lod_bias", "1", 0, 0, true };
static cvar_def_t gl_wireframe = { "gl_wireframe", "0", 0, gl_set_wireframe, false };
static cvar_def_t gl_acc_envmap = { "gl_acc_envmap", "1", 0, 0, true };
static cvar_def_t gl_acc_tmatrix = { "gl_acc_tmatrix", "1", 0, 0, true };

static HMODULE gl_lib;
static gl_proc_t *gl_guard;
static gl_device_t *gl_device;

static const float flip_z[16] = {
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, -1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f,
};

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	messages_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	core_if_init(host->dll_handle);
	gl_guard = new gl_proc_t(handle);
	process_add(gl_guard, -1, 0, 0);
	gl_device = new gl_device_t;
	hw_device_insert(gl_device);
	return gl_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	gl_free();
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

gl_proc_t::gl_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

void gl_proc_t::dll_finish()
{
	if (gl_device) {
		hw_device_remove(gl_device);
		delete gl_device;
		gl_device = 0;
	}
}

bool gl_set_wireframe(cvar_def_t *cvar, const char *value)
{
	gl_device_t *device = (gl_device_t *)cvar->user;
	if (!device)
		return false;
	device->draw_wireframe = v_atoi(value) != 0;
	return true;
}


bool gl_set_gamma(cvar_def_t *cvar, const char *value)
{
	float gamma = v_clamp(v_atof(value), 0.25f, 2.0f);
	gl_device_t *device = (gl_device_t *)cvar->user;
	if (device) {
		WORD ramp[3][256];
		for (int k = 0; k < 256; k++) {
			int level = v_clamp(round_int((float)pow((k + 1) / 256.0, gamma) * 65535.0f + 0.5f), 0, 65535);
			ramp[0][k] = level;
			ramp[1][k] = level;
			ramp[2][k] = level;
		}
		if (!SetDeviceGammaRamp(device->dc, ramp))
			error("<gl> SetDeviceGammaRamp failed");
	}
	return true;
}

bool gl_set_sync(cvar_def_t *cvar, const char *value)
{
	gl_device_t *device = (gl_device_t *)cvar->user;
	if (device && device->gl.wglSwapIntervalEXT) {
		if (value[0] != '0')
			device->gl.wglSwapIntervalEXT(1);
		else
			device->gl.wglSwapIntervalEXT(0);
	}
	return true;
}

gl_device_t::gl_device_t()
{
	name = device_name;
	ref_name = device_ref_name;
	arrays_locked = false;
	cvar_register_variable(&gl_hw, 0);
	cvar_register_variable(&gl_vendor, 0);
	cvar_register_variable(&gl_version, 0);
	cvar_register_variable(&gl_extensions, 0);
	cvar_register_variable(&gl_fullscreen, 0);
	cvar_register_variable(&gl_gamma, 0);
	cvar_register_variable(&gl_tex_quality, 0);
	cvar_register_variable(&gl_tex_detail, 0);
	cvar_register_variable(&gl_tex_filter, 0);
	cvar_register_variable(&gl_displayrefresh, 0);
	cvar_register_variable(&gl_sync, 0);
	cvar_register_variable(&gl_wireframe, 0);
	cvar_register_variable(&gl_ext_multitexture, 0);
	cvar_register_variable(&gl_cva, 0);
	cvar_register_variable(&gl_automip, 0);
	cvar_register_variable(&gl_compress, 0);
	cvar_register_variable(&gl_compress_s3tc, 0);
	cvar_register_variable(&gl_ext_edge_clamp, 0);
	cvar_register_variable(&gl_ext_env_add, 0);
	cvar_register_variable(&gl_range_elements, 0);
	cvar_register_variable(&gl_lod_bias, 0);
	cvar_register_variable(&gl_acc_tmatrix, 0);
	cvar_register_variable(&gl_acc_envmap, 0);
}

gl_device_t::~gl_device_t()
{
}

bool gl_device_t::init()
{
	r_device_t::init();
	cvar_link(cvar_get("r_fullscreen"), &gl_fullscreen);
	cvar_link(cvar_get("r_gamma"), &gl_gamma);
	cvar_link(cvar_get("r_wireframe"), &gl_wireframe);
	cvar_link(cvar_get("r_tex_quality"), &gl_tex_quality);
	cvar_link(cvar_get("r_tex_detail"), &gl_tex_detail);
	cvar_link(cvar_get("r_tex_filter"), &gl_tex_filter);
	cvar_link(cvar_get("r_hw"), &gl_hw);
	cvar_link(cvar_get("r_extensions"), &gl_extensions);
	cvar_link(cvar_get("r_vendor"), &gl_vendor);
	cvar_link(cvar_get("r_version"), &gl_version);
	cvar_link(cvar_get("r_sync"), &gl_sync);
	cvar_link(cvar_get("r_acc_tmatrix"), &gl_acc_tmatrix);
	cvar_link(cvar_get("r_acc_envmap"), &gl_acc_envmap);
	cvar_link(cvar_get("r_displayrefresh"), &gl_displayrefresh);
	gl_guard->lock();
	return true;
}

void gl_device_t::shutdown()
{
	r_device_t::shutdown();
	if (current_renderer)
		renderer_shutdown();
	gl_guard->unlock();
}

extern "C" __declspec(dllexport) bool gl_read(gl_device_t *device, const char *file_name);

// Registers the default renderer with every display mode from 512x384 at 16 bits.
bool gl_device_t::detect()
{
	r_renderer_t *renderer = renderer_alloc();
	renderer_insert(renderer);
	strcpy(renderer->name, "default");
	strcpy(renderer->driver, "opengl32.dll");
	gl_read(this, renderer->driver);
	renderer->can_render_windowed = true;
	DEVMODE mode;
	for (int i = 0; EnumDisplaySettings(0, i, &mode); i++) {
		if (mode.dmPelsWidth >= 512 && mode.dmPelsHeight >= 384 && mode.dmBitsPerPel >= 16)
			renderer->add_mode(mode.dmPelsWidth, mode.dmPelsHeight, mode.dmBitsPerPel, mode.dmBitsPerPel, 0, 0, mode.dmDisplayFrequency, 0);
	}
	return true;
}

void gl_device_t::suspend()
{
	r_device_t::suspend();
}

void gl_device_t::revive()
{
	r_device_t::revive();
}

r_renderer_t *gl_device_t::renderer_alloc()
{
	gl_renderer_t *renderer = new gl_renderer_t;
	renderer->mode_table = 0;
	renderer->mode_count = 0;
	return renderer;
}

bool gl_device_t::renderer_init()
{
	return r_device_t::renderer_init();
}

void gl_device_t::renderer_shutdown()
{
	r_device_t::renderer_shutdown();
}

void gl_device_t::mode_shutdown()
{
	if (state != HS_shutdown) {
		if (current_renderer && current_renderer->current_mode) {
			if (current_renderer->gamma_altered)
				SetDeviceGammaRamp(dc, current_renderer->old_gamma_table);
			gl.glBindTexture(GL_TEXTURE_2D, 0);
			unlock_arrays();
			hw_context_t *context_ = hw_get_context();
			gl.wglMakeCurrent(0, 0);
			gl.wglDeleteContext(context);
			ReleaseDC(context_->window, dc);
			if (!current_renderer->is_windowed) {
				ChangeDisplaySettings(0, 0);
				InvalidateRect(0, 0, TRUE);
				SendMessage(0, WM_PAINT, 0, 0);
				message("<gl> CDS: shutdown ok");
			}
			message("<gl> shutting down video");
			hw_context_t new_context = *hw_get_context();
			new_context.window = 0;
			state = HS_shutdown;
			hw_set_new_context(&new_context);
		}
		device_valid = true;
	}
	r_device_t::mode_shutdown();
}

void gl_device_t::swap_buffers()
{
	if (gl_sync.get_value()[0] != '0')
		gl.glFinish();
	if (current_renderer->use_gdi)
		SwapBuffers(dc);
	else
		gl.wglSwapBuffers(dc);
	r_device_t::swap_buffers();
}

void gl_device_t::clear(unsigned long mask, unsigned long color)
{
	r_device_t::clear(mask, color);
	GLbitfield flags = 0;
	if (mask & 1) {
		flags = GL_COLOR_BUFFER_BIT;
		if (color != default_clear_color) {
			gl.glClearColor((color & 0xff) * (1.0f / 255.0f), ((color >> 8) & 0xff) * (1.0f / 255.0f), ((color >> 16) & 0xff) * (1.0f / 255.0f), 1.0f);
			default_clear_color = color;
		}
	}
	if (mask & 2) {
		flags |= GL_DEPTH_BUFFER_BIT;
		if (!reg.current.r_state.depth.enabled) {
			gl.glDepthMask(GL_TRUE);
			reg.current.r_state.depth.enabled = true;
		}
	}
	if (mask & 4)
		flags |= GL_STENCIL_BUFFER_BIT;
	if (flags)
		gl.glClear(flags);
}

void gl_device_t::frustum(rect_t *rect, float near_plane, float far_plane, float fov)
{
	reg.current.p_state.rect = *rect;
	reg.current.p_state.near_plane = near_plane;
	reg.current.p_state.far_plane = far_plane;
	reg.current.p_state.fov = fov;
	float width = rect->r - rect->l;
	float height = rect->t - rect->b;
	float x, y, x0, y0;
	if (width > height) {
		x = near_plane * (float)tan(DEG2RAD(fov / 2.0f));
		x0 = -x;
		y = height / width * x;
		y0 = -y;
	} else {
		y = near_plane * (float)tan(DEG2RAD(fov / 2.0f));
		y0 = -y;
		x = width / height * y;
		x0 = -x;
	}
	gl.glMatrixMode(GL_PROJECTION);
	gl.glLoadIdentity();
	gl.glFrustum(x0, x, y0, y, near_plane, far_plane);
	gl.glMatrixMode(GL_MODELVIEW);
	gl.glLoadIdentity();
	projection_mode = PM_FRUSTUM;
}

void gl_device_t::ortho(rect_t *rect, float near_plane, float far_plane, float fov)
{
	gl.glMatrixMode(GL_PROJECTION);
	gl.glLoadIdentity();
	gl.glOrtho(rect->l, rect->r, rect->b, rect->t, near_plane, far_plane);
	gl.glMatrixMode(GL_MODELVIEW);
	gl.glLoadIdentity();
	projection_mode = PM_ORTHO;
}

void gl_device_t::hw_free(c_item_t *item)
{
	GLuint texture = (GLuint)item->hw_data;
	gl.glDeleteTextures(1, &texture);
	for (int k = 0; k < 4; k++) {
		if ((GLuint)reg.current.t_state[k].obj.handle == texture) {
			reg.current.t_state[k].obj.handle = 0;
			set_unit(k);
			gl.glBindTexture(GL_TEXTURE_2D, 0);
		}
	}
	ci_hwlru_remove(item);
	item->flags &= ~4;
	item->hw_data = 0;
	process_get("__rend_proc")->unlock();
}

void gl_device_t::hw_flush()
{
	unsigned int v_count = reg.vpacket->driver->v_count(reg.vpacket);
	unsigned int i_count;
	if (reg.ipacket) {
		i_count = reg.proto->count;
		if (!i_count)
			i_count = reg.ipacket->driver->i_count(reg.ipacket);
	} else
		i_count = 0;
	lock_arrays(v_count);
	GLenum mode;
	switch (reg.proto->type) {
	case G_TRIANGLE_LIST:
		stats.tc += i_count ? i_count / 3 : v_count / 3;
		mode = GL_TRIANGLES;
		break;
	case G_TRIANGLE_STRIP:
		stats.tc += i_count ? i_count - 1 : v_count - 1;
		mode = GL_TRIANGLE_STRIP;
		break;
	case G_TRIANGLE_FAN:
		stats.tc += i_count ? i_count - 1 : v_count - 1;
		mode = GL_TRIANGLE_FAN;
		break;
	default:
		error("<gl> wrong geometry type");
		return;
	}
	if (i_count) {
		if (gl_range_elements.get_value()[0] != '0')
			gl.glDrawRangeElements(mode, 0, v_count - 1, i_count, GL_UNSIGNED_SHORT, reg.ipacket->driver->i_stream(reg.ipacket, reg.proto));
		else
			gl.glDrawElements(mode, i_count, GL_UNSIGNED_SHORT, reg.ipacket->driver->i_stream(reg.ipacket, reg.proto));
	} else
		gl.glDrawArrays(mode, 0, v_count);
}

void gl_device_t::modelview_set(const matrix_t *matrix)
{
	matrix_t m;
	if (projection_mode == PM_FRUSTUM) {
		mult_matrix_matrix_no(&m, *matrix, *rend_camera_matrix());
		mult_matrix_matrix_lo(&m, m, *(const matrix_t *)flip_z);
	} else
		mult_matrix_matrix_lo(&m, *matrix, *(const matrix_t *)flip_z);
	gl.glMatrixMode(GL_MODELVIEW);
	gl.glLoadMatrixf((const GLfloat *)&m);
}

void gl_device_t::modelview_identity()
{
	gl.glMatrixMode(GL_MODELVIEW);
	gl.glLoadMatrixf(flip_z);
}

void gl_device_t::modelview_get(matrix_t *matrix)
{
}

void gl_device_t::viewport(rect_t *rect)
{
	r_device_t::viewport(rect);
	gl.glViewport((GLint)rect->l, (GLint)rect->b, (GLsizei)(rect->r - rect->l), (GLsizei)(rect->t - rect->b));
}

void gl_device_t::line(unsigned long color, const vec3_t &a, const vec3_t &b)
{
	vec3_t points[2] = { a, b };
	line_strip(color, points, 2);
}

void gl_device_t::line_strip(unsigned long color, const vec3_t *points, int count)
{
	r_state_t state;
	reset_state(&state);
	modelview_set(rend_get_matrix());
	state.r_state.primary = color;
	state.r_state.depth.enabled = true;
	state.s_state.vertex_state = true;
	state.s_state.vertex_ptr = (void *)points;
	update_state(&state, 0xf);
	gl.glDrawArrays(GL_LINE_STRIP, 0, count);
}

void gl_device_t::prune_v()
{
}

void gl_device_t::recache_i()
{
}

void gl_device_t::begin_frame()
{
}

void gl_device_t::end_frame()
{
}

void gl_device_t::set_client_unit(unsigned int unit)
{
	if (reg.current.s_state.client_unit != unit) {
		gl.glActiveTextureARB(unit + GL_TEXTURE0_ARB);
		reg.current.s_state.client_unit = unit;
	}
}

void gl_device_t::set_unit(unsigned int unit)
{
	if (reg.current.s_state.unit != unit) {
		gl.glClientActiveTextureARB(unit + GL_TEXTURE0_ARB);
		reg.current.s_state.unit = unit;
	}
}

void gl_device_t::lock_arrays(int count)
{
	if (!arrays_locked && gl_cva.get_value()[0] != '0') {
		gl.glLockArraysEXT(0, count);
		arrays_locked = true;
	}
}

void gl_device_t::unlock_arrays()
{
	if (arrays_locked) {
		gl.glUnlockArraysEXT();
		arrays_locked = false;
	}
}

void gl_device_t::update_state(r_state_t *state, unsigned int mask)
{
	if (mask & 2)
		update_client_state(state);
	if (mask & 1)
		update_render_state(state);
	if (mask & 8)
		update_lights(state);
}

void gl_device_t::hw_pass_context(unsigned int stream)
{
}

void gl_device_t::unk_57(int, int, int, int)
{
}

void gl_device_t::unk_58(int)
{
}

void gl_device_t::unk_59(int)
{
}

void gl_device_t::unk_60(int, int)
{
}

void gl_device_t::unk_61(int)
{
}

void gl_device_t::unk_62(int)
{
}

void gl_device_t::unk_63(int)
{
}

void gl_device_t::unk_64(int, int)
{
}

void gl_device_t::unk_65(int, int, int, int)
{
}

void gl_device_t::unk_66(int)
{
}

void gl_device_t::unk_67(int, int)
{
}

void gl_device_t::unk_68(int)
{
}

void gl_device_t::unk_69(int, int)
{
}

#define READ_PROC(proc) *(FARPROC *)&device->gl.proc = GetProcAddress(gl_lib, #proc);

extern "C" __declspec(dllexport) bool gl_read(gl_device_t *device, const char *file_name)
{
	gl_lib = LoadLibrary(file_name);
	if (gl_lib) {
		READ_PROC(wglCopyContext)
		READ_PROC(wglCreateContext)
		READ_PROC(wglCreateLayerContext)
		READ_PROC(wglDeleteContext)
		READ_PROC(wglGetCurrentContext)
		READ_PROC(wglGetCurrentDC)
		READ_PROC(wglGetProcAddress)
		READ_PROC(wglMakeCurrent)
		READ_PROC(wglShareLists)
		READ_PROC(wglUseFontBitmapsA)
		READ_PROC(wglUseFontBitmapsW)
		READ_PROC(wglDescribeLayerPlane)
		READ_PROC(wglSetLayerPaletteEntries)
		READ_PROC(wglGetLayerPaletteEntries)
		READ_PROC(wglRealizeLayerPalette)
		READ_PROC(wglSwapLayerBuffers)
		READ_PROC(wglChoosePixelFormat)
		READ_PROC(wglSetPixelFormat)
		READ_PROC(wglGetPixelFormat)
		READ_PROC(wglDescribePixelFormat)
		READ_PROC(wglSwapBuffers)
		READ_PROC(wglSwapIntervalEXT)
		READ_PROC(glAccum)
		READ_PROC(glAlphaFunc)
		READ_PROC(glAreTexturesResident)
		READ_PROC(glArrayElement)
		READ_PROC(glBegin)
		READ_PROC(glBindTexture)
		READ_PROC(glBitmap)
		READ_PROC(glBlendFunc)
		READ_PROC(glCallList)
		READ_PROC(glCallLists)
		READ_PROC(glClear)
		READ_PROC(glClearAccum)
		READ_PROC(glClearColor)
		READ_PROC(glClearDepth)
		READ_PROC(glClearIndex)
		READ_PROC(glClearStencil)
		READ_PROC(glClipPlane)
		READ_PROC(glColor3b)
		READ_PROC(glColor3bv)
		READ_PROC(glColor3d)
		READ_PROC(glColor3dv)
		READ_PROC(glColor3f)
		READ_PROC(glColor3fv)
		READ_PROC(glColor3i)
		READ_PROC(glColor3iv)
		READ_PROC(glColor3s)
		READ_PROC(glColor3sv)
		READ_PROC(glColor3ub)
		READ_PROC(glColor3ubv)
		READ_PROC(glColor3ui)
		READ_PROC(glColor3uiv)
		READ_PROC(glColor3us)
		READ_PROC(glColor3usv)
		READ_PROC(glColor4b)
		READ_PROC(glColor4bv)
		READ_PROC(glColor4d)
		READ_PROC(glColor4dv)
		READ_PROC(glColor4f)
		READ_PROC(glColor4fv)
		READ_PROC(glColor4i)
		READ_PROC(glColor4iv)
		READ_PROC(glColor4s)
		READ_PROC(glColor4sv)
		READ_PROC(glColor4ub)
		READ_PROC(glColor4ubv)
		READ_PROC(glColor4ui)
		READ_PROC(glColor4uiv)
		READ_PROC(glColor4us)
		READ_PROC(glColor4usv)
		READ_PROC(glColorMask)
		READ_PROC(glColorMaterial)
		READ_PROC(glColorPointer)
		READ_PROC(glCopyPixels)
		READ_PROC(glCopyTexImage1D)
		READ_PROC(glCopyTexImage2D)
		READ_PROC(glCopyTexSubImage1D)
		READ_PROC(glCopyTexSubImage2D)
		READ_PROC(glCullFace)
		READ_PROC(glDeleteLists)
		READ_PROC(glDeleteTextures)
		READ_PROC(glDepthFunc)
		READ_PROC(glDepthMask)
		READ_PROC(glDepthRange)
		READ_PROC(glDisable)
		READ_PROC(glDisableClientState)
		READ_PROC(glDrawArrays)
		READ_PROC(glDrawBuffer)
		READ_PROC(glDrawElements)
		READ_PROC(glDrawPixels)
		READ_PROC(glEdgeFlag)
		READ_PROC(glEdgeFlagPointer)
		READ_PROC(glEdgeFlagv)
		READ_PROC(glEnable)
		READ_PROC(glEnableClientState)
		READ_PROC(glEnd)
		READ_PROC(glEndList)
		READ_PROC(glEvalCoord1d)
		READ_PROC(glEvalCoord1dv)
		READ_PROC(glEvalCoord1f)
		READ_PROC(glEvalCoord1fv)
		READ_PROC(glEvalCoord2d)
		READ_PROC(glEvalCoord2dv)
		READ_PROC(glEvalCoord2f)
		READ_PROC(glEvalCoord2fv)
		READ_PROC(glEvalMesh1)
		READ_PROC(glEvalMesh2)
		READ_PROC(glEvalPoint1)
		READ_PROC(glEvalPoint2)
		READ_PROC(glFeedbackBuffer)
		READ_PROC(glFinish)
		READ_PROC(glFlush)
		READ_PROC(glFogf)
		READ_PROC(glFogfv)
		READ_PROC(glFogi)
		READ_PROC(glFogiv)
		READ_PROC(glFrontFace)
		READ_PROC(glFrustum)
		READ_PROC(glGenLists)
		READ_PROC(glGenTextures)
		READ_PROC(glGetBooleanv)
		READ_PROC(glGetClipPlane)
		READ_PROC(glGetDoublev)
		READ_PROC(glGetError)
		READ_PROC(glGetFloatv)
		READ_PROC(glGetIntegerv)
		READ_PROC(glGetLightfv)
		READ_PROC(glGetLightiv)
		READ_PROC(glGetMapdv)
		READ_PROC(glGetMapfv)
		READ_PROC(glGetMapiv)
		READ_PROC(glGetMaterialfv)
		READ_PROC(glGetMaterialiv)
		READ_PROC(glGetPixelMapfv)
		READ_PROC(glGetPixelMapuiv)
		READ_PROC(glGetPixelMapusv)
		READ_PROC(glGetPointerv)
		READ_PROC(glGetPolygonStipple)
		READ_PROC(glGetString)
		READ_PROC(glGetTexEnvfv)
		READ_PROC(glGetTexEnviv)
		READ_PROC(glGetTexGendv)
		READ_PROC(glGetTexGenfv)
		READ_PROC(glGetTexGeniv)
		READ_PROC(glGetTexImage)
		READ_PROC(glGetTexLevelParameterfv)
		READ_PROC(glGetTexLevelParameteriv)
		READ_PROC(glGetTexParameterfv)
		READ_PROC(glGetTexParameteriv)
		READ_PROC(glHint)
		READ_PROC(glIndexMask)
		READ_PROC(glIndexPointer)
		READ_PROC(glIndexd)
		READ_PROC(glIndexdv)
		READ_PROC(glIndexf)
		READ_PROC(glIndexfv)
		READ_PROC(glIndexi)
		READ_PROC(glIndexiv)
		READ_PROC(glIndexs)
		READ_PROC(glIndexsv)
		READ_PROC(glIndexub)
		READ_PROC(glIndexubv)
		READ_PROC(glInitNames)
		READ_PROC(glInterleavedArrays)
		READ_PROC(glIsEnabled)
		READ_PROC(glIsList)
		READ_PROC(glIsTexture)
		READ_PROC(glLightModelf)
		READ_PROC(glLightModelfv)
		READ_PROC(glLightModeli)
		READ_PROC(glLightModeliv)
		READ_PROC(glLightf)
		READ_PROC(glLightfv)
		READ_PROC(glLighti)
		READ_PROC(glLightiv)
		READ_PROC(glLineStipple)
		READ_PROC(glLineWidth)
		READ_PROC(glListBase)
		READ_PROC(glLoadIdentity)
		READ_PROC(glLoadMatrixd)
		READ_PROC(glLoadMatrixf)
		READ_PROC(glLoadName)
		READ_PROC(glLogicOp)
		READ_PROC(glMap1d)
		READ_PROC(glMap1f)
		READ_PROC(glMap2d)
		READ_PROC(glMap2f)
		READ_PROC(glMapGrid1d)
		READ_PROC(glMapGrid1f)
		READ_PROC(glMapGrid2d)
		READ_PROC(glMapGrid2f)
		READ_PROC(glMaterialf)
		READ_PROC(glMaterialfv)
		READ_PROC(glMateriali)
		READ_PROC(glMaterialiv)
		READ_PROC(glMatrixMode)
		READ_PROC(glMultMatrixd)
		READ_PROC(glMultMatrixf)
		READ_PROC(glNewList)
		READ_PROC(glNormal3b)
		READ_PROC(glNormal3bv)
		READ_PROC(glNormal3d)
		READ_PROC(glNormal3dv)
		READ_PROC(glNormal3f)
		READ_PROC(glNormal3fv)
		READ_PROC(glNormal3i)
		READ_PROC(glNormal3iv)
		READ_PROC(glNormal3s)
		READ_PROC(glNormal3sv)
		READ_PROC(glNormalPointer)
		READ_PROC(glOrtho)
		READ_PROC(glPassThrough)
		READ_PROC(glPixelMapfv)
		READ_PROC(glPixelMapuiv)
		READ_PROC(glPixelMapusv)
		READ_PROC(glPixelStoref)
		READ_PROC(glPixelStorei)
		READ_PROC(glPixelTransferf)
		READ_PROC(glPixelTransferi)
		READ_PROC(glPixelZoom)
		READ_PROC(glPointSize)
		READ_PROC(glPolygonMode)
		READ_PROC(glPolygonOffset)
		READ_PROC(glPolygonStipple)
		READ_PROC(glPopAttrib)
		READ_PROC(glPopClientAttrib)
		READ_PROC(glPopMatrix)
		READ_PROC(glPopName)
		READ_PROC(glPrioritizeTextures)
		READ_PROC(glPushAttrib)
		READ_PROC(glPushClientAttrib)
		READ_PROC(glPushMatrix)
		READ_PROC(glPushName)
		READ_PROC(glRasterPos2d)
		READ_PROC(glRasterPos2dv)
		READ_PROC(glRasterPos2f)
		READ_PROC(glRasterPos2fv)
		READ_PROC(glRasterPos2i)
		READ_PROC(glRasterPos2iv)
		READ_PROC(glRasterPos2s)
		READ_PROC(glRasterPos2sv)
		READ_PROC(glRasterPos3d)
		READ_PROC(glRasterPos3dv)
		READ_PROC(glRasterPos3f)
		READ_PROC(glRasterPos3fv)
		READ_PROC(glRasterPos3i)
		READ_PROC(glRasterPos3iv)
		READ_PROC(glRasterPos3s)
		READ_PROC(glRasterPos3sv)
		READ_PROC(glRasterPos4d)
		READ_PROC(glRasterPos4dv)
		READ_PROC(glRasterPos4f)
		READ_PROC(glRasterPos4fv)
		READ_PROC(glRasterPos4i)
		READ_PROC(glRasterPos4iv)
		READ_PROC(glRasterPos4s)
		READ_PROC(glRasterPos4sv)
		READ_PROC(glReadBuffer)
		READ_PROC(glReadPixels)
		READ_PROC(glRectd)
		READ_PROC(glRectdv)
		READ_PROC(glRectf)
		READ_PROC(glRectfv)
		READ_PROC(glRecti)
		READ_PROC(glRectiv)
		READ_PROC(glRects)
		READ_PROC(glRectsv)
		READ_PROC(glRenderMode)
		READ_PROC(glRotated)
		READ_PROC(glRotatef)
		READ_PROC(glScaled)
		READ_PROC(glScalef)
		READ_PROC(glScissor)
		READ_PROC(glSelectBuffer)
		READ_PROC(glShadeModel)
		READ_PROC(glStencilFunc)
		READ_PROC(glStencilMask)
		READ_PROC(glStencilOp)
		READ_PROC(glTexCoord1d)
		READ_PROC(glTexCoord1dv)
		READ_PROC(glTexCoord1f)
		READ_PROC(glTexCoord1fv)
		READ_PROC(glTexCoord1i)
		READ_PROC(glTexCoord1iv)
		READ_PROC(glTexCoord1s)
		READ_PROC(glTexCoord1sv)
		READ_PROC(glTexCoord2d)
		READ_PROC(glTexCoord2dv)
		READ_PROC(glTexCoord2f)
		READ_PROC(glTexCoord2fv)
		READ_PROC(glTexCoord2i)
		READ_PROC(glTexCoord2iv)
		READ_PROC(glTexCoord2s)
		READ_PROC(glTexCoord2sv)
		READ_PROC(glTexCoord3d)
		READ_PROC(glTexCoord3dv)
		READ_PROC(glTexCoord3f)
		READ_PROC(glTexCoord3fv)
		READ_PROC(glTexCoord3i)
		READ_PROC(glTexCoord3iv)
		READ_PROC(glTexCoord3s)
		READ_PROC(glTexCoord3sv)
		READ_PROC(glTexCoord4d)
		READ_PROC(glTexCoord4dv)
		READ_PROC(glTexCoord4f)
		READ_PROC(glTexCoord4fv)
		READ_PROC(glTexCoord4i)
		READ_PROC(glTexCoord4iv)
		READ_PROC(glTexCoord4s)
		READ_PROC(glTexCoord4sv)
		READ_PROC(glTexCoordPointer)
		READ_PROC(glTexEnvf)
		READ_PROC(glTexEnvfv)
		READ_PROC(glTexEnvi)
		READ_PROC(glTexEnviv)
		READ_PROC(glTexGend)
		READ_PROC(glTexGendv)
		READ_PROC(glTexGenf)
		READ_PROC(glTexGenfv)
		READ_PROC(glTexGeni)
		READ_PROC(glTexGeniv)
		READ_PROC(glTexImage1D)
		READ_PROC(glTexImage2D)
		READ_PROC(glTexParameterf)
		READ_PROC(glTexParameterfv)
		READ_PROC(glTexParameteri)
		READ_PROC(glTexParameteriv)
		READ_PROC(glTexSubImage1D)
		READ_PROC(glTexSubImage2D)
		READ_PROC(glTranslated)
		READ_PROC(glTranslatef)
		READ_PROC(glVertex2d)
		READ_PROC(glVertex2dv)
		READ_PROC(glVertex2f)
		READ_PROC(glVertex2fv)
		READ_PROC(glVertex2i)
		READ_PROC(glVertex2iv)
		READ_PROC(glVertex2s)
		READ_PROC(glVertex2sv)
		READ_PROC(glVertex3d)
		READ_PROC(glVertex3dv)
		READ_PROC(glVertex3f)
		READ_PROC(glVertex3fv)
		READ_PROC(glVertex3i)
		READ_PROC(glVertex3iv)
		READ_PROC(glVertex3s)
		READ_PROC(glVertex3sv)
		READ_PROC(glVertex4d)
		READ_PROC(glVertex4dv)
		READ_PROC(glVertex4f)
		READ_PROC(glVertex4fv)
		READ_PROC(glVertex4i)
		READ_PROC(glVertex4iv)
		READ_PROC(glVertex4s)
		READ_PROC(glVertex4sv)
		READ_PROC(glVertexPointer)
		READ_PROC(glViewport)
		READ_PROC(glArrayElementEXT)
		READ_PROC(glDrawArraysEXT)
		READ_PROC(glVertexPointerEXT)
		READ_PROC(glNormalPointerEXT)
		READ_PROC(glColorPointerEXT)
		READ_PROC(glIndexPointerEXT)
		READ_PROC(glTexCoordPointerEXT)
		READ_PROC(glEdgeFlagPointerEXT)
		READ_PROC(glGetPointervEXT)
		READ_PROC(glArrayElementArrayEXT)
		READ_PROC(glAddSwapHintRectWIN)
		READ_PROC(glColorTableEXT)
		READ_PROC(glDrawRangeElements)
		READ_PROC(glCompressedTexImage3DARB)
		READ_PROC(glCompressedTexImage2DARB)
		READ_PROC(glCompressedTexImage1DARB)
		*(FARPROC *)&device->gl.glCompressedTexSubImage3DARB = GetProcAddress(gl_lib, "glCompressedTexImage3DARB");  // sic
		*(FARPROC *)&device->gl.glCompressedTexSubImage2DARB = GetProcAddress(gl_lib, "glCompressedTexImage2DARB");  // sic
		*(FARPROC *)&device->gl.glCompressedTexSubImage1DARB = GetProcAddress(gl_lib, "glCompressedTexImage1DARB");  // sic
		READ_PROC(glGetCompressedTexImageARB)
		return true;
	}
	return false;
}

bool gl_free()
{
	if (gl_lib) {
		FreeLibrary(gl_lib);
		gl_lib = 0;
	}
	return true;
}
