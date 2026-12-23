// not matched: about 1500 of 1799 bytes: other registers, frame slots and unrolling of the copies. Behaviour: read line by line against the original (every call with its arguments, both allocations, the wrap of the next frame, the order of the matrix products): the same
// unit: src/psm/psm.cpp
// before: PSM_API void psm_update_gdata(c_item_t *item, unsigned int index)
#include "p3/p3_asm.h"

inline vec3_t vec3_t::operator*(const vec3_t &v) const
{
	vec3_t r;
	r.dp()[0] = dp()[0] * v.dp()[0];
	r.dp()[1] = dp()[1] * v.dp()[1];
	r.dp()[2] = dp()[2] * v.dp()[2];
	return r;
}

PSM_API void psm_update_skeleton(c_item_t *item, int skeleton)
{
	unsigned int i;

	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	psm_skeleton_t *skel = &data->skeletons[skeleton];
	matrix_t *matrices = inst->matrices[skeleton];
	quat_t *scale_rotations = (quat_t *)_alloca(skel->bone_count * sizeof(quat_t));
	vec3_t *scales = (vec3_t *)_alloca(skel->bone_count * sizeof(vec3_t));
	quat_t *rotations = (quat_t *)_alloca(skel->bone_count * sizeof(quat_t));
	vec3_t *positions = (vec3_t *)_alloca(skel->bone_count * sizeof(vec3_t));

	if (inst->skeleton_flags[skeleton] & PSMIS_DIRTY) {
		for (i = 0; i < skel->bone_count; i++) {
			scale_rotations[i] = skel->ext[i].scale_rotation * skel->base[i].scale_rotation;
			scales[i] = skel->base[i].scale * skel->ext[i].scale;
			rotations[i] = skel->ext[i].rotation * skel->base[i].rotation;
			positions[i] = skel->ext[i].position + skel->base[i].position;
		}

		int a = inst->first_adesc;
		while (a >= 0) {
			psm_adesc_t *desc = &inst->adescs[a];
			c_item_t *anim_item;
			psm_animation_t *anim = psm_get_anim_fix(info, desc->anim, &anim_item);
			float t = desc->frame_time / anim->frame_times[desc->frame];
			psm_track_t *track = &anim->tracks[skeleton];
			for (unsigned int b = 0; b < track->bone_count; b++) {
				unsigned int bone = track->bones[b];
				psm_xform_t *base = &skel->base[bone];
				unsigned int frame = desc->frame;
				unsigned int next = frame + 1;
				if (next >= anim->num_frames)
					next = 0;
				psm_xform_t *from = &track->frames[track->bone_count * frame + b];
				psm_xform_t *to = &track->frames[track->bone_count * next + b];
				quat_t scale_rotation, rotation, q;
				vec3_t scale, position;

				scale_rotation.slerp(from->scale_rotation, to->scale_rotation, t);
				q.slerp(base->scale_rotation, scale_rotation, desc->cur_weight);
				scale_rotation.rdiv(q, base->scale_rotation);
				rotation.slerp(from->rotation, to->rotation, t);
				q.slerp(base->rotation, rotation, desc->cur_weight);
				rotation.rdiv(q, base->rotation);
				scale.lerp(from->scale, to->scale, t);
				scale *= desc->cur_weight;
				position.lerp(from->position, to->position, t);
				position *= desc->cur_weight;

				scale_rotations[bone].rmul(scale_rotation, scale_rotations[bone]);
				rotations[bone].rmul(rotation, rotations[bone]);
				scales[bone] += scale;
				positions[bone] += position;
			}
			ci_unfix(anim_item);
			a = desc->next;
		}

		for (i = 0; i < skel->bone_count; i++) {
			matrix_t m;
			scale_rotations[i].get_imatrix(&matrices[i]);
			matrices[i].rscale(scales[i]);
			scale_rotations[i].get_matrix(&m);
			matrices[i] *= m;
			rotations[i].get_matrix(&m);
			matrices[i] *= m;
			matrices[i].rscale(vec3_t(skel->scales[i], skel->scales[i], skel->scales[i]));
			matrices[i].rtranslate(positions[i]);
			if (skel->parents[i] != 0xff)
				mult_matrix_matrix_lo(&matrices[i], matrices[i], matrices[skel->parents[i]]);
		}
		for (i = 0; i < skel->bone_count; i++)
			matrices[i].mult_left(skel->inv_matrices[i]);
		inst->skeleton_flags[skeleton] &= ~PSMIS_DIRTY;
	}
	ci_unfix(info->model);
	ci_unfix(item);
}
