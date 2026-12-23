// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_lcl.h"

extern "C" { void (*lcl_api_request)(); }
extern "C" { void (*lcl_api_release)(); }
extern "C" { void (*lcl_callback)(const char *(*)(const char *)); }
extern "C" { void (*lcl_translate)(); }

void lcl_if_init(void *handle)
{
	lcl_api_request = (void (*)())GetProcAddress((HMODULE)handle, "lcl_api_request");
	lcl_api_release = (void (*)())GetProcAddress((HMODULE)handle, "lcl_api_release");
	lcl_callback = (void (*)(const char *(*)(const char *)))GetProcAddress((HMODULE)handle, "lcl_callback");
	lcl_translate = (void (*)())GetProcAddress((HMODULE)handle, "lcl_translate");
}
