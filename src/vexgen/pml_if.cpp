// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_pml.h"

extern "C" { void (*pml_set_ref)(); }
extern "C" { void (*pml_set_bounds)(); }
extern "C" { void (*pml_get_bounds)(); }
extern "C" { void (*pml_scissor)(); }
extern "C" { void (*pml_scissor_pop)(); }
extern "C" { void (*pml_render)(); }
extern "C" { void (*pml_flush)(); }
extern "C" { void (*pml_reset)(); }
extern "C" { void (*pml_rpool)(); }
extern "C" { void (*pml_buffer_get)(); }
extern "C" { void (*pml_buffer_flush)(); }
extern "C" { void (*pml_localized)(); }

void pml_if_init(void *handle)
{
	pml_set_ref = (void (*)())GetProcAddress((HMODULE)handle, "pml_set_ref");
	pml_set_bounds = (void (*)())GetProcAddress((HMODULE)handle, "pml_set_bounds");
	pml_get_bounds = (void (*)())GetProcAddress((HMODULE)handle, "pml_get_bounds");
	pml_scissor = (void (*)())GetProcAddress((HMODULE)handle, "pml_scissor");
	pml_scissor_pop = (void (*)())GetProcAddress((HMODULE)handle, "pml_scissor_pop");
	pml_render = (void (*)())GetProcAddress((HMODULE)handle, "pml_render");
	pml_flush = (void (*)())GetProcAddress((HMODULE)handle, "pml_flush");
	pml_reset = (void (*)())GetProcAddress((HMODULE)handle, "pml_reset");
	pml_rpool = (void (*)())GetProcAddress((HMODULE)handle, "pml_rpool");
	pml_buffer_get = (void (*)())GetProcAddress((HMODULE)handle, "pml_buffer_get");
	pml_buffer_flush = (void (*)())GetProcAddress((HMODULE)handle, "pml_buffer_flush");
	pml_localized = (void (*)())GetProcAddress((HMODULE)handle, "pml_localized");
}
