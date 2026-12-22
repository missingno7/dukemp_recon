// decal: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_E_1469E8_H
#define GAME_DECAL_E_1469E8_H
#include "game/gen/decal_wrap_e.h"

class decal_e_1469e8 : public decal_wrap_e {	// size 0xaf0
public:
	virtual const char *get_classname() { return "decal"; }
	virtual const char *get_default_name() { return "decal"; }
	virtual void new_at(const colldesc_t *, void *, bool);
};

#endif
