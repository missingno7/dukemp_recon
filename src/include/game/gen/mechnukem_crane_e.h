// mechnukem_crane: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MECHNUKEM_CRANE_E_H
#define GAME_MECHNUKEM_CRANE_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_mechnukem_crane;
class rope_e;
class utility_track_e;

class mechnukem_crane_e : public actor_model_e {	// size 0xb94
public:
	pin_t start_final_trans;	// 0xb00
	dstring_t follow;	// 0xb68
	dstring_t final_track;	// 0xb6c
	entity_t *load;	// 0xb70, what hangs on the crane: the entity named by `follow'
	rope_e *ropes[4];	// 0xb74
	utility_track_e *track;	// 0xb84, named by `final_track'
	int track_point;	// 0xb88
	float track_time;	// 0xb8c
	int track_step;	// 0xb90
	mechnukem_crane_e();
	virtual ~mechnukem_crane_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_final_track; }
	virtual const char *get_classname() { return classname_mechnukem_crane; }
	virtual const char *get_default_name() { return classname_mechnukem_crane; }
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual void c_handler();
	virtual void init();
	virtual void load_model();
	static evalue_def_t evd_rotation, evd_follow, evd_final_track;
	static evalue_def_t *last_evalue_def() { return &evd_final_track; }
};

#endif
