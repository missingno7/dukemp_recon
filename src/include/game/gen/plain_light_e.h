// plain_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAIN_LIGHT_E_H
#define GAME_PLAIN_LIGHT_E_H
#include "game/game.h"

class plain_light_e : public light_e {	// size 0xa80
public:
	plain_light_e();
	virtual const char *get_classname() { return "plain_light"; }
};

#endif
