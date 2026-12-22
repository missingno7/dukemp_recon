// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_core.h"

extern "C" { void (*core_create_context_window)(); }
extern "C" { void (*core_create_context_gwindow)(); }
extern "C" { void (*core_destroy_context_gwindow)(); }

void core_if_init(void *handle)
{
	core_create_context_window = (void (*)())GetProcAddress((HMODULE)handle, "core_create_context_window");
	core_create_context_gwindow = (void (*)())GetProcAddress((HMODULE)handle, "core_create_context_gwindow");
	core_destroy_context_gwindow = (void (*)())GetProcAddress((HMODULE)handle, "core_destroy_context_gwindow");
}
