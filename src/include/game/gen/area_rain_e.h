// area_rain: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_RAIN_E_H
#define GAME_AREA_RAIN_E_H
#include "game/gen/class_1379c8.h"

extern const char *classname_area_rain;

class area_rain_e : public class_1379c8 {	// size 0xb08
public:
	int num_drops;	// 0xaf4
	int ramp_up;	// 0xaf8
	int ramp_down;	// 0xafc
	int speed;	// 0xb00
	bool field_b04;	// 0xb04
	area_rain_e();
	virtual ~area_rain_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_speed; }
	virtual const char *get_classname() { return classname_area_rain; }
	virtual const char *get_default_name() { return classname_area_rain; }
	virtual void c_handler();
	virtual void init();
	void sub_9b620();
	static evalue_def_t evd_num_drops, evd_ramp_up, evd_ramp_down, evd_direction, evd_speed;
	static evalue_def_t *last_evalue_def() { return &evd_speed; }
};

#endif
