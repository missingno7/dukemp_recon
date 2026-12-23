// Operations of a compiled shader that work on the vertex streams. File, function and constant names are ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <math.h>
#include "p3/p3_math.h"
#include "p3/p3_asm.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "p3/light_e.h"
#include "p3/if_cvar.h"
#include "p3/if_message.h"
#include "p3/if_rend.h"
#include "p3/if_mm.h"
#include "r_ops.h"

#define PI2 6.283185307f

static bool uvmod_matrix(ireg_t *);  // 0x22a70, below
static bool uv_environment(ireg_t *);  // 0x22ad0, below

static r_stream_t stream_list[32];
static r_op_t *op_list[128];
static unsigned int op_count = 0;
static unsigned int stream_count = 0;

inline unsigned int get_r(unsigned long c) { return c & 0xff; }
inline unsigned int get_g(unsigned long c) { return (c & 0xff00) >> 8; }
inline unsigned int get_b(unsigned long c) { return (c & 0xff0000) >> 16; }

inline unsigned long pack_color(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return (((0xffffff00 | ib) << 8 | ig) << 8) | ir;
}

inline unsigned long pack_rgb(unsigned int r, unsigned int g, unsigned int b)
{
	unsigned int ir = __min(r, 255);
	unsigned int ig = __min(g, 255);
	unsigned int ib = __min(b, 255);
	return (((0xffffff00 | ib) << 8 | ig) << 8) | ir;
}

static bool color_alloc(ireg_t *r)
{
	r_stream_t *s = r_stream_alloc();
	r->d_stream = s;
	s->mcount = r->vpacket->driver->v_count(r->vpacket);
	s->count = (unsigned int)-1;
	s->dsize = sizeof(unsigned long);
	return false;
}

static bool color_select(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	for (unsigned int i = 0; i < r->proto->packet_count; i++) {
		rpacket_t *p = r->proto->packet[i];
		s->sid = r->inst->buf.stream;
		if (s->sid < p->desc->tbl[3].count) {
			s->src = (void *)p->driver->d_stream(p, r->proto, s->sid);
			s->count = s->mcount;
			sdesc_t *d = p->desc->tbl[3].ptr[s->sid];
			s->dsize = d->size;
			s->hw = true;
			return (d->flags & 1) != 0;
		}
	}
	return false;
}

static bool color_direct(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	switch (r->inst->opcode & 0xffff) {
	default:
		s->color = r->inst->arg[0].i;
		break;
	case OP_COLORGEN_PCONST:
		s->color = r->vpacket->driver->const_field_u32(r->vpacket)[r->inst->arg[0].i];
		break;
	case OP_COLORGEN_CONST:
		s->color = r->proto->uconst[r->inst->arg[0].i];
		break;
	}
	s->src = &s->color;
	s->count = 1;
	return true;
}

static float wave(float time, int type, float base, float amplitude, float period, float phase, float offset);

static bool color_wave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	float v = wave(r->proto->time, r->inst->arg[0].i, r->inst->arg[1].f, r->inst->arg[2].f, r->inst->arg[3].f, r->inst->arg[4].f, 0.0f) * 255.0f;
	s->color = pack_color(v * r->inst->arg[5].f, v * r->inst->arg[6].f, v * r->inst->arg[7].f);
	s->src = &s->color;
	s->count = 1;
	return true;
}

static float wave(float time, int type, float base, float amplitude, float period, float phase, float offset)
{
	float t;
	switch (type) {
	case 1:
		return (float)sin((time * period + phase + offset) * PI2) * amplitude + base;
	case 2:
		if (fmod(time, period) < phase)
			return base + amplitude;
		return base;
	case 3:
		if ((t = (float)fmod(time, period)) < phase)
			return base + amplitude - (float)fabs((t / phase * 2.0f - 1.0f) * amplitude);
		return base;
	case 4:
		if ((t = (float)fmod(time, period)) < phase)
			return t / phase * amplitude + base;
		return base;
	case 7:
		if ((t = (float)fmod(time, period)) < phase)
			return (1.0f - t / phase) * amplitude + base;
		return base;
	case 5:
		return base;
	case 6:
		return time * base;
	}
	return 0.0f;
}

static bool coloradd_direct(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned long color = r->inst->arg[0].i;
	unsigned int count = s->count;
	unsigned long *src = (unsigned long *)s->src;
	unsigned long *dst = (unsigned long *)s->dst;
	while (count--)
		*dst++ = rgb_add(*src++, color);
	return true;
}

static bool colormod_direct(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	rgb_stream_scale_const((unsigned long *)s->dst, (unsigned long *)s->src, r->inst->arg[0].i, s->count);
	return true;
}

static bool alpha_direct(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned int count = s->count;
	unsigned long *dst = (unsigned long *)s->dst;
	unsigned long *src = (unsigned long *)s->src;
	unsigned char a;
	unsigned int i;
	switch (r->inst->opcode & 0xffff) {
	default:
		a = (unsigned char)r->inst->arg[0].i;
		break;
	case OP_ALPHAGEN_PCONST:
		a = (unsigned char)(r->vpacket->driver->const_field_u32(r->vpacket)[r->inst->arg[0].i] >> 24);
		break;
	case OP_ALPHAGEN_CONST:
		a = (unsigned char)(r->proto->uconst[r->inst->arg[0].i] >> 24);
		break;
	}
	if (src != dst) {
		unsigned long alpha = a << 24;
		for (i = count; i; i--)
			*dst++ = (*src++ & 0xffffff) | alpha;
	} else {
		unsigned char *d = (unsigned char *)dst + 3;
		for (i = count; i; i--, d += 4)
			*d = a;
	}
	return true;
}

static bool alpha_wave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned char a = (unsigned char)(wave(r->proto->time, r->inst->arg[0].i, r->inst->arg[1].f, r->inst->arg[2].f, r->inst->arg[3].f, r->inst->arg[4].f, 0.0f) * 255.0f);
	unsigned int count = s->count;
	unsigned long *src = (unsigned long *)s->src;
	unsigned long *dst = (unsigned long *)s->dst;
	if (src == dst) {
		unsigned char *d = (unsigned char *)dst + 3;
		for (; count; count--, d += 4)
			*d = a;
	} else {
		unsigned long alpha = a << 24;
		for (; count; count--)
			*dst++ = (*src++ & 0xffffff) | alpha;
	}
	return true;
}

static bool alphamod_wave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned int a = (int)(wave(r->proto->time, r->inst->arg[0].i, r->inst->arg[1].f, r->inst->arg[2].f, r->inst->arg[3].f, r->inst->arg[4].f, 0.0f) * 255.0f) << 8;
	unsigned long *src = (unsigned long *)s->src;
	unsigned long *dst = (unsigned long *)s->dst;
	unsigned int count = s->count;
	unsigned int i;
	if (src == dst) {
		unsigned char *d = (unsigned char *)dst + 3;
		for (i = count; i; i--, d += 4)
			*d = rgb_mul_table[*d | a];
	} else {
		for (i = count; i; i--) {
			unsigned long c = *src;
			*dst = (c & 0xffffff) | (rgb_mul_table[(c & 0xff) | a] << 24);
			dst++;
			src++;
		}
	}
	return true;
}

// The phase of the wave depends on the position of the vertex.
static bool alpha_iwave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned long *dst = (unsigned long *)s->dst;
	unsigned long *src = (unsigned long *)s->src;
	const vec3_t *v = (const vec3_t *)r->v_stream->src;
	for (unsigned int i = s->count; i; i--) {
		unsigned int a = (unsigned int)(wave(r->proto->time, r->inst->arg[0].i, r->inst->arg[1].f, r->inst->arg[2].f, r->inst->arg[3].f, r->inst->arg[4].f,
			(*v)[0] + (*v)[1] * 0.3f + (*v)[2] * 0.7f) * 255.0f);
		*dst++ = (*src++ & 0xffffff) | (a << 24);
		v++;
	}
	return true;
}

bool light_points(ireg_t *r, unsigned long *dst, const vec3_t *points, const vec3_t *normals, int count, light_qual_t quality);

static bool color_center(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	r->dyn_only = r->inst->arg[0].i != 0;
	int opcode = r->inst->opcode & 0xffff;
	float radius;
	const vec3_t *center;
	unsigned long *src, *dst;
	unsigned int count, i;
	switch (opcode) {
	case OP_COLORGEN_MCENTER:
		center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
		if (!light_points(r, &s->color, center, NULL, 1, LQ_MESH_CENTER))
			s->color = 0xff000000;
		s->src = &s->color;
		s->count = 1;
		return true;
	case OP_COLORGEN_MCENTERI:
		center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
		if (!light_points(r, &s->color, center, NULL, 1, LQ_MESH_CENTER))
			s->color = 0xff000000;
		else {
			i = get_r(s->color);
			i = __max(i, get_g(s->color));
			i = __max(i, get_b(s->color));
			s->color = pack_rgb(i, i, i);
		}
		s->src = &s->color;
		s->count = 1;
		return true;
	case OP_COLORMOD_MCENTER:
	case OP_COLORADD_MCENTER: {
		unsigned long color;
		center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
		if (!light_points(r, &color, center, NULL, 1, LQ_MESH_CENTER))
			color = 0xff000000;
		src = (unsigned long *)s->src;
		dst = (unsigned long *)s->dst;
		count = s->count;
		if (opcode == OP_COLORMOD_MCENTER)
			rgb_stream_scale_const(dst, src, color, count);
		else {
			color &= 0xffffff;
			while (count--)
				*dst++ = rgb_add(*src++, color);
		}
		return true;
	}
	case OP_COLORMOD_MCENTERI:
	case OP_COLORADD_MCENTERI: {
		unsigned long color;
		center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
		if (!light_points(r, &color, center, NULL, 1, LQ_MESH_CENTER))
			color = 0xff000000;
		else {
			i = get_r(color);
			unsigned int c = get_g(color);
			i = __max(i, c);
			c = get_b(color);
			i = __max(i, c);
			color = pack_rgb(i, i, i);
		}
		src = (unsigned long *)s->src;
		dst = (unsigned long *)s->dst;
		count = s->count;
		if (opcode == OP_COLORMOD_MCENTER)
			rgb_stream_scale_const(dst, src, color, count);
		else {
			color &= 0xffffff;
			while (count--)
				*dst++ = rgb_add(*src++, color);
		}
		return true;
	}
	}
	return true;
}

// Adds up the lights that reach the packet; false: there is none and the colours are not set.
bool light_points(ireg_t *r, unsigned long *dst, const vec3_t *points, const vec3_t *normals, int count, light_qual_t quality)
{
	int limit = r->proto->ls_limit;
	if (!limit)
		limit = 4;
	bool world = (r->proto->flags & 1) != 0;
	bool lit = false;
	float radius;
	const vec3_t *center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
	vec3_t position;
	const matrix_t *m;
	if (!world) {
		m = r->i_modelview;
		mult_point_matrixf(&position, center, r->modelview, 1, sizeof(vec3_t), sizeof(vec3_t));
	} else {
		position = *center;
		m = rend_camera_matrix();
	}
	light_e **lights;
	int n, i;
	if (r->proto->flags & 0x20) {
		const vptrlist_t *list = r->vpacket->driver->custom_lights(r->vpacket, r->proto);
		for (const vptrlist_t::node_t *node = list->get_first(); node; node = list->get_next(node)) {
			((light_e *)vptrlist_t::get_ptr(node))->luminate(dst, lit ? dst : NULL, points, normals, count, *m, *center, quality);
			lit = true;
		}
	} else if (!r->dyn_only) {
		n = rend_get_light_set(position, radius, &lights, limit, false);
		for (i = 0; (unsigned int)i < (unsigned int)n; i++) {
			lights[i]->luminate(dst, lit ? dst : NULL, points, normals, count, *m, *center, quality);
			lit = true;
		}
	}
	n = rend_get_light_set(position, radius, &lights, limit, true);
	for (i = 0; (unsigned int)i < (unsigned int)n; i++) {
		lights[i]->luminate(dst, lit ? dst : NULL, points, normals, count, *m, *center, quality);
		lit = true;
	}
	return lit;
}

static bool color_vertex(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	r_stream_t *n = r->n_stream;
	r_stream_t *v = r->v_stream;
	r->dyn_only = r->inst->arg[0].i != 0;
	s->hw = true;
	int opcode = r->inst->opcode & 0xffff;
	switch (opcode) {
	case OP_COLORGEN_AVERTEX:
	case OP_COLORGEN_EVERTEX:
		if (!light_points(r, (unsigned long *)s->dst, (vec3_t *)v->src, (vec3_t *)n->src, s->count, opcode == OP_COLORGEN_EVERTEX ? LQ_VERTEX_EXACT : LQ_VERTEX_APPROX))
			v_memset32(s->dst, 0xff000000, s->count);
		return true;
	case OP_COLORMOD_AVERTEX:
	case OP_COLORMOD_EVERTEX:
	case OP_COLORADD_AVERTEX:
	case OP_COLORADD_EVERTEX: {
		unsigned int count = s->mcount;
		unsigned long *light = (unsigned long *)_alloca(count * sizeof(unsigned long));
		unsigned long *src = (unsigned long *)s->src;
		unsigned long *dst = (unsigned long *)s->dst;
		bool lit = light_points(r, light, (vec3_t *)v->src, (vec3_t *)n->src, s->count, opcode == OP_COLORGEN_EVERTEX ? LQ_VERTEX_EXACT : LQ_VERTEX_APPROX);
		if (opcode != OP_COLORADD_EVERTEX && opcode != OP_COLORADD_AVERTEX) {
			if (lit)
				rgb_stream_scale(dst, src, light, count);
			else
				rgb_stream_scale_const(dst, src, 0xff000000, count);
		} else {
			if (lit)
				rgb_stream_add_noalpha(dst, src, light, count);
			else
				mm_memcpy(dst, src, count * sizeof(unsigned long));
		}
		return true;
	}
	}
	return true;
}

// Repeats the single colour for all vertices.
static bool color_expand(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	if (s) {
		v_memset32(s->dst, *(int *)s->src, s->mcount);
		s->count = s->mcount;
		s->hw = true;
		return true;
	}
	error("<error> NULL diffuse stream");
	return false;
}

static bool coloradd_wave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned int count = s->count;
	unsigned long *dst = (unsigned long *)s->dst;
	unsigned long *src = (unsigned long *)s->src;
	sinst_t *inst = r->inst;
	float v = wave(r->proto->time, inst->arg[0].i, inst->arg[1].f, inst->arg[2].f, inst->arg[3].f, inst->arg[4].f, 0.0f) * 255.0f;
	unsigned long color = pack_color(v * inst->arg[5].f, v * inst->arg[6].f, v * inst->arg[7].f);
	for (unsigned int i = count; i; i--)
		*dst++ = rgb_add(*src++, color);
	return true;
}

static bool colormod_wave(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	unsigned long *src = (unsigned long *)s->src;
	unsigned long *dst = (unsigned long *)s->dst;
	sinst_t *inst = r->inst;
	float v = wave(r->proto->time, inst->arg[0].i, inst->arg[1].f, inst->arg[2].f, inst->arg[3].f, inst->arg[4].f, 0.0f) * 255.0f;
	unsigned long color = pack_color(v * inst->arg[5].f, v * inst->arg[6].f, v * inst->arg[7].f);
	rgb_stream_scale_const(dst, src, color, s->count);
	return true;
}

static bool vertex_alloc(ireg_t *r)
{
	r_stream_t *s = r_stream_alloc();
	r->v_stream = s;
	s->count = s->mcount = r->vpacket->driver->v_count(r->vpacket);
	s->dsize = sizeof(vec3_t);
	return false;
}

static bool vertex_select(ireg_t *r)
{
	r_stream_t *s = r->v_stream;
	rpacket_t *p = r->vpacket;
	if (p) {
		s->sid = r->inst->buf.stream;
		if (s->sid < p->desc->tbl[1].count) {
			s->src = (void *)p->driver->v_stream(p, r->proto, s->sid);
			s->count = s->mcount;
			sdesc_t *d = p->desc->tbl[1].ptr[s->sid];
			s->dsize = d->size;
			s->hw = true;
			return (d->flags & 1) != 0;
		}
	}
	return false;
}

static bool normal_alloc(ireg_t *r)
{
	r_stream_t *s = r_stream_alloc();
	r->n_stream = s;
	s->count = s->mcount = r->vpacket->driver->v_count(r->vpacket);
	s->dsize = sizeof(vec3_t);
	return false;
}

static bool normal_select(ireg_t *r)
{
	r_stream_t *s = r->n_stream;
	rpacket_t *p = r->vpacket;
	if (p) {
		s->sid = r->inst->buf.stream;
		if (s->sid < p->desc->tbl[2].count) {
			s->src = (void *)p->driver->n_stream(p, r->proto, s->sid);
			s->count = s->mcount;
			sdesc_t *d = p->desc->tbl[2].ptr[s->sid];
			s->dsize = d->size;
			return (d->flags & 1) != 0;
		}
	}
	return false;
}

static bool uv_alloc(ireg_t *r)
{
	unsigned int layer = r->layer;
	r_stream_t *s = r_stream_alloc();
	r->c_stream[layer] = s;
	s->count = s->mcount = r->vpacket->driver->v_count(r->vpacket);
	s->matrix.identity = true;
	s->dsize = sizeof(vec2_t);
	return false;
}

static bool uv_select(ireg_t *r)
{
	r_stream_t *s = r->c_stream[r->layer];
	rpacket_t *p = r->vpacket;
	if (p) {
		s->sid = r->inst->buf.stream;
		if (s->sid < p->desc->tbl[4].count) {
			s->src = (void *)p->driver->tc_stream(p, r->proto, s->sid);
			s->count = s->mcount;
			sdesc_t *d = p->desc->tbl[4].ptr[s->sid];
			s->dsize = d->size;
			s->hw = true;
			return (d->flags & 1) != 0;
		}
	}
	return false;
}

static bool uvmod_turb(ireg_t *r)
{
	unsigned int layer = r->layer;
	unsigned int count = r->vpacket->driver->v_count(r->vpacket);
	r_stream_t *s = r->c_stream[layer];
	float *src = (float *)s->src;
	float *dst = (float *)s->dst;
	float time = r->proto->time;
	float u_amplitude = r->inst->arg[0].f;
	float v_amplitude = r->inst->arg[1].f;
	float u_frequency = r->inst->arg[2].f;
	float v_frequency = r->inst->arg[3].f;
	for (unsigned int i = count; i; i--) {
		float u = (float)sin(src[0] * 0.5f + u_frequency * time * PI2) * u_amplitude + src[0];
		float v = (float)cos(src[1] * 0.5f + v_frequency * time * PI2) * v_amplitude + src[1];
		dst[0] = u;
		dst[1] = v;
		src += 2;
		dst += 2;
	}
	return true;
}

static bool uvmod_matrix(ireg_t *r)
{
	r_stream_t *s = r->c_stream[r->layer];
	float *src, *dst;
	unsigned int i;
	dst = (float *)s->dst;
	src = (float *)s->src;
	i = s->count;
	matrix_t &m = s->matrix.m;
	while (i--) {
		dst[0] = src[0] * m(0, 0) + src[1] * m(1, 0) + m(3, 0);
		dst[1] = src[0] * m(0, 1) + src[1] * m(1, 1) + m(3, 1);
		dst += 2;
		src += 2;
	}
	s->matrix.identity = true;
	return true;
}

static const matrix_t flip_z = {
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, -1, 0,
	0, 0, 0, 1
};

// Sphere map computed here: the mirrored view vector of every point, in the space of the camera.
static bool uv_environment(ireg_t *r)
{
	r->c_stream[r->layer]->hw = true;
	float *dst = (float *)r->c_stream[r->layer]->dst;
	const vec3_t *points = (const vec3_t *)r->v_stream->src;
	r_stream_t *ns = r->n_stream;
	const vec3_t *normals = (const vec3_t *)ns->src;
	unsigned int count = r->vpacket->driver->v_count(r->vpacket);
	matrix_t m;
	mult_matrix_matrix_no(&m, *r->modelview, *rend_camera_matrix());
	mult_matrix_matrix_lo(&m, m, flip_z);
	vec3_t *v = (vec3_t *)_alloca(count * sizeof(vec3_t));
	vec3_t *n = (vec3_t *)_alloca(count * sizeof(vec3_t));
	mult_point_matrixf(v, points, &m, count, sizeof(vec3_t), sizeof(vec3_t));
	mult_vector_matrixf(n, normals, &m, count, sizeof(vec3_t), sizeof(vec3_t));
	for (unsigned int i = count; i; i--) {
		vec3_normalize_fast(v, *v);
		float d = (*v ^ *n) * 2.0f;
		const vec3_t &b = *n;
		const vec3_t &a = *v++;
		n++;
		vec3_t t;
		t[0] = a[0] - b[0] * d;
		t[1] = a[1] - b[1] * d;
		t[2] = a[2] - b[2] * d + 1.0f;
		float length = sqrt_rgh(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]) * 2.0f;
		if (length == 0.0f) {
			dst[0] = 0.5f;
			dst[1] = 0.5f;
		} else {
			length = 1.0f / length;
			dst[0] = t[0] * length + 0.5f;
			dst[1] = t[1] * length + 0.5f;
		}
		dst += 2;
	}
	return true;
}

// Sphere map computed by the renderer.
static bool uv_environment_hw(ireg_t *r)
{
	r_stream_t *s = r->c_stream[r->layer];
	r_stream_t *n = r->n_stream;
	r_state_t::t_state_s *t = &r->wstate->t_state[r->layer];
	s->gen = true;
	n->hw = true;
	t->texgen[0].enabled = true;
	t->texgen[0].mode = P_SPHERE_MAP;
	t->texgen[1].enabled = true;
	t->texgen[1].mode = P_SPHERE_MAP;
	return true;
}

static bool uvmod_transform(ireg_t *r)
{
	sinst_t *inst = r->inst;
	r_stream_t *s = r->c_stream[r->layer];
	matrix_t m;
	float u;
	m.unify();
	float value = wave(r->proto->time, inst->arg[0].i, inst->arg[1].f, inst->arg[2].f, inst->arg[3].f, inst->arg[4].f, 0.0f);
	switch (inst->opcode & 0xffff) {
	case OP_UVMOD_SCALE:
		m.scale(value * inst->arg[5].f, value * inst->arg[6].f, 1.0f);
		break;
	case OP_UVMOD_SCROLL:
		u = value * inst->arg[5].f;
		value *= inst->arg[6].f;
		u -= (float)round_int(u);
		value -= (float)round_int(value);
		m.translate(u, value, 0.0f);
		break;
	case OP_UVMOD_STRETCH:
		m.translate(0.5f, 0.5f, 0.0f);
		m.scale(value * inst->arg[5].f, value * inst->arg[6].f, 1.0f);
		m.translate(-0.5f, -0.5f, 0.0f);
		break;
	case OP_UVMOD_ROTATE:
		m.translate(0.5f, 0.5f, 0.0f);
		m.scale(inst->arg[5].f, inst->arg[6].f, 1.0f);
		m.rotate(0.0f, 0.0f, value * 360.0f);
		m.translate(-0.5f, -0.5f, 0.0f);
		break;
	}
	if (s->matrix.identity) {
		s->matrix.m = m;
		s->matrix.identity = false;
	} else
		mult_matrix_matrix_lo(&s->matrix.m, s->matrix.m, m);
	return true;
}

r_stream_t *r_stream_alloc()
{
	r_stream_t *s = &stream_list[stream_count++];
	s->src = NULL;
	s->dst = NULL;
	s->sid = (unsigned int)-1;
	s->gen = false;
	s->hw = false;
	return s;
}

void r_stream_free_all()
{
	stream_count = 0;
}

void op_add(r_op_t *op)
{
	op_list[op_count++] = op;
}

static r_op_t op_cexp = {"cexp", NULL, OPS_DIFFUSE, 1, 0, 0, color_expand};
static r_op_t op_colorgen_alloc = {"colorgen", "alloc", OPS_DIFFUSE, 0, 1, 1, color_alloc};
static r_op_t op_colorgen_select = {"colorgen", "select", OPS_DIFFUSE, 0, 0, 0, color_select};
static r_op_t op_colorgen_direct = {"colorgen", "direct", OPS_DIFFUSE, 0, 0, 0, color_direct};
static r_op_t op_colorgen_const = {"colorgen", "const", OPS_DIFFUSE, 0, 0, 0, color_direct};
static r_op_t op_colorgen_pconst = {"colorgen", "pconst", OPS_DIFFUSE, 0, 0, 0, color_direct};
static r_op_t op_colorgen_wave = {"colorgen", "wave", OPS_DIFFUSE, 0, 1, 0, color_wave};
static r_op_t op_colormod_wave = {"colormod", "wave", OPS_DIFFUSE, 1, 1, 0, colormod_wave};
static r_op_t op_colormod_direct = {"colormod", "direct", OPS_DIFFUSE, 1, 1, 0, colormod_direct};
static r_op_t op_coloradd_direct = {"coloradd", "direct", OPS_DIFFUSE, 1, 1, 0, coloradd_direct};
static r_op_t op_coloradd_wave = {"coloradd", "wave", OPS_DIFFUSE, 1, 1, 0, coloradd_wave};
static r_op_t op_colorgen_mcenter = {"colorgen", "mcenter", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_colorgen_mcenteri = {"colorgen", "mcenteri", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_colormod_mcenter = {"colormod", "mcenter", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_colormod_mcenteri = {"colormod", "mcenteri", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_coloradd_mcenter = {"coloradd", "mcenter", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_coloradd_mcenteri = {"coloradd", "mcenteri", OPS_DIFFUSE, 1, 1, 0, color_center};
static r_op_t op_colorgen_avertex = {"colorgen", "avertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_colorgen_evertex = {"colorgen", "evertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_colormod_avertex = {"colormod", "avertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_colormod_evertex = {"colormod", "evertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_coloradd_evertex = {"coloradd", "evertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_coloradd_avertex = {"coloradd", "avertex", OPS_DIFFUSE, 1, 0, 0, color_vertex};
static r_op_t op_alphagen_direct = {"alphagen", "direct", OPS_DIFFUSE, 1, 1, 0, alpha_direct};
static r_op_t op_alphagen_const = {"alphagen", "const", OPS_DIFFUSE, 1, 1, 0, alpha_direct};
static r_op_t op_alphagen_pconst = {"alphagen", "pconst", OPS_DIFFUSE, 1, 1, 0, alpha_direct};
static r_op_t op_alphagen_iwave = {"alphagen", "iwave", OPS_DIFFUSE, 1, 0, 0, alpha_iwave};
static r_op_t op_alphagen_wave = {"alphagen", "wave", OPS_DIFFUSE, 1, 1, 0, alpha_wave};
static r_op_t op_alphamod_wave = {"alphamod", "wave", OPS_DIFFUSE, 1, 1, 0, alphamod_wave};
static r_op_t op_uvgen_alloc = {"uvgen", "alloc", OPS_COORD, 0, 1, 1, uv_alloc};
static r_op_t op_uvgen_select = {"uvgen", "select", OPS_COORD, 0, 0, 0, uv_select};
static r_op_t op_uvgen_environment = {"uvgen", "environment", OPS_COORD, 1, 0, 0, uv_environment};
static r_op_t op_uvgen_environment_hw = {"uvgen", "environment", OPS_COORD, 0, 0, 2, uv_environment_hw};
static r_op_t op_uvmod_turb = {"uvmod", "turb", OPS_COORD, 1, 0, 0, uvmod_turb};
static r_op_t op_uvmod_scroll = {"uvmod", "scroll", OPS_COORD, 0, 0, 0, uvmod_transform};
static r_op_t op_uvmod_stretch = {"uvmod", "stretch", OPS_COORD, 0, 0, 0, uvmod_transform};
static r_op_t op_uvmod_scale = {"uvmod", "scale", OPS_COORD, 0, 0, 0, uvmod_transform};
static r_op_t op_uvmod_rotate = {"uvmod", "rotate", OPS_COORD, 0, 0, 0, uvmod_transform};
static r_op_t op_uvmod_mtxop = {"uvmod", "mtxop", OPS_COORD, 1, 1, 0, uvmod_matrix};
static r_op_t op_vertex_alloc = {"vertex", "alloc", OPS_VERTEX, 0, 1, 1, vertex_alloc};
static r_op_t op_vertex_select = {"vertex", "select", OPS_VERTEX, 0, 0, 0, vertex_select};
static r_op_t op_normal_alloc = {"normal", "alloc", OPS_NORMAL, 0, 1, 1, normal_alloc};
static r_op_t op_normal_select = {"normal", "select", OPS_NORMAL, 0, 0, 0, normal_select};

r_op_t *r_op_find(const char *name, const char *modifier, int variant)
{
	for (unsigned int i = 0; i < op_count; i++) {
		r_op_t *op = op_list[i];
		if (!stricmp(op->name, name) && (!modifier || !stricmp(op->modifier, modifier)) && op->variant == variant)
			return op;
	}
	V_ASSERT(0);  // a check that is compiled out; its condition is unknown
	return NULL;
}

void r_ops_init()
{
	op_add(&op_colormod_wave);
	op_add(&op_coloradd_wave);
	op_add(&op_colorgen_alloc);
	op_add(&op_colorgen_select);
	op_add(&op_cexp);
	op_add(&op_colorgen_direct);
	op_add(&op_colorgen_const);
	op_add(&op_colorgen_pconst);
	op_add(&op_colorgen_wave);
	op_add(&op_colormod_direct);
	op_add(&op_coloradd_direct);
	op_add(&op_colorgen_mcenter);
	op_add(&op_colorgen_mcenteri);
	op_add(&op_colormod_mcenter);
	op_add(&op_colormod_mcenteri);
	op_add(&op_coloradd_mcenter);
	op_add(&op_coloradd_mcenteri);
	op_add(&op_colorgen_avertex);
	op_add(&op_colorgen_evertex);
	op_add(&op_colormod_avertex);
	op_add(&op_colormod_evertex);
	op_add(&op_coloradd_evertex);
	op_add(&op_coloradd_avertex);
	op_add(&op_alphagen_direct);
	op_add(&op_alphagen_const);
	op_add(&op_alphagen_pconst);
	op_add(&op_alphagen_wave);
	op_add(&op_alphagen_iwave);
	op_add(&op_alphamod_wave);
	op_add(&op_vertex_alloc);
	op_add(&op_vertex_select);
	op_add(&op_uvgen_alloc);
	op_add(&op_uvgen_select);
	op_add(&op_uvgen_environment);
	op_add(&op_uvgen_environment_hw);
	op_add(&op_uvmod_turb);
	op_add(&op_uvmod_scroll);
	op_add(&op_uvmod_stretch);
	op_add(&op_uvmod_scale);
	op_add(&op_uvmod_rotate);
	op_add(&op_uvmod_mtxop);
	op_add(&op_normal_alloc);
	op_add(&op_normal_select);
}
