// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/spot_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/if_rend.h"
#include "p3/p3_color.h"
#include "p3/p3_image.h"
#include "p3/p3_cpu.h"
#include "p3/p3_render.h"
#include <stddef.h>
#include <malloc.h>
#include <math.h>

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

void spot_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
}

void spot_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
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

inline void scale_vector(vec3_t &out, const vec3_t &v, float s)
{
	out[0] = s * v[0];
	out[1] = s * v[1];
	out[2] = s * v[2];
}

inline int clamp_range(int v, int min, int max)
{
	if (v < min)
		return min;
	else if (v > max)
		return max;
	else
		return v;
}

// Control points and plane of the first packet of a surface.
inline const vec3_t *proto_points(r_proto_t *proto) { return proto->packet[0]->driver->control_points(proto->packet[0]); }
inline const vec4_t *proto_equation(r_proto_t *proto) { return proto->packet[0]->driver->equation(proto->packet[0]); }

// Lights the part of the light map that the cone can reach.
void spot_light_e::update(r_proto_t *const proto, hbmp_t *bitmap, hbmp_t *, const matrix_t &)
{
	vec3_t direction;
	direction = vec3_t(0.0f, 0.0f, 1.0f);
	if (activate.value) {
		update_transforms();
		((object_e *)owner)->mass.axial.matrix.mult_vector(&direction);
		mult_vector_matrix(&direction, &direction, rend_get_inverse(), 1, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t pos;
		pos = get_world_pos();
		mult_point_matrixf(&pos, &pos, rend_get_inverse(), 1, sizeof(vec3_t), sizeof(vec3_t));
		if (bitmap) {
			const vec3_t *points = proto_points(proto);
			const vec4_t *equation = proto_equation(proto);
			vec3_t foot, delta, row, point, color;
			get_plane_normal_point(pos, *equation, &foot, 0);
			float dist = vec3_dist(foot, pos) + 1.0f;
			if (!(mass.get_luminance(dist) <= 10.0f)) {
				float radius = sqrtf(v_max(0.0, sqrt(mass.intensity * 0.1f) - dist)) + 1.0f;
				int cols = (int)(radius / points[1].length() + 1.0f);
				int rows = (int)(radius / points[2].length() + 1.0f);
				float s, t, depth;
				delta.subm(pos, points[0]);
				solve_formulas(points[1], points[2], *equation, delta, &s, &t, &depth);
				int center_x = (int)s;
				int center_y = (int)t;
				int left = clamp_range(center_x - cols, 0, (int)bitmap->x_size);
				int top = clamp_range(center_y - rows, 0, (int)bitmap->y_size);
				int right = clamp_range(center_x + cols, 0, (int)bitmap->x_size);
				int bottom = clamp_range(center_y + rows, 0, (int)bitmap->y_size);
				cols = right - left;
				rows = bottom - top;
				if (cols && rows) {
					row = points[0] + points[1] * (float)left + points[2] * (float)top;
					row -= pos;
					unsigned long *colors = (unsigned long *)_alloca(cols * rows * sizeof(unsigned long));
					unsigned long *p = colors;
					for (int y = 0; y < rows; y++) {
						point = row;
						for (int x = 0; x < cols; x++) {
							float spot = vec3_dot(point, direction);
							spot /= sqrt_rgh(vec3_dot(point, point));
							spot = v_max(0.0f, spot);
							spot *= spot;
							spot *= spot;
							spot *= spot;
							spot *= spot;
							if (spot > 0.0f) {
								float len = point.length_squared();
								scale_vector(color, mass.color, fast_inverse(len * len) * mass.intensity * spot * (1.0f / 255.0f));
								*p = rgba_clamp(color[0], color[1], color[2]);
							} else {
								*p = 0;
							}
							p++;
							point += points[1];
						}
						row += points[2];
					}
					map_add_patch((unsigned char *)bitmap->surface, (const unsigned char *)colors, bitmap->x_size, bitmap->y_size, cols, rows, left, top);
					bitmap->set_change(left, top, left + cols, top + rows);
				}
			}
		}
	}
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

