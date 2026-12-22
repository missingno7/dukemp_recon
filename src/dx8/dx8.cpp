// dx8.dll: Direct3D 8 renderer.
// Names of the virtual functions come from r_device_t and r_buffer_t (CodeView); private names and types are ours.
#define DIRECT3D_VERSION 0x0800
#include <windows.h>
#include <d3d8.h>
#include <math.h>
#include <new.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/cvar_def.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/p3_asm.h"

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
	int unk_ca0[4];                // 0xca0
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

bool dx8_set_gamma(cvar_def_t *cvar, const char *value);
bool dx8_set_wireframe(cvar_def_t *cvar, const char *value);

static const char *device_name = "Direct3D8";
static const char *device_ref_name = "dx8";

static cvar_def_t dx8_fullscreen = { "dx8_fullscreen", "0", 0, 0, true };
static cvar_def_t dx8_gamma = { "dx8_gamma", "1.0", 1, dx8_set_gamma, true };
static cvar_def_t dx8_tex_quality = { "dx8_tex_quality", "0", 0, 0, true };
static cvar_def_t dx8_tex_detail = { "dx8_tex_detail", "0", 0, 0, true };
static cvar_def_t dx8_tex_filter = { "dx8_tex_filter", "4", 0, 0, true };
static cvar_def_t dx8_hw = { "dx8_hw", "<unknown>", 2, 0, false, true };
static cvar_def_t dx8_version = { "dx8_version", "<unknown>", 2, 0, false, true };
static cvar_def_t dx8_wireframe = { "dx8_wireframe", "0", 0, dx8_set_wireframe, false };
static cvar_def_t dx8_pfog = { "dx8_pfog", "1", 0, 0, true };
static cvar_def_t dx8_rfog = { "dx8_rfog", "1", 0, 0, true };
static cvar_def_t dx8_tnl = { "dx8_tnl", "1", 0, 0, true };
static cvar_def_t dx8_lod_bias = { "dx8_lod_bias", "1", 0, 0, true };
static cvar_def_t dx8_tex_square = { "dx8_tex_square", "0", 0, 0, true };
static cvar_def_t dx8_displayrefresh = { "dx8_displayrefresh", "0", 0, 0, true };
static cvar_def_t dx8_acc_tmatrix = { "dx8_acc_tmatrix", "1", 0, 0, true };

// Indexed by p_st from P_ZERO.
static int blend_modes[] = {
	D3DBLEND_ZERO,
	D3DBLEND_ONE,
	D3DBLEND_SRCCOLOR,
	D3DBLEND_DESTCOLOR,
	D3DBLEND_SRCALPHA,
	D3DBLEND_DESTALPHA,
	D3DBLEND_INVSRCALPHA,
	D3DBLEND_INVSRCCOLOR,
	D3DBLEND_INVDESTALPHA,
	D3DBLEND_INVDESTCOLOR,
};

static dx8_proc_t *dx8_guard;
static dx8_device_t *dx8_device;

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	vfs_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	core_if_init(host->dll_handle);
	rgb_init();
	dx8_guard = new dx8_proc_t(handle);
	process_add(dx8_guard, -1, 0, 0);
	dx8_device = new dx8_device_t;
	hw_device_insert(dx8_device);
	return dx8_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

dx8_proc_t::dx8_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

void dx8_proc_t::dll_finish()
{
	if (dx8_device) {
		hw_device_remove(dx8_device);
		delete dx8_device;
		dx8_device = 0;
	}
}

bool dx8_set_wireframe(cvar_def_t *cvar, const char *value)
{
	dx8_device_t *device = (dx8_device_t *)cvar->user;
	if (!device)
		return false;
	device->draw_wireframe = v_atoi(value) != 0;
	return true;
}



bool dx8_set_gamma(cvar_def_t *cvar, const char *value)
{
	float gamma = v_clamp(v_atof(value), 0.25f, 2.0f);
	IDirect3DDevice8 *device = (IDirect3DDevice8 *)cvar->user;
	if (device) {
		D3DGAMMARAMP ramp;
		for (int k = 0; k < 256; k++) {
			int level = v_clamp(round_int((float)pow((k + 1) / 256.0, gamma) * 65535.0f + 0.5f), 0, 65535);
			ramp.red[k] = level;
			ramp.green[k] = level;
			ramp.blue[k] = level;
		}
		device->SetGammaRamp(0, &ramp);
	}
	return true;
}

// Swaps red and blue. Inline assembler in the original, see config/assembly.json. The name is ours.
inline DWORD swap_color(DWORD color)
{
	__asm {
		mov eax, color
		rol eax, 8
		bswap eax
		mov color, eax
	}
	return color;
}

#define COPY_VEC3(src) \
	dst[0] = src[0]; \
	dst[1] = src[1]; \
	dst[2] = src[2]; \
	src += 3; \
	dst += 3;

#define COPY_COLOR(src) \
	*dst = swap_color(*src++); \
	dst++;

#define COPY_TC(src) \
	dst[0] = src[0]; \
	dst[1] = src[1]; \
	src += 2; \
	dst += 2;

#define COPY_TC2(src0, src1) \
	dst[0] = src0[0]; \
	dst[1] = src0[1]; \
	dst[2] = src1[0]; \
	dst[3] = src1[1]; \
	src0 += 2; \
	src1 += 2; \
	dst += 4;

void fill_v(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	while (count--) {
		COPY_VEC3(v)
	}
}

void fill_vn(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
	}
}

void fill_vnd(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
		COPY_COLOR(d)
	}
}

void fill_vt(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *t = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_TC(t)
	}
}

void fill_vnt(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	const DWORD *t = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
		COPY_TC(t)
	}
}

void fill_vdt(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	const DWORD *t = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_COLOR(d)
		COPY_TC(t)
	}
}

void fill_vndt(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	const DWORD *t = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
		COPY_COLOR(d)
		COPY_TC(t)
	}
}

void fill_vt2(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *t1 = (const DWORD *)reg->c_stream[1]->src;
	const DWORD *t0 = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_TC2(t0, t1)
	}
}

void fill_vnt2(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	const DWORD *t1 = (const DWORD *)reg->c_stream[1]->src;
	const DWORD *t0 = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
		COPY_TC2(t0, t1)
	}
}

void fill_vdt2(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	const DWORD *t1 = (const DWORD *)reg->c_stream[1]->src;
	const DWORD *t0 = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_COLOR(d)
		COPY_TC2(t0, t1)
	}
}

void fill_vndt2(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *n = (const DWORD *)reg->n_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	const DWORD *t1 = (const DWORD *)reg->c_stream[1]->src;
	const DWORD *t0 = (const DWORD *)reg->c_stream[0]->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_VEC3(n)
		COPY_COLOR(d)
		COPY_TC2(t0, t1)
	}
}

#define VBUFFER_SIZE 0x40000
#define IBUFFER_SIZE 0x20000

dx8_vbuffer_t::dx8_vbuffer_t(dx8_device_t *_owner, IDirect3DDevice8 *_d3d_device)
{
	d3d_device = _d3d_device;
	owner = _owner;
	d3d_device->CreateVertexBuffer(VBUFFER_SIZE, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &vb);
	size = VBUFFER_SIZE;
	pos = 0;
	locked = 0;
}

dx8_vbuffer_t::~dx8_vbuffer_t()
{
	vb->Release();
	vb = 0;
}

void dx8_vbuffer_t::hook(void *data)
{
	dx8_range_t *range = (dx8_range_t *)data;
	range->buffer = this;
	range->pos = i.append(range);
}

void dx8_vbuffer_t::remove(void *data)
{
	dx8_range_t *range = (dx8_range_t *)data;
	i.remove_pos(range->pos);
	range->buffer = 0;
	range->pos = 0;
}

void dx8_vbuffer_t::reset()
{
	r_buffer_t::reset();
	pos = 0;
}

int dx8_vbuffer_t::get_free(unsigned int stride)
{
	return (int)(size - pos - stride + 1) / (int)stride;
}

void *dx8_vbuffer_t::lock(unsigned int stride, unsigned int count)
{
	get_free(stride);
	doffset = (pos + stride - 1) / stride;
	unsigned int offset = doffset * stride;
	unsigned int bytes = stride * count;
	pos = offset + bytes;
	DWORD flags = offset ? D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK : D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
	if (FAILED(vb->Lock(offset, bytes, &locked, flags)))
		return 0;
	return locked;
}

void dx8_vbuffer_t::unlock()
{
	vb->Unlock();
	locked = 0;
}

dx8_ibuffer_t::dx8_ibuffer_t(dx8_device_t *_owner, IDirect3DDevice8 *_d3d_device)
{
	d3d_device = _d3d_device;
	owner = _owner;
	d3d_device->CreateIndexBuffer(IBUFFER_SIZE, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib);
	size = IBUFFER_SIZE;
	pos = 0;
	locked = 0;
}

dx8_ibuffer_t::~dx8_ibuffer_t()
{
	ib->Release();
	ib = 0;
}

// The linker folded these with the functions of dx8_vbuffer_t.
void dx8_ibuffer_t::hook(void *data)
{
	dx8_range_t *range = (dx8_range_t *)data;
	range->buffer = this;
	range->pos = i.append(range);
}

void dx8_ibuffer_t::remove(void *data)
{
	dx8_range_t *range = (dx8_range_t *)data;
	i.remove_pos(range->pos);
	range->buffer = 0;
	range->pos = 0;
}

void dx8_ibuffer_t::reset()
{
	r_buffer_t::reset();
	pos = 0;
}

int dx8_ibuffer_t::get_free(unsigned int stride)
{
	return (int)(size - pos - stride + 1) / (int)stride;
}

void *dx8_ibuffer_t::lock(unsigned int stride, unsigned int count)
{
	doffset = (pos + stride - 1) / stride;
	unsigned int offset = doffset * stride;
	pos = offset + stride * count;
	DWORD flags = offset ? D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK : D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
	if (FAILED(ib->Lock(offset, stride * count, &locked, flags)))
		return 0;
	return locked;
}

void dx8_ibuffer_t::unlock()
{
	ib->Unlock();
	locked = 0;
}

void dx8_device_t::free_packet(rpacket_t *const packet)
{
	dx8_cache_t *cache = (dx8_cache_t *)packet->cache;
	if (cache) {
		if (cache->indices) {
			free_range(cache->indices);
			cache->indices = 0;
		}
		for (vptrlist_t::node_t *pos = cache->vertices.get_first(); pos; pos = cache->vertices.get_next(pos))
			free_range((dx8_range_t *)cache->vertices.get_ptr(pos));
		cache->vertices.remove_all();
		free_cache(cache);
		packet->cache = 0;
	}
}

void dx8_device_t::create_buffers()
{
	int k;
	svbuffer_list = new r_buffer_t *[8];
	svbuffer_count = 0;
	for (k = 0; k < 8; k++) {
		dx8_vbuffer_t *buffer = new dx8_vbuffer_t(this, d3d_device);
		svbuffer_list[svbuffer_count] = buffer;
		svbuffer_count++;
		buffer->set_device(this);
		buffer->i.init_mm(&rp_mm);
	}
	dvbuffer_list = new r_buffer_t *[8];
	dvbuffer_count = 0;
	for (k = 0; k < 8; k++) {
		dx8_vbuffer_t *buffer = new dx8_vbuffer_t(this, d3d_device);
		dvbuffer_list[dvbuffer_count] = buffer;
		dvbuffer_count++;
		buffer->set_device(this);
		buffer->i.init_mm(&rp_mm);
	}
	sibuffer_count = 0;
	sibuffer_list = new r_buffer_t *[4];
	for (k = 0; k < 4; k++) {
		dx8_ibuffer_t *buffer = new dx8_ibuffer_t(this, d3d_device);
		sibuffer_list[sibuffer_count] = buffer;
		sibuffer_count++;
		buffer->set_device(this);
		buffer->i.init_mm(&rp_mm);
	}
	dibuffer_count = 0;
	dibuffer_list = new r_buffer_t *[1];
	for (k = 0; k < 1; k++) {
		dx8_ibuffer_t *buffer = new dx8_ibuffer_t(this, d3d_device);
		dibuffer_list[dibuffer_count] = buffer;
		dibuffer_count++;
		buffer->set_device(this);
		buffer->i.init_mm(&rp_mm);
	}
}

void dx8_device_t::destroy_buffers()
{
	unsigned int k;
	for (k = 0; k < svbuffer_count; k++) {
		svbuffer_list[k]->reset();
		delete svbuffer_list[k];
	}
	svbuffer_count = 0;
	for (k = 0; k < dvbuffer_count; k++) {
		dvbuffer_list[k]->reset();
		delete dvbuffer_list[k];
	}
	dvbuffer_count = 0;
	for (k = 0; k < sibuffer_count; k++) {
		sibuffer_list[k]->reset();
		delete sibuffer_list[k];
	}
	sibuffer_count = 0;
	for (k = 0; k < dibuffer_count; k++) {
		dibuffer_list[k]->reset();
		delete dibuffer_list[k];
	}
	dibuffer_count = 0;
	delete svbuffer_list;
	delete dvbuffer_list;
	delete sibuffer_list;
	delete dibuffer_list;
	svbuffer_list = 0;
	dvbuffer_list = 0;
	sibuffer_list = 0;
	dibuffer_list = 0;
}

dx8_device_t::dx8_device_t()
{
	name = device_name;
	ref_name = device_ref_name;
	rgb_order = false;
	texel_offset = 0.5f;
	linear_dest = false;
	d3d = 0;
	cvar_register_variable(&dx8_fullscreen, 0);
	cvar_register_variable(&dx8_gamma, 0);
	cvar_register_variable(&dx8_wireframe, 0);
	cvar_register_variable(&dx8_tex_quality, 0);
	cvar_register_variable(&dx8_tex_detail, 0);
	cvar_register_variable(&dx8_tex_filter, 0);
	cvar_register_variable(&dx8_hw, 0);
	cvar_register_variable(&dx8_version, 0);
	cvar_register_variable(&dx8_pfog, 0);
	cvar_register_variable(&dx8_rfog, 0);
	cvar_register_variable(&dx8_tnl, 0);
	cvar_register_variable(&dx8_lod_bias, 0);
	cvar_register_variable(&dx8_tex_square, 0);
	cvar_register_variable(&dx8_displayrefresh, 0);
	cvar_register_variable(&dx8_acc_tmatrix, 0);
	vdatalist_t::init_mm_only(sizeof(dx8_decl_t), 512, &decl_mm);
	vdatalist_t::init_mm_only(sizeof(dx8_range_t), 512, &range_mm);
	vdatalist_t::init_mm_only(sizeof(dx8_cache_t), 512, &cache_mm);
	vptrlist_t::init_mm_only(2048, &rp_mm);
	vptrlist_t::init_mm_only(2048, &node_mm);
	decl_list.init_mm(&decl_mm);
	range_list.init_mm(&range_mm);
	unk_list.init_mm(&unk_mm);
	cache_list.init_mm(&cache_mm);
}

dx8_device_t::~dx8_device_t()
{
}

bool dx8_device_t::init()
{
	r_device_t::init();
	cvar_link(cvar_get("r_fullscreen"), &dx8_fullscreen);
	cvar_link(cvar_get("r_gamma"), &dx8_gamma);
	cvar_link(cvar_get("r_wireframe"), &dx8_wireframe);
	cvar_link(cvar_get("r_tex_quality"), &dx8_tex_quality);
	cvar_link(cvar_get("r_tex_detail"), &dx8_tex_detail);
	cvar_link(cvar_get("r_tex_filter"), &dx8_tex_filter);
	cvar_link(cvar_get("r_hw"), &dx8_hw);
	cvar_link(cvar_get("r_version"), &dx8_version);
	cvar_link(cvar_get("r_displayrefresh"), &dx8_displayrefresh);
	cvar_link(cvar_get("r_acc_tmatrix"), &dx8_acc_tmatrix);
	dx8_guard->lock();
	return true;
}

void dx8_device_t::shutdown()
{
	r_device_t::shutdown();
	dx8_guard->unlock();
}

void dx8_device_t::suspend()
{
	r_device_t::suspend();
}

void dx8_device_t::revive()
{
	r_device_t::revive();
}

r_renderer_t *dx8_device_t::renderer_alloc()
{
	dx8_renderer_t *renderer = new dx8_renderer_t;
	renderer->mode_table = 0;
	renderer->mode_count = 0;
	return renderer;
}

bool dx8_device_t::renderer_init()
{
	return r_device_t::renderer_init();
}

void dx8_device_t::renderer_shutdown()
{
	r_device_t::renderer_shutdown();
}

void dx8_device_t::mode_shutdown()
{
	if (state != HS_shutdown) {
		message("<dx8> mode_shutdown");
		release_mode();
		hw_context_t context = *hw_get_context();
		context.window = 0;
		state = HS_shutdown;
		hw_set_new_context(&context);
		int refs = d3d_device->Release();
		if (refs)
			error("<dx8> release refs (device)", refs);
		d3d_device = 0;
		refs = d3d->Release();
		if (refs)
			error("<dx8> release refs %d (d3d)", refs);
		d3d = 0;
	}
	r_device_t::mode_shutdown();
}

dx8_range_t *dx8_device_t::alloc_range()
{
	vdatalist_t::node_t *node = range_list.append();
	dx8_range_t *range = (dx8_range_t *)range_list.get_data(node);
	range->node = node;
	range->buffer = 0;
	range->pos = 0;
	return range;
}

void dx8_device_t::free_range(dx8_range_t *range)
{
	if (cur_vertices == range)
		cur_vertices = 0;
	if (cur_indices == range)
		cur_indices = 0;
	if (range->buffer)
		range->buffer->remove(range);
	range_list.remove_pos(range->node);
}

dx8_cache_t *dx8_device_t::alloc_cache()
{
	vdatalist_t::node_t *node = cache_list.append();
	dx8_cache_t *cache = (dx8_cache_t *)cache_list.get_data(node);
	new (cache) dx8_cache_t;
	cache->vertices.init_mm(&node_mm);
	cache->node = node;
	cache->indices = 0;
	return cache;
}

void dx8_device_t::free_cache(dx8_cache_t *cache)
{
	cache_list.remove_pos(cache->node);
}

void dx8_device_t::release_mode()
{
	device_valid = false;
	sync_surface->Release();
	sync_surface = 0;
	destroy_buffers();
	mm_hw_free_all(0);
	mm_hw_free_all(1);
}

void dx8_device_t::begin_frame()
{
	HRESULT hr = d3d_device->TestCooperativeLevel();
	if (FAILED(hr)) {
		if (hr == D3DERR_DEVICELOST) {
		} else if (hr == D3DERR_DEVICENOTRESET) {
			message("<dx8> trying to reset device");
			release_mode();
			D3DPRESENT_PARAMETERS params;
			memset(&params, 0, sizeof(params));
			params.Windowed = current_renderer->is_windowed;
			params.EnableAutoDepthStencil = TRUE;
			params.AutoDepthStencilFormat = D3DFMT_D16;
			if (current_renderer->is_windowed) {
				D3DDISPLAYMODE mode;
				d3d->GetAdapterDisplayMode(((dx8_renderer_t *)current_renderer)->adapter, &mode);
				params.BackBufferFormat = mode.Format;
				params.SwapEffect = D3DSWAPEFFECT_DISCARD;
			} else {
				r_mode_t *mode = current_renderer->current_mode;
				params.BackBufferWidth = mode->x_res;
				params.BackBufferHeight = mode->y_res;
				params.BackBufferFormat = (D3DFORMAT)(int)mode->user;
				params.SwapEffect = D3DSWAPEFFECT_FLIP;
				params.FullScreen_RefreshRateInHz = mode->refresh;
				params.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
				params.hDeviceWindow = hw_get_context()->window;
				params.MultiSampleType = D3DMULTISAMPLE_NONE;
			}
			if (SUCCEEDED(d3d_device->Reset(&params))) {
				message("<dx8> reset successful");
				start_mode();
			} else
				message("<dx8> reset failed!");
		}
	}
	do { } while (0);  // a compiled-out check of the original
	if (device_valid) {
		if (FAILED(d3d_device->BeginScene()))
			error("<dx8> beginscene");
	}
}

void dx8_device_t::end_frame()
{
	if (device_valid) {
		if (FAILED(d3d_device->EndScene()))
			error("<dx8> endscene");
	}
}

void dx8_device_t::swap_buffers()
{
	if (device_valid) {
		IDirect3DSurface8 *surface;
		RECT rect;
		rect.top = 0;
		rect.bottom = 1;
		rect.left = 0;
		rect.right = 1;
		d3d_device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &surface);
		d3d_device->CopyRects(surface, &rect, 1, sync_surface, 0);
		surface->Release();
		HRESULT hr;
		if (current_renderer->is_windowed)
			hr = d3d_device->Present(0, 0, 0, 0);
		else
			hr = d3d_device->Present(0, 0, 0, 0);
		if (FAILED(hr))
			warning("<dx8> present failed");
	}
	r_device_t::swap_buffers();
}

void dx8_device_t::clear(unsigned long mask, unsigned long color)
{
	DWORD flags = 0;
	if (mask & 2)
		flags |= D3DCLEAR_ZBUFFER;
	if (mask & 1)
		flags |= D3DCLEAR_TARGET;
	if (flags) {
		if (FAILED(d3d_device->Clear(0, 0, flags, 0, 1.0f, 0)))
			error("<dx8> failed to clear rendertarget");
	}
}

void dx8_device_t::line(unsigned long color, const vec3_t &a, const vec3_t &b)
{
	vec3_t points[2] = { a, b };
	line_strip(color, points, 2);
}

void dx8_device_t::line_strip(unsigned long color, const vec3_t *points, int count)
{
	r_state_t state;
	reset_state(&state);
	state.r_state.primary = color;
	state.r_state.depth.enabled = true;
	modelview_set(rend_get_matrix());
	update_state(&state, 0xf);
	dx8_vbuffer_t *buffer = (dx8_vbuffer_t *)bm_get_free_vb(16, count, true);
	char *data = (char *)buffer->lock(16, count);
	color = (color & 0xff00ff00) | ((color & 0xff) << 16) | ((color >> 16) & 0xff);
	v_mepcpy4_3(data, 16, points, count);
	v_mepfill4_1(data + 12, 16, &color, count);
	buffer->unlock();
	d3d_device->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE);
	d3d_device->SetStreamSource(0, buffer->vb, 16);
	HRESULT hr = d3d_device->DrawPrimitive(D3DPT_LINESTRIP, buffer->doffset, count - 1);
	if (FAILED(hr))
		error("line draw error 0x%x", hr);
	cur_decl = 0;
	cur_indices = 0;
	cur_vertices = 0;
}

void dx8_device_t::viewport(rect_t *rect)
{
	r_device_t::viewport(rect);
	D3DVIEWPORT8 vp;
	vp.X = (int)rect->l;
	vp.Y = (int)(current_renderer->current_mode->y_res - rect->t);
	vp.Width = (int)(rect->r - rect->l);
	vp.Height = (int)(rect->t - rect->b);
	vp.MinZ = 0.0f;
	vp.MaxZ = 1.0f;
	if (FAILED(d3d_device->SetViewport(&vp)))
		error("<dx8> setviewport failed");
}

void dx8_device_t::modelview_set(const matrix_t *matrix)
{
	d3d_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)matrix);
	d3d_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)rend_camera_matrix());
}

void dx8_device_t::modelview_get(matrix_t *matrix)
{
}

void dx8_device_t::modelview_identity()
{
	matrix_t matrix;
	matrix.unify();
	d3d_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&matrix);
	d3d_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&matrix);
}

void dx8_device_t::frustum(rect_t *rect, float near_plane, float far_plane, float fov)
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
	float scale = far_plane / (far_plane - near_plane);
	D3DMATRIX projection;
	memset(&projection, 0, sizeof(projection));
	projection._11 = 2.0f * near_plane / (x - x0);
	projection._22 = 2.0f * near_plane / (y - y0);
	projection._33 = scale;
	projection._34 = 1.0f;
	projection._43 = -(scale * near_plane);
	d3d_device->SetTransform(D3DTS_PROJECTION, &projection);
	matrix_t matrix;
	matrix.unify();
	d3d_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&matrix);
	d3d_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&matrix);
	projection_mode = PM_FRUSTUM;
}

void dx8_device_t::ortho(rect_t *rect, float near_plane, float far_plane, float fov)
{
	D3DMATRIX projection;
	memset(&projection, 0, sizeof(projection));
	projection._11 = 2.0f / (rect->r - rect->l);
	projection._22 = 2.0f / (rect->t - rect->b);
	projection._33 = 2.0f / (far_plane - near_plane);
	projection._34 = (near_plane + far_plane) / (far_plane - near_plane);
	projection._44 = 1.0f;
	d3d_device->SetTransform(D3DTS_PROJECTION, &projection);
	matrix_t matrix;
	matrix.unify();
	d3d_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&matrix);
	d3d_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&matrix);
	projection_mode = PM_ORTHO;
}

bool dx8_device_t::check_format(UINT adapter, D3DFORMAT adapter_format, D3DFORMAT format)
{
	return SUCCEEDED(d3d->CheckDeviceFormat(adapter, D3DDEVTYPE_HAL, adapter_format, 0, D3DRTYPE_TEXTURE, format));
}

void dx8_device_t::get_format_masks(D3DFORMAT format, unsigned int *r, unsigned int *g, unsigned int *b, unsigned int *a, int *bits)
{
	switch (format) {
	case D3DFMT_R5G6B5:
		*r = 0xf800;
		*g = 0x7e0;
		*b = 0x1f;
		*a = 0;
		*bits = 16;
		break;
	case D3DFMT_X1R5G5B5:
	case D3DFMT_A1R5G5B5:
		*r = 0x7c00;
		*g = 0x3e0;
		*b = 0x1f;
		*a = 0x8000;
		*bits = 16;
		break;
	case D3DFMT_R8G8B8:
		*r = 0xff0000;
		*g = 0xff00;
		*b = 0xff;
		*a = 0;
		*bits = 24;
		break;
	case D3DFMT_A4R4G4B4:
	case D3DFMT_X4R4G4B4:
		*r = 0xf00;
		*g = 0xf0;
		*b = 0xf;
		*a = 0xf000;
		*bits = 16;
		break;
	case D3DFMT_A8R8G8B8:
	case D3DFMT_X8R8G8B8:
		*r = 0xff0000;
		*g = 0xff00;
		*b = 0xff;
		*a = 0xff000000;
		*bits = 32;
		break;
	default:
		error("<dx8> couldn't select proper texture format!");
		break;
	}
}

void dx8_device_t::hw_free(c_item_t *item)
{
	IDirect3DBaseTexture8 *texture = (IDirect3DBaseTexture8 *)item->hw_data;
	for (int k = 0; k < 4; k++) {
		if (textures[k] == texture)
			textures[k] = 0;
	}
	texture->Release();
	ci_hwlru_remove(item);
	item->flags &= ~4;
	item->hw_data = 0;
	process_get("__rend_proc")->unlock();
}

void dx8_device_t::hw_shd_load(c_item_t *item)
{
	r_device_t::hw_shd_load(item);
}

void dx8_device_t::hw_shd_free(c_item_t *item)
{
	cshader_t *shader = (cshader_t *)item->hw_data;
	for (unsigned int k = 0; k < shader->pass_count; k++) {
		if (shader->pass[k].context) {
			free_decl((dx8_decl_t *)shader->pass[k].context);
			shader->pass[k].context = 0;
		}
	}
	r_device_t::hw_shd_free(item);
}

void dx8_device_t::set_mag_filter(int unit, p_st mode)
{
	r_state_t::t_state_s *t_state = &reg.current.t_state[unit];
	D3DTEXTUREFILTERTYPE filter;
	switch (mode) {
	case FLT_NEAREST:
		filter = D3DTEXF_POINT;
		break;
	case FLT_DEFAULT:
		mode = FLT_LINEAR;
	case FLT_LINEAR:
		filter = D3DTEXF_LINEAR;
		break;
	}
	if (t_state->obj.filter.mag != mode) {
		d3d_device->SetTextureStageState(unit, D3DTSS_MAGFILTER, filter);
		t_state->obj.filter.mag = mode;
	}
}

void dx8_device_t::recache_i()
{
	if (reg.ipacket) {
		dx8_cache_t *cache;
		if (reg.ipacket->cache)
			cache = (dx8_cache_t *)reg.ipacket->cache;
		else {
			reg.ipacket->cache = alloc_cache();
			cache = (dx8_cache_t *)reg.ipacket->cache;
		}
		unsigned int count = reg.ipacket->driver->i_count(reg.ipacket);
		dx8_range_t *range = cache->indices;
		if (!range || !range->buffer) {
			if (!range)
				range = alloc_range();
			r_buffer_t *buffer = bm_get_free_ib(2, count, false);
			void *data = buffer->lock(2, count);
			mm_memcpy(data, reg.ipacket->driver->i_stream(reg.ipacket, reg.proto), count * 2);
			buffer->unlock();
			buffer->hook(range);
			range->base = buffer->doffset;
			cache->indices = range;
		}
		range->buffer->fix(1);
		indices = range;
	} else
		indices = 0;
}

void dx8_device_t::hw_pass_context(unsigned int stream)
{
	dx8_range_t *index_range = indices;
	dx8_decl_t *decl = decls[stream];
	dx8_range_t *range = vertices[stream];
	if (index_range) {
		if (index_range != cur_indices || !cur_vertices || range->base != cur_vertices->base) {
			d3d_device->SetIndices(index_range->buffer->ib, range->base);
			cur_indices = indices;
		}
		index_range->buffer->unfix();
	}
	if (range != cur_vertices) {
		if (!cur_vertices || cur_vertices->buffer != range->buffer || cur_vertices->stride != range->stride)
			d3d_device->SetStreamSource(0, range->buffer->vb, range->stride);
		cur_vertices = range;
	}
	if (cur_decl != decl) {
		d3d_device->SetVertexShader(decl->handle);
		cur_decl = decl;
	}
	range->buffer->unfix();
}

void dx8_device_t::prune_v()
{
	for (unsigned int k = 0; k < 8; k++) {
		if (!vertices[k])
			break;
		if (vertices[k]->dynamic)
			free_range(vertices[k]);
		vertices[k] = 0;
	}
}

dx8_decl_t *dx8_device_t::alloc_decl(int key, const DWORD *declaration)
{
	vdatalist_t::node_t *node;
	dx8_decl_t *decl;
	for (node = decl_list.get_first(); node; node = decl_list.get_next(node)) {
		decl = (dx8_decl_t *)decl_list.get_data(node);
		if (decl->key == key) {
			decl->refs++;
			return decl;
		}
	}
	node = decl_list.append();
	decl = (dx8_decl_t *)decl_list.get_data(node);
	decl->refs = 1;
	decl->key = key;
	decl->node = node;
	if (FAILED(d3d_device->CreateVertexShader(declaration, 0, &decl->handle, 0)))
		error("<dx8> create VSD failed");
	return decl;
}

void dx8_device_t::free_decl(dx8_decl_t *decl)
{
	if (--decl->refs == 0) {
		d3d_device->DeleteVertexShader(decl->handle);
		decl_list.remove_pos(decl->node);
		if (decl == cur_decl)
			cur_decl = 0;
	}
}

void dx8_device_t::update_s_state(r_state_t *state)
{
	if (reg.current.s_state.diffuse_state != state->s_state.diffuse_state)
		reg.current.s_state.diffuse_state = state->s_state.diffuse_state;
}

void dx8_device_t::update_state(r_state_t *state, unsigned int mask)
{
	if (mask & 1)
		update_render_state(state);
	if (mask & 8)
		update_lights(state);
	if (mask & 2)
		update_s_state(state);
}
