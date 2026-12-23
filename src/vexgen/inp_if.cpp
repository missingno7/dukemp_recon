// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include <sys/stat.h>
#include "p3/if_inp.h"
#include "p3/if_impulse.h"

extern "C" { void (*inp_register)(); }
extern "C" { void (*inp_set_active)(bool); }
extern "C" { void (*inp_process)(); }
extern "C" { int (*inp_get_mouse_state)(); }
extern "C" { void (*inp_set_mouse_state)(int); }
extern "C" { void (*inp_cursor_reset)(); }
extern "C" { void (*inp_cursor_reset_lazy)(); }
extern "C" { float (*inp_get_mouse_sensitivity)(); }
extern "C" { void (*inp_set_mouse_sensitivity)(float, bool); }
extern "C" { trigger_t * (*inp_trigger_name)(const char *); }
extern "C" { unsigned int (*inp_trigger_ptr2code)(trigger_t *); }
extern "C" { trigger_t * (*inp_trigger_impulsealias)(const char *, int, trigger_t *); }
extern "C" { trigger_t * (*inp_trigger_command)(const char *, trigger_t *); }
extern "C" { trigger_t * (*inp_trigger)(int); }
extern "C" { void (*inp_cursor_info)(float *, float *); }
extern "C" { void (*inp_add_constant_force)(int, int, int, float); }
extern "C" { bool (*inp_force_feedback_playing)(int); }
extern "C" { bool (*inp_force_feedback_stop)(int); }
extern "C" { void (*inp_process_force_feedback)(float); }
extern "C" { bool (*inp_joy_switch)(int, int); }
extern "C" { bool (*inp_joy_get_name)(int, char *, int); }
extern "C" { int (*inp_joy_get_count)(); }
extern "C" { void (*inp_reset_impulses)(); }
extern "C" { void (*inp_init_impulses)(); }
extern "C" { float (*inp_impulse_value)(int, int); }
extern "C" { impulse_t * (*inp_impulse_getaliased)(const char *); }
extern "C" { impulse_t * (*inp_impulse_get)(int); }
extern "C" { void (*inp_impulse_set)(int, int, float); }
extern "C" { void (*inp_event)(struct inp_event_t *); }

void inp_if_init(void *handle)
{
	inp_register = (void (*)())GetProcAddress((HMODULE)handle, "inp_register");
	inp_set_active = (void (*)(bool))GetProcAddress((HMODULE)handle, "inp_set_active");
	inp_process = (void (*)())GetProcAddress((HMODULE)handle, "inp_process");
	inp_get_mouse_state = (int (*)())GetProcAddress((HMODULE)handle, "inp_get_mouse_state");
	inp_set_mouse_state = (void (*)(int))GetProcAddress((HMODULE)handle, "inp_set_mouse_state");
	inp_cursor_reset = (void (*)())GetProcAddress((HMODULE)handle, "inp_cursor_reset");
	inp_cursor_reset_lazy = (void (*)())GetProcAddress((HMODULE)handle, "inp_cursor_reset_lazy");
	inp_get_mouse_sensitivity = (float (*)())GetProcAddress((HMODULE)handle, "inp_get_mouse_sensitivity");
	inp_set_mouse_sensitivity = (void (*)(float, bool))GetProcAddress((HMODULE)handle, "inp_set_mouse_sensitivity");
	inp_trigger_name = (trigger_t * (*)(const char *))GetProcAddress((HMODULE)handle, "inp_trigger_name");
	inp_trigger_ptr2code = (unsigned int (*)(trigger_t *))GetProcAddress((HMODULE)handle, "inp_trigger_ptr2code");
	inp_trigger_impulsealias = (trigger_t * (*)(const char *, int, trigger_t *))GetProcAddress((HMODULE)handle, "inp_trigger_impulsealias");
	inp_trigger_command = (trigger_t * (*)(const char *, trigger_t *))GetProcAddress((HMODULE)handle, "inp_trigger_command");
	inp_trigger = (trigger_t * (*)(int))GetProcAddress((HMODULE)handle, "inp_trigger");
	inp_cursor_info = (void (*)(float *, float *))GetProcAddress((HMODULE)handle, "inp_cursor_info");
	inp_add_constant_force = (void (*)(int, int, int, float))GetProcAddress((HMODULE)handle, "inp_add_constant_force");
	inp_force_feedback_playing = (bool (*)(int))GetProcAddress((HMODULE)handle, "inp_force_feedback_playing");
	inp_force_feedback_stop = (bool (*)(int))GetProcAddress((HMODULE)handle, "inp_force_feedback_stop");
	inp_process_force_feedback = (void (*)(float))GetProcAddress((HMODULE)handle, "inp_process_force_feedback");
	inp_joy_switch = (bool (*)(int, int))GetProcAddress((HMODULE)handle, "inp_joy_switch");
	inp_joy_get_name = (bool (*)(int, char *, int))GetProcAddress((HMODULE)handle, "inp_joy_get_name");
	inp_joy_get_count = (int (*)())GetProcAddress((HMODULE)handle, "inp_joy_get_count");
	inp_reset_impulses = (void (*)())GetProcAddress((HMODULE)handle, "inp_reset_impulses");
	inp_init_impulses = (void (*)())GetProcAddress((HMODULE)handle, "inp_init_impulses");
	inp_impulse_value = (float (*)(int, int))GetProcAddress((HMODULE)handle, "inp_impulse_value");
	inp_impulse_getaliased = (impulse_t * (*)(const char *))GetProcAddress((HMODULE)handle, "inp_impulse_getaliased");
	inp_impulse_get = (impulse_t * (*)(int))GetProcAddress((HMODULE)handle, "inp_impulse_get");
	inp_impulse_set = (void (*)(int, int, float))GetProcAddress((HMODULE)handle, "inp_impulse_set");
	inp_event = (void (*)(struct inp_event_t *))GetProcAddress((HMODULE)handle, "inp_event");
}
