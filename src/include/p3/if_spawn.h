#ifndef IF_SPAWN_H
#define IF_SPAWN_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

class net_if_t;
P3_IF_UNPROVEN(spawn_replicate_entity);  // at least 0 argument words (callee)
P3_IF(entity_proc_t *, spawn_get_server_n, (const char *));
P3_IF(int, spawn_get_sid, (const char *));
P3_IF(entity_proc_t *, spawn_get_server, (int));
P3_IF_UNPROVEN(spawn_display_connections);  // at least 0 argument words (callee)
P3_IF(void, spawn_draw_server, (entity_proc_t *, const vec3_t &));
P3_IF(void, spawn_search, (const char *, ...));
P3_IF(entity_t *, spawn_search_get, ());
P3_IF(void, spawn_search_stop, ());
P3_IF(void, spawn_server_add, (entity_proc_t *));
P3_IF(void, spawn_server_delete, (entity_proc_t *));
P3_IF(bool, spawn_set_value, (const char *, const char *));
P3_IF(bool, spawn_set_pin, (const char *, unsigned long, unsigned long, long));  // from its definition; the debug information of pmd.dll has (int, int, const char *, unsigned long)
P3_IF_UNPROVEN(spawn_connect);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF(void, spawn_disconnect, ());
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
P3_IF(net_if_t *, spawn_get_iface, (int));
P3_IF(vdatalist_t *, spawn_get_master_list, ());

#endif
