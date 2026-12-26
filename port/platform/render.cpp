// The renderer of the port: module "gl" (sys/gl), a device of the engine's own class r_device_t with shaders instead of the fixed functions of
// OpenGL 1.x. It takes the place of src/gl, which says what each state means. The same code works with OpenGL 3.3, OpenGL ES 3.0 and OpenGL ES 2.0, whichever the driver
// has (sdl_window.cpp asks for them in that order); es and es2 say what this one is. What ES 2.0 lacks: docs/PLATFORMS.md.
// With OpenGL ES the engine draws into the window itself, otherwise (and with gamma) into a buffer of that size, which swap_buffers brings there. If r_scale is not 100, the world is drawn
// into a buffer of its own, which is brought to the size of the window before the first text or picture of the 2D layer: that one stays sharp.
// Not as in src/gl: textures always have 8 bits per channel (gl_tex_quality has no effect), and mip levels always come from the driver.
#include "plugins/basedefs.h"
#include <windows.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "p3/p3_image.h"
#include "p3/p3_render.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_core.h"
#include "p3/if_sys.h"
#include "p3/if_hw.h"
#include "p3/if_process.h"
#include "p3/if_vfs.h"
#include "p3/p3_defs.h"
#include "p3/if_cvar.h"
#include "p3/if_cmd.h"
#include "p3/if_cdl.h"
#include "gl_api.h"
#include "port.h"

struct hw_context_t {  // as in plugins/gl_device.h
	HINSTANCE instance;
	HWND window;
};

static bool set_wireframe(cvar_t *cvar, const char *value);

// The names and values of the console variables are those of src/gl, so that the configuration files of the game keep their meaning.
static cvar_t gl_hw = { "gl_hw", "<unknown>", 2, 0, false, true };
static cvar_t gl_vendor = { "gl_vendor", "<unknown>", 2, 0, false, true };
static cvar_t gl_version = { "gl_version", "<unknown>", 2, 0, false, true };
static cvar_t gl_extensions = { "gl_extensions", "<unknown>", 2, 0, false, true };
static cvar_t gl_fullscreen = { "gl_fullscreen", "1", 0, 0, true };
static cvar_t gl_gamma = { "gl_gamma", "1.0", 1, 0, true };
static cvar_t gl_tex_quality = { "gl_tex_quality", "0", 0, 0, true };
static cvar_t gl_tex_detail = { "gl_tex_detail", "0", 0, 0, true };
static cvar_t gl_tex_filter = { "gl_tex_filter", "4", 0, 0, true };
static cvar_t gl_displayrefresh = { "gl_displayrefresh", "0", 0, 0, true };
static cvar_t gl_sync = { "gl_sync", "1", 0, 0, true };
static cvar_t gl_wireframe = { "gl_wireframe", "0", 0, set_wireframe, false };
static cvar_t gl_acc_envmap = { "gl_acc_envmap", "1", 0, 0, true };
static cvar_t gl_acc_tmatrix = { "gl_acc_tmatrix", "1", 0, 0, true };
static const struct { cvar_t *own; const char *general; } cvars[] = {
	{ &gl_hw, "r_hw" }, { &gl_vendor, "r_vendor" }, { &gl_version, "r_version" }, { &gl_extensions, "r_extensions" }, { &gl_fullscreen, "r_fullscreen" },
	{ &gl_gamma, "r_gamma" }, { &gl_tex_quality, "r_tex_quality" }, { &gl_tex_detail, "r_tex_detail" }, { &gl_tex_filter, "r_tex_filter" },
	{ &gl_displayrefresh, "r_displayrefresh" }, { &gl_sync, "r_sync" }, { &gl_wireframe, "r_wireframe" }, { &gl_acc_envmap, "r_acc_envmap" },
	{ &gl_acc_tmatrix, "r_acc_tmatrix" },
};
enum { CVAR_COUNT = sizeof(cvars) / sizeof(cvars[0]) };
// Of the port only: size of the picture of the world in percent of the window, 25 to 200; most frames in a second, 0: as the screen
static cvar_t r_scale = { "r_scale", "100", 0, 0, true };
static cvar_t r_maxfps = { "r_maxfps", "0", 0, 0, true };
// What a wide screen shows of the world: 0 the width of 4:3 and less above and below, as the original; 100 the height of 4:3 and more at the sides
static cvar_t r_widescreen = { "r_widescreen", "0", 0, 0, true };

// Constants of OpenGL, indexed by p_st from the first value of each group (tables of src/gl/gl.cpp).
static const int blend_modes[] = {
	GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_DST_COLOR, GL_SRC_ALPHA, GL_DST_ALPHA,
	GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR, GL_ONE_MINUS_DST_ALPHA, GL_ONE_MINUS_DST_COLOR,
};
static const int filter_modes[] = {
	GL_NEAREST, GL_LINEAR, GL_NEAREST_MIPMAP_NEAREST, GL_NEAREST_MIPMAP_LINEAR, GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_LINEAR,
};
static const int compare_funcs[] = { GL_ALWAYS, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_NOTEQUAL, GL_GEQUAL, GL_GREATER, GL_NEVER };  // order of equal_func_t
static const char *const compare_ops[] = { "", "<", "<=", "==", "!=", ">=", ">", "" };

static const float flip_z[16] = {
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, -1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f,
};

enum { UNITS = 4 };
enum { A_POSITION, A_NORMAL, A_COLOR, A_TEXCOORD };  // places of the vertex attributes; one texcoord per unit

struct texture_t {  // what c_item_t::hw_data of a picture points to
	GLuint id;
	bool alpha;       // false: GL_RGB in the original
	float bias;
};

struct program_t {
	unsigned int key;
	GLuint id;
	GLint projection, modelview, matrix[UNITS], bias[UNITS], alpha_ref, fog, fog_color;
	struct {                        // what these have now; a new program begins with 0 everywhere
		float projection[16], modelview[16], matrix[UNITS][16], bias[UNITS], alpha_ref, fog[4], fog_color[4];
	} has;
};

struct target_t {  // a picture to draw into
	GLuint id, color, depth;
	int width, height;
};

// A buffer that is filled from the start to the end and then given back to the driver.
struct stream_t {
	GLuint target, id;
	unsigned int size, used;
	char *open;                     // memory for the data of one draw, from used on
};

class render_proc_t : public dlguard_proc_t {
public:
	render_proc_t(void *handle) : dlguard_proc_t(handle) {}
	virtual void dll_finish();
};

class render_device_t : public r_device_t {
public:
	render_device_t();
	virtual bool detect();
	virtual bool init();
	virtual void shutdown();
	virtual r_renderer_t *renderer_alloc();
	virtual bool mode_init(bool windowed, bool keep_window);
	virtual void mode_shutdown();
	virtual void modelview_set(const matrix_t *matrix);
	virtual void modelview_get(matrix_t *) {}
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
	virtual void prune_v() {}
	virtual void recache_v(unsigned int pass);
	virtual void recache_i() {}
	virtual void hw_pass_context(unsigned int) {}
	virtual void hw_load(c_item_t *item);
	virtual void hw_free(c_item_t *item);
	virtual void begin_frame() {}
	virtual void end_frame() {}
protected:
	virtual void hw_flush();
private:
	port_gl_t gl;
	bool es;                        // OpenGL ES, 3.0 or 2.0
	bool es2;                       // only 2.0
	GLuint vertex_array;
	GLint max_anisotropy;           // 0: the driver has no such filter
	GLuint depth_format;            // of the buffers, with ES 2.0 only; nothing uses a stencil
	target_t frame, world;          // world: only if r_scale is not 100
	target_t *target;               // where the engine draws now: world until something of the 2D layer comes, then frame
	int scale;                      // r_scale that the buffers were made for
	int view[4];                    // in pixels of the frame
	stream_t vertices, indices;
	float projection[16], modelview[16];
	program_t programs[256];        // hash table over the key
	program_t *program;             // the one in use
	r_state_t::r_state_s sent;      // the state that OpenGL has from apply_state, if sent_known
	bool sent_known;
	unsigned int arrays;            // bits of the vertex arrays that are on
	float values[A_TEXCOORD + UNITS][4];  // what the vertices have without an array
	bool window_depth;              // OpenGL ES and a window with a depth buffer like that of open_target
	bool straight;                  // frame is the window itself: no copy of the finished picture, see open_frame
	GLuint copy_program, gamma_program;
	GLint gamma_value;
	GLuint control_program;         // makes the picture of a control for fingers
	GLint control_line, control_look;
	GLuint stamp_program;           // and this one draws the picture
	GLint stamp_alpha;
	GLuint control_frame, shade_texture;  // one black pixel
	struct control_picture_t {
		GLuint texture;
		int size;
		float look[4], lines[PORT_LINES][4];
	} control_pictures[PORT_CONTROLS];
	texture_t *bound[UNITS];
	unsigned int bad_states;        // messages given once

	bool load_functions();
	GLuint build(const char *vertex, const char *fragment);
	program_t *find_program();
	bool open_target(target_t *t, int w, int h);
	void close_target(target_t *t);
	bool open_frame(int w, int h);
	void draw_into(target_t *t);
	float gamma();
	bool can_be_straight(int w, int h);
	void finish_world();
	void open_stream(stream_t *s, unsigned int size);
	size_t put(stream_t *s, const void *data, unsigned int size);
	void close_stream(stream_t *s);
	void bind(unsigned int unit, texture_t *texture);
	void apply_state();
	void use_array(unsigned int k, bool on);
	void set_value(unsigned int k, float x, float y, float z, float w);
	void cover(GLuint id);
	void show(target_t *t, float gamma);
	void make_control(int k, const port_control_t &c, float line);
	void draw(GLuint mode, int v_count, const unsigned short *index, int i_count);
	void present();
	void draw_controls(target_t *t);
};

static render_proc_t *guard;
static render_device_t *device;

void render_proc_t::dll_finish()
{
	if (device) {
		hw_device_remove(device);
		delete device;
		device = 0;
	}
}

static bool set_wireframe(cvar_t *cvar, const char *value)
{
	if (!cvar->user)
		return false;
	((render_device_t *)cvar->user)->draw_wireframe = v_atoi(value) != 0;
	return true;
}

render_device_t::render_device_t()
{
	name = "OpenGL";
	ref_name = "gl";
	memset(&frame, 0, sizeof(frame));
	memset(&world, 0, sizeof(world));
	memset(control_pictures, 0, sizeof(control_pictures));
	straight = false;
	target = &frame;
	program = 0;
	bad_states = 0;
	cvar_register_variable(&r_scale, false);
	cvar_register_variable(&r_maxfps, false);
	cvar_register_variable(&r_widescreen, false);
	memset(programs, 0, sizeof(programs));
	memset(bound, 0, sizeof(bound));
	for (int k = 0; k < CVAR_COUNT; k++)
		cvar_register_variable(cvars[k].own, false);
}

bool render_device_t::init()
{
	r_device_t::init();
	for (int k = 0; k < CVAR_COUNT; k++)
		cvar_link(cvar_get(cvars[k].general), cvars[k].own);
	guard->lock();
	return true;
}

void render_device_t::shutdown()
{
	r_device_t::shutdown();
	if (current_renderer)
		renderer_shutdown();
	guard->unlock();
}

r_renderer_t *render_device_t::renderer_alloc()
{
	r_renderer_t *renderer = new r_renderer_t;

	memset(renderer->name, 0, sizeof(renderer->name));
	renderer->mode_table = 0;
	renderer->mode_count = 0;
	renderer->current_mode = 0;
	return renderer;
}

// One renderer with one mode, which always has the size of the window: rend_update_window and port/engine/window.cpp keep it so.
bool render_device_t::detect()
{
	r_renderer_t *renderer = renderer_alloc();

	renderer_insert(renderer);
	strcpy(renderer->name, "default");
	strcpy(renderer->driver, "SDL");
	renderer->can_render_windowed = true;
	renderer->add_mode(640, 480, 32, 32, 0, 0, 0, 0);
	return true;
}

// Also finds out which OpenGL it is: a driver may give a newer one than sdl_window.cpp asked for. DUKEMP_GL=es2 keeps to 2.0 also then, without the functions of 3.0.
bool render_device_t::load_functions()
{
#define PORT_GL_LOAD(result, name, args) \
	*(void **)&gl.name = port_gl_proc("gl" #name); \
	if (!gl.name) { \
		error("<gl> no function gl%s", #name); \
		return false; \
	}
	PORT_GL_FUNCTIONS(PORT_GL_LOAD)
	const char *version = (const char *)gl.GetString(GL_VERSION), *found = version ? strstr(version, "OpenGL ES ") : 0, *only = getenv("DUKEMP_GL");
	es = found != 0;
	es2 = es && (v_atoi(found + 10) < 3 || only && !strcmp(only, "es2"));
	if (!es2) {
		PORT_GL_FUNCTIONS_3(PORT_GL_LOAD)
	}
#undef PORT_GL_LOAD
	return true;
}

// The shaders are written once. IN, OUT, TEXTURE, TEXTURE_PROJ and RESULT stand for what the language of ES 2.0 has other words for; what it does not have at all
// they do without: gl_VertexID, matrices made of others, inverse(), loops without a fixed end. FINE is for places in a texture and distances; colors do with less,
// and the small graphics chips are much faster then.
GLuint render_device_t::build(const char *vertex, const char *fragment)
{
	static const char *const heads[3][2] = {
		{ "#version 330 core\n#define IN in\n#define OUT out\n", "#version 330 core\n#define FINE\n#define IN in\nout vec4 result;\n#define RESULT result\n#define TEXTURE texture\n#define TEXTURE_PROJ textureProj\n" },
		{ "#version 300 es\nprecision highp float;\n#define IN in\n#define OUT out\n",
			"#version 300 es\nprecision mediump float;\n#define FINE highp\n#define IN in\nout vec4 result;\n#define RESULT result\n#define TEXTURE texture\n#define TEXTURE_PROJ textureProj\n" },
		// highp is optional for the second kind of shader there
		{ "#version 100\nprecision highp float;\n#define IN attribute\n#define OUT varying\n",
			"#version 100\nprecision mediump float;\n#ifdef GL_FRAGMENT_PRECISION_HIGH\n#define FINE highp\n#else\n#define FINE\n#endif\n#define IN varying\n#define RESULT gl_FragColor\n#define TEXTURE texture2D\n#define TEXTURE_PROJ texture2DProj\n" },
	};
	char log[1024];
	GLint ok;
	GLuint p = gl.CreateProgram();

	for (int k = 0; k < 2; k++) {
		const char *text[2] = { heads[es2 ? 2 : es ? 1 : 0][k], k ? fragment : vertex };
		GLuint s = gl.CreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
		gl.ShaderSource(s, 2, text, 0);
		gl.CompileShader(s);
		gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			gl.GetShaderInfoLog(s, sizeof(log), 0, log);
			error("<gl> shader: %s", log);
		}
		gl.AttachShader(p, s);
		gl.DeleteShader(s);
	}
	static const char *const names[] = { "position", "normal", "color", "tc0", "tc1", "tc2", "tc3" };
	for (unsigned int k = 0; k < sizeof(names) / sizeof(names[0]); k++)
		gl.BindAttribLocation(p, k, names[k]);
	gl.LinkProgram(p);
	gl.GetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) {
		gl.GetProgramInfoLog(p, sizeof(log), 0, log);
		error("<gl> program: %s", log);
	}
	return p;
}

// Bits of the key: 6 per unit (on, environment 2, alpha, sphere map, matrix), then alpha test 3, fog 2.
enum { K_ON = 1, K_ENV = 2, K_ALPHA = 8, K_SPHERE = 16, K_MATRIX = 32, K_UNIT = 6, K_TEST = 24, K_FOG = 27, K_USED = 1 << 31 };

// The program for the present state: the sum of fixed functions that OpenGL 1.x would apply.
program_t *render_device_t::find_program()
{
	const r_state_t &s = reg.current;
	unsigned int key = K_USED;

	for (unsigned int k = 0; k < UNITS; k++) {
		const r_state_t::t_state_s &t = s.t_state[k];
		if (!t.enabled || !t.obj.handle)
			continue;
		unsigned int u = K_ON | (t.texenv.mode - EN_REPLACE) * K_ENV;
		if (((texture_t *)t.obj.handle)->alpha)
			u |= K_ALPHA;
		if (t.texgen[0].enabled && t.texgen[1].enabled)
			u |= K_SPHERE;
		if (!t.matrix.identity)
			u |= K_MATRIX;
		key |= u << k * K_UNIT;
	}
	if (s.r_state.alpha.enabled)
		key |= (s.r_state.alpha.func - P_ALWAYS) << K_TEST;
	if (s.r_state.fog.enabled)
		key |= (s.r_state.fog.mode - FG_LINEAR + 1) << K_FOG;
	if (program && program->key == key)
		return program;

	unsigned int i = (key ^ key >> 7 ^ key >> 17) & 255;
	for (int n = 0; programs[i].key; i = (i + 1) & 255) {
		if (programs[i].key == key)
			return &programs[i];
		if (++n == 255)
			return 0;
	}

	char v[4096], f[4096];
	int nv = 0, nf = 0, sphere = 0;
#define V nv += v_snprintf(v + nv, sizeof(v) - nv,
#define F nf += v_snprintf(f + nf, sizeof(f) - nf,
	unsigned int test = key >> K_TEST & 7, fog = key >> K_FOG & 3;
	V "IN vec4 position;\nIN vec3 normal;\nIN vec4 color;\nuniform mat4 projection, modelview;\nOUT vec4 v_color;\nOUT float v_depth;\n");
	F "IN vec4 v_color;\nIN FINE float v_depth;\nuniform float alpha_ref;\nuniform FINE vec4 fog;\nuniform vec4 fog_color;\n");
	for (unsigned int k = 0; k < UNITS; k++)
		if (key >> k * K_UNIT & K_ON) {
			V "IN vec4 tc%d;\nuniform mat4 matrix%d;\nOUT vec4 v_tc%d;\n", k, k, k);
			F "IN FINE vec4 v_tc%d;\nuniform sampler2D map%d;\nuniform float bias%d;\n", k, k, k);
		}
	V "void main() {\n\tvec4 eye = modelview * position;\n\tgl_Position = projection * eye;\n\tv_color = color;\n\tv_depth = abs(eye.z);\n");
	F "void main() {\n\tvec4 c = v_color, t;\n");
	for (unsigned int k = 0; k < UNITS; k++) {
		unsigned int u = key >> k * K_UNIT;
		if (!(u & K_ON))
			continue;
		if (u & K_SPHERE) {  // GL_SPHERE_MAP
			if (!sphere++)  // the normal in the space of the eye: by the inverse of the matrix, transposed, which is made of cross products
				V "\tvec3 x = modelview[0].xyz, y = modelview[1].xyz, z = modelview[2].xyz, yz = cross(y, z);\n\tvec3 n = (yz * normal.x + cross(z, x) * normal.y + cross(x, y) * normal.z) / dot(x, yz);\n");
			V "\tvec3 u%d = normalize(eye.xyz), r%d = u%d - 2.0 * n * dot(n, u%d);\n", k, k, k, k);
			V "\tfloat m%d = 2.0 * length(vec3(r%d.xy, r%d.z + 1.0));\n\tvec4 g%d = vec4(r%d.xy / m%d + 0.5, 0.0, 1.0);\n", k, k, k, k, k, k);
		} else
			V "\tvec4 g%d = tc%d;\n", k, k);
		V u & K_MATRIX ? "\tv_tc%d = matrix%d * g%d;\n" : "\tv_tc%d = g%d;\n", k, k, k);
		F u & K_MATRIX ? "\tt = TEXTURE_PROJ(map%d, v_tc%d, bias%d);\n" : "\tt = TEXTURE(map%d, v_tc%d.xy, bias%d);\n", k, k, k);
		switch ((u / K_ENV & 3) + EN_REPLACE) {
		case EN_REPLACE:
			F u & K_ALPHA ? "\tc = t;\n" : "\tc.rgb = t.rgb;\n");
			break;
		case EN_MODULATE:
			F u & K_ALPHA ? "\tc *= t;\n" : "\tc.rgb *= t.rgb;\n");
			break;
		case EN_ADD:
			F "\tc.rgb = min(c.rgb + t.rgb, 1.0);\n");
			if (u & K_ALPHA)
				F "\tc.a *= t.a;\n");
			break;
		}
	}
	V "}\n");
	if (test == P_NEVER - P_ALWAYS)
		F "\tdiscard;\n");
	else if (test)
		F "\tif (!(c.a %s alpha_ref)) discard;\n", compare_ops[test]);
	if (fog) {  // fog: start, end, density
		static const char *const law[] = { "(fog.y - v_depth) / (fog.y - fog.x)", "exp(-fog.z * v_depth)", "exp(-fog.z * v_depth * fog.z * v_depth)" };
		F "\tc.rgb = mix(fog_color.rgb, c.rgb, clamp(%s, 0.0, 1.0));\n", law[fog - 1]);
	}
	F "\tRESULT = c;\n}\n");
#undef V
#undef F

	program_t *p = &programs[i];
	p->key = key;
	p->id = build(v, f);
	gl.UseProgram(p->id);
	p->projection = gl.GetUniformLocation(p->id, "projection");
	p->modelview = gl.GetUniformLocation(p->id, "modelview");
	p->alpha_ref = gl.GetUniformLocation(p->id, "alpha_ref");
	p->fog = gl.GetUniformLocation(p->id, "fog");
	p->fog_color = gl.GetUniformLocation(p->id, "fog_color");
	for (int k = 0; k < UNITS; k++) {
		char text[16];
		v_snprintf(text, sizeof(text), "matrix%d", k);
		p->matrix[k] = gl.GetUniformLocation(p->id, text);
		v_snprintf(text, sizeof(text), "bias%d", k);
		p->bias[k] = gl.GetUniformLocation(p->id, text);
		v_snprintf(text, sizeof(text), "map%d", k);
		gl.Uniform1i(gl.GetUniformLocation(p->id, text), k);
	}
	program = 0;
	return p;
}

bool render_device_t::open_target(target_t *t, int w, int h)
{
	t->width = w;
	t->height = h;
	gl.GenTextures(1, &t->color);
	gl.ActiveTexture(GL_TEXTURE0);
	bound[0] = 0;
	gl.BindTexture(GL_TEXTURE_2D, t->color);
	gl.TexImage2D(GL_TEXTURE_2D, 0, es2 ? GL_RGBA : GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	gl.GenRenderbuffers(1, &t->depth);
	gl.BindRenderbuffer(GL_RENDERBUFFER, t->depth);
	gl.RenderbufferStorage(GL_RENDERBUFFER, es2 ? depth_format : GL_DEPTH24_STENCIL8, w, h);
	gl.GenFramebuffers(1, &t->id);
	gl.BindFramebuffer(GL_FRAMEBUFFER, t->id);
	gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->color, 0);
	gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, es2 ? GL_DEPTH_ATTACHMENT : GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, t->depth);
	if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		error("<gl> no buffer of %dx%d", w, h);
		return false;
	}
	gl.DepthMask(1);
	gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	return true;
}

void render_device_t::close_target(target_t *t)
{
	if (t->id) {
		gl.DeleteFramebuffers(1, &t->id);
		gl.DeleteRenderbuffers(1, &t->depth);
		gl.DeleteTextures(1, &t->color);
	}
	memset(t, 0, sizeof(*t));
}

float render_device_t::gamma() { return current_renderer->is_windowed ? 1.0f : v_clamp(v_atof(gl_gamma.get_value()), 0.25f, 2.0f); }

// The engine clears the picture after each swap, so it can draw into the window itself. Small devices have OpenGL ES, and for them a buffer of the size of the
// screen and the copy of it cost as much as the game. Other computers keep it: a hidden or covered window need not hold what was drawn. So does r_gamma.
bool render_device_t::can_be_straight(int w, int h)
{
	int ww, wh;

	port_window_size(&ww, &wh);
	return window_depth && gamma() == 1.0f && ww == w && wh == h;
}

// The buffers for a window of that size and for r_scale, empty
bool render_device_t::open_frame(int w, int h)
{
	int most = current_renderer->max_texture_size;

	close_target(&world);
	close_target(&frame);
	view[0] = view[1] = 0;
	view[2] = w;
	view[3] = h;
	scale = v_atoi(r_scale.get_value());
	int percent = v_clamp(scale, 25, 200);
	int ww = v_min((w * percent + 50) / 100, most), wh = v_min((h * percent + 50) / 100, most);
	straight = can_be_straight(w, h);
	if (straight) {
		frame.width = w;
		frame.height = h;
	} else if (!open_target(&frame, w, h))
		return false;
	if ((ww != w || wh != h) && !open_target(&world, ww, wh))
		close_target(&world);
	draw_into(world.id ? &world : &frame);
	message("<gl> picture %dx%d, world %dx%d%s", w, h, target->width, target->height, straight ? ", straight into the window" : "");
	return true;
}

void render_device_t::draw_into(target_t *t)
{
	float x = (float)t->width / frame.width, y = (float)t->height / frame.height;

	target = t;
	gl.BindFramebuffer(GL_FRAMEBUFFER, t->id);
	gl.Viewport((GLint)(view[0] * x + 0.5f), (GLint)(view[1] * y + 0.5f), (GLint)(view[2] * x + 0.5f), (GLint)(view[3] * y + 0.5f));
}

// Each call of OpenGL costs time in the driver, and most of the state stays from one draw to the next.
static bool changes(void *old, const void *now, size_t size)
{
	if (!memcmp(old, now, size))
		return false;
	memcpy(old, now, size);
	return true;
}

void render_device_t::use_array(unsigned int k, bool on)
{
	if ((arrays >> k & 1) == (unsigned int)on)
		return;
	arrays ^= 1 << k;
	if (on)
		gl.EnableVertexAttribArray(k);
	else
		gl.DisableVertexAttribArray(k);
}

void render_device_t::set_value(unsigned int k, float x, float y, float z, float w)
{
	float now[4] = { x, y, z, w };

	if (changes(values[k], now, sizeof(now)))
		gl.VertexAttrib4f(k, x, y, z, w);
}

// Makes ready to draw all of the viewport with a program: glDrawArrays(GL_TRIANGLES, 0, 3), one triangle that goes beyond the edges
void render_device_t::cover(GLuint id)
{
	static const float corners[6] = { -1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f };

	gl.Disable(GL_DEPTH_TEST);
	gl.Disable(GL_CULL_FACE);
	gl.UseProgram(id);
	program = 0;
	sent_known = false;
	for (int k = A_NORMAL; k < A_TEXCOORD + UNITS; k++)
		use_array(k, false);
	open_stream(&vertices, sizeof(corners));
	gl.VertexAttribPointer(A_POSITION, 2, GL_FLOAT, 0, 0, (void *)put(&vertices, corners, sizeof(corners)));
	close_stream(&vertices);
}

// Fills the viewport with the picture of a buffer.
void render_device_t::show(target_t *t, float gamma)
{
	cover(gamma == 1.0f ? copy_program : gamma_program);
	gl.Disable(GL_BLEND);
	if (gamma != 1.0f)
		gl.Uniform1f(gamma_value, gamma);
	gl.ActiveTexture(GL_TEXTURE0);
	gl.BindTexture(GL_TEXTURE_2D, t->color);
	bound[0] = 0;
	gl.DrawArrays(GL_TRIANGLES, 0, 3);
}

// Brings the world to the size of the window, with its depth, because some models of the menus come after 2D. The rest of the frame is drawn there.
void render_device_t::finish_world()
{
	if (target != &world)
		return;
	if (es2) {  // no way to copy depth: such a model then stands before all of the world
		draw_into(&frame);
		gl.Viewport(0, 0, frame.width, frame.height);
		gl.DepthMask(1);
		gl.Clear(GL_DEPTH_BUFFER_BIT);
		show(&world, 1.0f);
		gl.Enable(GL_DEPTH_TEST);
		draw_into(&frame);
		return;
	}
	gl.BindFramebuffer(GL_READ_FRAMEBUFFER, world.id);
	gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, frame.id);
	gl.BlitFramebuffer(0, 0, world.width, world.height, 0, 0, frame.width, frame.height, GL_COLOR_BUFFER_BIT, GL_LINEAR);
	gl.BlitFramebuffer(0, 0, world.width, world.height, 0, 0, frame.width, frame.height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
	draw_into(&frame);
}

// The steps for window, state and messages follow gl_device_t::mode_init.
bool render_device_t::mode_init(bool windowed, bool keep_window)
{
	int w, h, count = 0;
	const char *anisotropic = "_texture_filter_anisotropic";

	r_device_t::mode_init(windowed, keep_window);
	r_renderer_t *renderer = current_renderer;
	r_mode_t *mode = renderer->current_mode;
	renderer->is_windowed = windowed;
	renderer->use_gdi = false;
	renderer->gamma_altered = false;
	if (!keep_window) {
		state = HS_stopped;
		hw_context_t context = *hw_get_context();
		context.window = core_create_context_gwindow();
		hw_set_new_context(&context);
		state = HS_running;
	}
	rend_set_window_pos(0, 0, mode->x_res, mode->y_res);
	port_view_size(mode->x_res, mode->y_res);
	device_valid = true;
	if (!port_gl_open(&w, &h) || !load_functions())
		return false;
	gl_hw.ptr((const char *)gl.GetString(GL_RENDERER));
	gl_vendor.ptr((const char *)gl.GetString(GL_VENDOR));
	gl_version.ptr((const char *)gl.GetString(GL_VERSION));
	const char *all = es2 ? (const char *)gl.GetString(GL_EXTENSIONS) : 0;  // one text there; a list in the newer ones
	if (!es2)
		gl.GetIntegerv(GL_NUM_EXTENSIONS, &count);
	gl_extensions.ptr(count ? (const char *)gl.GetStringi(GL_EXTENSIONS, 0) : "");
	message("<gl> %s, %s, %s", gl_hw.get_value(), gl_vendor.get_value(), gl_version.get_value());
	message("<gl> drawing with OpenGL %s", es2 ? "ES 2.0" : es ? "ES 3.0" : "3.3");
	gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &renderer->max_texture_size);
	GLint depth = 0, stencil = 0;
	if (es) {
		gl.GetIntegerv(GL_DEPTH_BITS, &depth);
		gl.GetIntegerv(GL_STENCIL_BITS, &stencil);
	}
	window_depth = es2 ? depth >= 16 : depth == 24 && stencil == 8;  // finish_world copies the depth, which needs the same format
	max_anisotropy = 0;
	bool has = all && strstr(all, anisotropic);
	for (int i = 0; i < count; i++)
		has |= strstr((const char *)gl.GetStringi(GL_EXTENSIONS, i), anisotropic) != 0;
	if (has)
		gl.GetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &max_anisotropy);
	depth_format = all && strstr(all, "GL_OES_depth24") ? GL_DEPTH_COMPONENT24 : GL_DEPTH_COMPONENT16;
	max_anisotropy = v_min(max_anisotropy, 16);
	message("<gl> anisotropic filter: %d", max_anisotropy);
	message("<gl> GL_max_texture_size: %d", renderer->max_texture_size);
	tmu_count = UNITS;
	merge_size = 3000;

	memset(&reg.current, 0, sizeof(reg.current));
	reset_state(&reg.current);
	for (int k = 0; k < UNITS; k++)
		reg.current.t_state[k].texenv.mode = EN_MODULATE;  // as OpenGL begins
	default_clear_color = 0;
	if (!es) {
		gl.GenVertexArrays(1, &vertex_array);
		gl.BindVertexArray(vertex_array);
	}
	vertices.target = GL_ARRAY_BUFFER;
	vertices.size = 8 << 20;
	indices.target = GL_ELEMENT_ARRAY_BUFFER;
	indices.size = 2 << 20;
	vertices.used = vertices.size;  // the first use asks for the memory
	indices.used = indices.size;
	if (!es) {
		gl.GenBuffers(1, &vertices.id);
		gl.GenBuffers(1, &indices.id);
		gl.BindBuffer(vertices.target, vertices.id);
		gl.BindBuffer(indices.target, indices.id);
	}
	arrays = 0;
	for (unsigned int k = 0; k < A_TEXCOORD + UNITS; k++) {  // as OpenGL begins
		values[k][0] = values[k][1] = values[k][2] = 0.0f;
		values[k][3] = 1.0f;
	}
	sent_known = false;
	use_array(A_POSITION, true);
	gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
	gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
	gl.FrontFace(GL_CW);
	gl.Enable(GL_DEPTH_TEST);
	static const char all_of_it[] = "IN vec4 position;\nOUT vec2 tc;\nvoid main() {\n\ttc = position.xy * 0.5 + 0.5;\n\tgl_Position = position;\n}\n";
	copy_program = build(all_of_it, "IN FINE vec2 tc;\nuniform sampler2D map;\nvoid main() {\n\tRESULT = vec4(TEXTURE(map, tc).rgb, 1.0);\n}\n");
	gamma_program = build(all_of_it, "IN FINE vec2 tc;\nuniform sampler2D map;\nuniform float gamma;\nvoid main() {\n\tRESULT = vec4(pow(TEXTURE(map, tc).rgb, vec3(gamma)), 1.0);\n}\n");
	gamma_value = gl.GetUniformLocation(gamma_program, "gamma");
	stamp_program = build(all_of_it, "IN FINE vec2 tc;\nuniform sampler2D map;\nuniform float alpha;\nvoid main() {\n\tRESULT = TEXTURE(map, tc) * vec4(1.0, 1.0, 1.0, alpha);\n}\n");
	stamp_alpha = gl.GetUniformLocation(stamp_program, "alpha");
	gl.GenFramebuffers(1, &control_frame);
	static const unsigned char black[4] = { 0, 0, 0, 255 };
	gl.GenTextures(1, &shade_texture);
	gl.ActiveTexture(GL_TEXTURE0);
	gl.BindTexture(GL_TEXTURE_2D, shade_texture);
	gl.TexImage2D(GL_TEXTURE_2D, 0, es2 ? GL_RGBA : GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	gl.BindTexture(GL_TEXTURE_2D, 0);
	bound[0] = 0;
	control_program = build(
		"IN vec4 position;\nOUT vec2 tc;\nvoid main() {\n\ttc = position.xy;\n\tgl_Position = position;\n}\n",
		// look: number of lines, size of a pixel, 1 when pressed, half width of a line.
		// A disc with a ring at its edge and the lines on it; both have a dark edge, so that they are seen before a bright wall
		"#ifdef GL_ES\n#if __VERSION__ > 100 || defined(GL_FRAGMENT_PRECISION_HIGH)\nprecision highp float;\n#endif\n#endif\n"
		"IN vec2 tc;\nuniform vec4 line[12];\nuniform vec4 look;\nvoid main() {\n\tfloat d = length(tc), n = 1.0;\n"
		"\tfor (int i = 0; i < 12; i++) {\n\t\tif (i >= int(look.x))\n\t\t\tbreak;\n\t\tvec2 a = tc - line[i].xy, b = line[i].zw - line[i].xy;\n"
		"\t\tn = min(n, length(a - b * clamp(dot(a, b) / dot(b, b), 0.0, 1.0)));\n\t}\n"
		"\tfloat a = mix(0.18, 0.5, look.z) * (1.0 - smoothstep(1.0 - look.y, 1.0, d));\n"
		"\ta = max(a, 0.6 * (1.0 - smoothstep(0.4 * look.w, 0.4 * look.w + look.y, abs(d - 0.98 + 0.4 * look.w))));\n"
		"\ta = max(a, 0.8 * (1.0 - smoothstep(look.w, look.w + look.y, n)));\n"
		"\tfloat e = 0.45 * max(1.0 - smoothstep(look.w, 2.5 * look.w, n), 1.0 - smoothstep(0.4 * look.w, 2.0 * look.w, abs(d - 0.98 + 0.4 * look.w)));\n"
		"\te *= 1.0 - smoothstep(1.0 - look.y, 1.0, d);\n\tfloat both = a + e * (1.0 - a);\n\tRESULT = vec4(vec3(a / max(both, 0.001)), both);\n}\n");
	control_line = gl.GetUniformLocation(control_program, "line[0]");
	control_look = gl.GetUniformLocation(control_program, "look");
	gl_gamma.read_only = windowed;
	gl_wireframe.user = this;
	if (!open_frame(mode->x_res, mode->y_res))
		return false;
	swap_buffers();
	message("<gl> mode init finished ...");
	return true;
}

// The context goes with everything in it. The engine has given all its textures back before it comes here (rend_shutdown_mode).
void render_device_t::mode_shutdown()
{
	if (state != HS_shutdown) {
		if (current_renderer && current_renderer->current_mode) {
			port_gl_close();
			memset(&frame, 0, sizeof(frame));
			memset(&world, 0, sizeof(world));
			program = 0;
			memset(programs, 0, sizeof(programs));
			memset(bound, 0, sizeof(bound));
			memset(control_pictures, 0, sizeof(control_pictures));
			message("<gl> shutting down video");
			hw_context_t context = *hw_get_context();
			context.window = 0;
			state = HS_shutdown;
			hw_set_new_context(&context);
		}
		device_valid = true;
	}
	r_device_t::mode_shutdown();
}

// Its picture is made again only when it looks different: worked out in each frame, the controls cost a small graphics chip a quarter of the time.
void render_device_t::make_control(int k, const port_control_t &c, float line)
{
	control_picture_t &p = control_pictures[k];
	control_picture_t now;

	memset(&now, 0, sizeof(now));
	now.texture = p.texture;
	now.size = v_max((int)(2.0f * c.r), 1);
	now.look[0] = (float)c.line_count;
	now.look[1] = 1.5f / c.r;
	now.look[2] = c.down ? 1.0f : 0.0f;
	now.look[3] = line;
	if (c.line_count)
		memcpy(now.lines, c.lines, c.line_count * sizeof(now.lines[0]));
	if (p.texture && !memcmp(&p, &now, sizeof(now)))
		return;
	gl.ActiveTexture(GL_TEXTURE0);
	bound[0] = 0;
	if (!p.texture || p.size != now.size) {
		if (!now.texture)
			gl.GenTextures(1, &now.texture);
		gl.BindTexture(GL_TEXTURE_2D, now.texture);
		gl.TexImage2D(GL_TEXTURE_2D, 0, es2 ? GL_RGBA : GL_RGBA8, now.size, now.size, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
		gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	p = now;
	gl.BindTexture(GL_TEXTURE_2D, 0);
	gl.BindFramebuffer(GL_FRAMEBUFFER, control_frame);
	gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, p.texture, 0);
	gl.Viewport(0, 0, p.size, p.size);
	cover(control_program);
	gl.Disable(GL_BLEND);
	if (c.line_count)
		gl.Uniform4fv(control_line, c.line_count, p.lines[0]);
	gl.Uniform4f(control_look, p.look[0], p.look[1], p.look[2], p.look[3]);
	gl.DrawArrays(GL_TRIANGLES, 0, 3);
}

// Into the finished picture: t, or the window
void render_device_t::draw_controls(target_t *t)
{
	int w, h;

	port_window_size(&w, &h);
	for (int k = 0; k < PORT_CONTROLS; k++)
		if (port_controls[k].alpha > 0.0f && port_controls[k].shade <= 0.0f)
			make_control(k, port_controls[k], 0.004f * h / port_controls[k].r);
	gl.BindFramebuffer(GL_FRAMEBUFFER, t ? t->id : 0);
	cover(stamp_program);
	gl.Enable(GL_BLEND);
	gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	bound[0] = 0;
	gl.ActiveTexture(GL_TEXTURE0);
	for (int k = 0; k < PORT_CONTROLS; k++) {
		const port_control_t &c = port_controls[k];
		if (c.alpha <= 0.0f)
			continue;
		int size = v_max((int)(2.0f * c.r), 1);
		gl.Viewport((GLint)(c.x - c.r), (GLint)(h - c.y - c.r), size, size);
		gl.BindTexture(GL_TEXTURE_2D, c.shade > 0.0f ? shade_texture : control_pictures[k].texture);
		gl.Uniform1f(stamp_alpha, c.shade > 0.0f ? c.shade : c.alpha);
		gl.DrawArrays(GL_TRIANGLES, 0, 3);
	}
}

void render_device_t::present()
{
	int w, h;

	finish_world();
	if (port_on_swap) {
		if (port_controls_in_shot && port_controls_shown) {
			draw_controls(&frame);
		}
		if (GLuint wrong = gl.GetError()) {
			if (!(bad_states & 8))
				error("<gl> error %x", wrong);
			bad_states |= 8;
		}
		port_on_swap();
	}
	if (!straight) {
		port_window_size(&w, &h);
		gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
		gl.Viewport(0, 0, w, h);
		show(&frame, gamma());
	}
	if (port_controls_shown && !(straight && port_on_swap && port_controls_in_shot))
		draw_controls(0);
	port_widescreen = (float)v_atof(r_widescreen.get_value()) / 100.0f;
	port_gl_swap(gl_sync.get_value()[0] != '0', v_atof(r_maxfps.get_value()));

	gl.Enable(GL_DEPTH_TEST);
	if (scale != v_atoi(r_scale.get_value()) || straight != can_be_straight(frame.width, frame.height))
		open_frame(frame.width, frame.height);
	draw_into(world.id ? &world : &frame);
}

void render_device_t::swap_buffers()
{
	if (frame.width)
		present();
	r_device_t::swap_buffers();
}

void render_device_t::clear(unsigned long mask, unsigned long color)
{
	GLuint flags = 0;

	r_device_t::clear(mask, color);
	if (mask & 1) {
		flags = GL_COLOR_BUFFER_BIT;
		default_clear_color = color;
		gl.ClearColor((color & 0xff) * (1.0f / 255.0f), ((color >> 8) & 0xff) * (1.0f / 255.0f), ((color >> 16) & 0xff) * (1.0f / 255.0f), 1.0f);
	}
	if (mask & 2) {
		flags |= GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;  // nothing uses the stencil, but what is not cleared may have to be kept for the next frame
		gl.DepthMask(1);
		sent_known = false;
	}
	if (flags)
		gl.Clear(flags);
}

// glFrustum
void render_device_t::frustum(rect_t *rect, float near_plane, float far_plane, float fov)
{
	reg.current.p_state.rect = *rect;
	reg.current.p_state.near_plane = near_plane;
	reg.current.p_state.far_plane = far_plane;
	reg.current.p_state.fov = fov;
	float width = rect->r - rect->l, height = rect->t - rect->b, half = near_plane * (float)tan(DEG2RAD(fov / 2.0f));
	float x = width > height ? half : width / height * half, y = width > height ? height / width * half : half;  // the angle is that of the longer side
	memset(projection, 0, sizeof(projection));
	projection[0] = near_plane / x;
	projection[5] = near_plane / y;
	projection[10] = -(far_plane + near_plane) / (far_plane - near_plane);
	projection[11] = -1.0f;
	projection[14] = -2.0f * far_plane * near_plane / (far_plane - near_plane);
	memset(modelview, 0, sizeof(modelview));
	modelview[0] = modelview[5] = modelview[10] = modelview[15] = 1.0f;
	projection_mode = PM_FRUSTUM;
}

// glOrtho. The 2D layer was made for 4:3 and stands in the middle of other screens; what covers it from edge to edge goes on to the edges of the window
// (rend_sub_bitmap, port/overlay.json).
void render_device_t::ortho(rect_t *rect, float near_plane, float far_plane, float fov)
{
	float x, y;

	port_edges(&x, &y);
	memset(projection, 0, sizeof(projection));
	projection[0] = 2.0f / ((rect->r - rect->l) * x);
	projection[5] = 2.0f / ((rect->t - rect->b) * y);
	projection[10] = -2.0f / (far_plane - near_plane);
	projection[12] = -(rect->r + rect->l) / (rect->r - rect->l);
	projection[13] = -(rect->t + rect->b) / (rect->t - rect->b);
	projection[14] = -(far_plane + near_plane) / (far_plane - near_plane);
	projection[15] = 1.0f;
	memset(modelview, 0, sizeof(modelview));
	modelview[0] = modelview[5] = modelview[10] = modelview[15] = 1.0f;
	projection_mode = PM_ORTHO;
}

void render_device_t::modelview_set(const matrix_t *matrix)
{
	matrix_t m;

	if (projection_mode == PM_FRUSTUM) {
		mult_matrix_matrix_no(&m, *matrix, *rend_camera_matrix());
		mult_matrix_matrix_lo(&m, m, *(const matrix_t *)flip_z);
	} else
		mult_matrix_matrix_lo(&m, *matrix, *(const matrix_t *)flip_z);
	memcpy(modelview, &m, sizeof(modelview));
}

void render_device_t::modelview_identity() { memcpy(modelview, flip_z, sizeof(modelview)); }

void render_device_t::viewport(rect_t *rect)
{
	r_device_t::viewport(rect);
	view[0] = (int)rect->l;
	view[1] = (int)rect->b;
	view[2] = (int)(rect->r - rect->l);
	view[3] = (int)(rect->t - rect->b);
	const r_mode_t *mode = current_renderer->current_mode;
	if (frame.width != mode->x_res || frame.height != mode->y_res)  // the window has changed
		open_frame(mode->x_res, mode->y_res);
	else
		draw_into(target);
}

void render_device_t::get_image(void *image, rect_t *rect)
{
	int w = (int)(rect->r - rect->l);
	int h = (int)(rect->t - rect->b);
	unsigned char *rgba = (unsigned char *)malloc(w * h * 4);  // OpenGL ES reads only RGBA
	unsigned char *d = (unsigned char *)image;

	finish_world();
	gl.ReadPixels((GLint)rect->l, (GLint)rect->b, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	for (int k = 0; k < w * h; k++, d += 3)
		memcpy(d, rgba + k * 4, 3);
	free(rgba);
	hbmp_flip(RGB, w, h, image);
}

void render_device_t::bind(unsigned int unit, texture_t *texture)
{
	gl.ActiveTexture(GL_TEXTURE0 + unit);
	if (bound[unit] != texture) {
		gl.BindTexture(GL_TEXTURE_2D, texture ? texture->id : 0);
		bound[unit] = texture;
	}
}

// Order of the channels -> RGBA; without alpha it becomes 255.
static void to_rgba(unsigned char *d, const void *surface, int count, hbmp_type type, bool alpha)
{
	const unsigned char *s = (const unsigned char *)surface;
	int size = type == RGBA || type == BGRA ? 4 : 3;
	int red = type == RGBA || type == RGB ? 0 : 2;

	for (; count > 0; count--, s += size, d += 4) {
		d[0] = s[red];
		d[1] = s[1];
		d[2] = s[2 - red];
		d[3] = alpha ? s[3] : 255;
	}
}

// As gl_device_t::hw_load; the state of the unit says how the picture is to be loaded.
void render_device_t::hw_load(c_item_t *item)
{
	unsigned int unit = reg.current.s_state.unit;
	r_state_t::t_state_s *t = &reg.current.t_state[unit];
	texture_t *texture = (texture_t *)item->hw_data;
	hbmp_t *bmp = (hbmp_t *)(item->im_data ? item->im_data : ci_get_mem_nofail(item));
	unsigned char *rgba;

	if (bmp->type != RGBA && bmp->type != BGRA && bmp->type != RGB && bmp->type != BGR) {
		error("<gl> unsupported image type");
		item->im_data = 0;
		return;
	}
	if (texture) {  // only the changed part is loaded again
		int x = 0, y = 0, w = bmp->x_size, h = bmp->y_size;
		void *part = 0;
		bind(unit, texture);
		t->obj.handle = texture;
		if ((bmp->flags & 0x1000) && bmp->change.r > bmp->change.l && bmp->change.b > bmp->change.t) {
			x = bmp->change.l;
			y = bmp->change.t;
			w = bmp->change.r - x;
			h = bmp->change.b - y;
			part = malloc(w * h * 4);
			hbmp_build_change((unsigned char *)part, bmp, 1, 1);
		}
		rgba = (unsigned char *)malloc(w * h * 4);
		to_rgba(rgba, part ? part : bmp->surface, w * h, bmp->type, texture->alpha);
		gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
		free(rgba);
		free(part);
		bmp->flags &= ~0x1000;
		item->flags |= 4;
		item->im_data = 0;
		return;
	}

	texture = new texture_t;
	gl.GenTextures(1, &texture->id);
	bind(unit, texture);
	t->obj.handle = texture;

	hbmp_t temp;
	hbmp_t *image = bmp;
	void *surface = bmp->surface, *built = 0;
	if (hbmp_build_compatible(&temp, bmp, false)) {
		image = &temp;
		surface = built = malloc(hbmp_mem_size(temp.x_size, temp.y_size, temp.mip_count, temp.type));
		build_surface(surface, &temp, bmp);
	}
	texture->alpha = (image->type == RGBA || image->type == BGRA) && !(image->flags & 1);
	int max_levels = bit_size(current_renderer->max_texture_size) + 1;
	int levels = bit_size(v_max(image->x_size, image->y_size)) + 1;
	int first = levels > max_levels ? levels - max_levels : 0;
	int count = 1;
	if (!(t->obj.flags & 0x20)) {
		first = v_max(v_min(v_atoi(gl_tex_detail.get_value()), levels - 1), first);
		count = levels - first;
	}
	mip_set_ptr(image, surface);
	for (int k = 0; k < first; k++) {
		if (image->mip_count == 1)
			mip_gen_next();
		else
			mip_skip_next();
	}
	rgba = (unsigned char *)malloc(mip_width * mip_height * 4);
	to_rgba(rgba, mip_surface, mip_width * mip_height, image->type, texture->alpha);
	gl.TexImage2D(GL_TEXTURE_2D, 0, es2 ? GL_RGBA : GL_RGBA8, mip_width, mip_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	free(rgba);
	mip_destroy();
	free(built);
	if (count > 1)
		gl.GenerateMipmap(GL_TEXTURE_2D);

	for (int k = 0; k < 2; k++)
		gl.TexParameteri(GL_TEXTURE_2D, k ? GL_TEXTURE_WRAP_T : GL_TEXTURE_WRAP_S, t->obj.addr[k] == P_CLAMP ? GL_CLAMP_TO_EDGE : GL_REPEAT);
	p_st min = t->obj.filter.min;
	p_st mag = t->obj.filter.mag != FLT_DEFAULT ? t->obj.filter.mag : FLT_LINEAR;
	int filter = v_clamp(v_atoi(gl_tex_filter.get_value()), 0, 6);  // 6, of the port only: 5 and anisotropic
	if (count == 1) {
		if (min == FLT_NEAREST_MIPMAP_NEAREST || min == FLT_NEAREST_MIPMAP_LINEAR)
			min = FLT_NEAREST;
		else if (min == FLT_LINEAR_MIPMAP_NEAREST || min == FLT_LINEAR_MIPMAP_LINEAR || min == FLT_DEFAULT)
			min = FLT_LINEAR;
		else
			min = mag;
	} else {
		if (min == FLT_DEFAULT) {
			min = (p_st)(v_min(filter, 5) + FLT_NEAREST);
			if (filter == 3 && t->obj.filter.mag == FLT_DEFAULT)
				mag = FLT_NEAREST;  // NEAREST of the menu: the points of a texture are seen
		}
		if (filter == 6 && max_anisotropy > 1 && (min == FLT_LINEAR_MIPMAP_NEAREST || min == FLT_LINEAR_MIPMAP_LINEAR))
			gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, max_anisotropy);
	}
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_modes[min - FLT_NEAREST]);
	gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter_modes[mag - FLT_NEAREST]);
	item->flags |= 4;
	item->hw_data = texture;
	ci_hwlru_add(item);
	process_get("__rend_proc")->lock();
	item->im_data = 0;
}

void render_device_t::hw_free(c_item_t *item)
{
	texture_t *texture = (texture_t *)item->hw_data;

	for (unsigned int k = 0; k < UNITS; k++) {
		if (reg.current.t_state[k].obj.handle == texture)
			reg.current.t_state[k].obj.handle = 0;
		if (bound[k] == texture)
			bound[k] = 0;
	}
	if (texture) {
		gl.DeleteTextures(1, &texture->id);
		delete texture;
	}
	ci_hwlru_remove(item);
	item->flags &= ~4;
	item->hw_data = 0;
	process_get("__rend_proc")->unlock();
}

// Takes the state over; hw_flush draws with it. The bits of mask are those of gl_device_t::update_state.
void render_device_t::update_state(r_state_t *state, unsigned int mask)
{
	if (mask & 2) {
		unsigned int unit = reg.current.s_state.unit;
		reg.current.s_state = state->s_state;
		reg.current.s_state.unit = unit;
	}
	if (mask & 1) {
		for (unsigned int unit = 0; unit < UNITS; unit++) {
			r_state_t::t_state_s *t = &state->t_state[unit];
			r_state_t::t_state_s *current = &reg.current.t_state[unit];
			current->enabled = t->enabled;
			if (!t->enabled)
				continue;
			if (t->obj.handle != current->obj.handle || !t->obj.handle) {
				current->obj = t->obj;
				reg.current.s_state.unit = unit;  // hw_load looks at this unit
				t->obj.handle = ci_get_hw(t->obj.map[0]);
				current->obj.handle = t->obj.handle;
			}
			p_st mode = current->texenv.mode;
			current->texenv = t->texenv;
			if (t->texenv.mode != EN_REPLACE && t->texenv.mode != EN_MODULATE && t->texenv.mode != EN_ADD) {
				if (!(bad_states & 1))
					error("<gl> texture environment %d", t->texenv.mode);
				bad_states |= 1;
				current->texenv.mode = mode;  // the original leaves OpenGL as it was
			}
			memcpy(current->texgen, t->texgen, sizeof(current->texgen));
			if ((t->texgen[0].enabled && t->texgen[0].mode != P_SPHERE_MAP) || t->texgen[2].enabled || t->texgen[3].enabled) {
				if (!(bad_states & 2))
					error("<gl> texture coordinates %d", t->texgen[0].mode);
				bad_states |= 2;
			}
			current->matrix.identity = t->matrix.identity;
			if (!t->matrix.identity)
				current->matrix.m = t->matrix.m;
		}
	}
	if (mask & 8)
		reg.current.r_state = state->r_state;
}

void render_device_t::apply_state()
{
	const r_state_t::r_state_s &r = reg.current.r_state;

	program_t *p = find_program();
	if (!p) {
		if (!(bad_states & 4))
			error("<gl> too many programs");
		bad_states |= 4;
		return;
	}
	if (p != program)
		gl.UseProgram(p->id);
	program = p;
	if (changes(p->has.projection, projection, sizeof(projection)))
		gl.UniformMatrix4fv(p->projection, 1, 0, projection);
	if (changes(p->has.modelview, modelview, sizeof(modelview)))
		gl.UniformMatrix4fv(p->modelview, 1, 0, modelview);
	if (r.alpha.enabled) {
		float ref = v_clamp(r.alpha.ref, 0.0f, 1.0f);
		if (changes(&p->has.alpha_ref, &ref, sizeof(ref)))
			gl.Uniform1f(p->alpha_ref, ref);
	}
	if (r.fog.enabled) {
		float fog[4] = { r.fog.start, r.fog.end != r.fog.start ? r.fog.end : r.fog.start + 1.0f, r.fog.density, 0.0f };
		float color[4] = { (r.fog.color & 0xff) * (1.0f / 255.0f), ((r.fog.color >> 8) & 0xff) * (1.0f / 255.0f), ((r.fog.color >> 16) & 0xff) * (1.0f / 255.0f), 0.0f };
		if (changes(p->has.fog, fog, sizeof(fog)))
			gl.Uniform4f(p->fog, fog[0], fog[1], fog[2], fog[3]);
		if (changes(p->has.fog_color, color, sizeof(color)))
			gl.Uniform4f(p->fog_color, color[0], color[1], color[2], color[3]);
	}
	for (unsigned int k = 0; k < UNITS; k++) {
		const r_state_t::t_state_s &t = reg.current.t_state[k];
		if (!t.enabled || !t.obj.handle)
			continue;
		if (bound[k] != t.obj.handle)
			bind(k, (texture_t *)t.obj.handle);
		// 1 is the value the engine means as "none" (r_device_t::reset_state): the original never sends it to OpenGL, where the bias begins with 0
		float bias = t.texenv.lod_bias == 1.0f ? 0.0f : t.texenv.lod_bias;
		if (changes(&p->has.bias[k], &bias, sizeof(bias)))
			gl.Uniform1f(p->bias[k], bias);
		if (!t.matrix.identity && changes(p->has.matrix[k], &t.matrix.m, sizeof(p->has.matrix[k])))
			gl.UniformMatrix4fv(p->matrix[k], 1, 0, p->has.matrix[k]);
	}

	if (!sent_known || memcmp(&sent.depth, &r.depth, sizeof(r.depth))) {
		gl.DepthMask(r.depth.enabled != 0);
		gl.DepthRangef(r.depth.range.min, r.depth.range.max);
		gl.DepthFunc(compare_funcs[r.depth.func - P_ALWAYS]);
		if (r.depth.offset.enabled) {
			gl.Enable(GL_POLYGON_OFFSET_FILL);
			gl.PolygonOffset(-1.0f, -(float)r.depth.offset.amount);
		} else
			gl.Disable(GL_POLYGON_OFFSET_FILL);
	}
	if (!sent_known || memcmp(&sent.blend, &r.blend, sizeof(r.blend))) {
		if (r.blend.enabled) {
			gl.Enable(GL_BLEND);
			gl.BlendFunc(blend_modes[r.blend.src - P_ZERO], blend_modes[r.blend.dst - P_ZERO]);
		} else
			gl.Disable(GL_BLEND);
	}
	if (!sent_known || memcmp(&sent.cull, &r.cull, sizeof(r.cull))) {
		if (r.cull.enabled) {
			gl.Enable(GL_CULL_FACE);
			gl.CullFace(r.cull.mode == P_FRONT ? GL_FRONT : GL_BACK);
		} else
			gl.Disable(GL_CULL_FACE);
	}
	sent = r;
	sent_known = true;
}

// Opens the buffer for up to size bytes, once for a draw: each time may cost a call of the system.
// Not in OpenGL ES: the driver of an Adreno 750 sleeps about 0.9 ms in each glMapBufferRange, although it is unsynchronized: 3 frames a second instead of
// 120. There the driver takes the data from the memory of the engine during the draw; OpenGL ES 3 allows that while no buffer and no vertex array is bound.
void render_device_t::open_stream(stream_t *s, unsigned int size)
{
	if (es)
		return;
	if (s->used + size > s->size) {
		gl.BufferData(s->target, s->size, 0, GL_STREAM_DRAW);
		s->used = 0;
	}
	s->open = (char *)gl.MapBufferRange(s->target, s->used, size, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT);
}

// Copies data into the open buffer; gives its place there, in OpenGL ES the address of the data.
size_t render_device_t::put(stream_t *s, const void *data, unsigned int size)
{
	if (es)
		return (size_t)data;
	unsigned int place = s->used, step = (size + 3) & ~3;

	if (s->open) {
		memcpy(s->open, data, size);
		s->open += step;
	}
	s->used += step;
	return place;
}

void render_device_t::close_stream(stream_t *s)
{
	if (!es)
		gl.UnmapBuffer(s->target);
}

void render_device_t::draw(GLuint mode, int v_count, const unsigned short *index, int i_count)
{
	const r_state_t::s_state_s &s = reg.current.s_state;
	unsigned int need = v_count * (12 + 12 + 4 + 8 * UNITS) + 64;

	if (v_count <= 0 || !s.vertex_state || !s.vertex_ptr || need > vertices.size || i_count * 2u + 4 > indices.size)
		return;
	if (projection_mode == PM_ORTHO)
		finish_world();
	apply_state();
	if (!program)
		return;
	open_stream(&vertices, need);
	gl.VertexAttribPointer(A_POSITION, 3, GL_FLOAT, 0, 0, (void *)put(&vertices, s.vertex_ptr, v_count * 12));
	if (s.normal_state && s.normal_ptr) {
		use_array(A_NORMAL, true);
		gl.VertexAttribPointer(A_NORMAL, 3, GL_FLOAT, 0, 0, (void *)put(&vertices, s.normal_ptr, v_count * 12));
	} else {
		use_array(A_NORMAL, false);
		set_value(A_NORMAL, 0.0f, 0.0f, 1.0f, 0.0f);
	}
	if (s.diffuse_state && s.diffuse_ptr) {
		use_array(A_COLOR, true);
		gl.VertexAttribPointer(A_COLOR, 4, GL_UNSIGNED_BYTE, 1, 0, (void *)put(&vertices, s.diffuse_ptr, v_count * 4));
	} else {
		const unsigned char *c = (const unsigned char *)&reg.current.r_state.primary;
		use_array(A_COLOR, false);
		set_value(A_COLOR, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, c[3] / 255.0f);
	}
	for (unsigned int k = 0; k < UNITS; k++) {
		if (reg.current.t_state[k].enabled && s.texcoord_state[k] && s.texcoord_ptr[k]) {
			use_array(A_TEXCOORD + k, true);
			gl.VertexAttribPointer(A_TEXCOORD + k, 2, GL_FLOAT, 0, 0, (void *)put(&vertices, s.texcoord_ptr[k], v_count * 8));
		} else {
			use_array(A_TEXCOORD + k, false);
			set_value(A_TEXCOORD + k, 0.0f, 0.0f, 0.0f, 1.0f);
		}
	}
	close_stream(&vertices);
	if (!i_count) {
		gl.DrawArrays(mode, 0, v_count);
		return;
	}
	open_stream(&indices, i_count * 2 + 4);
	size_t place = put(&indices, index, i_count * 2);
	close_stream(&indices);
	if (es2)
		gl.DrawElements(mode, i_count, GL_UNSIGNED_SHORT, (void *)place);
	else  // tells the driver what it otherwise looks for in the indices
		gl.DrawRangeElements(mode, 0, v_count - 1, i_count, GL_UNSIGNED_SHORT, (void *)place);
}

void render_device_t::hw_flush()
{
	int v_count = reg.vpacket->driver->v_count(reg.vpacket);
	int i_count = reg.ipacket ? (reg.proto->count ? reg.proto->count : reg.ipacket->driver->i_count(reg.ipacket)) : 0;
	int count = i_count ? i_count : v_count;
	const unsigned short *index = i_count ? reg.ipacket->driver->i_stream(reg.ipacket, reg.proto) : 0;
	GLuint mode;

	switch (reg.proto->type) {
	case G_TRIANGLE_LIST:
		stats.tc += count / 3;
		mode = GL_TRIANGLES;
		break;
	case G_TRIANGLE_STRIP:
		stats.tc += count - 1;
		mode = GL_TRIANGLE_STRIP;
		break;
	case G_TRIANGLE_FAN:
		stats.tc += count - 1;
		mode = GL_TRIANGLE_FAN;
		break;
	default:
		error("<gl> wrong geometry type");
		return;
	}
	if (reg.current.r_state.polygon.mode != P_LINE) {
		draw(mode, v_count, index, i_count);
		return;
	}
	// r_wireframe: OpenGL ES has no glPolygonMode, so the edges are drawn as lines
	unsigned short *lines = (unsigned short *)malloc(count * 12 + 12);
	int n = 0;
	for (int k = 2; k < count; k += mode == GL_TRIANGLES ? 3 : 1) {
		int corner[3] = { mode == GL_TRIANGLE_FAN ? 0 : k - 2, k - 1, k };
		for (int e = 0; e < 3; e++) {
			int a = corner[e], b = corner[(e + 1) % 3];
			lines[n++] = index ? index[a] : a;
			lines[n++] = index ? index[b] : b;
		}
	}
	draw(GL_LINES, v_count, lines, n);
	free(lines);
}

void render_device_t::line(unsigned long color, const vec3_t &a, const vec3_t &b)
{
	vec3_t points[2] = { a, b };
	line_strip(color, points, 2);
}

void render_device_t::line_strip(unsigned long color, const vec3_t *points, int count)
{
	r_state_t state;

	memset(&state.s_state, 0, sizeof(state.s_state));
	reset_state(&state);
	modelview_set(rend_get_matrix());
	state.r_state.primary = color;
	state.r_state.depth.enabled = true;
	state.s_state.vertex_state = true;
	state.s_state.vertex_ptr = (void *)points;
	update_state(&state, 0xf);
	draw(GL_LINE_STRIP, count, 0, 0);
}

// As gl_device_t::recache_v: the streams of one pass that stay as they are go into the state of the pass.
void render_device_t::recache_v(unsigned int pass)
{
	cspass_t *cpass = &reg.cshader->pass[pass];
	r_state_t *state = &reg.state[pass];

	reg.d_stream = reg.v_stream = reg.n_stream = 0;
	for (unsigned int k = 0; k < UNITS; k++)
		reg.c_stream[k] = 0;
	for (unsigned int sid = 1; sid <= 7; sid++) {
		cspass_t::s_t *s = &cpass->s[sid];
		if (s->size) {
			if (sid >= 4)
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
	for (unsigned int layer = 0; layer < cpass->layer_count && layer < UNITS; layer++) {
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

extern "C" dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	HINSTANCE dll = (HINSTANCE)host->dll_handle;
	messages_if_init(dll);
	vfs_if_init(dll);
	mem_if_init(dll);
	r_if_init(dll);
	sys_if_init(dll);
	hw_if_init(dll);
	cmd_if_init(dll);
	vprocess_if_init(dll);
	core_if_init(dll);
	guard = new render_proc_t(handle);
	process_add(guard, -1, 0, 0);
	device = new render_device_t;
	hw_device_insert(device);
	return guard;
}

extern "C" void DLL_shutdown() {}

// The tables of the engine's functions, as in src/gl/gl_dll.cpp
#include "vexgen/vfs_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/core_if.cpp"
