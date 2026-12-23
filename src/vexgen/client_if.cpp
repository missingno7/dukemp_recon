// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_client.h"

extern "C" { void (*client_create)(); }
extern "C" { void (*client_close)(); }
extern "C" { void (*client_show)(); }
extern "C" { void (*client_hide)(); }
extern "C" { void (*client_render_target)(); }

void client_if_init(void *handle)
{
	client_create = (void (*)())GetProcAddress((HMODULE)handle, "client_create");
	client_close = (void (*)())GetProcAddress((HMODULE)handle, "client_close");
	client_show = (void (*)())GetProcAddress((HMODULE)handle, "client_show");
	client_hide = (void (*)())GetProcAddress((HMODULE)handle, "client_hide");
	client_render_target = (void (*)())GetProcAddress((HMODULE)handle, "client_render_target");
}
