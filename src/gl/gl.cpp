// gl.dll: OpenGL renderer.
// Names of the virtual functions come from r_device_t (CodeView), gl_read from an export; private names are ours.
#include "plugins/basedefs.h"
#include "plugins/gl_device.h"
#include "plugins/cvar_def.h"
#include "p3/p3_image.h"

bool gl_set_gamma(cvar_t *cvar, const char *value);
bool gl_set_sync(cvar_t *cvar, const char *value);
bool gl_set_wireframe(cvar_t *cvar, const char *value);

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
