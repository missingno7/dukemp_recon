// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/warn_light_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <malloc.h>
#include <stdlib.h>
#include "p3/p3_cpu.h"
#include "p3/p3_image.h"
#include "p3/p3_render.h"

// the larger of two integers (name ours; a function, not __max: the result stays in one register)
inline int v_imax(int a, int b) { return a > b ? a : b; }

static const float def_speed = 90.0f;
static const bool def_clockwise = true;
static const bool def_start_on = true;
static const int def_cone_type = 1;
static const int def_rot_axis = 1;
static const char *enum_cone_type[] = { "single cone", (const char *)0, "dual cone", (const char *)1, 0 };
static const char *enum_rot_axis[] = { "X", (const char *)0, "Y", (const char *)1, "Z", (const char *)2, 0 };

evalue_def_t warn_light_e::evd_speed = { &light_e::evd_separate_map, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(warn_light_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t warn_light_e::evd_clockwise = { &warn_light_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, clockwise), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_start_on = { &warn_light_e::evd_clockwise, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_cone_type = { &warn_light_e::evd_start_on, "cone_type", 0, &def_cone_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, cone_type), -1, -1, 0, ME_INT, (void *)enum_cone_type };
evalue_def_t warn_light_e::evd_rot_axis = { &warn_light_e::evd_cone_type, "rot_axis", 0, &def_rot_axis, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, rot_axis), -1, -1, 0, ME_INT, (void *)enum_rot_axis };

warn_light_e::warn_light_e()
{
	speed = def_speed;
	clockwise = true;
	mass.separate_map = 1;
	field_a94 = 0;
	start_on = true;
	regp(&activate, "activate");
	activate.assign(PA_input);
	cone_type = 1;
	rot_axis = 1;
}

warn_light_e::~warn_light_e()
{
}

inline float fast_inverse(float f)
{
	int i = 0x7f000000 - *(int *)&f;
	float y = *(float *)&i;
	return y * (2.0f - y * f);
}

unsigned long pack_light_color(float r, float g, float b);

inline void scale_vector(vec3_t &out, const vec3_t &v, float s)
{
	out[0] = s * v[0];
	out[1] = s * v[1];
	out[2] = s * v[2];
}

void warn_light_e::system()
{
	entity_t::system();
}

void warn_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
}

void warn_light_e::update(r_proto_t *const proto, hbmp_t *bitmap, hbmp_t *lightmap, const matrix_t &matrix)
{
	if (activate.value) {
		const vec3_t *points = proto->packet[0]->driver->control_points(proto->packet[0]);
		vec3_t dir;
		mult_vector_matrix(&dir, &direction, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t pos = get_world_pos();
		mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		unsigned int width = lightmap->x_size;
		unsigned int rows = lightmap->y_size;
		unsigned int x_orig = lightmap->x_orig;
		unsigned int y_orig = lightmap->y_orig;
		unsigned char *levels = (unsigned char *)_alloca(width * rows * 2);
		unsigned char *q = levels;
		vec3_t d;
		vec3_t p, row;
		p = row = points[0] + points[1] * (float)x_orig + points[2] * (float)y_orig;
		if (cone_type == 0) {
			for (unsigned int y = 0; y < rows; y++) {
				for (unsigned int x = 0; x < width; x++) {
					d.subm(p, pos);
					switch (rot_axis) {
					case 0: d[0] = 0.0f; break;
					case 1: d[1] = 0.0f; break;
					case 2: d[2] = 0.0f; break;
					}
					vec3_normalize_fast(&d, d);
					int level = (int)(vec3_dot(dir, d) * mass.scale);
					*q++ = v_imax(0, level) >> 8;
					p += points[1];
				}
				row += points[2];
				p = row;
			}
		} else {
			for (unsigned int y = 0; y < rows; y++) {
				for (unsigned int x = 0; x < width; x++) {
					d.subm(p, pos);
					switch (rot_axis) {
					case 0: d[0] = 0.0f; break;
					case 1: d[1] = 0.0f; break;
					case 2: d[2] = 0.0f; break;
					}
					float f = vec3_dot(dir, d);
					int level = (int)(f * f / d.length_squared() * mass.scale);
					*q++ = v_imax(0, level) >> 8;
					p += points[1];
				}
				row += points[2];
				p = row;
			}
		}
		map_add_map_scaled_patch((unsigned char *)bitmap->surface, (const unsigned char *)lightmap->surface, levels, bitmap->x_size, bitmap->y_size, width, rows, x_orig, y_orig);
		bitmap->set_change(lightmap->x_orig, lightmap->y_orig, lightmap->x_orig + lightmap->x_size, lightmap->y_orig + lightmap->y_size);
	}
}

evalue_def_t *warn_light_e::get_evalue_root()
{
	return &evd_rot_axis;
}

const char *warn_light_e::get_classname()
{
	return "warn_light";
}

void warn_light_e::handler()
{
	float delta = server->loc_tdelta;
	light_e::handler();
	if (activate.value) {
		if (clockwise)
			field_a94 += delta * speed;
		else
			field_a94 -= delta * speed;
		float angle = fmod(field_a94, 360.0);
		field_a94 = angle;
		change++;
		switch (rot_axis) {
		case 0: {
			quat_t q;
			q.set(vec3_t(1.0f, 0.0f, 0.0f), angle);
			direction = q.get_cartes();
			break;
		}
		case 1: {
			quat_t q;
			q.set(vec3_t(0.0f, 1.0f, 0.0f), angle);
			direction = q.get_cartes();
			break;
		}
		case 2: {
			quat_t q;
			q.set(vec3_t(0.0f, 0.0f, 1.0f), angle);
			matrix_t m;
			vec3_t v(1.0f, 0.0f, 0.0f);
			q.get_matrix(&m);
			mult_vector_matrixf(&direction, &v, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			break;
		}
		}
		mass.axial.matrix.mult_vector(&direction);
	}
}

void warn_light_e::luminate(unsigned long *out, const unsigned long *in, const vec3_t *verts, const vec3_t *normals, int count, const matrix_t &matrix, const vec3_t &, light_qual_t)
{
	if (activate.value) {
		vec3_t axis[3];
		axis[0].set(1.0f, 0.0f, 0.0f);
		axis[1].set(0.0f, 1.0f, 0.0f);
		axis[2].set(0.0f, 0.0f, 1.0f);
		mult_vector_matrixf(axis, axis, &matrix, 3, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t scale;
		scale.set(1.0f / axis[0].length(), 1.0f / axis[1].length(), 1.0f / axis[2].length());
		unsigned long *colors = 0;
		unsigned long *p;
		if (!in) {
			p = out;
		} else {
			colors = (unsigned long *)_alloca(count * sizeof(unsigned long));
			p = colors;
		}
		vec3_t dir, d, color;
		quat_t q;
		matrix_t m;
		vec3_t v;
		switch (rot_axis) {
		case 0:
			q.set(vec3_t(1.0f, 0.0f, 0.0f), field_a94);
			dir = q.get_cartes();
			break;
		case 1:
			q.set(vec3_t(0.0f, 1.0f, 0.0f), field_a94);
			dir = q.get_cartes();
			break;
		case 2:
			q.set(vec3_t(0.0f, 0.0f, 1.0f), field_a94);
			v = vec3_t(1.0f, 0.0f, 0.0f);
			q.get_matrix(&m);
			mult_vector_matrixf(&dir, &v, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
			break;
		}
		mult_vector_matrixf(&dir, &dir, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		mult_vector_matrixf(&dir, &dir, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		vec3_t pos;
		pos = get_world_pos();
		mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (normals) {
			for (int i = count; i != 0; i--, normals++) {
				d.subm(pos, *verts++);
				d *= scale;
				float inv = fast_inverse(d.length_squared());
				float f = inv * mass.intensity * (1.0f / 255.0f);
				float facing = vec3_dot(d, *normals);
				float lit = -vec3_dot(dir, d);
				float k = v_max(0.0f, facing) * v_max(0.0f, lit) * f * inv;
				scale_vector(color, mass.color, k);
				*p++ = pack_light_color(color[0], color[1], color[2]) | 0xff000000;
			}
		} else {
			for (int i = count; i != 0; i--) {
				d.subm(pos, *verts++);
				d *= scale;
				float len = d.length_squared();
				float f = fast_inverse(len) * mass.intensity * (1.0f / 255.0f);
				float k = -(vec3_dot(d, dir) * fast_inverse(sqrt_rgh(len)));
				scale_vector(color, mass.color, v_max(0.0f, k) * f);
				*p++ = pack_light_color(color[0], color[1], color[2]) | 0xff000000;
			}
		}
		if (in)
			rgb_stream_add(out, colors, in, count);
	}
}

void warn_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 0);
		}
	}
}

void warn_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
	vfs_write(a1, &field_a94, 4);
	vfs_write(a1, &direction[0], 4);
	vfs_write(a1, &direction[1], 4);
	vfs_write(a1, &direction[2], 4);
}

void warn_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
	vfs_read(a1, &field_a94, 4);
	vfs_read(a1, &direction[0], 4);
	vfs_read(a1, &direction[1], 4);
	vfs_read(a1, &direction[2], 4);
}
