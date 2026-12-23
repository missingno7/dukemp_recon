// model: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MODEL_E_H
#define GAME_MODEL_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_model;

class model_e : public actor_model_e {	// size 0xd58
public:
	char *animation;	// 0xb00
	int animation_count;	// 0xb04
	bool collision;	// 0xb08
	bool drop_;	// 0xb09
	char *hide_parts;	// 0xb0c
	int hide_parts_count;	// 0xb10
	char *alt_skin_path;	// 0xb14
	int alt_skin_path_count;	// 0xb18
	char *alt_skin_part;	// 0xb1c
	int alt_skin_part_count;	// 0xb20
	bool start_animated;	// 0xb24
	bool start_visible;	// 0xb25
	bool start_hide_parts;	// 0xb26
	bool start_alt_skins;	// 0xb27
	bool anim_looped;	// 0xb28
	float vis_radius;	// 0xb2c
	vec3_t model_color;	// 0xb30
	int max_lights;	// 0xb3c
	pin_t animate;	// 0xb40
	pin_t visible;	// 0xba8
	pin_t hide_parts_pin;	// 0xc10
	pin_t alt_skins;	// 0xc78
	pin_t scale;	// 0xce0
	bool edit_drawn;	// 0xd48
	skmod_anim_data_t **anim_data;	// 0xd4c
	int anim_index;	// 0xd50
	skmod_anim_t *anim;	// 0xd54
	model_e();
	virtual ~model_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_alt_skins; }
	virtual const char *get_classname() { return classname_model; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_model; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void load_model();
	virtual void vf_128(char *skin, const char *model_name);	// slot 128
	static evalue_def_t evd_model_path, evd_skin_path, evd_skin_part, evd_alt_skin_path, evd_alt_skin_part, evd_model_scale, evd_model_color, evd_rotation, evd_animation, evd_anim_looped, evd_start_animated, evd_start_visible, evd_start_hide_parts, evd_start_alt_skins, evd_collision, evd_drop, evd_max_lights, evd_vis_radius, evd_att_bone_prnt, evd_att_bone_chld, evd_att_model, evd_att_skin, evd_hide_parts, evd_attach, evd_skins, evd_alt_skins;
	static evalue_def_t *last_evalue_def() { return &evd_alt_skins; }
};

#endif
