#ifndef IF_SCRIPT_H
#define IF_SCRIPT_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(script_init);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(script_link_dlls);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(script_link_client);  // at least 1 argument words (callee)
P3_IF(void, script_register, (const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_base_t *(*)(const char *)), void (*)(entity_base_t *), entity_base_t *(*)(const char *)));
P3_IF_UNPROVEN(script_delete_db);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(script_prog);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_string);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_spawn);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_kill);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_get_list);  // at least 0 argument words (callee)

#endif
