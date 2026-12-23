#ifndef IF_SRV_H
#define IF_SRV_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, srv_register_var_ptr, (entity_proc_t *, const char *, void *));
P3_IF(void, srv_register_var_data, (entity_proc_t *, const char *, void *, int));
P3_IF(void, srv_unregister_var, (entity_proc_t *, const char *));
P3_IF(void *, srv_get_var, (entity_proc_t *, const char *, void *, int *));
P3_IF(void, srv_entity_register, (entity_proc_t *, entity_t *));
P3_IF(void, srv_entity_remove, (entity_proc_t *, entity_t *));
P3_IF_UNPROVEN(srv_spawn_string);  // 3 argument words (call sites and callee)
P3_IF(entity_t *, srv_spawn_child_script, (entity_proc_t *, const char *, const char *, bool));
P3_IF_UNPROVEN(srv_spawn_child_string);  // 4 argument words (call sites)
P3_IF(entity_t *, srv_spawn_script, (entity_proc_t *, const char *, const char *));
P3_IF(entity_t *, srv_spawn_entity, (entity_proc_t *, const char *, const char *));
P3_IF_UNPROVEN(srv_entity);  // 4 argument words (call sites)
P3_IF(void, srv_kill, (entity_proc_t *, entity_t *));
P3_IF_UNPROVEN(srv_make_root);  // at least 2 argument words (callee)
P3_IF(void, srv_insert, (entity_proc_t *, entity_t *));
P3_IF(void, srv_remove, (entity_proc_t *, entity_t *));
P3_IF(void, srv_vis_insert, (entity_proc_t *, entity_t *));
P3_IF(void, srv_vis_remove, (entity_proc_t *, entity_t *));
P3_IF(void, srv_vis_update, (entity_proc_t *, entity_t *));
P3_IF(void, srv_gs_store, (entity_proc_t *, void *));
P3_IF(void, srv_gs_restore, (entity_proc_t *, void *));
P3_IF(int, srv_net_receive, (entity_proc_t *, void *, int));
P3_IF(void *, srv_spawn_request, (entity_proc_t *, const char *, const char *));
P3_IF(entity_t *, srv_spawn_confirm, (entity_proc_t *, void *));
P3_IF(void, srv_dm_store_sethandle, (entity_proc_t *, void *));
P3_IF(void, srv_dm_play_sethandle, (entity_proc_t *, void *));
P3_IF(void *, srv_dm_store_gethandle, (entity_proc_t *));
P3_IF(void *, srv_dm_play_gethandle, (entity_proc_t *));
P3_IF(void, srv_replicate, (entity_proc_t *, entity_t *));
P3_IF(void, srv_sleep_entity, (entity_proc_t *, entity_t *));
P3_IF(void, srv_wakeup_entity, (entity_proc_t *, entity_t *));
P3_IF(entity_t *, srv_spawn_script_ex, (entity_proc_t *, const char *, const char *, ent_role_t, ent_role_t));
P3_IF_UNPROVEN(srv_spawn_entity_ex);  // at least 5 argument words (callee)
P3_IF(const char *, srv_world_name, (entity_proc_t *));

#endif
