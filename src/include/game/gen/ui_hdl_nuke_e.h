// ui_hdl_nuke: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_NUKE_E_H
#define GAME_UI_HDL_NUKE_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_model_e;
class ui_hdl_nuke_e : public ui_handler_default_e {	// size 0x248
public:
	int state;	// 0x1d4; names of the members are ours
	ui_model_e *nuke;	// 0x1d8
	ui_model_e *glass;	// 0x1dc
	vec3_t end_position;	// 0x1e0
	vec3_t start_position;	// 0x1ec
	vec3_t light1_offset;	// 0x1f8
	vec3_t light2_offset;	// 0x204
	snd_element_t *incoming_sound;	// 0x210
	snd_element_t *open_sound;	// 0x214
	snd_element_t *close_sound;	// 0x218
	snd_element_t *glass_sound;	// 0x21c
	skmod_anim_data_t *glass_break;	// 0x220
	skmod_anim_data_t *nuke_disperse;	// 0x224
	skmod_anim_data_t *nuke_merge;	// 0x228
	skmod_anim_data_t *nuke_idle;	// 0x22c
	double state_time;	// 0x230
	skmod_anim_t *nuke_anim;	// 0x238
	skmod_anim_t *glass_anim;	// 0x23c
	int wait_frames;	// 0x240
	bool started;	// 0x244
	ui_hdl_nuke_e();
	virtual ~ui_hdl_nuke_e();
	virtual void handler();
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	void close();	// 0xa5a10
	void stop();	// 0xa5a20
	void start();	// 0xa5a30
};

#endif
