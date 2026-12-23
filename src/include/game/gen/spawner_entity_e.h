// spawner_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPAWNER_ENTITY_E_H
#define GAME_SPAWNER_ENTITY_E_H
#include "p3/p3_containers.h"
#include "game/game.h"

extern const char *classname_spawner_entity;

class actor_teleffect_e;
class boss_porkchopper_e;
class class_138490;

// One entity on its way; name ours.
struct spawned_t {	// size 0x1c
	int uid;	// 0x0
	int index;	// 0x4: number of the script
	object_e *entity;	// 0x8
	float time;	// 0xc: since the start
	int state;	// 0x10: 0 not connected, 1 in flight, 2 waits for the teleport effect
	int random[2];	// 0x14: same numbers on server and client
};

class spawner_entity_e : public object_e {	// size 0xaec
public:
	char (*spawnscript)[64];	// 0xa14
	int spawnscript_count;	// 0xa18
	char (*monst_spawnscr)[64];	// 0xa1c
	int monst_spawnscr_count;	// 0xa20
	vec3_t spawn_dir;	// 0xa24
	vec3_t spawn_dest;	// 0xa30
	int spawn_type;	// 0xa3c
	float spawn_speed;	// 0xa40
	bool spawn_on_start;	// 0xa44
	bool teleport;	// 0xa45
	float flight_time;	// 0xa48: seconds from here to spawn_dest, name ours
	float range;	// 0xa4c: distance to spawn_dest, name ours
	class_138490 *track;	// 0xa50, for the objects that it spawns
	pin_t active;	// 0xa54
	object_e *spawn_parent;	// 0xabc, the boss_porkchopper that moves the spawner
	vec3_t spawn_offset;	// 0xac0, in the space of the parent
	vptrlist_t spawned;	// 0xacc, of spawned_t, name ours
	actor_teleffect_e *teleffect;	// 0xae0, name ours
	int name_count;	// 0xae4: number in the name of the next entity, name ours
	boss_porkchopper_e *chopper;	// 0xae8: helicopter for pigoids that ride, name ours
	spawner_entity_e();
	virtual ~spawner_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_monst_spawnscr; }
	virtual const char *get_classname() { return classname_spawner_entity; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_spawner_entity; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void net_recv_update(bool);
	virtual void vf_94();	// slot 94
	void sub_b5f70();	// spawns all scripts
	void sub_b62b0(spawned_t *info);	// puts a new entity to the start
	void sub_b6450(spawned_t *info);	// lets it go
	void sub_b66e0(spawned_t *info);	// it has arrived
	void sub_b69d0(vec3_t *start, vec3_t *end);	// tangents of the curve
	static evalue_def_t evd_spawn_dir, evd_spawn_dest, evd_spawn_type, evd_spawn_speed, evd_spawn_on_start, evd_teleport, evd_spawnscript, evd_monst_spawnscr;
	static evalue_def_t *last_evalue_def() { return &evd_monst_spawnscr; }
};

#endif
