// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12A088_H
#define GAME_CLASS_12A088_H
#include "game/gen/class_12bbc0.h"

class class_12da78;

class class_12a088 : public class_12bbc0 {	// size 0xee8
public:
	class_12da78 *grenade;	// 0xee0, the grenade in flight
	bool avoid;	// 0xee4, the grenade comes back
	bool avoided;	// 0xee5
	bool fleeing;	// 0xee6
	bool fled;	// 0xee7
	static monst_anim_set_t anims;	// 0x17f6b0
	class_12a088();
	virtual ~class_12a088();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual void vf_186();
	virtual const char *vf_204() { return "ratoid_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
	virtual entity_t *vf_214() = 0;	// slot 214, spawns a grenade
	virtual void vf_215() = 0;	// slot 215
};

#endif
