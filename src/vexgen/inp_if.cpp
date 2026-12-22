// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include <sys/stat.h>
#include "p3/if_inp.h"

extern "C" { void (*inp_register)(); }
extern "C" { void (*inp_set_active)(); }
extern "C" { void (*inp_process)(); }
extern "C" { void (*inp_get_mouse_state)(); }
extern "C" { void (*inp_set_mouse_state)(); }
extern "C" { void (*inp_cursor_reset)(); }
extern "C" { void (*inp_cursor_reset_lazy)(); }
extern "C" { void (*inp_get_mouse_sensitivity)(); }
extern "C" { void (*inp_set_mouse_sensitivity)(); }
extern "C" { void (*inp_trigger_name)(); }
extern "C" { void (*inp_trigger_ptr2code)(); }
extern "C" { void (*inp_trigger_impulsealias)(); }
extern "C" { void (*inp_trigger_command)(); }
extern "C" { void (*inp_trigger)(); }
extern "C" { void (*inp_cursor_info)(); }
extern "C" { void (*inp_add_constant_force)(); }
extern "C" { void (*inp_force_feedback_playing)(); }
extern "C" { void (*inp_force_feedback_stop)(); }
extern "C" { void (*inp_process_force_feedback)(); }
extern "C" { void (*inp_joy_switch)(); }
extern "C" { void (*inp_joy_get_name)(); }
extern "C" { void (*inp_joy_get_count)(); }
extern "C" { void (*inp_reset_impulses)(); }
extern "C" { void (*inp_init_impulses)(); }
extern "C" { void (*inp_impulse_value)(); }
extern "C" { void (*inp_impulse_getaliased)(); }
extern "C" { void (*inp_impulse_get)(); }
extern "C" { void (*inp_impulse_set)(); }
extern "C" { void (*inp_event)(struct inp_event_t *); }

void inp_if_init(void *handle)
{
	inp_register = (void (*)())GetProcAddress((HMODULE)handle, "inp_register");
	inp_set_active = (void (*)())GetProcAddress((HMODULE)handle, "inp_set_active");
	inp_process = (void (*)())GetProcAddress((HMODULE)handle, "inp_process");
	inp_get_mouse_state = (void (*)())GetProcAddress((HMODULE)handle, "inp_get_mouse_state");
	inp_set_mouse_state = (void (*)())GetProcAddress((HMODULE)handle, "inp_set_mouse_state");
	inp_cursor_reset = (void (*)())GetProcAddress((HMODULE)handle, "inp_cursor_reset");
	inp_cursor_reset_lazy = (void (*)())GetProcAddress((HMODULE)handle, "inp_cursor_reset_lazy");
	inp_get_mouse_sensitivity = (void (*)())GetProcAddress((HMODULE)handle, "inp_get_mouse_sensitivity");
	inp_set_mouse_sensitivity = (void (*)())GetProcAddress((HMODULE)handle, "inp_set_mouse_sensitivity");
	inp_trigger_name = (void (*)())GetProcAddress((HMODULE)handle, "inp_trigger_name");
	inp_trigger_ptr2code = (void (*)())GetProcAddress((HMODULE)handle, "inp_trigger_ptr2code");
	inp_trigger_impulsealias = (void (*)())GetProcAddress((HMODULE)handle, "inp_trigger_impulsealias");
	inp_trigger_command = (void (*)())GetProcAddress((HMODULE)handle, "inp_trigger_command");
	inp_trigger = (void (*)())GetProcAddress((HMODULE)handle, "inp_trigger");
	inp_cursor_info = (void (*)())GetProcAddress((HMODULE)handle, "inp_cursor_info");
	inp_add_constant_force = (void (*)())GetProcAddress((HMODULE)handle, "inp_add_constant_force");
	inp_force_feedback_playing = (void (*)())GetProcAddress((HMODULE)handle, "inp_force_feedback_playing");
	inp_force_feedback_stop = (void (*)())GetProcAddress((HMODULE)handle, "inp_force_feedback_stop");
	inp_process_force_feedback = (void (*)())GetProcAddress((HMODULE)handle, "inp_process_force_feedback");
	inp_joy_switch = (void (*)())GetProcAddress((HMODULE)handle, "inp_joy_switch");
	inp_joy_get_name = (void (*)())GetProcAddress((HMODULE)handle, "inp_joy_get_name");
	inp_joy_get_count = (void (*)())GetProcAddress((HMODULE)handle, "inp_joy_get_count");
	inp_reset_impulses = (void (*)())GetProcAddress((HMODULE)handle, "inp_reset_impulses");
	inp_init_impulses = (void (*)())GetProcAddress((HMODULE)handle, "inp_init_impulses");
	inp_impulse_value = (void (*)())GetProcAddress((HMODULE)handle, "inp_impulse_value");
	inp_impulse_getaliased = (void (*)())GetProcAddress((HMODULE)handle, "inp_impulse_getaliased");
	inp_impulse_get = (void (*)())GetProcAddress((HMODULE)handle, "inp_impulse_get");
	inp_impulse_set = (void (*)())GetProcAddress((HMODULE)handle, "inp_impulse_set");
	inp_event = (void (*)(struct inp_event_t *))GetProcAddress((HMODULE)handle, "inp_event");
}
