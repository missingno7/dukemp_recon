// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_spawn.h"

extern "C" { void (*spawn_replicate_entity)(); }
extern "C" { entity_proc_t * (*spawn_get_server_n)(const char *); }
extern "C" { int (*spawn_get_sid)(const char *); }
extern "C" { entity_proc_t * (*spawn_get_server)(int); }
extern "C" { void (*spawn_display_connections)(); }
extern "C" { void (*spawn_draw_server)(entity_proc_t *, const vec3_t &); }
extern "C" { void (*spawn_search)(const char *, ...); }
extern "C" { entity_t * (*spawn_search_get)(); }
extern "C" { void (*spawn_search_stop)(); }
extern "C" { void (*spawn_server_add)(entity_proc_t *); }
extern "C" { void (*spawn_server_delete)(entity_proc_t *); }
extern "C" { bool (*spawn_set_value)(const char *, const char *); }
extern "C" { bool (*spawn_set_pin)(const char *, unsigned long, unsigned long, long); }
extern "C" { void (*spawn_connect)(); }
extern "C" { void (*spawn_disconnect)(); }
extern "C" { entity_proc_t * (*spawn_allocate_server)(); }
extern "C" { entity_proc_t * (*spawn_allocate_world)(const char *); }
extern "C" { void (*spawn_deallocate_world)(entity_proc_t *); }
extern "C" { void (*spawn_set_game_proc)(vprocess_t *); }
extern "C" { entity_proc_t * (*spawn_game_world_alloc)(const char *); }
extern "C" { void (*spawn_game_world_free)(entity_proc_t *); }
extern "C" { bool (*spawn_connected)(); }
extern "C" { void (*spawn_try_connect)(const char *); }
extern "C" { entity_proc_t * (*spawn_try_connect_world)(const char *); }
extern "C" { void (*spawn_disconnect_world)(entity_proc_t *); }
extern "C" { bool (*spawn_updated)(); }
extern "C" { void (*spawn_update_master_list)(); }
extern "C" { vdatalist_t * (*spawn_get_master_world_list)(); }

void spawn_if_init(void *handle)
{
	spawn_replicate_entity = (void (*)())GetProcAddress((HMODULE)handle, "spawn_replicate_entity");
	spawn_get_server_n = (entity_proc_t * (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_get_server_n");
	spawn_get_sid = (int (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_get_sid");
	spawn_get_server = (entity_proc_t * (*)(int))GetProcAddress((HMODULE)handle, "spawn_get_server");
	spawn_display_connections = (void (*)())GetProcAddress((HMODULE)handle, "spawn_display_connections");
	spawn_draw_server = (void (*)(entity_proc_t *, const vec3_t &))GetProcAddress((HMODULE)handle, "spawn_draw_server");
	spawn_search = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "spawn_search");
	spawn_search_get = (entity_t * (*)())GetProcAddress((HMODULE)handle, "spawn_search_get");
	spawn_search_stop = (void (*)())GetProcAddress((HMODULE)handle, "spawn_search_stop");
	spawn_server_add = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "spawn_server_add");
	spawn_server_delete = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "spawn_server_delete");
	spawn_set_value = (bool (*)(const char *, const char *))GetProcAddress((HMODULE)handle, "spawn_set_value");
	spawn_set_pin = (bool (*)(const char *, unsigned long, unsigned long, long))GetProcAddress((HMODULE)handle, "spawn_set_pin");
	spawn_connect = (void (*)())GetProcAddress((HMODULE)handle, "spawn_connect");
	spawn_disconnect = (void (*)())GetProcAddress((HMODULE)handle, "spawn_disconnect");
	spawn_allocate_server = (entity_proc_t * (*)())GetProcAddress((HMODULE)handle, "spawn_allocate_server");
	spawn_allocate_world = (entity_proc_t * (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_allocate_world");
	spawn_deallocate_world = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "spawn_deallocate_world");
	spawn_set_game_proc = (void (*)(vprocess_t *))GetProcAddress((HMODULE)handle, "spawn_set_game_proc");
	spawn_game_world_alloc = (entity_proc_t * (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_game_world_alloc");
	spawn_game_world_free = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "spawn_game_world_free");
	spawn_connected = (bool (*)())GetProcAddress((HMODULE)handle, "spawn_connected");
	spawn_try_connect = (void (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_try_connect");
	spawn_try_connect_world = (entity_proc_t * (*)(const char *))GetProcAddress((HMODULE)handle, "spawn_try_connect_world");
	spawn_disconnect_world = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "spawn_disconnect_world");
	spawn_updated = (bool (*)())GetProcAddress((HMODULE)handle, "spawn_updated");
	spawn_update_master_list = (void (*)())GetProcAddress((HMODULE)handle, "spawn_update_master_list");
	spawn_get_master_world_list = (vdatalist_t * (*)())GetProcAddress((HMODULE)handle, "spawn_get_master_world_list");
}
