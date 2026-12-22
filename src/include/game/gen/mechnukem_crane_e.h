// mechnukem_crane: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MECHNUKEM_CRANE_E_H
#define GAME_MECHNUKEM_CRANE_E_H
#include "game/gen/actor_model_e.h"

class mechnukem_crane_e : public actor_model_e {	// size 0xb94
public:
	char unk_b00[104];
	dstring_t follow;	// 0xb68
	dstring_t final_track;	// 0xb6c
	char unk_b70[36];
	mechnukem_crane_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_final_track; }
	static evalue_def_t evd_rotation, evd_follow, evd_final_track;
	static evalue_def_t *last_evalue_def() { return &evd_final_track; }
};

#endif
