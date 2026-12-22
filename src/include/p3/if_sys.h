#ifndef IF_SYS_H
#define IF_SYS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(sys_detect_caps);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(sys_frame);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(sys_get_lastdelta);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_get_random_seed);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_get_system_string);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_get_time);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(sys_get_timedelta);  // 1 argument words (call sites)
P3_IF_UNPROVEN(sys_get_var);  // 3 argument words (call sites)
P3_IF_UNPROVEN(sys_init);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(sys_library);  // 2 argument words (call sites)
P3_IF_UNPROVEN(sys_query_cap);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(sys_rand);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(sys_register_var_data);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(sys_register_var_ptr);  // 2 argument words (call sites)
P3_IF_UNPROVEN(sys_set_time);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(sys_shutdown);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_unload_library);  // 1 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_unload_libs);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(sys_unregister_var);  // 1 argument words (call sites)
P3_IF_UNPROVEN(sys_version);  // 3 argument words (call sites)
P3_IF_UNPROVEN(tmr_cycles_to_usec);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(tmr_get_cycles);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(tmr_read);  // at least 0 argument words (callee)

#endif
