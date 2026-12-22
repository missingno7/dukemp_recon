// actor_groundfire: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_GROUNDFIRE_E_H
#define GAME_ACTOR_GROUNDFIRE_E_H
#include "game/gen/actor_mover_e.h"

extern const char *classname_actor_groundfire;

class actor_groundfire_e : public actor_mover_e {	// size 0x14dc
public:
	c_item_t *field_b1c;	// 0xb1c
	char unk_b20[2192];
	float field_13b0;	// 0x13b0
	float field_13b4;	// 0x13b4
	float field_13b8;	// 0x13b8
	float field_13bc;	// 0x13bc
	float field_13c0;	// 0x13c0
	float field_13c4;	// 0x13c4
	float field_13c8;	// 0x13c8
	int field_13cc;	// 0x13cc
	float field_13d0;	// 0x13d0
	float field_13d4;	// 0x13d4
	float field_13d8;	// 0x13d8
	float field_13dc;	// 0x13dc
	int field_13e0;	// 0x13e0
	float field_13e4;	// 0x13e4
	float field_13e8;	// 0x13e8
	int field_13ec;	// 0x13ec
	float field_13f0;	// 0x13f0
	float field_13f4;	// 0x13f4
	int field_13f8;	// 0x13f8
	float field_13fc;	// 0x13fc
	float field_1400;	// 0x1400
	int field_1404;	// 0x1404
	float field_1408;	// 0x1408
	float field_140c;	// 0x140c
	int field_1410;	// 0x1410
	float field_1414;	// 0x1414
	float field_1418;	// 0x1418
	int field_141c;	// 0x141c
	char unk_1420[72];
	int field_1468;	// 0x1468
	int field_146c;	// 0x146c
	float field_1470;	// 0x1470
	int field_1474;	// 0x1474
	int field_1478;	// 0x1478
	float field_147c;	// 0x147c
	float field_1480;	// 0x1480
	int field_1484;	// 0x1484
	float field_1488;	// 0x1488
	float field_148c;	// 0x148c
	int field_1490;	// 0x1490
	float field_1494;	// 0x1494
	int field_1498;	// 0x1498
	int field_149c;	// 0x149c
	int field_14a0;	// 0x14a0
	int field_14a4;	// 0x14a4
	int field_14a8;	// 0x14a8
	int field_14ac;	// 0x14ac
	c_item_t *field_14b0;	// 0x14b0
	int field_14b4;	// 0x14b4
	int field_14b8;	// 0x14b8
	int field_14bc;	// 0x14bc
	float field_14c0;	// 0x14c0
	char unk_14c4[8];
	float field_14cc;	// 0x14cc
	char unk_14d0[9];
	bool field_14d9;	// 0x14d9
	actor_groundfire_e();
	virtual ~actor_groundfire_e();
	virtual const char *get_classname() { return classname_actor_groundfire; }
	virtual const char *get_default_name() { return classname_actor_groundfire; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_131();	// slot 131
	void sub_6c360();
	void sub_6c990(const vec3_t *a1);
};

#endif
