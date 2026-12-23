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
P3_IF(void, spawn_draw_server, (entity_proc_t *, const vec3_t &));
P3_IF(void, spawn_search, (const char *, ...));
P3_IF(entity_t *, spawn_search_get, ());
P3_IF(void, spawn_search_stop, ());
P3_IF_UNPROVEN(spawn_server_add);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_server_delete);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(spawn_set_value);  // 2 argument words (call sites)
P3_IF(void, spawn_set_pin, (int, int, const char *, unsigned long));
P3_IF_UNPROVEN(spawn_connect);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(spawn_disconnect);  // at least 0 argument words (callee)
P3_IF(entity_proc_t *, spawn_allocate_server, ());
P3_IF(entity_proc_t *, spawn_allocate_world, (const char *));
P3_IF(void, spawn_deallocate_world, (entity_proc_t *));
P3_IF(void, spawn_set_game_proc, (vprocess_t *));
P3_IF(entity_proc_t *, spawn_game_world_alloc, (const char *));
P3_IF(void, spawn_game_world_free, (entity_proc_t *));
P3_IF(bool, spawn_connected, ());
P3_IF(void, spawn_try_connect, (const char *));
P3_IF(entity_proc_t *, spawn_try_connect_world, (const char *));
P3_IF(void, spawn_disconnect_world, (entity_proc_t *));
P3_IF(bool, spawn_updated, ());
P3_IF(void, spawn_update_master_list, ());
P3_IF(vdatalist_t *, spawn_get_master_world_list, ());
P3_IF_UNPROVEN(spawn_get_iface);  // 1 argument words (call sites)
P3_IF_UNPROVEN(spawn_get_master_list);  // at least 0 argument words (callee)

#endif
