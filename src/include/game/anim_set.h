// Animations of a kind of actor, read from a .def file: a static object that all actors of the kind share. Layout from 0xc53f0..0xc5990
// of duke_base; all names are ours.
#ifndef GAME_ANIM_SET_H
#define GAME_ANIM_SET_H
#include "game/game.h"

class def_obj_t;

struct anim_desc_t {	// size 0xa8; members named after the keys of the .def file
	skmod_anim_data_t *anim;	// 0x0
	float priority;	// 0x4
	float speed;	// 0x8
	float weight;	// 0xc, parameter 4 of the animation
	float ease_in;	// 0x10, parameter 5
	float ease_in_time;	// 0x14, parameter 6
	float ease_out;	// 0x18, parameter 7
	float ease_out_time;	// 0x1c, parameter 8
	double loop;	// 0x20, parameter 3
	char class_name[64];	// 0x28
	char special[64];	// 0x68
};

struct anim_group_t {	// size 0x8c, a state or the transition between two states
	short id;	// 0x0
	short sub_id;	// 0x2
	anim_desc_t *anims;	// 0x4
	unsigned short count;	// 0x8
	char class_name[64];	// 0xa
	char special[64];	// 0x4a
};

class anim_set_t {	// size 0x20
public:
	unsigned int refs;	// 0x4
	int loaded;	// 0x8
	anim_group_t *by_id;	// 0xc: the states
	anim_group_t *groups;	// 0x10: the transitions
	int group_capacity;	// 0x14
	int group_count;	// 0x18
	int id_count;	// 0x1c
	anim_set_t();
	virtual ~anim_set_t();	// slot 0
	virtual void parse(def_obj_t *def);	// slot 1
	virtual int find_id(const char *name) { return 0; }	// slot 2
	void add_ref();	// 0xc5440
	void release();	// 0xc5450
	int anim_count(int id);	// 0xc5460
	anim_desc_t *get_anim(int id, int variant);	// 0xc5490
	anim_group_t *find_transition(int from, int to);	// 0xc54d0
	int transition_count(int from, int to);	// 0xc5530
	anim_desc_t *transition_anim(int from, int to, int variant);	// 0xc5590
	void load(const char *file, const char *section, int count);	// 0xc55f0
	void unload(int anims);	// 0xc57a0
	void grow_groups(int count);	// 0xc5900
};

#endif
