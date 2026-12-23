#ifndef PRISM3D_SRV_H
#define PRISM3D_SRV_H
// World of the program ("server"), and the srv_ interface. Function names of the interface: export table. server_t: name of the class
// in the exports of p3shared.dll (game_proc_t::world_alloc); its members are named after the only exported function that calls them,
// or from its messages; the rest is ours.
#include "prism3d/prism3d.h"
#include "p3/p3_entity.h"
#include "p3/p3_containers.h"
#include "prism3d/entity_proc.h"
#include "prism3d/net.h"

struct vfs_file;

// Collision space of a world (0xe520-0x11d90); name ours.
class phys_space_t {  // size 0x180
public:
	phys_space_t();
	~phys_space_t();
	void insert(entity_t *e);
	void remove(entity_t *e);
	void step(double time);
	char unk_0[0x180];
};

struct spawn_request_t {  // size 0xa8, request for an entity that the server has not answered yet
	char script[128];
	char name[32];          // 0x80
	unsigned char id;       // 0xa0
	entity_t *entity;       // 0xa4
};

class server_t : public entity_proc_t {  // size 0x4c0
public:
	server_t();
	virtual ~server_t();
	virtual void handler();
	virtual void system();
	virtual void entity_enter(entity_t *e);
	virtual void entity_remove(entity_t *e);
	virtual void kill(entity_t *e);
	virtual void draw(const vec3_t *eye, const vec3_t *);
	virtual void *spawn_request(const char *script, const char *name);  // vslot 22
	virtual entity_t *spawn_confirm(void *request);   // vslot 23
	virtual void replicate(entity_t *e);              // vslot 24
	virtual void vis_insert(entity_t *e);             // vslot 25
	virtual void vis_remove(entity_t *e);             // vslot 26
	virtual void vis_update(entity_t *e);             // vslot 27
	bool spawn_world(const char *map);
	void run_physics();
	void frame();
	vptrlist_t *make_replication_list(entity_t *root);
	void free_replication_list(vptrlist_t *l);
	int net_receive(void *data, unsigned int size);
	int net_send(const void *data, unsigned int size);
	void send_latch(entity_t *e);
	void send_updates();
	void read_client_socket(net_socket_t *s);
	void read_server_socket(net_socket_t *s);
	void receive();
	void connect(net_addr_t *a, unsigned short port);
	void disconnect();
	void dm_store_sethandle(void *h);
	void dm_play_sethandle(void *h);
	void *dm_gethandle();
	void gs_store(void *f);
	void gs_restore(void *f);

	float frame_time;           // 0x3d8
	vfs_file *file;             // 0x3dc, the network connection as a file
	world_e *world;             // 0x3e0
	bmem_manager vis_mm;        // 0x3e4
	char map[128];              // 0x3f8
	unsigned char announced : 1;  // 0x478, answers the search for servers
	int unk_47c;
	net_socket_t *server;       // 0x480, connection of a client to its server
	net_socket_t *listener;     // 0x484
	net_socket_t *demo;         // 0x488
	net_socket_t *client;       // 0x48c
	unsigned char next_request;  // 0x490
	bmem_manager request_mm;    // 0x494
	vdatalist_t requests;       // 0x4a8  spawn_request_t
	phys_space_t *space;        // 0x4b8
	void *playback;             // 0x4bc
};

P3_EXPORT entity_t *srv_spawn_script(entity_proc_t *w, const char *script, const char *name);
P3_EXPORT entity_t *srv_spawn_script_ex(entity_proc_t *w, const char *script, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_entity_ex(entity_proc_t *w, const char *cls, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_string(entity_proc_t *w, const char *text, const char *name);
P3_EXPORT entity_t *srv_spawn_child_script(entity_proc_t *w, const char *script, const char *name, bool init);
P3_EXPORT entity_t *srv_spawn_child_string(entity_proc_t *w, const char *text, const char *name, bool init);
P3_EXPORT entity_t *srv_spawn_entity(entity_proc_t *w, const char *cls, const char *name);
P3_EXPORT entity_t *srv_entity(entity_proc_t *w, const char *cls, const char *name, bool init);
P3_EXPORT void srv_kill(entity_proc_t *w, entity_t *e);
P3_EXPORT void srv_make_root(entity_proc_t *w, entity_t *e);

// script.cpp
P3_EXPORT entity_t *ent_script_spawn(const char *script, bool destroy);
P3_EXPORT entity_t *ent_string_spawn(const char *text);
P3_EXPORT entity_t *ent_spawn(const char *cls);
P3_EXPORT void ent_kill(entity_t *e);

#endif
