// dx8.dll: Direct3D 8 renderer.
// Names of the virtual functions come from r_device_t and r_buffer_t (CodeView); private names and types are ours.
#include "plugins/basedefs.h"
#include "plugins/dx8_device.h"
#include "plugins/p3_inl.h"
#include <malloc.h>
#include "p3/p3_image.h"
#include "p3/if_core.h"
#include "p3/if_rend.h"
#include <d3dx8.h>
#include "plugins/cvar_def.h"

bool dx8_set_gamma(cvar_t *cvar, const char *value);
bool dx8_set_wireframe(cvar_t *cvar, const char *value);

static const char *device_name = "Direct3D8";
static const char *device_ref_name = "dx8";

static cvar_t dx8_fullscreen = { "dx8_fullscreen", "0", 0, 0, true };
static cvar_t dx8_gamma = { "dx8_gamma", "1.0", 1, dx8_set_gamma, true };
static cvar_t dx8_tex_quality = { "dx8_tex_quality", "0", 0, 0, true };
static cvar_t dx8_tex_detail = { "dx8_tex_detail", "0", 0, 0, true };
static cvar_t dx8_tex_filter = { "dx8_tex_filter", "4", 0, 0, true };
static cvar_t dx8_hw = { "dx8_hw", "<unknown>", 2, 0, false, true };
static cvar_t dx8_version = { "dx8_version", "<unknown>", 2, 0, false, true };
static cvar_t dx8_wireframe = { "dx8_wireframe", "0", 0, dx8_set_wireframe, false };
static cvar_t dx8_pfog = { "dx8_pfog", "1", 0, 0, true };
static cvar_t dx8_rfog = { "dx8_rfog", "1", 0, 0, true };
static cvar_t dx8_tnl = { "dx8_tnl", "1", 0, 0, true };
static cvar_t dx8_lod_bias = { "dx8_lod_bias", "1", 0, 0, true };
static cvar_t dx8_tex_square = { "dx8_tex_square", "0", 0, 0, true };
static cvar_t dx8_displayrefresh = { "dx8_displayrefresh", "0", 0, 0, true };
static cvar_t dx8_acc_tmatrix = { "dx8_acc_tmatrix", "1", 0, 0, true };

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

// Indexed by p_st from P_ALWAYS; the last four stand in another order than there, a slip of the original.
static int compare_funcs[] = {
	D3DCMP_ALWAYS, D3DCMP_LESS, D3DCMP_LESSEQUAL, D3DCMP_EQUAL,
	D3DCMP_NOTEQUAL, D3DCMP_GREATEREQUAL, D3DCMP_GREATER, D3DCMP_NEVER,
};

// Indexed by p_st from P_FRONT.
static int cull_modes[] = {
	D3DCULL_CW, D3DCULL_CCW,
};

// Indexed by p_st from P_POINT.
static int fill_modes[] = {
	D3DFILL_POINT, D3DFILL_WIREFRAME, D3DFILL_SOLID,
};

// Indexed by p_st from FG_LINEAR.
static int fog_modes[] = {
	D3DFOG_LINEAR, D3DFOG_EXP, D3DFOG_EXP2,
};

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

bool dx8_set_wireframe(cvar_t *cvar, const char *value)
{
	dx8_device_t *device = (dx8_device_t *)cvar->user;
	if (!device)
		return false;
	device->draw_wireframe = v_atoi(value) != 0;
	return true;
}



bool dx8_set_gamma(cvar_t *cvar, const char *value)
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

void fill_vd(DWORD *dst, unsigned int count, const ireg_t *reg)
{
	const DWORD *v = (const DWORD *)reg->v_stream->src;
	const DWORD *d = (const DWORD *)reg->d_stream->src;
	while (count--) {
		COPY_VEC3(v)
		COPY_COLOR(d)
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

// Texture stage states of the three coordinates of obj.addr.
static int address_states[] = {
	D3DTSS_ADDRESSU, D3DTSS_ADDRESSV, D3DTSS_ADDRESSW,
};

// Indexed by p_st from P_CLAMP.
static int address_modes[] = {
	D3DTADDRESS_CLAMP, D3DTADDRESS_WRAP,
};

typedef void (*fill_proc_t)(DWORD *dst, unsigned int count, const ireg_t *reg);

// Indexed by: has normals, has colors, number of texture coordinate sets.
static fill_proc_t fill_procs[2][2][3] = {
	fill_v, fill_vt, fill_vt2,
	fill_vd, fill_vdt, fill_vdt2,
	fill_vn, fill_vnt, fill_vnt2,
	fill_vnd, fill_vndt, fill_vndt2,
};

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

// Lists the adapters and their display modes.
bool dx8_device_t::detect()
{
	d3d = Direct3DCreate8(220);  // D3D_SDK_VERSION of DirectX 8.1; 120 is that of 8.0
	if (!d3d) {
		d3d = Direct3DCreate8(120);
		if (!d3d) {
			error("<dx8> failed to create dx8");
			return false;
		}
		warning("<dx8> fallbacking to DX8.0");
	}
	unsigned int adapter_count = d3d->GetAdapterCount();
	for (unsigned int k = 0; k < adapter_count; k++) {
		D3DCAPS8 caps;
		if (FAILED(d3d->GetDeviceCaps(k, D3DDEVTYPE_HAL, &caps)))
			continue;
		dx8_renderer_t *renderer = (dx8_renderer_t *)renderer_alloc();
		renderer_insert(renderer);
		D3DADAPTER_IDENTIFIER8 identifier;
		d3d->GetAdapterIdentifier(k, D3DENUM_NO_WHQL_LEVEL, &identifier);
		renderer->can_render_windowed = (caps.Caps2 & D3DCAPS2_CANRENDERWINDOWED) != 0;
		renderer->adapter = k;
		v_strncpy0(renderer->name, identifier.Description, sizeof(renderer->name));
		renderer->identifier = identifier.DeviceIdentifier;
		int mode_count = d3d->GetAdapterModeCount(k);
		for (int i = 0; i < mode_count; i++) {
			D3DDISPLAYMODE mode;
			d3d->EnumAdapterModes(k, i, &mode);
			if (mode.Height < 384 || mode.Width < 512)
				continue;
			switch (mode.Format) {
			case D3DFMT_X8R8G8B8:
				renderer->add_mode(mode.Width, mode.Height, 32, 0, 0, 0, mode.RefreshRate, (void *)mode.Format);
				message("<dx8> mode %dx%d / D3DFMT_X8R8G8B8 / %dHz", mode.Width, mode.Height, mode.RefreshRate);
				break;
			case D3DFMT_R8G8B8:
				renderer->add_mode(mode.Width, mode.Height, 32, 0, 0, 0, mode.RefreshRate, (void *)mode.Format);
				message("<dx8> mode %dx%d / D3DFMT_R8G8B8 / %dHz", mode.Width, mode.Height, mode.RefreshRate);
				break;
			case D3DFMT_X1R5G5B5:
				renderer->add_mode(mode.Width, mode.Height, 16, 0, 0, 0, mode.RefreshRate, (void *)mode.Format);
				message("<dx8> mode %dx%d / D3DFMT_X1R5G5B5 / %dHz", mode.Width, mode.Height, mode.RefreshRate);
				break;
			case D3DFMT_R5G6B5:
				renderer->add_mode(mode.Width, mode.Height, 16, 0, 0, 0, mode.RefreshRate, (void *)mode.Format);
				message("<dx8> mode %dx%d / D3DFMT_R5G6B5 / %dHz", mode.Width, mode.Height, mode.RefreshRate);
				break;
			}
		}
	}
	d3d->Release();
	d3d = 0;
	return true;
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

// Opens the display mode chosen by mode_set. `keep_window': the window of the last mode stays.
bool dx8_device_t::mode_init(bool windowed, bool keep_window)
{
	r_device_t::mode_init(windowed, keep_window);
	dx8_renderer_t *renderer = (dx8_renderer_t *)current_renderer;
	r_mode_t *mode = renderer->current_mode;
	HWND window = core_create_context_gwindow();
	current_renderer->is_windowed = windowed;
	message("<dx8> mode_init");
	if (!keep_window) {
		hw_context_t new_context = *hw_get_context();
		new_context.window = window;
		state = HS_stopped;
		hw_set_new_context(&new_context);
		state = HS_running;
	}
	d3d = Direct3DCreate8(220);
	if (!d3d) {
		d3d = Direct3DCreate8(120);
		if (!d3d) {
			error("<dx8> failed to create dx8");
			return false;
		}
		warning("<dx8> fallbacking to DX80");
	}
	D3DCAPS8 caps;
	d3d->GetDeviceCaps(renderer->adapter, D3DDEVTYPE_HAL, &caps);
	D3DPRESENT_PARAMETERS pp;
	memset(&pp, 0, sizeof(pp));
	pp.EnableAutoDepthStencil = TRUE;
	pp.Windowed = windowed;
	pp.AutoDepthStencilFormat = mode->depth_bits == 32 ? D3DFMT_D32 : D3DFMT_D16;
	if (windowed) {
		D3DDISPLAYMODE display;
		d3d->GetAdapterDisplayMode(renderer->adapter, &display);
		pp.BackBufferFormat = display.Format;
		pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	} else {
		int refresh = v_atoi(dx8_displayrefresh.get_value());
		if (refresh < 0)
			refresh = mode->refresh;
		pp.BackBufferWidth = mode->x_res;
		pp.BackBufferHeight = mode->y_res;
		pp.BackBufferFormat = (D3DFORMAT)(int)mode->user;
		pp.SwapEffect = D3DSWAPEFFECT_FLIP;
		pp.FullScreen_RefreshRateInHz = refresh;
		pp.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
		pp.hDeviceWindow = hw_get_context()->window;
		pp.MultiSampleType = D3DMULTISAMPLE_NONE;
	}
	current_renderer->is_windowed = windowed;
	if (!(caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)) {
		((char *)dx8_tnl.def_value)[0] = '0';
		dx8_tnl.read_only = true;
	}
	DWORD behavior = dx8_tnl.get_value()[0] == '0' ? D3DCREATE_SOFTWARE_VERTEXPROCESSING : D3DCREATE_MIXED_VERTEXPROCESSING;
	if (caps.RasterCaps & D3DPRASTERCAPS_MIPMAPLODBIAS) {
		message("<dx8> taking advantage of MIPMAPLODBIAS");
		dx8_lod_bias.read_only = false;
	} else {
		dx8_lod_bias.read_only = true;
		((char *)dx8_lod_bias.def_value)[0] = '0';
	}
	if (caps.RasterCaps & D3DPRASTERCAPS_FOGTABLE) {
		message("<dx8> taking advantage of FOGTABLE");
		dx8_pfog.read_only = false;
	} else {
		dx8_pfog.read_only = true;
		((char *)dx8_pfog.def_value)[0] = '0';
		if (caps.RasterCaps & D3DPRASTERCAPS_FOGRANGE) {
			message("<dx8> taking advantage of FOGRANGE");
			dx8_rfog.read_only = false;
		} else {
			dx8_rfog.read_only = true;
			((char *)dx8_rfog.def_value)[0] = '0';
		}
	}
	if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
		message("<dx8> enforcing square textures for this device");
		((char *)dx8_tex_square.def_value)[0] = '1';
		dx8_tex_square.read_only = true;
	} else
		dx8_tex_square.read_only = false;
	message("<rnd> dx8_max_streams: %d", caps.MaxStreams);
	HRESULT hr = d3d->CreateDevice(renderer->adapter, D3DDEVTYPE_HAL, hw_get_context()->window, behavior, &pp, &d3d_device);
	if (FAILED(hr)) {
		error("<dx8> failed to create dx8 device (hr=0x%x)", hr);
		return false;
	}
	rend_set_window_pos(0, 0, mode->x_res, mode->y_res);
	renderer->max_texture_size = v_min(caps.MaxTextureWidth, caps.MaxTextureHeight);
	message("<rnd> dx8_max_texture_size: %d", renderer->max_texture_size);
	tmu_count = caps.MaxSimultaneousTextures;
	message("<rnd> tmu_count: %d", tmu_count);
	if ((caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA) && !windowed)
		dx8_gamma.read_only = false;
	else
		dx8_gamma.read_only = true;
	dx8_gamma.user = d3d_device;
	dx8_wireframe.user = this;
	D3DADAPTER_IDENTIFIER8 identifier;
	d3d->GetAdapterIdentifier(renderer->adapter, D3DENUM_NO_WHQL_LEVEL, &identifier);
	v_strncpy0(dx8_hw.def_text, identifier.Description, sizeof(dx8_hw.def_text));
	v_snprintf0(dx8_version.def_text, sizeof(dx8_version.def_text), "%d.%d.%d.%d", HIWORD(identifier.DriverVersion.HighPart), LOWORD(identifier.DriverVersion.HighPart),
		HIWORD(identifier.DriverVersion.LowPart), LOWORD(identifier.DriverVersion.LowPart));
	dx8_version.read_only = true;
	dx8_hw.read_only = true;
	start_mode();
	swap_buffers();
	return true;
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

// Puts the new device in its first state.
void dx8_device_t::start_mode()
{
	device_valid = true;
	d3d_device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
	d3d_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
	d3d_device->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
	d3d_device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	d3d_device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	d3d_device->SetRenderState(D3DRS_LASTPIXEL, TRUE);
	d3d_device->SetRenderState(D3DRS_DITHERENABLE, TRUE);
	d3d_device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
	d3d_device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
	d3d_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
	d3d_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	d3d_device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS);
	d3d_device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	d3d_device->SetRenderState(D3DRS_FOGENABLE, FALSE);
	d3d_device->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
	d3d_device->SetRenderState(D3DRS_ZBIAS, 0);
	d3d_device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
	d3d_device->SetRenderState(D3DRS_TEXTUREFACTOR, 0xffffffff);
	d3d_device->SetRenderState(D3DRS_LIGHTING, FALSE);
	d3d_device->SetRenderState(D3DRS_AMBIENT, 0);
	d3d_device->SetRenderState(D3DRS_COLORVERTEX, TRUE);
	d3d_device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
	for (int k = 0; k < tmu_count; k++) {
		d3d_device->SetTexture(k, 0);
		d3d_device->SetTextureStageState(k, D3DTSS_COLOROP, D3DTOP_DISABLE);
		d3d_device->SetTextureStageState(k, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		d3d_device->SetTexture(k, 0);
		for (unsigned int i = 0; i < 3; i++)
			d3d_device->SetTextureStageState(k, (D3DTEXTURESTAGESTATETYPE)address_states[i], address_modes[P_REPEAT]);  // the original forgets the first index
		d3d_device->SetTextureStageState(k, D3DTSS_TEXCOORDINDEX, k);
		d3d_device->SetTextureStageState(k, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		d3d_device->SetTextureStageState(k, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
		d3d_device->SetTextureStageState(k, D3DTSS_MIPMAPLODBIAS, 0);
		d3d_device->SetTextureStageState(k, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		d3d_device->SetTextureStageState(k, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
	}
	memset(&reg.current, 0, sizeof(reg.current));
	reset_state(&reg.current);
	dx8_gamma.set(dx8_gamma.get_value());
	if (FAILED(d3d_device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0)))
		error("<dx8> failed to clear rendertarget");
	create_buffers();
	cur_decl = 0;
	cur_indices = 0;
	cur_vertices = 0;
	memset(vertices, 0, sizeof(vertices));
	IDirect3DSurface8 *back;
	D3DSURFACE_DESC desc;
	d3d_device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back);
	back->GetDesc(&desc);
	d3d_device->CreateImageSurface(1, 1, desc.Format, &sync_surface);
	back->Release();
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
	do { } while (0);  // Assumption: a disabled check like those proven in p3builder.exe. Here only the code order shows it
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

// Environment map: camera space normal to texture coordinate, x / 2 + 1 / 2. The name is ours.
static const float envmap_matrix_data[16] = {
	0.5f, 0.0f, 0.0f, 0.0f,
	0.0f, 0.5f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.5f, 0.5f, 0.0f, 1.0f,
};
#define envmap_matrix (*(const matrix_t *)&envmap_matrix_data)

// Sets one value of the texture environment if it differs from the current one. The macros are ours.
#define SET_STAGE(field, value, state, dx8_value) \
	if (current->texenv.field != value) { \
		d3d_device->SetTextureStageState(unit, state, dx8_value); \
		current->texenv.field = value; \
	}
#define SET_OP(op, dx8_op) \
	SET_STAGE(rgb_op, op, D3DTSS_COLOROP, dx8_op) \
	SET_STAGE(alpha_op, op, D3DTSS_ALPHAOP, dx8_op)
#define SET_ARG1(src, dx8_arg) \
	SET_STAGE(rgb_src[0], src, D3DTSS_COLORARG1, dx8_arg) \
	SET_STAGE(alpha_src[0], src, D3DTSS_ALPHAARG1, dx8_arg)
#define SET_ARG2(src, dx8_arg) \
	SET_STAGE(rgb_src[1], src, D3DTSS_COLORARG2, dx8_arg) \
	SET_STAGE(alpha_src[1], src, D3DTSS_ALPHAARG2, dx8_arg)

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

// Texture format for an image; what the card supports decides.
D3DFORMAT dx8_device_t::choose_format(const hbmp_t *bmp, p_st quality)
{
	dx8_renderer_t *renderer = (dx8_renderer_t *)current_renderer;
	D3DFORMAT adapter_format = (D3DFORMAT)(int)renderer->current_mode->user;
	hbmp_type type;
	if (bmp->flags & 1) {
		switch (bmp->type) {
		case RGBA:
			type = RGB;
			break;
		case BGRA:
			type = BGR;
			break;
		default:
			type = bmp->type;
			break;
		}
	} else
		type = bmp->type;
	int deep;	// a bool gives other bytes, although only truth values are stored
	switch (quality) {
	case P_AUTO:
		switch (dx8_tex_quality.get_value()[0]) {
		case '0':
			deep = renderer->current_mode->color_bits == 32 ? true : false;
			break;
		case '1':
			deep = false;
			break;
		case '3':
			deep = true;
			break;
		}
		break;
	case P_LOW:
		deep = false;
		break;
	case P_HIGH:
		deep = true;
		break;
	}
	D3DFORMAT format;
	switch (type) {
	case RGB:
	case BGR:
		if (deep) {
			format = D3DFMT_R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X8R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_R5G6B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
		} else {
			format = D3DFMT_R5G6B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X8R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
		}
		error("<dx8> no textureformat found");
		break;
	case RGBA:
	case BGRA:
		if (deep) {
			format = D3DFMT_A8R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
		} else {
			format = D3DFMT_A4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A8R8G8B8;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_X1R5G5B5;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
			format = D3DFMT_A4R4G4B4;
			if (check_format(renderer->adapter, adapter_format, format))
				goto done;
		}
		error("<dx8> no textureformat found");
		break;
	}
done:
	return format;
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

void dx8_device_t::hw_load(c_item_t *item)
{
	r_state_t::t_state_s *t = &reg.current.t_state[reg.current.s_state.unit];
	IDirect3DTexture8 *texture = (IDirect3DTexture8 *)item->hw_data;
	int bits;
	unsigned int r, g, b, a;
	void *surface;
	D3DLOCKED_RECT locked;
	D3DSURFACE_DESC desc;
	hbmp_t temp;
	RECT rect;
	if (texture) {
		// only the changed part is loaded again
		if (!item->im_data)
			ci_get_mem_nofail(item);
		hbmp_t *bmp = (hbmp_t *)(item->im_data ? item->im_data : ci_get_mem_nofail(item));
		texture->GetLevelDesc(0, &desc);
		int x_scale = desc.Width / bmp->x_size;
		int y_scale = desc.Height / bmp->y_size;
		int width, height;
		RECT *locked_part;
		int size = 0;
		if (bmp->change.r > bmp->change.l && bmp->change.b > bmp->change.t)
			size = (bmp->change.r - bmp->change.l) * (bmp->change.b - bmp->change.t) * 4;
		if (size) {
			width = (bmp->change.r - bmp->change.l) * x_scale;
			height = (bmp->change.b - bmp->change.t) * y_scale;
			surface = _alloca(width * height * 4);
			hbmp_build_change((unsigned char *)surface, bmp, x_scale, y_scale);
			locked_part = &rect;
			rect.left = bmp->change.l * x_scale;
			rect.right = bmp->change.r * x_scale;
			rect.top = bmp->change.t * y_scale;
			rect.bottom = bmp->change.b * y_scale;
		} else {
			locked_part = 0;
			if (x_scale == 1 && y_scale == 1) {
				width = bmp->x_size;
				height = bmp->y_size;
				surface = bmp->surface;
			} else {
				width = bmp->x_size * x_scale;
				height = bmp->y_size * y_scale;
				surface = _alloca(bmp->x_size * bmp->y_size * x_scale * y_scale * 4);
				bmp->change.l = bmp->change.t = 0;
				bmp->change.r = bmp->x_size;
				bmp->change.b = bmp->y_size;
				hbmp_build_change((unsigned char *)surface, bmp, x_scale, y_scale);
			}
		}
		get_format_masks(desc.Format, &r, &g, &b, &a, &bits);
		texture->LockRect(0, &locked, locked_part, D3DLOCK_NOSYSLOCK);
		hbmp_fill(locked.pBits, surface, bmp->type, width, height, locked.Pitch, r, g, b, a, bits);
		texture->UnlockRect(0);
		bmp->flags &= ~0x1000;
		item->flags |= CIF_HW_VALID;
	} else {
		void *temp_surface = 0;
		hbmp_t *bmp = (hbmp_t *)(item->im_data ? item->im_data : ci_get_mem_nofail(item));
		hbmp_t *image;
		if (hbmp_build_compatible(&temp, bmp, dx8_tex_square.get_value()[0] != '0')) {
			image = &temp;
			surface = mem_sys_alloc(hbmp_mem_size(temp.x_size, temp.y_size, temp.mip_count, temp.type));
			temp_surface = surface;
			build_surface(surface, &temp, bmp);
		} else {
			image = bmp;
			surface = bmp->surface;
		}
		int width = image->x_size;
		int height = image->y_size;
		int mip_count = image->mip_count;
		int detail = v_atoi(dx8_tex_detail.get_value());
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
		}
		D3DFORMAT format = choose_format(image, t->obj.quality);
		get_format_masks(format, &r, &g, &b, &a, &bits);
		UINT level_count = count <= 1;
		width >>= first;
		if (!width)
			width = 1;
		height >>= first;
		if (!height)
			height = 1;
		HRESULT hr = d3d_device->CreateTexture(width, height, level_count, 0, format, D3DPOOL_MANAGED, &texture);
		if (FAILED(hr)) {
			if (hr == D3DERR_OUTOFVIDEOMEMORY)
				error("<dx8> failed to create texture surface [out of video memory]");
			else if (hr == E_OUTOFMEMORY)
				error("<dx8> failed to create texture surface [out of system memory]");
			else
				error("<dx8> failed to create texture surface [invalid call]");
			error("<dx8> w: %d  h: %d  mips: %d  format: %d", width, height, count, format);
			goto done;
		}
		int made = texture->GetLevelCount();
		mip_set_ptr(image, surface);
		for (int k = -first; k < made; k++) {
			if (k >= 0) {
				if (FAILED(texture->LockRect(k, &locked, 0, D3DLOCK_NOSYSLOCK)))
					error("<dx8> tsurface lock failed");
				hbmp_fill(locked.pBits, mip_surface, image->type, mip_width, mip_height, locked.Pitch, r, g, b, a, bits);
				if (FAILED(texture->UnlockRect(k)))
					error("<dx8> tsurface unlock failed");
			}
			if (k + 1 < made) {
				if (mip_count == 1)
					mip_gen_next();
				else
					mip_skip_next();
			}
		}
		mip_destroy();
		if (temp_surface)
			mem_sys_free(temp_surface);
		item->hw_data = texture;
		item->flags |= CIF_HW_VALID;
		ci_hwlru_add(item);
		process_get("__rend_proc")->lock();
	}
done:
	if (item->im_data)
		item->im_data = 0;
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

void dx8_device_t::hw_flush()
{
	unsigned int v_count = reg.vpacket->driver->v_count(reg.vpacket);
	unsigned int i_count = reg.ipacket ? (reg.proto->count ? reg.proto->count : reg.ipacket->driver->i_count(reg.ipacket)) : 0;
	switch (reg.proto->type) {
	case G_TRIANGLE_FAN:
		if (i_count) {
			stats.tc += i_count - 1;
			if (FAILED(d3d_device->DrawIndexedPrimitive(D3DPT_TRIANGLEFAN, 0, v_count, cur_indices->base, i_count - 2)))
				error("<dx8> DrawIndexedPrimitive (fan) failed");
		} else {
			stats.tc += v_count - 1;
			if (FAILED(d3d_device->DrawPrimitive(D3DPT_TRIANGLEFAN, cur_vertices->base, v_count - 2)))
				error("<dx8> DrawPrimitive (fan) failed");
		}
		break;
	case G_TRIANGLE_STRIP:
		if (i_count) {
			stats.tc += i_count - 1;
			if (FAILED(d3d_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, v_count, cur_indices->base, i_count - 2)))
				error("<dx8> DrawIndexedPrimitive (strip) failed");
		} else {
			stats.tc += v_count - 1;
			if (FAILED(d3d_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, cur_vertices->base, v_count - 2)))
				error("<dx8> DrawPrimitive (strip) failed");
		}
		break;
	case G_TRIANGLE_LIST:
		if (i_count) {
			stats.tc += i_count / 3;
			if (FAILED(d3d_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, v_count, cur_indices->base, i_count / 3)))
				error("<dx8> DrawIndexedPrimitive (list) failed");
		} else {
			stats.tc += v_count / 3;
			if (FAILED(d3d_device->DrawPrimitive(D3DPT_TRIANGLELIST, cur_vertices->base, v_count / 3)))
				error("<dx8> DrawPrimitive (list) failed");
		}
		break;
	}
}

void dx8_device_t::set_min_filter(int unit, p_st mode)
{
	r_state_t::t_state_s *t = &reg.current.t_state[unit];
	D3DTEXTUREFILTERTYPE min, mip;
retry:
	switch (mode) {
	case FLT_DEFAULT:
		mode = (p_st)(v_atoi(dx8_tex_filter.get_value()) + FLT_NEAREST);
		if (mode < FLT_NEAREST || mode > FLT_LINEAR_MIPMAP_LINEAR)
			mode = FLT_LINEAR_MIPMAP_NEAREST;
		goto retry;
	case FLT_NEAREST:
		min = D3DTEXF_POINT;
		mip = D3DTEXF_NONE;
		break;
	case FLT_LINEAR:
		min = D3DTEXF_LINEAR;
		mip = D3DTEXF_NONE;
		break;
	case FLT_NEAREST_MIPMAP_NEAREST:
		mode = FLT_NEAREST;
		min = D3DTEXF_POINT;
		mip = D3DTEXF_POINT;
		break;
	case FLT_LINEAR_MIPMAP_NEAREST:
		mode = FLT_LINEAR;
		min = D3DTEXF_LINEAR;
		mip = D3DTEXF_POINT;
		break;
	case FLT_NEAREST_MIPMAP_LINEAR:
		mode = FLT_NEAREST;
		min = D3DTEXF_POINT;
		mip = D3DTEXF_LINEAR;
		break;
	case FLT_LINEAR_MIPMAP_LINEAR:
		mode = FLT_LINEAR;
		min = D3DTEXF_LINEAR;
		mip = D3DTEXF_LINEAR;
		break;
	}
	if (t->obj.filter.min != mode) {
		d3d_device->SetTextureStageState(unit, D3DTSS_MINFILTER, min);
		t->obj.filter.min = mode;
	}
	if (t->obj.filter.mip != mip) {
		d3d_device->SetTextureStageState(unit, D3DTSS_MIPFILTER, mip);
		t->obj.filter.mip = (p_st)mip;
	}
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

void dx8_device_t::get_image(void *image, rect_t *rect)
{
	IDirect3DSurface8 *back, *copy;
	D3DSURFACE_DESC desc;
	D3DLOCKED_RECT locked;
	unsigned int r, g, b, a;
	int bits;
	d3d_device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back);
	back->GetDesc(&desc);
	d3d_device->CreateImageSurface(desc.Width, desc.Height, desc.Format, &copy);
	d3d_device->CopyRects(back, 0, 0, copy, 0);
	back->Release();
	copy->LockRect(&locked, 0, D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK);
	get_format_masks(desc.Format, &r, &g, &b, &a, &bits);
	hbmp_copy(image, locked.pBits, desc.Width, desc.Height, desc.Width * 3, locked.Pitch, 0xff, 0xff00, 0xff0000, 0xff000000, r, g, b, a, 3, bits >> 3);
	copy->Release();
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

#define HW_STREAM(stream) ((stream) && (stream)->hw)

void dx8_device_t::recache_v(unsigned int pass)
{
	static int stream_order[5] = { 1, 2, 3, 4, 5 };
	static DWORD decl_types[5] = { 0, D3DVSDT_FLOAT1, D3DVSDT_FLOAT2, D3DVSDT_FLOAT3, D3DVSDT_FLOAT4 };  // for a stream element of n floats
	cspass_t *cpass = &reg.cshader->pass[pass];
	reg.d_stream = reg.v_stream = reg.n_stream = reg.c_stream[0] = reg.c_stream[1] = 0;
	bool dynamic = false;
	int key = 0;
	unsigned int k;
	for (k = 0; k < 5; k++) {
		int sid = stream_order[k];
		cspass_t::s_t *s = &cpass->s[sid];
		if (s->size) {
			if (sid >= 4 && sid <= 7)
				reg.layer = sid - 4;
			dynamic |= gprocess(s) | s->modify;
			key |= s->sid << (k * 4);
		}
	}
	if (dynamic)
		key = -1;
	dx8_cache_t *cache;
	if (reg.vpacket->cache)
		cache = (dx8_cache_t *)reg.vpacket->cache;
	else {
		reg.vpacket->cache = alloc_cache();
		cache = (dx8_cache_t *)reg.vpacket->cache;
	}
	dx8_range_t *range = 0;
	if (!dynamic) {
		for (vptrlist_t::node_t *node = cache->vertices.get_first(); node; node = cache->vertices.get_next(node)) {
			range = (dx8_range_t *)node->ptr;
			if (range->unk_10 == key)
				break;
			range = 0;
		}
	}
	if (range && range->buffer)
		stats.mcs++;
	else {
		int tc_count = 0;
		int has_color = 0;
		int has_normal = 0;
		if (range) {
			if (range->buffer)
				range->buffer->remove(range);
		} else {
			range = alloc_range();
			if (!dynamic)
				cache->vertices.append(range);
		}
		range->dynamic = dynamic;
		range->unk_10 = key;
		unsigned int stride = 0;
		stride += HW_STREAM(reg.v_stream) ? reg.v_stream->dsize : 0;
		stride += HW_STREAM(reg.n_stream) ? (has_normal = 1, reg.n_stream->dsize) : 0;
		stride += HW_STREAM(reg.d_stream) ? (has_color = 1, reg.d_stream->dsize) : 0;
		for (k = 0; k < cpass->layer_count; k++)
			stride += HW_STREAM(reg.c_stream[k]) && !reg.c_stream[k]->gen ? (tc_count++, reg.c_stream[k]->dsize) : 0;
		unsigned int count = reg.vpacket->driver->v_count(reg.vpacket);
		r_buffer_t *buffer = bm_get_free_vb(stride, count, dynamic);
		void *dst = buffer->lock(stride, count);
		buffer->hook(range);
		range->base = buffer->doffset;
		range->stride = stride;
		fill_procs[has_normal][has_color][tc_count]((DWORD *)dst, count, &reg);
		buffer->unlock();
	}
	vertices[pass] = range;
	range->buffer->fix(1);
	if (!reg.cshader->pass[pass].context) {
		DWORD decl[64];
		DWORD *d = decl;
		int decl_key = 0;
		*d++ = D3DVSD_STREAM(0);
		if (HW_STREAM(reg.v_stream)) {
			*d++ = D3DVSD_REG(D3DVSDE_POSITION, decl_types[reg.v_stream->dsize / 4]);
			decl_key |= 1;
		}
		if (HW_STREAM(reg.n_stream)) {
			*d++ = D3DVSD_REG(D3DVSDE_NORMAL, decl_types[reg.n_stream->dsize / 4]);
			decl_key |= 2;
		}
		if (HW_STREAM(reg.d_stream)) {
			*d++ = D3DVSD_REG(D3DVSDE_DIFFUSE, D3DVSDT_D3DCOLOR);
			decl_key |= 0x40;
		}
		for (k = 0; k < reg.cshader->pass[pass].layer_count; k++) {
			if (HW_STREAM(reg.c_stream[k])) {
				*d++ = D3DVSD_REG(D3DVSDE_TEXCOORD0 + k, decl_types[reg.c_stream[k]->dsize / 4]);
				decl_key |= (1 << k) << 2;
			}
		}
		*d = D3DVSD_END();
		reg.cshader->pass[pass].context = alloc_decl(decl_key, decl);
	}
	decls[pass] = (dx8_decl_t *)reg.cshader->pass[pass].context;
	r_state_t *state = &reg.state[pass];
	for (unsigned int layer = 0; layer < reg.layer_count; layer++) {
		r_stream_t *stream = reg.c_stream[layer];
		if (stream && !stream->matrix.identity) {
			state->t_state[layer].matrix.m = stream->matrix.m;
			state->t_state[layer].matrix.identity = false;
		}
	}
	if (reg.d_stream && !reg.d_stream->gen) {
		if (reg.d_stream->count == 1)
			state->r_state.primary = *(unsigned long *)reg.d_stream->src;
		else
			state->s_state.diffuse_state = true;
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

void dx8_device_t::update_render_state(r_state_t *state)
{
	for (unsigned int unit = 0; unit < 4; unit++) {
		r_state_t::t_state_s *current = &reg.current.t_state[unit];
		r_state_t::t_state_s *t = &state->t_state[unit];
		if (t->enabled != current->enabled) {
			if (!t->enabled) {
				d3d_device->SetTexture(unit, 0);
				d3d_device->SetTextureStageState(unit, D3DTSS_COLOROP, D3DTOP_DISABLE);
				d3d_device->SetTextureStageState(unit, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
				current->texenv.alpha_op = P_DEFAULT;
				current->texenv.rgb_op = P_DEFAULT;
				current->obj.handle = 0;
			}
			current->enabled = t->enabled;
		}
		if (t->enabled) {
			if (t->obj.handle != current->obj.handle || !t->obj.handle) {
				reg.current.s_state.unit = unit;
				current->obj.map[0] = t->obj.map[0];
				current->obj.quality = t->obj.quality;
				current->obj.flags = t->obj.flags;
				current->obj.handle = ci_get_hw(t->obj.map[0]);
				if (current->obj.handle)
					d3d_device->SetTexture(unit, (IDirect3DBaseTexture8 *)current->obj.handle);
			}

			set_min_filter(unit, t->obj.filter.min);
			set_mag_filter(unit, t->obj.filter.mag);
			for (unsigned int k = 0; k < 3; k++) {
				if (t->obj.addr[k] != current->obj.addr[k]) {
					d3d_device->SetTextureStageState(unit, (D3DTEXTURESTAGESTATETYPE)address_states[k], address_modes[t->obj.addr[k] - P_CLAMP]);
					current->obj.addr[k] = t->obj.addr[k];
				}
			}

			if (t->texgen[0].enabled != current->texgen[0].enabled) {
				if (t->texgen[0].enabled) {
					d3d_device->SetTextureStageState(unit, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACENORMAL | unit);
					if (t->matrix.identity) {
						t->matrix.m = envmap_matrix;
						t->matrix.identity = false;
					} else
						t->matrix.m.mult_left(envmap_matrix);
				} else
					d3d_device->SetTextureStageState(unit, D3DTSS_TEXCOORDINDEX, unit);
				current->texgen[0].enabled = t->texgen[0].enabled;
			}

			if (current->matrix.identity != t->matrix.identity) {
				if (t->matrix.identity)
					d3d_device->SetTextureStageState(unit, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
				else
					d3d_device->SetTextureStageState(unit, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
				current->matrix.identity = t->matrix.identity;
			}

			if (!t->matrix.identity) {
				// Direct3D takes the translation of 2D coordinates from the third row.
				t->matrix.m.data[8] = t->matrix.m.data[12];
				t->matrix.m.data[9] = t->matrix.m.data[13];
				t->matrix.m.data[12] = 0.0f;
				t->matrix.m.data[13] = 0.0f;
				d3d_device->SetTransform((D3DTRANSFORMSTATETYPE)(D3DTS_TEXTURE0 + unit), (const D3DMATRIX *)&t->matrix.m);
			}

			if (t->texenv.lod_bias != current->texenv.lod_bias) {
				if (dx8_lod_bias.get_value()[0] != '0')
					d3d_device->SetTextureStageState(unit, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&t->texenv.lod_bias);
				current->texenv.lod_bias = t->texenv.lod_bias;
			}

			switch (t->texenv.mode) {
			case EN_REPLACE:
				SET_OP(CO_REPLACE, D3DTOP_SELECTARG1)
				SET_ARG1(CA_TEXTURE, D3DTA_TEXTURE)
				current->texenv.mode = t->texenv.mode;
				break;
			case EN_MODULATE:
				SET_OP(CO_MODULATE, D3DTOP_MODULATE)
				SET_ARG1(CA_TEXTURE, D3DTA_TEXTURE)
				if (unit == 0 && !state->s_state.diffuse_state) {
					SET_ARG2(CA_PRIMARY, D3DTA_TFACTOR)
				} else {
					SET_ARG2(CA_PREVIOUS, D3DTA_CURRENT)
				}
				current->texenv.mode = t->texenv.mode;
				break;
			case EN_ADD:
				SET_OP(CO_ADD, D3DTOP_ADD)
				SET_ARG1(CA_TEXTURE, D3DTA_TEXTURE)
				if (unit == 0 && !state->s_state.diffuse_state) {
					SET_ARG2(CA_PRIMARY, D3DTA_TFACTOR)
				} else {
					SET_ARG2(CA_PREVIOUS, D3DTA_CURRENT)
				}
				current->texenv.mode = t->texenv.mode;
				break;
			default:
				error("unknown texenv mode");
				break;
			}
		}
	}
}

void dx8_device_t::modelview_get(matrix_t *matrix)
{
}

void dx8_device_t::update_s_state(r_state_t *state)
{
	if (reg.current.s_state.diffuse_state != state->s_state.diffuse_state)
		reg.current.s_state.diffuse_state = state->s_state.diffuse_state;
}

// Exchanges red and blue.
#define SWAP_COLOR(color) ((((color) >> 16) & 0xff) | (((color) & 0xff) << 16) | ((color) & 0xff00ff00))
#define SWAP_COLOR_RGB(color) ((((color) >> 16) & 0xff) | (((color) & 0xff) << 16) | ((color) & 0xff00))

void dx8_device_t::update_lights(r_state_t *state)
{
	if (reg.current.r_state.primary != state->r_state.primary) {
		d3d_device->SetRenderState(D3DRS_TEXTUREFACTOR, SWAP_COLOR(state->r_state.primary));
		reg.current.r_state.primary = state->r_state.primary;
	}
	if (state->r_state.depth.enabled != reg.current.r_state.depth.enabled) {
		if (state->r_state.depth.enabled)
			d3d_device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
		else
			d3d_device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		reg.current.r_state.depth.enabled = state->r_state.depth.enabled;
	}
	if (state->r_state.depth.func != reg.current.r_state.depth.func) {
		d3d_device->SetRenderState(D3DRS_ZFUNC, compare_funcs[state->r_state.depth.func - P_ALWAYS]);
		reg.current.r_state.depth.func = state->r_state.depth.func;
	}
	if (state->r_state.depth.offset.enabled != reg.current.r_state.depth.offset.enabled) {
		if (!state->r_state.depth.offset.enabled && reg.current.r_state.depth.offset.amount) {
			d3d_device->SetRenderState(D3DRS_ZBIAS, 0);
			reg.current.r_state.depth.offset.amount = 0;
		}
		reg.current.r_state.depth.offset.enabled = state->r_state.depth.offset.enabled;
	}
	if (state->r_state.depth.offset.enabled) {
		if (state->r_state.depth.offset.amount != reg.current.r_state.depth.offset.amount) {
			d3d_device->SetRenderState(D3DRS_ZBIAS, state->r_state.depth.offset.amount);
			reg.current.r_state.depth.offset.amount = state->r_state.depth.offset.amount;
		}
	}
	if (reg.current.r_state.alpha.enabled != state->r_state.alpha.enabled) {
		if (state->r_state.alpha.enabled)
			d3d_device->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
		else
			d3d_device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		reg.current.r_state.alpha.enabled = state->r_state.alpha.enabled;
	}
	if (state->r_state.alpha.enabled) {
		if (state->r_state.alpha.func != reg.current.r_state.alpha.func) {
			d3d_device->SetRenderState(D3DRS_ALPHAFUNC, compare_funcs[state->r_state.alpha.func - P_ALWAYS]);
			reg.current.r_state.alpha.func = state->r_state.alpha.func;
		}
		if (state->r_state.alpha.ref != reg.current.r_state.alpha.ref) {
			d3d_device->SetRenderState(D3DRS_ALPHAREF, (DWORD)(state->r_state.alpha.ref * 255.0f));
			reg.current.r_state.alpha.ref = state->r_state.alpha.ref;
		}
	}
	if (reg.current.r_state.blend.enabled != state->r_state.blend.enabled) {
		if (state->r_state.blend.enabled)
			d3d_device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		else
			d3d_device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		reg.current.r_state.blend.enabled = state->r_state.blend.enabled;
	}
	if (state->r_state.blend.enabled) {
		if (state->r_state.blend.src != reg.current.r_state.blend.src) {
			d3d_device->SetRenderState(D3DRS_SRCBLEND, blend_modes[state->r_state.blend.src - P_ZERO]);
			reg.current.r_state.blend.src = state->r_state.blend.src;
		}
		if (state->r_state.blend.dst != reg.current.r_state.blend.dst) {
			d3d_device->SetRenderState(D3DRS_DESTBLEND, blend_modes[state->r_state.blend.dst - P_ZERO]);
			reg.current.r_state.blend.dst = state->r_state.blend.dst;
		}
	}
	if (reg.current.r_state.cull.enabled != state->r_state.cull.enabled) {
		if (!state->r_state.cull.enabled && reg.current.r_state.cull.mode) {
			d3d_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
			reg.current.r_state.cull.mode = P_DEFAULT;
		}
		reg.current.r_state.cull.enabled = state->r_state.cull.enabled;
	}
	if (state->r_state.cull.enabled) {
		if (state->r_state.cull.mode != reg.current.r_state.cull.mode) {
			d3d_device->SetRenderState(D3DRS_CULLMODE, cull_modes[state->r_state.cull.mode - P_FRONT]);
			reg.current.r_state.cull.mode = state->r_state.cull.mode;
		}
	}
	if (state->r_state.polygon.mode != reg.current.r_state.polygon.mode) {
		d3d_device->SetRenderState(D3DRS_FILLMODE, fill_modes[state->r_state.polygon.mode - P_POINT]);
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
			d3d_device->SetRenderState(D3DRS_FOGENABLE, TRUE);
		if (state->r_state.fog.mode != reg.current.r_state.fog.mode) {
			if (dx8_pfog.get_value()[0] != '0')
				d3d_device->SetRenderState(D3DRS_FOGTABLEMODE, fog_modes[state->r_state.fog.mode - FG_LINEAR]);
			else
				d3d_device->SetRenderState(D3DRS_FOGVERTEXMODE, fog_modes[state->r_state.fog.mode - FG_LINEAR]);
			if (dx8_rfog.get_value()[0] != '0')
				d3d_device->SetRenderState(D3DRS_RANGEFOGENABLE, TRUE);
			reg.current.r_state.fog.mode = state->r_state.fog.mode;
		}
		if (state->r_state.fog.color != reg.current.r_state.fog.color) {
			d3d_device->SetRenderState(D3DRS_FOGCOLOR, SWAP_COLOR_RGB(state->r_state.fog.color));
			reg.current.r_state.fog.color = state->r_state.fog.color;
		}
		switch (state->r_state.fog.mode) {
		case FG_LINEAR:
			if (state->r_state.fog.start != reg.current.r_state.fog.start) {
				d3d_device->SetRenderState(D3DRS_FOGSTART, *(DWORD *)&state->r_state.fog.start);
				reg.current.r_state.fog.start = state->r_state.fog.start;
			}
			if (state->r_state.fog.end != reg.current.r_state.fog.end) {
				d3d_device->SetRenderState(D3DRS_FOGEND, *(DWORD *)&state->r_state.fog.end);
				reg.current.r_state.fog.end = state->r_state.fog.end;
			}
			break;
		case FG_EXP:
		case FG_EXP2:
			if (state->r_state.fog.density != reg.current.r_state.fog.density) {
				d3d_device->SetRenderState(D3DRS_FOGDENSITY, *(DWORD *)&state->r_state.fog.density);
				reg.current.r_state.fog.density = state->r_state.fog.density;
			}
			break;
		}
	} else
		d3d_device->SetRenderState(D3DRS_FOGENABLE, FALSE);
	reg.current.r_state.fog.enabled = state->r_state.fog.enabled;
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
