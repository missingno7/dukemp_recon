// Calls of the host for impulses. A header of its own: in game_dll.obj these pointers are declared later than those of if_inp.h (order of equal hashes in .bss). File name ours.
#ifndef IF_IMPULSE_H
#define IF_IMPULSE_H
#include "p3_types.h"

struct impulse_t;

P3_IF_UNPROVEN(inp_reset_impulses);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_init_impulses);  // 0 argument words (call sites and callee)
P3_IF(float, inp_impulse_value, (int, int));
P3_IF_UNPROVEN(inp_impulse_getaliased);  // 1 argument words (call sites)
P3_IF(impulse_t *, inp_impulse_get, (int));
P3_IF_UNPROVEN(inp_impulse_set);  // at least 3 argument words (callee)

#endif
