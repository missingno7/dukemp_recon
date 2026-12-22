#ifndef IF_INP_H
#define IF_INP_H
#include "p3_types.h"
struct inp_event_t;
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(inp_register);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(inp_set_active);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_process);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(inp_get_mouse_state);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_set_mouse_state);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_cursor_reset);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_cursor_reset_lazy);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_get_mouse_sensitivity);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(inp_set_mouse_sensitivity);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(inp_trigger_name);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_trigger_ptr2code);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(inp_trigger_impulsealias);  // 3 argument words (call sites)
P3_IF_UNPROVEN(inp_trigger_command);  // 2 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_trigger);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_cursor_info);  // 2 argument words (call sites)
P3_IF_UNPROVEN(inp_add_constant_force);  // 4 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_force_feedback_playing);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(inp_force_feedback_stop);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(inp_process_force_feedback);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(inp_joy_switch);  // 2 argument words (call sites)
P3_IF_UNPROVEN(inp_joy_get_name);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(inp_joy_get_count);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(inp_reset_impulses);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_init_impulses);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(inp_impulse_value);  // 2 argument words (call sites)
P3_IF_UNPROVEN(inp_impulse_getaliased);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_impulse_get);  // 1 argument words (call sites)
P3_IF_UNPROVEN(inp_impulse_set);  // at least 3 argument words (callee)
P3_IF(void, inp_event, (struct inp_event_t *));  // signature: host source and call sites, ours
P3_IF_UNPROVEN(inp_cursor_set);  // 2 argument words (call sites)

#endif
