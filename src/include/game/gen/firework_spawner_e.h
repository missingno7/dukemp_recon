// firework_spawner: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FIREWORK_SPAWNER_E_H
#define GAME_FIREWORK_SPAWNER_E_H
#include "game/gen/spawner_entity_e.h"

extern const char *classname_firework_spawner;

class firework_spawner_e : public spawner_entity_e {	// size 0xb04
public:
	int order_index;	// 0xaec
	float last_time;	// 0xaf0
	bool enabled;	// 0xaf4
	float speed;	// 0xaf8
	char order[5];	// 0xafc
	firework_spawner_e();
	virtual ~firework_spawner_e();
	virtual const char *get_classname() { return classname_firework_spawner; }
	virtual const char *get_default_name() { return classname_firework_spawner; }
	virtual void handler();
	virtual void init();
	void fire();	// 0xd1f40
	virtual evalue_def_t *get_evalue_root() { return &evd_order; }
	static evalue_def_t evd_speed, evd_order;
	static evalue_def_t *last_evalue_def() { return &evd_order; }
};

#endif
