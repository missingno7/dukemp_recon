// The heap of the host. The count of allocated bytes is what the memory command prints. Addresses 0x1cae0-0x1cc08.
#include "prism3d/prism3d.h"
#include <malloc.h>
#include <stdlib.h>
#include <windows.h>

unsigned int mem_sys_size(void *p);  // name inferred, like mem_sys_allocated

unsigned int mem_sys_allocated;

P3_EXPORT void mem_info(unsigned long *phys_total, unsigned long *virt_total, unsigned long *phys_used, unsigned long *page_used)
{
	MEMORYSTATUS ms;

	*phys_total = 0x4000000;
	*virt_total = 0x4000000;
	*phys_used = 0x4000000;
	*page_used = 0x4000000;
	GlobalMemoryStatus(&ms);
	*phys_total = ms.dwTotalPhys;
	*virt_total = ms.dwAvailPhys;
	*phys_used = ms.dwTotalVirtual - ms.dwTotalPhys;
	*page_used = ms.dwAvailVirtual - ms.dwAvailPhys;
}

P3_EXPORT void *mem_sys_alloc(unsigned int size)
{
	void *p = malloc(size);

	mem_sys_allocated += mem_sys_size(p);
	return p;
}

unsigned int mem_sys_size(void *p)
{
	if (!p)
		return 0;
	return _msize(p);
}

P3_EXPORT void *mem_sys_realloc(void *p, unsigned int size)
{
	mem_sys_allocated -= mem_sys_size(p);
	p = realloc(p, size);
	mem_sys_allocated += mem_sys_size(p);
	return p;
}

P3_EXPORT void mem_sys_free(void *p)
{
	if (p) {
		mem_sys_allocated -= mem_sys_size(p);
		free(p);
	}
}
