// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_hw.h"

extern "C" { void (*hw_set_context)(struct hw_context_t *); }
extern "C" { struct hw_context_t *(*hw_get_context)(); }
extern "C" { void (*hw_set_new_context)(struct hw_context_t *); }
extern "C" { void (*hw_device_insert)(hw_device_t *); }
extern "C" { void (*hw_device_remove)(hw_device_t *); }
extern "C" { void (*hw_device_count)(); }
extern "C" { void (*hw_device_get)(); }
extern "C" { void (*hw_init)(); }
extern "C" { void (*hw_shutdown)(); }
extern "C" { void (*hw_suspend)(); }
extern "C" { void (*hw_revive)(); }

void hw_if_init(void *handle)
{
	hw_set_context = (void (*)(struct hw_context_t *))GetProcAddress((HMODULE)handle, "hw_set_context");
	hw_get_context = (struct hw_context_t *(*)())GetProcAddress((HMODULE)handle, "hw_get_context");
	hw_set_new_context = (void (*)(struct hw_context_t *))GetProcAddress((HMODULE)handle, "hw_set_new_context");
	hw_device_insert = (void (*)(hw_device_t *))GetProcAddress((HMODULE)handle, "hw_device_insert");
	hw_device_remove = (void (*)(hw_device_t *))GetProcAddress((HMODULE)handle, "hw_device_remove");
	hw_device_count = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_count");
	hw_device_get = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_get");
	hw_init = (void (*)())GetProcAddress((HMODULE)handle, "hw_init");
	hw_shutdown = (void (*)())GetProcAddress((HMODULE)handle, "hw_shutdown");
	hw_suspend = (void (*)())GetProcAddress((HMODULE)handle, "hw_suspend");
	hw_revive = (void (*)())GetProcAddress((HMODULE)handle, "hw_revive");
}
