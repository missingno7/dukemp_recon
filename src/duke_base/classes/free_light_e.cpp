// First draft by tools/classgen.py, maintained by hand; names: see the header.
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

inline unsigned long rgba_clamp(float r, float g, float b)
{
	return rgb_clamp(r, g, b) | 0xff000000;
}

inline void put_color(unsigned long *p, const vec3_t &color, float f, float limit)
{
	if (f < limit)
		*p = rgb_pack(color[0] * f, color[1] * f, color[2] * f) | 0xff000000;
	else
		*p = rgba_clamp(color[0] * f, color[1] * f, color[2] * f);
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

void free_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
}

void free_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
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
