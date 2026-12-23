#include "plugins/basedefs.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"
#include "p3/if_vfs.h"
#include "pmd/pmd_model.h"
#include "p3/p3_process.h"
#include "p3/if_process.h"
#include <windows.h>

void mem_if_init(void *handle);
void vfs_if_init(void *handle);
void r_if_init(void *handle);
void messages_if_init(void *handle);
void vprocess_if_init(void *handle);

pmd_dlguard_t *pmd_dlguard;

static int pmd_loader_handle;

void pmd_dll_lock(void)
{
	pmd_dlguard->lock();
}

void pmd_dll_unlock(void)
{
	pmd_dlguard->unlock();
}

pmd_dlguard_t::pmd_dlguard_t(void *handle) : dlguard_proc_t(handle)
{
}

void pmd_dlguard_t::system(void)
{
	if (pending_signal) {
		mm_mem_free_unreferenced_ops(&pmd_ops);
		mm_remove_unreferenced_ops(&pmd_ops);
	}
	vprocess_t::system();
}

void pmd_dlguard_t::dll_finish(void)
{
	mm_unregister_loader(pmd_loader_handle);
}

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *mainproc, void *handle)
{
	messages_if_init(mainproc->dll_handle);
	mem_if_init(mainproc->dll_handle);
	vfs_if_init(mainproc->dll_handle);
	r_if_init(mainproc->dll_handle);
	vprocess_if_init(mainproc->dll_handle);

	pmd_dlguard = new pmd_dlguard_t(handle);
	pmd_dlguard->set_name("sys/pmd");
	process_add(pmd_dlguard, -1, 0, NULL);

	generate_normals();

	pmd_loader_init();
	ci_makeup_ops(&pmd_inst_ops);

	pmd_loader_handle = mm_register_loader(NULL, pmd_loader, 0);

	return pmd_dlguard;
}

BOOL APIENTRY DllMain(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	return TRUE;
}

// The debug information of the original has these files as part of this one.
#include "vexgen/mem_if.cpp"
#include "vexgen/vfs_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/vprocess_if.cpp"
