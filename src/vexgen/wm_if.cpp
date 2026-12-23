// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_wm.h"

extern "C" { bool (*wm_create)(int, void *); }
extern "C" { void (*wm_close)(int); }
extern "C" { void (*wm_show)(int); }
extern "C" { void (*wm_hide)(int); }
extern "C" { void (*wm_object)(int, object_e *); }
extern "C" { entity_t * (*wm_get_object)(int); }
extern "C" { void (*wm_alt_object)(int, object_e *); }
extern "C" { void (*wm_input)(int, entity_t *); }
extern "C" { entity_t * (*wm_get_input)(int); }
extern "C" { void (*wm_profile)(int, int); }
extern "C" { void (*wm_close_inst)(int, object_e *); }
extern "C" { void (*wm_draw)(); }

void wm_if_init(void *handle)
{
	wm_create = (bool (*)(int, void *))GetProcAddress((HMODULE)handle, "wm_create");
	wm_close = (void (*)(int))GetProcAddress((HMODULE)handle, "wm_close");
	wm_show = (void (*)(int))GetProcAddress((HMODULE)handle, "wm_show");
	wm_hide = (void (*)(int))GetProcAddress((HMODULE)handle, "wm_hide");
	wm_object = (void (*)(int, object_e *))GetProcAddress((HMODULE)handle, "wm_object");
	wm_get_object = (entity_t * (*)(int))GetProcAddress((HMODULE)handle, "wm_get_object");
	wm_alt_object = (void (*)(int, object_e *))GetProcAddress((HMODULE)handle, "wm_alt_object");
	wm_input = (void (*)(int, entity_t *))GetProcAddress((HMODULE)handle, "wm_input");
	wm_get_input = (entity_t * (*)(int))GetProcAddress((HMODULE)handle, "wm_get_input");
	wm_profile = (void (*)(int, int))GetProcAddress((HMODULE)handle, "wm_profile");
	wm_close_inst = (void (*)(int, object_e *))GetProcAddress((HMODULE)handle, "wm_close_inst");
	wm_draw = (void (*)())GetProcAddress((HMODULE)handle, "wm_draw");
}
