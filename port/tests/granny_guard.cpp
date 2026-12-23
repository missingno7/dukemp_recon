// malloc and free for granny_dump.cpp (linker option --wrap): see there. The addresses are above 4 GB, so a pointer in 32 bits ends in a crash.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

extern "C" {
long long blocks_left;
static int mode = -2;  // -1: only counted

static void start(void)
{
	const char *e = getenv("GRANNY_GUARD");
	mode = e ? atoi(e) & 255 : -1;
}

void *__wrap_malloc(size_t n)
{
	size_t room = (n + 15) & ~(size_t)15, pages = (room + 4095) & ~(size_t)4095;
	char *p;
	if (mode == -2)
		start();
	blocks_left++;
	if (mode == -1)
		return HeapAlloc(GetProcessHeap(), 0, n);
	static size_t place = 0x770000000;  // the lower 32 bits begin below 2 GB and pass 2 and 4 GB
	do
		p = (char *)VirtualAlloc((void *)place, pages + 4096, MEM_RESERVE, PAGE_NOACCESS), place += (pages + 4096 + 0xffff) & ~(size_t)0xffff;
	while (!p && place < 0x7f0000000000);
	if (!p || !VirtualAlloc(p, pages ? pages : 1, MEM_COMMIT, PAGE_READWRITE))
		return 0;
	memset(p, mode, pages);
	return p + pages - room;
}

void __wrap_free(void *q)
{
	MEMORY_BASIC_INFORMATION i;
	if (!q)
		return;
	blocks_left--;
	if (mode == -1) {
		HeapFree(GetProcessHeap(), 0, q);
		return;
	}
	VirtualQuery(q, &i, sizeof(i));
	if (i.State != MEM_COMMIT)
		__debugbreak();  // freed twice
	VirtualFree(i.AllocationBase, 0, MEM_DECOMMIT);
	static void *old[20000];  // the addresses of so many blocks stay taken; all of them would make the end of the program slow
	static int next;
	if (old[next])
		VirtualFree(old[next], 0, MEM_RELEASE);
	old[next] = i.AllocationBase;
	next = (next + 1) % 20000;
}
}

// What the module takes from platform/: the clock goes on with every look at it, so that every run gives the same
static unsigned int clock_reads;
unsigned int port_ms() { return clock_reads++; }
unsigned long long port_counter() { return clock_reads++; }
unsigned int port_counts_per_us() { return 1; }
const char *port_path(char *, size_t, const char *name, int) { return name; }
