// lens_flare: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LENS_FLARE_E_H
#define GAME_LENS_FLARE_E_H
#include "game/game_types.h"
#include "game/game.h"

extern const char *classname_lens_flare;

class lens_flare_e : public object_e {	// size 0xb24
public:
	char *shader;	// 0xa14
	unsigned int shader_count;	// 0xa18
	char blockedshader[64];	// 0xa1c
	pin_t active;	// 0xa5c
	bool mirrored;	// 0xac4 near end left of the far end: the sprites turn the other way
	bool infinite;	// 0xac5
	bool directional;	// 0xac6
	bool start_active;	// 0xac7
	int visible;	// 0xac8 0 = hidden, 1 = whole flare, 2 = partly covered
	float radius;	// 0xacc
	float fov;	// 0xad0
	float cos_fov;	// 0xad4 of half the fov
	float view_dot;	// 0xad8
	float flat_dot;	// 0xadc same in the xz plane
	vec3_t start;	// 0xae0
	vec3_t end;	// 0xaec mirrored at the view axis
	vec3_t near_start;	// 0xaf8 both moved to the same distance from the camera
	vec3_t near_end;	// 0xb04
	float distance;	// 0xb10
	c_item_t **items;	// 0xb14
	sprite_t **sprites;	// 0xb18
	c_item_t *blocked_item;	// 0xb1c
	sprite_t *blocked_sprite;	// 0xb20
	lens_flare_e();
	virtual ~lens_flare_e();
	virtual const char *get_classname() { return classname_lens_flare; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_lens_flare; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	int check_visible();
	void update_line();
	vec3_t get_corner(double x, double y)
	{
		vec3_t v;
		v.set((float)x, (float)y, 0.0f);
		mass.axial.matrix.mult_point(&v);
		return v;
	}
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	static evalue_def_t evd_shader, evd_blockedshader, evd_rotation, evd_infinite, evd_directional, evd_fov, evd_radius, evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
