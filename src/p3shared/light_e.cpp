// Light entity: lens flare and lighting of vertices.
#define P3_API __declspec(dllexport)
#include <math.h>
#include <string.h>
#include <malloc.h>
#include "p3/light_e.h"
#include "p3/p3_image.h"
#include "p3/p3_process.h"
#include "p3/p3_render.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/if_phys.h"
#include "p3/if_rend.h"
#include "p3/p3_color.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>


class sprite_t {  // size 0x2c
public:
	vec3_t pos;           // 0x0
	unsigned long color;  // 0xc
	float size;           // 0x10
	float rotation;       // 0x14
	vec2_t uv0;           // 0x18
	vec2_t uv1;           // 0x20
	sprite_t *next;       // 0x28
};

static const vec3_t def_position(0.0f, 0.0f, 0.0f);
static const bool def_lens_flare = false;
static const float def_flare_size = 0.5f;
static const float def_flare_brightness = 1.0f;
static const float def_flare_attenuation = 1.0f;
static const vec3_t def_target(0.0f, 0.0f, 0.0f);
static const vec3_t def_color(255.0f, 255.0f, 255.0f);
static const float def_fov = 0.0f;
static const int def_attenuation = 2;
static const int def_resource = -1;
static const float def_intensity = 0.0f;
static const float def_luminance = 255.0f;
static const float def_distance = 100.0f;
static const int def_light_envelope = 0;
static const bool def_cast_shadow = false;
static const bool def_enlight_object = true;
static const bool def_separate_map = false;

evalue_def_t light_e::evd_position = {
	object_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x8, sizeof(vec3_t), -1, offsetof(light_e, mass.r_position), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t light_e::evd_lens_flare = {
	&evd_position, "lens_flare", 0, &def_lens_flare, ET_BOOL, 0, sizeof(bool), -1, offsetof(light_e, flare_use), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t light_e::evd_flare_name = {
	&evd_lens_flare, "flare_name", 0, "", ET_SHADER, 0, sizeof(((light_e *)0)->flare_name), -1, offsetof(light_e, flare_name), -1, -1, NULL,
	ME_STRING, NULL
};

evalue_def_t light_e::evd_flare_size = {
	&evd_flare_name, "flare_size", 0, &def_flare_size, ET_REAL, 0, sizeof(float), -1, offsetof(light_e, flare_size), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_flare_brightness = {
	&evd_flare_size, "flare_brightness", 0, &def_flare_brightness, ET_REAL, 0, sizeof(float), -1, offsetof(light_e, flare_brightness), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_flare_attenuation = {
	&evd_flare_brightness, "flare_attenuation", 0, &def_flare_attenuation, ET_REAL, 0, sizeof(float), -1, offsetof(light_e, flare_attenuation), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_target = {
	&evd_flare_attenuation, "target", 0, &def_target, ET_POINT, 0x28, sizeof(vec3_t), -1, offsetof(light_e, mass.target), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t light_e::evd_color = {
	&evd_target, "color", 0, &def_color, ET_POINT, 0x8, sizeof(vec3_t), -1, offsetof(light_e, mass.color), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t light_e::evd_fov = {
	&evd_color, "fov", 0, &def_fov, ET_REAL, 0x8, sizeof(float), -1, offsetof(light_e, mass.fov), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_attenuation = {
	&evd_fov, "attenuation", 0, &def_attenuation, ET_INT, 0x8, sizeof(int), -1, offsetof(light_e, mass.attenuation), -1, -1, NULL,
	ME_INT, NULL
};

evalue_def_t light_e::evd_resource = {
	&evd_attenuation, "resource", 0, &def_resource, ET_INT, 0x8, sizeof(int), -1, offsetof(light_e, mass.resource_idx), -1, -1, NULL,
	ME_INT, NULL
};

evalue_def_t light_e::evd_intensity = {
	&evd_resource, "intensity", 0, &def_intensity, ET_REAL, 0x1, sizeof(float), -1, offsetof(light_e, mass.intensity), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_luminance = {
	&evd_intensity, "luminance", 0, &def_luminance, ET_REAL, 0x8, sizeof(float), -1, offsetof(light_e, mass.luminance), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_distance = {
	&evd_luminance, "distance", 0, &def_distance, ET_REAL, 0x18, sizeof(float), -1, offsetof(light_e, mass.distance), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t light_e::evd_light_envelope = {
	&evd_distance, "light_envelope", 0, &def_light_envelope, ET_INT, 0x8, sizeof(int), -1, offsetof(light_e, mass.light_envelope), -1, -1, NULL,
	ME_INT, NULL
};

evalue_def_t light_e::evd_cast_shadow = {
	&evd_light_envelope, "cast_shadow", 0, &def_cast_shadow, ET_BOOL, 0, sizeof(bool), -1, offsetof(light_e, mass.cast_shadow), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t light_e::evd_enlight_object = {
	&evd_cast_shadow, "enlight_object", 0, &def_enlight_object, ET_BOOL, 0, sizeof(bool), -1, offsetof(light_e, mass.enlight_object), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t light_e::evd_separate_map = {
	&evd_enlight_object, "separate_map", 0, &def_separate_map, ET_BOOL, 0, sizeof(bool), -1, offsetof(light_e, mass.separate_map), -1, -1, NULL,
	ME_BOOL, NULL
};

light_e::light_e()
{
	flare_use = 0;
	flare_name[0] = 0;
	flare_size = def_flare_size;
	flare_brightness = def_flare_brightness;
	flare_attenuation = def_flare_attenuation;
	flare_shader = 0;
	mass.resource_idx = def_resource;
	mass.distance = def_distance;
	mass.luminance = def_luminance;
	mass.attenuation = def_attenuation;
	mass.color = def_color;
	flare_alpha = 0.0f;
	flare_ramp = 0.0f;
	change = 0;
	evd_intensity.type_flags |= 1;
	mass.separate_map = def_separate_map;
	mass.enlight_object = def_enlight_object;
	mass.cast_shadow = def_cast_shadow;
	mass.physics = 0;
	mass.scale = 0xffff;
	type |= 0x40;
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.accept_superset(1, 0, true);
	mass.stop_matcher.deny_ptr(this);
	have_pre_draw = 1;
	flare_power = 1.0f;
}

evalue_def_t *light_e::get_evalue_root()
{
	return &evd_separate_map;
}

void light_e::destroy()
{
	if (flare_shader)
		ci_dec_refs(flare_shader);
}

void light_e::handler()
{
	object_e::handler();
}

void light_e::physics()
{
}

void light_e::update(r_proto_t *const proto, hbmp_t *dst, hbmp_t *src, const matrix_t &)
{
	for (unsigned int i = 0; i < proto->packet_count; i++) {
		if ((proto->packet[i]->flags & 8) && src) {
			if (mass.scale < 0xffff) {
				if (mass.scale > 0)
					map_add_scaled_patch((unsigned char *)dst->surface, (unsigned char *)src->surface, dst->x_size, dst->y_size, src->x_size, src->y_size,
						src->x_offset, src->y_offset, mass.scale >> 8);
			dst->set_change(src->x_offset, src->y_offset, src->x_offset + src->x_size, src->y_offset + src->y_size);
			} else {
				map_add_patch((unsigned char *)dst->surface, (unsigned char *)src->surface, dst->x_size, dst->y_size, src->x_size, src->y_size,
					src->x_offset, src->y_offset);
			dst->set_change(src->x_offset, src->y_offset, src->x_offset + src->x_size, src->y_offset + src->y_size);
			}
			return;
		}
	}
}

void light_e::init()
{
	object_e::init();
	mass.intensity = mass.get_intensity(mass.distance, mass.luminance);
	mass.compute_bounding_sphere();
	mass.physics = 0;
	if (flare_use) {
		if (!strcmp(flare_name, "") || !(flare_shader = mm_precache(flare_name)))
			flare_use = 0;
	}
}

void light_e::pre_draw()
{
	vec3_t pos = get_world_pos();
	if (rend_sphere_visible(pos, mass.bound_radius))
		rend_register_light(this, 0);
}

void light_e::draw(const vec3_t &)
{
	if (!flare_use)
		return;
	if (!rend_sphere_visible(mass.r_position, 0.0f))
		return;
	vec3_t pos = get_world_pos();
	vec3_t camera;
	rend_get_camera(&camera);
	vec3_t hit;
	if (!phys_ray_collide(server, camera, pos, &hit, &mass.stop_matcher, 0)) {
		float dist = vec3_dist_squared(pos, camera);
		flare_ramp = 1.0f - dist * (dist * flare_attenuation) * 1e-11f;
		if (flare_ramp < 0.0f)
			return;
		if (flare_ramp > 1.0f)
			flare_ramp = 1.0f;
	} else
		flare_ramp -= (float)((vprocess_t *)server)->loc_tdelta * 5.0f;
	if (flare_ramp > 0.0f) {
		float bright = flare_power * flare_ramp;
		sprite_t sprite;
		sprite.color = rgb_pack(mass.color[0] * bright, mass.color[1] * bright, mass.color[2] * bright) | 0xff000000;
		sprite.pos = pos;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		sprite.size = 1.0f;
		sprite.rotation = 0.0f;
		rend_sprite(flare_shader, vec3_t(0.0f, 0.0f, 0.0f), 255.0f, 1, &sprite, flare_size, flare_size, 0, -1.0f);
	}
}

static float falloff(float value, float dist, float at, int attenuation)
{
	switch (attenuation) {
	case 0:
		return value * dist * dist * dist / (at * at * at);
	case 1:
		return value * logf(dist) * dist * dist / (logf(at) * at * at);
	case 2:
		return value * dist * dist / (at * at);
	case 3:
		return value * logf(dist) * dist / (logf(at) * at);
	case 4:
		return (value * dist) / at;
	case 5:
		return (float)(value * log(dist) / log(at));
	case 6:
		return value * dist * dist * dist * dist / (at * at * at * at);
	}
	return -1.0f;
}

// Distance at which the light has the given luminance, found by bisection.
static float falloff_distance(float luminance, float level, float distance, int attenuation)
{
	float tolerance = level * 0.001f;
	float low = 0.1f;
	float high = 20000.0f;
	int n = 500;
	float at;
	do {
		at = (high + low) * 0.5f;
		float l = falloff(luminance, distance, at, attenuation);
		if (l < level)
			high = at;
		if (l > level)
			low = at;
		if (fabs(l - level) < tolerance)
			return at;
		if (at > 15000.0f)
			return 14999.0f;
	} while (n-- >= 1);
	if (at > 5000.0f)
		at = 5000.0f;
	return at;
}

inline float minimum(const float &a, const float &b)
{
	return a < b ? a : b;
}

// First step of the approximation of 1 / x.
inline float fast_recip(float x)
{
	int i = 0x7f000000 - *(int *)&x;
	float y = *(float *)&i;
	return (2.0f - y * x) * y;
}

// Does not match yet (0x14c70, 4 bytes: docs/idioms.md, "Lane T4"). It stands here because the copies of rgb_pack and rgb_clamp (0x15880, 0x158c0) come from it.
void light_e::luminate(unsigned long *dst, const unsigned long *add, const vec3_t *points, const vec3_t *normals, int count, const matrix_t &world,
	const vec3_t &center, light_qual_t quality)
{
	unsigned long *buffer = NULL;
	vec3_t axis[3];
	axis[0].set(1.0f, 0.0f, 0.0f);
	axis[1].set(0.0f, 1.0f, 0.0f);
	axis[2].set(0.0f, 0.0f, 1.0f);
	vec3_t d, c;
	float len_x, len_y, len_z;
	mult_vector_matrix(axis, axis, &world, 3, sizeof(vec3_t), sizeof(vec3_t));
	vec3_mag_rgh(&len_x, axis[0]);
	vec3_mag_rgh(&len_y, axis[1]);
	vec3_mag_rgh(&len_z, axis[2]);
	vec3_t scale(recip_rgh(len_x), recip_rgh(len_y), recip_rgh(len_z));
	unsigned long *out;
	if (!add)
		out = dst;
	else
		out = buffer = (unsigned long *)alloca(count * sizeof(unsigned long));
	vec3_t pos;
	pos = get_world_pos();
	mult_point_matrixf(&pos, &pos, &world, 1, sizeof(vec3_t), sizeof(vec3_t));
	vec3_t color = mass.color * (mass.scale * (1.0f / 65535.0f));
	if (!normals)
		quality = LQ_MESH_CENTER;
	float bright = 1.0f;
	if (mass.light_envelope == 1) {
		vec3_t dir = -mass.direction;
		vec3_t v;
		v.subm(pos, center);
		v *= scale;
		v.normalize();
		bright = v ^ dir;
		if (bright < cos(DEG2RAD(mass.fov * 0.5f)) * 0.92f)
			bright = 0.0f;
		bright = bright * bright * bright * bright * bright * bright;
	}
	vec3_t rgb;
	rgb.mulm(color, 1.0f / 255.0f);
	rgb.mul(bright);
	float limit = minimum(255.0f / rgb[2], minimum(255.0f / rgb[0], 255.0f / rgb[1]));
	int i;
	float r, l, dot;
	switch (quality) {
	case LQ_VERTEX_EXACT:
		if (compare_vpoint(scale, vec3_t(1.0f, 1.0f, 1.0f), 0.01f)) {
			for (i = count; i; i--, out++, normals++) {
				d.subm(pos, *points++);
				dot = vec3_dot(d, *normals);
				if (dot > 0.0f) {
					r = recip_rgh(d.length_squared());
					l = r;
					l *= mass.intensity;
					l *= sqrt_rgh(r) * dot;
					c.mulm(rgb, l);
					if (l < limit)
						*out = rgb_pack(c[0], c[1], c[2]) | 0xff000000;
					else
						*out = rgba_clamp(c[0], c[1], c[2]);
				} else
					*out = 0xff000000;
			}
		} else {
			for (i = count; i; i--, out++, normals++) {
				d.subm(pos, *points++);
				d *= scale;
				dot = vec3_dot(d, *normals);
				if (dot > 0.0f) {
					r = recip_rgh(d.length_squared());
					l = r;
					l *= mass.intensity;
					l *= sqrt_rgh(r) * dot;
					c.mulm(rgb, l);
					if (l < limit)
						*out = rgb_pack(c[0], c[1], c[2]) | 0xff000000;
					else
						*out = rgba_clamp(c[0], c[1], c[2]);
				} else
					*out = 0xff000000;
			}
		}
		break;
	case LQ_VERTEX_APPROX: {
		d.subm(pos, center);
		d *= scale;
		r = recip_acc(d.length_squared());
		l = r;
		l *= mass.intensity;
		l *= sqrt_rgh(r);
		rgb.mul(l);
		limit = limit / l;
		for (i = count; i; i--, out++, normals++) {
			dot = vec3_dot(d, *normals);
			if (dot > 0.0f) {
				c.mulm(rgb, dot);
				if (dot < limit)
					*out = rgb_pack(c[0], c[1], c[2]) | 0xff000000;
				else
					*out = rgba_clamp(c[0], c[1], c[2]);
			} else
				*out = 0xff000000;
		}
		break;
	}
	case LQ_MESH_CENTER:
		for (i = count; i; i--, out++) {
			d.subm(pos, *points++);
			d *= scale;
			l = fast_recip(d.length_squared()) * mass.intensity;
			c.mulm(rgb, l);
			if (l < limit)
				*out = rgb_pack(c[0], c[1], c[2]) | 0xff000000;
			else
				*out = rgba_clamp(c[0], c[1], c[2]);
		}
		break;
	}
	if (add)
		rgb_stream_add(dst, buffer, add, count);
}

int light_e::edit_draw(edit_draw_command_t *command, vec3_t *points, edit_draw_state_t state, const vec3_t &)
{
	if (state != DSE_SELECTED && state != DSE_GHOST)
		return 0;
	if (state == DSE_GHOST) {
		command->offset = 0;
		command->color = 0;
	} else {
		command->offset = 0;
		command->color = 0xff808080;
	}
	command->type = DTE_CIRCLE;
	command->count = 2;
	points[0] = mass.r_position;
	points[2] = mass.r_position;
	points[1][0] = falloff_distance(mass.luminance, 229.5f, mass.distance, mass.attenuation);
	points[3][0] = falloff_distance(mass.luminance, 25.5f, mass.distance, mass.attenuation);
	return 1;
}

void light_e::edit_set_initial(evalue_def_t *def, int)
{
	if (!stricmp(def->name, "target"))
		mass.target = mass.r_position - vec3_t(0.0f, 100.0f, 0.0f);
}

bool light_e::edit_evalue_valid(evalue_def_t *def)
{
	if (!strcmp(def->name, "target") && mass.light_envelope == 0)
		return false;
	return true;
}
