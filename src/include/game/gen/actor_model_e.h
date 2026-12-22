// actor_model: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_MODEL_E_H
#define GAME_ACTOR_MODEL_E_H
#include "game/gen/class_136e40.h"

extern const char *classname_actor_model;

class actor_model_e : public class_136e40 {	// size 0xb00
public:
	char model_path[64];	// 0xa68
	vec3_t model_scale;	// 0xaa8
	char *skin_path;	// 0xab4
	int skin_path_count;	// 0xab8
	char *skin_part;	// 0xabc
	int skin_part_count;	// 0xac0
	char *att_bone_prnt;	// 0xac4
	int att_bone_prnt_count;	// 0xac8
	char *att_bone_chld;	// 0xacc
	int att_bone_chld_count;	// 0xad0
	char *att_model;	// 0xad4
	int att_model_count;	// 0xad8
	char *att_skin;	// 0xadc
	int att_skin_count;	// 0xae0
	skmod_model_t *field_ae4;	// 0xae4
	skmod_model_t **field_ae8;	// 0xae8
	int field_aec;	// 0xaec
	bool field_af0;	// 0xaf0
	bool field_af1;	// 0xaf1
	bool field_af2;	// 0xaf2
	bool field_af3;	// 0xaf3
	int field_af4;	// 0xaf4
	skmod_anim_t *field_af8;	// 0xaf8
	float field_afc;	// 0xafc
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
	virtual void vf_111();	// slot 111
	virtual void vf_112();	// slot 112
	virtual void vf_113(const char *a1, int a2, int a3);	// slot 113
	virtual void vf_114(const char *a1, const char *a2);	// slot 114
	virtual void vf_115(const char *a1, const char *a2);	// slot 115
	virtual void vf_116(int a1, const char *a2);	// slot 116
	virtual void vf_117(int a1);	// slot 117
	virtual void vf_118(int a1, int a2, int a3, int a4);	// slot 118
	virtual void vf_119();	// slot 119
	virtual void vf_120(int a1, int a2, int a3);	// slot 120
	virtual void vf_121(int a1);	// slot 121
	virtual void vf_122(int a1);	// slot 122
	virtual void vf_123(float a1);	// slot 123
	virtual float vf_124();	// slot 124
	virtual void vf_125(float a1);	// slot 125
	virtual void vf_126();	// slot 126
	virtual int vf_127();	// slot 127
	static evalue_def_t evd_model_path, evd_skin_path, evd_skin_part, evd_model_scale, evd_att_bone_prnt, evd_att_bone_chld, evd_att_model, evd_att_skin, evd_attach, evd_skins;
	static evalue_def_t *last_evalue_def() { return &evd_skins; }
};

#endif
