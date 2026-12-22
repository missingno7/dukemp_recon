// Records and helper classes of the game module that are not entities. The class sprite_t is named after the engine symbols;
// all other names and every member name are ours.
#ifndef GAME_GAME_TYPES_H
#define GAME_GAME_TYPES_H
#include "game/game.h"

class sprite_t {	// size 0x2c
public:
	vec3_t pos;	// 0x0
	unsigned long color;	// 0xc
	float size;	// 0x10
	int unk_14;	// 0x14
	vec2_t uv0;	// 0x18
	vec2_t uv1;	// 0x20
	int unk_28;	// 0x28
};

class trail_t {	// size 0x394; member function 0xc9550
public:
	int unk_0;	// 0x0
	bool active;	// 0x4
	vec3_t start;	// 0x8
	vec3_t end;	// 0x14
	char unk_20[884];
	void sub_c9550(entity_proc_t *a1);
};

// Description of a pickup: the record that the virtual function 143 of class_132820 returns.
struct pickup_desc_t {
	char unk_0[33];
	char model[64];	// 0x21
	char skin[64];	// 0x61
	char animation[64];	// 0xa1
};

// The strongest input of every interval of 1/320 s, for the last 32 intervals. Filled by 0x8ae80.
class input_history_t {
public:
	char unk_0[136];
	float history[32];	// 0x88
	float last_time;	// 0x108
	int index;	// 0x10c
	float peak;	// 0x110
	void add(entity_t *owner, float value);
};

#endif
