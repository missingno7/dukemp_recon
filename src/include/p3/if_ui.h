#ifndef IF_UI_H
#define IF_UI_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(ui_command);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(ui_winsert_ptr);  // at least 5 argument words (callee)
P3_IF_UNPROVEN(ui_winsert_src);  // at least 5 argument words (callee)
P3_IF_UNPROVEN(ui_winsert_str);  // at least 5 argument words (callee)
P3_IF_UNPROVEN(ui_wremove);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_whide);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_wshow);  // 2 argument words (call sites)
P3_IF_UNPROVEN(ui_worder);  // 2 argument words (call sites)
P3_IF_UNPROVEN(ui_wget);  // 3 argument words (call sites)
P3_IF_UNPROVEN(ui_wsearch);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(ui_wfocus);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_wfocused);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(ui_pinsert);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(ui_premove);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(ui_pshow);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_phide);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_pget);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_phigh);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(ui_set_splash);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(ui_set_ctrlcallback);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ui_get_ctrlcallback);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(ui_winsert3d_src);  // 3 argument words (call sites)
P3_IF_UNPROVEN(ui_wremove3d);  // 2 argument words (call sites)
P3_IF_UNPROVEN(ui_wdraw3d);  // 11 argument words (call sites)

#endif
