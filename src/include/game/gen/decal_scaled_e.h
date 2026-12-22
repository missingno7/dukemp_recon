// decal_scaled: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_SCALED_E_H
#define GAME_DECAL_SCALED_E_H
#include "game/gen/decal_wrap_e.h"

class decal_scaled_e : public decal_wrap_e {	// size 0xaf0
public:
	virtual const char *get_classname() { return "decal_scaled"; }
	virtual const char *get_default_name() { return "decal_scaled"; }
	virtual void new_at(const colldesc_t *, void *, bool);
};

#endif
