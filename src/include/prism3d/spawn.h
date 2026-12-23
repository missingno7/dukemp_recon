#ifndef PRISM3D_SPAWN_H
#define PRISM3D_SPAWN_H
// Spawn process: servers, worlds, connections. Class name: message at 0xcf11; member names: ours, after the exported functions that
// call them.
#include "prism3d/prism3d.h"
#include "p3/p3_containers.h"
#include "p3/p3_entity.h"
#include "p3/p3_process.h"
#include "prism3d/net.h"

class server_t;

struct master_entry_t {  // size 0x84, server announced by the master list, data of a list node; names ours
	char name[128];         // 0x0
	unsigned short port;    // 0x80
};

class spawner_t : public vprocess_t {  // size 0x118; the process calls itself "spawner"
public:
	spawner_t();
	virtual ~spawner_t();
	virtual void handler();
	virtual void set_game_proc(game_proc_t *proc);     // vslot 4
	virtual server_t *game_world_alloc(const char *name);  // vslot 5
	virtual void game_world_free(server_t *world);     // vslot 6
	void answer_searches();
	void read_master();
	void process_net();
	bool connected();
	vdatalist_t *get_master_list();
	bool updated();
	void update_master_list();
	int try_connect(const char *address);
	server_t *try_connect_world(const char *name);
	void disconnect_world(server_t *world);
	void process_windows();
	void draw_server(server_t *server, const vec3_t *eye);
	server_t *allocate_server();
	server_t *allocate_world(const char *name);
	void deallocate_world(server_t *world);
	void remove_server(entity_proc_t *world);
	void server_delete(entity_proc_t *world);
	void process_input();
	void server_add(entity_proc_t *world);
	server_t *get_server_n(const char *name);
	int get_sid(const char *name);
	entity_proc_t *get_server(int sid);
	entity_proc_t *find_server(const char *name);
	bool set_value(const char *name, const char *value);
	bool set_pin(const char *name, unsigned long sid, unsigned long uid, long value);
	void search(const char *pattern);
	void search_stop();
	entity_t *search_get();
	void disconnect();

	net_if_t *ifs[NET_NUM_IF];   // 0xc8
	float time;                  // 0xd8
	entity_proc_t *servers;      // 0xdc
	net_socket_t *master;        // 0xe0, connection to the computer that lists the servers
	net_socket_t *listener;      // 0xe4, answers the searches of other computers
	game_proc_t *game_proc;      // 0xe8
	unsigned char is_connected : 1;  // 0xec
	unsigned char is_updated : 1;
	bmem_manager master_mm;      // 0xf0
	vdatalist_t master_list;     // 0x104  master_entry_t
	int unk_114;
};

extern spawner_t *spawn_mgr;

P3_EXPORT server_t *spawn_get_server_n(const char *name);
P3_EXPORT int spawn_get_sid(const char *name);
P3_EXPORT entity_proc_t *spawn_get_server(int sid);
P3_EXPORT void spawn_server_add(entity_proc_t *world);
P3_EXPORT void spawn_server_delete(entity_proc_t *world);
P3_EXPORT bool spawn_set_value(const char *name, const char *value);
P3_EXPORT bool spawn_set_pin(const char *name, unsigned long sid, unsigned long uid, long value);
P3_EXPORT void spawn_disconnect_world(server_t *world);
P3_EXPORT void spawn_disconnect();
P3_EXPORT void spawn_search(const char *fmt, ...);
P3_EXPORT entity_t *spawn_search_get();
P3_EXPORT void spawn_search_stop();
P3_EXPORT server_t *spawn_allocate_server();
P3_EXPORT server_t *spawn_allocate_world(const char *name);
P3_EXPORT void spawn_deallocate_world(server_t *world);
P3_EXPORT net_if_t *spawn_get_iface(int i);

#endif
