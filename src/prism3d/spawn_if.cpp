// C interface of the spawn process (servers, worlds, connections). File name: ours. Function names: export table; the class and its
// members are named after the exported function that calls them.
// Missing here: the empty functions spawn_display_connections and spawn_replicate_entity.
#include <stdarg.h>
#include <string.h>
#include "prism3d/spawn.h"
#include "p3/p3_system.h"

// Debug check of the original, compiled out: the alignment of an empty do-while(0) is left. Name ours.
#define SPAWN_CHECK() do { } while (0)


client_world_t *spawn_mgr_t::try_connect_world(const char *name)
{
	vdatalist_t::node_t *n;
	master_entry_t *e;

	for (n = master_list.get_first(); n; n = master_list.get_next(n)) {
		e = (master_entry_t *)vdatalist_t::get_data(n);
		if (!strcmp(e->name, name))
			break;
	}
	if (!n)
		return 0;
	client_world_t *world = get_server_n(name);
	if (world)
		world->connect(master_iface->address, e->port);
	SPAWN_CHECK();
	return world;
}

P3_EXPORT void *spawn_get_server_n(const char *name)
{
	return spawn_mgr->get_server_n(name);
}

P3_EXPORT int spawn_get_sid(int n)
{
	return spawn_mgr->get_sid(n);
}

P3_EXPORT void *spawn_get_server(int sid)
{
	return spawn_mgr->get_server(sid);
}

P3_EXPORT void spawn_server_add(void *server)
{
	spawn_mgr->server_add(server);
}

P3_EXPORT void spawn_server_delete(void *server)
{
	spawn_mgr->server_delete(server);
}

P3_EXPORT bool spawn_set_value(const char *name, const char *value)
{
	return spawn_mgr->set_value(name, value);
}

P3_EXPORT bool spawn_set_pin(const char *name, unsigned long uid, unsigned long pin, long value)
{
	return spawn_mgr->set_pin(name, uid, pin, value);
}

P3_EXPORT void spawn_try_connect(void *address)
{
	spawn_mgr->try_connect(address);
}

P3_EXPORT void *spawn_try_connect_world(const char *name)
{
	return spawn_mgr->try_connect_world(name);
}

P3_EXPORT void spawn_disconnect_world(void *world)
{
	spawn_mgr->disconnect_world(world);
}

P3_EXPORT void spawn_disconnect()
{
	spawn_mgr->disconnect();
}

P3_EXPORT void spawn_draw_server(void *server, int flags)
{
	spawn_mgr->draw_server(server, flags);
}

P3_EXPORT void spawn_search(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;

	va_start(ap, fmt);
	v_vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	spawn_mgr->search(buf);
}

P3_EXPORT void *spawn_search_get()
{
	return spawn_mgr->search_get();
}

P3_EXPORT void spawn_search_stop()
{
	spawn_mgr->search_stop();
}

P3_EXPORT void *spawn_allocate_server()
{
	return spawn_mgr->allocate_server();
}

P3_EXPORT void *spawn_allocate_world(void *server)
{
	return spawn_mgr->allocate_world(server);
}

P3_EXPORT void spawn_deallocate_world(void *world)
{
	spawn_mgr->deallocate_world(world);
}

P3_EXPORT void spawn_set_game_proc(void *proc)
{
	spawn_mgr->set_game_proc(proc);
}

P3_EXPORT void *spawn_game_world_alloc(void *arg)
{
	return spawn_mgr->game_world_alloc(arg);
}

P3_EXPORT void spawn_game_world_free(void *world)
{
	spawn_mgr->game_world_free(world);
}

P3_EXPORT bool spawn_connected()
{
	return spawn_mgr->connected();
}

P3_EXPORT void spawn_update_master_list()
{
	spawn_mgr->update_master_list();
}

P3_EXPORT bool spawn_updated()
{
	return spawn_mgr->updated();
}

P3_EXPORT void *spawn_get_iface(int i)
{
	return spawn_mgr->iface[i];
}

P3_EXPORT void *spawn_get_master_list()
{
	return spawn_mgr->get_master_list();
}

P3_EXPORT void *spawn_get_master_world_list()
{
	return spawn_mgr->get_master_list();
}
