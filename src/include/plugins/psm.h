// Prism skeletal models (psm.dll). Function names are the exports; types and field names are ours unless noted.
#ifndef PSM_H
#define PSM_H
#include "p3/p3_memory.h"
#include "p3/p3_math.h"

#define PSM_API extern "C" __declspec(dllexport)

struct psm_bone_t {  // size 0x10
	char name[12];             // 0x0
	int parent;                // 0xc
};

struct psm_skeleton_t {  // size 0x28
	unsigned int bone_count;   // 0x0
	char unk_4[20];            // 0x4
	psm_bone_t *bones;         // 0x18
	matrix_t *inv_matrices;    // 0x1c
	char unk_20[8];            // 0x20
};

struct psm_shader_t {
	char unk_0[44];            // 0x0
	const void *update;        // 0x2c
};

struct psm_part_t {  // size 0x58
	char name[24];             // 0x0
	int skeleton;              // 0x18
	char unk_1c[56];           // 0x1c
	psm_shader_t *unk_54;      // 0x54
};

struct psm_data_t {  // memory of a .psm model item
	int unk_0;                 // 0x0
	unsigned int skeleton_count;  // 0x4
	unsigned int part_count;   // 0x8
	char unk_c[8];             // 0xc
	psm_skeleton_t *skeletons; // 0x14
	psm_part_t *parts;         // 0x18
};

struct psm_adata_t {  // memory of an animation item
	int unk_0;                 // 0x0
	unsigned int anim_count;   // 0x4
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
	PSMAF_REMOVE_ON_STOP = 4,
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
	double unk_20;             // 0x20
	float cur_weight;          // 0x28
	int frame;                 // 0x2c
	int nw_frame;              // 0x30
	int stop_frame;            // 0x34
};

struct psm_inst_t {  // memory of a model instance item
	int unk_0;                 // 0x0
	int unk_4;                 // 0x4
	psm_info_t *info;          // 0x8
	int unk_c;                 // 0xc
	matrix_t **matrices;       // 0x10
	c_item_t **shaders;        // 0x14
	int unk_18;                // 0x18
	int unk_1c;                // 0x1c
	unsigned char *part_flags; // 0x20
	int first_adesc;           // 0x24
	int unk_28;                // 0x28
	int unk_2c;                // 0x2c
	psm_adesc_t adescs[1];     // 0x30
};

extern c_item_ops psm_ops, psm_inst_ops, psm_anim_ops;
c_item_t *psm_loader(void *user, memory_manager *manager, const char *name);
c_item_t *psm_anim_loader(void *user, memory_manager *manager, const char *name);

void psm_loader_init();
void psm_dll_lock();
void psm_dll_unlock();

PSM_API psm_info_t *psm_alloc_info(const char *name);
PSM_API int psm_anim_add_file(psm_info_t *info, const char *name, int *first);
PSM_API void psm_info_inc_refs(psm_info_t *info);
PSM_API void psm_info_release(psm_info_t *info);
PSM_API c_item_t *psm_alloc(const char *name, int a, int b, int c);
PSM_API c_item_t *psm_alloc_inst(psm_info_t *info, int a, int b, int c);
PSM_API void psm_set_shader_item(c_item_t *item, int index, c_item_t *shader);
PSM_API void psm_update_skeleton(c_item_t *item, int skeleton);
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
