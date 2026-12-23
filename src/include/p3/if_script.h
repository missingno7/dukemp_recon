#ifndef IF_SCRIPT_H
#define IF_SCRIPT_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct ent_class_t;
P3_IF(void, script_init, ());
P3_IF(void, script_link_dlls, (const char *, bool));
P3_IF(void, script_link_client, (const char *));
P3_IF(void, script_register, (const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_base_t *(*)(const char *)), void (*)(entity_base_t *), entity_base_t *(*)(const char *)));
P3_IF(void, script_delete_db, ());
P3_IF(ent_class_t *, script_get_list, ());

#endif
