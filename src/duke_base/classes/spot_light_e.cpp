// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/spot_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/if_rend.h"
#include "p3/p3_color.h"
#include "p3/p3_image.h"
#include <stddef.h>
#include <malloc.h>

static const bool def_start_on = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t spot_light_e::evd_rotation = { &light_e::evd_separate_map, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t spot_light_e::evd_start_on = { &spot_light_e::evd_rotation, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(spot_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

spot_light_e::spot_light_e()
{
	mass.attenuation = 6;
	mass.c_rotation = def_rotation;
	start_on = true;
	regp(&activate, "activate");
	activate.set_access(true);
	activate.set_type((pin_type_t)0);
}

void spot_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
}

void spot_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
}

spot_light_e::~spot_light_e()
{
}

void spot_light_e::system()
{
	entity_t::system();
}

evalue_def_t *spot_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *spot_light_e::get_classname()
{
	return "spot_light";
}

void spot_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
}

void spot_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 1);
		}
	}
}

void spot_light_e::handler()
{
	light_e::handler();
	if (activate.value) {
		change++;
	}
}

// src/duke_base/classes/spot_light_e.cpp
// 1 / f with one step of Newton's method
inline float fast_inverse(float f)
{
	int i = 0x7f000000 - *(int *)&f;
	float y = *(float *)&i;
	return y * (2.0f - y * f);
}

void spot_light_e::luminate(unsigned long *out, const unsigned long *in, const vec3_t *points, const vec3_t *, int count, const matrix_t &matrix, const vec3_t &, light_qual_t)
{
	if (owner && activate.value) {
		vec3_t axis[3];
		axis[0].set(1.0f, 0.0f, 0.0f);
		axis[1].set(0.0f, 1.0f, 0.0f);
		axis[2].set(0.0f, 0.0f, 1.0f);
		mult_vector_matrixf(axis, axis, &matrix, 3, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t scale;
		scale.set(1.0f / axis[0].length(), 1.0f / axis[1].length(), 1.0f / axis[2].length());
		unsigned long *colors = 0;
		unsigned long *p;
		if (!in)
			p = out;
		else
			colors = p = (unsigned long *)_alloca(count * sizeof(unsigned long));
		vec3_t direction(0.0f, 0.0f, 1.0f);
		update_transforms();
		mult_vector_matrixf(&direction, &direction, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t pos = get_world_pos();
		mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		for (int i = count; i != 0; i--) {
			vec3_t d;
			d.subm(*points++, pos);
			d *= scale;
			float len = d.length_squared();
			float dist = sqrt_rgh(len);	// the original computes it too and does not use it, nor direction
			float f = fast_inverse(len * len) * mass.intensity * (1.0f / 255.0f) * 1.5f;
			vec3_t color;
			color.mulm(mass.color, f);
			*p++ = rgba_clamp(color[0], color[1], color[2]);
		}
		if (in)
			rgb_stream_add(out, colors, in, count);
	}
}

