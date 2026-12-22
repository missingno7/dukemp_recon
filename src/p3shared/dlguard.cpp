// Process that unloads a library when it ends.
#define P3_API __declspec(dllexport)
#include "p3/p3_process.h"
#include "p3/if_sys.h"
#include <stdlib.h>

static void free_dlguard(vprocess_t *p)
{
	((dlguard_proc_t *)p)->dll_finish();
	delete p;
}

dlguard_proc_t::dlguard_proc_t(void *handle)
{
	priority = -1;
	dll_handle = handle;
	deallocator = free_dlguard;
	set_name("__dl_guard");
}

dlguard_proc_t::~dlguard_proc_t()
{
	((void (*)(void *))sys_unload_library)(this);
}

void *dlguard_proc_t::operator new(unsigned int size)
{
	return malloc(size);
}

void dlguard_proc_t::operator delete(void *p)
{
	free(p);
}

void dlguard_proc_t::dll_finish()
{
}
