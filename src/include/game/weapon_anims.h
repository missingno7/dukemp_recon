// Animations of a weapon on the model of its owner: every file of a weapon has one static object. Names ours.
#ifndef GAME_WEAPON_ANIMS_H
#define GAME_WEAPON_ANIMS_H
#include "game/weapon_states.h"
#include "game/anim_set.h"

class weapon_anim_set_t : public anim_set_t {	// size 0x20
public:
	virtual int find_id(const char *name)
	{
		for (int i = 0; i < 7; i++) {
			if (stricmp(name, weapon_state_names[i]) == 0)
				return i;
		}
		return -1;
	}
};

#endif
