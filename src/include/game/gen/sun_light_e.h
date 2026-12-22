// sun_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SUN_LIGHT_E_H
#define GAME_SUN_LIGHT_E_H
#include "game/game.h"

class sun_light_e : public light_e {	// size 0xa80
public:
	sun_light_e();
	virtual const char *get_classname() { return "sun_light"; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return "sun"; }
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void luminate(unsigned long *, const unsigned long *, const vec3_t *, const vec3_t *, int, const matrix_t &, const vec3_t &, light_qual_t);
};

#endif
