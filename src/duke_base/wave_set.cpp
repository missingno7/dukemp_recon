// Sum of up to four waves that moves a strip or a grid of vertices. All names are ours.
#include "game/menu_command.h"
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

void wave_set_t::apply(float time, vec3_t *in, vec3_t *out, int n, float length)
{
	float inverse;
	double l = length;
	if ((float)l > 0)
		inverse = 1.0f / (float)l;
	else
		inverse = 0;
	for (int i = 0; i < count; i++) {
		wave_t *w = &waves[i];
		switch (w->type) {
		case WAVE_SINE: {
			float amplitude = w->amplitude;
			float inverse_length = w->inverse_length;
			float speed = w->speed;
			float t = speed * time;
			float start = (float)sin(t * -6.283f) * amplitude;
			for (int j = 0; j < n; j++) {
				float y = (float)sin((inverse_length * in[j][2] + t) * -6.283f) * amplitude;
				y -= start;
				if (in[j][2] >= 0.0f) {
					float z = in[j][2];
					float f = 1.0f - z * inverse;
					if (f > 0.0f)
						out[j][1] = f * y + in[j][1];
				} else
					out[j][1] = y + in[j][1];
			}
			break;
		}
		case WAVE_TRIANGLE: {
			float amplitude = w->amplitude;
			float inverse_length = w->inverse_length;
			float speed = w->speed;
			float t = speed * time;
			float start = triangle(t * -6.283f);
			start *= amplitude;
			for (int j = 0; j < n; j++) {
				float y = triangle((inverse_length * in[j][2] + t) * -6.283f) * amplitude;
				y -= start;
				if (in[j][2] >= 0.0f) {
					float z = in[j][2];
					float f = 1.0f - z * inverse;
					if (f > 0.0f)
						out[j][1] = f * y + in[j][1];
				} else
					out[j][1] = y + in[j][1];
			}
			break;
		}
		case WAVE_NOISE: {
			if (time >= w->next_time) {
				w->next_time = time + 0.1f;
				shift_noise(w);
			}
			float amplitude = w->amplitude;
			float inverse_length = w->inverse_length;
			float speed = w->speed;
			float t = speed * time;
			float first = w->noise[0];
			float start = first * amplitude;
			for (int j = 0; j < n; j++) {
				float pos = (float)fmod((inverse_length * in[j][2] + t) * 6.283f, 19.0);
				int k = (int)pos;
				float a = w->noise[k];
				float b;
				if (k > 0)
					b = w->noise[k - 1];
				else
					b = a;
				float y = ((float)fmod(pos, 1.0) * (b - a) + a) * amplitude;
				y -= start;
				if (in[j][2] >= 0.0f) {
					float z = in[j][2];
					float f = 1.0f - z * inverse;
					if (f > 0.0f)
						out[j][1] = f * y + in[j][1];
				} else
					out[j][1] = y + in[j][1];
			}
			break;
		}
		case WAVE_PLANE: {
			float t = w->phase + time;
			int axis = w->axis;
			int a, b;
			switch (axis) {
			case 0:
				a = 1;
				b = 2;
				break;
			case 1:
				a = 0;
				b = 2;
				break;
			default:
				a = 1;
				b = 0;
				break;
			}
			for (int j = 0; j < n; j++)
				out[j][axis] = t_sin_r((in[j][b] + in[j][a]) * w->inverse_length + t * w->speed) * w->amplitude + in[j][axis];
			break;
		}
		}
	}
}
