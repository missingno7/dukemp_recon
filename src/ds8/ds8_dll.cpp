// ds8.dll: registration in the host. A separate object in the original (Rich header, order of the functions). File name: ours.
#include "plugins/ds8_device.h"
#include "p3/if_process.h"
#include "p3/if_sys.h"
#include "p3/if_hw.h"

void messages_if_init(void *);
void mem_if_init(void *);
void sys_if_init(void *);
void hw_if_init(void *);
void cmd_if_init(void *);
void vprocess_if_init(void *);
void snd2_if_init(void *);
void vfs_if_init(void *);

ds8_proc_t *ds8_guard = 0;
ds8_device_t *ds8_device = 0;

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	messages_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	snd2_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	ds8_guard = new ds8_proc_t(handle);
	process_add(ds8_guard, -1, 0, 0);
	ds8_device = new ds8_device_t;
	hw_device_insert(ds8_device);
	return ds8_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	if (ds8_device) {
		hw_device_remove(ds8_device);
		delete ds8_device;
		ds8_device = 0;
	}
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/mem_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/snd2_if.cpp"
#include "vexgen/vfs_if.cpp"
