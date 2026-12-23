// gl.dll: OpenGL renderer.
// Names of the virtual functions come from r_device_t (CodeView), gl_read from an export; private names are ours.
#include "plugins/basedefs.h"
#include "plugins/gl_device.h"
#include "plugins/cvar_def.h"
#include "p3/p3_image.h"
#include "p3/if_core.h"
#include <malloc.h>

bool gl_set_gamma(cvar_t *cvar, const char *value);
bool gl_set_sync(cvar_t *cvar, const char *value);
bool gl_set_wireframe(cvar_t *cvar, const char *value);

// OpenGL constants, indexed by p_st from the first value of each group.
static int blend_modes[] = {
	GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_DST_COLOR, GL_SRC_ALPHA, GL_DST_ALPHA,
	GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR, GL_ONE_MINUS_DST_ALPHA, GL_ONE_MINUS_DST_COLOR,
};
static int filter_modes[] = {
	GL_NEAREST, GL_LINEAR, GL_NEAREST_MIPMAP_NEAREST, GL_NEAREST_MIPMAP_LINEAR, GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_LINEAR,
};
// In the order of equal_func_t, not of p_st: GEQUAL, GREATER and NOTEQUAL are mixed up in the original.
static int compare_funcs[] = { GL_ALWAYS, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_NOTEQUAL, GL_GEQUAL, GL_GREATER, GL_NEVER };
static int cull_modes[] = { GL_FRONT, GL_BACK };
static int fog_modes[] = { GL_LINEAR, GL_EXP, GL_EXP2 };
static int combine_ops[] = { GL_REPLACE, GL_MODULATE, GL_ADD, GL_ADD_SIGNED_EXT, GL_INTERPOLATE_EXT };
static int combine_sources[] = { GL_ZERO, GL_PRIMARY_COLOR_EXT, GL_TEXTURE, GL_CONSTANT_EXT, GL_PREVIOUS_EXT };
static int combine_operands[] = { GL_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR, GL_ONE_MINUS_SRC_ALPHA };
static int texgen_modes[] = { GL_OBJECT_LINEAR, GL_EYE_LINEAR, GL_SPHERE_MAP };
static int texgen_coords[] = { GL_S, GL_T, GL_R, GL_Q };
static int texgen_caps[] = { GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R, GL_TEXTURE_GEN_Q };
static int polygon_modes[] = { GL_POINT, GL_LINE, GL_FILL };
static int wrap_coords[] = { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T };

static const char *device_name = "OpenGL";
static const char *device_ref_name = "gl";

static cvar_t gl_hw = { "gl_hw", "<unknown>", 2, 0, false, true };
static cvar_t gl_vendor = { "gl_vendor", "<unknown>", 2, 0, false, true };
static cvar_t gl_version = { "gl_version", "<unknown>", 2, 0, false, true };
static cvar_t gl_extensions = { "gl_extensions", "<unknown>", 2, 0, false, true };
static cvar_t gl_fullscreen = { "gl_fullscreen", "1", 0, 0, true };
static cvar_t gl_gamma = { "gl_gamma", "1.0", 1, gl_set_gamma, true };
static cvar_t gl_tex_quality = { "gl_tex_quality", "0", 0, 0, true };
static cvar_t gl_tex_detail = { "gl_tex_detail", "0", 0, 0, true };
static cvar_t gl_tex_filter = { "gl_tex_filter", "4", 0, 0, true };
static cvar_t gl_displayrefresh = { "gl_displayrefresh", "0", 0, 0, true };
static cvar_t gl_sync = { "gl_sync", "0", 0, gl_set_sync, true };
static cvar_t gl_ext_multitexture = { "gl_ext_multitexture", "1", 0, 0, true };
static cvar_t gl_cva = { "gl_cva", "1", 0, 0, true };
static cvar_t gl_automip = { "gl_automip", "1", 0, 0, true };
static cvar_t gl_compress = { "gl_compress", "0", 0, 0, true };
static cvar_t gl_compress_s3tc = { "gl_compress_s3tc", "0", 0, 0, true };
static cvar_t gl_ext_edge_clamp = { "gl_ext_edge_clamp", "1", 0, 0, true };
static cvar_t gl_ext_env_add = { "gl_ext_env_add", "1", 0, 0, true };
static cvar_t gl_range_elements = { "gl_range_elements", "0", 0, 0, true };
static cvar_t gl_lod_bias = { "gl_lod_bias", "1", 0, 0, true };
static cvar_t gl_wireframe = { "gl_wireframe", "0", 0, gl_set_wireframe, false };
static cvar_t gl_acc_envmap = { "gl_acc_envmap", "1", 0, 0, true };
static cvar_t gl_acc_tmatrix = { "gl_acc_tmatrix", "1", 0, 0, true };


static const float flip_z[16] = {
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, -1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f,
};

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

bool gl_set_wireframe(cvar_t *cvar, const char *value)
{
	gl_device_t *device = (gl_device_t *)cvar->user;
	if (!device)
		return false;
	device->draw_wireframe = v_atoi(value) != 0;
	return true;
}


bool gl_set_gamma(cvar_t *cvar, const char *value)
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

bool gl_set_sync(cvar_t *cvar, const char *value)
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

static int gl_major, gl_minor;  // version of the driver

static inline void cvar_force(cvar_t *cvar, char value)
{
	cvar->read_only = true;
	((char *)cvar->def_value)[0] = value;
}

// Opens the display mode chosen by mode_set. keep_window: the window of the last mode is still there.
// The choice of the pixel format stands in a loop that never repeats, because a failed choice leaves by goto: without the loop the three
// error blocks do not stand behind the one of SetPixelFormat, and the end of the loop reads use_gdi. Its condition is ours.
bool gl_device_t::mode_init(bool windowed, bool keep_window)
{
	bool ok = false;
	DEVMODE dm;
	r_device_t::mode_init(windowed, keep_window);
	r_renderer_t *renderer = current_renderer;
	r_mode_t *mode = renderer->current_mode;
	renderer->is_windowed = windowed;
	HWND window;
	PIXELFORMATDESCRIPTOR pfd;
	int index;
	if (!keep_window) {
		state = HS_stopped;
		hw_context_t new_context = *hw_get_context();
		window = core_create_context_gwindow();
		new_context.window = window;
		hw_set_new_context(&new_context);
		state = HS_running;
	} else
		window = hw_get_context()->window;
	renderer->use_gdi = true;
	do {
		if (!windowed) {
			memset(&dm, 0, sizeof(dm));
			dm.dmSize = sizeof(dm);
			dm.dmPelsWidth = mode->x_res;
			dm.dmPelsHeight = mode->y_res;
			dm.dmBitsPerPel = mode->color_bits;
			dm.dmDisplayFrequency = v_max(v_atoi(gl_displayrefresh.get_value()), 0);
			dm.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
			RECT rect = { 0, 0, mode->x_res, mode->y_res };
			if (ChangeDisplaySettings(&dm, CDS_FULLSCREEN) != DISP_CHANGE_SUCCESSFUL) {
				error("<gl> CDS: failure");
				goto done;
			}
			message("<gl> CDS: ok");
			ShowCursor(FALSE);
			SetWindowPos(window, HWND_NOTOPMOST, rect.left, rect.top, rect.right, rect.bottom, SWP_SHOWWINDOW);
			rend_set_window_pos(0, 0, mode->x_res, mode->y_res);
		}

		memset(&pfd, 0, sizeof(pfd));
		pfd.nSize = sizeof(pfd);
		pfd.nVersion = 1;
		pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
		pfd.dwLayerMask = PFD_MAIN_PLANE;
		pfd.iPixelType = PFD_TYPE_RGBA;
		pfd.cColorBits = mode->color_bits;
		pfd.cDepthBits = mode->depth_bits;
		pfd.cAccumBits = mode->alpha_bits;
		pfd.cStencilBits = mode->stencil_bits;
		dc = GetDC(window);
		message("<gl> ChoosePixelFormat (cbits: %d, dbits: %d, abits: %d)", mode->color_bits, mode->depth_bits, mode->alpha_bits);
		if (renderer->use_gdi) {
			index = ChoosePixelFormat(dc, &pfd);
			if (!index) {
				error("<gl> ChoosePixelFormat: failed");
				goto done;
			}
			message("<gl> ChoosePixelFormat: ok");
		} else {
			index = gl.wglChoosePixelFormat(dc, &pfd);
			if (!index) {
				error("<gl> wglChoosePixelFormat: failed");
				goto done;
			}
			message("<gl> wglChoosePixelFormat: ok");
		}
		if (renderer->use_gdi)
			DescribePixelFormat(dc, index, sizeof(pfd), &pfd);
		else
			gl.wglDescribePixelFormat(dc, index, sizeof(pfd), &pfd);
	} while (renderer->use_gdi && !index);
	if (renderer->use_gdi) {
		if (!SetPixelFormat(dc, index, &pfd)) {
			error("<gl> SetPixelFormat: failed (0x%x)", GetLastError());
			goto done;
		}
		message("<gl> SetPixelFormat: ok");
	} else {
		if (!gl.wglSetPixelFormat(dc, index, &pfd)) {
			error("<gl> wglSetPixelFormat: failed");
			goto done;
		}
		message("<gl> wglSetPixelFormat: ok");
	}
	context = gl.wglCreateContext(dc);
	if (!context)
		goto done;
	if (!gl.wglMakeCurrent(dc, context))
		goto done;

	gl.glDrawBuffer(GL_BACK);
	gl.glAlphaFunc(GL_GEQUAL, 0.0f);
	gl.glDepthFunc(GL_LEQUAL);
	gl.glShadeModel(GL_SMOOTH);
	gl.glEnable(GL_DEPTH_TEST);
	gl.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	gl.glEnable(GL_TEXTURE_2D);
	gl.glEnable(GL_DITHER);
	gl.glHint(GL_FOG_HINT, GL_NICEST);
	gl.glFrontFace(GL_CW);
	gl.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gl.glMatrixMode(GL_MODELVIEW);
	gl.glLoadIdentity();
	gl.glDisable(GL_CULL_FACE);
	memset(&reg.current, 0, sizeof(reg.current));
	reset_state(&reg.current);
	gl.glGetIntegerv(GL_MAX_TEXTURE_SIZE, (GLint *)&renderer->max_texture_size);
	message("<gl> GL_max_texture_size: %d", renderer->max_texture_size);
	gl_hw.ptr((const char *)gl.glGetString(GL_RENDERER));
	gl_vendor.ptr((const char *)gl.glGetString(GL_VENDOR));
	gl_version.ptr((const char *)gl.glGetString(GL_VERSION));
	extensions_init();
	gl_sync.user = this;
	gl_sync.set(gl_sync.get_value());
	if (!current_renderer->is_windowed) {
		renderer->gamma_altered = GetDeviceGammaRamp(dc, renderer->old_gamma_table) != 0;
		if (renderer->gamma_altered) {
			message("<gl> using hardware gamma correction");
			gl_gamma.user = this;
			gl_gamma.set(gl_gamma.get_value());
			gl_gamma.read_only = false;
		} else
			gl_gamma.read_only = true;
	} else {
		renderer->gamma_altered = false;
		gl_gamma.read_only = true;
	}
	gl_wireframe.user = this;
	ok = true;
done:
	device_valid = true;
	message("<gl> swap & clear");
	gl.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	swap_buffers();
	message("<gl> mode init finished ...");
	return ok;
}

void gl_device_t::extensions_init()
{
	arg_t version;
	version.separate(gl_version.get_value(), '.', -1, true, false);
	gl_major = v_atoi(version.argv[0]);
	gl_minor = v_atoi(version.argv[1]);

	const char *extensions = (const char *)gl.glGetString(GL_EXTENSIONS);
	gl_extensions.ptr(extensions);
	message("<gl> GL_extensions: %s", extensions);
	if (!extensions) {
		message("<gl> received (NULL) extension string");
		return;
	}

	const char *name;
	if (strstr(extensions, name = "GL_ARB_multitexture") || (name = "multitexturing", gl_minor >= 2)) {
		message("<gl> taking advantage of '%s'", name);
		gl.glGetIntegerv(GL_MAX_TEXTURE_UNITS_ARB, (GLint *)&tmu_count);
		message("<gl> textureunit count : %d", tmu_count);
		*(PROC *)&gl.glActiveTextureARB = gl.wglGetProcAddress("glActiveTextureARB");
		*(PROC *)&gl.glClientActiveTextureARB = gl.wglGetProcAddress("glClientActiveTextureARB");
	} else
		cvar_force(&gl_ext_multitexture, '0');

	if (strstr(extensions, name = "GL_EXT_texture_edge_clamp") || (name = "texture_edge_clamp", gl_minor >= 2)) {
		message("<gl> taking advantage of '%s'", name);
		gl_ext_edge_clamp.read_only = false;
		((char *)gl_ext_edge_clamp.def_value)[0] = '1';
	} else if (strstr(extensions, "GL_SGIS_texture_edge_clamp")) {
		message("<gl> taking advantage of '%s'", "GL_SGIS_texture_edge_clamp");
		gl_ext_edge_clamp.read_only = false;
		((char *)gl_ext_edge_clamp.value)[0] = '1';
	} else {
		((char *)gl_ext_edge_clamp.def_value)[0] = '0';
		gl_ext_edge_clamp.read_only = true;
	}

	if (strstr(extensions, "GL_EXT_compiled_vertex_array")) {
		message("<gl> taking advantage of '%s'", "GL_EXT_compiled_vertex_array");
		*(PROC *)&gl.glLockArraysEXT = gl.wglGetProcAddress("glLockArraysEXT");
		*(PROC *)&gl.glUnlockArraysEXT = gl.wglGetProcAddress("glUnlockArraysEXT");
		merge_size = 3000;
		message("<gl> max lock count : %d", merge_size);
		gl_cva.read_only = false;
	} else
		cvar_force(&gl_cva, '0');

	if (strstr(extensions, "GL_EXT_texture_env_add")) {
		message("<gl> taking advantage of '%s'", "GL_EXT_texture_env_add");
		gl_ext_env_add.read_only = false;
	} else
		cvar_force(&gl_ext_env_add, '0');

	if (strstr(extensions, "GL_SGIS_generate_mipmap")) {
		message("<gl> taking advantage of '%s'", "GL_SGIS_generate_mipmap");
	} else {
		gl_automip.read_only = true;
		((char *)gl_automip.value)[0] = '0';
		((char *)gl_automip.def_value)[0] = '0';
	}

	if (strstr(extensions, "GL_ARB_texture_compression")) {
		message("<gl> taking advantage of '%s'", "GL_ARB_texture_compression");
		gl_compress.read_only = false;
	} else
		cvar_force(&gl_compress, '0');

	if (strstr(extensions, name = "GL_EXT_texture_compression_s3tc")) {
		message("<gl> taking advantage of '%s'", name);
		cvar_force(&gl_compress_s3tc, '1');
	} else
		cvar_force(&gl_compress_s3tc, '0');

	if (gl.glDrawRangeElements || strstr(extensions, name = "GL_EXT_draw_range_elements")) {
		if (!gl.glDrawRangeElements) {
			message("<gl> taking advantage of '%s'", name);
			*(PROC *)&gl.glDrawRangeElements = gl.wglGetProcAddress("glDrawRangeElementsEXT");
		}
		cvar_force(&gl_range_elements, '0');
	} else
		cvar_force(&gl_range_elements, '0');

	if (strstr(extensions, "GL_EXT_texture_lod_bias")) {
		message("<gl> taking advantage of '%s'", "GL_EXT_texture_lod_bias");
		gl_lod_bias.read_only = false;
		((char *)gl_lod_bias.def_value)[0] = '1';
	} else
		cvar_force(&gl_range_elements, '0');  // not gl_lod_bias: a slip of the original

	if (strstr(extensions, "WGL_EXT_swap_control")) {
		message("<gl> taking advantage of '%s'", "WGL_EXT_swap_control");
		*(PROC *)&gl.wglSwapIntervalEXT = gl.wglGetProcAddress("wglSwapIntervalEXT");
		gl.wglSwapIntervalEXT(0);
	} else
		gl.wglSwapIntervalEXT = 0;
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

void gl_device_t::get_image(void *image, rect_t *rect)
{
	int width = (int)(rect->r - rect->l);
	int height = (int)(rect->t - rect->b);
	gl.glReadPixels((GLint)rect->l, (GLint)rect->b, width, height, GL_RGB, GL_UNSIGNED_BYTE, image);
	hbmp_flip(RGB, width, height, image);
}

void gl_device_t::hw_load(c_item_t *item)
{
	hbmp_t *bmp;
	bool automip = false;
	bool deep = false;
	r_state_t::t_state_s *t = &reg.current.t_state[reg.current.s_state.unit];
	GLuint texture = (GLuint)item->hw_data;
	if (texture) {
		// only the changed part is loaded again
		gl.glBindTexture(GL_TEXTURE_2D, texture);
		t->obj.handle = (void *)texture;
		bmp = (hbmp_t *)(item->im_data ? item->im_data : ci_get_mem_nofail(item));
		int x, y, width, height;
		void *surface;
		unsigned int size;
		if ((bmp->flags & 0x1000) && bmp->change.r > bmp->change.l && bmp->change.b > bmp->change.t &&
			(size = (bmp->change.r - bmp->change.l) * (bmp->change.b - bmp->change.t) * 4) != 0) {
			width = bmp->change.r - bmp->change.l;
			height = bmp->change.b - bmp->change.t;
			x = bmp->change.l;
			y = bmp->change.t;
			surface = _alloca(size);
			hbmp_build_change((unsigned char *)surface, bmp, 1, 1);
		} else {
			width = bmp->x_size;
			height = bmp->y_size;
			surface = bmp->surface;
			x = 0;
			y = 0;
		}
		GLenum format;
		switch (bmp->type) {
		case RGBA:
			format = GL_RGBA;
			break;
		case RGB:
			format = GL_RGB;
			break;
		case BGRA:
			format = GL_BGRA_EXT;
			break;
		case BGR:
			format = GL_BGR_EXT;
			break;
		default:
			goto done;
		}
		gl.glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, format, GL_UNSIGNED_BYTE, surface);
		bmp->flags &= ~0x1000;
		item->flags |= 4;
	} else {
		bmp = (hbmp_t *)(item->im_data ? item->im_data : ci_get_mem_nofail(item));
		switch (t->obj.quality) {
		case P_AUTO:
			switch (gl_tex_quality.get_value()[0]) {
			case '0':
				deep = current_renderer->current_mode->color_bits == 32;
				break;
			case '1':
				deep = false;
				break;
			case '3':
				deep = true;
				break;
			}
			break;
		case P_HIGH:
			deep = true;
			break;
		default:
			deep = false;
			break;
		}
		gl.glGenTextures(1, &texture);
		gl.glBindTexture(GL_TEXTURE_2D, texture);
		t->obj.handle = (void *)texture;

		hbmp_t temp;
		hbmp_t *image;
		void *surface;
		if (hbmp_build_compatible(&temp, bmp, false)) {
			image = &temp;
			surface = _alloca(hbmp_mem_size(temp.x_size, temp.y_size, temp.mip_count, temp.type));
			build_surface(surface, &temp, bmp);
		} else {
			image = bmp;
			surface = bmp->surface;
		}
		int width = image->x_size;
		int height = image->y_size;
		int mip_count = image->mip_count;
		int detail = v_atoi(gl_tex_detail.get_value());
		int max_levels = bit_size(current_renderer->max_texture_size) + 1;
		int levels = bit_size(v_max(width, height)) + 1;
		int skip = levels > max_levels ? levels - max_levels : 0;
		int first, count;
		if (t->obj.flags & 0x20) {
			first = skip;
			count = 1;
		} else {
			first = v_min(detail, levels - 1);
			first = v_max(first, skip);
			count = levels - first;
			if (gl_automip.get_value()[0] != '0')
				automip = true;
		}

		GLenum format;
		GLint internal;
		switch (image->type) {
		case RGBA:
		case BGRA:
			format = image->type == RGBA ? GL_RGBA : GL_BGRA_EXT;
			if (image->flags & 1)
				internal = deep ? GL_RGB8 : GL_RGB5;
			else if (t->obj.flags & 0x80)
				internal = deep ? GL_RGBA8 : GL_RGB5_A1;
			else
				internal = deep ? GL_RGBA8 : GL_RGBA4;
			break;
		case RGB:
		case BGR:
			format = image->type == RGB ? GL_RGB : GL_BGR_EXT;
			internal = deep ? GL_RGB8 : GL_RGB5;
			break;
		default:
			error("<gl> unsupported image type");
			goto done;
		}
		if (gl_compress.get_value()[0] != '0' && !(t->obj.flags & 0x40)) {
			if (gl_compress_s3tc.get_value()[0] != '0') {
				switch (internal) {
				case GL_RGB5:
				case GL_RGB8:
					internal = GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
					break;
				case GL_RGB5_A1:
					internal = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
					break;
				case GL_RGBA4:
					internal = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
					break;
				case GL_RGBA8:
					internal = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
					break;
				}
			} else {
				switch (internal) {
				case GL_RGB5:
				case GL_RGB8:
					internal = GL_COMPRESSED_RGB_ARB;
					break;
				case GL_RGBA4:
				case GL_RGB5_A1:
				case GL_RGBA8:
					internal = GL_COMPRESSED_RGBA_ARB;
					break;
				}
			}
		}
		if (automip)
			gl.glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP_SGIS, GL_TRUE);

		mip_set_ptr(image, surface);
		for (int level = -first; level < count; level++) {
			if (level >= 0) {
				gl.glTexImage2D(GL_TEXTURE_2D, level, internal, mip_width, mip_height, 0, format, GL_UNSIGNED_BYTE, mip_surface);
				if (automip)
					break;
			}
			if (level + 1 < count) {
				if (mip_count == 1)
					mip_gen_next();
				else
					mip_skip_next();
			}
		}
		mip_destroy();

		for (int k = 0; k < 2; k++) {
			switch (t->obj.addr[k]) {
			case P_CLAMP:
				if (gl_ext_edge_clamp.get_value()[0] != '0')
					gl.glTexParameteri(GL_TEXTURE_2D, wrap_coords[k], GL_CLAMP_TO_EDGE_EXT);
				else
					gl.glTexParameteri(GL_TEXTURE_2D, wrap_coords[k], GL_CLAMP);
				break;
			case P_REPEAT:
				gl.glTexParameteri(GL_TEXTURE_2D, wrap_coords[k], GL_REPEAT);
				break;
			default:
				error("<gl> wrong texture address !!!");
				break;
			}
		}

		if (count == 1) {
			p_st min, mag;
			switch (t->obj.filter.min) {
			case FLT_LINEAR_MIPMAP_NEAREST:
				min = FLT_LINEAR;
				break;
			case FLT_LINEAR_MIPMAP_LINEAR:
				min = FLT_LINEAR;
				break;
			case FLT_DEFAULT:
				min = FLT_LINEAR;
				break;
			case FLT_NEAREST_MIPMAP_NEAREST:
				min = FLT_NEAREST;
				break;
			case FLT_NEAREST_MIPMAP_LINEAR:
				min = FLT_NEAREST;
				break;
			default:
				min = t->obj.filter.mag;
				break;
			}
			mag = t->obj.filter.mag;
			if (mag == FLT_DEFAULT)
				mag = FLT_LINEAR;
			gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_modes[min - FLT_NEAREST]);
			gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter_modes[mag - FLT_NEAREST]);
		} else {
			p_st min = t->obj.filter.min;
			if (min == FLT_DEFAULT)
				min = (p_st)(v_atoi(gl_tex_filter.get_value()) + FLT_NEAREST);
			p_st mag = t->obj.filter.mag != FLT_DEFAULT ? t->obj.filter.mag : FLT_LINEAR;
			gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_modes[min - FLT_NEAREST]);
			gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter_modes[mag - FLT_NEAREST]);
		}
		item->flags |= 4;
		item->hw_data = (void *)texture;
		ci_hwlru_add(item);
		process_get("__rend_proc")->lock();
	}
done:
	if (item->im_data)
		item->im_data = 0;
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
	unsigned int i_count = reg.ipacket ? (reg.proto->count ? reg.proto->count : reg.ipacket->driver->i_count(reg.ipacket)) : 0;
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

// Fetches the vertex streams of one pass and enters those that stay in system memory in the state of the pass.
void gl_device_t::recache_v(unsigned int pass)
{
	static const int stream_order[5] = { 1, 2, 3, 4, 5 };
	cspass_t *cpass = &reg.cshader->pass[pass];
	reg.d_stream = reg.v_stream = reg.n_stream = reg.c_stream[0] = reg.c_stream[1] = 0;
	r_state_t *state = &reg.state[pass];
	for (unsigned int k = 0; k < 5; k++) {
		int sid = stream_order[k];
		cspass_t::s_t *s = &cpass->s[sid];
		if (s->size) {
			if (sid >= 4 && sid <= 7)
				reg.layer = sid - 4;
			gprocess(s);
		}
	}
	if (reg.v_stream && reg.v_stream->hw && !reg.v_stream->gen) {
		state->s_state.vertex_ptr = reg.v_stream->src;
		state->s_state.vertex_state = true;
	}
	if (reg.d_stream) {
		if (reg.d_stream->hw) {
			if (!reg.d_stream->gen) {
				state->s_state.diffuse_ptr = reg.d_stream->src;
				state->s_state.diffuse_state = true;
			}
		} else if (reg.d_stream->count == 1)
			state->r_state.primary = *(unsigned long *)reg.d_stream->src;
	}
	if (reg.n_stream && reg.n_stream->hw && !reg.n_stream->gen) {
		state->s_state.normal_ptr = reg.n_stream->src;
		state->s_state.normal_state = true;
	}
	for (unsigned int layer = 0; layer < reg.cshader->pass[pass].layer_count; layer++) {
		r_stream_t *stream = reg.c_stream[layer];
		if (stream && stream->hw) {
			if (!stream->gen) {
				state->s_state.texcoord_ptr[layer] = stream->src;
				state->s_state.texcoord_state[layer] = true;
			}
			if (!stream->matrix.identity) {
				state->t_state[layer].matrix.m = stream->matrix.m;
				state->t_state[layer].matrix.identity = false;
			}
		}
	}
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
		gl.glClientActiveTextureARB(unit + GL_TEXTURE0_ARB);
		reg.current.s_state.client_unit = unit;
	}
}

void gl_device_t::set_unit(unsigned int unit)
{
	if (reg.current.s_state.unit != unit) {
		gl.glActiveTextureARB(unit + GL_TEXTURE0_ARB);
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

// Sets one value of the texture environment when it differs from the current one.
#define SET_TEXENV(field, name, value) \
	if (t->texenv.field != current->texenv.field) { \
		gl.glTexEnvi(GL_TEXTURE_ENV, name, value); \
		current->texenv.field = t->texenv.field; \
	}

#define SET_TEXENV_MODE(value) \
	if (t->texenv.mode != current->texenv.mode) { \
		set_unit(unit); \
		gl.glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, value); \
		current->texenv.mode = t->texenv.mode; \
	}

#define SET_RGB_SOURCE(k, source, operand) \
	SET_TEXENV(rgb_src[k], source, combine_sources[t->texenv.rgb_src[k]]) \
	SET_TEXENV(rgb_operand[k], operand, combine_operands[t->texenv.rgb_operand[k]])

#define SET_ALPHA_SOURCE(k, source, operand) \
	SET_TEXENV(alpha_src[k], source, combine_sources[t->texenv.alpha_src[k]]) \
	SET_TEXENV(alpha_operand[k], operand, combine_operands[t->texenv.alpha_operand[k]])

void gl_device_t::update_render_state(r_state_t *state)
{
	for (unsigned int unit = 0; unit < 4; unit++) {
		r_state_t::t_state_s *current = &reg.current.t_state[unit];
		r_state_t::t_state_s *t = &state->t_state[unit];
		if (t->enabled != current->enabled) {
			if (t->enabled) {
				set_unit(unit);
				gl.glEnable(GL_TEXTURE_2D);
			} else {
				set_unit(unit);
				gl.glDisable(GL_TEXTURE_2D);
			}
			current->enabled = t->enabled;
		}
		if (!t->enabled)
			continue;

		if (t->obj.handle != current->obj.handle || !t->obj.handle) {
			current->obj.filter.min = t->obj.filter.min;
			current->obj.filter.mag = t->obj.filter.mag;
			current->obj.quality = t->obj.quality;
			for (int k = 0; k < 4; k++)
				current->obj.addr[k] = t->obj.addr[k];
			current->obj.flags = t->obj.flags;
			set_unit(unit);
			t->obj.handle = ci_get_hw(t->obj.map[0]);
			if (t->obj.handle != current->obj.handle) {
				gl.glBindTexture(GL_TEXTURE_2D, (GLuint)t->obj.handle);
				current->obj.handle = t->obj.handle;
			}
		}

		for (unsigned int k = 0; k < 4; k++) {
			r_state_t::t_state_s::texgen_s *current_gen = &current->texgen[k];
			r_state_t::t_state_s::texgen_s *gen = &t->texgen[k];
			if (gen->enabled != current_gen->enabled) {
				set_unit(unit);
				if (gen->enabled)
					gl.glEnable(texgen_caps[k]);
				else
					gl.glDisable(texgen_caps[k]);
				current_gen->enabled = gen->enabled;
			}
			if (gen->enabled) {
				set_unit(unit);
				if (current_gen->mode != gen->mode) {
					gl.glTexGeni(texgen_coords[k], GL_TEXTURE_GEN_MODE, texgen_modes[gen->mode - P_OBJECT_LINEAR]);
					current_gen->mode = gen->mode;
				}
				if (gen->mode == P_EYE_LINEAR)
					gl.glTexGenfv(texgen_coords[k], GL_EYE_PLANE, &t->tg_matrix(k, 0));
			}
		}

		if (current->matrix.identity != t->matrix.identity) {
			if (t->matrix.identity) {
				set_unit(unit);
				gl.glMatrixMode(GL_TEXTURE);
				gl.glLoadIdentity();
			}
			current->matrix.identity = t->matrix.identity;
		}
		if (!t->matrix.identity) {
			set_unit(unit);
			gl.glMatrixMode(GL_TEXTURE);
			gl.glLoadMatrixf((const GLfloat *)&t->matrix.m);
		}

		if (t->texenv.lod_bias != current->texenv.lod_bias) {
			if (gl_lod_bias.get_value()[0] != '0')
				gl.glTexEnvf(GL_TEXTURE_FILTER_CONTROL_EXT, GL_TEXTURE_LOD_BIAS_EXT, t->texenv.lod_bias);
			current->texenv.lod_bias = t->texenv.lod_bias;
		}

		switch (t->texenv.mode) {
		case EN_REPLACE:
			SET_TEXENV_MODE(GL_REPLACE)
			break;
		case EN_MODULATE:
			SET_TEXENV_MODE(GL_MODULATE)
			break;
		case EN_ADD:
			SET_TEXENV_MODE(GL_ADD)
			break;
		case EN_COMBINE4:
			SET_TEXENV_MODE(GL_COMBINE4_NV)
			goto combine;
		case EN_COMBINE:
			SET_TEXENV_MODE(GL_COMBINE_EXT)
combine:
			set_unit(unit);
			SET_TEXENV(rgb_op, GL_COMBINE_RGB_EXT, combine_ops[t->texenv.rgb_op - CO_REPLACE])
			SET_TEXENV(alpha_op, GL_COMBINE_ALPHA_EXT, combine_ops[t->texenv.alpha_op - CO_REPLACE])
			switch (t->texenv.rgb_op) {
			case CO_ADD:
			case CO_ADD_SIGNED:
				if (t->texenv.mode == EN_COMBINE4) {
					SET_RGB_SOURCE(3, GL_SOURCE3_RGB_NV, GL_OPERAND3_RGB_NV)
			case CO_INTERPOLATE:
					SET_RGB_SOURCE(2, GL_SOURCE2_RGB_EXT, GL_OPERAND2_RGB_EXT)
				}
			case CO_MODULATE:
				SET_RGB_SOURCE(1, GL_SOURCE1_RGB_EXT, GL_OPERAND1_RGB_EXT)
			case CO_REPLACE:
				SET_RGB_SOURCE(0, GL_SOURCE0_RGB_EXT, GL_OPERAND0_RGB_EXT)
			}
			switch (t->texenv.alpha_op) {
			case CO_ADD:
			case CO_ADD_SIGNED:
				if (t->texenv.mode == EN_COMBINE4) {
					SET_ALPHA_SOURCE(3, GL_SOURCE3_RGB_NV, GL_OPERAND3_RGB_NV)
			case CO_INTERPOLATE:
					SET_ALPHA_SOURCE(2, GL_SOURCE2_RGB_EXT, GL_OPERAND2_RGB_EXT)
				}
			case CO_MODULATE:
				SET_ALPHA_SOURCE(1, GL_SOURCE1_RGB_EXT, GL_OPERAND1_RGB_EXT)
			case CO_REPLACE:
				SET_ALPHA_SOURCE(0, GL_SOURCE0_RGB_EXT, GL_OPERAND0_RGB_EXT)
			}
			SET_TEXENV(rgb_scale, GL_RGB_SCALE_EXT, t->texenv.rgb_scale)
			SET_TEXENV(alpha_scale, GL_ALPHA_SCALE, t->texenv.alpha_scale)
			break;
		default:
			error("unknown texenv mode");
			break;
		}
	}
}

// unlock_arrays, expanded in place.
#define UNLOCK_ARRAYS \
	if (arrays_locked) { \
		gl.glUnlockArraysEXT(); \
		arrays_locked = false; \
	}

void gl_device_t::update_client_state(r_state_t *state)
{
	r_state_t::s_state_s *s = &state->s_state;
	r_state_t::s_state_s *current = &reg.current.s_state;
	unlock_arrays();
	if (current->vertex_state != s->vertex_state) {
		if (s->vertex_state)
			gl.glEnableClientState(GL_VERTEX_ARRAY);
		else
			gl.glDisableClientState(GL_VERTEX_ARRAY);
		current->vertex_state = s->vertex_state;
	}
	if (s->vertex_state) {
		UNLOCK_ARRAYS
		if (s->vertex_ptr != current->vertex_ptr) {
			gl.glVertexPointer(3, GL_FLOAT, 0, s->vertex_ptr);
			current->vertex_ptr = s->vertex_ptr;
		}
	}
	if (current->normal_state != s->normal_state) {
		UNLOCK_ARRAYS
		if (s->normal_state)
			gl.glEnableClientState(GL_NORMAL_ARRAY);
		else
			gl.glDisableClientState(GL_NORMAL_ARRAY);
		current->normal_state = s->normal_state;
	}
	if (s->normal_state && s->normal_ptr != current->normal_ptr) {
		UNLOCK_ARRAYS
		gl.glNormalPointer(GL_FLOAT, 0, s->normal_ptr);
		current->normal_ptr = s->normal_ptr;
	}
	if (current->diffuse_state != s->diffuse_state) {
		UNLOCK_ARRAYS
		if (s->diffuse_state)
			gl.glEnableClientState(GL_COLOR_ARRAY);
		else {
			gl.glDisableClientState(GL_COLOR_ARRAY);
			gl.glColor4ubv((const GLubyte *)&state->r_state.primary);
			reg.current.r_state.primary = state->r_state.primary;
		}
		current->diffuse_state = s->diffuse_state;
	}
	if (s->diffuse_state && s->diffuse_ptr != current->diffuse_ptr) {
		UNLOCK_ARRAYS
		gl.glColorPointer(4, GL_UNSIGNED_BYTE, 0, s->diffuse_ptr);
		current->diffuse_ptr = s->diffuse_ptr;
	}
	for (unsigned int unit = 0; unit < 4; unit++) {
		if (s->texcoord_state[unit] != current->texcoord_state[unit]) {
			UNLOCK_ARRAYS
			set_client_unit(unit);
			if (s->texcoord_state[unit])
				gl.glEnableClientState(GL_TEXTURE_COORD_ARRAY);
			else
				gl.glDisableClientState(GL_TEXTURE_COORD_ARRAY);
			current->texcoord_state[unit] = s->texcoord_state[unit];
		}
		if (s->texcoord_state[unit] && s->texcoord_ptr[unit] != current->texcoord_ptr[unit]) {
			UNLOCK_ARRAYS
			set_client_unit(unit);
			gl.glTexCoordPointer(2, GL_FLOAT, 0, s->texcoord_ptr[unit]);
			current->texcoord_ptr[unit] = s->texcoord_ptr[unit];
		}
	}
}

// Switches a capability when it differs from the current state.
#define SET_ENABLED(field, cap) \
	if (reg.current.r_state.field.enabled != state->r_state.field.enabled) { \
		if (state->r_state.field.enabled) \
			gl.glEnable(cap); \
		else \
			gl.glDisable(cap); \
		reg.current.r_state.field.enabled = state->r_state.field.enabled; \
	}

void gl_device_t::update_lights(r_state_t *state)
{
	if (state->r_state.primary != reg.current.r_state.primary) {
		gl.glColor4ubv((const GLubyte *)&state->r_state.primary);
		reg.current.r_state.primary = state->r_state.primary;
	}

	if (state->r_state.depth.enabled != reg.current.r_state.depth.enabled) {
		if (state->r_state.depth.enabled)
			gl.glDepthMask(GL_TRUE);
		else
			gl.glDepthMask(GL_FALSE);
		reg.current.r_state.depth.enabled = state->r_state.depth.enabled;
	}
	if (state->r_state.depth.range.min != reg.current.r_state.depth.range.min ||
	    state->r_state.depth.range.max != reg.current.r_state.depth.range.max) {
		gl.glDepthRange(state->r_state.depth.range.min, state->r_state.depth.range.max);
		reg.current.r_state.depth.range.min = state->r_state.depth.range.min;
		reg.current.r_state.depth.range.max = state->r_state.depth.range.max;
	}
	if (state->r_state.depth.func != reg.current.r_state.depth.func) {
		gl.glDepthFunc(compare_funcs[state->r_state.depth.func - P_ALWAYS]);
		reg.current.r_state.depth.func = state->r_state.depth.func;
	}
	if (state->r_state.depth.offset.enabled != reg.current.r_state.depth.offset.enabled) {
		if (state->r_state.depth.offset.enabled)
			gl.glEnable(GL_POLYGON_OFFSET_FILL_EXT);
		else
			gl.glDisable(GL_POLYGON_OFFSET_FILL_EXT);
		reg.current.r_state.depth.offset.enabled = state->r_state.depth.offset.enabled;
	}
	if (state->r_state.depth.offset.enabled) {
		if (state->r_state.depth.offset.amount != reg.current.r_state.depth.offset.amount) {
			gl.glPolygonOffset(-1.0f, -(float)state->r_state.depth.offset.amount);
			reg.current.r_state.depth.offset.amount = state->r_state.depth.offset.amount;
		}
	}

	SET_ENABLED(alpha, GL_ALPHA_TEST)
	if (state->r_state.alpha.enabled) {
		if (state->r_state.alpha.func != reg.current.r_state.alpha.func ||
		    state->r_state.alpha.ref != reg.current.r_state.alpha.ref) {
			gl.glAlphaFunc(compare_funcs[state->r_state.alpha.func - P_ALWAYS], state->r_state.alpha.ref);
			reg.current.r_state.alpha.func = state->r_state.alpha.func;
			reg.current.r_state.alpha.ref = state->r_state.alpha.ref;
		}
	}

	SET_ENABLED(blend, GL_BLEND)
	if (state->r_state.blend.enabled) {
		if (state->r_state.blend.src != reg.current.r_state.blend.src ||
		    state->r_state.blend.dst != reg.current.r_state.blend.dst) {
			gl.glBlendFunc(blend_modes[state->r_state.blend.src - P_ZERO], blend_modes[state->r_state.blend.dst - P_ZERO]);
			reg.current.r_state.blend.src = state->r_state.blend.src;
			reg.current.r_state.blend.dst = state->r_state.blend.dst;
		}
	}

	SET_ENABLED(cull, GL_CULL_FACE)
	if (state->r_state.cull.enabled) {
		if (state->r_state.cull.mode != reg.current.r_state.cull.mode) {
			gl.glCullFace(cull_modes[state->r_state.cull.mode - P_FRONT]);
			reg.current.r_state.cull.mode = state->r_state.cull.mode;
		}
	}
	if (state->r_state.polygon.mode != reg.current.r_state.polygon.mode) {
		gl.glPolygonMode(GL_FRONT_AND_BACK, polygon_modes[state->r_state.polygon.mode - P_POINT]);
		reg.current.r_state.polygon.mode = state->r_state.polygon.mode;
	}

	if (reg.current.r_state.fog.enabled == state->r_state.fog.enabled) {
		if (!state->r_state.fog.enabled)
			return;
		goto fog_on;
	}
		if (state->r_state.fog.enabled) {
fog_on:
			if (!reg.current.r_state.fog.enabled)
				gl.glEnable(GL_FOG);
			if (state->r_state.fog.mode != reg.current.r_state.fog.mode) {
				gl.glFogi(GL_FOG_MODE, fog_modes[state->r_state.fog.mode - FG_LINEAR]);
				reg.current.r_state.fog.mode = state->r_state.fog.mode;
			}
			if (state->r_state.fog.color != reg.current.r_state.fog.color) {
				float color[3];
				color[0] = (state->r_state.fog.color & 0xff) * (1.0f / 255.0f);
				color[1] = ((state->r_state.fog.color >> 8) & 0xff) * (1.0f / 255.0f);
				color[2] = ((state->r_state.fog.color >> 16) & 0xff) * (1.0f / 255.0f);
				gl.glFogfv(GL_FOG_COLOR, color);
				reg.current.r_state.fog.color = state->r_state.fog.color;
			}
			switch (state->r_state.fog.mode) {
			case FG_LINEAR:
				if (state->r_state.fog.start != reg.current.r_state.fog.start) {
					gl.glFogf(GL_FOG_START, state->r_state.fog.start);
					reg.current.r_state.fog.start = state->r_state.fog.start;
				}
				if (state->r_state.fog.end != reg.current.r_state.fog.end) {
					gl.glFogf(GL_FOG_END, state->r_state.fog.end);
					reg.current.r_state.fog.end = state->r_state.fog.end;
				}
				break;
			case FG_EXP:
			case FG_EXP2:
				if (state->r_state.fog.density != reg.current.r_state.fog.density) {
					gl.glFogf(GL_FOG_DENSITY, state->r_state.fog.density);
					reg.current.r_state.fog.density = state->r_state.fog.density;
				}
				break;
			}
		} else
			gl.glDisable(GL_FOG);
		reg.current.r_state.fog.enabled = state->r_state.fog.enabled;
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
