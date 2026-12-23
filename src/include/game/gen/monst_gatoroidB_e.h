// monst_gatoroidB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GATOROIDB_E_H
#define GAME_MONST_GATOROIDB_E_H
#include "game/gen/monst_gatoroid3_e.h"

extern const char *classname_monst_gatoroidB;

class monst_gatoroidB_e : public monst_gatoroid3_e {	// size 0x106c
public:
	pin_t activate;	// 0x1000
	float drop_health;	// 0x1068, the part of the health after which one spawnscript object is dropped
	monst_gatoroidB_e();
	virtual ~monst_gatoroidB_e();
	virtual const char *get_classname() { return classname_monst_gatoroidB; }
	virtual const char *get_default_name() { return classname_monst_gatoroidB; }
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_189();
	virtual void vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who);
	virtual void vf_194(bool gib);
};

#endif
