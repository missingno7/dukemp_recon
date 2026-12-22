// Sum of up to four waves that moves a strip or a grid of vertices (0xcda10..0xce090 of duke_base). All names are ours.
#ifndef GAME_WAVE_SET_H
#define GAME_WAVE_SET_H
#include "game/game.h"

struct wave_t {	// size 0x70
	int type;	// 0x0
	float amplitude;	// 0x4
	float speed;	// 0x8
	float length;	// 0xc
	float inverse_length;	// 0x10
	int axis;	// 0x14
	float noise[20];	// 0x18, moves by one entry every call
	int unk_68;	// 0x68
	float field_6c;	// 0x6c
};

class wave_set_t {	// size 0x1c8
public:
	wave_t waves[4];	// 0x4
	int count;	// 0x1c4
	wave_set_t();	// 0xcda10
	virtual ~wave_set_t();	// 0xcda50
	void add(float amplitude, float speed, float length, int axis);	// 0xcda70
	void add_noise(float amplitude, float speed, float length, float a4, int axis);	// 0xcdb50
	void apply(float time, vec3_t *out, vec3_t *in, int count, float length);	// 0xcdcc0
};

#endif
