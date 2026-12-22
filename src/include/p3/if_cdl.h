#ifndef IF_CDL_H
#define IF_CDL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(cdl_param);  // 2 argument words (call sites)
P3_IF_UNPROVEN(cdl_argc);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(cdl_argv);  // 1 argument words (call sites)

#endif
