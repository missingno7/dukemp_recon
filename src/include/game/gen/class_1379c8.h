// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_1379C8_H
#define GAME_CLASS_1379C8_H
#include "game/game.h"

class actor_player_e;

class class_1379c8 : public area_e {	// size 0xaf4
public:
	bool area_start_active;	// 0xa88
	pin_t area_active;	// 0xa8c
	class_1379c8();
	virtual ~class_1379c8();
	virtual evalue_def_t *get_evalue_root() { return &evd_area_start_active; }
	virtual void pre_init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual bool vf_110(entity_t *entity);	// slot 110
	virtual void vf_111(actor_player_e *player) {}	// slot 111
	static evalue_def_t evd_area_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_area_start_active; }
};

#endif
