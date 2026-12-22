// Animations of a kind of actor, read from a .def file: a static object that all actors of the kind share. Layout from 0xc53f0..0xc5990
// of duke_base; all names are ours.
#ifndef GAME_ANIM_SET_H
#define GAME_ANIM_SET_H
#include "game/game.h"

struct anim_desc_t {	// size 0xa8
	skmod_anim_data_t *anim;	// 0x0
	float priority;	// 0x4
	float speed;	// 0x8
	float field_c;	// 0xc, parameter 4 of the animation
	float field_10;	// 0x10, parameter 5
	float field_14;	// 0x14, parameter 6
	float field_18;	// 0x18, parameter 7
	float field_1c;	// 0x1c, parameter 8
	double field_20;	// 0x20, parameter 3
	char unk_28[128];
};

struct anim_group_t {	// size 0x8c
	short id;	// 0x0
	short sub_id;	// 0x2
	anim_desc_t *anims;	// 0x4
	unsigned short count;	// 0x8
	char unk_a[130];
};

class anim_set_t {	// size 0x20
public:
	int refs;	// 0x4
	bool loaded;	// 0x8
	anim_group_t *by_id;	// 0xc
	anim_group_t *groups;	// 0x10
	int field_14;	// 0x14
	int group_count;	// 0x18
	int id_count;	// 0x1c
	anim_set_t();
	virtual ~anim_set_t();	// slot 0
	virtual void vf_1(int a1);	// slot 1
	virtual int find_id(const char *name);	// slot 2
	void sub_c5440();
	void sub_c5450();
	int sub_c5460(int id);	// number of animations
	anim_desc_t *sub_c5490(int id, int variant);
	void sub_c54d0(int from, int to);
	int sub_c5530(int from, int to);	// number of animations of the transition
	anim_desc_t *sub_c5590(int from, int to, int variant);
	void sub_c55f0(const char *file, const char *section, int count);
};

#endif
