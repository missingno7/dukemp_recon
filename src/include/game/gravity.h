// The value of g_gravity, read again when it is older than a second. Each file that uses it has its own copy of the variables. Names ours.
#ifndef GAME_GRAVITY_H
#define GAME_GRAVITY_H
#include <stdlib.h>
#include "game/api.h"
#include "p3/p3_defs.h"

static inline float cvar_gravity(double time)
{
	static cvar_t *gravity_cvar = 0;
	static float gravity_cvar_value = 0.0f;
	static float gravity_cvar_time = -1.1f;	// behind the pointer of the class name in 0x15e7b0, 0x15e8b8, 0x15e94c: a variable of the function
	if (!gravity_cvar)
		gravity_cvar = cvar_get("g_gravity");
	if (time - gravity_cvar_time > 1.0)
		gravity_cvar_value = (float)atof(gravity_cvar->get_value());
	return gravity_cvar_value;
}

#endif
