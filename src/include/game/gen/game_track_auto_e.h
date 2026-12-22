// game_track_auto: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_GAME_TRACK_AUTO_E_H
#define GAME_GAME_TRACK_AUTO_E_H
#include "game/gen/game_track_e.h"

extern const char *classname_game_track_auto;

class game_track_auto_e : public game_track_e {	// size 0xb4c
public:
	int auto_type;	// 0xb38
	bool hint_arrow;	// 0xb3c
	float arrow_dist_start;	// 0xb40
	float arrow_dist_end;	// 0xb44
	vec3_t *start_point;	// 0xb48: copy of route_point, name ours
	game_track_auto_e();
	virtual ~game_track_auto_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_arrow_dist_end; }
	virtual const char *get_classname() { return classname_game_track_auto; }
	virtual const char *get_default_name() { return "auto_track"; }
	virtual void pre_init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual int vf_112();
	virtual bool vf_122(actor_player_e *a1, float *a2, float *a3, bool *a4);
	static evalue_def_t evd_auto_type, evd_hint_arrow, evd_arrow_dist_start, evd_arrow_dist_end;
	static evalue_def_t *last_evalue_def() { return &evd_arrow_dist_end; }
};

#endif
