// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_pml.h"

extern "C" { void (*pml_set_ref)(float, float); }
extern "C" { void (*pml_set_bounds)(const rect_t *); }
extern "C" { void (*pml_get_bounds)(const char *, rect_t *); }
extern "C" { void (*pml_scissor)(const rect_t *); }
extern "C" { void (*pml_scissor_pop)(); }
extern "C" { void (*pml_render)(const char *); }
extern "C" { void (*pml_flush)(); }
extern "C" { void (*pml_reset)(); }
extern "C" { r_pool_t * (*pml_rpool)(); }
extern "C" { void (*pml_buffer_get)(pml_buffer_t *); }
extern "C" { void (*pml_buffer_flush)(pml_buffer_t *, float, float); }
extern "C" { void (*pml_localized)(bool); }

void pml_if_init(void *handle)
{
	pml_set_ref = (void (*)(float, float))GetProcAddress((HMODULE)handle, "pml_set_ref");
	pml_set_bounds = (void (*)(const rect_t *))GetProcAddress((HMODULE)handle, "pml_set_bounds");
	pml_get_bounds = (void (*)(const char *, rect_t *))GetProcAddress((HMODULE)handle, "pml_get_bounds");
	pml_scissor = (void (*)(const rect_t *))GetProcAddress((HMODULE)handle, "pml_scissor");
	pml_scissor_pop = (void (*)())GetProcAddress((HMODULE)handle, "pml_scissor_pop");
	pml_render = (void (*)(const char *))GetProcAddress((HMODULE)handle, "pml_render");
	pml_flush = (void (*)())GetProcAddress((HMODULE)handle, "pml_flush");
	pml_reset = (void (*)())GetProcAddress((HMODULE)handle, "pml_reset");
	pml_rpool = (r_pool_t * (*)())GetProcAddress((HMODULE)handle, "pml_rpool");
	pml_buffer_get = (void (*)(pml_buffer_t *))GetProcAddress((HMODULE)handle, "pml_buffer_get");
	pml_buffer_flush = (void (*)(pml_buffer_t *, float, float))GetProcAddress((HMODULE)handle, "pml_buffer_flush");
	pml_localized = (void (*)(bool))GetProcAddress((HMODULE)handle, "pml_localized");
}
