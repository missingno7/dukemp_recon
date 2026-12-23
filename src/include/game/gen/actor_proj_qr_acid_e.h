// actor_proj_qr_acid: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_QR_ACID_E_H
#define GAME_ACTOR_PROJ_QR_ACID_E_H
#include "game/gen/actor_proj_glopp_e.h"

class boss_queenroach_e;
extern const char *classname_actor_proj_qr_acid;

class actor_proj_qr_acid_e : public actor_proj_glopp_e {	// size 0x1048
public:
	boss_queenroach_e *queen;	// 0x1040, drops ammunition where the acid lands
	bool field_1044;	// 0x1044
	actor_proj_qr_acid_e();
	virtual ~actor_proj_qr_acid_e();
	virtual const char *get_classname() { return classname_actor_proj_qr_acid; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
};

#endif
