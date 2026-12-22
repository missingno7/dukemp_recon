// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/fog_area_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_frequency = 4.0f;
static const float def_amplitude = 0.05f;
static const float def_density = 1.0f;
static const float def_max_fog = 1.0f;
static vec4_t def_color(128.0f, 128.0f, 128.0f, 0.0f);

evalue_def_t fog_area_e::evd_color = { &area_e::evd_resource, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(fog_area_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t fog_area_e::evd_frequency = { &fog_area_e::evd_color, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_amplitude = { &fog_area_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_density = { &fog_area_e::evd_amplitude, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, density), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_max_fog = { &fog_area_e::evd_density, "max_fog", 0, &def_max_fog, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, max_fog), -1, -1, 0, ME_REAL, 0 };

void fog_area_e::draw(const vec3_t &a1)
{
}

void fog_area_e::init()
{
	object_e::init();
}

float fog_area_e::inside_dist(const vec3_t &a1, const vec3_t &a2)
{
	if (field_a94) {
		return area_dist(field_a94, a1, a2);
	} else {
		return 0.0f;
	}
}

unsigned long fog_area_e::inside_color(float a1)
{
	return field_a8c;
}

float fog_area_e::inside_intensity(float a1)
{
	if (0.0f > (a1 * field_ac8)) {
		return 0.0f;
	} else {
		return (a1 * field_ac8);
	}
}

void fog_area_e::transform(matrix_t *a1)
{
	if (field_a94) {
		area_transform(field_a94, a1);
	}
}
