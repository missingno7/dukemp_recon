// 0x15af0: member function of a class that is not known yet; called by 0x14530 (at 0x1469b).
#include "game/game.h"

class class_15af0 {	// name ours; skeletal effect with its own model
public:
	char unk_0[224];
	entity_proc_t *server;	// 0xe0
	char unk_e4[3780];
	skmod_model_t *model;	// 0xfa8
	skmod_anim_t *anim;	// 0xfac
	bool field_fb0;	// 0xfb0
	int unk_fb4;	// 0xfb4
	skmod_anim_data_t *anim_data;	// 0xfb8
	float priority;	// 0xfbc
	int unk_fc0;	// 0xfc0
	float parm[5];	// 0xfc4
	double loops;	// 0xfd8
	char unk_fe0[1764];
	float start_time;	// 0x16c4
	char unk_16c8[8];
	bool field_16d0;	// 0x16d0
	char unk_16d1[2];
	bool field_16d3;	// 0x16d3
	char unk_16d4[84];
	bool field_1728;	// 0x1728
	void sub_15af0();
};

void class_15af0::sub_15af0()
{
	anim = skmod_add_animation(model, anim_data);
	skmod_set_anim_parm(model, anim, 3, loops);
	skmod_anim_priority(model, anim, priority);
	skmod_set_anim_parm(model, anim, 4, parm[0]);
	skmod_set_anim_parm(model, anim, 5, parm[1]);
	skmod_set_anim_parm(model, anim, 6, parm[2]);
	skmod_set_anim_parm(model, anim, 7, parm[3]);
	skmod_set_anim_parm(model, anim, 8, parm[4]);
	field_fb0 = true;
	field_16d0 = true;
	field_16d3 = true;
	field_1728 = false;
	start_time = (float)server->loc_time;
}
