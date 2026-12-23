#ifndef IF_PHYS_H
#define IF_PHYS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct phys_constraint_t;

P3_IF(bool, phys_bound_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *));
P3_IF(bool, phys_ray_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *));
P3_IF(colldesc_t *, phys_bound_test, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(colldesc_t *, phys_ray_test, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(int, phys_ray_visible, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *));
P3_IF(void, phys_simulate_step, (entity_proc_t *, object_e *, const vec3_t &, vec3_t *));
P3_IF(vdatalist_t *, phys_collide_history, (entity_proc_t *));
P3_IF(void, phys_reassure_touch, (entity_proc_t *, object_e *, object_e *));
P3_IF(phys_constraint_t *, phys_constraint_create, (entity_proc_t *, int, entity_t *, entity_t *));
P3_IF(void, phys_constraint_delete, (entity_proc_t *, phys_constraint_t *));

#endif
