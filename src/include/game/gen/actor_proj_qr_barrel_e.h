// actor_proj_qr_barrel: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_QR_BARREL_E_H
#define GAME_ACTOR_PROJ_QR_BARREL_E_H
#include "game/gen/actor_proj_pbomb_e.h"

extern const char *classname_actor_proj_qr_barrel;

class actor_proj_qr_barrel_e : public actor_proj_pbomb_e {	// size 0xc48
public:
	bool field_c44;	// 0xc44
	actor_proj_qr_barrel_e();
	virtual ~actor_proj_qr_barrel_e();
	virtual const char *get_classname() { return classname_actor_proj_qr_barrel; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void physics();
	virtual void touch(colldesc_t *);
};

#endif
