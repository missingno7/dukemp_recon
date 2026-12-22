#include "pmd/pmd_model.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "p3/p3_asm.h"
#include <math.h>
#include <string.h>

// global operators of the engine heap: basedefs.h of the original
inline void *operator new(unsigned int size) { return mem_sys_alloc(size); }
inline void operator delete(void *addr) { mem_sys_free(addr); }

model_inst_t::model_inst_t(void)
{
	init();
}

model_inst_t::~model_inst_t(void)
{
}

void model_inst_t::init(void)
{
	model_time = 0.0;
	last_time = -1.0;
	stopped = true;
	first_idx = 0;
	second_idx = 0;
	time_coef = 1.0f;
	active_animation = 0;
	flags = 0;
}

inline void model_inst_t::draw(int part_idx, int do_lerp, vptrlist_t *light_list, c_item_t *shader)
{
	pmd_part_t *part = &model_data->parts[part_idx];

	if (do_lerp == 1)
		lerp_vertices(part_idx);
	else if (do_lerp == 2)
		fill_vertices(part_idx);

	r_proto_t *p = rend_alloc_proto(1);
	p->set_packet(part->rpacket);
	p->set_shader(shader ? shader : shaders[part_idx]);
	p->user[0] = model_item;
	p->type = G_TRIANGLE_LIST;
	p->flags |= 0x18;
	if (light_list) {
		p->flags = 0x20;
		p->user[1] = light_list;
	}
	rend_queue_proto(p);
}

void model_inst_t::draw_model(void)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	for (unsigned int ii = 0; ii < model_data->num_parts; ii++) {
		if (part_visible[ii] && (model_data->parts[ii].flags & PMD_PART_VALID))
			draw(ii, do_lerp, NULL, NULL);
	}
}

void model_inst_t::draw_model_shaders(c_item_t **shaders_, bool cull_parts)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	for (unsigned int ii = 0; ii < model_data->num_parts; ii++) {
		if (part_visible[ii] && (model_data->parts[ii].flags & PMD_PART_VALID)) {
			if (!cull_parts || rend_sphere_visible(centers[ii], radiuses[ii]))
				draw(ii, do_lerp, NULL, shaders_[ii]);
		}
	}
}

void model_inst_t::draw_model_culled(vptrlist_t *light_list)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	for (unsigned int ii = 0; ii < model_data->num_parts; ii++) {
		if (part_visible[ii] && (model_data->parts[ii].flags & PMD_PART_VALID)) {
			if (rend_sphere_visible(centers[ii], radiuses[ii]))
				draw(ii, do_lerp, light_list, NULL);
		}
	}
}

void model_inst_t::draw_model_part(int part_idx)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	if (part_visible[part_idx] && (model_data->parts[part_idx].flags & PMD_PART_VALID))
		draw(part_idx, do_lerp, NULL, NULL);
}

void model_inst_t::draw_model_part_shader(int part_idx, c_item_t *shader, bool cull_part)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	if (part_visible[part_idx] && (model_data->parts[part_idx].flags & PMD_PART_VALID)) {
		if (!cull_part || rend_sphere_visible(centers[part_idx], radiuses[part_idx]))
			draw(part_idx, do_lerp, NULL, shader);
	}
}

void model_inst_t::draw_model_part_culled(int part_idx, vptrlist_t *light_list)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	int do_lerp = 0;

	if (!stopped && last_time != model_time) {
		compute_lerp_data();
		if (stopped)
			do_lerp = 2;
		else
			do_lerp = 1;
		last_time = model_time;
	}

	if (part_visible[part_idx] && (model_data->parts[part_idx].flags & PMD_PART_VALID)) {
		if (rend_sphere_visible(centers[part_idx], radiuses[part_idx]))
			draw(part_idx, do_lerp, light_list, NULL);
	}
}

void model_inst_t::set_anim_frame(int frame_index)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	stopped = true;
	first_idx = model_data->animations[active_animation].frames[frame_index];

	for (unsigned int ii = 0; ii < model_data->num_parts; ii++) {
		if (model_data->parts[ii].flags & PMD_PART_VALID)
			fill_vertices(ii);
	}
}

void model_inst_t::compute_lerp_data(void)
{
	pmd_animation_t *anim = &model_data->animations[active_animation];
	float anim_time = animation_time;
	int frame = animation_frames - 1;
	float *times = anim->times + frame;

	if (!(flags & PMD_PLAY_LOOP)) {
		if (anim_time - *times < model_time) {
			set_anim_frame(frame);
			return;
		}
	} else if (model_time > anim_time) {
		int cnt = (int)(model_time / anim_time);
		model_time -= cnt * anim_time;
	}

	if (time_coef != 1.0) {
		while (anim_time > model_time) {
			anim_time -= *times-- * time_coef;
			frame--;
			if (frame < 0)
				break;
		}
	} else {
		while (anim_time > model_time) {
			anim_time -= *times--;
			frame--;
			if (frame < 0) {
				anim_time = 0.0f;
				break;
			}
		}
	}

	int cur = (frame + 1) % animation_frames;
	first_idx = anim->frames[cur];
	int next = (cur + 1) % animation_frames;
	float delta = anim->times[cur];
	delta *= time_coef;
	second_idx = anim->frames[next];
	lerp_coef = ((float)model_time - anim_time) / delta;
}

// Not matched: vec3_t::lerp is hand-written x87 code in the original, see pmd/engine_inline.h.
void model_inst_t::lerp_vertices(int part)
{
	int num_vertices = model_data->parts[part].num_vertices;
	pmd_packed_data_t *first_frame = model_data->frames[part] + first_idx * num_vertices;
	pmd_packed_data_t *second_frame = model_data->frames[part] + second_idx * num_vertices;
	vec3_t *cur_vert = vertices[part];
	vec3_t *cur_norm = normals[part];
	vec3_t c_low, c_high;

	c_low = model_data->compresion * (1.0f - lerp_coef);
	c_high = model_data->compresion * lerp_coef;

	for (int ii = 0; ii < num_vertices; ii++) {
		for (int jj = 0; jj < 3; jj++)
			(*cur_vert)[jj] = first_frame->pos[jj] * c_low[jj] + second_frame->pos[jj] * c_high[jj];
		cur_norm->lerp(normals_table[first_frame->normal], normals_table[second_frame->normal], lerp_coef);
		first_frame++;
		second_frame++;
		cur_vert++;
		cur_norm++;
	}
}

void model_inst_t::fill_vertices(int part)
{
	int num_vertices = model_data->parts[part].num_vertices;
	pmd_packed_data_t *frame = model_data->frames[part] + first_idx * num_vertices;
	float cx = model_data->compresion[0];
	float cy = model_data->compresion[1];
	float cz = model_data->compresion[2];
	vec3_t *cur_vert = vertices[part];
	vec3_t *cur_norm = normals[part];

	for (int ii = 0; ii < num_vertices; ii++) {
		(*cur_vert)[0] = frame->pos[0] * cx;
		(*cur_vert)[1] = frame->pos[1] * cy;
		(*cur_vert)[2] = frame->pos[2] * cz;
		*cur_norm = normals_table[frame->normal];
		frame++;
		cur_vert++;
		cur_norm++;
	}
}

// Not matched yet: same operations, register allocation differs.
bool model_inst_t::collide(const vec3_t &start, const vec3_t &end, vec3_t *intersec)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	bool ret = false;
	float last_len = 1e16f;

	for (unsigned int i = 0; i < model_data->num_parts; i++) {
		vec3_t *cur_vert = vertices[i];
		unsigned short *tri_idx = model_data->tri_indices[i];

		for (unsigned int idx = 0; idx < model_data->parts[i].num_triangles; idx++) {
			int index0 = *tri_idx++;
			int index1 = *tri_idx++;
			int index2 = *tri_idx++;
			vec3_t *tr_point0 = &cur_vert[index0];
			vec3_t *tr_point1 = &cur_vert[index1];
			vec3_t *tr_point2 = &cur_vert[index2];
			vec3_t inter;

			if (compute_triangle_intersection(*tr_point0, *tr_point1, *tr_point2, start, end, &inter)) {
				float cur_len = start.dist_squared(inter);
				if (cur_len < last_len) {
					last_len = cur_len;
					*intersec = inter;
					col_triangle[0] = index0;
					col_triangle[1] = index1;
					col_triangle[2] = index2;
					col_part = i;
					col_tag = model_data->tri_tags[i][idx];

					vec3_t v, v1, v2, res;
					v = *intersec - *tr_point0;
					v1 = *tr_point1 - *tr_point0;
					v2 = *tr_point2 - *tr_point0;
					vec3_cross(&res, v1, v2);

					// project to the plane of the two smaller components of the normal
					float nx = (float)fabs(res[0]);
					float ny = (float)fabs(res[1]);
					float nz = (float)fabs(res[2]);
					int i0, i1;
					if (nx >= ny && nx >= nz) {
						i0 = 1;
						i1 = 2;
					} else if (ny >= nx && ny >= nz) {
						i0 = 0;
						i1 = 2;
					} else {
						i0 = 0;
						i1 = 1;
					}

					float a = v1[i0] * v2[i1];
					float b = v2[i0] * v1[i1];

					float d = 1.0f / (a - b);
					col_offset[0] = (v2[i1] * v[i0] - v2[i0] * v[i1]) * d;
					col_offset[1] = (v[i1] * v1[i0] - v1[i1] * v[i0]) * d;
					ret = true;
				}
			}
		}
	}

	float len = start.dist_squared(end);
	if (len < start.dist_squared(*intersec))
		return false;
	if (len < end.dist_squared(*intersec))
		return false;
	return ret;
}

// Not matched yet: operand order and scheduling of `ret = true` differ in the offset computation (7 instructions).
bool model_inst_t::collide_part(int part_idx, const vec3_t &start, const vec3_t &end, vec3_t *intersec)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();
	float last_len = 1e16f;
	bool ret = false;

	vec3_t *cur_vert = vertices[part_idx];
	unsigned short *tri_idx = model_data->tri_indices[part_idx];

	for (unsigned int idx = 0; idx < model_data->parts[part_idx].num_triangles; idx++) {
		int index0 = *tri_idx++;
		int index1 = *tri_idx++;
		int index2 = *tri_idx++;
		vec3_t *tr_point0 = &cur_vert[index0];
		vec3_t *tr_point1 = &cur_vert[index1];
		vec3_t *tr_point2 = &cur_vert[index2];
		vec3_t inter;

		if (compute_triangle_intersection(*tr_point0, *tr_point1, *tr_point2, start, end, &inter)) {
			float cur_len = start.dist_squared(inter);
			if (cur_len < last_len) {
				last_len = cur_len;
				*intersec = inter;
				col_triangle[0] = index0;
				col_triangle[1] = index1;
				col_triangle[2] = index2;
				col_part = part_idx;
				col_tag = model_data->tri_tags[part_idx][idx];

				vec3_t v, v1, v2, res;
				v = *intersec - *tr_point0;
				v1 = *tr_point1 - *tr_point0;
				v2 = *tr_point2 - *tr_point0;
				vec3_cross(&res, v1, v2);

				// project to the plane of the two smaller components of the normal
				float nx = (float)fabs(res[0]);
				float ny = (float)fabs(res[1]);
				float nz = (float)fabs(res[2]);
				int i0, i1;
				if (nx >= ny && nx >= nz) {
					i0 = 1;
					i1 = 2;
				} else if (ny >= nx && ny >= nz) {
					i0 = 0;
					i1 = 2;
				} else {
					i0 = 0;
					i1 = 1;
				}

				float a = v1[i0] * v2[i1];
				float b = v2[i0] * v1[i1];

				float d = 1.0f / (a - b);
				col_offset[0] = (v2[i1] * v[i0] - v2[i0] * v[i1]) * d;
				col_offset[1] = (v[i1] * v1[i0] - v1[i1] * v[i0]) * d;
				ret = true;
			}
		}
	}

	float len = start.dist_squared(end);
	if (len < start.dist_squared(*intersec))
		return false;
	if (len < end.dist_squared(*intersec))
		return false;
	return ret;
}

bool model_inst_t::collide_fast(const vec3_t &start, const vec3_t &end)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();

	for (unsigned int i = 0; i < model_data->num_parts; i++) {
		vec3_t *cur_vert = vertices[i];
		unsigned short *tri_idx = model_data->tri_indices[i];

		for (unsigned int idx = 0; idx < model_data->parts[i].num_triangles; idx++) {
			int index0 = *tri_idx++;
			int index1 = *tri_idx++;
			int index2 = *tri_idx++;
			vec3_t *tr_point0 = &cur_vert[index0];
			vec3_t *tr_point1 = &cur_vert[index1];
			vec3_t *tr_point2 = &cur_vert[index2];
			vec3_t inter;

			if (compute_triangle_intersection(*tr_point0, *tr_point1, *tr_point2, start, end, &inter)) {
				if (!(start.dist_squared(inter) > start.dist_squared(end)))
					return true;
			}
		}
	}
	return false;
}

bool model_inst_t::collide_part_fast(int part_idx, const vec3_t &start, const vec3_t &end)
{
	model_data = (pmd_header_t *)model_data_item->get_mem();

	vec3_t *cur_vert = vertices[part_idx];
	unsigned short *tri_idx = model_data->tri_indices[part_idx];

	for (unsigned int idx = 0; idx < model_data->parts[part_idx].num_triangles; idx++) {
		int index0 = *tri_idx++;
		int index1 = *tri_idx++;
		int index2 = *tri_idx++;
		vec3_t *tr_point0 = &cur_vert[index0];
		vec3_t *tr_point1 = &cur_vert[index1];
		vec3_t *tr_point2 = &cur_vert[index2];
		vec3_t inter;

		if (compute_triangle_intersection(*tr_point0, *tr_point1, *tr_point2, start, end, &inter)) {
			if (!(start.dist_squared(inter) > start.dist_squared(end)))
				return true;
		}
	}
	return false;
}

void model_inst_t::get_point(int part, int index1, int index2, int index3, const vec2_t &offset, vec3_t *pos, vec3_t *normal)
{
	vec3_t *cur_vert = vertices[part];
	const vec3_t &p0 = cur_vert[index1];
	vec3_t v1, v2;

	v1 = cur_vert[index2] - p0;
	v2 = cur_vert[index3] - p0;

	v1 *= offset[0];
	v2 *= offset[1];
	*pos = v1 + v2;
	*pos += p0;
	vec3_cross(normal, v2, v1);
}

const char *model_inst_t::pmd_get_user_tag(const char *tag_name)
{
	int len = model_data->user_tags_len;
	const char *ptr = model_data->user_tags;

	while (len > 0) {
		if (!_stricmp(tag_name, ptr))
			return ptr + strlen(ptr) + 1;
		int n = strlen(ptr) + 1;
		ptr += n;
		len -= n;
		n = strlen(ptr) + 1;
		len -= n;
		ptr += n;
	}
	return "";
}
