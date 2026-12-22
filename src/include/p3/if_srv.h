#ifndef IF_SRV_H
#define IF_SRV_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(srv_register_var_ptr);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(srv_register_var_data);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(srv_unregister_var);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_get_var);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(srv_entity_register);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_entity_remove);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_spawn_string);  // 3 argument words (call sites and callee)
P3_IF_UNPROVEN(srv_spawn_child_script);  // 4 argument words (call sites)
P3_IF_UNPROVEN(srv_spawn_child_string);  // 4 argument words (call sites)
P3_IF_UNPROVEN(srv_spawn_script);  // 3 argument words (call sites)
P3_IF_UNPROVEN(srv_spawn_entity);  // 3 argument words (call sites)
P3_IF_UNPROVEN(srv_entity);  // 4 argument words (call sites)
P3_IF_UNPROVEN(srv_kill);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_make_root);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_insert);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_remove);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_vis_insert);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_vis_remove);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_vis_update);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_gs_store);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_gs_restore);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_net_receive);  // 3 argument words (call sites)
P3_IF_UNPROVEN(srv_spawn_request);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(srv_spawn_confirm);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_dm_store_sethandle);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_dm_play_sethandle);  // 2 argument words (call sites and callee)
P3_IF_UNPROVEN(srv_dm_store_gethandle);  // 1 argument words (call sites)
P3_IF_UNPROVEN(srv_dm_play_gethandle);  // 1 argument words (call sites)
P3_IF_UNPROVEN(srv_replicate);  // 2 argument words (call sites)
P3_IF_UNPROVEN(srv_sleep_entity);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_wakeup_entity);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(srv_spawn_script_ex);  // 5 argument words (call sites)
P3_IF_UNPROVEN(srv_spawn_entity_ex);  // at least 5 argument words (callee)
P3_IF_UNPROVEN(srv_world_name);  // at least 1 argument words (callee)

#endif
