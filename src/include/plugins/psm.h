// Prism skeletal models (psm.dll). Function names are the exports; types and field names are ours unless noted.
#ifndef PSM_H
#define PSM_H
#include "p3/p3_memory.h"
#include "p3/p3_math.h"
#include "p3/p3_render.h"

#define PSM_API extern "C" __declspec(dllexport)

struct psm_xform_t {  // size 0x38; position of a bone: relative to its parent, or a change of it
	quat_t rotation;           // 0x0
	vec3_t position;           // 0x10
	vec3_t scale;              // 0x1c
	quat_t scale_rotation;     // 0x28
};

struct psm_bone_t {  // size 0x10
	char name[16];             // 0x0
};

struct psm_skeleton_t {  // size 0x28
	unsigned int bone_count;   // 0x0
	unsigned int part_count;   // 0x4
	psm_xform_t *base;         // 0x8
	psm_xform_t *ext;          // 0xc   set by psm_bone_set_ext_*
	unsigned char *parents;    // 0x10  0xff: none
	float *scales;             // 0x14
	psm_bone_t *bones;         // 0x18
	matrix_t *matrices;        // 0x1c
	matrix_t *inv_matrices;    // 0x20
	unsigned char *parts;      // 0x24  parts that use this skeleton
};

enum {  // psm_part_t::flags
	PSMPF_VISIBLE = 1
};

struct psm_part_file_t {  // size 0x34; as stored in the file
	char name[16];             // 0x0
	unsigned int num_triangles;  // 0x10
	unsigned int num_vertices; // 0x14
	int skeleton;              // 0x18
	unsigned int flags;        // 0x1c
	unsigned int num_weights;  // 0x20  bones for each vertex
	vec3_t center;             // 0x24
	float radius;              // 0x30
};

struct psm_part_t : public psm_part_file_t {  // size 0x58
	int unk_34;                // 0x34
	vec3_t *vertices;          // 0x38
	unsigned char *bones;      // 0x3c
	float *weights;            // 0x40
	vec3_t *normals;           // 0x44
	vec2_t *texcoords;         // 0x48
	unsigned short *indices;   // 0x4c
	unsigned short *surfaces;  // 0x50
	rpacket_t *packet;         // 0x54
};

struct psm_track_t {  // size 0x10; movement of the bones of one skeleton
	unsigned int bone_count;   // 0x0
	int unk_4;                 // 0x4
	unsigned char *bones;      // 0x8
	psm_xform_t *frames;       // 0xc   frame_count * bone_count
};

enum {  // psm_animation_t::flags
	PSMANF_ABSOLUTE = 1        // psm_convert_animation has not run yet
};

struct psm_animation_file_t {  // size 0x24; as stored in the file
	char name[16];             // 0x0
	unsigned short num_skeletons;  // 0x10
	unsigned short unk_12;     // 0x12
	unsigned short num_frames; // 0x14
	unsigned short flags;      // 0x16
	float mid_weight;          // 0x18
	float wspeeds[2];          // 0x1c
};

struct psm_animation_t : public psm_animation_file_t {  // size 0x30
	float length;              // 0x24  sum of the frame times
	psm_track_t *tracks;       // 0x28
	float *frame_times;        // 0x2c
};

struct psm_adata_file_t {  // size 0x8
	int version;               // 0x0
	unsigned int anim_count;   // 0x4
};

struct psm_adata_t : public psm_adata_file_t {  // size 0xc; memory of an animation item
	psm_animation_t *anims;    // 0x8
};

struct psm_header_t {  // size 0x10; as stored in the file
	int version;               // 0x0
	unsigned int skeleton_count;  // 0x4
	unsigned int part_count;   // 0x8
	int user_tags_len;         // 0xc
};

struct psm_data_t : public psm_header_t {  // size 0x24; memory of a .psm model item
	int unk_10;                // 0x10
	psm_skeleton_t *skeletons; // 0x14
	psm_part_t *parts;         // 0x18
	psm_adata_t *adata;        // 0x1c
	char *user_tags;           // 0x20
};

struct psm_anim_t {  // size 0x8
	c_item_t *item;            // 0x0
	int index;                 // 0x4
};

struct psm_info_t {  // size 0x10
	int refs;                  // 0x0
	c_item_t *model;           // 0x4
	psm_anim_t *anims;         // 0x8
	unsigned int anim_count;   // 0xc

	psm_info_t();
	~psm_info_t();
};

enum {  // psm_adesc_t::flags
	PSMAF_FADE_IN = 2,         // start with the fade in
	PSMAF_REMOVE_ON_STOP = 4,
	PSMAF_PLAY = 8,
	PSMAF_FADE_OUT = 0x20,     // end with the fade out
	PSMAF_PLAY_AFTER_FADE = 0x40,
	PSMAF_HOLD = 0x80,         // the time does not advance
	PSMAF_PLAYING = 0x100,
	PSMAF_FADING_OUT = 0x200,
	PSMAF_FADING_IN = 0x400,
	PSMAF_STATE = PSMAF_PLAYING | PSMAF_FADING_OUT | PSMAF_FADING_IN,
	PSMAF_BREAK = 0x800,
	PSMAF_STOPPED = 0x1000
};

struct psm_adesc_t {  // size 0x38
	int next;                  // 0x0  index of the next playing animation, -1: none
	unsigned int used : 1;     // 0x4
	unsigned int anim : 12;
	unsigned int flags : 19;
	float mid_weight;          // 0x8
	float wspeeds[2];          // 0xc
	int unk_14;                // 0x14
	double rtime;              // 0x18
	double frame_time;         // 0x20
	float cur_weight;          // 0x28
	int frame;                 // 0x2c
	int nw_frame;              // 0x30
	int stop_frame;            // 0x34
};

enum {  // psm_inst_t::skeleton_flags
	PSMIS_DIRTY = 1
};

enum {  // psm_inst_t::part_flags
	PSMIP_VISIBLE = 1,
	PSMIP_DIRTY = 0x40
};

struct psm_inst_t {  // memory of a model instance item
	unsigned int skeleton_count;  // 0x0
	unsigned int part_count;   // 0x4
	psm_info_t *info;          // 0x8
	unsigned char *skeleton_flags;  // 0xc
	matrix_t **matrices;       // 0x10
	c_item_t **shaders;        // 0x14
	vec3_t **vertices;         // 0x18
	vec3_t **normals;          // 0x1c
	unsigned char *part_flags; // 0x20
	int first_adesc;           // 0x24
	unsigned int max_adescs;   // 0x28
	int unk_2c;                // 0x2c
	psm_adesc_t adescs[1];     // 0x30
};

struct psm_coll_info_t {  // size 0x4c; point near a triangle, moves with the model
	int part;                  // 0x0
	int v[3];                  // 0x4
	float uv[2];               // 0x10  hit point on the triangle
	float point_uv[2];         // 0x18  foot of the point below
	float dist;                // 0x20
	vec3_t hit;                // 0x24
	vec3_t point;              // 0x30  before the surface
	vec3_t normal;             // 0x3c
	unsigned short surface;    // 0x48
};

extern c_item_ops psm_ops, psm_inst_ops, psm_anim_ops;
extern const pdesc_t psm_mesh_desc[2];  // animated and static parts
c_item_t *psm_loader(void *user, memory_manager *manager, const char *name);
c_item_t *psm_anim_loader(void *user, memory_manager *manager, const char *name);

void psm_loader_init();
void psm_dll_lock();
void psm_dll_unlock();

PSM_API psm_info_t *psm_alloc_info(const char *name);
PSM_API int psm_anim_add_file(psm_info_t *info, const char *name, int *first);
PSM_API void psm_info_inc_refs(psm_info_t *info);
PSM_API void psm_info_release(psm_info_t *info);
PSM_API c_item_t *psm_alloc(const char *name, const char **shaders, unsigned int num_shaders, unsigned int max_adescs);
PSM_API c_item_t *psm_alloc_inst(psm_info_t *info, const char **shaders, unsigned int num_shaders, unsigned int max_adescs);
PSM_API void psm_set_shader_item(c_item_t *item, int index, c_item_t *shader);
PSM_API void psm_update_skeleton(c_item_t *item, int skeleton);
PSM_API void psm_update_gdata(c_item_t *item, unsigned int part);
PSM_API void psm_convert_animation(psm_animation_t *anim, c_item_t *model);
PSM_API void psm_bone_get_matrix(c_item_t *item, matrix_t *matrix, unsigned int bone);
PSM_API int psm_adesc_create(c_item_t *item, int anim, int flags, int rem_flags);
PSM_API void psm_adesc_remove(c_item_t *item, int adesc);
PSM_API unsigned int psm_adesc_add_flags(c_item_t *item, int adesc, unsigned int flags);
PSM_API unsigned int psm_adesc_rem_flags(c_item_t *item, int adesc, unsigned int flags);
PSM_API unsigned int psm_adesc_get_flags(c_item_t *item, int adesc);
PSM_API void psm_adesc_set_cur_weight(c_item_t *item, int adesc, float weight);
PSM_API bool psm_adesc_add_time(c_item_t *item, int adesc, double time);
PSM_API int psm_adesc_set_stop_frame(c_item_t *item, int adesc, int frame);

#endif
