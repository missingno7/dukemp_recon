#ifndef IF_UI_H
#define IF_UI_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

class ui_window_e;

struct ui_event_t;
typedef int (*ui_ctrl_proc_t)(ui_event_t *);	// what the pressed control means for the menus (name ours)

P3_IF_UNPROVEN(ui_command);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(ui_winsert_ptr);  // at least 5 argument words (callee)
P3_IF(ui_window_e *, ui_winsert_src, (const char *, const char *, int, const char *, const char *));
P3_IF_UNPROVEN(ui_winsert_str);  // at least 5 argument words (callee)
P3_IF(void, ui_wremove, (ui_window_e *));
P3_IF(void, ui_whide, (void *));
P3_IF(void, ui_wshow, (void *, int));
P3_IF(void, ui_worder, (ui_window_e *, int));
P3_IF(ui_window_e *, ui_wget, (const char *, const char *, int));
P3_IF_UNPROVEN(ui_wsearch);  // at least 3 argument words (callee)
P3_IF(void, ui_wfocus, (ui_window_e *));
P3_IF_UNPROVEN(ui_wfocused);  // at least 0 argument words (callee)
P3_IF(void, ui_pinsert, (int, entity_t *));
P3_IF_UNPROVEN(ui_premove);  // at least 1 argument words (callee)
P3_IF(void, ui_pshow, (int));
P3_IF(void, ui_phide, (int));
P3_IF(void *, ui_pget, (int));
P3_IF(int, ui_phigh, ());
P3_IF_UNPROVEN(ui_set_splash);  // at least 1 argument words (callee)
P3_IF(void, ui_set_ctrlcallback, (ui_ctrl_proc_t));
P3_IF(ui_ctrl_proc_t, ui_get_ctrlcallback, ());
P3_IF(ui_window_e *, ui_winsert3d_src, (entity_proc_t *, const char *, const char *));
P3_IF(void, ui_wremove3d, (entity_proc_t *, ui_window_e *));
P3_IF(void, ui_wdraw3d, (ui_window_e *, vec3_t, vec3_t, vec3_t, int));

#endif
