#include "pmd/pmd_export.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "p3/p3_asm.h"
#include "p3/if_message.h"
#include <string.h>

static void pmd_inst_memfree(c_item_t *item)
{
	model_inst_t *inst = (model_inst_t *)item->mem_data;

	for (unsigned int ii = 0; ii < inst->num_parts; ii++) {
		if (inst->shaders[ii])
			ci_dec_refs(inst->shaders[ii]);
	}
	ci_dec_refs(inst->model_data_item);
	citem_gen_mem_free(item);
}

static void pmd_inst_destroy(c_item_t *item)
{
	pmd_dll_unlock();
}

#define FIX_PTR(p, type) p = (type)((char *)(p) + diff)

static void pmd_inst_memmove(c_item_t *item, void *newaddr)
{
	model_inst_t *inst = (model_inst_t *)newaddr;
	int diff = (char *)newaddr - (char *)item->mem_data;
	unsigned int ii;

	mm_memcpy(newaddr, item->mem_data, item->size);

	item->mem_data = newaddr;

	FIX_PTR(inst->shaders, c_item_t **);
	FIX_PTR(inst->vertices, vec3_t **);
	FIX_PTR(inst->normals, vec3_t **);
	FIX_PTR(inst->centers, vec3_t *);
	FIX_PTR(inst->radiuses, float *);
	FIX_PTR(inst->part_visible, bool *);

	for (ii = 0; ii < inst->num_parts; ii++) {
		FIX_PTR(inst->vertices[ii], vec3_t *);
		FIX_PTR(inst->normals[ii], vec3_t *);
	}
}

c_item_ops pmd_inst_ops = {
	NULL,  // load
	pmd_inst_memfree,
	pmd_inst_memmove,
	NULL,  // hw_load
	NULL,  // hw_free
	pmd_inst_destroy,
	-1,
	-1,
};

// Not matched: vec3_t::lerp is hand-written x87 code in the original, see pmd/engine_inline.h.
c_item_t *pmd_alloc(const char *model_name, const char *shader_names)
{
	c_item_t *model_data_item;
	c_item_t *model_item;
	pmd_header_t *hdr;
	model_inst_t *inst;
	const char *s_name;
	vec3_t *wrk_ver;
	vec3_t *wrk_norm;
	char *mptr;
	unsigned int size;
	unsigned int ii;

	while (*model_name == '/')
		model_name++;

	model_data_item = mm_precache(model_name);
	if (!model_data_item) {
		error("<pmd> error creating item \"%s\"", model_name);
		return NULL;
	}
	if (!(hdr = (pmd_header_t *)model_data_item->get_mem_fix())) {
		error("<pmd> error caching \"%s\"", model_name);
		ci_dec_refs(model_data_item);
		return NULL;
	}

	size = sizeof(model_inst_t);
	for (ii = 0; ii < hdr->num_parts; ii++)
		size += hdr->parts[ii].num_vertices * sizeof(vec3_t) * 2;
	size += hdr->num_parts * (sizeof(c_item_t *) + sizeof(vec3_t *) * 2 + sizeof(vec3_t) + sizeof(float) + sizeof(bool));

	model_item = mm_get_new_anitem();
	model_item->flags |= CIF_ANONYMOUS;
	model_item->ci_ops = &pmd_inst_ops;

	inst = (model_inst_t *)ci_alloc_mem_fix(model_item, size);
	if (!inst) {
		error("<pmd> cannot allocate instance of %s", model_name);
		model_data_item->unfix(1);
		ci_dec_refs(model_data_item);
		ci_dec_refs(model_item);
		return NULL;
	}

	model_item->flags |= CIF_MEM_VALID | CIF_KEEP;

	inst->model_data_item = model_data_item;
	inst->model_item = model_item;
	inst->num_parts = hdr->num_parts;

	inst->init();

	mptr = (char *)inst + sizeof(model_inst_t);
	inst->shaders = (c_item_t **)mptr;
	mptr += hdr->num_parts * sizeof(c_item_t *);
	inst->vertices = (vec3_t **)mptr;
	mptr += hdr->num_parts * sizeof(vec3_t *);
	inst->normals = (vec3_t **)mptr;
	mptr += hdr->num_parts * sizeof(vec3_t *);
	inst->centers = (vec3_t *)mptr;
	mptr += hdr->num_parts * sizeof(vec3_t);
	inst->radiuses = (float *)mptr;
	mptr += hdr->num_parts * sizeof(float);
	inst->part_visible = (bool *)mptr;
	mptr += hdr->num_parts * sizeof(bool);

	memset(inst->shaders, 0, hdr->num_parts * sizeof(c_item_t *));

	s_name = shader_names;
	inst->model_data = hdr;
	for (ii = 0; ii < hdr->num_parts; ii++) {
		wrk_ver = (vec3_t *)mptr;
		mptr += hdr->parts[ii].num_vertices * sizeof(vec3_t);
		wrk_norm = (vec3_t *)mptr;
		mptr += hdr->parts[ii].num_vertices * sizeof(vec3_t);

		if (!*s_name) {
			inst->shaders[ii] = mm_precache("specials/notfound.shd");
		} else {
			while (*s_name == '/')
				s_name++;
			inst->shaders[ii] = mm_precache(s_name);

			if (!inst->shaders[ii]->size) {
				ci_dec_refs(inst->shaders[ii]);
				error("<pmd> cannot load shader of %s", s_name);
				inst->shaders[ii] = mm_precache("specials/notfound.shd");
			}
			s_name += strlen(s_name) + 1;
		}
		inst->vertices[ii] = wrk_ver;
		inst->normals[ii] = wrk_norm;

		inst->centers[ii].lerp(hdr->min, hdr->max, 0.5f);
		inst->radiuses[ii] = vec3_dist(hdr->min, hdr->max) * 0.5f;
		inst->part_visible[ii] = true;
		inst->first_idx = 0;
		inst->fill_vertices(ii);
	}

	inst->active_animation = 0;
	inst->animation_time = hdr->animations[0].animation_time;
	inst->animation_frames = hdr->animations[0].num_frames;

	model_item->lock(1);
	model_item->unfix(1);
	model_data_item->unfix(1);

	pmd_dll_lock();
	return model_item;
}

void pmd_free(c_item_t *model_item)
{
	model_item->unlock(1);
	ci_dec_refs(model_item);
}

void pmd_inst_inc_refs(c_item_t *item)
{
	ci_inc_refs(item);
	item->lock(1);
}

// mem_data of an instance is fixed, or has been fixed by the caller
#define INST(item) ((model_inst_t *)(item)->mem_data)

void pmd_draw(c_item_t *model_item)
{
	model_item->fix(1);
	INST(model_item)->draw_model();
	model_item->unfix(1);
}

void pmd_draw_shaders(c_item_t *model_item, c_item_t **shaders, bool cull_parts)
{
	model_item->fix(1);
	INST(model_item)->draw_model_shaders(shaders, cull_parts);
	model_item->unfix(1);
}

void pmd_draw_culled(c_item_t *model_item, vptrlist_t *llist)
{
	model_item->fix(1);
	INST(model_item)->draw_model_culled(llist);
	model_item->unfix(1);
}

void pmd_draw_part(c_item_t *model_item, int part_idx)
{
	model_item->fix(1);
	INST(model_item)->draw_model_part(part_idx);
	model_item->unfix(1);
}

void pmd_draw_part_shader(c_item_t *model_item, int part_idx, c_item_t *shader, bool cull_part)
{
	model_item->fix(1);
	INST(model_item)->draw_model_part_shader(part_idx, shader, cull_part);
	model_item->unfix(1);
}

void pmd_draw_part_culled(c_item_t *model_item, int part_idx, vptrlist_t *llist)
{
	model_item->fix(1);
	INST(model_item)->draw_model_part_culled(part_idx, llist);
	model_item->unfix(1);
}

int pmd_find_anim_name(c_item_t *model_item, const char *anim_name)
{
	int ret;

	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	ret = inst->find_anim_name(anim_name);
	model_item->unfix(1);
	return ret;
}

const char *pmd_get_anim_name(c_item_t *model_item, int anim_index)
{
	const char *ret;

	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	ret = inst->get_anim_name(anim_index);
	model_item->unfix(1);
	return ret;
}

void pmd_set_anim_index(c_item_t *model_item, int anim_index)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	inst->set_anim_index(anim_index);
	model_item->unfix(1);
}

void pmd_set_anim_index_timed(c_item_t *model_item, int anim_index, float anim_time)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	inst->set_anim_index_timed(anim_index, anim_time);
	model_item->unfix(1);
}

float pmd_get_anim_time(c_item_t *model_item, int anim_index)
{
	model_inst_t *inst = INST(model_item);
	pmd_header_t *hdr = (pmd_header_t *)inst->model_data_item->get_mem();
	return hdr->animations[anim_index].animation_time;
}

int pmd_get_anim_count(c_item_t *model_item)
{
	model_inst_t *inst = INST(model_item);
	pmd_header_t *hdr = (pmd_header_t *)inst->model_data_item->get_mem();
	return hdr->num_animations;
}

int pmd_find_part_name(c_item_t *model_item, const char *part_name)
{
	int ret;

	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	ret = inst->find_part_name(part_name);
	model_item->unfix(1);
	return ret;
}

const char *pmd_get_part_name(c_item_t *model_item, int part_index)
{
	const char *ret;

	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	ret = inst->get_part_name(part_index);
	model_item->unfix(1);
	return ret;
}

int pmd_get_part_count(c_item_t *model_item)
{
	int ret;

	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	ret = inst->get_part_count();
	model_item->unfix(1);
	return ret;
}

void pmd_play(c_item_t *model_item, unsigned int flags)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	if (inst->model_data->num_frames > 1)
		inst->play(flags);
	model_item->unfix(1);
}

void pmd_play_timed(c_item_t *model_item, float anim_time, unsigned int flags)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	if (inst->model_data->num_frames > 1) {
		inst->set_anim_index_timed(inst->active_animation, anim_time);
		inst->play(flags);
	}
	model_item->unfix(1);
}

void pmd_play_idx(c_item_t *model_item, int anim_index, unsigned int flags)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	if (inst->model_data->num_frames > 1) {
		inst->set_anim_index(anim_index);
		inst->play(flags);
	}
	model_item->unfix(1);
}

void pmd_play_idx_timed(c_item_t *model_item, int anim_index, float anim_time, unsigned int flags)
{
	model_item->fix(1);
	model_inst_t *inst = INST(model_item);
	if (inst->model_data->num_frames > 1) {
		inst->set_anim_index_timed(anim_index, anim_time);
		inst->play(flags);
	}
	model_item->unfix(1);
}

void pmd_stop(c_item_t *model_item)
{
	model_inst_t *inst = INST(model_item);
	inst->stopped = true;
}

bool pmd_stopped(c_item_t *model_item)
{
	model_inst_t *inst = INST(model_item);
	return inst->stopped;
}

int pmd_get_anim_frame_count(c_item_t *model_item, unsigned int anim_index)
{
	model_inst_t *inst = INST(model_item);
	pmd_header_t *hdr = (pmd_header_t *)inst->model_data_item->get_mem();
	return hdr->animations[anim_index].num_frames;
}

void pmd_set_anim_frame(c_item_t *model_item, unsigned int frame_index)
{
	model_item->fix(1);
	INST(model_item)->set_anim_frame(frame_index);
	model_item->unfix(1);
}

void pmd_add_flags(c_item_t *model_item, unsigned int flags)
{
	model_inst_t *inst = INST(model_item);
	inst->flags |= flags;
}

void pmd_clear_flags(c_item_t *model_item, unsigned int flags)
{
	model_inst_t *inst = INST(model_item);
	inst->flags &= ~flags;
}

void pmd_update_time(c_item_t *model_item, float time_delta)
{
	model_inst_t *inst = INST(model_item);
	if (!inst->stopped)
		inst->model_time += time_delta;
}

void pmd_set_time(c_item_t *model_item, float time)
{
	model_inst_t *inst = INST(model_item);
	inst->model_time = time;
}

void pmd_set_shader_by_name(c_item_t *model_item, const char *shader, int part)
{
	c_item_t *item = mm_precache(shader);
	if (item->size)
		pmd_set_shader(model_item, item, part);
	else
		ci_dec_refs(item);
}

void pmd_set_shader(c_item_t *model_item, c_item_t *shader, int part)
{
	ci_dec_refs(INST(model_item)->shaders[part]);
	INST(model_item)->shaders[part] = shader;
}

void pmd_get_bbox(c_item_t *model_item, vec3_t *bbox)
{
	model_inst_t *inst = INST(model_item);
	pmd_header_t *hdr = (pmd_header_t *)inst->model_data_item->get_mem();
	V3_SUB(*bbox, hdr->max, hdr->min);
}

int pmd_get_active_anim(c_item_t *model_item)
{
	model_inst_t *inst = INST(model_item);
	return inst->active_animation;
}

void pmd_show_part(c_item_t *model_item, int part, bool visible)
{
	model_inst_t *inst = INST(model_item);
	inst->part_visible[part] = visible;
}

bool pmd_collide(c_item_t *model_item, const vec3_t &point1, const vec3_t &point2, vec3_t *intersec)
{
	model_inst_t *inst = INST(model_item);
	return inst->collide(point1, point2, intersec);
}

bool pmd_collide_fast(c_item_t *model_item, const vec3_t &point1, const vec3_t &point2)
{
	model_inst_t *inst = INST(model_item);
	return inst->collide_fast(point1, point2);
}

bool pmd_collide_part(int part_idx, c_item_t *model_item, const vec3_t &point1, const vec3_t &point2, vec3_t *intersec)
{
	model_inst_t *inst = INST(model_item);
	return inst->collide_part(part_idx, point1, point2, intersec);
}

bool pmd_collide_part_fast(int part_idx, c_item_t *model_item, const vec3_t &point1, const vec3_t &point2)
{
	model_inst_t *inst = INST(model_item);
	return inst->collide_part_fast(part_idx, point1, point2);
}

void pmd_get_point(c_item_t *model_item, int part, int index1, int index2, int index3, const vec2_t &offset, vec3_t *pos, vec3_t *normal)
{
	INST(model_item)->get_point(part, index1, index2, index3, offset, pos, normal);
}

void pmd_get_collide_triangle(c_item_t *model_item, int *part, int *index1, int *index2, int *index3, vec2_t *offset)
{
	model_inst_t *inst = INST(model_item);
	inst->get_collide_triangle(part, index1, index2, index3, offset);
}

unsigned short pmd_get_collide_tri_tag(c_item_t *model_item)
{
	model_inst_t *inst = INST(model_item);
	return inst->pmd_get_collide_tri_tag();
}

const char *pmd_get_user_tag(c_item_t *model_item, const char *tag_name)
{
	model_inst_t *inst = INST(model_item);
	return inst->pmd_get_user_tag(tag_name);
}
