#ifndef PRISM3D_DECAL_H
#define PRISM3D_DECAL_H
// Decals of the main program (0x1a980-0x1b10c). Names of the functions: exports. Parameters: ours, types from the callers.
#include "prism3d/prism3d.h"
#include "p3/p3_collide.h"
#include "p3/p3_containers.h"
#include "game/entities.h"

P3_EXPORT void decal_api_request(int limit);
P3_EXPORT void decal_api_release();
P3_EXPORT entity_t *decal_place(entity_proc_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *matcher, const char *script, void *params, bool fixed, float time);
P3_EXPORT entity_t *decal_place_single(entity_proc_t *w, const vec3_t &from, const vec3_t &to, object_e *e, const char *script, void *params, bool fixed);
P3_EXPORT entity_t *decal_place_fast(entity_proc_t *w, const colldesc_t *cd, const char *script, void *params, bool fixed);
P3_EXPORT void decal_remove(tmatcher_t &matcher, entity_proc_t *w);
P3_EXPORT void decal_remove_from(tmatcher_t *matcher, entity_proc_t *w);
P3_EXPORT bool decal_remove_single(entity_proc_t *w, decal_e *decal);
P3_EXPORT void decal_unregister(decal_e *decal, bool forget);
P3_EXPORT void decal_register(entity_proc_t *w, decal_e *decal, unsigned int count);
P3_EXPORT void decal_remove_all();
P3_EXPORT void decal_set_limit(unsigned char type, unsigned int limit);
P3_EXPORT unsigned int decal_get_limit(unsigned char type);
P3_EXPORT vptrlist_t *decal_get_list(unsigned char type);

#endif
