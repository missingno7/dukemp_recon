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
extern "C" { entity_t * (*srv_spawn_child_script)(entity_proc_t *, const char *, const char *, bool); }
extern "C" { void (*srv_spawn_child_string)(); }
extern "C" { entity_t * (*srv_spawn_script)(entity_proc_t *, const char *, const char *); }
extern "C" { entity_t * (*srv_spawn_entity)(entity_proc_t *, const char *, const char *); }
extern "C" { void (*srv_entity)(); }
extern "C" { void (*srv_kill)(entity_proc_t *, entity_t *); }
extern "C" { void (*srv_make_root)(); }
extern "C" { void (*srv_insert)(entity_proc_t *, entity_t *); }
extern "C" { void (*srv_remove)(entity_proc_t *, entity_t *); }
extern "C" { void (*srv_vis_insert)(); }
extern "C" { void (*srv_vis_remove)(); }
extern "C" { void (*srv_vis_update)(); }
extern "C" { void (*srv_gs_store)(entity_proc_t *, void *); }
extern "C" { void (*srv_gs_restore)(entity_proc_t *, void *); }
extern "C" { void (*srv_net_receive)(); }
extern "C" { void * (*srv_spawn_request)(entity_proc_t *, const char *, const char *); }
extern "C" { entity_t * (*srv_spawn_confirm)(entity_proc_t *, void *); }
extern "C" { void (*srv_dm_store_sethandle)(entity_proc_t *, void *); }
extern "C" { void (*srv_dm_play_sethandle)(entity_proc_t *, void *); }
extern "C" { void * (*srv_dm_store_gethandle)(entity_proc_t *); }
extern "C" { void * (*srv_dm_play_gethandle)(entity_proc_t *); }
extern "C" { void (*srv_replicate)(entity_proc_t *, entity_t *); }
extern "C" { void (*srv_sleep_entity)(); }
extern "C" { void (*srv_wakeup_entity)(); }
extern "C" { entity_t * (*srv_spawn_script_ex)(entity_proc_t *, const char *, const char *, ent_role_t, ent_role_t); }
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
	srv_spawn_child_script = (entity_t * (*)(entity_proc_t *, const char *, const char *, bool))GetProcAddress((HMODULE)handle, "srv_spawn_child_script");
	srv_spawn_child_string = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_child_string");
	srv_spawn_script = (entity_t * (*)(entity_proc_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "srv_spawn_script");
	srv_spawn_entity = (entity_t * (*)(entity_proc_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "srv_spawn_entity");
	srv_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_entity");
	srv_kill = (void (*)(entity_proc_t *, entity_t *))GetProcAddress((HMODULE)handle, "srv_kill");
	srv_make_root = (void (*)())GetProcAddress((HMODULE)handle, "srv_make_root");
	srv_insert = (void (*)(entity_proc_t *, entity_t *))GetProcAddress((HMODULE)handle, "srv_insert");
	srv_remove = (void (*)(entity_proc_t *, entity_t *))GetProcAddress((HMODULE)handle, "srv_remove");
	srv_vis_insert = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_insert");
	srv_vis_remove = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_remove");
	srv_vis_update = (void (*)())GetProcAddress((HMODULE)handle, "srv_vis_update");
	srv_gs_store = (void (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "srv_gs_store");
	srv_gs_restore = (void (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "srv_gs_restore");
	srv_net_receive = (void (*)())GetProcAddress((HMODULE)handle, "srv_net_receive");
	srv_spawn_request = (void * (*)(entity_proc_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "srv_spawn_request");
	srv_spawn_confirm = (entity_t * (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "srv_spawn_confirm");
	srv_dm_store_sethandle = (void (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "srv_dm_store_sethandle");
	srv_dm_play_sethandle = (void (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "srv_dm_play_sethandle");
	srv_dm_store_gethandle = (void * (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "srv_dm_store_gethandle");
	srv_dm_play_gethandle = (void * (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "srv_dm_play_gethandle");
	srv_replicate = (void (*)(entity_proc_t *, entity_t *))GetProcAddress((HMODULE)handle, "srv_replicate");
	srv_sleep_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_sleep_entity");
	srv_wakeup_entity = (void (*)())GetProcAddress((HMODULE)handle, "srv_wakeup_entity");
	srv_spawn_script_ex = (entity_t * (*)(entity_proc_t *, const char *, const char *, ent_role_t, ent_role_t))GetProcAddress((HMODULE)handle, "srv_spawn_script_ex");
	srv_spawn_entity_ex = (void (*)())GetProcAddress((HMODULE)handle, "srv_spawn_entity_ex");
}
