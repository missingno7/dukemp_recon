// Names: see the header.
#include "game/gen/free_light_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "p3/p3_color.h"
#include <stddef.h>
#include <malloc.h>
#include <math.h>


static const bool def_start_on = true;

evalue_def_t free_light_e::evd_start_on = { &light_e::evd_separate_map, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(free_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

free_light_e::free_light_e()
{
	regp(&activate, "activate");
	activate.value = 1;
	start_on = true;
	mass.attenuation = 6;
	mass.scale = 65535;
}

free_light_e::~free_light_e()
{
}

const char *free_light_e::get_classname()
{
	return "free_light";
}

evalue_def_t *free_light_e::get_evalue_root()
{
	return &evd_start_on;
}

void free_light_e::init()
{
	light_e::init();
	activate.value = start_on;
	activate.changed = 1;
}

// 1 / f with one step of Newton's method
inline float fast_inverse(float f)
{
	int i = 0x7f000000 - *(int *)&f;
	float y = *(float *)&i;
	return y * (2.0f - y * f);
}

inline void put_color(unsigned long *p, const vec3_t &color, float f, float limit)
{
	if (f < limit)
		*p = rgb_pack(color[0] * f, color[1] * f, color[2] * f) | 0xff000000;
	else
		*p = rgba_clamp(color[0] * f, color[1] * f, color[2] * f);
}

static __inline float vec3_length(const vec3_t &v) { return (float)sqrt(vec3_dot(v, v)); }

inline void add_patch(hbmp_t *map, const void *patch, int width, int height, int x, int y)
{
	map_add_patch((unsigned char *)map->surface, (const unsigned char *)patch, map->x_size, map->y_size, width, height, x, y);
	map->set_change(x, y, x + width, y + height);
}

// Lights the light map of one surface around the light. pos, radius, color and pixels are set apart from their declarations or in
// two steps because the plain initializations give other bytes; the spelling is ours.
void free_light_e::update(r_proto_t *const proto, hbmp_t *map, hbmp_t *, const matrix_t &matrix)
{
	vec3_t offset;
	vec3_t pos;
	pos = get_world_pos();
	mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	if (map) {
		const vec3_t *axis = proto->packet[0]->driver->control_points(proto->packet[0]);
		const vec4_t *plane = proto->packet[0]->driver->equation(proto->packet[0]);
		vec3_t hit;
		float s, t;
		get_plane_normal_point(pos, *plane, &hit, 0);
		float dist = vec3_dist_squared(hit, pos) + 1.0f;
		if (!(mass.get_luminance_sq(dist) * (mass.scale * (1.0f / 65535.0f)) <= 10.0f)) {
			float radius = sqrt_rgh(dist);
			radius = (float)sqrt(mass.intensity * 0.1f) - radius;
			radius = (float)sqrt(v_max(0.0f, radius)) + 1.0f;
			// first the reach of the light on both axes, from the clipping on the size of the patch
			int x_extent = (int)(radius / vec3_length(axis[1])) + 1;
			int y_extent = (int)(radius / vec3_length(axis[2])) + 1;
			offset.subm(pos, axis[0]);
			solve_formulas(axis[1], axis[2], *plane, offset, &s, &t, 0);
			int x = (int)s;
			int y = (int)t;
			int x0 = v_clamp(x - x_extent, 0, (int)map->x_size);
			int y0 = v_clamp(y - y_extent, 0, (int)map->y_size);
			int x1 = v_clamp(x + x_extent, 0, (int)map->x_size);
			int y1 = v_clamp(y + y_extent, 0, (int)map->y_size);
			x_extent = x1 - x0;
			y_extent = y1 - y0;
			if (x_extent && y_extent) {
				vec3_t row;
				row.subm(axis[0] + axis[1] * (float)x0 + axis[2] * (float)y0, pos);
				vec3_t color;
				color = mass.color;
				unsigned long *pixels, *p;
				pixels = p = (unsigned long *)alloca(x_extent * y_extent * 4);
				float scale = mass.scale * (1.0f / 65535.0f / 255.0f);
				for (int i = 0; i < y_extent; i++) {
					vec3_t v = row;
					for (int j = 0; j < x_extent; j++) {
						float l = vec3_dot(v, v) + 1.0f;
						l = (float)(mass.intensity / (double)(l * l) * scale);
						l = v_min(0.99999f, l);
						*p++ = rgb_pack(color[0] * l, color[1] * l, color[2] * l);
						v += axis[1];
					}
					row += axis[2];
				}
				add_patch(map, pixels, x_extent, y_extent, x0, y0);
			}
		}
	}
}

void free_light_e::luminate(unsigned long *out, const unsigned long *in, const vec3_t *points, const vec3_t *, int count, const matrix_t &matrix, const vec3_t &, light_qual_t)
{
	static vec3_t unit(1.0f, 1.0f, 1.0f);
	vec3_t axis[3];
	axis[0][0] = 1.0f;
	axis[0][1] = 0.0f;
	axis[0][2] = 0.0f;
	axis[1][0] = 0.0f;
	axis[1][1] = 1.0f;
	axis[1][2] = 0.0f;
	axis[2][0] = 0.0f;
	axis[2][1] = 0.0f;
	axis[2][2] = 1.0f;
	mult_vector_matrixf(axis, axis, &matrix, 3, sizeof(vec3_t), sizeof(vec3_t));
	vec3_t scale;
	float x_length = axis[0].length();
	float y_length = axis[1].length();
	float z_length = axis[2].length();
	scale[0] = 1.0f / x_length;
	scale[1] = 1.0f / y_length;
	scale[2] = 1.0f / z_length;
	unsigned long *colors = 0;
	unsigned long *p;
	if (!in) {
		p = out;
	} else {
		colors = (unsigned long *)alloca(count * 4);
		p = colors;
	}
	vec3_t pos = get_world_pos();
	mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	float limit = v_min(255.0f / mass.color[2], v_min(255.0f / mass.color[0], 255.0f / mass.color[1]));
	float intensity = mass.intensity * (1.0f / 255.0f);
	if (compare_vpoint(scale, unit, 0.01f)) {
		for (int i = count; i != 0; i--) {
			const vec3_t &v = *points++;
			vec3_t d;
			d.subm(pos, v);
			float len = d.length_squared();
			float l = fast_inverse(len * len) * intensity;
			put_color(p, mass.color, l, limit);
			p++;
		}
	} else {
		for (int i = count; i != 0; i--) {
			const vec3_t &v = *points++;
			vec3_t d;
			d.subm(pos, v);
			d *= scale;
			float len = d.length_squared();
			float l = fast_inverse(len * len) * intensity;
			put_color(p, mass.color, l, limit);
			p++;
		}
	}
	if (in)
		rgb_stream_add(out, colors, in, count);
}

void free_light_e::handler()
{
	light_e::handler();
	change++;
	field_a80 = 0;
}

void free_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
}

void free_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
}

void free_light_e::system()
{
	entity_t::system();
}

void free_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 1);
		}
	}
}
