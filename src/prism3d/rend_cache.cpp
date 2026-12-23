// Immediate rendering: geometry of one frame in a linear buffer, bitmaps and sprites
// (0x1cc10-0x1da6f). File name and all names but the exported functions: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"
#include "p3/p3_entities.h"

// Vertex flags: number of streams, as bit masks.
#define VF_POINTS(f) bit_count((f) & 1)
#define VF_NORMALS(f) bit_count(((f) >> 1) & 1)
#define VF_COORDS(f) bit_count(((f) >> 2) & 15)
#define VF_COLORS(f) bit_count(((f) >> 6) & 3)
#define VF_INDEX 0x8000

// Geometry in the buffer: this header, then the streams one after the other.
struct cache_geometry_t {  // size 0x5c
	vec3_t *point[1];
	unsigned long *diffuse[1];   // 0x4
	unsigned long *specular[1];  // 0x8
	vec2_t *coord[2];            // 0xc
	vec3_t *normal[1];           // 0x14
	unsigned short *index;       // 0x18
	vec3_t center;               // 0x1c
	float radius;                // 0x28
	unsigned int vertex_count;   // 0x2c
	unsigned int index_count;    // 0x30
	pdesc_t desc;                // 0x34
};

static const unsigned short *i_stream(const rpacket_t *packet, const r_proto_t *proto);
static const vec3_t *v_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel);
static const vec3_t *n_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel);
static const unsigned long *d_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel);
static const float *tc_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel);
static const vec3_t *bound(const rpacket_t *packet, const r_proto_t *proto, float *radius);
static const unsigned int vertex_count(const rpacket_t *packet);
static const unsigned int index_count(const rpacket_t *packet);

static unsigned int cache_size = 0x40000;
static cvar_t r_cache_stats = { "r_cache_stats", "0" };

static r_packet_driver_t cache_driver = {
	"r_cache", i_stream, v_stream, n_stream, d_stream, 0, tc_stream, 0, 0, 0, bound, 0, 0, 0, 0, 0, vertex_count, index_count
};

static sdesc_t stream_desc[] = {
	{ 1, 0, 12, 0, 0 },
	{ 2, 0, 12, 0, 0 },
	{ 3, 0, 4, 0, 0 },
	{ 4, 0, 8, 0, 0 },
	{ 4, 0, 8, 0, 1 },
	{ 0, 0, 2, 0, 0 }
};
static sdesc_t *point_desc[] = { &stream_desc[0] };
static sdesc_t *normal_desc[] = { &stream_desc[1] };
static sdesc_t *color_desc[] = { &stream_desc[2] };
static sdesc_t *coord_desc[] = { &stream_desc[3], &stream_desc[4] };
static sdesc_t *index_desc[] = { &stream_desc[5] };

static sdesc_t bitmap_stream_desc[] = {
	{ 1, 0, 12, 0, 0 },
	{ 3, 0, 4, 0, 0 },
	{ 4, 0, 8, 0, 0 }
};
static sdesc_t *bitmap_point_desc[] = { &bitmap_stream_desc[0] };
static sdesc_t *bitmap_color_desc[] = { &bitmap_stream_desc[1] };
static sdesc_t *bitmap_coord_desc[] = { &bitmap_stream_desc[2] };
static const pdesc_t bitmap_desc = {
	{ { 0, 0 }, { 1, bitmap_point_desc }, { 0, 0 }, { 1, bitmap_color_desc }, { 1, bitmap_coord_desc } }
};

static sdesc_t sprite_stream_desc[] = {
	{ 1, 0, 12, 0, 0 },
	{ 3, 0, 4, 0, 0 },
	{ 4, 0, 8, 0, 0 }
};
static sdesc_t *sprite_point_desc[] = { &sprite_stream_desc[0] };
static sdesc_t *sprite_color_desc[] = { &sprite_stream_desc[1] };
static sdesc_t *sprite_coord_desc[] = { &sprite_stream_desc[2] };
static const pdesc_t sprite_desc = {
	{ { 0, 0 }, { 1, sprite_point_desc }, { 0, 0 }, { 1, sprite_color_desc }, { 1, sprite_coord_desc } }
};

static char *cache_buffer;
static char *cache_next;
static bool cache_exceeded;

void rend_cache_init()
{
	cvar_register_variable(&r_cache_stats, false);
	cache_buffer = (char *)mem_sys_alloc(cache_size);
	cache_next = cache_buffer;
	cache_exceeded = false;
}

void rend_cache_shutdown()
{
	mem_sys_free(cache_buffer);
}

// Start of a frame. If the last one had not enough room, the buffer grows.
void cache_reset()
{
	if (cache_exceeded) {
		cache_exceeded = false;
		cache_size = cache_size * 3 / 2;
		cache_buffer = (char *)mem_sys_realloc(cache_buffer, cache_size);
		message("[r_cache] resizing immediate cache to %d bytes", cache_size);
	}
	cache_next = cache_buffer;
}

P3_EXPORT void *rend_cache_alloc(int size)
{
	char *p = cache_next;

	if (p + size > cache_buffer + cache_size) {
		if (!cache_exceeded)
			cache_exceeded = true;
		return 0;
	}
	cache_next = p + size;
	return p;
}

static const vec3_t *v_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel)
{
	return ((cache_geometry_t *)packet->user[0])->point[channel];
}

static const float *tc_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel)
{
	return ((cache_geometry_t *)packet->user[0])->coord[channel]->dp();
}

static const unsigned long *d_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel)
{
	return ((cache_geometry_t *)packet->user[0])->diffuse[channel];
}

static const unsigned short *i_stream(const rpacket_t *packet, const r_proto_t *proto)
{
	return ((cache_geometry_t *)packet->user[0])->index;
}

static const vec3_t *n_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int channel)
{
	return ((cache_geometry_t *)packet->user[0])->normal[channel];
}

static const vec3_t *bound(const rpacket_t *packet, const r_proto_t *proto, float *radius)
{
	cache_geometry_t *g = (cache_geometry_t *)packet->user[0];

	*radius = g->radius;
	return &g->center;
}

static const unsigned int vertex_count(const rpacket_t *packet)
{
	return ((cache_geometry_t *)packet->user[0])->vertex_count;
}

static const unsigned int index_count(const rpacket_t *packet)
{
	return ((cache_geometry_t *)packet->user[0])->index_count;
}

static cache_geometry_t *alloc_geometry(unsigned int flags, int vertices, int indices);

P3_EXPORT void rend_cache_data(r_geomentry_t *geometry, r_pool_t *pool)
{
	int i;

	if ((geometry->vertex_flags & VF_INDEX) && !geometry->index_count)
		return;
	cache_geometry_t *g = alloc_geometry(geometry->vertex_flags, geometry->vertex_count, geometry->index_count);
	if (!g)
		return;
	int points = VF_POINTS(geometry->vertex_flags);
	int normals = VF_NORMALS(geometry->vertex_flags);
	int coords = VF_COORDS(geometry->vertex_flags);
	int colors = VF_COLORS(geometry->vertex_flags);
	for (i = 0; i < points; i++)
		mm_memcpy(g->point[i], geometry->point[i], geometry->vertex_count * sizeof(vec3_t));
	for (i = 0; i < coords; i++)
		mm_memcpy(g->coord[i], geometry->coord[i], geometry->vertex_count * sizeof(vec2_t));
	for (i = 0; i < colors; i++)
		mm_memcpy(g->diffuse[i], geometry->diffuse[i], geometry->vertex_count * sizeof(unsigned long));
	for (i = 0; i < normals; i++)
		mm_memcpy(g->normal[i], geometry->normal[i], geometry->vertex_count * sizeof(vec3_t));
	if (geometry->vertex_flags & VF_INDEX) {
		mm_memcpy(g->index, geometry->index, geometry->index_count * sizeof(unsigned short));
		g->index_count = geometry->index_count;
	} else
		g->index_count = 0;
	if (geometry->packet_flags & 1) {
		g->radius = geometry->radius;
		g->center = geometry->center;
	}
	g->vertex_count = geometry->vertex_count;

	rpacket_t *packet = rend_alloc_packet();
	packet->flags = geometry->packet_flags;
	packet->driver = &cache_driver;
	packet->desc = &g->desc;
	packet->user[0] = g;
	r_proto_t *proto = rend_alloc_proto(1);
	proto->set_packet(packet);
	proto->set_shader(geometry->shader);
	proto->flags = geometry->proto_flags;
	proto->time = geometry->time;
	proto->uconst[0] = geometry->color;
	proto->type = geometry->type;
	if (pool)
		rend_queue_proto_pool(proto, pool);
	else
		rend_queue_proto(proto);
	packet->dec_refs();
}

// Room for the streams that the vertex flags name.
static cache_geometry_t *alloc_geometry(unsigned int flags, int vertices, int indices)
{
	int i;
	int points = VF_POINTS(flags);
	int normals = VF_NORMALS(flags);
	int coords = VF_COORDS(flags);
	int colors = VF_COLORS(flags);
	char *p = (char *)rend_cache_alloc(sizeof(cache_geometry_t)
		+ vertices * (points * sizeof(vec3_t) + normals * sizeof(vec3_t) + colors * sizeof(unsigned long) + coords * sizeof(vec2_t))
		+ indices * sizeof(unsigned short));
	if (!p)
		return 0;
	cache_geometry_t *g = (cache_geometry_t *)p;
	p += sizeof(cache_geometry_t) - sizeof(pdesc_t);

	pdesc_t *desc = &g->desc;
	desc->tbl[1].count = points;
	if (points)
		desc->tbl[1].ptr = point_desc;
	desc->tbl[2].count = normals;
	if (normals)
		desc->tbl[2].ptr = normal_desc;
	desc->tbl[3].count = colors;
	if (colors)
		desc->tbl[3].ptr = color_desc;
	desc->tbl[4].count = coords;
	if (coords)
		desc->tbl[4].ptr = coord_desc;
	if (flags & VF_INDEX) {
		desc->tbl[0].count = 1;
		desc->tbl[0].ptr = index_desc;
	} else
		desc->tbl[0].count = 0;

	p += sizeof(pdesc_t);
	for (i = 0; i < points; i++) {
		g->point[i] = (vec3_t *)p;
		p += vertices * sizeof(vec3_t);
	}
	for (i = 0; i < coords; i++) {
		g->coord[i] = (vec2_t *)p;
		p += vertices * sizeof(vec2_t);
	}
	for (i = 0; i < colors; i++) {
		g->diffuse[i] = (unsigned long *)p;
		p += vertices * sizeof(unsigned long);
	}
	for (i = 0; i < normals; i++) {
		g->normal[i] = (vec3_t *)p;
		p += vertices * sizeof(vec3_t);
	}
	if (flags & VF_INDEX)
		g->index = (unsigned short *)p;
	return g;
}

P3_EXPORT void rend_cache_render(unsigned int vertex_flags, unsigned int packet_flags, unsigned int proto_flags, float time, g_type type,
	c_item_t *shader, unsigned int vertices, unsigned int indices, vec3_t **point, unsigned long **diffuse, vec2_t **coord,
	vec3_t **normal, unsigned long **specular, unsigned short *index, vec3_t *center, float radius, unsigned long color)
{
	r_geomentry_t g;

	g.vertex_flags = vertex_flags;
	g.packet_flags = packet_flags;
	g.proto_flags = proto_flags;
	g.time = time;
	g.type = type;
	g.shader = shader;
	g.vertex_count = vertices;
	g.index_count = indices;
	g.point[0] = point[0];
	if (diffuse)
		g.diffuse[0] = diffuse[0];
	if (coord)
		g.coord[0] = coord[0];
	if (normal)
		g.normal[0] = normal[0];
	if (specular)
		g.specular[0] = specular[0];
	if (index)
		g.index = index;
	if (packet_flags & 1) {
		g.center = *center;
		g.radius = radius;
	}
	g.color = color;
	rend_cache_data(&g, 0);
}

P3_EXPORT void rend_bitmap(c_item_t *shader, const rect_t &pos, unsigned long color)
{
	static rect_t whole(0.0f, 1.0f, 0.0f, 1.0f);

	rend_sub_bitmap(shader, pos, whole, color);
}

P3_EXPORT void rend_sub_bitmap(c_item_t *item, const rect_t &pos, const rect_t &part, unsigned long color)
{
	int width, height;

	cache_geometry_t *g = alloc_geometry(0x45, 4, 0);
	if (!g)
		return;
	shader_t *shader = (shader_t *)ci_get_mem_fix(item);
	shader->layer_sizes(&width, &height);
	ci_unfix(item);
	float offset = rend_texel_offset();
	float du = offset / (float)width;
	float dv = offset / (float)height;
	g->point[0][0].set(pos.l, pos.b, 0.0f);
	g->point[0][1].set(pos.l, pos.t, 0.0f);
	g->point[0][2].set(pos.r, pos.t, 0.0f);
	g->point[0][3].set(pos.r, pos.b, 0.0f);
	g->coord[0][0].set(part.l + du, part.b + dv);
	g->coord[0][1].set(part.l + du, part.t + dv);
	g->coord[0][2].set(part.r + du, part.t + dv);
	g->coord[0][3].set(part.r + du, part.b + dv);
	g->diffuse[0][0] = g->diffuse[0][1] = g->diffuse[0][2] = g->diffuse[0][3] = color;
	g->vertex_count = 4;

	rpacket_t *packet = rend_alloc_packet();
	packet->desc = &bitmap_desc;
	packet->driver = &cache_driver;
	packet->user[0] = g;
	r_proto_t *proto = rend_alloc_proto(1);
	proto->set_packet(packet);
	proto->set_shader(item);
	proto->type = G_TRIANGLE_FAN;
	rend_queue_proto(proto);
	packet->dec_refs();
}


// A list entry of rend_sprite. The game has the same class; its name comes from the engine symbols, the members are ours.
class sprite_t {  // size 0x2c
public:
	vec3_t pos;
	unsigned long color;  // 0xc
	float size;           // 0x10
	float rotation;       // 0x14
	float u0, v0;
	float u1, v1;
	sprite_t *next;       // 0x28
};

#define MAX_SPRITES 416  // in one packet

// Squares that face the camera. next: the sprites are a list, not an array.
P3_EXPORT void rend_sprite(c_item_t *item, const vec3_t &pos, float radius, int count, sprite_t *sprite, float scale_x, float scale_y,
	uchar_or_bool next, float time)
{
	int width, height;
	matrix_t m;

	if (!item)
		return;
	shader_t *shader = (shader_t *)ci_get_mem_fix(item);
	shader->layer_sizes(&width, &height);
	ci_unfix(item);
	mult_matrix_matrix_no(&m, *matrix, *rend_camera);
	rend_push();
	rend_identity();
	int n = count > MAX_SPRITES ? MAX_SPRITES : count;
	while (count) {
		cache_geometry_t *g = alloc_geometry(0x45, n * 6, 0);
		if (!g)
			break;
		rpacket_t *packet = rend_alloc_packet();
		packet->desc = &sprite_desc;
		packet->flags = 1;
		packet->driver = &cache_driver;
		packet->user[0] = g;
		r_proto_t *proto = rend_alloc_proto(1);
		proto->type = G_TRIANGLE_LIST;
		proto->set_packet(packet);
		proto->set_shader(item);
		proto->flags = 1;
		g->vertex_count = n * 6;
		if (time > 0.0f) {
			proto->flags |= 2;
			proto->time = time;
		}
		vec3_t *v = g->point[0];
		vec2_t *t = g->coord[0];
		unsigned long *c = g->diffuse[0];
		g->radius = radius;
		mult_point_matrixf(&g->center, &pos, matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		float w = (float)width * scale_x;
		float h = (float)height * scale_y;
		count -= n;
		vec3_t p, axis[2];
		for (int i = 0; i < n; i++) {
			mult_point_matrixf(&p, &sprite->pos, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			t[0].set(sprite->u0, sprite->v0);
			t[1].set(sprite->u1, sprite->v0);
			t[2].set(sprite->u1, sprite->v1);
			t[3] = t[0];
			t[4] = t[2];
			t[5].set(sprite->u0, sprite->v1);
			c[0] = c[1] = c[2] = c[3] = c[4] = c[5] = sprite->color;
			v[0] = v[1] = v[2] = v[5] = p;
			if (sprite->rotation != 0.0f) {
				double sine_d, cosine_d;
				float angle = DEG2RAD(sprite->rotation);
				sincos(angle, &sine_d, &cosine_d);
				float sine = (float)sine_d;
				float cosine = (float)cosine_d;
				float minus_sine = -sine;
				axis[0].set(cosine, sine, 0.0f);
				axis[1].set(minus_sine, cosine, 0.0f);
				axis[0] *= w * sprite->size;
				axis[1] *= h * sprite->size;
			} else {
				axis[0].set(w * sprite->size, 0.0f, 0.0f);
				axis[1].set(0.0f, h * sprite->size, 0.0f);
			}
			(v[0] -= axis[0]) += axis[1];
			(v[1] += axis[0]) += axis[1];
			(v[2] += axis[0]) -= axis[1];
			v[3] = v[0];
			v[4] = v[2];
			(v[5] -= axis[0]) -= axis[1];
			v += 6;
			t += 6;
			c += 6;
			sprite = next ? sprite->next : sprite + 1;
		}
		rend_queue_proto(proto);
		packet->dec_refs();
		n = count > MAX_SPRITES ? MAX_SPRITES : count;
	}
	rend_pop();
}
