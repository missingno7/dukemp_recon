// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_srv.h"

extern "C" { void (*srv_register_var_ptr)(); }
extern "C" { void (*srv_register_var_data)(); }
extern "C" { void (*srv_unregister_var)(); }
extern "C" { void (*srv_get_var)(); }
extern "C" { void (*srv_entity_register)(); }
extern "C" { void (*srv_entity_remove)(); }
extern "C" { void (*srv_spawn_string)(); }
extern "C" { void (*srv_spawn_child_script)(); }
extern "C" { void (*srv_spawn_child_string)(); }
extern "C" { void (*srv_spawn_script)(); }
extern "C" { void (*srv_spawn_entity)(); }
extern "C" { void (*srv_entity)(); }
extern "C" { void (*srv_kill)(); }
extern "C" { void (*srv_make_root)(); }
extern "C" { void (*srv_insert)(); }
extern "C" { void (*srv_remove)(); }
extern "C" { void (*srv_vis_insert)(); }
extern "C" { void (*srv_vis_remove)(); }
extern "C" { void (*srv_vis_update)(); }
extern "C" { void (*srv_gs_store)(); }
extern "C" { void (*srv_gs_restore)(); }
extern "C" { void (*srv_net_receive)(); }
extern "C" { void (*srv_spawn_request)(); }
extern "C" { void (*srv_spawn_confirm)(); }
extern "C" { void (*srv_dm_store_sethandle)(); }
extern "C" { void (*srv_dm_play_sethandle)(); }
extern "C" { void (*srv_dm_store_gethandle)(); }
extern "C" { void (*srv_dm_play_gethandle)(); }
extern "C" { void (*srv_replicate)(); }
extern "C" { void (*srv_sleep_entity)(); }
extern "C" { void (*srv_wakeup_entity)(); }
extern "C" { void (*srv_spawn_script_ex)(); }
extern "C" { void (*srv_spawn_entity_ex)(); }

void srv_if_init(void *handle)
{
	srv_register_var_ptr = (void (*)())GetProcAddress((HMODULE)handle, "srv_register_var_ptr");
	srv_register_var_data = (void (*)())GetProcAddress((HMODULE)handle, "srv_register_var_data");
	srv_unregister_var = (void (*)())GetProcAddress((HMODULE)handle, "srv_unregister_var");
	srv_get_var = (void (*)())GetProcAddress((HMODULE)handle, "srv_get_var");
	srv_entity_register = (void (*)())GetProcAddress((HMODULE)handle, "srv_entity_register");
	srv_entity_remove = (void (*)())GetProcAddress((HMODULE)handle, "srv_entity_remove");
	srv_spawn_string = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_string");
	srv_spawn_child_script = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_child_script");
	srv_spawn_child_string = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_child_string");
	srv_spawn_script = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_script");
	srv_spawn_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_entity");
	srv_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_entity");
	srv_kill = (void (*)())GetProcAddress((HMODULE)handle, "srv_kill");
	srv_make_root = (void (*)())GetProcAddress((HMODULE)handle, "srv_make_root");
	srv_insert = (void (*)())GetProcAddress((HMODULE)handle, "srv_insert");
	srv_remove = (void (*)())GetProcAddress((HMODULE)handle, "srv_remove");
	srv_vis_insert = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_insert");
	srv_vis_remove = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_remove");
	srv_vis_update = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_update");
	srv_gs_store = (void (*)())GetProcAddress((HMODULE)handle, "srv_gs_store");
	srv_gs_restore = (void (*)())GetProcAddress((HMODULE)handle, "srv_gs_restore");
	srv_net_receive = (void (*)())GetProcAddress((HMODULE)handle, "srv_net_receive");
	srv_spawn_request = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_request");
	srv_spawn_confirm = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_confirm");
	srv_dm_store_sethandle = (void (*)())GetProcAddress((HMODULE)handle, "srv_dm_store_sethandle");
	srv_dm_play_sethandle = (void (*)())GetProcAddress((HMODULE)handle, "srv_dm_play_sethandle");
	srv_dm_store_gethandle = (void (*)())GetProcAddress((HMODULE)handle, "srv_dm_store_gethandle");
	srv_dm_play_gethandle = (void (*)())GetProcAddress((HMODULE)handle, "srv_dm_play_gethandle");
	srv_replicate = (void (*)())GetProcAddress((HMODULE)handle, "srv_replicate");
	srv_sleep_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_sleep_entity");
	srv_wakeup_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_wakeup_entity");
	srv_spawn_script_ex = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_script_ex");
	srv_spawn_entity_ex = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_entity_ex");
}
