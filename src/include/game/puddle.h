// Settings an explosion hands to the puddle its glopp leaves; names ours.
#ifndef GAME_PUDDLE_H
#define GAME_PUDDLE_H
#include "p3/p3_math.h"

struct puddle_setup_t {	// size 0x10
	bool used;	// 0x0
	vec3_t size;	// 0x4, the dimensions of the object that was blown up
};

#endif
