// Sum of up to four waves that moves a strip or a grid of vertices. All names are ours.
#include "game/wave_set.h"
#include <stdlib.h>
#include <math.h>

const char *classname_wave_effecter = "wave_effecter";

wave_set_t::wave_set_t()
{
	count = 0;
}

wave_set_t::~wave_set_t()
{
}

void wave_set_t::reset()
{
	count = 0;
}

void wave_set_t::add(float amplitude, float speed, float length, float phase)
{
	if (count < 4) {
		wave_t *w = &waves[count++];
		w->type = WAVE_SINE;
		w->amplitude = amplitude;
		w->speed = speed;
		w->length = length;
		w->phase = phase;
		if (length != 0.0f)
			w->inverse_length = 1.0f / length;
		else
			w->inverse_length = 0.0f;
	}
}

void wave_set_t::add_triangle(float amplitude, float speed, float length, float phase)
{
	if (count < 4) {
		wave_t *w = &waves[count++];
		w->type = WAVE_TRIANGLE;
		w->amplitude = amplitude;
		w->speed = speed;
		w->length = length;
		w->phase = phase;
		if (length != 0.0f)
			w->inverse_length = 1.0f / length;
		else
			w->inverse_length = 0.0f;
	}
}

void wave_set_t::add_plane(float amplitude, float speed, float length, int axis, float phase)
{
	if (count < 4) {
		wave_t *w = &waves[count++];
		w->type = WAVE_PLANE;
		w->amplitude = amplitude;
		w->speed = speed;
		w->length = length;
		w->axis = axis;
		w->phase = phase;
		if (length != 0.0f)
			w->inverse_length = 1.0f / length;
		else
			w->inverse_length = 0.0f;
	}
}

// Triangle wave with the period of a sine
float wave_set_t::triangle(float x)
{
	bool negative;
	float t = (float)fmod(x, 6.283f) / 6.283f;
	if (t < 0.0f) {
		t = -t;
		negative = true;
	} else
		negative = false;
	x = t * 4.0f;
	switch ((int)x) {
	case 0:
		t = x;
		break;
	case 1:
		t = 1.0f - (t - 0.25f) * 4.0f;
		break;
	case 2:
		t = (t - 0.5f) * -4.0f;
		break;
	case 3:
		t = (t - 0.75f) * 4.0f - 1.0f;
		break;
	default:
		t = 0.0f;
		break;
	}
	if (negative)
		t = -t;
	return t;
}

void wave_set_t::shift_noise(wave_t *w)
{
	for (int i = 0; i < 19; i++)
		w->noise[i] = w->noise[i + 1];
	w->noise[19] = (float)fmod((rand() % 101 - 50) * 0.01f + w->noise[19], 1.0);
}

// The waves of a strip run along the z axis; the first vertex stays where it is and with a length they fade out towards the end.
