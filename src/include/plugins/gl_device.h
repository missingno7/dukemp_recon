// Classes shared by gl_dll.cpp and gl.cpp. The original has separate objects for the two. File name: ours.
#ifndef GL_DEVICE_H
#define GL_DEVICE_H
#include <windows.h>
#include <math.h>
#include <GL/gl.h>
#define gl_read rend_gl_read  // the pointer of this name in if_rend.h
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/gl_funcs.h"
#include "p3/p3_render.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/p3_asm.h"
#undef gl_read
// Of the extensions, as glext.h names them.
#define GL_POLYGON_OFFSET_FILL_EXT 0x8037
#define GL_BGR_EXT 0x80E0
#define GL_BGRA_EXT 0x80E1
#define GL_CLAMP_TO_EDGE_EXT 0x812F
#define GL_GENERATE_MIPMAP_SGIS 0x8191
#define GL_COMPRESSED_RGB_S3TC_DXT1_EXT 0x83F0
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#define GL_TEXTURE0_ARB 0x84C0
#define GL_MAX_TEXTURE_UNITS_ARB 0x84E2
#define GL_COMPRESSED_RGB_ARB 0x84ED
#define GL_COMPRESSED_RGBA_ARB 0x84EE
#define GL_TEXTURE_FILTER_CONTROL_EXT 0x8500
#define GL_TEXTURE_LOD_BIAS_EXT 0x8501
#define GL_COMBINE4_NV 0x8503
#define GL_COMBINE_EXT 0x8570
#define GL_COMBINE_RGB_EXT 0x8571
#define GL_COMBINE_ALPHA_EXT 0x8572
#define GL_RGB_SCALE_EXT 0x8573
#define GL_ADD_SIGNED_EXT 0x8574
#define GL_INTERPOLATE_EXT 0x8575
#define GL_CONSTANT_EXT 0x8576
#define GL_PRIMARY_COLOR_EXT 0x8577
#define GL_PREVIOUS_EXT 0x8578
#define GL_SOURCE0_RGB_EXT 0x8580
#define GL_SOURCE1_RGB_EXT 0x8581
#define GL_SOURCE2_RGB_EXT 0x8582
#define GL_SOURCE3_RGB_NV 0x8583
#define GL_OPERAND0_RGB_EXT 0x8590
#define GL_OPERAND1_RGB_EXT 0x8591
#define GL_OPERAND2_RGB_EXT 0x8592
#define GL_OPERAND3_RGB_NV 0x8593
#include "p3/if_hw.h"

struct hw_context_t {  // size 8 or more
	HINSTANCE instance;      // 0x0
	HWND window;             // 0x4
};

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
	virtual void unk_57(int, int, int, int) {}
	virtual void unk_58(int) {}
	virtual void unk_59(int) {}
	virtual void unk_60(int, int) {}
	virtual void unk_61(int) {}
	virtual void unk_62(int) {}
	virtual void unk_63(int) {}
	virtual void unk_64(int, int) {}
	virtual void unk_65(int, int, int, int) {}
	virtual void unk_66(int) {}
	virtual void unk_67(int, int) {}
	virtual void unk_68(int) {}
	virtual void unk_69(int, int) {}

	void extensions_init();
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

bool gl_free();

extern gl_proc_t *gl_guard;
extern gl_device_t *gl_device;

#endif
