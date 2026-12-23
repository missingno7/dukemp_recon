// actor_model: layout and slots recovered by tools/classgen.py; the names of the methods from slot 111 on, of the other new methods and of the
// members without a property record are ours.
#ifndef GAME_ACTOR_MODEL_E_H
#define GAME_ACTOR_MODEL_E_H
#include "game/gen/class_136e40.h"

extern const char *classname_actor_model;

class actor_model_e : public class_136e40 {	// size 0xb00
public:
	char model_path[64];	// 0xa68
	vec3_t model_scale;	// 0xaa8
	char *skin_path;	// 0xab4
	unsigned int skin_path_count;	// 0xab8
	char *skin_part;	// 0xabc
	unsigned int skin_part_count;	// 0xac0
	char *att_bone_prnt;	// 0xac4
	unsigned int att_bone_prnt_count;	// 0xac8
	char *att_bone_chld;	// 0xacc
	unsigned int att_bone_chld_count;	// 0xad0
	char *att_model;	// 0xad4
	unsigned int att_model_count;	// 0xad8
	char *att_skin;	// 0xadc
	unsigned int att_skin_count;	// 0xae0
	skmod_model_t *model_inst;	// 0xae4
	skmod_model_t **attachments;	// 0xae8; models attached to bones, or drawn over the whole model
	int attachment_count;	// 0xaec
	bool draw_enabled;	// 0xaf0
	bool model_enabled;	// 0xaf1; last value given to skmod_set_model_enabled
	bool exact_collision_enabled;	// 0xaf2
	bool collide_outside_bounds;	// 0xaf3; tests the model even where the ray misses the bounds of the object
	int debug_draw_level;	// 0xaf4; value of g_debug from which the bounds are drawn
	skmod_anim_t *anim;	// 0xaf8
	float height_scale;	// 0xafc; -1 to 1: part of the height that is left, measured from the feet, or from the head if negative
	actor_model_e();
	virtual ~actor_model_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_skins; }
	virtual const char *get_classname() { return classname_actor_model; }
	virtual void edit_destroy();
	virtual const char *get_default_name() { return "model"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual bool ray_collide(const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **, int *);
	virtual bool exact_collision(object_e *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);
	virtual void update_local_transforms();
	virtual unsigned int vis_samplepoints(const vec3_t **);
	virtual void vf_96();
	virtual void load_model();	// slot 111
	virtual void load_attachments();	// slot 112
	virtual void set_model(const char *path, const char **shaders, int shader_count);	// slot 113
	virtual void set_model_skin(const char *path, const char *skin);	// slot 114
	virtual void set_part_skin_by_name(const char *part, const char *skin);	// slot 115
	virtual void set_part_skin(int part, const char *skin);	// slot 116
	virtual void update_dimensions(bool with_attachments);	// slot 117
	virtual void attach_model(const char *parent_bone, const char *child_bone, const char *path, const char *skin);	// slot 118
	virtual void free_attachments();	// slot 119
	virtual void attach_actor(const char *parent_bone, const char *child_bone, actor_model_e *actor);	// slot 120
	virtual void detach_actor(actor_model_e *actor);	// slot 121
	virtual void get_bounds(bbox_t *bounds);	// slot 122
	virtual void set_height_scale(float scale);	// slot 123
	virtual float get_height_scale() { return height_scale; }	// slot 124
	virtual void set_alpha(float alpha);	// slot 125
	virtual void free_model();	// slot 126
	virtual bool has_model_owner();	// slot 127
	void get_bone_local_pos(vec3_t *pos, int bone);
	void get_bone_local_pos(vec3_t *pos, const char *bone);
	void get_bone_world_pos(vec3_t *pos, int bone);
	void get_bone_world_pos(vec3_t *pos, const char *bone);
	void set_brightness(float level);
	// load once so that the first use does not stall; names ours
	void precache_sound(const char *name, int flags);	// 0x66030
	void precache_shader(const char *name);	// 0x66060
	void precache_model(const char *path);	// 0x66090
	static evalue_def_t evd_model_path, evd_skin_path, evd_skin_part, evd_model_scale, evd_att_bone_prnt, evd_att_bone_chld, evd_att_model, evd_att_skin, evd_attach, evd_skins;
	static evalue_def_t *last_evalue_def() { return &evd_skins; }
};

#endif
