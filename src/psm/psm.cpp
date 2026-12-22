// Prism skeletal models: model description, instances and animation descriptors.
#include <string.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/psm.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"

// Signature proven by the calls here; p3_math.h exports the pointer untyped.
typedef void __fastcall matrix_inverse_fn(matrix_t *, const matrix_t &);

// Name inferred: empty, called between the loader glue and the guard, where pmd.dll calls pmd_loader_init.
void psm_loader_init()
{
}

psm_info_t::psm_info_t()
{
	psm_dll_lock();
	refs = 1;
}

psm_info_t::~psm_info_t()
{
	for (unsigned int i = 0; i < anim_count; i++) {
		if (anims[i].item)
			ci_dec_refs(anims[i].item);
	}
	mem_sys_free(anims);
	ci_dec_refs(model);
	psm_dll_unlock();
}

PSM_API int psm_anim_add_file(psm_info_t *info, const char *name, int *first)
{
	while (*name == '/')
		name++;
	c_item_t *item = mm_precache(name);
	psm_adata_t *adata = (psm_adata_t *)ci_get_mem_fix(item);
	if (!adata) {
		error("<psm> failed to load a_data %s", name);
		ci_dec_refs(item);
		return -1;
	}
	info->anims = (psm_anim_t *)mem_sys_realloc(info->anims, ((info->anim_count + adata->anim_count + 7) & ~7) * sizeof(psm_anim_t));
	if (first)
		*first = info->anim_count;
	for (unsigned int i = 0; i < adata->anim_count; i++, info->anim_count++) {
		info->anims[info->anim_count].item = item;
		info->anims[info->anim_count].index = i;
		ci_inc_refs(info->anims[info->anim_count].item);
	}
	int count = adata->anim_count;
	ci_unfix(item);
	ci_dec_refs(item);
	return count;
}

PSM_API void psm_info_inc_refs(psm_info_t *info)
{
	info->refs++;
}

PSM_API void psm_info_release(psm_info_t *info)
{
	if (--info->refs == 0)
		delete info;
}

PSM_API int psm_get_num_anims(psm_info_t *info)
{
	return info->anim_count;
}

PSM_API int psm_anim_is_valid(psm_info_t *info, unsigned int anim)
{
	return anim < info->anim_count && info->anims[anim].index >= 0;
}

PSM_API int psm_get_num_parts(psm_info_t *info)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(info->model);
	return data->part_count;
}

PSM_API int psm_part_find(psm_info_t *info, const char *name)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(info->model);
	for (unsigned int i = 0; i < data->part_count; i++) {
		if (!strcmp(name, data->parts[i].name))
			return i;
	}
	return -1;
}

PSM_API int psm_part_get_skeleton(psm_info_t *info, int part)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(info->model);
	return data->parts[part].skeleton;
}

PSM_API int psm_bone_find(psm_info_t *info, int skeleton, const char *name)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(info->model);
	psm_skeleton_t *skel = &data->skeletons[skeleton];
	for (unsigned int i = 0; i < skel->bone_count; i++) {
		if (!_stricmp(name, skel->bones[i].name))
			return i;
	}
	return -1;
}

PSM_API int psm_bone_find_global(psm_info_t *info, const char *name)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(info->model);
	for (unsigned int s = 0; s < data->skeleton_count; s++) {
		psm_skeleton_t *skel = &data->skeletons[s];
		for (unsigned int i = 0; i < skel->bone_count; i++) {
			if (!_stricmp(name, skel->bones[i].name))
				return (s << 16) + i;
		}
	}
	return -1;
}

PSM_API c_item_t *psm_alloc(const char *name, int a, int b, int c)
{
	psm_info_t *info = psm_alloc_info(name);
	if (!info)
		return 0;
	c_item_t *item = psm_alloc_inst(info, a, b, c);
	psm_info_release(info);
	return item;
}

PSM_API c_item_t *psm_alloc_simple(const char *name, int a, int b)
{
	return psm_alloc(name, a, b, 1);
}

PSM_API c_item_t *psm_alloc_inst_simple(psm_info_t *info, int a, int b)
{
	return psm_alloc_inst(info, a, b, 1);
}

PSM_API void psm_set_shader_item(c_item_t *item, int index, c_item_t *shader)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	ci_dec_refs(inst->shaders[index]);
	inst->shaders[index] = shader;
	ci_unfix(item);
}

PSM_API c_item_t *psm_set_shader(c_item_t *item, int index, const char *name)
{
	c_item_t *shader = mm_precache(name);
	if (!shader)
		return 0;
	psm_set_shader_item(item, index, shader);
	return shader;
}

PSM_API void psm_bone_get_matrix(c_item_t *item, matrix_t *matrix, unsigned int bone)
{
	unsigned int skeleton = bone >> 16;
	bone &= 0xffff;
	psm_update_skeleton(item, skeleton);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(inst->info->model);
	mult_matrix_matrix_no(matrix, data->skeletons[skeleton].inv_matrices[bone], inst->matrices[skeleton][bone]);
	ci_unfix(item);
}

PSM_API void psm_bone_get_skel_matrix(c_item_t *item, matrix_t *matrix, int bone, int skeleton)
{
	psm_update_skeleton(item, skeleton);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(inst->info->model);
	mult_matrix_matrix_no(matrix, data->skeletons[skeleton].inv_matrices[bone], inst->matrices[skeleton][bone]);
	ci_unfix(item);
}

PSM_API void psm_bone_comp_inv_matrix(c_item_t *item, matrix_t *inverse, unsigned int bone)
{
	matrix_t matrix;
	psm_bone_get_matrix(item, &matrix, bone);
	((matrix_inverse_fn *)matrix_get_inverse)(inverse, matrix);
}

PSM_API int psm_part_get_visible(c_item_t *item, int part)
{
	psm_inst_t *inst = (psm_inst_t *)ci_get_mem_val(item);
	return inst->part_flags[part] & 1;
}

PSM_API void psm_part_set_visible(c_item_t *item, int part, bool visible)
{
	psm_inst_t *inst = (psm_inst_t *)ci_get_mem_val(item);
	if (visible)
		inst->part_flags[part] |= 1;
	else
		inst->part_flags[part] &= ~1;
}

PSM_API int psm_adesc_create_simple(c_item_t *item, int anim, int flags, int add_flags)
{
	int adesc = psm_adesc_create(item, anim, flags, (~flags & 0x23) | add_flags);
	if (adesc >= 0)
		psm_adesc_set_cur_weight(item, adesc, 1.0f);
	return adesc;
}

PSM_API void psm_adesc_break(c_item_t *item, int adesc)
{
	psm_adesc_add_flags(item, adesc, PSMAF_BREAK);
}

PSM_API void psm_adesc_continue(c_item_t *item, int adesc)
{
	psm_adesc_rem_flags(item, adesc, PSMAF_BREAK);
}

PSM_API void psm_adesc_stop(c_item_t *item, int adesc)
{
	if (psm_adesc_add_flags(item, adesc, PSMAF_STOPPED) & PSMAF_REMOVE_ON_STOP)
		psm_adesc_remove(item, adesc);
}

PSM_API int psm_adesc_stopped(c_item_t *item, int adesc)
{
	return (psm_adesc_get_flags(item, adesc) & PSMAF_STOPPED) != 0;
}

PSM_API void psm_adesc_unstop(c_item_t *item, int adesc)
{
	psm_adesc_rem_flags(item, adesc, PSMAF_STOPPED);
}

PSM_API unsigned int psm_adesc_add_flags(c_item_t *item, int adesc, unsigned int flags)
{
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->flags |= flags;
	return desc->flags;
}

PSM_API unsigned int psm_adesc_rem_flags(c_item_t *item, int adesc, unsigned int flags)
{
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->flags &= ~flags;
	return desc->flags;
}

PSM_API unsigned int psm_adesc_get_flags(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	unsigned int flags = desc->flags;
	ci_unfix(item);
	return flags;
}

PSM_API int psm_adesc_get_anim_index(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	int anim = desc->anim;
	ci_unfix(item);
	return anim;
}

PSM_API void psm_adesc_set_mid_weight(c_item_t *item, int adesc, float weight)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->mid_weight = weight;
	ci_unfix(item);
}

PSM_API float psm_adesc_get_mid_weight(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	float weight = desc->mid_weight;
	ci_unfix(item);
	return weight;
}

PSM_API void psm_adesc_set_wspeeds(c_item_t *item, int adesc, float start, float stop)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->wspeeds[0] = start;
	desc->wspeeds[1] = stop;
	ci_unfix(item);
}

PSM_API float psm_adesc_get_wspeed(c_item_t *item, int adesc, int index)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	float speed = desc->wspeeds[index];
	ci_unfix(item);
	return speed;
}

PSM_API float psm_adesc_get_cur_weight(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	float weight = desc->cur_weight;
	ci_unfix(item);
	return weight;
}

PSM_API bool psm_add_time(c_item_t *item, double time)
{
	bool result = false;
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	int next;
	for (int i = inst->first_adesc; i >= 0; i = next) {
		next = inst->adescs[i].next;
		if (inst->adescs[i].flags & PSMAF_BREAK)
			continue;
		if (psm_adesc_add_time(item, i, time))
			result = true;
	}
	ci_unfix(item);
	return result;
}

PSM_API void psm_adesc_set_rtime(c_item_t *item, int adesc, double time)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->rtime = 0;
	psm_adesc_add_time(item, adesc, time);
	ci_unfix(item);
}

PSM_API double psm_adesc_get_rtime(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	double time = desc->rtime;
	ci_unfix(item);
	return time;
}

PSM_API int psm_adesc_set_stop_current(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	int frame = desc->nw_frame;
	desc->stop_frame = frame;
	ci_unfix(item);
	return frame;
}

PSM_API void psm_adesc_loop_forever(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->stop_frame = -1;
	ci_unfix(item);
}

PSM_API int psm_adesc_get_nw_frame(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	int frame = desc->nw_frame;
	ci_unfix(item);
	return frame;
}

PSM_API int psm_adesc_reset_anim(c_item_t *item, int adesc, int stop_frame)
{
	ci_fix(item);
	psm_adesc_t *desc = &((psm_inst_t *)item->mem_data)->adescs[adesc];
	desc->nw_frame = 0;
	desc->frame = 0;
	int frame = psm_adesc_set_stop_frame(item, adesc, stop_frame);
	desc->nw_frame = frame;
	desc->frame = frame;
	desc->unk_20 = 0;
	ci_unfix(item);
	return frame;
}
