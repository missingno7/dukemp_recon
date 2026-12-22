// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>

extern "C" { void (*hw_set_context)(); }
extern "C" { void (*hw_get_context)(); }
extern "C" { void (*hw_set_new_context)(); }
extern "C" { void (*hw_device_insert)(); }
extern "C" { void (*hw_device_remove)(); }
extern "C" { void (*hw_device_count)(); }
extern "C" { void (*hw_device_get)(); }
extern "C" { void (*hw_init)(); }
extern "C" { void (*hw_shutdown)(); }
extern "C" { void (*hw_suspend)(); }
extern "C" { void (*hw_revive)(); }

void hw_if_init(void *handle)
{
	hw_set_context = (void (*)())GetProcAddress((HMODULE)handle, "hw_set_context");
	hw_get_context = (void (*)())GetProcAddress((HMODULE)handle, "hw_get_context");
	hw_set_new_context = (void (*)())GetProcAddress((HMODULE)handle, "hw_set_new_context");
	hw_device_insert = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_insert");
	hw_device_remove = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_remove");
	hw_device_count = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_count");
	hw_device_get = (void (*)())GetProcAddress((HMODULE)handle, "hw_device_get");
	hw_init = (void (*)())GetProcAddress((HMODULE)handle, "hw_init");
	hw_shutdown = (void (*)())GetProcAddress((HMODULE)handle, "hw_shutdown");
	hw_suspend = (void (*)())GetProcAddress((HMODULE)handle, "hw_suspend");
	hw_revive = (void (*)())GetProcAddress((HMODULE)handle, "hw_revive");
}
