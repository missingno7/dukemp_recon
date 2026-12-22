// plainsound: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAINSOUND_E_145D18_H
#define GAME_PLAINSOUND_E_145D18_H
#include "game/game.h"

class plainsound_e_145d18 : public sound_e {	// size 0xaec
public:
	plainsound_e_145d18();
	virtual const char *get_classname() { return "plainsound"; }
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
};

#endif
