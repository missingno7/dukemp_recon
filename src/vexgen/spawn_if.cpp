// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_spawn.h"

extern "C" { void (*spawn_replicate_entity)(); }
extern "C" { void (*spawn_get_server_n)(); }
extern "C" { void (*spawn_get_sid)(); }
extern "C" { void (*spawn_get_server)(); }
extern "C" { void (*spawn_display_connections)(); }
extern "C" { void (*spawn_draw_server)(); }
extern "C" { void (*spawn_search)(); }
extern "C" { void (*spawn_search_get)(); }
extern "C" { void (*spawn_search_stop)(); }
extern "C" { void (*spawn_server_add)(); }
extern "C" { void (*spawn_server_delete)(); }
extern "C" { void (*spawn_set_value)(); }
extern "C" { void (*spawn_set_pin)(); }
extern "C" { void (*spawn_connect)(); }
extern "C" { void (*spawn_disconnect)(); }
extern "C" { void (*spawn_allocate_server)(); }
extern "C" { void (*spawn_allocate_world)(); }
extern "C" { void (*spawn_deallocate_world)(); }
extern "C" { void (*spawn_set_game_proc)(); }
extern "C" { void (*spawn_game_world_alloc)(); }
extern "C" { void (*spawn_game_world_free)(); }
extern "C" { void (*spawn_connected)(); }
extern "C" { void (*spawn_try_connect)(); }
extern "C" { void (*spawn_try_connect_world)(); }
extern "C" { void (*spawn_disconnect_world)(); }
extern "C" { void (*spawn_updated)(); }
extern "C" { void (*spawn_update_master_list)(); }
extern "C" { void (*spawn_get_master_world_list)(); }

void spawn_if_init(void *handle)
{
	spawn_replicate_entity = (void (*)())GetProcAddress((HMODULE)handle, "spawn_replicate_entity");
	spawn_get_server_n = (void (*)())GetProcAddress((HMODULE)handle, "spawn_get_server_n");
	spawn_get_sid = (void (*)())GetProcAddress((HMODULE)handle, "spawn_get_sid");
	spawn_get_server = (void (*)())GetProcAddress((HMODULE)handle, "spawn_get_server");
	spawn_display_connections = (void (*)())GetProcAddress((HMODULE)handle, "spawn_display_connections");
	spawn_draw_server = (void (*)())GetProcAddress((HMODULE)handle, "spawn_draw_server");
	spawn_search = (void (*)())GetProcAddress((HMODULE)handle, "spawn_search");
	spawn_search_get = (void (*)())GetProcAddress((HMODULE)handle, "spawn_search_get");
	spawn_search_stop = (void (*)())GetProcAddress((HMODULE)handle, "spawn_search_stop");
	spawn_server_add = (void (*)())GetProcAddress((HMODULE)handle, "spawn_server_add");
	spawn_server_delete = (void (*)())GetProcAddress((HMODULE)handle, "spawn_server_delete");
	spawn_set_value = (void (*)())GetProcAddress((HMODULE)handle, "spawn_set_value");
	spawn_set_pin = (void (*)())GetProcAddress((HMODULE)handle, "spawn_set_pin");
	spawn_connect = (void (*)())GetProcAddress((HMODULE)handle, "spawn_connect");
	spawn_disconnect = (void (*)())GetProcAddress((HMODULE)handle, "spawn_disconnect");
	spawn_allocate_server = (void (*)())GetProcAddress((HMODULE)handle, "spawn_allocate_server");
	spawn_allocate_world = (void (*)())GetProcAddress((HMODULE)handle, "spawn_allocate_world");
	spawn_deallocate_world = (void (*)())GetProcAddress((HMODULE)handle, "spawn_deallocate_world");
	spawn_set_game_proc = (void (*)())GetProcAddress((HMODULE)handle, "spawn_set_game_proc");
	spawn_game_world_alloc = (void (*)())GetProcAddress((HMODULE)handle, "spawn_game_world_alloc");
	spawn_game_world_free = (void (*)())GetProcAddress((HMODULE)handle, "spawn_game_world_free");
	spawn_connected = (void (*)())GetProcAddress((HMODULE)handle, "spawn_connected");
	spawn_try_connect = (void (*)())GetProcAddress((HMODULE)handle, "spawn_try_connect");
	spawn_try_connect_world = (void (*)())GetProcAddress((HMODULE)handle, "spawn_try_connect_world");
	spawn_disconnect_world = (void (*)())GetProcAddress((HMODULE)handle, "spawn_disconnect_world");
	spawn_updated = (void (*)())GetProcAddress((HMODULE)handle, "spawn_updated");
	spawn_update_master_list = (void (*)())GetProcAddress((HMODULE)handle, "spawn_update_master_list");
	spawn_get_master_world_list = (void (*)())GetProcAddress((HMODULE)handle, "spawn_get_master_world_list");
}
