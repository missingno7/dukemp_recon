#ifndef IF_PHYS_H
#define IF_PHYS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(phys_bound_collide);  // 7 argument words (call sites)
P3_IF_UNPROVEN(phys_ray_collide);  // 6 argument words (call sites)
P3_IF_UNPROVEN(phys_bound_test);  // 6 argument words (call sites)
P3_IF_UNPROVEN(phys_ray_test);  // 5 argument words (call sites)
P3_IF_UNPROVEN(phys_ray_visible);  // 4 argument words (call sites)
P3_IF_UNPROVEN(phys_simulate_step);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(phys_collide_history);  // 1 argument words (call sites)
P3_IF_UNPROVEN(phys_reassure_touch);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(phys_constraint_create);  // 4 argument words (call sites)
P3_IF_UNPROVEN(phys_constraint_delete);  // 2 argument words (call sites)

#endif
