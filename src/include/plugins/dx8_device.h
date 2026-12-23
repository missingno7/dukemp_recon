// Classes shared by dx8_dll.cpp and dx8.cpp. The original has separate objects for the two. File name: ours.
#ifndef DX8_DEVICE_H
#define DX8_DEVICE_H
#define DIRECT3D_VERSION 0x0800
#include <windows.h>
#include <d3d8.h>
#include <math.h>
#include <new.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/p3_asm.h"
#include "p3/if_hw.h"

struct hw_context_t {  // size 8 or more
	HWND main;                // 0x0  the window that exists always
	HWND window;             // 0x4
};

inline r_buffer_t::r_buffer_t() { fixed = 0; size = 0; pos = 0; ptr = 0; device = 0; }
inline void r_buffer_t::set_device(r_device_t *d) { device = d; }
inline void r_buffer_t::unfix() { fixed = 0; }
inline void r_buffer_t::fix(int state) { fixed = state; }

struct dx8_range_t {  // size 0x18, data of a node: part of a vertex or index buffer
	vdatalist_t::node_t *node;     // 0x0
	class dx8_buffer_t *buffer;    // 0x4
	vptrlist_t::node_t *pos;       // 0x8
	unsigned int base;             // 0xc
	int unk_10;                    // 0x10
	unsigned short stride;         // 0x14
	unsigned short dynamic;        // 0x16
};

struct dx8_cache_t {  // size 0x1c, hardware data of a render packet
	vdatalist_t::node_t *node;     // 0x0
	vptrlist_t vertices;           // 0x4   dx8_range_t
	dx8_range_t *indices;          // 0x18

	dx8_cache_t() { node = 0; indices = 0; }
};

struct dx8_decl_t {  // size 0x10, vertex shader declaration
	vdatalist_t::node_t *node;     // 0x0
	int key;                       // 0x4
	DWORD handle;                  // 0x8
	int refs;                      // 0xc
};

// Common part of both buffer kinds; the original may have repeated it, the handle has another type.
class dx8_buffer_t : public r_buffer_t {  // size 0x44
public:
	BYTE *locked;                  // 0x30
	class dx8_device_t *owner;     // 0x34
	IDirect3DDevice8 *d3d_device;  // 0x38
	int unk_3c;                    // 0x3c
	union {
		IDirect3DVertexBuffer8 *vb;   // 0x40
		IDirect3DIndexBuffer8 *ib;    // 0x40
	};
};

class dx8_vbuffer_t : public dx8_buffer_t {
public:
	dx8_vbuffer_t(dx8_device_t *owner, IDirect3DDevice8 *d3d_device);
	virtual ~dx8_vbuffer_t();
	virtual int get_free(unsigned int stride);
	virtual void reset();
	virtual void *lock(unsigned int stride, unsigned int count);
	virtual void unlock();
	virtual void hook(void *range);
	virtual void remove(void *range);
};

class dx8_ibuffer_t : public dx8_buffer_t {
public:
	dx8_ibuffer_t(dx8_device_t *owner, IDirect3DDevice8 *d3d_device);
	virtual ~dx8_ibuffer_t();
	virtual int get_free(unsigned int stride);
	virtual void reset();
	virtual void *lock(unsigned int stride, unsigned int count);
	virtual void unlock();
	virtual void hook(void *range);
	virtual void remove(void *range);
};

class dx8_renderer_t : public r_renderer_t {  // size 0xcb0
public:
	unsigned int adapter;          // 0xc9c
	GUID identifier;               // 0xca0
};

class dx8_device_t : public r_device_t {  // size 0x4d58
public:
	IDirect3DSurface8 *sync_surface;   // 0x4c28
	char unk_4c2c[16];             // 0x4c2c
	dx8_decl_t *decls[8];          // 0x4c3c
	dx8_range_t *vertices[8];      // 0x4c5c
	dx8_range_t *indices;          // 0x4c7c
	dx8_decl_t *cur_decl;          // 0x4c80
	dx8_range_t *cur_vertices;     // 0x4c84
	dx8_range_t *cur_indices;      // 0x4c88
	bmem_manager decl_mm;          // 0x4c8c
	bmem_manager range_mm;         // 0x4ca0
	bmem_manager unk_mm;           // 0x4cb4
	bmem_manager cache_mm;         // 0x4cc8
	bmem_manager node_mm;          // 0x4cdc
	vdatalist_t unk_4cf0;          // 0x4cf0
	vdatalist_t decl_list;         // 0x4d00
	vdatalist_t range_list;        // 0x4d10
	vdatalist_t unk_list;          // 0x4d20
	vdatalist_t cache_list;        // 0x4d30
	IDirect3D8 *d3d;               // 0x4d40
	IDirect3DDevice8 *d3d_device;  // 0x4d44
	IDirect3DBaseTexture8 *textures[4];   // 0x4d48

	dx8_device_t();
	virtual ~dx8_device_t();
	virtual bool detect();
	virtual bool init();
	virtual void shutdown();
	virtual void suspend();
	virtual void revive();
	virtual bool renderer_init();
	virtual void renderer_shutdown();
	virtual r_renderer_t *renderer_alloc();
	virtual bool mode_init(bool, bool);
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
	virtual void free_packet(rpacket_t *const packet);
	virtual void update_state(r_state_t *state, unsigned int mask);
	virtual void prune_v();
	virtual void recache_v(unsigned int);
	virtual void recache_i();
	virtual void hw_pass_context(unsigned int stream);
	virtual void hw_load(c_item_t *item);
	virtual void hw_free(c_item_t *item);
	virtual void hw_shd_load(c_item_t *item);
	virtual void hw_shd_free(c_item_t *item);
	virtual void begin_frame();
	virtual void end_frame();
	virtual void hw_flush();

	void create_buffers();
	void destroy_buffers();
	void release_mode();
	void start_mode();
	dx8_range_t *alloc_range();
	void free_range(dx8_range_t *range);
	dx8_cache_t *alloc_cache();
	void free_cache(dx8_cache_t *cache);
	bool check_format(UINT adapter, D3DFORMAT adapter_format, D3DFORMAT format);
	void get_format_masks(D3DFORMAT format, unsigned int *r, unsigned int *g, unsigned int *b, unsigned int *a, int *bits);
	D3DFORMAT choose_format(const hbmp_t *bmp, p_st quality);
	void set_min_filter(int unit, p_st mode);
	void set_mag_filter(int unit, p_st mode);
	dx8_decl_t *alloc_decl(int key, const DWORD *decl);
	void free_decl(dx8_decl_t *decl);
	void update_render_state(r_state_t *state);
	void update_lights(r_state_t *state);
	void update_s_state(r_state_t *state);
};

class dx8_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	dx8_proc_t(void *handle);
	virtual void dll_finish();
};

extern dx8_proc_t *dx8_guard;
extern dx8_device_t *dx8_device;

#endif
