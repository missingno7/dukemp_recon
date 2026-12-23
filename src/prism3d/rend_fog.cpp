// Fog and light lists of a frame (0x1da70-0x1ddaf). A source file of its own: its variables stand behind the strings of rend_cache.cpp and
// its .bss (0x9c850-0xa0863) behind that of rend_cache.cpp (0x9c834-0x9c84f). File name and all names but the exported functions: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"
#include "p3/p3_entities.h"

extern cvar_t r_stats;  // rend_if.cpp
void cache_reset();     // rend_cache.cpp

static fog_mode_t fog_on;
static float fog_value;
static unsigned long fog_color = 0xffffffff;

#define MAX_LIGHTS 1024

static light_e *static_light_table[MAX_LIGHTS];
static light_e *lights[MAX_LIGHTS];
static light_e *light_set[MAX_LIGHTS];
static float lum[MAX_LIGHTS];
int static_lights_count;
int num_dynamic_lights;
int light_set_count;

P3_EXPORT void rend_get_fog_area(fog_mode_t *mode, float *value, unsigned long *color)
{
	*color = fog_color;
	*mode = fog_on;
	*value = fog_value;
}

P3_EXPORT void rend_register_fog_area(fog_mode_t mode, float value, unsigned long color)
{
	fog_color = color;
	fog_on = mode;
	fog_value = value;
}

P3_EXPORT void rend_register_light(light_e *light, uchar_or_bool is_static)
{
	if (!is_static)
		lights[num_dynamic_lights++] = light;
	else {
		v_assert(static_lights_count < MAX_LIGHTS);
		static_light_table[static_lights_count++] = light;
	}
}

// The brightest lights at a place; those already chosen in this frame go behind the others.
P3_EXPORT int rend_get_light_set(const vec3_t &pos, float radius, light_e ***set, int count, uchar_or_bool is_static)
{
	light_e **list;
	int i, j, n;

	if (is_static) {
		n = static_lights_count;
		list = static_light_table;
	} else {
		n = num_dynamic_lights;
		list = lights;
	}
	if (!n)
		return 0;
	light_set_count = 0;
	for (i = 0; i < n; i++) {
		light_e *light = list[i];
		vec3_t p = light->get_world_pos();
		float dist = vec3_dist_squared(p, pos);
		float r = light->mass.bound_radius + radius;
		if ((double)dist < r * r)
			lum[i] = light->mass.get_luminance_sq(dist);
		else
			lum[i] = 0.0f;
	}
	for (i = 0; i < count; i++) {
		for (j = 0; j < n; j++)
			if (lum[j] != 0.0f)
				break;
		if (j >= n)
			break;
		float best = lum[j];
		light_e *light = list[j];
		int k = j;
		for (j++; j < n; j++) {
			if (lum[j] > best) {
				k = j;
				best = lum[j];
				light = list[j];
			}
		}
		n--;
		list[k] = list[n];
		lum[k] = lum[n];
		light_set[light_set_count++] = light;
	}
	if (light_set_count) {
		memcpy(&list[n], light_set, light_set_count * sizeof(light_e *));
		*set = light_set;
	} else
		*set = 0;
	return light_set_count;
}

void rend_frame_stats()
{
	const r_stats_t *s = rend_get_stats();

	if (*r_stats.value != '0')
		verbose("bc: %d  tc: %d  mc: %d (%d)", s->bc, s->tc, s->mc, s->mcs);
}

P3_EXPORT void rend_cache_flush()
{
	rend_flush_pools();
	cache_reset();
}

P3_EXPORT void rend_props_flush()
{
	fog_color = 0xffffffff;
	fog_on = FOG_NONE;
	fog_value = 0.0f;
	static_lights_count = 0;
	num_dynamic_lights = 0;
	light_set_count = 0;
}
