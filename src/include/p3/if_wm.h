#ifndef IF_WM_H
#define IF_WM_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(wm_alt_object);  // 2 argument words (call sites)
P3_IF_UNPROVEN(wm_close);  // 1 argument words (call sites)
P3_IF_UNPROVEN(wm_close_inst);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(wm_create);  // 2 argument words (call sites)
P3_IF_UNPROVEN(wm_draw);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(wm_get_input);  // 1 argument words (call sites)
P3_IF_UNPROVEN(wm_get_object);  // 1 argument words (call sites)
P3_IF_UNPROVEN(wm_hide);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(wm_input);  // 2 argument words (call sites)
P3_IF_UNPROVEN(wm_object);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(wm_profile);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(wm_show);  // 1 argument words (call sites)

#endif
