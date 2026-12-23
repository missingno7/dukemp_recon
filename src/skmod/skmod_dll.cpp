// skmod.dll: registration in the host. Helper names: ours.
#include "plugins/basedefs.h"
#include "p3/if_sys.h"
#include "p3/if_message.h"
#include "plugins/plugin.h"
#include "plugins/skmod.h"
#include "p3/if_message.h"
#include "p3/p3_image.h"
#include <windows.h>

static vprocess_t *skmod_guard = 0;

void skmod_lock()
{
	skmod_guard->lock();
}

void skmod_unlock()
{
	skmod_guard->unlock();
}

static void skmod_init_vars();

extern "C" __declspec(dllexport) vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	rgb_init();
	r_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	skmod_init_vars();
	if (skmod_init()) {
		message("<skmod> successfuly registered");
		skmod_guard = new dlguard_proc_t(handle);
		process_add(skmod_guard, -1, 0, 0);
		return skmod_guard;
	}
	error("<skmod> unable to init !");
	return 0;
}

static void skmod_init_vars()
{
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	message("<skmod> shutdown");
	skmod_shutdown();
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/messages_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/vfs_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/vprocess_if.cpp"
