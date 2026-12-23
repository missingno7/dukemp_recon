// actor_proj_plasma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PLASMA_E_H
#define GAME_ACTOR_PROJ_PLASMA_E_H
#include "game/gen/class_12da78.h"
#include "game/game_types.h"

extern const char *classname_actor_proj_plasma;

class actor_proj_plasma_e : public class_12da78 {	// size 0x27d8
public:
	char unk_bd4[4];
	snd_element_t *sound;	// 0xbd8
	bool field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	char unk_be4[272];
	sprite_t field_cf4[64];	// 0xcf4
	char unk_17f4[4];
	float field_17f8;	// 0x17f8
	char unk_17fc[4028];
	int field_27b8;	// 0x27b8
	char unk_27bc[20];
	int field_27d0;	// 0x27d0
	char unk_27d4[4];
	actor_proj_plasma_e();
	virtual ~actor_proj_plasma_e();
	virtual const char *get_classname() { return classname_actor_proj_plasma; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void sub_4de20();
	void sub_4e680();
	void sub_4e6b0();
	void sub_4e8f0();
	void sub_4ead0();
	void sub_4eb30();
	void sub_4ebf0();
	void sub_4ecc0();
};

#endif
