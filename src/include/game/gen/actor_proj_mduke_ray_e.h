// actor_proj_mduke_ray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_MDUKE_RAY_E_H
#define GAME_ACTOR_PROJ_MDUKE_RAY_E_H
#include "game/gen/class_12da78.h"
#include "game/wave_set.h"

// A strip of the ray, waved every frame; names ours
struct mduke_ray_mesh_t {	// size 0x28
	int segments;	// 0x0
	vec3_t *points;	// 0x4
	vec3_t *waved;	// 0x8
	int vertex_count;	// 0xc
	vec2_t *uvs;	// 0x10
	unsigned short *indices;	// 0x14
	int index_count;	// 0x18
	int field_1c;	// 0x1c
	float width;	// 0x20
	float spacing;	// 0x24
};

extern const char *classname_actor_proj_mduke_ray;

class actor_proj_mduke_ray_e : public class_12da78 {	// size 0xeb0
public:
	bool firing;	// 0xbd4
	bool damaging;	// 0xbd5
	vec3_t ray_start;	// 0xbd8, where the ray starts
	vec3_t ray_target;	// 0xbe4
	vec3_t ray_end;	// 0xbf0
	mduke_ray_mesh_t meshes[2];	// 0xbfc
	c_item_t *ray_shaders[2];	// 0xc4c
	float ray_scale;	// 0xc54
	float max_length;	// 0xc58
	float next_damage_time;	// 0xc5c
	c_item_t *flash_shader;	// 0xc60
	vec3_t flash_pos[6];	// 0xc64
	float flash_uv[6][2];	// 0xcac
	bool field_cdc;	// 0xcdc
	wave_set_t waves;	// 0xce0
	snd_element_t *loop_sound;	// 0xea8
	snd_element_t *fire_sound;	// 0xeac
	actor_proj_mduke_ray_e();
	virtual ~actor_proj_mduke_ray_e();
	virtual const char *get_classname() { return classname_actor_proj_mduke_ray; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_136();	// slot 136
	void sub_49650();
	void sub_498d0();
	void sub_4a240(bool on);
};

#endif
