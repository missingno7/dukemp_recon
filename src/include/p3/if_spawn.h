#ifndef IF_SPAWN_H
#define IF_SPAWN_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(spawn_replicate_entity);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(spawn_get_server_n);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_get_sid);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_get_server);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_display_connections);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(spawn_draw_server);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(spawn_search);  // 4 argument words (call sites)
P3_IF_UNPROVEN(spawn_search_get);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(spawn_search_stop);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_server_add);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_server_delete);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_set_value);  // 2 argument words (call sites)
P3_IF_UNPROVEN(spawn_set_pin);  // 4 argument words (call sites)
P3_IF_UNPROVEN(spawn_connect);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(spawn_disconnect);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(spawn_allocate_server);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_allocate_world);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_deallocate_world);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_set_game_proc);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_game_world_alloc);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_game_world_free);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_connected);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_try_connect);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_try_connect_world);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_disconnect_world);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_updated);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_update_master_list);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_get_master_world_list);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(spawn_get_iface);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_get_master_list);  // at least 0 argument words (callee)

#endif
