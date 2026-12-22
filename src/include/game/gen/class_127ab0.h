// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_127AB0_H
#define GAME_CLASS_127AB0_H
#include "game/gen/class_12bbc0.h"
#include "game/game_types.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class class_127ab0 : public class_12bbc0 {	// size 0x1d40 in all three derived classes; the trails end at 0x19c8, the rest may belong to those
public:
	snd_element_t *field_ee0;	// 0xee0
	char unk_ee4[8];
	float field_eec;	// 0xeec
	int field_ef0;	// 0xef0
	float field_ef4;	// 0xef4
	char unk_ef8[4];
	bool field_efc;	// 0xefc
	int field_f00;	// 0xf00
	float field_f04;	// 0xf04
	int field_f08;	// 0xf08
	trail_t field_f0c[3];	// 0xf0c
	char unk_19c8[888];
	class_127ab0();
	virtual ~class_127ab0();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *a1);
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_168();
	virtual void vf_186();
	virtual void vf_187();
	virtual void vf_188();
	virtual void vf_190(const monst_alert_t *a1);
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual void vf_194(bool a1);
	virtual bool vf_195();
	virtual bool vf_196();
	virtual void vf_199(int a1);
	virtual const char *vf_204();
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206();
	virtual void vf_207(int a1, const monst_event_t *a2);
	void sub_1a390();
	void sub_1a890();
};

#endif
