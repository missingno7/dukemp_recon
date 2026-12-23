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
P3_IF_UNPROVEN(decal_place_single);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(decal_place_fast);  // 5 argument words (call sites)
P3_IF_UNPROVEN(decal_remove);  // at least 2 argument words (callee)
P3_IF(void, decal_remove_from, (const tmatcher_t &, entity_proc_t *));
P3_IF(void, decal_remove_single, (entity_proc_t *, int));
P3_IF_UNPROVEN(decal_remove_all);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(decal_unregister);  // at least 1 argument words (callee)
P3_IF(void, decal_register, (entity_proc_t *, entity_t *, int));
P3_IF_UNPROVEN(decal_set_limit);  // 2 argument words (call sites and callee)
P3_IF_UNPROVEN(decal_get_limit);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(decal_get_list);  // at least 1 argument words (callee)

#endif
