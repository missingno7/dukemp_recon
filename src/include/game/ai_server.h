// The object behind game_module_t::sub_e6cf0: decides which monsters think in a frame, plays the sounds of explosions and
// remembers what all monsters share. The class name comes from the string "ai_server" that slots 1 and 2 return; the names of
// the members are ours.
#ifndef GAME_AI_SERVER_H
#define GAME_AI_SERVER_H
#include "game/game.h"
#include "p3/p3_containers.h"

class anim_set_t;
class delay_list_t;

extern const char *classname_ai_server;

enum {
	EXPLO_KINDS = 3,	// explosion, barrel, crate
	EXPLO_SOUNDS = 5
};

class ai_server_t {	// size 0x494
public:
	struct request_t {	// size 0x10
		double time;	// 0x0: when the monster wants to think
		entity_t *entity;	// 0x8
		unsigned char type;	// 0xc: argument of vf_107, 0: not limited
		unsigned char pending : 1;	// 0xd
	};
	float time;	// 0x4
	int *queue;	// 0x8: for every type the max_limit oldest requests, -1: none
	request_t *requests;	// 0xc
	unsigned int request_count;	// 0x10
	unsigned int limits[256];	// 0x14: requests of a type that are served in a frame
	unsigned int max_limit;	// 0x414
	int explosions[EXPLO_KINDS];	// 0x418: since the last frame
	float seen_time;	// 0x424
	vptrlist_t targets;	// 0x428: object_e
	vptrlist_t anim_sets;	// 0x43c: anim_set_t
	snd_element_t *explo_sounds[EXPLO_KINDS][EXPLO_SOUNDS];	// 0x450
	delay_list_t *sounds;	// 0x48c: sounds that must not start again yet
	bool sounds_started;	// 0x490
	ai_server_t();	// 0xc4670
	virtual ~ai_server_t();	// 0xc47c0
	virtual const char *get_classname() { return classname_ai_server; }	// slot 1
	virtual const char *get_default_name() { return classname_ai_server; }	// slot 2
	virtual void load_sounds();	// slot 3
	virtual void free_sounds();	// slot 4
	virtual void update(double now);	// slot 5
	virtual void set_limit(unsigned char type, unsigned int limit);	// slot 6
	virtual void add_request(entity_t *entity, double when, unsigned char type);	// slot 7
	virtual void remove_requests(entity_t *entity);	// slot 8
	void update_limit();	// 0xc49e0
	void serve(double now, request_t *request);	// 0xc4a40
	void serve_all();	// 0xc4c30
	void serve_rest();
	void play_explosions();	// 0xc4da0
	void add_explosions(int count, int kind);	// 0xc5120
	void monster_seen(entity_t *monst, int kind);	// 0xc5140: the player has seen it
	void set_target(object_e *object, bool add);	// 0xc52a0
	void add_anim_set(anim_set_t *set);	// 0xc52e0
	void unload_anim_sets(bool all);	// 0xc5310
	object_e *nearest_target(object_e *from);	// 0xc5350
};

#endif
