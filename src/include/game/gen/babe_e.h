// babe: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BABE_E_H
#define GAME_BABE_E_H
#include "game/gen/activated_item_e.h"

extern const char *classname_babe;

class babe_e : public activated_item_e {	// size 0xe60
public:
	int model;	// 0xda0
	int skin;	// 0xda4
	pin_t field_da8;	// 0xda8
	int field_e10;	// 0xe10
	snd_element_t *field_e14;	// 0xe14
	snd_element_t *field_e18;	// 0xe18
	skmod_anim_data_t *field_e1c;	// 0xe1c
	skmod_anim_data_t *field_e20;	// 0xe20
	skmod_anim_data_t *field_e24;	// 0xe24
	skmod_anim_data_t *field_e28;	// 0xe28
	skmod_anim_data_t *field_e2c;	// 0xe2c
	skmod_anim_t *field_e30;	// 0xe30
	skmod_anim_data_t *field_e34;	// 0xe34
	skmod_anim_data_t *field_e38;	// 0xe38
	skmod_model_t *field_e3c;	// 0xe3c
	skmod_anim_t *field_e40;	// 0xe40
	int field_e44;	// 0xe44
	char unk_e48[4];
	c_item_t *field_e4c;	// 0xe4c
	char unk_e50[8];
	snd_element_t *field_e58;	// 0xe58
	char unk_e5c[4];
	babe_e();
	virtual ~babe_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_skin; }
	virtual const char *get_classname() { return classname_babe; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_babe; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_107(double a1, unsigned char a2);
	virtual void vf_129(entity_t *a1);
	void sub_60b80(int a1, int a2);
	void sub_60c30(skmod_anim_data_t *a1, int a2);
	static evalue_def_t evd_rotation, evd_model, evd_skin;
	static evalue_def_t *last_evalue_def() { return &evd_skin; }
};

#endif
