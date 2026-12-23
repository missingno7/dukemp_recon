// Shared by the two files of the models (psm_info.cpp, psm.cpp). File name ours.
#ifndef PSM_ANIM_H
#define PSM_ANIM_H

// Description of an animation: in its own item or in the one of the model. *item stays fixed.
inline psm_animation_t *psm_get_anim_fix(psm_info_t *info, int index, c_item_t **item)
{
	psm_animation_t *anim;
	*item = info->anims[index].item;
	if (*item) {
		anim = &((psm_adata_t *)ci_get_mem_fix(*item))->anims[info->anims[index].index];
	} else {
		*item = info->model;
		anim = &((psm_data_t *)ci_get_mem_fix(*item))->adata->anims[info->anims[index].index];
	}
	if (anim->flags & PSMANF_ABSOLUTE)
		psm_convert_animation(anim, info->model);
	return anim;
}

// Marks everything that an animation moves.
inline void psm_mark_dirty(psm_inst_t *inst, psm_animation_t *anim, int flags)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(inst->info->model);
	for (unsigned int s = 0; s < inst->skeleton_count; s++) {
		psm_skeleton_t *skel = &data->skeletons[s];
		if (anim->tracks[s].bone_count) {
			inst->skeleton_flags[s] |= flags;
			for (unsigned int i = 0; i < skel->part_count; i++) {
				int part = skel->parts[i];
				inst->part_flags[part] |= PSMIP_DIRTY;
			}
		}
	}
}

#endif
