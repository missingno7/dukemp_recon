// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_decal.h"

extern "C" { void (*decal_api_request)(); }
extern "C" { void (*decal_api_release)(); }
extern "C" { void (*decal_place)(); }
extern "C" { void (*decal_place_single)(); }
extern "C" { void (*decal_place_fast)(); }
extern "C" { void (*decal_remove)(); }
extern "C" { void (*decal_remove_from)(); }
extern "C" { void (*decal_remove_single)(); }
extern "C" { void (*decal_remove_all)(); }
extern "C" { void (*decal_unregister)(); }
extern "C" { void (*decal_register)(); }
extern "C" { void (*decal_set_limit)(); }
extern "C" { void (*decal_get_limit)(); }
extern "C" { void (*decal_get_list)(); }

void decal_if_init(void *handle)
{
	decal_api_request = (void (*)())GetProcAddress((HMODULE)handle, "decal_api_request");
	decal_api_release = (void (*)())GetProcAddress((HMODULE)handle, "decal_api_release");
	decal_place = (void (*)())GetProcAddress((HMODULE)handle, "decal_place");
	decal_place_single = (void (*)())GetProcAddress((HMODULE)handle, "decal_place_single");
	decal_place_fast = (void (*)())GetProcAddress((HMODULE)handle, "decal_place_fast");
	decal_remove = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove");
	decal_remove_from = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove_from");
	decal_remove_single = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove_single");
	decal_remove_all = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove_all");
	decal_unregister = (void (*)())GetProcAddress((HMODULE)handle, "decal_unregister");
	decal_register = (void (*)())GetProcAddress((HMODULE)handle, "decal_register");
	decal_set_limit = (void (*)())GetProcAddress((HMODULE)handle, "decal_set_limit");
	decal_get_limit = (void (*)())GetProcAddress((HMODULE)handle, "decal_get_limit");
	decal_get_list = (void (*)())GetProcAddress((HMODULE)handle, "decal_get_list");
}
