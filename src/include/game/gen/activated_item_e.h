// activated_item: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTIVATED_ITEM_E_H
#define GAME_ACTIVATED_ITEM_E_H
#include "game/gen/model_e.h"

extern const char *classname_activated_item;

class activated_item_e : public model_e {	// size 0xda0
public:
	skmod_anim_data_t *field_d58;	// 0xd58
	bool field_d5c;	// 0xd5c
	char activate_animation[64];	// 0xd5d
	bool activate_once;	// 0xd9d
	activated_item_e();
	virtual ~activated_item_e();
	virtual const char *get_classname() { return classname_activated_item; }
	virtual const char *get_default_name() { return classname_activated_item; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_129(entity_t *user);	// slot 129
	virtual evalue_def_t *get_evalue_root() { return &evd_activate_animation; }
	static evalue_def_t evd_activate_once, evd_activate_animation;
	static evalue_def_t *last_evalue_def() { return &evd_activate_animation; }
};

#endif
