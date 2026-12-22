// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_132820_H
#define GAME_CLASS_132820_H
#include "game/gen/class_137378.h"
#include "game/game_types.h"

class class_132820 : public class_137378 {	// size 0xd14
public:
	char unk_b74[8];
	pin_t field_b7c;	// 0xb7c
	pin_t field_be4;	// 0xbe4
	pin_t field_c4c;	// 0xc4c
	int field_cb4;	// 0xcb4
	float field_cb8;	// 0xcb8
	float field_cbc;	// 0xcbc
	skmod_anim_data_t *field_cc0;	// 0xcc0
	c_item_t *field_cc4;	// 0xcc4
	int field_cc8;	// 0xcc8
	int field_ccc;	// 0xccc
	int field_cd0;	// 0xcd0
	snd_element_t *field_cd4;	// 0xcd4
	snd_element_t *field_cd8;	// 0xcd8
	c_item_t *field_cdc;	// 0xcdc
	int field_ce0;	// 0xce0
	int field_ce4;	// 0xce4
	int field_ce8;	// 0xce8
	int field_cec;	// 0xcec
	float field_cf0;	// 0xcf0
	int field_cf4;	// 0xcf4
	int field_cf8;	// 0xcf8
	int field_cfc;	// 0xcfc
	float field_d00;	// 0xd00
	float field_d04;	// 0xd04
	char unk_d08[4];
	float field_d0c;	// 0xd0c
	int field_d10;	// 0xd10
	class_132820();
	virtual ~class_132820();
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual pickup_desc_t *vf_143();	// slot 143
	virtual void vf_144(int a1);	// slot 144
	virtual int vf_145();	// slot 145
	virtual int vf_146();	// slot 146
	virtual void vf_147(int a1);	// slot 147
	virtual void vf_148();	// slot 148
	virtual void vf_149();	// slot 149
	virtual void vf_150(int a1);	// slot 150
	void sub_5dc60();
	void sub_5de60();
};

#endif
