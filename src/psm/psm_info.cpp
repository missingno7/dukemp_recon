// Prism skeletal models: the description of a model and its animations.
// A file of its own (PROVEN): its strings (0xbee4-0xc0bb) stand in front of the data of psm.cpp (0xc0bc), and the data of an object comes before its strings.
// The Rich header counts five C++ objects, and only as two files both give the original place of ci_unfix and ci_get_mem_fix (0x7070, 0x70a0). The border lies
// between psm_anim_get_length (0x2790) and psm_inst_memmove (0x2b70). File name ours.
#include <malloc.h>
#include <math.h>
#include <string.h>
#include "plugins/plugin.h"
#include "plugins/psm.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"
#include "psm_anim.h"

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
