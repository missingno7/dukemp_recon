#ifndef PRISM3D_SPAWN_H
#define PRISM3D_SPAWN_H
// Spawn process: servers, worlds, connections. Class and member names: ours, after the exported functions that call them.
#include "prism3d/prism3d.h"
#include "p3/p3_containers.h"
#include "p3/p3_process.h"

class client_world_t {  // entity process seen from the client; name ours
public:
	void connect(const char *address, unsigned short port);  // name from its message "connecting to (%s:%s:%d)"
};

struct master_entry_t {  // server announced by the master list, data of a list node; names ours
	char name[128];         // 0x0
	unsigned short port;    // 0x80
};

struct net_iface_t {  // names ours
	int unk_0;
	const char *address;    // 0x4
};

class spawn_mgr_t : public vprocess_t {  // size 0x118; the process calls itself "spawner"
public:
	spawn_mgr_t();
	virtual void set_game_proc(void *proc);  // vslot 4
	virtual void *game_world_alloc(void *arg);  // vslot 5
	virtual void game_world_free(void *world);  // vslot 6
	client_world_t *get_server_n(const char *name);
	int get_sid(int n);
	void *get_server(int sid);
	void server_add(void *server);
	void server_delete(void *server);
	bool set_value(const char *name, const char *value);
	bool set_pin(const char *name, unsigned long uid, unsigned long pin, long value);
	void try_connect(void *address);
	client_world_t *try_connect_world(const char *name);
	void disconnect_world(void *world);
	void disconnect();
	void draw_server(void *server, int flags);
	void search(const char *pattern);
	void *search_get();
	void search_stop();
	void *allocate_server();
	void *allocate_world(void *server);
	void deallocate_world(void *world);
	bool connected();
	void update_master_list();
	bool updated();
	void *get_master_list();
	net_iface_t *iface[6];       // 0xc8, count unknown
	net_iface_t *master_iface;   // 0xe0, name ours; may be the seventh of the array
	char unk_e4[0x20];
	vdatalist_t master_list;     // 0x104  master_entry_t
	int unk_114;
};

extern spawn_mgr_t *spawn_mgr;

P3_EXPORT void *spawn_get_server_n(const char *name);
P3_EXPORT int spawn_get_sid(int n);
P3_EXPORT void *spawn_get_server(int sid);
P3_EXPORT void spawn_server_add(void *server);
P3_EXPORT void spawn_server_delete(void *server);
P3_EXPORT bool spawn_set_value(const char *name, const char *value);
P3_EXPORT bool spawn_set_pin(const char *name, unsigned long uid, unsigned long pin, long value);
P3_EXPORT void spawn_disconnect_world(void *world);
P3_EXPORT void spawn_disconnect();
P3_EXPORT void spawn_search(const char *fmt, ...);
P3_EXPORT void *spawn_search_get();
P3_EXPORT void spawn_search_stop();
P3_EXPORT void *spawn_allocate_server();
P3_EXPORT void *spawn_allocate_world(void *server);
P3_EXPORT void spawn_deallocate_world(void *world);

#endif
