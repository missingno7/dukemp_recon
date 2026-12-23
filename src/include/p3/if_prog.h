// Calls of the host for running scripts. A header of its own: in game_dll.obj these pointers are declared later than those of if_script.h (order of equal hashes in .bss). File name ours.
#ifndef IF_PROG_H
#define IF_PROG_H
#include "p3_types.h"

P3_IF_UNPROVEN(script_prog);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_string);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_spawn);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(script_kill);  // nothing known  // dead: requested by the glue, exported by no module

#endif
