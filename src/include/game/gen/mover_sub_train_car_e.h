// mover_sub_train_car: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MOVER_SUB_TRAIN_CAR_E_H
#define GAME_MOVER_SUB_TRAIN_CAR_E_H
#include "game/gen/mover_sub_e.h"

extern const char *classname_mover_sub_train_car;

class mover_sub_train_car_e : public mover_sub_e {	// size 0x10c4
public:
	bool field_fa8;	// 0xfa8
	int field_fac;	// 0xfac
	int field_fb0;	// 0xfb0
	int field_fb4;	// 0xfb4
	int field_fb8;	// 0xfb8
	int field_fbc;	// 0xfbc
	int car_number;	// 0xfc0
	float field_fc4;	// 0xfc4
	bool field_fc8;	// 0xfc8
	pin_t toggle_sound;	// 0xfcc
	snd_element_t *field_1034;	// 0x1034
	snd_element_t *field_1038;	// 0x1038
	snd_element_t *field_103c;	// 0x103c
	dstring_t derail_track_name;	// 0x1040
	char tstart_sound[64];	// 0x1044
	char trun_sound[64];	// 0x1084
	mover_sub_train_car_e();
	virtual ~mover_sub_train_car_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_derail_track_name; }
	virtual const char *get_classname() { return classname_mover_sub_train_car; }
	virtual const char *get_default_name() { return classname_mover_sub_train_car; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void physics();
	static evalue_def_t evd_car_number, evd_tstart_sound, evd_trun_sound, evd_derail_track_name;
	static evalue_def_t *last_evalue_def() { return &evd_derail_track_name; }
};

#endif
