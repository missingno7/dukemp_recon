// Calls of the host for impulses. A header of its own: in game_dll.obj these pointers are declared later than those of if_inp.h (order of equal hashes in .bss). File name ours.
#ifndef IF_IMPULSE_H
#define IF_IMPULSE_H
#include "p3_types.h"

struct impulse_t;

P3_IF(void, inp_reset_impulses, ());
P3_IF(void, inp_init_impulses, ());
P3_IF(float, inp_impulse_value, (int, int));
P3_IF(impulse_t *, inp_impulse_getaliased, (const char *));
P3_IF(impulse_t *, inp_impulse_get, (int));
P3_IF(void, inp_impulse_set, (int, int, float));

#endif
