#ifndef IF_HW_H
#define IF_HW_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(hw_device_count);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(hw_device_get);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_device_insert);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_device_remove);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_get_context);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(hw_init);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(hw_revive);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_set_context);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_set_new_context);  // 1 argument words (call sites)
P3_IF_UNPROVEN(hw_shutdown);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(hw_suspend);  // 1 argument words (call sites)

#endif
