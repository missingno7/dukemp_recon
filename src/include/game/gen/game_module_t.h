// The game module object behind a global pointer of duke_base. The error texts of sub_e7780 call the object "<game_globals>" and that
// function get_collision_plane_normal; every other name here is ours. Layout: constructor 0xe6760 and all accesses of the module.
#ifndef GAME_GAME_MODULE_T_H
#define GAME_GAME_MODULE_T_H
#include "game/game.h"
#include "game/player_stats.h"
class actor_camera_e;
class actor_player_e;
class class_1402d0;
class def_pool_t;
class game_base_proc_t;
class game_material_t;
class game_state_t;
class ai_server_t;
class map_settings_e;

enum {	// definition files of sub_e6d10
	DEF_PLAYER,
	DEF_MONSTERS,
	DEF_BOSSES,
	DEF_EXPLODERS,
	DEF_WEAPONS,
	DEF_EPISODES,
	DEF_EFFECTS,
	DEF_LOCAL,
	DEF_GFX_DEFAULTS,
	DEF_COUNT
};

// Message that the head-up display shows for some seconds.
struct hud_message_t {	// size 0x58
	char text[80];	// 0x0
	float time;	// 0x50: seconds left
	int unk_54;	// 0x54
};

class game_module_t {	// size at least 0xb4
public:
	bool initialized;	// 0x4
	game_base_proc_t *game;	// 0x8
	vprocess_t *process;	// 0xc
	game_state_t *state;	// 0x10
	vptrlist_t map_settings;	// 0x14: map_settings_e
	map_settings_e *current_settings;	// 0x28
	vptrlist_t materials;	// 0x2c: game_material_t
	int *no_decal_materials;	// 0x40: indices of the materials that take no decals
	int no_decal_count;	// 0x44
	dstring_t unk_48;	// 0x48
	bmem_manager mm;	// 0x4c: nodes of all lists
	c_item_t *defs[DEF_COUNT];	// 0x60
	bool field_84;	// 0x84
	bool field_85;	// 0x85
	vptrlist_t messages;	// 0x88: hud_message_t
	vptrlist_t force_areas;	// 0x9c: class_1402d0
	int letterbox_count;	// 0xb0

	game_module_t();
	virtual ~game_module_t();
	game_base_proc_t *get_game() const { return game; }	// existence and name inferred: 0x15e50
	game_state_t *get_state() const { return state; }	// existence and name inferred: 0x12aa0
	void init();	// 0xe6930
	void create_game();	// 0xe6950
	void release_defs();	// 0xe69d0
	void shutdown();	// 0xe6a70
	void load_materials();	// 0xe6aa0
	void free_materials();	// 0xe6ca0
	ai_server_t *sub_e6cf0(entity_proc_t *server);
	def_pool_t *sub_e6d10(int file);	// DEF_...
	int sub_e6eb0();	// value of the console variable g_debug
	void sub_e6f30(map_settings_e *settings);	// add
	void sub_e6f90(map_settings_e *settings);	// remove
	map_settings_e *sub_e7020(entity_proc_t *server);	// settings of the map
	actor_player_e *sub_e7060(entity_proc_t *server);	// player at the local input
	actor_camera_e *sub_e70e0(entity_proc_t *server);	// camera
	void sub_e7170(float fade, bool show2, bool show3);	// fade to black
	float sub_e71b0();	// state of the fade
	void sub_e71f0(object_e *object, const vec3_t &offset, edit_draw_command_t *commands, int *command_count, vec3_t *points, int *point_count, unsigned int color);	// edges of the bounding box
	unsigned char sub_e7720(const char *name);	// check value of a name, never 0
	void sub_e7780(object_e *object, vec3_t *normal);
	void sub_e7850(int **materials, int *count);	// materials without decals
	vec3_t sub_e7870(entity_proc_t *server, const vec3_t &pos, const vec3_t &rot, float distance, game_material_t **material, tmatcher_t *match);
	bool sub_e7c10(int episode);	// the player has the key of the episode
	void sub_e7d00();	// letterbox on
	void sub_e7d70();	// letterbox off
	void sub_e7e00(object_e *object, vec3_t *gravity);
	void sub_e7f10(int amount, const char *icon, int a3);
	void sub_e7f30(int a1);
	float sub_e7f40();	// level of the effects, 0.33 to 1
	int sub_e8030();	// the same as 0, 1, 2
	int sub_e8070(const char *text, char *out, int size);	// replaces %impulse and ~file
	void sub_e8240(const char *impulse, char **out);
	void sub_e83d0(const char *file, char **out);
	const char *sub_e8480(const char *impulse, bool joystick);	// key of an impulse
	float sub_e8540(const vec3_t &pos, const vec3_t &dir, float distance);
	void sub_e89a0(float x, float y, float duration);	// force feedback
	void sub_e8ab0(vec3_t *result, const vec3_t &pos, const vec3_t &target, const vec3_t &old_target, float spring, float damp, float min_distance, float dt);
	entity_t *sub_e8be0(entity_t *object, vec3_t pos, vec3_t dir);	// blood
	void sub_e8da0(const char *text, float time);	// show a message
	void sub_e8e80(float dt);
	void sub_e8ef0(bool only_expired);
	void sub_e8f50(class_1402d0 *area);	// add
	void sub_e8f90(class_1402d0 *area);	// remove
	void sub_e8fc0(entity_proc_t *server, vec3_t *offset, vec3_t *rotation, vec3_t *roll);	// sums of the force areas
	entity_t *sub_e90e0(entity_proc_t *server, const char *script, const char *name);
	entity_t *sub_e9120(vprocess_t *server, const char *class_name, const char *name);
	int sub_e9180(int button);
	int sub_e91d0(int axis);
	int sub_e9240(entity_proc_t *server, int *part, int *section);	// of the map of a process
	int sub_e9270(const char *map, int *part, int *section);	// episode, part and section out of a map name
	bool sub_e9340(const char *file, const char *volume, const char *drive);
	bool sub_e9560(char *name, int name_size, char *path, int path_size);	// free name for a picture
	bool sub_e9600(const char *from, const char *to);
};
extern game_module_t *game_module;

int has_game_module();	// int proven by the test in 0xe5dd0

#endif
