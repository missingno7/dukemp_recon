// actor_teleffect: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_TELEFFECT_E_H
#define GAME_ACTOR_TELEFFECT_E_H
#include "game/gen/class_137000.h"

extern const char *classname_actor_teleffect;
extern const char *classname_flashlight;

class actor_teleffect_e : public class_137000 {	// size 0xdd8
public:
	c_item_t *field_a64;	// 0xa64
	char unk_a68[8];
	c_item_t *field_a70;	// 0xa70
	char unk_a74[4];
	int field_a78;	// 0xa78
	char unk_a7c[4];
	unsigned short *field_a80;	// 0xa80
	char unk_a84[4];
	int field_a88;	// 0xa88
	char unk_a8c[5];
	bool field_a91;	// 0xa91
	char unk_a92[6];
	double field_a98;	// 0xa98
	char unk_aa0[812];
	snd_element_t *field_dcc;	// 0xdcc
	snd_element_t *field_dd0;	// 0xdd0
	char unk_dd4[4];
	actor_teleffect_e();
	virtual ~actor_teleffect_e();
	virtual const char *get_classname() { return classname_actor_teleffect; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void sub_748a0(skmod_model_t *a1, int a2);
	bool sub_749b0();
	void sub_74bb0();
	void sub_74d90();
	void sub_74df0();
	void sub_74f50();
	void sub_74ff0();
	void sub_75240();
	void sub_75370(int a1);
	void sub_75660();
	void sub_75b50();
	void sub_75e00();
	void sub_75f80();
	void sub_76130(int a1);
};

#endif
