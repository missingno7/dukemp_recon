// actor_proj_glopp: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_GLOPP_E_H
#define GAME_ACTOR_PROJ_GLOPP_E_H
#include "game/gen/class_12da78.h"
#include "game/puddle.h"
#include "game/particle_system.h"

extern const char *classname_actor_proj_glopp;

// Name ours.
struct glopp_sounds_t {
	snd_element_t *sounds[6];
	int count;	// 0x18
	bool playing()
	{
		for (int i = 0; i < count; i++) {
			if (sounds[i] && snd_playing(sounds[i]))
				return true;
		}
		return false;
	}
};

// Name ours.
struct glopp_hit_t {
	char unk_0[36];
	vec3_t position;	// 0x24
	char unk_30[52];
	vec3_t direction;	// 0x64
	vec3_t point;	// 0x70
	bool ground;	// 0x7c
	char unk_7d[1087];
	float field_4bc;	// 0x4bc
};

class actor_proj_glopp_e : public class_12da78 {	// size 0x1040
public:
	puddle_setup_t puddle;	// 0xbd4
	char unk_be4[76];
	int field_c30;	// 0xc30
	float field_c34;	// 0xc34
	float field_c38;	// 0xc38
	float field_c3c;	// 0xc3c
	bool field_c40;	// 0xc40
	object_e *field_c44;	// 0xc44
	vec3_t field_c48;	// 0xc48
	int type;	// 0xc54
	bool silent;	// 0xc58
	int replicate;	// 0xc5c
	char unk_c60[16];
	glopp_hit_t *field_c70;	// 0xc70
	char unk_c74[208];
	float field_d44;	// 0xd44
	int field_d48;	// 0xd48
	int field_d4c;	// 0xd4c
	glopp_sounds_t sounds;	// 0xd50
	float field_d6c;	// 0xd6c
	int field_d70;	// 0xd70
	particle_system_t particles;	// 0xd74
	bool field_103c;	// 0x103c
	bool field_103d;	// 0x103d
	actor_proj_glopp_e();
	virtual ~actor_proj_glopp_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_replicate; }
	virtual const char *get_classname() { return classname_actor_proj_glopp; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual void apply_acceleration(const vec3_t &a1);
	void sub_3e440();
	void sub_3e940(vec3_t position);	// moves it
	void sub_3e990();
	void sub_3e9f0();
	void sub_3f7d0();
	void sub_3f190(glopp_hit_t *a1);
	void sub_3faa0(const glopp_hit_t *a1);
	float sub_3fbd0(const void *a1);
	void sub_3fbe0();
	static evalue_def_t evd_type, evd_silent, evd_replicate;
	static evalue_def_t *last_evalue_def() { return &evd_replicate; }
};

#endif
