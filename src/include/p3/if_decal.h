#ifndef IF_DECAL_H
#define IF_DECAL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct decal_params_t;

P3_IF(void, decal_api_request, (int));
P3_IF(void, decal_api_release, ());
P3_IF(void *, decal_place, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, const char *, const decal_params_t *, int, float));
P3_IF(entity_t *, decal_place_single, (entity_proc_t *, const vec3_t &, const vec3_t &, object_e *, const char *, void *, bool));
P3_IF(entity_t *, decal_place_fast, (entity_proc_t *, const colldesc_t *, const char *, void *, bool));
P3_IF(void, decal_remove, (tmatcher_t &, entity_proc_t *));
P3_IF(void, decal_remove_from, (const tmatcher_t &, entity_proc_t *));
P3_IF(void, decal_remove_single, (entity_proc_t *, void *));
P3_IF(void, decal_remove_all, ());
P3_IF(void, decal_unregister, (decal_e *, bool));
P3_IF(void, decal_register, (entity_proc_t *, entity_t *, int));
P3_IF(void, decal_set_limit, (unsigned char, unsigned int));
P3_IF(unsigned int, decal_get_limit, (unsigned char));
P3_IF(vptrlist_t *, decal_get_list, (unsigned char));

#endif
