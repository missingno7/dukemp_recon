#ifndef PMD_MODEL_H
#define PMD_MODEL_H
#define P3_MODEL_H  // replaces the generated p3/p3_model.h: bool members are established by the code, CodeView shows them as unsigned char
#include "engine_inline.h"

#define PMD_VERSION    10
#define PMD_PART_VALID 1    // pmd_part_t::flags (name is ours)

#define PMD_PLAY_LOOP  1    // model_inst_t::flags (name is ours)

struct pmd_packed_data_t {  // size 0x8, CV 0x12b3
	short pos[3];  // 0x0
	unsigned short normal;  // 0x6
};

struct pmd_animation_t {  // size 0x34, CV 0x12c2
	unsigned long num_frames;  // 0x0
	float animation_time;  // 0x4
	char animation_name[32];  // 0x8
	unsigned long pad0;  // 0x28
	long *frames;  // 0x2c
	float *times;  // 0x30
};

struct pmd_part_t {  // size 0x34, CV 0x15ef
	char name[16];  // 0x0
	unsigned long num_triangles;  // 0x10
	unsigned long num_vertices;  // 0x14
	vec3_t center;  // 0x18
	float radius;  // 0x24
	unsigned long flags;  // 0x28
	unsigned long pad0;  // 0x2c
	rpacket_t *rpacket;  // 0x30
};

struct pmd_header_t {  // size 0x58, CV 0x1615
	unsigned long version;  // 0x0
	unsigned long num_parts;  // 0x4
	unsigned long num_frames;  // 0x8
	unsigned long num_animations;  // 0xc
	vec3_t min;  // 0x10
	vec3_t max;  // 0x1c
	vec3_t compresion;  // 0x28
	int user_tags_len;  // 0x34
	float pad0;  // 0x38
	pmd_part_t *parts;  // 0x3c
	pmd_animation_t *animations;  // 0x40
	char *user_tags;  // 0x44
	unsigned short **tri_indices;  // 0x48
	unsigned short **tri_tags;  // 0x4c
	vec2_t **texcoords;  // 0x50
	pmd_packed_data_t **frames;  // 0x54
};

class model_inst_t {  // size 0x80, CV 0x162b
public:
	model_inst_t(void);
	~model_inst_t(void);
	unsigned int num_parts;  // 0x0
	pmd_header_t *model_data;  // 0x4
	c_item_t *model_data_item;  // 0x8
	c_item_t *model_item;  // 0xc
	c_item_t **shaders;  // 0x10
	vec3_t **vertices;  // 0x14
	vec3_t **normals;  // 0x18
	vec3_t *centers;  // 0x1c
	float *radiuses;  // 0x20
	bool *part_visible;  // 0x24
	int active_animation;  // 0x28
	float animation_time;  // 0x2c
	int animation_frames;  // 0x30
	double model_time;  // 0x38
	double last_time;  // 0x40
	int first_idx;  // 0x48
	int second_idx;  // 0x4c
	float lerp_coef;  // 0x50
	bool stopped;  // 0x54
	float time_coef;  // 0x58
	unsigned int flags;  // 0x5c
	int col_triangle[3];  // 0x60
	int col_part;  // 0x6c
	vec2_t col_offset;  // 0x70
	unsigned short col_tag;  // 0x78
	void init(void);
	void compute_lerp_data(void);
	void draw_model(void);
	void draw_model_shaders(c_item_t **shaders_, bool cull_parts);
	void draw_model_culled(vptrlist_t *light_list);
	void draw_model_part(int part_idx);
	void draw_model_part_shader(int part_idx, c_item_t *shader, bool cull_part);
	void draw_model_part_culled(int part_idx, vptrlist_t *light_list);
	inline void draw(int part_idx, int do_lerp, vptrlist_t *light_list, c_item_t *shader);
	void set_anim_frame(int frame_index);
	void lerp_vertices(int part);
	void fill_vertices(int part);
	bool collide(const vec3_t &start, const vec3_t &end, vec3_t *intersec);
	bool collide_fast(const vec3_t &start, const vec3_t &end);
	bool collide_part(int part_idx, const vec3_t &start, const vec3_t &end, vec3_t *intersec);
	bool collide_part_fast(int part_idx, const vec3_t &start, const vec3_t &end);
	void get_collide_triangle(int *part, int *index1, int *index2, int *index3, vec2_t *offset)
	{
		*part = col_part;
		*index1 = col_triangle[0];
		*index2 = col_triangle[1];
		*index3 = col_triangle[2];
		*offset = col_offset;
	}
	void get_point(int part, int index1, int index2, int index3, const vec2_t &offset, vec3_t *pos, vec3_t *normal);
	unsigned short pmd_get_collide_tri_tag(void) { return col_tag; }
	const char *pmd_get_user_tag(const char *tag_name);
	void set_anim_index(unsigned int anim_index)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		active_animation = anim_index;
		time_coef = 1.0f;
		animation_time = model_data->animations[anim_index].animation_time;
		animation_frames = model_data->animations[anim_index].num_frames;
		model_time = 0.0;
		last_time = -1.0;
	}
	void set_anim_index_timed(unsigned int anim_index, float anim_time)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		float def_time = model_data->animations[anim_index].animation_time;
		active_animation = anim_index;
		animation_time = anim_time;
		time_coef = anim_time / def_time;
		animation_frames = model_data->animations[anim_index].num_frames;
		model_time = 0.0;
		last_time = -1.0;
	}
	void play(unsigned int play_flags)
	{
		model_time = 0.0;
		last_time = -1.0;
		stopped = false;
		flags = play_flags;
	}
	int find_anim_name(const char *name)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		int count = model_data->num_animations;
		for (int i = 0; i < count; i++) {
			if (!strcmp(name, model_data->animations[i].animation_name))
				return i;
		}
		return -1;
	}
	int find_part_name(const char *name)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		int count = model_data->num_parts;
		for (int i = 0; i < count; i++) {
			if (!strcmp(name, model_data->parts[i].name))
				return i;
		}
		return -1;
	}
	int get_part_count(void)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		return model_data->num_parts;
	}
	const char *get_anim_name(unsigned int index)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		if (index >= model_data->num_animations)
			return "";
		return model_data->animations[index].animation_name;
	}
	const char *get_part_name(unsigned int index)
	{
		model_data = (pmd_header_t *)model_data_item->get_mem();
		if (index >= model_data->num_parts)
			return "";
		return model_data->parts[index].name;
	}
};

extern vec3_t normals_table[];

int generate_normals(void);
int find_best_index(vec3_t *vector);
int get_normal_vector(unsigned int index, vec3_t *vector);

void pmd_dll_lock(void);
void pmd_dll_unlock(void);

void pmd_loader_init(void);
c_item_t *pmd_loader(void *loader, memory_manager *mm, const char *name);

extern c_item_ops pmd_ops;
extern c_item_ops pmd_inst_ops;

#endif
