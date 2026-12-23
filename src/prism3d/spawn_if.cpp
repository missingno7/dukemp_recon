// C interface of the spawn process (servers, worlds, connections). File name: ours. Function names: export table; the class and its
// members are named after the exported function that calls them.
#include <stdarg.h>
#include <string.h>
#include "prism3d/spawn.h"
#include "p3/p3_system.h"

P3_EXPORT server_t *spawn_get_server_n(const char *name)
{
	return spawn_mgr->get_server_n(name);
}

P3_EXPORT int spawn_get_sid(const char *name)
{
	return spawn_mgr->get_sid(name);
}

P3_EXPORT entity_proc_t *spawn_get_server(int sid)
{
	return spawn_mgr->get_server(sid);
}

P3_EXPORT void spawn_server_add(entity_proc_t *world)
{
	spawn_mgr->server_add(world);
}

P3_EXPORT void spawn_server_delete(entity_proc_t *world)
{
	spawn_mgr->server_delete(world);
}

P3_EXPORT bool spawn_set_value(const char *name, const char *value)
{
	return spawn_mgr->set_value(name, value);
}

P3_EXPORT bool spawn_set_pin(const char *name, unsigned long sid, unsigned long uid, long value)
{
	return spawn_mgr->set_pin(name, sid, uid, value);
}

P3_EXPORT void spawn_try_connect(const char *address)
{
	spawn_mgr->try_connect(address);
}

P3_EXPORT server_t *spawn_try_connect_world(const char *name)
{
	return spawn_mgr->try_connect_world(name);
}

P3_EXPORT void spawn_disconnect_world(server_t *world)
{
	spawn_mgr->disconnect_world(world);
}

P3_EXPORT void spawn_disconnect()
{
	spawn_mgr->disconnect();
}

P3_EXPORT void spawn_draw_server(server_t *server, const vec3_t *eye)
{
	spawn_mgr->draw_server(server, eye);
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

P3_EXPORT entity_t *spawn_search_get()
{
	return spawn_mgr->search_get();
}

P3_EXPORT void spawn_search_stop()
{
	spawn_mgr->search_stop();
}

P3_EXPORT server_t *spawn_allocate_server()
{
	return spawn_mgr->allocate_server();
}

P3_EXPORT server_t *spawn_allocate_world(const char *name)
{
	return spawn_mgr->allocate_world(name);
}

P3_EXPORT void spawn_deallocate_world(server_t *world)
{
	spawn_mgr->deallocate_world(world);
}

P3_EXPORT void spawn_set_game_proc(game_proc_t *proc)
{
	spawn_mgr->set_game_proc(proc);
}

P3_EXPORT server_t *spawn_game_world_alloc(const char *name)
{
	return spawn_mgr->game_world_alloc(name);
}

P3_EXPORT void spawn_game_world_free(server_t *world)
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

P3_EXPORT net_if_t *spawn_get_iface(int i)
{
	return spawn_mgr->ifs[i];
}

P3_EXPORT vdatalist_t *spawn_get_master_list()
{
	return spawn_mgr->get_master_list();
}

P3_EXPORT vdatalist_t *spawn_get_master_world_list()
{
	return spawn_mgr->get_master_list();
}

// Empty in this version. Exported names; the linker folded them with other empty functions (0x1260), so that they belong to this file is a guess from the prefix.
P3_EXPORT void spawn_display_connections()
{
}

P3_EXPORT void spawn_replicate_entity()
{
}
