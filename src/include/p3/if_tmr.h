// Clock functions of the host. Apart from if_sys.h: in the .bss of the plugins they are declared after the memory interface.
#ifndef IF_TMR_H
#define IF_TMR_H
#include "p3_types.h"

P3_IF_UNPROVEN(tmr_cycles_to_usec);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(tmr_get_cycles);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(tmr_read);  // at least 0 argument words (callee)

#endif
