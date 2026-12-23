#ifndef IF_INP_H
#define IF_INP_H
#include "p3_types.h"
struct inp_event_t;
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct trigger_t;

P3_IF_UNPROVEN(inp_register);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF(void, inp_set_active, (bool));
P3_IF(void, inp_process, ());
P3_IF(int, inp_get_mouse_state, ());
P3_IF(void, inp_set_mouse_state, (int));
P3_IF(void, inp_cursor_reset, ());
P3_IF(void, inp_cursor_reset_lazy, ());
P3_IF(float, inp_get_mouse_sensitivity, ());
P3_IF(void, inp_set_mouse_sensitivity, (float, bool));
P3_IF(trigger_t *, inp_trigger_name, (const char *));
P3_IF(unsigned int, inp_trigger_ptr2code, (trigger_t *));
P3_IF(trigger_t *, inp_trigger_impulsealias, (const char *, int, trigger_t *));
P3_IF(trigger_t *, inp_trigger_command, (const char *, trigger_t *));
P3_IF(trigger_t *, inp_trigger, (int));
P3_IF(void, inp_cursor_info, (float *, float *));
P3_IF(void, inp_add_constant_force, (int, int, int, float));
P3_IF(bool, inp_force_feedback_playing, (int));
P3_IF(bool, inp_force_feedback_stop, (int));
P3_IF(void, inp_process_force_feedback, (float));
P3_IF(bool, inp_joy_switch, (int, int));
P3_IF(bool, inp_joy_get_name, (int, char *, int));
P3_IF(int, inp_joy_get_count, ());
P3_IF(void, inp_event, (struct inp_event_t *));  // signature: host source and call sites, ours
P3_IF(void, inp_cursor_set, (float, float));

#endif
