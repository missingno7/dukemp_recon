// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_wm.h"

extern "C" { void (*wm_create)(); }
extern "C" { void (*wm_close)(); }
extern "C" { void (*wm_show)(); }
extern "C" { void (*wm_hide)(); }
extern "C" { void (*wm_object)(); }
extern "C" { void (*wm_get_object)(); }
extern "C" { void (*wm_alt_object)(); }
extern "C" { void (*wm_input)(); }
extern "C" { void (*wm_get_input)(); }
extern "C" { void (*wm_profile)(); }
extern "C" { void (*wm_close_inst)(); }
extern "C" { void (*wm_draw)(); }

void wm_if_init(void *handle)
{
	wm_create = (void (*)())GetProcAddress((HMODULE)handle, "wm_create");
	wm_close = (void (*)())GetProcAddress((HMODULE)handle, "wm_close");
	wm_show = (void (*)())GetProcAddress((HMODULE)handle, "wm_show");
	wm_hide = (void (*)())GetProcAddress((HMODULE)handle, "wm_hide");
	wm_object = (void (*)())GetProcAddress((HMODULE)handle, "wm_object");
	wm_get_object = (void (*)())GetProcAddress((HMODULE)handle, "wm_get_object");
	wm_alt_object = (void (*)())GetProcAddress((HMODULE)handle, "wm_alt_object");
	wm_input = (void (*)())GetProcAddress((HMODULE)handle, "wm_input");
	wm_get_input = (void (*)())GetProcAddress((HMODULE)handle, "wm_get_input");
	wm_profile = (void (*)())GetProcAddress((HMODULE)handle, "wm_profile");
	wm_close_inst = (void (*)())GetProcAddress((HMODULE)handle, "wm_close_inst");
	wm_draw = (void (*)())GetProcAddress((HMODULE)handle, "wm_draw");
}
