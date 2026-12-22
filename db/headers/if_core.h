#ifndef IF_CORE_H
#define IF_CORE_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(core_create_context_gwindow);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(core_create_context_window);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(core_destroy_context_gwindow);  // 1 argument words (call sites)

#endif
