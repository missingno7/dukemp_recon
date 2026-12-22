// spawner_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPAWNER_ENTITY_E_H
#define GAME_SPAWNER_ENTITY_E_H
#include "game/game.h"

extern const char *classname_spawner_entity;

class spawner_entity_e : public object_e {	// size 0xaec
public:
	char *spawnscript;	// 0xa14
	int spawnscript_count;	// 0xa18
	char *monst_spawnscr;	// 0xa1c
	int monst_spawnscr_count;	// 0xa20
	vec3_t spawn_dir;	// 0xa24
	vec3_t spawn_dest;	// 0xa30
	int spawn_type;	// 0xa3c
	float spawn_speed;	// 0xa40
	bool spawn_on_start;	// 0xa44
	bool teleport;	// 0xa45
	float field_a48;	// 0xa48
	float field_a4c;	// 0xa4c
	int field_a50;	// 0xa50
	pin_t active;	// 0xa54
	int field_abc;	// 0xabc
	int field_ac0;	// 0xac0
	int field_ac4;	// 0xac4
	int field_ac8;	// 0xac8
	int field_acc;	// 0xacc
	int field_ad0;	// 0xad0
	char unk_ad4[8];
	int field_adc;	// 0xadc
	int field_ae0;	// 0xae0
	int field_ae4;	// 0xae4
	int field_ae8;	// 0xae8
	spawner_entity_e();
	virtual ~spawner_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_monst_spawnscr; }
	virtual const char *get_classname() { return classname_spawner_entity; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_spawner_entity; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void net_recv_update(bool);
	virtual void vf_94();	// slot 94
	void sub_b5f70();
	static evalue_def_t evd_spawn_dir, evd_spawn_dest, evd_spawn_type, evd_spawn_speed, evd_spawn_on_start, evd_teleport, evd_spawnscript, evd_monst_spawnscr;
	static evalue_def_t *last_evalue_def() { return &evd_monst_spawnscr; }
};

#endif
