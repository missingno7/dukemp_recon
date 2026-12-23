// Prism skeletal models: model description, instances and animation descriptors.
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/psm.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"

static void psm_bone_set_ext(c_item_t *item, const vec3_t *position, const quat_t *rotation, const vec3_t *scale, int bone, int skeleton);

#define ALIGN4(n) (((n) + 3) & ~3)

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

// Names in a list file: relative to its directory, or absolute with a slash in front.
static inline void psm_strip_slashes(char *file)
{
	do {
		char *s = file + 1;
		do {
			s[-1] = *s;
		} while (*s++);
	} while (*file == '/');
}

PSM_API psm_info_t *psm_alloc_info(const char *name)
{
	text_parser_t parser;
	char file[64];
	c_item_t *list = 0;

	while (*name == '/')
		name++;
	const char *base = strrchr(name, '/');
	if (!base)
		base = name - 1;
	base++;
	const char *ext = strrchr(name, '.');
	if (ext < base) {
		error("<psm> error opening file %s (file doesn't have extension)", name);
		return 0;
	}
	if (strcmp(ext, ".psl") && strcmp(ext, ".pskl")) {
		*v_stpncpy(file, name, sizeof(file) - 1) = 0;
	} else {
		list = mm_precache(name);
		void *text = ci_get_mem_fix(list);
		if (!text) {
			error("<psm> failed to load psm list file %s", name);
			ci_dec_refs(list);
			return 0;
		}
		parser.set_buffer(text, list->size);
		int len = parser.read_token(file, sizeof(file));
		if (len <= 0 || len == sizeof(file)) {
			error("<psm> failed to find geometry file in %s (or file too long)", name);
			goto failed;
		}
		if (*file == '/') {
			psm_strip_slashes(file);
		} else {
			len = strlen(file) + 1;
			if (len + (base - name) >= (int)sizeof(file)) {
				error("<psm> geometry filename with path prefix too long in %s", name);
				goto failed;
			}
			memmove(file + (base - name), file, len);
			memcpy(file, name, base - name);
		}
	}

	{
	c_item_t *model = mm_precache(file);
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(model);
	if (!data) {
		error("<psm> failed to load g_data for %s", name);
		ci_dec_refs(model);
		goto failed;
	}
	psm_adata_t *adata = data->adata;
	psm_info_t *info = new psm_info_t;
	info->model = model;
	info->anim_count = adata->anim_count;
	if (!info->anim_count) {
		info->anims = 0;
	} else {
		info->anims = (psm_anim_t *)mem_sys_alloc(((info->anim_count + 7) & ~7) * sizeof(psm_anim_t));
		for (unsigned int i = 0; i < info->anim_count; i++) {
			info->anims[i].item = 0;
			info->anims[i].index = i;
		}
	}
	if (list) {
		int len;
		while ((len = parser.read_token(file, sizeof(file))) > 0 && len != sizeof(file)) {
			if (*file == '/') {
				psm_strip_slashes(file);
			} else {
				len = strlen(file) + 1;
				if (len + (base - name) >= (int)sizeof(file)) {
					error("<psm> animation filename with path prefix too long in %s", name);
					continue;
				}
				memmove(file + (base - name), file, len);
				memcpy(file, name, base - name);
			}
			if (psm_anim_add_file(info, file, 0) < 0)
				error("<psm> failed to add animation file %s (list %s)", file, name);
		}
		if (len)
			error("<pskm> failed to read animation from %s, ignoring rest of file", name);
		ci_unfix(list);
		ci_dec_refs(list);
	}
	ci_unfix(model);
	return info;
	}

failed:
	if (list) {
		ci_unfix(list);
		ci_dec_refs(list);
	}
	return 0;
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

// Makes the keys of an animation relative to the base position of the bones.
PSM_API void psm_convert_animation(psm_animation_t *anim, c_item_t *model)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(model);
	for (unsigned int s = 0; s < data->skeleton_count; s++) {
		psm_skeleton_t *skel = &data->skeletons[s];
		psm_track_t *track = &anim->tracks[s];
		for (unsigned int f = 0; f < anim->num_frames; f++) {
			for (unsigned int b = 0; b < track->bone_count; b++) {
				psm_xform_t *base = &skel->base[track->bones[b]];
				psm_xform_t *frame = &track->frames[f * track->bone_count + b];
				frame->position -= base->position;
				frame->scale -= base->scale;
			}
		}
	}
	anim->flags &= ~PSMANF_ABSOLUTE;
	ci_unfix(model);
}

PSM_API int psm_anim_find(psm_info_t *info, const char *name)
{
	for (int i = info->anim_count - 1; i >= 0; i--) {
		c_item_t *item;
		psm_animation_t *anim = psm_get_anim_fix(info, i, &item);
		if (!strcmp(name, anim->name)) {
			ci_unfix(item);
			return i;
		}
		ci_unfix(item);
	}
	return i;
}

PSM_API int psm_anim_get_frames(psm_info_t *info, int index)
{
	c_item_t *item;
	psm_animation_t *anim = psm_get_anim_fix(info, index, &item);
	int frames = anim->num_frames;
	ci_unfix(item);
	return frames;
}

PSM_API float psm_anim_get_length(psm_info_t *info, int index)
{
	c_item_t *item;
	psm_animation_t *anim = psm_get_anim_fix(info, index, &item);
	float length = anim->length;
	ci_unfix(item);
	return length;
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
		if (!stricmp(name, skel->bones[i].name))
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
			if (!stricmp(name, skel->bones[i].name))
				return (s << 16) + i;
		}
	}
	return -1;
}

#define FIX_PTR(p, type) p = (type)((char *)(p) + diff)

static void psm_inst_memmove(c_item_t *item, void *newaddr)
{
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	int diff = (char *)newaddr - (char *)inst;
	unsigned int i;

	for (i = 0; i < inst->skeleton_count; i++)
		FIX_PTR(inst->matrices[i], matrix_t *);
	for (i = 0; i < inst->part_count; i++) {
		FIX_PTR(inst->vertices[i], vec3_t *);
		FIX_PTR(inst->normals[i], vec3_t *);
	}
	FIX_PTR(inst->shaders, c_item_t **);
	FIX_PTR(inst->vertices, vec3_t **);
	FIX_PTR(inst->normals, vec3_t **);
	FIX_PTR(inst->skeleton_flags, unsigned char *);
	FIX_PTR(inst->matrices, matrix_t **);
	FIX_PTR(inst->part_flags, unsigned char *);
	mm_memcpy(newaddr, item->mem_data, item->size);
	item->mem_data = newaddr;
}

c_item_ops psm_inst_ops = {
	NULL,  // load
	NULL,  // free
	psm_inst_memmove,
	NULL,  // hw_load
	NULL,  // hw_free
	(void (*)(c_item_t *))psm_dll_unlock,
	-1,
	-1,
};

PSM_API c_item_t *psm_alloc(const char *name, const char **shaders, unsigned int num_shaders, unsigned int max_adescs)
{
	psm_info_t *info = psm_alloc_info(name);
	if (!info)
		return 0;
	c_item_t *item = psm_alloc_inst(info, shaders, num_shaders, max_adescs);
	psm_info_release(info);
	return item;
}

PSM_API c_item_t *psm_alloc_simple(const char *name, const char **shaders, unsigned int num_shaders)
{
	return psm_alloc(name, shaders, num_shaders, 1);
}

// Makes an instance: one block with the descriptors, the tables and the matrices and vertices of all parts.
PSM_API c_item_t *psm_alloc_inst(psm_info_t *info, const char **shaders, unsigned int num_shaders, unsigned int max_adescs)
{
	unsigned int i;

	info->refs++;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	c_item_t *item = mm_get_new_anitem();
	item->ci_ops = &psm_inst_ops;
	psm_dll_lock();

	unsigned int size = 0x30 + ALIGN4(data->part_count * sizeof(c_item_t *))
		+ ALIGN4(data->part_count * sizeof(vec3_t *))
		+ ALIGN4(data->part_count * sizeof(vec3_t *))
		+ ALIGN4(data->skeleton_count * sizeof(matrix_t *))
		+ ALIGN4(data->skeleton_count)
		+ ALIGN4(data->part_count)
		+ ALIGN4(max_adescs * sizeof(psm_adesc_t));
	for (i = 0; i < data->skeleton_count; i++)
		size += ALIGN4(data->skeletons[i].bone_count * sizeof(matrix_t));
	for (i = 0; i < data->part_count; i++)
		size += ALIGN4(data->parts[i].num_vertices * sizeof(vec3_t)) * 2;

	char *mptr = (char *)ci_alloc_mem(item, size);
	ci_fix(item);
	item->flags |= CIF_MEM_VALID | CIF_MEM_FIXED;
	psm_inst_t *inst = (psm_inst_t *)mptr;
	mptr += sizeof(psm_inst_t) - sizeof(inst->adescs) + ALIGN4(max_adescs * sizeof(psm_adesc_t));

	inst->skeleton_count = data->skeleton_count;
	inst->part_count = data->part_count;
	inst->info = info;
	inst->skeleton_flags = (unsigned char *)mptr;
	mptr += ALIGN4(data->skeleton_count);
	inst->matrices = (matrix_t **)mptr;
	mptr += ALIGN4(data->skeleton_count * sizeof(matrix_t *));
	inst->shaders = (c_item_t **)mptr;
	mptr += ALIGN4(data->part_count * sizeof(c_item_t *));
	inst->vertices = (vec3_t **)mptr;
	mptr += ALIGN4(data->part_count * sizeof(vec3_t *));
	inst->normals = (vec3_t **)mptr;
	mptr += ALIGN4(data->part_count * sizeof(vec3_t *));
	inst->part_flags = (unsigned char *)mptr;
	mptr += ALIGN4(data->part_count);

	for (i = 0; i < data->skeleton_count; i++) {
		psm_skeleton_t *skel = &data->skeletons[i];
		inst->matrices[i] = (matrix_t *)mptr;
		mptr += ALIGN4(skel->bone_count * sizeof(matrix_t));
		inst->skeleton_flags[i] = PSMIS_DIRTY;
	}
	for (i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];
		inst->shaders[i] = mm_precache(i < num_shaders ? shaders[i] : "specials/notfound.shd");
		inst->vertices[i] = (vec3_t *)mptr;
		mptr += ALIGN4(part->num_vertices * sizeof(vec3_t));
		inst->normals[i] = (vec3_t *)mptr;
		mptr += ALIGN4(part->num_vertices * sizeof(vec3_t));
		inst->part_flags[i] = (part->flags & PSMPF_VISIBLE) | PSMIP_DIRTY;
	}
	inst->max_adescs = max_adescs;
	for (i = 0; i < max_adescs; i++)
		inst->adescs[i].used = 0;
	inst->first_adesc = -1;

	ci_unfix(info->model);
	ci_lock(item);
	ci_unfix(item);
	return item;
}

PSM_API c_item_t *psm_alloc_inst_simple(psm_info_t *info, const char **shaders, unsigned int num_shaders)
{
	return psm_alloc_inst(info, shaders, num_shaders, 1);
}

PSM_API void psm_free(c_item_t *item)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(inst->info->model);
	for (unsigned int i = 0; i < data->part_count; i++)
		ci_dec_refs(inst->shaders[i]);
	ci_unfix(inst->info->model);
	psm_info_release(inst->info);
	ci_unfix(item);
	ci_unlock(item);
	ci_dec_refs(item);
}

PSM_API psm_info_t *psm_get_info(c_item_t *item)
{
	psm_inst_t *inst = (psm_inst_t *)ci_get_mem_nofail(item);
	return inst->info;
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

PSM_API void psm_set_static(c_item_t *item, int part)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(inst->info->model);
	data->parts[part].packet->desc = &psm_mesh_desc[1];
	ci_unfix(inst->info->model);
	ci_unfix(item);
}

PSM_API void psm_bone_get_matrix(c_item_t *item, matrix_t *matrix, unsigned int bone)
{
	unsigned int skeleton = bone >> 16;
	bone &= 0xffff;
	psm_update_skeleton(item, skeleton);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(inst->info->model);
	mult_matrix_matrix_no(matrix, data->skeletons[skeleton].matrices[bone], inst->matrices[skeleton][bone]);
	ci_unfix(item);
}

PSM_API void psm_bone_get_skel_matrix(c_item_t *item, matrix_t *matrix, int bone, int skeleton)
{
	psm_update_skeleton(item, skeleton);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(inst->info->model);
	mult_matrix_matrix_no(matrix, data->skeletons[skeleton].matrices[bone], inst->matrices[skeleton][bone]);
	ci_unfix(item);
}

PSM_API void psm_bone_comp_inv_matrix(c_item_t *item, matrix_t *inverse, unsigned int bone)
{
	matrix_t matrix;
	psm_bone_get_matrix(item, &matrix, bone);
	matrix_get_inverse(inverse, matrix);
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

PSM_API int psm_adesc_create(c_item_t *item, int index, int flags, int rem_flags)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	unsigned int i;
	for (i = 0; ; i++) {
		if (i == inst->max_adescs) {
			ci_unfix(item);
			return -1;
		}
		if (!inst->adescs[i].used)
			break;
	}
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, index, &anim_item);
	psm_adesc_t *desc = &inst->adescs[i];
	desc->next = inst->first_adesc;
	inst->first_adesc = i;
	desc->used = 1;
	desc->anim = index;
	desc->flags = flags | (PSMAF_FADE_IN | PSMAF_PLAY | PSMAF_FADE_OUT | 1);
	desc->flags &= ~rem_flags;
	desc->mid_weight = anim->mid_weight;
	desc->wspeeds[0] = anim->wspeeds[0];
	desc->wspeeds[1] = anim->wspeeds[1];
	desc->rtime = 0;
	desc->frame_time = 0;
	desc->cur_weight = 0;
	desc->frame = 0;
	desc->nw_frame = 0;
	desc->stop_frame = -1;
	psm_mark_dirty(inst, anim, PSMIS_DIRTY);
	ci_unfix(anim_item);
	ci_unfix(item);
	return i;
}

PSM_API int psm_adesc_create_simple(c_item_t *item, int anim, int flags, int add_flags)
{
	int adesc = psm_adesc_create(item, anim, flags, (~flags & 0x23) | add_flags);
	if (adesc >= 0)
		psm_adesc_set_cur_weight(item, adesc, 1.0f);
	return adesc;
}

PSM_API void psm_adesc_remove(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, inst->adescs[adesc].anim, &anim_item);
	psm_mark_dirty(inst, anim, PSMIS_DIRTY);
	int *link = &inst->first_adesc;
	while (*link != adesc)
		link = &inst->adescs[*link].next;
	*link = inst->adescs[adesc].next;
	inst->adescs[adesc].used = 0;
	ci_unfix(anim_item);
	ci_unfix(item);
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

PSM_API void psm_adesc_set_cur_weight(c_item_t *item, int adesc, float weight)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_adesc_t *desc = &inst->adescs[adesc];
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, inst->adescs[adesc].anim, &anim_item);
	psm_mark_dirty(inst, anim, PSMIS_DIRTY);
	desc->cur_weight = weight;
	ci_unfix(anim_item);
	ci_unfix(item);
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

// Moves an animation on and changes its weight. False: it has stopped.
PSM_API bool psm_adesc_add_time(c_item_t *item, int adesc, double time)
{
	bool running = true;
	bool changed = false;

	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_adesc_t *desc = &inst->adescs[adesc];
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, desc->anim, &anim_item);

	desc->rtime += time;
	if (desc->flags & PSMAF_STOPPED) {
		running = false;
	} else {
		if (!(desc->flags & PSMAF_STATE)) {
			if (desc->flags & PSMAF_FADE_IN)
				desc->flags |= PSMAF_FADING_IN;
			else if (desc->flags & PSMAF_PLAY)
				desc->flags |= PSMAF_PLAYING;
		}
		if ((desc->flags & (PSMAF_FADING_IN | PSMAF_PLAY_AFTER_FADE | PSMAF_PLAY)) == (PSMAF_FADING_IN | PSMAF_PLAY))
			desc->flags |= PSMAF_PLAYING;

		bool again;
		do {
			again = false;
			if (desc->flags & PSMAF_FADING_OUT)
				desc->flags &= ~PSMAF_FADING_IN;

			switch (desc->flags & PSMAF_STATE) {
			case PSMAF_PLAYING:
			case PSMAF_PLAYING | PSMAF_FADING_OUT:
			case PSMAF_PLAYING | PSMAF_FADING_IN: {
				double start = desc->rtime;
				bool ended = false;
				if (desc->flags & PSMAF_HOLD) {
					desc->rtime = 0;
				} else {
					for (;;) {
						if (desc->nw_frame == desc->stop_frame) {
							ended = true;
							break;
						}
						double t = desc->rtime + desc->frame_time;
						const float *length = &anim->frame_times[desc->frame];
						if (t < *length) {
							if (desc->rtime != 0) {
								changed = true;
								desc->frame_time += desc->rtime;
								desc->rtime = 0;
							}
							break;
						}
						desc->rtime = t - *length;
						desc->frame_time = 0;
						changed = true;
						if (++desc->frame == anim->num_frames)
							desc->frame = 0;
						if (++desc->nw_frame == 0x40000000)
							desc->nw_frame = 0x40000000U % anim->num_frames;
					}
				}
				if (desc->flags & PSMAF_FADING_IN) {
					double used;
					float old = desc->cur_weight;
					if ((used = start - desc->rtime) > 0) {
						desc->cur_weight += used * desc->wspeeds[0];
						if (desc->cur_weight >= desc->mid_weight) {
							desc->cur_weight = desc->mid_weight;
							if (old != desc->cur_weight)
								changed = true;
							desc->flags &= ~PSMAF_FADING_IN;
						}
					}
				} else if (desc->flags & PSMAF_FADING_OUT) {
					double used;
					float old = desc->cur_weight;
					if ((used = start - desc->rtime) > 0 && desc->cur_weight != 0.0f) {
						desc->cur_weight += used * desc->wspeeds[1];
						if (desc->cur_weight <= 0.0f) {
							desc->cur_weight = 0;
							psm_adesc_stop(item, adesc);
							running = false;
							if (old != desc->cur_weight)
								changed = true;
							again = false;
							break;
						}
					}
				}
				if (ended) {
					if (desc->flags & PSMAF_FADING_OUT) {
						desc->flags &= ~PSMAF_PLAYING;
						again = true;
					} else if (desc->flags & PSMAF_FADE_OUT) {
						desc->flags &= ~PSMAF_PLAYING;
						desc->flags |= PSMAF_FADING_OUT;
						again = true;
					} else if (desc->flags & PSMAF_FADING_IN) {
						float t = desc->rtime;
						float weight;
						if ((weight = (t == 0.0 ? 0.0f : (float)(t * desc->wspeeds[0])) + desc->cur_weight) >= desc->mid_weight) {
							if (desc->cur_weight != desc->mid_weight) {
								desc->rtime -= (desc->mid_weight - desc->cur_weight) / desc->wspeeds[0];
								desc->cur_weight = desc->mid_weight;
								changed = true;
							}
							psm_adesc_stop(item, adesc);
							running = false;
						} else {
							desc->cur_weight = weight;
							desc->rtime = 0;
							changed = true;
						}
					} else {
						psm_adesc_stop(item, adesc);
						running = false;
					}
				}
				break;
			}

			case PSMAF_FADING_IN: {
				double t = desc->rtime;
				float weight;
				if ((weight = (t == 0.0 ? 0.0f : (float)(t * desc->wspeeds[0])) + desc->cur_weight) >= desc->mid_weight) {
					if (desc->cur_weight != desc->mid_weight) {
						desc->rtime -= (desc->mid_weight - desc->cur_weight) / desc->wspeeds[0];
						desc->cur_weight = desc->mid_weight;
						changed = true;
					}
					if (desc->flags & PSMAF_PLAY) {
						desc->flags &= ~PSMAF_FADING_IN;
						desc->flags |= PSMAF_PLAYING;
						again = true;
					} else {
						psm_adesc_stop(item, adesc);
						running = false;
					}
				} else {
					desc->cur_weight = weight;
					desc->rtime = 0;
				}
				break;
			}

			case PSMAF_FADING_OUT: {
				float t = desc->rtime;
				float weight;
				if ((weight = (t == 0.0f ? 0.0f : t * desc->wspeeds[1]) + desc->cur_weight) < 0.0f) {
					if (desc->cur_weight != 0.0) {
						desc->rtime -= (0.0f - desc->cur_weight) / desc->wspeeds[1];
						desc->cur_weight = 0;
						changed = true;
					}
					psm_adesc_stop(item, adesc);
					running = false;
				} else {
					desc->cur_weight = weight;
					desc->rtime = 0;
					changed = true;
				}
				break;
			}
			}
		} while (again);

		if (changed)
			psm_mark_dirty(inst, anim, PSMIS_DIRTY | 0x40);
	}

	ci_unfix(anim_item);
	ci_unfix(item);
	return running;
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

// A negative frame counts from the end of the current pass.
PSM_API int psm_adesc_set_stop_frame(c_item_t *item, int adesc, int frame)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_adesc_t *desc = &inst->adescs[adesc];
	if (frame < 0) {
		c_item_t *anim_item;
		psm_animation_t *anim = psm_get_anim_fix(inst->info, desc->anim, &anim_item);
		frame += anim->num_frames - (unsigned int)desc->nw_frame % anim->num_frames + desc->nw_frame;
		if ((unsigned int)frame < (unsigned int)desc->nw_frame)
			frame += anim->num_frames;
		ci_unfix(anim_item);
		V_ASSERT(frame >= 0);  // condition ours
	}
	desc->stop_frame = frame;
	ci_unfix(item);
	return frame;
}

PSM_API int psm_adesc_set_stop_time(c_item_t *item, int adesc, double time)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_adesc_t *desc = &inst->adescs[adesc];
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, desc->anim, &anim_item);
	int frame = desc->nw_frame;
	time += desc->frame_time;
	unsigned int loops = (unsigned int)floor(time / anim->length);
	time -= loops * anim->length;
	frame += loops;
	unsigned int count = anim->num_frames;
	unsigned int f = (unsigned int)frame % count;
	while (time > 0) {
		if (f == count)
			f = 0;
		time -= anim->frame_times[f];
		f++;
		frame++;
	}
	ci_unfix(anim_item);
	desc->stop_frame = frame;
	ci_unfix(item);
	return frame;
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

PSM_API int psm_adesc_norm_nw_frame(c_item_t *item, int adesc)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_adesc_t *desc = &inst->adescs[adesc];
	c_item_t *anim_item;
	psm_animation_t *anim = psm_get_anim_fix(inst->info, desc->anim, &anim_item);
	int frame = (unsigned int)desc->nw_frame % anim->num_frames;
	desc->nw_frame = frame;
	ci_unfix(anim_item);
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
	desc->frame_time = 0;
	ci_unfix(item);
	return frame;
}

PSM_API void psm_update_gdata(c_item_t *item, unsigned int index)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	V_ASSERT(data);  // condition ours
	psm_part_t *part = &data->parts[index];
	int skeleton = part->skeleton;
	if (inst->part_flags[index] & PSMIP_DIRTY) {
		if (inst->skeleton_flags[skeleton] & PSMIS_DIRTY)
			psm_update_skeleton(item, skeleton);
		mult_weighted_parray(inst->vertices[index], part->vertices, part->weights, part->bones, inst->matrices[skeleton], part->num_weights, part->num_vertices);
		mult_weighted_varray(inst->normals[index], part->normals, part->weights, part->bones, inst->matrices[skeleton], part->num_weights, part->num_vertices);
		inst->part_flags[index] &= ~PSMIP_DIRTY;
	}
	ci_unfix(info->model);
	ci_unfix(item);
}

PSM_API void psm_draw(c_item_t *item, bool cull)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	for (unsigned int i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];
		if (!(inst->part_flags[i] & PSMIP_VISIBLE))
			continue;
		if (cull && !rend_sphere_visible(part->center, part->radius))
			continue;
		if (inst->part_flags[i] & PSMIP_DIRTY)
			psm_update_gdata(item, i);
		r_proto_t *p = rend_alloc_proto(1);
		p->set_packet(part->packet);
		p->set_shader(inst->shaders[i]);
		p->user[0] = item;
		p->type = G_TRIANGLE_LIST;
		rend_queue_proto(p);
	}
	ci_unfix(info->model);
	ci_unfix(item);
}

PSM_API void psm_draw_shaders(c_item_t *item, c_item_t **shaders, bool cull)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	for (unsigned int i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];
		if (!(inst->part_flags[i] & PSMIP_VISIBLE))
			continue;
		if (cull && !rend_sphere_visible(part->center, part->radius))
			continue;
		if (inst->part_flags[i] & PSMIP_DIRTY)
			psm_update_gdata(item, i);
		r_proto_t *p = rend_alloc_proto(1);
		p->set_packet(part->packet);
		p->set_shader(shaders[i]);
		p->user[0] = item;
		p->type = G_TRIANGLE_LIST;
		rend_queue_proto(p);
	}
	ci_unfix(info->model);
	ci_unfix(item);
}

// Index of the first part that the line hits, -1: none.
PSM_API int psm_collide_fast(c_item_t *item, const vec3_t &from, const vec3_t &to)
{
	float len = from.dist_squared(to);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	unsigned int i;
	for (i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];
		const vec3_t *vertices = inst->vertices[i];
		const unsigned short *indices = part->indices;
		if (inst->part_flags[i] & PSMIP_DIRTY)
			psm_update_gdata(item, i);
		for (unsigned int t = 0; t < part->num_triangles; t++) {
			int v0 = *indices++;
			int v1 = *indices++;
			int v2 = *indices++;
			vec3_t hit;
			if (compute_triangle_intersection(vertices[v0], vertices[v1], vertices[v2], from, to, &hit) && !(from.dist_squared(hit) > len))
				goto done;
		}
	}
	i = -1;
done:
	ci_unfix(info->model);
	ci_unfix(item);
	return i;
}

PSM_API bool psm_part_collide_fast(c_item_t *item, const vec3_t &from, const vec3_t &to, int index)
{
	bool result = false;
	float len = from.dist_squared(to);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	psm_part_t *part = &data->parts[index];
	if (inst->part_flags[index] & PSMIP_DIRTY)
		psm_update_gdata(item, index);
	const vec3_t *vertices = inst->vertices[index];
	const unsigned short *indices = part->indices;
	for (unsigned int t = 0; t < part->num_triangles; t++) {
		int v0 = *indices++;
		int v1 = *indices++;
		int v2 = *indices++;
		vec3_t hit;
		if (compute_triangle_intersection(vertices[v0], vertices[v1], vertices[v2], from, to, &hit)) {
			float dist = from.dist_squared(hit);
			if (!(dist > len)) {
				result = true;
				break;
			}
		}
	}
	ci_unfix(info->model);
	ci_unfix(item);
	return result;
}

// Nearest hit of a line with a part.
PSM_API bool psm_part_collide(c_item_t *item, const vec3_t &from, const vec3_t &to, int index, vec3_t *point, psm_coll_info_t *coll)
{
	bool result = false;
	float best = 6666666666666666.0f;
	vec3_t dir;
	dir = to - from;
	dir.normalize();
	float len = from.dist_squared(to);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	psm_part_t *part = &data->parts[index];
	if (inst->part_flags[index] & PSMIP_DIRTY)
		psm_update_gdata(item, index);
	const vec3_t *vertices = inst->vertices[index];
	const unsigned short *indices = part->indices;
	for (unsigned int t = 0; t < part->num_triangles; t++) {
		int v0 = *indices++;
		int v1 = *indices++;
		int v2 = *indices++;
		const vec3_t &a = vertices[v0];
		const vec3_t &b = vertices[v1];
		const vec3_t &c = vertices[v2];
		vec3_t hit;
		if (!compute_triangle_intersection(a, b, c, from, to, &hit))
			continue;
		float dist = from.dist_squared(hit);
		if (dist > len || best < dist)
			continue;
		best = dist;
		*point = hit;
		if (coll) {
			vec3_t p, on_plane, d, e1, e2, n;
			vec4_t plane;
			int u, v;

			p = hit - dir;
			points_compute_equation(a, c, b, &plane, 0.01f);
			get_plane_normal_point(p, plane, &on_plane, 0);
			coll->dist = vec3_dist(p, on_plane);
			coll->part = index;
			coll->hit = hit;
			coll->v[0] = v0;
			coll->v[1] = v1;
			coll->v[2] = v2;
			coll->surface = part->surfaces[t];

			// position of both points in the triangle, seen along the largest axis of its normal
			d = hit - a;
			e1 = b - a;
			e2 = c - a;
			vec3_cross(&n, e1, e2);
			float nx = (float)fabs(n[0]);
			float ny = (float)fabs(n[1]);
			float nz = (float)fabs(n[2]);
			if (nx >= ny && nx >= nz) {
				u = 1;
				v = 2;
			} else if (ny >= nx && ny >= nz) {
				u = 0;
				v = 2;
			} else {
				u = 0;
				v = 1;
			}
			float det = e2[v] * e1[u] - e1[v] * e2[u];
			coll->uv[0] = (e2[v] * d[u] - d[v] * e2[u]) * (1.0f / det);
			coll->uv[1] = (d[v] * e1[u] - e1[v] * d[u]) * (1.0f / det);
			d = on_plane - a;
			det = e2[v] * e1[u] - e1[v] * e2[u];
			coll->point_uv[0] = (e2[v] * d[u] - d[v] * e2[u]) * (1.0f / det);
			coll->point_uv[1] = (d[v] * e1[u] - e1[v] * d[u]) * (1.0f / det);
		}
		result = true;
	}
	ci_unfix(info->model);
	ci_unfix(item);
	return result;
}

// Farthest hit of a line with a part.
PSM_API bool psm_part_collide_max(c_item_t *item, const vec3_t &from, const vec3_t &to, int index, vec3_t *point, psm_coll_info_t *coll)
{
	bool result = false;
	float best = 0.0f;
	vec3_t dir;
	dir = to - from;
	dir.normalize();
	float len = from.dist_squared(to);
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	psm_part_t *part = &data->parts[index];
	if (inst->part_flags[index] & PSMIP_DIRTY)
		psm_update_gdata(item, index);
	const vec3_t *vertices = inst->vertices[index];
	const unsigned short *indices = part->indices;
	for (unsigned int t = 0; t < part->num_triangles; t++) {
		int v0 = *indices++;
		int v1 = *indices++;
		int v2 = *indices++;
		const vec3_t &a = vertices[v0];
		const vec3_t &b = vertices[v1];
		const vec3_t &c = vertices[v2];
		vec3_t hit;
		if (!compute_triangle_intersection(a, b, c, from, to, &hit))
			continue;
		float dist = from.dist_squared(hit);
		if (dist > len || best > dist)
			continue;
		best = dist;
		*point = hit;
		if (coll) {
			vec3_t p, on_plane, d, e1, e2, n;
			vec4_t plane;
			int u, v;

			p = hit - dir;
			points_compute_equation(a, c, b, &plane, 0.01f);
			get_plane_normal_point(p, plane, &on_plane, 0);
			coll->dist = vec3_dist(p, on_plane);
			coll->part = index;
			coll->hit = hit;
			coll->v[0] = v0;
			coll->v[1] = v1;
			coll->v[2] = v2;
			coll->surface = part->surfaces[t];

			// position of both points in the triangle, seen along the largest axis of its normal
			d = hit - a;
			e1 = b - a;
			e2 = c - a;
			vec3_cross(&n, e1, e2);
			float nx = (float)fabs(n[0]);
			float ny = (float)fabs(n[1]);
			float nz = (float)fabs(n[2]);
			if (nx >= ny && nx >= nz) {
				u = 1;
				v = 2;
			} else if (ny >= nx && ny >= nz) {
				u = 0;
				v = 2;
			} else {
				u = 0;
				v = 1;
			}
			float det = e2[v] * e1[u] - e1[v] * e2[u];
			coll->uv[0] = (e2[v] * d[u] - d[v] * e2[u]) * (1.0f / det);
			coll->uv[1] = (d[v] * e1[u] - e1[v] * d[u]) * (1.0f / det);
			d = on_plane - a;
			det = e2[v] * e1[u] - e1[v] * e2[u];
			coll->point_uv[0] = (e2[v] * d[u] - d[v] * e2[u]) * (1.0f / det);
			coll->point_uv[1] = (d[v] * e1[u] - e1[v] * d[u]) * (1.0f / det);
		}
		result = true;
	}
	ci_unfix(info->model);
	ci_unfix(item);
	return result;
}

// Follows the model with a point found by psm_part_collide.
PSM_API void psm_update_coll_info(c_item_t *item, psm_coll_info_t *coll)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	V_ASSERT(data);  // condition ours
	V_ASSERT(coll->part < inst->part_count);  // condition ours
	if (inst->part_flags[coll->part] & PSMIP_DIRTY)
		psm_update_gdata(item, coll->part);
	const vec3_t *vertices = inst->vertices[coll->part];
	vec3_t a, b, e1, e2;
	e1 = vertices[coll->v[1]] - vertices[coll->v[0]];
	e2 = vertices[coll->v[2]] - vertices[coll->v[0]];
	a = e1 * coll->uv[0];
	b = e2 * coll->uv[1];
	coll->hit = a + b;
	coll->hit += vertices[coll->v[0]];
	vec3_cross(&coll->normal, b, a);
	vec3_normalize_fast(&coll->normal, coll->normal);
	a = e1 * coll->point_uv[0];
	b = e2 * coll->point_uv[1];
	coll->point = a + b;
	coll->point += vertices[coll->v[0]];
	coll->point += coll->normal * coll->dist;
	ci_unfix(info->model);
	ci_unfix(item);
}

PSM_API void psm_bone_set_ext_pos(c_item_t *item, const vec3_t *position, unsigned int bone)
{
	psm_bone_set_ext(item, position, 0, 0, bone & 0xffff, bone >> 16);
}

// Sets the parts of the additional movement of a bone that are given.
static void psm_bone_set_ext(c_item_t *item, const vec3_t *position, const quat_t *rotation, const vec3_t *scale, int bone, int skeleton)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	psm_skeleton_t *skel = &data->skeletons[skeleton];
	if (position)
		skel->ext[bone].position = *position;
	if (rotation)
		skel->ext[bone].rotation = *rotation;
	if (scale)
		skel->ext[bone].scale = *scale;
	inst->skeleton_flags[skeleton] |= PSMIS_DIRTY;
	psm_update_skeleton(item, skeleton);
	for (unsigned int i = 0; i < skel->part_count; i++) {
		int part = skel->parts[i];
		inst->part_flags[part] |= PSMIP_DIRTY;
	}
	ci_unfix(info->model);
	ci_unfix(item);
}

PSM_API void psm_bone_set_ext_skel_pos(c_item_t *item, const vec3_t *position, int bone, int skeleton)
{
	psm_bone_set_ext(item, position, 0, 0, bone, skeleton);
}

PSM_API void psm_bone_set_ext_rot(c_item_t *item, const quat_t *rotation, unsigned int bone)
{
	psm_bone_set_ext(item, 0, rotation, 0, bone & 0xffff, bone >> 16);
}

PSM_API void psm_bone_set_ext_skel_rot(c_item_t *item, const quat_t *rotation, int bone, int skeleton)
{
	psm_bone_set_ext(item, 0, rotation, 0, bone, skeleton);
}

PSM_API void psm_bone_set_ext_scale(c_item_t *item, const vec3_t *scale, unsigned int bone)
{
	psm_bone_set_ext(item, 0, 0, scale, bone & 0xffff, bone >> 16);
}

PSM_API void psm_bone_set_ext_skel_scale(c_item_t *item, const vec3_t *scale, int bone, int skeleton)
{
	psm_bone_set_ext(item, 0, 0, scale, bone, skeleton);
}

// The tags are pairs of strings: name and value.
PSM_API const char *psm_get_user_tag(c_item_t *item, const char *name)
{
	const char *result = "";
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	int len = data->user_tags_len;
	const char *tag = data->user_tags;
	while (len > 0) {
		if (!stricmp(name, tag)) {
			result = tag + strlen(tag) + 1;
			break;
		}
		int n = strlen(tag) + 1;
		tag += n;
		len -= n;
		n = strlen(tag) + 1;
		len -= n;
		tag += n;
	}
	ci_unfix(info->model);
	ci_unfix(item);
	return result;
}

PSM_API void psm_get_part_bsphere(c_item_t *item, int part, vec3_t *center, float *radius)
{
	ci_fix(item);
	psm_inst_t *inst = (psm_inst_t *)item->mem_data;
	psm_info_t *info = inst->info;
	psm_data_t *data = (psm_data_t *)ci_get_mem_fix(info->model);
	*center = data->parts[part].center;
	*radius = data->parts[part].radius;
	ci_unfix(info->model);
	ci_unfix(item);
}
