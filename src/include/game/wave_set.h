// Sum of up to four waves that moves a strip or a grid of vertices (0xcda10..0xce090 of duke_base). All names are ours.
#ifndef GAME_WAVE_SET_H
#define GAME_WAVE_SET_H
#include "game/game.h"

extern const char *classname_wave_effecter;	// "wave_effecter", PROVEN by the string: the only original name of the class

enum wave_type_t {
	WAVE_SINE,
	WAVE_TRIANGLE,
	WAVE_NOISE,
	WAVE_PLANE
};

struct wave_t {	// size 0x70
	int type;	// 0x0, wave_type_t
	float amplitude;	// 0x4
	float speed;	// 0x8
	float length;	// 0xc
	float inverse_length;	// 0x10
	float phase;	// 0x14, used by plane waves only
	float noise[20];	// 0x18, moves by one entry every 0.1 s
	float next_time;	// 0x68, of the noise
	int axis;	// 0x6c, that a plane wave moves
};

class wave_set_t {	// size 0x1c8
public:
	wave_t waves[4];	// 0x4
	int count;	// 0x1c4
	wave_set_t();	// 0xcda10
	virtual ~wave_set_t();	// 0xcda50
	virtual const char *get_classname() { return classname_wave_effecter; }	// 0xce090
	void reset();	// 0xcda60
	void add(float amplitude, float speed, float length, float phase);	// 0xcda70
	void add_triangle(float amplitude, float speed, float length, float phase);	// 0xcdae0
	void add_plane(float amplitude, float speed, float length, int axis, float phase);	// 0xcdb50
	float triangle(float x);	// 0xcdbc0
	void shift_noise(wave_t *w);	// 0xcdc70
	void apply(float time, vec3_t *in, vec3_t *out, int n, float length);	// 0xcdcc0
};

#endif
