// A lightning bolt between two points: a strip of vertices moved by waves. The class name comes from the string that get_name returns;
// all other names are ours. Code: 0xc8f50..0xca640 of duke_base.
#ifndef GAME_ELECTRIC_FINGER_H
#define GAME_ELECTRIC_FINGER_H
#include "game/game.h"
#include "game/game_types.h"
#include "game/wave_set.h"

extern const char *electric_finger_name;	// "electric_finger"
extern const char *electric_finger_shader;

class electric_finger_t {	// size 0x394
public:
	bool active;	// 0x4
	vec3_t start;	// 0x8
	vec3_t end;	// 0x14
	bool fixed_end;	// 0x20, else it looks for a target itself
	bool face_camera;	// 0x21
	float width;	// 0x24
	wave_set_t waves;	// 0x28
	float start_time;	// 0x1f0, set and read only by the X3000
	int segments;	// 0x1f4
	vec3_t *vertices;	// 0x1f8
	int vertex_count;	// 0x1fc
	vec2_t *texcoords;	// 0x200
	unsigned short *indices;	// 0x204
	unsigned long *colors;	// 0x208
	int index_count;	// 0x20c
	vec3_t *normals;	// 0x210
	c_item_t *shader;	// 0x214
	int drawn_index_count;	// 0x218
	vec3_t flash_corners[6];	// 0x21c
	vec3_t flash_vertices[6];	// 0x264
	vec2_t flash_texcoords[6];	// 0x2ac
	unsigned long flash_colors[6];	// 0x2dc
	c_item_t *flash_shader;	// 0x2f4
	vec3_t field_2f8;	// 0x2f8
	float flash_size;	// 0x304
	float flash_alpha;	// 0x308
	vec3_t flash_rotation;	// 0x30c
	bool flash;	// 0x318, a glow at the end
	vec3_t search_rotation;	// 0x31c
	vec3_t rotation;	// 0x328
	entity_proc_t *server;	// 0x334
	float frame_time;	// 0x338
	touch_ignore_t ignored[5];	// 0x33c
	dstring_t shader_name;	// 0x38c
	bool custom_shader;	// 0x390
	electric_finger_t();	// 0xc8f50
	virtual ~electric_finger_t();	// 0xc90e0
	virtual const char *get_name() { return electric_finger_name; }	// 0xca640
	void release();	// 0xc91d0
	void alloc(int segments);	// 0xc9220
	void init(int segments);	// 0xc9410
	void update(entity_proc_t *server);	// 0xc9550
	void build();	// 0xc9580
	void find_target(const vec3_t &rotation);	// 0xc9760
	void draw();	// 0xca1b0
	void draw_flash();	// 0xca1e0
	void draw_bolt();	// 0xca370
	void age_ignored();	// 0xca4e0
	void deny_ignored(tmatcher_t *matcher);	// 0xca530
	void ignore(entity_t *entity, float time, bool keep, bool forever);	// 0xca570
	void set_shader(const char *name);	// 0xca5f0
};

#endif
