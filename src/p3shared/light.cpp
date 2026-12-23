// Light source: attenuation and range.
#define P3_API __declspec(dllexport)
#include <math.h>
#include "p3/p3_math.h"
#include "p3/p3_entity.h"

// Names of light_t::light_envelope. Exported name; no code of the library refers to it. That it belongs to this file and not to light_e.cpp is a guess.
extern "C" P3_API const char *light_envelope_name[] = { "omni", "spot", "sun" };

light_t::light_t()
{
	direction.reset();
	target.reset();
	color.reset();
	intensity = 0.0f;
	distance = 0.0f;
	luminance = 0.0f;
	attenuation = 0;
	bound_radius = 0.0f;
	scale = 0x10000;
	fov = 0.0f;
	attenuation = 0;
	light_envelope = 0;
	resource_idx = 0;
	cast_shadow = 0;
	enlight_object = 1;
	separate_map = 0;
	cf[1] = 0.0f;
	cf[0] = 0.0f;
	cf[2] = 1.0f;
}

void light_t::compute_bounding_sphere()
{
	if (light_envelope != 2) {
		switch (attenuation) {
		case 6:
			bound_radius = (float)pow(intensity, 0.25);
			break;
		case 5:
			bound_radius = (float)pow(10.0, intensity / 5.0f);
			break;
		case 4:
			bound_radius = intensity / 5.0f;
			break;
		case 3:
			bound_radius = intensity;
			break;
		case 2:
			bound_radius = (float)pow(intensity / 5.0f, 0.5);
			break;
		case 1:
			bound_radius = (float)pow(intensity, 0.5);
			break;
		case 0:
			bound_radius = (float)pow(intensity / 5.0f, 0.333333);
			break;
		}
	} else
		bound_radius = 1e10f;
	direction = target - r_position;
	direction.normalize();
}

float light_t::get_luminance(float dist)
{
	if (light_envelope == 2 || dist <= 1.0)
		return intensity;
	switch (attenuation) {
	case 6:
		return intensity / (dist * dist * dist * dist);
	case 5:
		return (float)(intensity / log10(dist));
	case 4:
		return intensity / dist;
	case 3:
		return (float)(intensity / (dist * log10(dist)));
	case 2:
		return intensity / (dist * dist);
	case 1:
		return (float)(intensity / (dist * dist * log10(dist)));
	case 0:
		return intensity / (dist * dist * dist);
	}
	return 1.0f;
}

float light_t::get_luminance_sq(float dist_sq)
{
	if (light_envelope != 2) {
		if (dist_sq <= 1.0)
			return intensity;
		if (attenuation == 2)
			return (float)(intensity / dist_sq);
		float dist = sqrt_rgh(dist_sq);
		switch (attenuation) {
		case 6:
			return intensity / (dist * dist * dist * dist);
		case 5:
			return intensity / log10f(dist);
		case 4:
			return intensity / dist;
		case 3:
			return intensity / (log10f(dist) * dist);
		case 1:
			return intensity / (dist * dist * log10f(dist));
		case 0:
			return intensity / (dist * dist * dist);
		}
	} else
		return intensity;
	return 1.0f;
}

float light_t::get_intensity(float dist, float lum)
{
	switch (attenuation) {
	case 6:
		return dist * dist * dist * dist * lum;
	case 5:
		return (float)(lum * log10(dist));
	case 4:
		return lum * dist;
	case 3:
		return (float)(lum * (dist * log10(dist)));
	case 2:
		return dist * dist * lum;
	case 1:
		return (float)(lum * (dist * dist * log10(dist)));
	case 0:
		return dist * dist * dist * lum;
	}
	return 1.0f;
}

float light_t::get_distance(float lum)
{
	if (attenuation != 6)
		return 1.0f;
	return (float)sqrt(sqrt(lum * intensity));
}
