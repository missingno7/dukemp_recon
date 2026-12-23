#ifndef IF_SYS_H
#define IF_SYS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(sys_init);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(sys_shutdown);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_frame);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(sys_get_system_string);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_detect_caps);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(sys_query_cap);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(sys_set_time);  // at least 2 argument words (callee)
P3_IF(float, sys_get_time, ());
P3_IF(float, sys_get_timedelta, (void *));
P3_IF_UNPROVEN(sys_get_lastdelta);  // 0 argument words (call sites and callee)
P3_IF(float, sys_rand, ());
P3_IF(unsigned int, sys_get_random_seed, ());
P3_IF(dlguard_proc_t *, sys_library, (const char *, bool));
P3_IF_UNPROVEN(sys_unload_library);  // 1 argument words (call sites and callee)
P3_IF_UNPROVEN(sys_unload_libs);  // at least 0 argument words (callee)
P3_IF(void, sys_register_var_ptr, (const char *, void *));
P3_IF_UNPROVEN(sys_register_var_data);  // at least 3 argument words (callee)
P3_IF(void, sys_unregister_var, (const char *));
P3_IF(void *, sys_get_var, (const char *, void *, int *));
P3_IF(void, sys_version, (int *, int *, int *));  // signature: host source and call sites, ours

#endif
