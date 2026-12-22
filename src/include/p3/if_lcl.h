#ifndef IF_LCL_H
#define IF_LCL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(lcl_api_request);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(lcl_api_release);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(lcl_callback);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(lcl_translate);  // 3 argument words (call sites)

#endif
