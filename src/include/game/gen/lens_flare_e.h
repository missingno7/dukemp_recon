// lens_flare: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LENS_FLARE_E_H
#define GAME_LENS_FLARE_E_H
#include "game/game.h"

extern const char *classname_lens_flare;

class lens_flare_e : public object_e {	// size 0xb24
public:
	char *shader;	// 0xa14
	int shader_count;	// 0xa18
	char blockedshader[64];	// 0xa1c
	pin_t active;	// 0xa5c
	char unk_ac4[1];
	bool infinite;	// 0xac5
	bool directional;	// 0xac6
	bool start_active;	// 0xac7
	char unk_ac8[4];
	float radius;	// 0xacc
	float fov;	// 0xad0
	char unk_ad4[64];
	int field_b14;	// 0xb14
	int field_b18;	// 0xb18
	int field_b1c;	// 0xb1c
	int field_b20;	// 0xb20
	lens_flare_e();
	virtual ~lens_flare_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	virtual const char *get_classname() { return classname_lens_flare; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_lens_flare; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_shader, evd_blockedshader, evd_rotation, evd_infinite, evd_directional, evd_fov, evd_radius, evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
