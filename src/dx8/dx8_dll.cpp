// dx8.dll: registration in the host. A separate object in the original (Rich header, order of the functions). File name: ours.
#include "plugins/basedefs.h"
#include "p3/if_sys.h"
#include "p3/if_hw.h"
#include "p3/if_process.h"
#include "p3/if_vfs.h"
#include "p3/if_rend.h"
#include "plugins/dx8_device.h"

dx8_proc_t *dx8_guard = 0;
dx8_device_t *dx8_device;

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	vfs_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	core_if_init(host->dll_handle);
	rgb_init();
	dx8_guard = new dx8_proc_t(handle);
	process_add(dx8_guard, -1, 0, 0);
	dx8_device = new dx8_device_t;
	hw_device_insert(dx8_device);
	return dx8_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/vfs_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/core_if.cpp"
