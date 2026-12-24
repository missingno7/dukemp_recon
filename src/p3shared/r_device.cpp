// Base of the renderer plug-ins: renderer, vertex buffer and device.
#define P3_API __declspec(dllexport)
#include <string.h>
#include <math.h>
#include "p3/p3_math.h"
#include "p3/p3_render.h"
#include "p3/p3_memory.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "p3/p3_process.h"
#include "p3/light_e.h"
#include "p3/if_ci.h"
#include "p3/if_cvar.h"
#include "p3/if_message.h"
#include "p3/p3_defs.h"
#include "p3/if_process.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include "p3/if_mm.h"
#include "heap.h"
#include "r_ops.h"
#include "citem.h"

static cvar_t *r_acc_envmap = 0;   // 0x8c188
static cvar_t *r_acc_tmatrix = 0;  // 0x8c18c
static struct {
	hbmp_t bitmap;
	unsigned char surface[0x40058];  // 256 x 256 x 4 and 88 bytes more: the block takes 0x40080 bytes up to the next variable
} light_map;  // 0x4c108

// Names of the inline functions are ours.
inline unsigned long pack_rgba(float r, float g, float b, float a)
{
	unsigned int i = round_int(a);
	unsigned int ia = __min(i, 255);
	unsigned int ir = round_int(r);
	unsigned int ig = round_int(g);
	unsigned int ib = round_int(b);
	ir = __min(ir, 255);
	ig = __min(ig, 255);
	ib = __min(ib, 255);
	return (((ia << 8 | ib) << 8 | ig) << 8) | ir;
}

char *r_renderer_t::get_name()
{
	return name;
}

// Keeps the table sorted by the number of pixels.
void r_renderer_t::add_mode(int x_res, int y_res, int color_bits, int depth_bits, int stencil_bits, int alpha_bits, int refresh, void *user)
{
	int i;
	for (i = 0; i < mode_count; i++) {
		r_mode_t *m = &mode_table[i];
		if (m->x_res == x_res && m->y_res == y_res && m->color_bits == color_bits && m->depth_bits == depth_bits &&
			m->stencil_bits == stencil_bits && m->alpha_bits == alpha_bits) {
			m->refresh = __max(m->refresh, refresh);
			return;
		}
	}
	mode_table = (r_mode_t *)mem_sys_realloc(mode_table, (mode_count + 1) * sizeof(r_mode_t));
	for (i = 0; i < mode_count; i++) {
		r_mode_t *m = &mode_table[i];
		if (m->x_res * m->y_res > x_res * y_res) {
			memmove(m + 1, m, (mode_count - i) * sizeof(r_mode_t));
			break;
		}
	}
	mode_count++;
	r_mode_t *m = &mode_table[i];
	memset(m, 0, sizeof(r_mode_t));
	m->x_res = x_res;
	m->y_res = y_res;
	m->color_bits = color_bits;
	m->depth_bits = depth_bits;
	m->refresh = refresh;
	m->stencil_bits = stencil_bits;
	m->user = user;
}

r_renderer_t::~r_renderer_t()
{
	if (mode_table)
		mem_sys_free(mode_table);
}

r_buffer_t::~r_buffer_t()
{
}

int r_buffer_t::get_free(unsigned int)
{
	return 0;
}

void r_buffer_t::reset()
{
	vptrlist_t::node_t *node = i.get_first();
	while (node) {
		vptrlist_t::node_t *next = i.get_next(node);
		remove(vptrlist_t::get_ptr(node));
		node = next;
	}
}

r_device_t::r_device_t()
{
	type = HT_video;
	tmu_count = 1;
	linear_dest = true;
	gfx_initialized = false;
	projection_changed = true;
	renderer_count = 0;
	renderer_table = NULL;
	current_renderer = NULL;
	name = NULL;
	ref_name = NULL;
	rgb_order = true;
	suspended = NULL;
	texel_offset = 0.0f;
	draw_wireframe = false;
	default_clear_color = 0;
	matrix_stamp = 0;
	projection_mode = PM_NONE;
	last_built = NULL;
	merge_size = 2000;
	reg.imm_ptr = (char *)mem_sys_alloc(256000);
	svbuffer_list = NULL;
	svbuffer_count = 0;
	dvbuffer_list = NULL;
	dvbuffer_count = 0;
	sibuffer_list = NULL;
	sibuffer_count = 0;
	dibuffer_list = NULL;
	dibuffer_count = 0;
	device_valid = false;
	memset(&stats, 0, sizeof(stats));
	memset(&old_stats, 0, sizeof(old_stats));
	wframe_item = NULL;
	reg.imm_used = 0;
	r_acc_tmatrix = cvar_get("r_acc_tmatrix");
	r_acc_envmap = cvar_get("r_acc_envmap");
}

r_device_t::~r_device_t()
{
	if (wframe_item) {
		ci_dec_refs(wframe_item);
		wframe_item = NULL;
	}
	mem_sys_free(reg.imm_ptr);
	if (renderer_table) {
		for (int i = 0; i < renderer_count; i++)
			delete renderer_table[i];
		mem_sys_free(renderer_table);
	}
	r_acc_tmatrix = NULL;
	r_acc_envmap = NULL;
}

void r_device_t::renderer_insert(r_renderer_t *renderer)
{
	renderer_count++;
	renderer_table = (r_renderer_t **)mem_sys_realloc(renderer_table, renderer_count * sizeof(r_renderer_t *));
	renderer_table[renderer_count - 1] = renderer;
}

const char *r_device_t::driver_name()
{
	return "n/a";
}

int r_device_t::renderer_get_count()
{
	return renderer_count;
}

r_renderer_t *r_device_t::renderer_get(int index)
{
	if (index < 0)
		return current_renderer;
	return renderer_table[index];
}

bool r_device_t::init()
{
	return true;
}

void r_device_t::shutdown()
{
	if (state == HS_shutdown)
		return;
	if (current_renderer) {
		if (current_renderer->current_mode)
			mode_shutdown();
		renderer_shutdown();
		current_renderer = NULL;
	}
	hw_device_t::shutdown();
}

void r_device_t::renderer_set(r_renderer_t *renderer)
{
	current_renderer = renderer;
}

void r_device_t::mode_set(r_mode_t *mode)
{
	current_renderer->current_mode = mode;
}

void r_device_t::suspend()
{
	hw_device_t::suspend();
	mode_shutdown();
}

void r_device_t::revive()
{
	if (mode_init(current_renderer->is_windowed, false))
		hw_device_t::revive();
}

bool r_device_t::renderer_init()
{
	return true;
}

r_renderer_t *r_device_t::renderer_alloc()
{
	return NULL;
}

void r_device_t::renderer_shutdown()
{
	current_renderer = NULL;
}

int r_device_t::mode_count(r_renderer_t *renderer)
{
	return renderer->mode_count;
}

void r_device_t::mode_query(r_renderer_t *renderer, int index, int *x_res, int *y_res, int *depth_bits, int *stencil_bits)
{
	r_mode_t *mode = &renderer->mode_table[index];
	*x_res = mode->x_res;
	*y_res = mode->y_res;
	*depth_bits = mode->depth_bits;
	*stencil_bits = mode->stencil_bits;
}

int r_device_t::mode_enum(r_renderer_t *, int, int, int, int, int)
{
	return -1;
}

bool r_device_t::mode_init(bool, bool)
{
	if (!wframe_item)
		wframe_item = mm_precache("shaders/helpers/wframe.shd");
	return true;
}

void r_device_t::mode_shutdown()
{
	if (wframe_item) {
		ci_dec_refs(wframe_item);
		wframe_item = NULL;
	}
	mm_hw_free_all(0);
	mm_hw_free_all(1);
}

void r_device_t::mode_suspend()
{
}

void r_device_t::mode_revive()
{
}

inline float tan_deg(float a)
{
	return (float)tan(DEG2RAD(a));
}

void r_device_t::projection_get(matrix_t *matrix)
{
	r_state_t *s = &reg.current;
	float w = s->p_state.rect.r - s->p_state.rect.l;
	float h = s->p_state.rect.t - s->p_state.rect.b;
	float left, right, top, bottom;
	if (w > h) {
		right = s->p_state.near_plane * tan_deg(s->p_state.fov * 0.5f);
		left = -right;
		top = h / w * right;
		bottom = -top;
	} else {
		top = s->p_state.near_plane * tan_deg(s->p_state.fov * 0.5f);
		bottom = -top;
		right = w / h * top;
		left = -right;
	}
	float *m = (float *)matrix;
	m[0] = s->p_state.near_plane * 2.0f / (right - left);
	m[1] = 0.0f;
	m[2] = 0.0f;
	m[3] = 0.0f;
	m[4] = 0.0f;
	m[5] = s->p_state.near_plane * 2.0f / (top - bottom);
	m[6] = 0.0f;
	m[7] = 0.0f;
	m[8] = (right + left) / (right - left);
	m[9] = (top + bottom) / (top - bottom);
	m[10] = (s->p_state.far_plane + s->p_state.near_plane) / (s->p_state.far_plane - s->p_state.near_plane);
	m[11] = 1.0f;
	m[12] = 0.0f;
	m[13] = 0.0f;
	m[14] = s->p_state.far_plane * s->p_state.near_plane * -2.0f / (s->p_state.far_plane - s->p_state.near_plane);
	m[15] = 0.0f;
}

void r_device_t::viewport(rect_t *)
{
}

void r_device_t::clear(unsigned long, unsigned long)
{
}

void r_device_t::swap_buffers()
{
	clear(swap_clear_mask, swap_clear_color);
	old_stats = stats;
	memset(&stats, 0, sizeof(stats));
}

void r_device_t::swap_clear(unsigned long mask, unsigned long color)
{
	swap_clear_mask = mask;
	swap_clear_color = color;
}

const char *r_device_t::renderer_name(r_renderer_t *renderer)
{
	return renderer->name;
}

const char *r_device_t::renderer_vendor(r_renderer_t *)
{
	return "n/a";
}

const char *r_device_t::renderer_version(r_renderer_t *)
{
	return "n/a";
}

void r_device_t::mode_params(int *x_res, int *y_res, int *flags)
{
	if (x_res)
		*x_res = current_renderer->current_mode->x_res;
	if (y_res)
		*y_res = current_renderer->current_mode->y_res;
	if (flags)
		*flags = 0;
}

int r_device_t::max_texture_size()
{
	if (current_renderer)
		return current_renderer->max_texture_size;
	return 256;
}

void r_device_t::set_projection(projection_mode_t mode)
{
	if (mode == projection_mode && !projection_changed)
		return;
	projection_mode = mode;
	switch (mode) {
	case PM_FRUSTUM: {
		rect_t rect;
		float near_plane, far_plane, fov;
		rend_projection_get(&near_plane, &far_plane, &fov);
		rend_get_workspace(&rect);
		frustum(&rect, near_plane, far_plane, fov);
		break;
	}
	case PM_ORTHO: {
		rect_t rect;
		rect.l = -1.0f;
		rect.r = 1.0f;
		rect.t = 1.0f;
		rect.b = -1.0f;
		ortho(&rect, -1.0f, 1.0f, 0.0f);
		break;
	}
	}
	projection_changed = false;
}

// Runs the compiled instructions of a stream; true: the data has changed.
bool r_device_t::gprocess(cspass_t::s_t *s)
{
	bool result = false;
	r_stream_t *stream;
	sinst_t *inst;
	unsigned int i;
	for (i = 0, reg.inst = inst = s->code; i < s->size; i++, reg.inst = ++inst) {
		r_op_t *op = (r_op_t *)inst->data;
		if (op) {
			switch (op->stream) {
			case OPS_DIFFUSE:
				if (op->generates) {
					stream = reg.d_stream;
					if (op->uniform && stream->count != stream->mcount) {
						if (!stream->dst)
							stream->dst = &stream->color;
					} else if (!stream->dst || stream->count != stream->mcount) {
						stream->dst = reg.imm_alloc(stream->mcount * stream->dsize);
						stream->count = stream->mcount;
					}
					if (op->function(&reg)) {
						if (!op->uniform) {
							stream->modified = true;
							result = true;
						}
						stream->src = stream->dst;
					}
				} else if (op->function(&reg))
					result = true;
				s->sid = (unsigned char)reg.d_stream->sid;
				break;
			case OPS_COORD:
				if (op->generates) {
					stream = reg.c_stream[reg.layer];
					result = true;
					if (!stream->dst) {
						stream->dst = reg.imm_alloc(stream->mcount * stream->dsize);
						stream->count = stream->mcount;
					}
					if (op->function(&reg)) {
						stream->modified = true;
						stream->src = stream->dst;
						result = true;
					}
				} else if (op->function(&reg))
					result = true;
				s->sid = (unsigned char)reg.c_stream[reg.layer]->sid;
				break;
			case OPS_NORMAL:
				if (op->generates) {
					stream = reg.n_stream;
					stream->modified = true;
					if (!stream->dst) {
						stream->dst = reg.imm_alloc(stream->mcount * stream->dsize);
						stream->count = stream->mcount;
					}
					op->function(&reg);
					stream->src = stream->dst;
				} else if (op->function(&reg))
					result = true;
				s->sid = (unsigned char)reg.n_stream->sid;
				break;
			case OPS_VERTEX:
				if (op->generates) {
					stream = reg.v_stream;
					stream->modified = true;
					if (!reg.v_stream->dst) {
						stream->dst = reg.imm_alloc(stream->mcount * stream->dsize);
						stream->count = stream->mcount;
					}
					op->function(&reg);
					stream->src = stream->dst;
				} else if (op->function(&reg))
					result = true;
				s->sid = (unsigned char)reg.v_stream->sid;
				break;
			}
		}
	}
	return result;
}

// Sets reg.state[pass] from the compiled pass of the shader.
void r_device_t::decode_state(unsigned int pass)
{
	r_state_t *s = &reg.state[pass];
	cshader_t *cshader = reg.cshader;
	reset_state(s);
	cspass_t *cspass = &cshader->pass[pass];
	reg.layer_count = cspass->layer_count;
	sinst_t *inst = cspass->s[0].code;
	unsigned int i, j;
	for (i = 0; i < cspass->s[0].size; i++, inst++) {
		switch (inst->opcode & 0xffff) {
		case OP_BLEND:
			s->r_state.blend.enabled = true;
			s->r_state.blend.src = (p_st)(inst->arg[0].i + P_ZERO);
			s->r_state.blend.dst = (p_st)(inst->arg[1].i + P_ZERO);
			break;
		case OP_DEPTH_OFFSET:
			s->r_state.depth.offset.amount = inst->arg[0].i;
			s->r_state.depth.offset.enabled = true;
			break;
		case OP_CULL:
			s->r_state.cull.mode = (p_st)inst->arg[0].i;
			s->r_state.cull.enabled = true;
			break;
		case OP_FOG:
			if (inst->arg[0].i == FOG_AREA) {
				fog_mode_t mode;
				float density;
				unsigned long color;
				rend_get_fog_area(&mode, &density, &color);
				s->r_state.fog.mode = (p_st)(mode + FG_LINEAR);
				s->r_state.fog.color = color;
				s->r_state.fog.density = density;
				s->r_state.fog.enabled = true;
			} else {
				s->r_state.fog.mode = (p_st)(inst->arg[0].i + FG_LINEAR);
				s->r_state.fog.enabled = true;
			}
			break;
		case OP_DEPTH_FUNC:
			s->r_state.depth.func = (p_st)(inst->arg[0].i + P_ALWAYS);
			break;
		case OP_ALPHA_FUNC:
			s->r_state.alpha.func = (p_st)(inst->arg[0].i + P_ALWAYS);
			s->r_state.alpha.ref = inst->arg[1].f;
			s->r_state.alpha.enabled = true;
			break;
		case OP_DEPTH_TEST:
			s->r_state.depth.enabled = true;
			break;
		}
	}
	for (i = 0; i < cspass->layer_count; i++) {
		r_state_t::t_state_s *t = &s->t_state[i];
		reg.layer = i;
		inst = cspass->s[8 + i].code;
		for (j = 0; j < cspass->s[8 + i].size; j++, inst++) {
			switch (inst->opcode & 0xffff) {
			case OP_TEXTURE: {
				layer_t *layer = &reg.shader->pass_table[inst->arg[0].i].layers[inst->arg[1].i];
				t->obj.filter.min = (p_st)(inst->arg[4].i + FLT_NEAREST);
				t->obj.filter.mag = (p_st)(inst->arg[5].i + FLT_NEAREST);
				t->obj.quality = (p_st)(inst->arg[2].i + P_AUTO);
				c_item_t *item = layer->get_resource(reg.proto->time);
				t->obj.map[0] = item;
				t->obj.cubemap = false;
				t->obj.flags = inst->arg[3].i;
				if (t->obj.flags & 0x100)
					t->obj.addr[0] = t->obj.addr[1] = t->obj.addr[2] = P_CLAMP;
				else
					t->obj.addr[0] = t->obj.addr[1] = t->obj.addr[2] = P_REPEAT;
				t->enabled = true;
				t->obj.handle = item->hw_data;
				break;
			}
			case OP_LIGHTMAP:
				t->obj.filter.min = (p_st)(inst->arg[4].i + FLT_NEAREST);
				t->obj.filter.mag = (p_st)(inst->arg[5].i + FLT_NEAREST);
				t->obj.quality = (p_st)(inst->arg[2].i + P_AUTO);
				t->obj.map[0] = reg.proto->lmap_item;
				t->obj.cubemap = false;
				t->obj.flags = inst->arg[3].i;
				t->obj.handle = t->obj.map[0]->hw_data;
				t->obj.addr[0] = t->obj.addr[1] = t->obj.addr[2] = P_CLAMP;
				t->enabled = true;
				break;
			case OP_TEXENV:
				t->texenv.mode = (p_st)(inst->arg[0].i + EN_REPLACE - 1);
				break;
			case OP_LOD_BIAS:
				t->texenv.lod_bias = inst->arg[0].f;
				break;
			}
		}
	}
}

void r_device_t::render_bucket(r_bucket_t *const bucket)
{
	r_state_t wire;
	unsigned int i;
	stats.bc++;
	reg.bucket = bucket;
	reg.modelview = &bucket->matrix;
	reg.i_modelview = &bucket->inverse;
	verify_transform();
	vptrlist_t *queue = &bucket->queue;
	reg.shader = (shader_t *)bucket->shader_item->get_mem_fix();
	cshader_t *cshader = (cshader_t *)bucket->shader_item->get_hw();
	reg.cshader = cshader;
	for (vptrlist_t::node_t *node = queue->get_first(); node; node = queue->get_next(node)) {
		r_proto_t *first = (r_proto_t *)vptrlist_t::get_ptr(node);
		reg.proto = first;
		for (i = 0; i < cshader->pass_count; i++)
			decode_state(i);
		r_proto_t *proto = first;
		rpacket_t *last_i = NULL;
		rpacket_t *last_v = NULL;
		while (proto && device_valid) {
			for (i = 0; i < proto->packet_count; i++) {
				c_item_t *item = proto->packet[i]->get_item();
				if (item)
					item->get_mem_fix();
			}
			if (proto->flags & 8) {
				for (i = 0; i < proto->packet_count; i++) {
					rpacket_t *packet = proto->packet[i];
					if (packet->flags & 2)
						packet->driver->fetch(packet, proto);
				}
			}
			reg.proto = proto;
			reg.vpacket = proto->packet[0];
			if (proto->packet[0]->desc->tbl[0].count)
				reg.ipacket = proto->packet[0];
			else if (proto->packet_count > 1)
				reg.ipacket = proto->packet[1];
			else
				reg.ipacket = NULL;
			reg.current.s_state.vertex_ptr = NULL;
			reg.current.s_state.diffuse_ptr = NULL;
			reg.current.s_state.normal_ptr = NULL;
			reg.current.s_state.index_ptr = NULL;
			reg.current.s_state.texcoord_ptr[0] = NULL;
			reg.current.s_state.texcoord_ptr[1] = NULL;
			if (reg.vpacket->driver->v_count(reg.vpacket) && cshader->pass_count) {
				stats.mc++;
				if (last_v != reg.vpacket) {
					update();
					prune_v();
					for (i = 0; i < cshader->pass_count; i++) {
						reg.wstate = &reg.state[i];
						recache_v(i);
					}
					last_v = reg.vpacket;
				}
				if (last_i != reg.ipacket || !last_i) {
					recache_i();
					last_i = reg.ipacket;
				}
				for (i = 0; i < cshader->pass_count; i++) {
					hw_pass_context(i);
					update_state(&reg.state[i], 11);
					hw_flush();
					r_stream_free_all();
				}
				reg.imm_free_all();
				if (draw_wireframe) {
					reset_state(&wire);
					cshader_t *saved = reg.cshader;
					cshader = (cshader_t *)wframe_item->get_hw();
					reg.cshader = cshader;
					if (cshader) {
						wire.t_state[0].texenv.mode = EN_REPLACE;
						wire.r_state.polygon.mode = P_LINE;
						wire.r_state.depth.range.min = 0.0f;
						wire.r_state.depth.range.max = 0.0f;
						wire.r_state.depth.enabled = true;
						wire.r_state.depth.func = P_ALWAYS;
						prune_v();
						recache_v(0);
						hw_pass_context(0);
						update_state(&wire, 9);
						hw_flush();
						r_stream_free_all();
						prune_v();
						last_v = NULL;
						reg.imm_free_all();
					}
					cshader = reg.cshader = saved;
				}
			}
			if (proto->flags & 0x10) {
				for (i = 0; i < proto->packet_count; i++) {
					rpacket_t *packet = proto->packet[i];
					if (packet->flags & 4)
						packet->driver->flush(packet, proto);
				}
			}
			for (i = 0; i < proto->packet_count; i++) {
				c_item_t *item = proto->packet[i]->get_item();
				if (item)
					item->unfix(1);
			}
			proto = proto->get_next();
		}
		prune_v();
		rend_free_proto(first);
	}
	bucket->queue.remove_all();
	bucket->shader_item->unfix(1);
}

// Adds the lights that reach the packet to its light map.
void r_device_t::update()
{
	if (!reg.shader->pass_count || !reg.proto->lmap_item || !(reg.vpacket->flags & 1))
		return;
	float radius;
	const vec3_t *center = reg.vpacket->driver->bound(reg.vpacket, reg.proto, &radius);
	vec3_t position;
	mult_point_matrixf(&position, center, reg.modelview, 1, sizeof(vec3_t), sizeof(vec3_t));
	light_e **lights;
	int count = rend_get_light_set(*center, radius, &lights, 4, true);
	hbmp_t *bitmap = (hbmp_t *)reg.proto->lmap_item->get_mem_fix();
	hbmp_t *patch;
	int i;
	if (count || (int)reg.proto->lmap_item->user_p > 1 || (bitmap->flags & 0x2000)) {
		bool lit = false;
		if (bitmap->flags & 0x2000) {
			lit = true;
			bitmap->flags &= ~0x2000;
		}
		if (!count) {
			for (patch = bitmap->next; patch; patch = patch->next) {
				if (patch->l.ctrl && patch->l.ctrl->change > patch->l.stamp)
					{
						lit = true;
						break;
					}
			}
		} else {
			lit = true;
			bitmap->flags |= 0x2000;
		}
		if (!lit)
			goto done;
		reg.proto->lmap_item->im_data = &light_map.bitmap;
		light_map.bitmap = *bitmap;
		light_map.bitmap.flags |= 0x1000;
		light_map.bitmap.next = NULL;
		light_map.bitmap.l.ctrl = NULL;
		light_map.bitmap.surface = light_map.surface;
		mm_memcpy(light_map.surface, bitmap->surface, bitmap->x_orig * bitmap->y_orig * 4);
		light_map.bitmap.reset_change();
		for (i = 0; i < count; i++)
			lights[i]->update(reg.proto, &light_map.bitmap, NULL, *reg.i_modelview);
		for (patch = bitmap->next; patch; patch = patch->next) {
			light_e *light = patch->l.ctrl;
			if (light) {
				light->update(reg.proto, &light_map.bitmap, patch, *reg.i_modelview);
				patch->l.stamp = light->change;
			} else
				map_add_patch((unsigned char *)light_map.bitmap.surface, (unsigned char *)patch->surface, light_map.bitmap.x_size, light_map.bitmap.y_size,
					patch->x_size, patch->y_size, patch->x_offset, patch->y_offset);
		}
		srect_t change = bitmap->change;
		bitmap->change = light_map.bitmap.change;
		light_map.bitmap.set_change(change.l, change.t, change.r, change.b);
		reg.proto->lmap_item->flags &= ~CIF_HW_VALID;
	}
done:
	reg.proto->lmap_item->unfix(1);
}

// Loads the projection and the matrix of the bucket; true: both were loaded already.
unsigned char r_device_t::verify_transform()
{
	bool same = true;
	if (projection_mode != reg.bucket->mode || projection_changed) {
		set_projection(reg.bucket->mode);
		same = false;
	}
	if (projection_mode == PM_FRUSTUM) {
		if (reg.bucket->pretransformed) {
			modelview_identity();
			matrix_stamp = reg.bucket->matrix_stamp;
			return false;
		}
		if (matrix_stamp != reg.bucket->matrix_stamp) {
			modelview_set(&reg.bucket->matrix);
			matrix_stamp = reg.bucket->matrix_stamp;
		}
		same = false;
	}
	return same;
}

void r_device_t::set_projection_changed()
{
	projection_changed = true;
}

// Repeats a small bitmap over the larger one.
void r_device_t::build_surface(void *dest, hbmp_t *to, hbmp_t *from)
{
	if (from->type == RGBA || from->type == BGRA) {
		memset(dest, 0, to->y_size * to->x_size * 4);
		map_mov_patch((unsigned char *)dest, (unsigned char *)from->surface, to->x_size, to->y_size, from->x_size, from->y_size,
			0, 0, 4, to->x_size / from->x_size, to->y_size / from->y_size);
	} else {
		memset(dest, 0, to->y_size * to->x_size * 3);
		map_mov_patch((unsigned char *)dest, (unsigned char *)from->surface, to->x_size, to->y_size, from->x_size, from->y_size,
			0, 0, 3, to->x_size / from->x_size, to->y_size / from->y_size);
	}
}

// The text of a colour has its components in arg[4] to arg[6].
void r_device_t::compile_gp(sinst_t *inst, int opcode, inst_t *src)
{
	inst->opcode = opcode;
	inst->data = NULL;
	switch (opcode) {
	case OP_VERTEX_ALLOC:
		inst->data = r_op_find("vertex", "alloc", 1);
		break;
	case OP_VERTEX_SELECT:
		inst->data = r_op_find("vertex", "select", 0);
		break;
	case OP_UVMOD_SCALE:
		inst->data = r_op_find("uvmod", "scale", 0);
		goto copy_uv;
	case OP_UVMOD_STRETCH:
		inst->data = r_op_find("uvmod", "stretch", 0);
		goto copy_uv;
	case OP_UVMOD_SCROLL:
		inst->data = r_op_find("uvmod", "scroll", 0);
		goto copy_uv;
	case OP_UVMOD_ROTATE:
		inst->data = r_op_find("uvmod", "rotate", 0);
		goto copy_uv;
	case OP_TEXCOORD:
		inst->arg[0].i = src->arg[0].i;
		inst->arg[1].i = src->arg[1].i;
		inst->arg[2].i = src->arg[2].i;
		break;
	case OP_UVGEN_ENVIRONMENT:
		inst->data = r_op_find("uvgen", "environment", 0);
		break;
	case OP_UVMOD_TURB:
		inst->data = r_op_find("uvmod", "turb", 0);
copy_uv:
		inst->arg[0].i = src->function;
		inst->arg[1].i = src->arg[0].i;
		inst->arg[2].i = src->arg[1].i;
		inst->arg[3].i = src->arg[2].i;
		inst->arg[4].i = src->arg[3].i;
		inst->arg[5].i = src->arg[4].i;
		inst->arg[6].i = src->arg[5].i;
		break;
	case OP_UVGEN_ALLOC:
		inst->data = r_op_find("uvgen", "alloc", 1);
		break;
	case OP_UVGEN_SELECT:
		inst->data = r_op_find("uvgen", "select", 0);
		break;
	case OP_UVMOD_MTXOP:
		inst->data = r_op_find("uvmod", "mtxop", 0);
		break;
	case OP_COLORGEN_WAVE:
		inst->data = r_op_find("colorgen", "wave", 0);
		goto copy_wave;
	case OP_COLORGEN_MCENTER:
		inst->data = r_op_find("colorgen", "mcenter", 0);
		goto copy_arg;
	case OP_COLORGEN_MCENTERI:
		inst->data = r_op_find("colorgen", "mcenteri", 0);
		goto copy_arg;
	case OP_COLORGEN_AVERTEX:
		inst->data = r_op_find("colorgen", "avertex", 0);
		goto copy_arg;
	case OP_COLORGEN_EVERTEX:
		inst->data = r_op_find("colorgen", "evertex", 0);
		goto copy_arg;
	case OP_COLORMOD_EVERTEX:
		inst->data = r_op_find("colormod", "evertex", 0);
		goto copy_arg;
	case OP_COLORMOD_AVERTEX:
		inst->data = r_op_find("colormod", "avertex", 0);
		goto copy_arg;
	case OP_COLORMOD_COLOR:
		inst->arg[0].i = pack_rgba(src->arg[4].f * 255.0f, src->arg[5].f * 255.0f, src->arg[6].f * 255.0f, 255.0f);
		inst->data = r_op_find("colormod", "direct", 0);
		break;
	case OP_COLORGEN_IDENTITY:
		inst->arg[0].i = 0xffffffff;
		inst->data = r_op_find("colorgen", "direct", 0);
		break;
	case OP_COLORGEN_SELECT:
		inst->data = r_op_find("colorgen", "select", 0);
		break;
	case OP_COLORMOD_WAVE:
		inst->data = r_op_find("colormod", "wave", 0);
		goto copy_wave;
	case OP_COLORADD_WAVE:
		inst->data = r_op_find("coloradd", "wave", 0);
		goto copy_wave;
	case OP_COLORMOD_MCENTER:
		inst->data = r_op_find("colormod", "mcenter", 0);
		goto copy_arg;
	case OP_COLORMOD_MCENTERI:
		inst->data = r_op_find("colormod", "mcenteri", 0);
		goto copy_arg;
	case OP_COLORADD_MCENTER:
		inst->data = r_op_find("coloradd", "mcenter", 0);
		goto copy_arg;
	case OP_COLORADD_MCENTERI:
		inst->data = r_op_find("coloradd", "mcenteri", 0);
		goto copy_arg;
	case OP_COLORADD_EVERTEX:
		inst->data = r_op_find("coloradd", "evertex", 0);
		goto copy_arg;
	case OP_COLORADD_AVERTEX:
		inst->data = r_op_find("coloradd", "avertex", 0);
copy_arg:
		inst->arg[0].i = src->arg[0].i;
		break;
	case OP_COLORADD_COLOR:
		inst->arg[0].i = pack_rgba(src->arg[4].f * 255.0f, src->arg[5].f * 255.0f, src->arg[6].f * 255.0f, 255.0f);
		inst->data = r_op_find("colormod", "direct", 0);
		break;
	case OP_COLORGEN_COLOR:
	case OP_COLORGEN_CONST:
	case OP_COLORGEN_PCONST:
		inst->arg[0].i = pack_rgba(src->arg[4].f * 255.0f, src->arg[5].f * 255.0f, src->arg[6].f * 255.0f, 255.0f);
		inst->data = r_op_find("colorgen", "direct", 0);
		break;
	case OP_COLORGEN_ALLOC:
		inst->data = r_op_find("colorgen", "alloc", 1);
		break;
	case OP_COLOR_EXPAND:
		inst->data = r_op_find("cexp", NULL, 0);
		break;
	case OP_ALPHAGEN_WAVE:
		inst->data = r_op_find("alphagen", "wave", 0);
		goto copy_wave;
	case OP_ALPHAMOD_WAVE:
		inst->data = r_op_find("alphamod", "wave", 0);
		goto copy_wave;
	case OP_ALPHAGEN_IWAVE:
		inst->data = r_op_find("alphagen", "iwave", 0);
copy_wave:
		inst->arg[0].i = src->function;
		inst->arg[1].i = src->arg[0].i;
		inst->arg[2].i = src->arg[1].i;
		inst->arg[3].i = src->arg[2].i;
		inst->arg[4].i = src->arg[3].i;
		inst->arg[5].i = src->arg[4].i;
		inst->arg[6].i = src->arg[5].i;
		inst->arg[7].i = src->arg[6].i;
		break;
	case OP_ALPHAGEN_DIRECT:
		inst->arg[0].i = (int)(src->arg[0].f * 255.0f);
		inst->data = r_op_find("alphagen", "direct", 0);
		break;
	case OP_ALPHAGEN_CONST:
		inst->arg[0].i = (int)(src->arg[0].f * 255.0f);
		inst->data = r_op_find("alphagen", "const", 0);
		break;
	case OP_ALPHAGEN_PCONST:
		inst->arg[0].i = (int)(src->arg[0].f * 255.0f);
		inst->data = r_op_find("alphagen", "pconst", 0);
		break;
	case OP_ALPHAGEN_ENVIRONMENT:
	case OP_ALPHAMOD_ENVIRONMENT:
		inst->arg[0].i = src->arg[4].i;
		inst->arg[1].i = src->arg[5].i;
		inst->arg[2].i = src->arg[6].i;
		break;
	case OP_NORMAL_SELECT:
		inst->data = r_op_find("normal", "select", 0);
		break;
	case OP_NORMAL_ALLOC:
		inst->data = r_op_find("normal", "alloc", 1);
		break;
	case OP_LAYER:
		inst->data = r_op_find("layer", NULL, 0);
		break;
	case OP_PASS:
		inst->data = r_op_find("pass", NULL, 0);
		break;
	}
}

void r_device_t::compile_rs(sinst_t *inst, int opcode, pass_t *pass, inst_t *src)
{
	inst->opcode = opcode;
	switch (opcode) {
	case OP_CULL:
		if (pass->flags & 4)
			inst->arg[0].i = P_FRONT;
		else if (pass->flags & 8)
			inst->arg[0].i = P_BACK;
		break;
	case OP_LOD_BIAS:
		inst->arg[0].i = src->arg[0].i;
		break;
	case OP_BLEND:
		inst->arg[0].i = pass->source;
		inst->arg[1].i = pass->dest;
		break;
	case OP_FOG:
		switch (src->command) {
		case 0x39:
			inst->opcode = OP_FOG;
			inst->arg[0].i = FOG_AREA;
			break;
		case 0x11:
			inst->arg[0].i = pass->fog_mode;
			inst->arg[1].f = pass->density;
			break;
		}
		break;
	case OP_DEPTH_FUNC:
		inst->arg[0].i = pass->depth;
		break;
	case OP_DEPTH_OFFSET:
		inst->arg[0].i = pass->depth_offset;
		break;
	case OP_DEPTH_TEST:
		inst->arg[0].i = true;
		break;
	case OP_ALPHA_FUNC:
		inst->arg[0].i = pass->alpha;
		inst->arg[1].f = pass->alpha_ref;
		break;
	}
}

unsigned int r_device_t::mip_set_ptr(hbmp_t *bitmap, void *surface)
{
	unsigned int count = hbmp_mip_count(bitmap->x_size, bitmap->y_size);
	mip_surface = surface;
	mip_temp = NULL;
	mip_width = bitmap->x_size;
	mip_height = bitmap->y_size;
	mip_pixel_size = hbmp_pixel_size(bitmap->type);
	mip_pitch = bitmap->x_size * mip_pixel_size;
	return count;
}

void r_device_t::mip_destroy()
{
	if (mip_temp)
		mm_free_mem(mip_temp);
}

// Halves the image; the result replaces the surface.
void r_device_t::mip_gen_next()
{
	unsigned int width = mip_width > 1 ? mip_width >> 1 : 1;
	unsigned int height = mip_height > 1 ? mip_height >> 1 : 1;
	unsigned int pitch = mip_pitch >> 1;
	unsigned char *a, *b, *d;
	unsigned int x, y;
	if (!mip_temp)
		mip_temp = mm_alloc_mem(width * height * mip_pixel_size);
	switch (mip_pixel_size) {
	case 4:
		if (mip_width > 1 && mip_height > 1) {
			a = (unsigned char *)mip_surface;
			b = a + mip_pitch;
			d = (unsigned char *)mip_temp;
			for (y = 0; y < height; y++) {
				for (x = 0; x < width; x++) {
					d[0] = (a[0] + a[4] + b[0] + b[4]) >> 2;
					d[1] = (a[1] + a[5] + b[1] + b[5]) >> 2;
					d[2] = (a[2] + a[6] + b[2] + b[6]) >> 2;
					d[3] = (a[3] + a[7] + b[3] + b[7]) >> 2;
					a += 8;
					b += 8;
					d += 4;
				}
				a += mip_pitch;
				b += mip_pitch;
			}
		} else {
			d = (unsigned char *)mip_temp;
			a = (unsigned char *)mip_surface;
			for (x = 0; x < width; x++) {
				d[0] = (a[0] + a[4]) >> 1;
				d[1] = (a[1] + a[5]) >> 1;
				d[2] = (a[2] + a[6]) >> 1;
				d[3] = (a[3] + a[7]) >> 1;
				a += 8;
				d += 4;
			}
		}
		break;
	case 3:
		if (mip_width > 1 && mip_height > 1) {
			a = (unsigned char *)mip_surface;
			b = a + mip_pitch;
			d = (unsigned char *)mip_temp;
			for (y = 0; y < height; y++) {
				for (x = 0; x < width; x++) {
					d[0] = (a[0] + a[3] + b[0] + b[3]) >> 2;
					d[1] = (a[1] + a[4] + b[1] + b[4]) >> 2;
					d[2] = (a[2] + a[5] + b[2] + b[5]) >> 2;
					a += 6;
					b += 6;
					d += 3;
				}
				a += mip_pitch;
				b += mip_pitch;
			}
		} else {
			d = (unsigned char *)mip_temp;
			a = (unsigned char *)mip_surface;
			for (x = 0; x < width; x++) {
				d[0] = (a[0] + a[3]) >> 1;
				d[1] = (a[1] + a[4]) >> 1;
				d[2] = (a[2] + a[5]) >> 1;
				a += 6;
				d += 3;
			}
		}
		break;
	}
	mip_surface = mip_temp;
	mip_width = width;
	mip_height = height;
	mip_pitch = pitch;
}

void r_device_t::mip_skip_next()
{
	mip_surface = (unsigned char *)mip_surface + mip_width * mip_pixel_size * mip_height;
	mip_width = mip_width > 1 ? mip_width >> 1 : 1;
	mip_height = mip_height > 1 ? mip_height >> 1 : 1;
	mip_pitch >>= 1;
}

// Returns a vertex buffer with room for the vertices; otherwise the oldest one that is not fixed, emptied.
r_buffer_t *r_device_t::bm_get_free_vb(unsigned int stride, unsigned int free, bool dynamic)
{
	r_buffer_t **list;
	unsigned int *count;
	if (dynamic) {
		list = dvbuffer_list;
		count = &dvbuffer_count;
	} else {
		list = svbuffer_list;
		count = &svbuffer_count;
	}
	unsigned int i;
	for (i = 0; i < *count; i++) {
		r_buffer_t *buffer = list[i];
		if (buffer->get_free(stride) >= (int)free)
			return buffer;
	}
	for (i = 0; i < *count; i++) {
		r_buffer_t *buffer = list[i];
		if (!buffer->is_fixed()) {
			buffer->reset();
			memmove(&list[i], &list[i + 1], (*count - (i + 1)) * sizeof(r_buffer_t *));
			list[*count - 1] = buffer;
			return buffer;
		}
	}
	return NULL;
}

r_buffer_t *r_device_t::bm_get_free_ib(unsigned int stride, unsigned int free, bool dynamic)
{
	unsigned int i;
	r_buffer_t *buffer;
	if (dynamic) {
		for (i = 0; i < dibuffer_count; i++) {
			buffer = dibuffer_list[i];
			if (buffer->get_free(stride) >= (int)free)
				return buffer;
		}
		buffer = dibuffer_list[0];
		buffer->reset();
		return buffer;
	}
	for (i = 0; i < sibuffer_count; i++) {
		buffer = sibuffer_list[i];
		if (buffer->get_free(stride) >= (int)free)
			return buffer;
	}
	buffer = sibuffer_list[0];
	buffer->reset();
	return buffer;
}

struct build_stream_t {
	unsigned int size;
	sinst_t code[16];
	bool modify;
};

struct build_pass_t {
	unsigned int layer_count;
	build_stream_t s[12];
};

// 0x206a0. The two sizes are members of a local object in the original (separate variables give other scratch registers); its names are ours.
// Compiles the passes of a shader. Layers beyond the texture units of the hardware get passes of their own.
void r_device_t::hw_shd_load(c_item_t *item)
{
	build_pass_t build[8];
	unsigned int n = 0;
	int i, j, k;
	unsigned int p, q;
	sinst_t *inst;
	inst_t *code;
	memset(build, 0, sizeof(build));
	shader_t *shader = (shader_t *)item->get_mem_fix();
	for (i = 0; i < shader->pass_count; i++) {
		pass_t *pass = &shader->pass_table[i];
		bool color_ready = false;
		bool uniform = true;
		build_pass_t *b = &build[n++];
		if (pass->flags & 1)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_TEST, pass, NULL);
		if (pass->depth != 2)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_FUNC, pass, NULL);
		if (pass->alpha)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_ALPHA_FUNC, pass, NULL);
		if (pass->depth_offset)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_OFFSET, pass, NULL);
		if (pass->flags & 0xc)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_CULL, pass, NULL);
		if (pass->source != 1 || pass->dest)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_BLEND, pass, NULL);
		compile_gp(&b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++], OP_VERTEX_ALLOC, NULL);
		inst = &b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++];
		compile_gp(inst, OP_VERTEX_SELECT, NULL);
		inst->buf.stream = 0;
		inst->buf.modify = false;
		compile_gp(&b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++], OP_NORMAL_ALLOC, NULL);
		inst = &b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++];
		compile_gp(inst, OP_NORMAL_SELECT, NULL);
		inst->buf.stream = 0;
		inst->buf.modify = false;
		for (k = 0, code = pass->code; k < pass->code_size; k++, code++) {
			switch (code->opcode) {
			case IC_FOG:
				compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_FOG, pass, code);
				break;
			case IC_RGBMOD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_WAVE:
					compile_gp(inst, OP_COLORMOD_WAVE, code);
					break;
				case IG_COLOR:
					compile_gp(inst, OP_COLORMOD_COLOR, code);
					break;
				case IG_AVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORMOD_AVERTEX, code);
					break;
				case IG_EVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORMOD_EVERTEX, code);
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORMOD_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORMOD_MCENTERI, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_RGBADD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_WAVE:
					compile_gp(inst, OP_COLORADD_WAVE, code);
					break;
				case IG_COLOR:
					compile_gp(inst, OP_COLORADD_COLOR, code);
					break;
				case IG_AVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORADD_AVERTEX, code);
					break;
				case IG_EVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORADD_EVERTEX, code);
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORADD_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORADD_MCENTERI, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_RGBGEN:
				if (!color_ready) {
					compile_gp(&b->s[SS_COLOR].code[b->s[SS_COLOR].size++], OP_COLORGEN_ALLOC, code);
					color_ready = true;
				}
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_COLOR:
					compile_gp(inst, OP_COLORGEN_COLOR, code);
					break;
				case IG_CONST:
					compile_gp(inst, OP_COLORGEN_CONST, code);
					inst->arg[0].i = code->arg[0].i;
					break;
				case IG_PCONST:
					compile_gp(inst, OP_COLORGEN_PCONST, code);
					inst->arg[0].i = code->arg[0].i;
					break;
				case IG_SELECT:
					compile_gp(inst, OP_COLORGEN_SELECT, code);
					inst->buf.stream = 0;
					uniform = false;
					break;
				case IG_AVERTEX:
					compile_gp(inst, OP_COLORGEN_AVERTEX, code);
					uniform = false;
					goto color_done;
				case IG_EVERTEX:
					compile_gp(inst, OP_COLORGEN_EVERTEX, code);
					uniform = false;
color_done:
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORGEN_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORGEN_MCENTERI, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_COLORGEN_WAVE, code);
					break;
				case IG_IDENTITY:
					compile_gp(inst, OP_COLORGEN_IDENTITY, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_ALPHAGEN:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_COLOR:
					compile_gp(inst, OP_ALPHAGEN_DIRECT, code);
					break;
				case IG_CONST:
					compile_gp(inst, OP_ALPHAGEN_CONST, code);
					break;
				case IG_PCONST:
					compile_gp(inst, OP_ALPHAGEN_PCONST, code);
					break;
				case IG_IWAVE:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAGEN_IWAVE, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_ALPHAGEN_WAVE, code);
					break;
				case IG_SELECT:
					warning("<rnd> alphagen select not supported, defaulting to stream 0");
					break;
				case IG_ENVIRONMENT:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAGEN_ENVIRONMENT, code);
					break;
				}
				break;
			case IC_ALPHAMOD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_ENVIRONMENT:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAMOD_ENVIRONMENT, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_ALPHAMOD_WAVE, code);
					break;
				}
				break;
			}
		}
		int first = 0;
		int unit;
		for (j = 0, unit = 0; j < pass->layer_count; j++, unit++) {
			layer_t *layer = &pass->layers[j];
			bool matrix = true;
			if (j - first + 1 > tmu_count) {
				first = j;
				b = &build[n++];
				b->layer_count = 1;
				unit = 0;
				build_stream_t *s = &b->s[SS_UV];
				compile_gp(&s->code[s->size++], OP_UVGEN_ALLOC, NULL);
				compile_gp(&b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++], OP_VERTEX_ALLOC, NULL);
				inst = &b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++];
				compile_gp(inst, OP_VERTEX_SELECT, NULL);
				inst->buf.stream = 0;
				inst->buf.modify = false;
				compile_gp(&b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++], OP_NORMAL_ALLOC, NULL);
				inst = &b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++];
				compile_gp(inst, OP_NORMAL_SELECT, NULL);
				inst->buf.stream = 0;
				inst->buf.modify = false;
				switch (layer->envmode) {
				case 2:
					inst = &b->s[SS_STATE].code[b->s[SS_STATE].size++];
					compile_rs(inst, OP_BLEND, pass, NULL);
					inst->arg[0].i = 3;
					inst->arg[1].i = 0;
					inst = &b->s[SS_STATE].code[b->s[SS_STATE].size++];
					compile_rs(inst, OP_DEPTH_FUNC, pass, NULL);
					inst->arg[0].i = 3;
					break;
				}
				if (!b->s[SS_COLOR].size) {
					inst = &b->s[SS_TEXTURE].code[b->s[SS_TEXTURE].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = 1;
				}
			} else {
				b->layer_count++;
				compile_gp(&b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++], OP_UVGEN_ALLOC, NULL);
				if (unit == 0 && !b->s[SS_COLOR].size) {
					inst = &b->s[SS_TEXTURE].code[b->s[SS_TEXTURE].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = 1;
				} else {
					inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = layer->envmode;
				}
			}
			if (layer->flags & 1) {
				inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
				compile_rs(inst, OP_LIGHTMAP, pass, NULL);
				inst->arg[0].i = i;
				inst->arg[1].i = unit;
				inst->arg[2].i = layer->texture_quality;
				inst->arg[3].i = 0x20;
				inst->arg[4].i = 1;
				inst->arg[5].i = 1;
			} else {
				inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
				compile_rs(inst, OP_TEXTURE, pass, NULL);
				inst->arg[0].i = i;
				inst->arg[1].i = unit;
				inst->arg[2].i = layer->texture_quality;
				inst->arg[3].i = layer->flags;
				inst->arg[4].i = layer->min_filter;
				inst->arg[5].i = layer->mag_filter;
			}
			for (k = 0, code = layer->code; k < layer->code_size; k++, code++) {
				switch (code->opcode) {
				case IC_LOD_BIAS:
					compile_rs(&b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++], OP_LOD_BIAS, pass, code);
					break;
				case IC_UVGEN:
					inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
					switch (code->command) {
					case IG_UV_SELECT:
						compile_gp(inst, OP_UVGEN_SELECT, code);
						inst->buf.stream = (unsigned char)code->arg[0].i;
						break;
					case IG_UV_TEXCOORD:
						compile_gp(inst, OP_TEXCOORD, code);
						break;
					case IG_UV_ENVIRONMENT:
						compile_gp(inst, OP_UVGEN_ENVIRONMENT, code);
						break;
					default:
						b->s[SS_UV + unit].size--;
						break;
					}
					break;
				case IC_UVMOD:
					inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
					switch (code->command) {
					case IG_UV_SCROLL:
						compile_gp(inst, OP_UVMOD_SCROLL, code);
						matrix = false;
						break;
					case IG_UV_SCALE:
						compile_gp(inst, OP_UVMOD_SCALE, code);
						matrix = false;
						break;
					case IG_UV_STRETCH:
						compile_gp(inst, OP_UVMOD_STRETCH, code);
						matrix = false;
						break;
					case IG_UV_ROTATE:
						compile_gp(inst, OP_UVMOD_ROTATE, code);
						matrix = false;
						break;
					case IG_UV_TURB:
						if (!matrix) {
							compile_gp(inst, OP_UVMOD_MTXOP, code);
							matrix = true;
							inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
						}
						compile_gp(inst, OP_UVMOD_TURB, code);
						break;
					default:
						b->s[SS_UV + unit].size--;
						break;
					}
					break;
				}
			}
			if (!matrix && r_acc_tmatrix->get_value()[0] == '0')
				compile_gp(&b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++], OP_UVMOD_MTXOP, code);
		}
	}
	struct {
		unsigned int code, pass;
	} bytes;
	bytes.code = 0;
	for (p = 0; p < n; p++)
		for (q = 0; q < 12; q++)
			bytes.code += build[p].s[q].size;
	bytes.code *= sizeof(sinst_t);
	bytes.pass = n * sizeof(cspass_t);
	unsigned int size = sizeof(cshader_t) + bytes.code + bytes.pass;
	cshader_t *cshader = (cshader_t *)mem_sys_alloc(size);
	memset(cshader, 0, size);
	cshader->pass_count = n;
	cshader->pass = (cspass_t *)((char *)(cshader + 1) + bytes.code);
	char *out = (char *)(cshader + 1);
	for (p = 0; p < n; p++) {
		cspass_t *cpass = &cshader->pass[p];
		build_pass_t *b = &build[p];
		cpass->layer_count = b->layer_count;
		if (r_acc_envmap->get_value()[0] != '0') {
			for (j = SS_UV; j < SS_UV + b->layer_count; j++) {
				if (b->s[j].code[0].opcode == OP_UVGEN_ENVIRONMENT) {
					for (k = b->s[j].size - 1; k > 0; k--) {
						if (b->s[j].code[0].opcode == OP_UVMOD_TURB)
							b->s[j].code[0].data = r_op_find("uvgen", "environment", 2);
					}
				}
			}
		}
		for (q = 0; q < 12; q++) {
			cpass->s[q].size = b->s[q].size;
			if (b->s[q].size) {
				cpass->s[q].modify = b->s[q].modify;
				int bytes = b->s[q].size * sizeof(sinst_t);
				cpass->s[q].code = (sinst_t *)out;
				memcpy(out, b->s[q].code, bytes);
				out += bytes;
			}
		}
	}
	item->flags |= CIF_HW_VALID;
	item->hw_data = cshader;
	ci_hwlru_add(item);
	process_get("__rend_proc")->lock();
	item->unfix(1);
}

void r_device_t::hw_shd_free(c_item_t *item)
{
	mem_sys_free(item->hw_data);
	ci_hwlru_remove(item);
	item->flags &= ~4;
	item->hw_data = NULL;
	process_get("__rend_proc")->unlock();
}

void r_device_t::reset_state(r_state_t *s)
{
	int i;
	for (i = 0; i < 4; i++) {
		r_state_t::t_state_s *t = &s->t_state[i];
		t->enabled = false;
		t->texgen[0].enabled = t->texgen[1].enabled = t->texgen[2].enabled = t->texgen[3].enabled = false;
		t->texenv.mode = P_DEFAULT;
		t->texenv.lod_bias = 1.0f;
		t->matrix.identity = true;
		t->obj.handle = NULL;
		t->obj.addr[0] = t->obj.addr[1] = t->obj.addr[2] = P_DEFAULT;
		t->obj.filter.min = t->obj.filter.mag = P_DEFAULT;
		t->obj.filter.mip = P_DEFAULT;
	}
	s->r_state.depth.enabled = false;
	s->r_state.depth.offset.enabled = false;
	s->r_state.depth.func = P_LEQUAL;
	s->r_state.depth.range.min = 0.0f;
	s->r_state.depth.range.max = 1.0f;
	s->r_state.alpha.enabled = false;
	s->r_state.fog.enabled = false;
	s->r_state.blend.enabled = false;
	s->r_state.polygon.mode = P_FILL;
	s->r_state.cull.enabled = false;
	s->r_state.cull.mode = P_DEFAULT;
	s->r_state.stencil.enabled = false;
	s->r_state.primary = 0xffffffff;
	for (i = 0; i < 8; i++)
		s->light[i].enabled = false;
	s->s_state.vertex_state = false;
	s->s_state.diffuse_state = false;
	s->s_state.normal_state = false;
	// Braces are missing in the original: the pointer behind the last one is cleared, that is r_state.depth.enabled.
	for (i = 0; i < 4; i++)
		s->s_state.texcoord_state[i] = false;
		s->s_state.texcoord_ptr[i] = NULL;
}

r_renderer_t *r_device_t::renderer_get_current()
{
	return current_renderer;
}
